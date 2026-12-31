# Oratcl TODO

**Current test status** (Oratcl 5.0.2; against a live Oracle 26ai Free database): Linux (WSL2, client 23.26) 310 tests, 308 passed, 2 skipped, 0 failed (the other platforms below ran 300 tests, before the four `orafetch` tests added in 5.0.2 and the six tests of `sql26.test`); Oracle Linux 8.10 (GCC 8.5) 292 passed, 2 skipped, 0 failed; macOS Apple Silicon 292 passed, 2 skipped, 0 failed; macOS Intel (Instant Client 19.16) 286 passed, 14 skipped, 0 failed; Windows 11 (native Tcl 9.1, client 23.26) 289 passed, 11 skipped, 0 failed. The skips are the tests that need a RAC (`taf.test`), a Unix child process (`load_unix`, `client_unix`), a 23ai or later client (`types26`, `helpurl`) or the `Thread` package.

## Story 8: Seamless/inline LOB handling (replace the PL/SQL-wrapper mindset) — deferred to 5.1 (Story 26)

`oralob` (original) wraps `DBMS_LOB` PL/SQL procedures via `oraplexec`, and `oralob2`
(added in 5.0) reads LOBs directly via `OCILobRead2` — but both are still separate,
explicit commands the caller must invoke *in addition to* the normal fetch path. Other
OCI-based language bindings have figured out how to make LOB columns "just work" inline
as part of a normal query result, the same as any `VARCHAR2`/`NUMBER` column, with no
special-case API. This has always felt like a weak point in Oratcl's design (simple to
build at the time, but not the right model) and is worth properly solving rather than
continuing to add parallel LOB commands.

- [ ] Research how other OCI consumers handle LOB columns inline during normal fetch (e.g.
  `cx_Oracle`/`python-oracledb`, Perl `DBD::Oracle`, PHP `oci8`, Oracle's own OCCI/Pro*C
  patterns) — likely centered on `OCIDefineByPos` with `SQLT_CLOB`/`SQLT_BLOB` and a LOB
  locator descriptor (`OCI_DTYPE_LOB`), read via `OCILobRead2` at/after fetch time
- [ ] Design how a LOB locator would flow through Oratcl's existing column/row pipeline
  (`Oratcl_ColAlloc`/`Oratcl_ColAppend`/`orafetch`) so LOB values appear directly in the
  fetched row like any other column
- [ ] Decide the read strategy for large LOBs within a row-oriented fetch loop (full read
  vs. size-capped vs. streaming/piecewise), and how that interacts with `oraconfig`
  options (e.g. existing `lobpsize`)
- [ ] Decide what happens to `oralob`/`oralob2` once inline fetching exists — likely kept
  for explicit/manual control, with inline fetching as the new default/opt-in behavior
- [ ] This is a research/design story before implementation — scope out a concrete plan
  once the above is understood

**Moved here from the 5.0.1 code clean-up** (findings made while converting `orafetch`, `oralob` and `oralong`).
The unrelated ones were split out: Story 28 (`oralob2 -table`/`-column`) and Story 29 (`Oratcl::utils`).

## Story 13: Decide the fate of legacy Unix platform support (HP-UX, Solaris/SPARC, AIX)

While investigating dead code from the old Windows/MSVC build era (see CHANGELOG, 5.0 release packages), found
that `generic/oratcl.c` still has a dedicated `#if defined(__hpux)` dynamic-loading
branch (`shl_load`/`shl_unload`, HP-UX's pre-`dlopen` API) alongside the standard
`dlopen`/`dlsym` path used everywhere else. No equivalent dedicated code path exists for
AIX or Solaris/SPARC specifically — those use the standard `dlopen` branch — but all
three are platforms the project historically supported and that Todd no longer has
access to test or verify:

- HP-UX: no build attempted since before 2005
- Solaris/SPARC: no access to hardware anymore
- AIX: no build attempted in 20+ years

- [x] **HP-UX is end of support (decided 2026-11-30) and is no longer a target.** HPE has
  ended support for HP-UX, and nothing here can build or run on it.
- [ ] Remove the `#if defined(__hpux)` `shl_load` branch in `generic/oratcl.c`, and mark
  the `HP/UX` line in `doc/web/FAQ.html` (a historical list of platforms) "no longer supported".
- [ ] Decide whether Solaris/SPARC and AIX remain officially "supported" platforms for
  5.0 given no ability to test them, and if so, how to message that (e.g. "best effort,
  untested" in README/Users Guide) vs. formally dropping them
- [ ] If any of these are dropped, update the Users Guide's Solaris chapter accordingly
  (currently untouched, written for Solaris 8/9/10 circa mid-2000s)

### Byte-order audit (done 2026-11-30)

Without hardware for a big-endian Unix, the output variables of every OCI call that
writes through a pointer were checked against the documented attribute type (Oracle
Database 23 OCI manual, "Handle and Descriptor Attributes", and `oci.h`). Calls covered:
all 40 `OCIAttrGet`/`OCIAttrSet`, `OCIDefineByPos`, `OCIBindByName`, `OCIBindDynamic`,
`OCIStmtGetPieceInfo`/`SetPieceInfo`, `OCIErrorGet`, `OCIServerRelease`/`Release2`,
`OCIClientVersion`, `OCINlsNumericInfoGet`, `OCILobRead`/`Read2`,
`OCILobGetLength`/`GetLength2`, and the `OCIFocbkStruct` failover callback.

- Every output variable is the documented width: `ub1`, `ub2`, `ub4`, `sb1`, `sb2`,
  `sb4`, `oraub8` and `sword` as the manual says (`OCI_ATTR_SCALE` is `sb1`, `OCI_ATTR_IS_NULL`
  `ub1`, `OCI_ATTR_NUM_COLS` `ub2`, `OCI_ATTR_PRECISION` is read as `ub1` or `sb2` according to
  the statement, `OCI_ATTR_SUPPRESS_ERROR_URL` is the OCI `boolean`, an `int`, and the code
  uses a `ub4`, the same size).
- One oddity, fixed: `OCI_ATTR_DML_ROW_OFFSET` (`ub4`) was read into an `int` in `oraexec.c`.
  Same width, so it was not a bug on any platform.
- Verified by running the client, not just by reading: `OCI_ATTR_VECTOR_DIMENSION` writes
  4 bytes (`ub4`), `OCI_ATTR_VECTOR_DATA_FORMAT` 1 byte (`ub1`), `OCI_ATTR_DATA_SIZE` and
  `OCI_ATTR_DATA_TYPE` 2 bytes (`ub2`) (the output buffer was filled with `0xAA` and the
  bytes OCI changed were counted).
- **Not verified:** `OCI_ATTR_VECTOR_MAX_STRING_SIZE` is not documented, and the 23.26
  client fails the call, so its width is unknown. The code reads it as a `ub4`. If a client
  that supports it writes a `ub2`, a big-endian build would read the value shifted left by
  16 bits (little-endian is unaffected, the variable starts at 0). Low risk, and
  it cannot be checked without a big-endian Oracle client.
- `char` signedness (arm64 Linux, PowerPC and s390x make `char` unsigned): the whole
  suite passes (all files, 0 failed) when built with `-funsigned-char`, and on a real
  arm64 Linux machine (Raspberry Pi 5, see the CHANGELOG).
- Already fixed in the past: `oracols` reported the wrong NUMBER precision on big-endian
  systems (CHANGELOG, 2.x era; `prec_ub1`/`prec_sb2` in `Oratcl_Cols`).

Not tested: nothing was run on a big-endian machine. Linux cross compilers
(`gcc-s390x-linux-gnu`, `gcc-powerpc64-linux-gnu`, `gcc-sparc64-linux-gnu`) and `qemu-user`
can build and run big-endian binaries on x86. Oracle's Instant Client downloads page lists
big-endian Linux clients for z/Linux (s390x, 64-bit) and Linux on Power (ppc64, last
version 12.1.0.2), so a real test may be possible: cross-build Tcl and Oratcl for s390x,
run them under `qemu-user` against the Oracle VM over the network. The versions on offer for
z/Linux are not yet checked, and it is a lot of setup (a cross-built Tcl, the s390x glibc).
The page lists every platform Oracle has ever shipped, not the ones it supports today.
Solaris 11.4 CBE is free for developers (SPARC and x86); AIX is only available hourly from
IBM Power Virtual Server.

- [ ] Review which operating systems Oracle still supports for its client (Instant Client
  is not the only client) and decide Solaris and AIX from that list.

## Story 11: Learn from bagnongithub/oratcl (ODPI-C reimplementation)

Discovered [bagnongithub/oratcl](https://github.com/bagnongithub/oratcl) (doc site:
https://bagnongithub.github.io/oratcl/), by Miguel Bañón — a full, independent, MIT-licensed
reimplementation of the classic Oratcl API as "Oratcl 9.1", built on **ODPI-C 5.6.4**
instead of raw OCI, targeting Tcl 9. Actively maintained (commits through Aug 2026). This
isn't the HammerDB fork (see WIKI.md) — a separate, unrelated derivative work — but it directly
and substantially overlaps with two of our open stories:

- **Solves Story 8 (inline LOB handling)** via an `inlineLobs` connection config option:
  when enabled, `orafetch` returns raw LOB data instead of LOB handles, transparently.
  Worth studying this design (and its `oralob size|read|write|trim|close` fallback API for
  when `inlineLobs` is off) as a reference before designing our own approach.
- **Solves a mature form of the thread-safety goal** (done in Oratcl 5.0.2, see the CHANGELOG): one global ODPI context per
  process, per-interpreter isolated handle registries, cross-interpreter connection
  "adoption" (sharing a physical `dpiConn*` via refcounted shared records + a per-connection
  operation gate that serializes all access), a persistent async worker thread pool with
  orphan-safe teardown, and behavioral-policy sync (autocommit, fetch sizes, failover
  policy) across adopters.

- [ ] Review the full `doc/oratcl.html`/`oratcl.n` reference and source at
  `bagnongithub/oratcl` in depth, particularly the per-connection "gate" and connection
  adoption mechanism, as prior art for threading
- [ ] Review the `inlineLobs` implementation as prior art for Story 8
- [ ] Note the architectural difference: this reimplementation drops raw OCI entirely in
  favor of ODPI-C (Oracle's own open-source driver layer, also used under the hood by
  `python-oracledb`/`node-oracledb`) — consider whether our codebase should ever consider
  the same move, as a separate/future decision from the LOB and threading work specifically
- [ ] Consider reaching out to Miguel Bañón, given the direct overlap in goals
- [ ] Decide whether/how to reference this project in `ADOPTERS.md` or a "Related
  projects" note in `README.md` (it's a derivative/alternative implementation, not a
  known *user* of our codebase, so it may deserve its own section rather than living in
  ADOPTERS.md)

## Story 22: Adopt newer OCI functions and Oracle 26ai features (5.0.2 items done; the rest is later)

Oratcl still calls the OCI functions it was written against. Oracle has since added newer
versions of several of them, and the 26ai database adds column types and login methods that
need driver support. Raised by the maintainer while reviewing `orainfo.c` for 5.0.1, where
`OCIServerRelease` reported `23.0.0.0.0` on 26ai and `OCIServerRelease2` reports the full
`23.26.3.0.0` (that one is done). **Sequencing:** start this after the UTF-8 client character set
(done, see the CHANGELOG; it changes how text lengths are counted).

### Part A: newer versions of OCI calls

What `generic/oratcl.c` loads today (via `DLSYM`): `OCIAttrGet`, `OCIAttrSet`,
`OCIBindByName`, `OCIBindDynamic`, `OCIBreak`, `OCIClientVersion`, `OCIDefineByPos`,
`OCIDescribeAny`, `OCIDescriptorAlloc`, `OCIDescriptorFree`, `OCIEnvCreate`, `OCIEnvInit`,
`OCIErrorGet`, `OCIHandleAlloc`, `OCIHandleFree`, `OCIInitialize`, `OCILobGetLength`,
`OCILobGetLength2`, `OCILobRead`, `OCILobRead2`, `OCINlsGetInfo`, `OCINlsNumericInfoGet`,
`OCIParamGet`, `OCIParamSet`, `OCIReset`, `OCIServerAttach`, `OCIServerDetach`,
`OCIServerRelease`, `OCIServerRelease2`, `OCIServerVersion`, `OCISessionBegin`,
`OCISessionEnd`, `OCIStmtExecute`, `OCIStmtFetch`, `OCIStmtGetPieceInfo`, `OCIStmtPrepare`,
`OCIStmtSetPieceInfo`, `OCITerminate`, `OCITransCommit`, `OCITransRollback`. Already
adopted: `OCILobRead2`, `OCILobGetLength2`, `OCIServerRelease2`. Candidates (all present in
the 23.26 SDK):

- [ ] `OCIBindByName2` and `OCIDefineByPos2`: `sb8` buffer-size parameters instead of `sb4`,
  and `ub4` actual-length entries instead of `ub2`. `orabind` casts buffer sizes to `sb4`;
  fetch return lengths and `OratclDesc.size` use `ub2`. Audit and test the complete length
  path before changing it, including array fetches, types, and fallback to older clients.
  Oracle documents `ORA-24452` when `value_sz` exceeds `SB4MAXVAL`, despite its `sb8`
  type ([Oracle error reference](https://docs.oracle.com/en/error-help/db/ora-24452/)), so
  do not assume the newer calls remove the 2 GB limit
- [ ] `OCIStmtPrepare2` (with `OCIStmtRelease`): optional client-side statement caching can
  reuse a statement after its Oratcl handle is closed, unlike the current parse-once approach
  that keeps a handle open for each reusable statement. Consider extending `oraconfig` to
  accept a login handle for connection-level cache settings and size, disabled by default;
  today its settings are per statement. Decide when changes take effect and how already-open
  statements interact with them. Alternatively, consider parallel `oraopen2`/`oraparse2`
  commands. The OCI handle lifetime changes, so examine `oraopen`, `oraparse`, `oraclose`,
  asynchronous operations and REF CURSOR handling. Benchmark cache hits and add regression
  tests for the existing behavior with caching disabled and the new path when enabled,
  including re-parsing, REF CURSORs and cleanup
- [ ] `OCILobWrite2`, `OCILobTrim2`, `OCILobErase2`, `OCILobWriteAppend2`: the 64-bit LOB
  calls. `oralob2` only reads today and the old `oralob` writes through the PL/SQL
  `DBMS_LOB` package; these are what an inline LOB write path (Story 8) would use
- [x] Add `oraping logon-handle` using `OCIPing` to check connection liveness in 5.1.
  Returns 0 on success and raises a Tcl error on failure; `oramsg` holds warnings and
  Oracle diagnostics. `OCIPing` is optional at load time. Live and simulated tests cover
  success, compatibility, invalid handles and failure reporting. A successful ping only
  confirms liveness at that moment, and the call can block.
  - [ ] Investigate other cancellation failure modes, including the observed ORA-00604,
    and add regression coverage where reproducible; do not suppress unrelated errors.
    A standalone OCI probe reproduced ORA-01013 on both drain and reset with Linux clients
    18.5 and 23.26.4. Oratcl attempts one recovery ping and reset for that case; simulated
    failures and live recovery followed by a query were tested. Recovery remains best-effort:
    a round trip after a failed reset is not established as safe on every client, may flush
    queued OCI work, and cannot determine the outcome of an interrupted transaction.
  - [ ] Expand compatibility testing of asynchronous operations and cancellation beyond
    Linux Instant Client 18.5 and 23.26.4: test other client versions and platforms,
    including Windows, and RAC/TAF. Run the full database suite where suitable.
- [x] `OCIEnvCreate` to `OCIEnvNlsCreate`: done in 5.0.2 (the UTF-8 client, see the CHANGELOG)
- [x] `orainfo server` using the version text of `OCIServerRelease2` instead of a separate `OCIServerVersion` call:
  **not done, on purpose (2026-12-01).** The two texts differ: on 26ai `OCIServerVersion` gives `Oracle AI Database 26ai Free Release
  23.26.3.0.0 - Develop, Learn, and Run for Free` and `OCIServerRelease2` adds a second line, `Version 23.26.3.0.0`, so the
  change would alter the output of `orainfo server` for no gain (both are one call to the server)
- [ ] Session pools (`OCISessionPoolCreate`) instead of one `OCIServerAttach` +
  `OCISessionBegin` per logon: a different kind of change (it affects `oralogon`,
  `oralogoff`, and the threading rules in the Users Guide), so decide whether it belongs here
- [ ] For every call adopted: keep the older call as a fallback while a client older than the
  call is supported (`orainfo release` does this: `OCIServerRelease2` is used when the
  symbol loads, `OCIServerRelease` otherwise), add a test, and add a CHANGELOG entry


**Survey of what Oratcl calls (2026-11-29, 23.26 SDK headers).** 41 OCI entry points are loaded (`generic/oratclTypes.h`,
the `DLSYM` table in `generic/oratcl.c`). `OCIServerRelease2`, `OCILobRead2`, `OCILobGetLength2` and, since 5.0.2,
`OCIEnvNlsCreate` are already used. The rest of the candidates, by risk:

| Now | Newer | Effect | Risk | Verdict |
|---|---|---|---|---|
| `OCIServerVersion` / `OCIServerRelease` | `OCIServerRelease2` (18c) | full version text; adopted in `orainfo release`, `orainfo server` could reuse it | low | 5.0.2 |
| `OCIBindByName`, `OCIDefineByPos` | `...2` (11g): wider length parameters | `ub4` actual lengths; `sb8` buffer size, subject to Oracle's `SB4MAXVAL` limit | high | later, redesign lengths first |
| `OCIStmtPrepare` | `OCIStmtPrepare2` + `OCIStmtRelease` (10gR2) | client statement cache; changes handle lifetime in close, parse and REF CURSOR paths | high | later, opt-in |
| `OCISessionBegin` + `OCIServerAttach` | `OCISessionGet` / `OCISessionRelease` (9i) | session pools and caching; changes the logon model | high | later |
| PL/SQL `DBMS_LOB` writes in `oralob` | `OCILobWrite2`, `OCILobTrim2`, `OCILobErase2`, `OCILobWriteAppend2` | native LOB writes with 64-bit offsets | high | with Story 8 |
| `OCIAttrGet` / `OCIAttrSet` | no replacement; new attributes only | add only what a feature needs | medium | keep |
| (none) | `OCIPing` (10g) | liveness check, one round trip | medium | `oraping` in 5.1 |
| (none) | `OCI_ATTR_CALL_TIMEOUT` | per-connection round-trip timeout | medium | investigate |
| `oraconfig` | `OCI_ATTR_MODULE`, `OCI_ATTR_ACTION`, `OCI_ATTR_CLIENT_IDENTIFIER` | application tracing labels | low | 5.1 |
| (none) | `OCI_ATTR_TRANSACTION_IN_PROGRESS` | inspect transaction state | medium | investigate |
| aggregate row count | `OCI_ATTR_DML_ROW_COUNT_ARRAY` | row counts per array DML iteration | medium | investigate |
| first diagnostic record | `OCIErrorGet` additional records | expose multiple diagnostics | medium | investigate |
| (none) | `OCITypeByFullName` | object types | high | investigate in Story 34 |

- [ ] Investigate an opt-in per-connection timeout with `OCI_ATTR_CALL_TIMEOUT` (Oracle client
  18c or newer). It limits individual round trips, not the whole operation; test ping, normal
  calls, async interaction and unsupported clients. See the [OCI attributes reference](https://docs.oracle.com/en/database/oracle/oracle-database/18/lnoci/handle-and-descriptor-attributes.html).
- [x] Add per-connection module, action and client identifier through `oraconfig` for Oracle
  monitoring and tracing. Setting, clearing and length limits were tested on Linux with
  Instant Client 18.5 and 23.26.4 against Oracle 26ai. Applications must clear or replace
  labels when reusing sessions. See [application tracing](https://docs.oracle.com/en/database/oracle/oracle-database/19/tgsql/performing-application-tracing.html).
- [ ] Validate tracing labels with other client/server versions, platforms and session reuse
  mechanisms (including future connection pooling).
- [ ] Investigate exposing `OCI_ATTR_TRANSACTION_IN_PROGRESS`, including its compatibility
  and limitations, so scripts can inspect transaction state before operations such as
  `oralogoff` (which commits pending work).
- [ ] Investigate exposing per-iteration array DML row counts with
  `OCI_RETURN_ROW_COUNT_ARRAY` and `OCI_ATTR_DML_ROW_COUNT_ARRAY`, including batch errors,
  compatibility and unchanged existing results. See [OCI statement functions](https://docs.oracle.com/en/database/oracle/oracle-database/23/lnoci/statement-functions.html).
- [ ] Investigate collecting multiple `OCIErrorGet` diagnostic records before they are
  overwritten and exposing them through an opt-in interface without changing existing
  `oramsg` results; test warnings, errors and clients that return only one record.

**Length probes (2026-12-19, Oratcl 5.0.2, Oracle 26ai Free and Instant Client 23.26.3).**
Read-only queries used ASCII data and `longsize 80000` / `bindsize 70000`; no tables were
created. A JSON array built by `JSON_ARRAYAGG(... RETURNING JSON)` fetched intact at 32766
and 32767 bytes, but `orafetch` raised `ORA-40478` / `JZN-00018` at 32768, 65534, 65535
and 65536. A separate `JSON_SERIALIZE(... RETURNING CLOB)` / `DBMS_LOB.GETLENGTH` query
confirmed that the server produced each full value. For `SELECT length(:v) FROM dual`,
`orabind` accepted the inputs, but execution returned 32767 for a 32767-byte value and
raised `ORA-01460` for 32768, 65534, 65535 and 65536. These results identify limits for
these particular SQL and JSON conversion paths, not a general 16-bit boundary or proof
that `...2` will fix them. Compare the newer OCI calls and CLOB/piecewise alternatives
against the same controls before deciding on an implementation.

**5.0.2 outcome:** `oradesc` and `oracols` name and describe `BOOLEAN`, `VECTOR` and
`JSON` columns (`SQLT_BOL` 252, `SQLT_VEC` 127, `SQLT_JSON` 119), retaining text fetches.
`tests/sql26.test` covers supported 26ai SQL and skips when the required types or
`USERS` tablespace are unavailable. Reusing the `OCIServerRelease2` text in
`orainfo server` was deliberately dropped (see above). Native BOOLEAN support was
subsequently implemented in 5.1, including the per-statement `oraconfig nativeboolean`
fetch option and `orabind -boolean`. The Keycloak token-file login was also verified
without driver changes. Native VECTOR and JSON representations, application-supplied
token APIs, statement caching and 64-bit binds still need their own designs.

### Part B: Oracle 26ai database features

**Probed 2026-11-29** (Oracle 26ai `FREE`, Instant Client 23.26): a table with `BOOLEAN`,
`VECTOR(3, FLOAT32)` and `JSON` columns fetches without any change to Oratcl, as text:
`orafetch` returned `1 T {[1.5E+000,2.5E+000,3.5E+000]} {{"a":1,"b":[2,3]}}`. At the
time, `oradesc` reported the type of all three as `UNKNOWN` (no entry for
type codes 252 `SQLT_BOL`, 127 `SQLT_VEC` and 119 `SQLT_JSON` in `Oratcl_Attributes`,
`generic/oratcl.c`), and for `VECTOR` and `JSON` it reported a size of `8200` and, for
`VECTOR`, a meaningless precision and scale. Test notes: a vector column cannot be created
in the `SYSTEM` tablespace (`ORA-43853`), so the test table needs `TABLESPACE USERS`; and a
`BOOLEAN` bind needs a boolean expression (`where :b = true`, not `where :b`).

Features that need driver work:

- [x] Type names and sizes in `oradesc`/`oracols` for `BOOLEAN`, `VECTOR` and `JSON`
  (`Oratcl_Attributes`), with tests — **done in 5.0.2**, and it also fixed a silent cut-off of a `VECTOR` or `JSON` value
  longer than 8200 bytes (see the CHANGELOG)
- [ ] Add an opt-in, per-statement `oraconfig nativevector` to fetch `VECTOR` values as
  Tcl lists of numbers, preserving text fetches by default. Investigate
  `OCI_ATTR_VECTOR_*` and client-version support; binding from a Tcl list needs a
  separate design.
- [ ] Add an opt-in, per-statement `oraconfig nativejson` for fetching JSON directly as
  Tcl values: dictionaries for objects, lists for arrays, and appropriate scalars.
  Preserve the existing text representation by default.
  - [ ] Design nested conversion, JSON `null` versus SQL NULL, empty values, numeric
    precision and type fidelity, including what can round-trip without ambiguity.
  - [ ] Investigate Oracle JSON/OSON APIs and client-version support, and decide whether
    native binding needs a separate explicit option.
  - [ ] Test and document native and default behavior, including older clients and errors.
- [x] Native `BOOLEAN` (`SQLT_BOL`) in 5.1:
  - [x] Add a per-statement `oraconfig` opt-in for native fetches returning Tcl `1`/`0`,
    preserving legacy text fetches by default and honoring `nullvalue`.
  - [x] Add explicitly typed Boolean binds, define NULL and rebind behavior, and avoid
    changing the meaning of ordinary values such as `1`.
  - [x] Test legacy and native behavior, true/false/NULL round trips, rebinding and multirow
    fetches. Oracle client 23.26 with 26ai was tested, as was PL/SQL binding with client
    18.5; the older client describes SQL BOOLEAN as NUMBER, even with the opt-in. An older
    database server has not yet been tested.
- [ ] Token-based login (Keycloak, Microsoft Entra ID / Azure AD, and OCI IAM):
  - [x] Verify existing external-credentials login with an Oracle Net token file: on
    2026-12-29, `oralogon /@alias` succeeded with a Keycloak-issued access token,
    Instant Client 23.26.4 and Oracle 26ai Free 23.26.4. **No Oratcl code change is
    needed for this tested file-based OAuth2 path.** Oracle Net reads the token;
    acquisition and refresh remain external.
  - [x] Test Keycloak login over certificate-verified TLS and confirm unchanged password
    login over TCP and TCPS. Verify the end-user identity and mapped role.
  - [x] Document the tested Keycloak configuration, including identity-provider trust,
    identity mapping, TLS and client configuration, in the Users Guide.
  - [ ] Test expired and invalid tokens and older client/server combinations; never log
    tokens or private keys.
  - [ ] Test Entra ID and OCI IAM login and document their provider-specific
    requirements. A third-party token works only when the Oracle client and configured
    database support it.
  - [ ] Confirm licensing/entitlement for the tested OAuth2 configuration in Oracle Free.
  - [ ] Investigate the OCI C token and private-key APIs and supported client versions;
    design an explicit application-supplied token login, without acquiring or refreshing
    tokens in Oratcl initially.
- [x] Keycloak test stack (a self-hosted OAuth2 provider, so no AD or Entra ID tenant is
  needed). It does not test Entra ID or OCI IAM specifics.

  On 2026-12-29, a cloned Oracle Linux 8 VM running Oracle 26ai Free 23.26.4 and
  rootless Keycloak 26.8.4 was tested from Instant Client 23.26.4. Oracle lists the
  configurable `OAUTH2` provider, with Keycloak as the first supported one, as new in
  [23.26.4](https://docs.oracle.com/en/database/oracle/oracle-database/26/ddscg/changes-this-release-oracle-deep-data-security.html).
  The feature worked technically in Free; licensing/entitlement still needs confirmation.
  The Users Guide documents the lab and its security limitations.

  - [x] Instant Client 23.26.4 installed beside 23.26.3, in `~/instantclient_23_26_4` (its
    zips unpack to `instantclient_23_26`, the old directory's name). A build against it
    passed the test suite against the 23.26.3 database (2026-12-29; the two `taf.test`
    tests were skipped).
  - [x] Install a 23.26.4 database on a cloned VM, leaving the original 23.26.3 database
    alone. The 23.26.4 client/database combination passed 323 tests, with 2 skipped.
  - [x] Run Keycloak under Podman: a test realm, a public client using the authorization
    code grant with PKCE, a test user, realm roles, and the database audience and claims.
  - [x] Configure TLS: TCPS on the database, and HTTPS for Keycloak with a certificate
    that both the database and the token-fetching client trust.
  - [x] In the test PDB, set `IDENTITY_PROVIDER_TYPE=OAUTH2` and
    `IDENTITY_PROVIDER_CONFIG` (issuer, `jwks_uri`, audience, claim mappings) and map the
    roles
    ([database setup](https://docs.oracle.com/en/database/oracle/oracle-database/26/ddscg/configure-database-iam-integration.html)).
  - [x] Obtain an access token into a file outside the repository, set `TOKEN_AUTH=OAUTH`
    and `TOKEN_LOCATION`
    ([client setup](https://docs.oracle.com/en/database/oracle/oracle-database/26/ddscg/configure-sql-client-end-user-direct-logon.html)),
    and log in with `/@alias` from SQL*Plus first (the control).
  - [x] Log in the same way with `oralogon /@alias` and verify the end-user identity and
    enabled data role. The session was schema-less (`XS$NULL`). Password login still
    worked over TCP and TCPS. Invalid and expired tokens, Entra ID, OCI IAM, and older
    database/client combinations were not tested.
  - [x] Document the tested lab, its limitations, and an example token-acquisition flow
    in the Users Guide; prepare a LinkedIn post about the result.
- [x] Unicode 15 text: covered by the UTF-8 client character set (done in 5.0.2, see the CHANGELOG)

Features that need no driver work (SQL or server side, they already work through `orasql`,
`oraparse` and `oraexec`), so only the documentation and a few tests are worth doing:
JSON Relational Duality views, operational property graphs (SQL/PGQ), lock-free
reservations, priority transactions, data use case domains, schema privileges, the
`DB_DEVELOPER_ROLE` role, SQL Firewall, in-database machine learning, sharding with Raft
replication, microservice (cross-service transaction) support, JavaScript stored procedures,
and the SQL enhancements (direct joins for `UPDATE`/`DELETE`, `SELECT` without `FROM`,
`GROUP BY` alias or position).

Not Oratcl's concern (they use their own client protocols): Kafka APIs for Transactional
Event Queues, and Oracle as a Redis server.

- [x] A short "Oracle 23ai and 26ai" section in the Users Guide listing which of the above work
  today (with a one-line example each) and which are not supported yet (done in 5.0.2)
- [x] Tests that exercise 26ai-only SQL through Oratcl: `tests/sql26.test` (6 tests: `SELECT` without `FROM`, `GROUP BY` a
  column alias, a direct join in `UPDATE` and in `DELETE`, a `BOOLEAN` bind compared with `TRUE`, a property graph query),
  skipped on a database older than 23 and, for the graph, without the `CREATE PROPERTY GRAPH` privilege; the `BOOLEAN`,
  `VECTOR` and `JSON` columns are in `tests/types26.test`. `GROUP BY` a column position is not accepted by 26ai Free

## Story 23: Contribute fixes to Tcl? (a decision; not part of 5.0.2 or 5.1)

The Oratcl side is done: the ThreadSanitizer runs of Story 20 (Tcl 9.0.3 and 9.1.0, with `Thread`), the thread tests, and
the valgrind memcheck, AddressSanitizer and UBSan runs of the whole suite (all in the CHANGELOG, 5.0.2) found nothing in
Oratcl's own code; every warning was in Tcl or in Oracle's client library. What is left is for the maintainer to decide
whether to report or patch the Tcl findings below. None of it blocks a release. The cheapest first step is a comment on
ticket 112af76b09 asking for a 9.0.x backport; `UnloadLibrary` is a candidate for a new report after further review.

- [ ] **Decide whether to contribute to Tcl.** Tcl is on Fossil: tickets go to https://core.tcl-lang.org/tcl/tktnew, not to
  GitHub pull requests. **Reviewed 2026-12-29:** compared the official
  [9.1.1 RC0 source](https://sourceforge.net/projects/tcl/files/Tcl/9.1.1/tcl-core9.1.1rc0-src.tar.gz/download)
  with [9.0.5](https://sourceforge.net/projects/tcl/files/Tcl/9.0.5/tcl9.0.5-src.tar.gz/download) and the current
  Tcl trunk and `core-9-0-branch`. The local Oratcl build uses Tcl 9.1.0. This was source inspection, not a new
  sanitizer run:
  - The `Tcl_MutexLock` lazy-initialization race is fixed in **9.1.1 RC0** on Unix and Windows by acquire/release
    accesses ([ticket 112af76b09](https://core.tcl-lang.org/tcl/info/112af76b09),
    [check-in 2a5c8f5388](https://core.tcl-lang.org/tcl/info/2a5c8f5388)). It remains in 9.1.0, 9.0.5 and the
    current 9.0 branch. The ticket is still open; a comment could request a 9.0.x backport.
  - `UnloadLibrary` (`generic/tclLoad.c:931` in RC0) still copies both reference counts under `libraryMutex` and
    then reads the fields without the lock; current trunk does the same. Testing the copied locals would eliminate
    that unlocked read, but the snapshots may become stale: review synchronization and library lifetime before
    calling the one-line patch a complete fix or proposing it upstream.
  - `PMutexLock` (`unix/tclUnixThrd.c:112` in RC0) still reads `volatile PMutex.thread` without synchronization;
    current trunk does too. `volatile` is not atomic, so this is a C data race. A relaxed atomic approach needs
    portability review because `pthread_t` differs across platforms.
  - The deliberately dirty `numFree` read in `GetBlocks` and the `tclStubsPtr` stores in `Tcl_InitStubs` also
    remain in RC0. They were left alone in the original review; a deliberate or same-value access is not by itself
    atomic or proof that a data race is safe.

## Story 26: Oratcl 5.1

The release after 5.0.2. It focuses on improvements and carries what was deferred from 5.0.2; add to it as
more work is identified or deferred. Follow the
[Release checklist](#release-checklist). It carries:

- **Story 8** (seamless/inline LOB handling), deferred from 5.0.2 on 2026-12-01; **Story 11** (learning from
  bagnongithub/oratcl) is its prior-art review and goes with it, and the `DBMS_LOB`/`OCILobWrite2` rows of Story 22's
  survey table are the write path it would use
- **Story 28** (the `oralob2 -table`/`-column` name checks) and **Story 29** (`Oratcl::utils` hardening), both split out
  of Story 8 on 2026-12-01
- **Story 27** (TAF, only if someone has a RAC) and **Story 13** (legacy Unix platforms) when they are decided
- **Story 34** (Oracle object and collection type support, including the OCI type interface)
- **Story 35** (OCI locale and character-set utilities)
- **Story 36** (Oracle XMLType and OCI XML DB handling)
- the items below

- [x] **Connection-level `oraconfig` options.** `oraconfig` accepts a logon handle for
  querying and changing the connection's `module`, `action` and `clientidentifier`
  tracing labels after `oralogon`; existing statement-handle behavior is preserved.
  - [ ] Consider additional connection-level options, including the statement-cache
    settings in Story 22. For each option, define and test whether it can be changed
    after login, when changes take effect, and how they interact with existing statements.
    Keep applicable `oralogon` parameters as an initial configuration path.
- [x] **Retain `orabindexec` support.** The 5.0.2 deprecation and planned removal are
  reversed; the command will remain supported. HammerDB's
  [Oracle trace converter](https://github.com/TPC-Council/HammerDB/blob/e67a4b2607dc1b4742160ed87b83095a735ac123/src/generic/gencnv.tcl#L202-L210)
  generates `orabindexec` calls; HammerDB also maintains its own Oratcl fork. The command wraps `orabind` followed
  by `oraexec`; existing tests include the 26ai missing-bind coverage.
  - The earlier code audit found a crash on repeated calls with too few arguments: cleanup released Tcl objects
    before acquiring references. Fixed in 5.0.1; `orabindexec-2.2` protects the fix.
  - [x] On 26ai, the first execution of a newly described SELECT could succeed with a missing bind, reproduced
    with plain OCI as well as Oratcl. Before execution, Oratcl now checks OCI's bind metadata and reports a
    missing bind with `oramsg rc` 1008 and `-errorcode {ORATCL MISSING_BIND}`; ordinary binds can be supplied
    incrementally. Live database regression tests cover first execution, retry, repeated binding and
    `orabindexec`; the full test suite passed (TAF tests skipped without a RAC).
- [ ] **Non-UTF-8 `NLS_LANG` (left over from the UTF-8 client work in 5.0.2; do it if anyone reports it).** A client
  with an explicit non-UTF-8 `NLS_LANG` (`WE8ISO8859P1` and the like) gets Tcl's UTF-8 bytes unconverted, so accented
  text is stored as mojibake (it reads back "correctly" through Oratcl, which hides it). `oraconfig utfmode` used to
  convert with the system encoding for this case and was removed in 5.0.2. If anyone needs it, convert with Tcl's
  encodings chosen from the client character set (`orainfo nlsgetinfo $lda NLS_CHARACTER_SET`) instead.
  - a test with `NLS_LANG` set to a Latin character set against a database in a Latin character set needs such a
    database (the databases here are AL32UTF8, so byte-versus-character sizing across character sets was only checked
    for `varchar2(10 char)` in UTF-8)

## Story 27: TAF failover (legacy, low priority)

Moved out of Story 20 (thread safety, done in 5.0.2; see the CHANGELOG). Transparent Application Failover is a legacy
feature, and none of this can be verified without a RAC database.

- [x] The TAF failover callback (`callback_fn` in `generic/oralogon.c`) evaluates a Tcl script in `LogPtr->interp`
  from inside an OCI call, which is only safe on the interpreter's own thread. **Verified (2026-11-29, live FREE):**
  a worker thread logged on with `-failovercallback` and a connect descriptor with
  `(FAILOVER_MODE=(TYPE=SELECT)(METHOD=BASIC)(RETRIES=10)(DELAY=1))` (the server then shows `SELECT BASIC NO` in
  `v$session.failover_type/method/failed_over`), fetched part of a 500,000-row query, and the main thread ran
  `alter system disconnect session 'sid,serial#' immediate`. The callback was called for `OCI_FO_BEGIN` (8) and
  `OCI_FO_ABORT` (2), and `thread::id` in it equalled the worker's own thread, not the main thread, so no hand-off is
  needed. How to repeat it: that descriptor (it must be spelled out in the connect string, it cannot come from a
  `tnsnames.ora` alias that lacks `FAILOVER_MODE`), a second session with `ALTER SYSTEM` privilege to kill the
  first, and a result set bigger than the client's prefetch so the next fetch has to call the server
- [ ] **TAF retry (low priority, legacy).** The callback's result is passed back for `OCI_FO_ERROR`
  (`OCI_FO_RETRY`, 25410, retries) and `::oratcl::codes` has the `OCI_FO_*` constants, but nothing has verified a
  completed failover: there is no RAC database here, and on the single-instance Free database the failover begins and
  aborts (`OCI_FO_BEGIN`, `OCI_FO_ABORT`, `ORA-03113`), for a reason not found. TAF only saves a single session and
  read-only queries (an update in a transaction is rolled back, and a SESSION failover loses the running statement),
  and the current RAC practice is FAN/ONS with a connection pool (Fast Connection Failover) plus application services,
  which live above Oratcl's one-session-per-handle model. So this waits for someone who has a RAC: run
  `tests/taf.test` with `ORA_TEST_TAF_CONNECT` (see the top of the file; the test user needs `ALTER SYSTEM`) and
  `ORA_TEST_TAF_COMPLETE=1`; `taf-1.1` expects `OCI_FO_END` and the fetch to reach row 500000. Not a 5.0.2 task

## Story 28: `oralob2 -table` and `-column` name checks (5.1)

Split out of Story 8, where it did not belong (it has nothing to do with inline LOBs).

- [ ] Decide whether `-table`/`-column` should keep refusing anything but plain and
  double-quoted names (`oralob2`, 5.0.1). It rejects table aliases, expressions, and database
  links (`table@link`); a view or synonym is the workaround. Revisit if users ask

## Story 29: `Oratcl::utils` hardening (5.1)

Split out of Story 8, where it did not belong. Optional: nothing has gone wrong with the packaging since 5.0.1.

- [ ] Possible hardening for `Oratcl::utils` (`library/oratcl_utils.tcl`, the Tk helpers `logonBox`, `prettyDesc` and
  `getLogo`), which has been shipped as a separate file next to `pkgIndex.tcl`; `make package` (5.0.1) now makes sure
  the release zips include it, so this is optional. Either **embed the Tcl source in the C library** (a C string
  `Tcl_Eval`ed once at the end of `Oratcl_Init`, as `oralob` and `oralong` already do; the file can then never be left
  out, but error tracebacks lose file and line numbers and the frozen copy must be kept in sync), or **rewrite it in C**
  with Tk's stubs (`Tk_InitStubs` called only when a GUI command runs and its failure turned into a normal Tcl error,
  so a missing Tk does not break `package require Oratcl`). Embedding is far smaller; the rewrite is the most work

## Story 31: Continuous integration on GitHub Actions (not tied to a release)

Everything that checks Oratcl is still run by hand, against a live Oracle database on the maintainer's machine. The only
workflow so far is `.github/workflows/website.yml`; CI would be one more file, `.github/workflows/ci.yml`.
(The AddressSanitizer, UBSan and valgrind run that this story used to hold was done by hand for 5.0.2, see the CHANGELOG;
a CI job for it is optional.) Notes for whoever does it:

- The live suite needs a database and credentials, which it reads only from the environment (`ORA_TEST_USER`,
  `ORA_TEST_PW`, `ORA_TEST_SERVER`; use repository secrets); `make test` exits non-zero on a failed test, a test file that
  fails to load, or (since 5.0.1) a leftover `oratcl___tests` table that stops the run (`tests/startup.tcl`).
  `tests/defs.tcl` sets `NLS_LANG` to `AMERICAN_AMERICA.AL32UTF8` when it is unset (the UTF-8 client, see the CHANGELOG)
- `make lint` needs no database, only `gcc`, `clang-format`, `clang-tidy` and `cppcheck`, so it can be a separate, fast job
- the `gvenzl/oracle-free` container is enough for the live suite (see the Release checklist, step 3); `types26.test` needs
  a `USERS` tablespace and a 23ai or later client, `taf.test` needs a RAC and is skipped
- the sanitizer runs need Tcl built with `-DPURIFY` (valgrind) and the sanitizer runtimes preloaded, because `tclsh` is not
  instrumented (the recipe is in the CHANGELOG entry)

- [ ] Add CI: build against Tcl 9 and run `make lint` and the full suite against an Oracle Free container, so tests no
  longer only run by hand
- [ ] Optional: a scheduled job that repeats the valgrind or sanitizer run

## Story 32: Linked lists and hash tables (discovery; not tied to a release)

Evaluate whether any of Oratcl's linked lists would benefit from a hash table; this is a discovery story, not a
commitment to replace them. Statement and logon handles already use Tcl hash tables. Bind and result-column metadata
use `OratclCols` linked lists, shared by binding, execution, fetching, closing and cleanup.

- [ ] Inventory the lists, their lookup and traversal patterns, ordering requirements and ownership. In particular,
  ordinary rebinding in `generic/orabind.c` scans the bind list for each supplied name. Most statements are expected
  to have no more than 15–20 binds; a full rebind can require quadratic name comparisons.
- [ ] Benchmark realistic repeated binds and end-to-end execution with small, 15–20 and larger bind counts; measure
  time and memory before deciding whether lookup is a meaningful bottleneck.
- [ ] Compare retaining the lists, adding a hash index alongside a list, and replacing a list. Account for ordering,
  existing bind-name behavior, array DML, REF CURSORs, OCI-held pointers, partial failures, reparse and cleanup;
  determine the affected callers and regression tests. Recommend a change only if its benefits justify the blast
  radius and maintenance cost.

## Story 33: Clean up clang-tidy warnings in Oratcl headers (future branch/PR)

`make lint` suppresses diagnostics from headers by default. Checking the linted source files with a header filter found
eight distinct warnings in Oratcl headers; the much larger cumulative warning totals also include repeated diagnostics
from system and Tcl headers. No resulting runtime bug has been established.

- [ ] Replace the reserved leading-underscore include guards in `generic/oradefs.h`, `generic/oratcl.h`,
  `generic/oratclExtern.h` and `generic/oratclInt.h` with non-reserved names.
- [ ] Parenthesize the negative `OCI_ERROR`, `OCI_INVALID_HANDLE`, `OCI_STILL_EXECUTING` and `OCI_CONTINUE`
  definitions in `generic/oradefs.h`, preserving their values and behavior.
- [ ] Re-run clang-tidy with a filter for Oratcl headers, `make lint`, a clean rebuild
  (`make clean && make binaries libraries` because header dependencies are not tracked), and relevant tests.
  Consider whether header diagnostics should be included in the regular lint gate without treating third-party
  headers as project code.

## Story 34: Oracle object and collection types (5.1)

Add support for Oracle types, including object types and collections, while preserving
existing scalar bind and fetch behavior. Design the Tcl-facing representation and API
before implementation; do not assume every OCI type-interface function is required for
every use case.

- [ ] Audit current behavior and design Tcl representations for named objects, VARRAYs and
  nested tables, including nested values and the distinction between NULL and empty
  collections. Decide how metadata, type names, binding and fetching are exposed.
- [ ] Investigate named type lookup (including `OCITypeByFullName`) separately from the
  [OCI type interface](https://docs.oracle.com/en/database/oracle/oracle-database/19/lnoci/oci-type-interface-functions.html)
  for constructing transient type descriptors. The latter is relevant to Oracle's Any Type
  and Data interfaces; creating a persistent named type is a separate SQL operation.
- [ ] For transient descriptors, evaluate `OCITypeBeginCreate`, `OCITypeAddAttr`,
  `OCITypeSetBuiltin`, `OCITypeSetCollection` and `OCITypeEndCreate`: object attributes,
  built-in type metadata, VARRAY bounds and nested-table descriptors. Specify allocation
  durations, OCI handle ownership and cleanup on errors, connection close and interpreter
  deletion.
- [ ] Implement the agreed type support with explicit error handling, asynchronous-operation
  safety and client/server compatibility checks or fallbacks, without changing existing
  scripts' scalar behavior.
- [ ] Test object and collection binds and fetches, NULL and empty values, nested types,
  invalid metadata, repeated use and cleanup; cover supported clients and unchanged legacy
  behavior. Document the API, compatibility and any observable changes.

## Story 35: OCI locale and character-set utilities (5.1)

Provide Tcl utilities for inspecting Oracle locale and character-set information. Existing
`orainfo nlsgetinfo` already uses `OCINlsGetInfo` and `OCINlsNumericInfoGet` with the OCI
environment handle; extend or reuse that interface where appropriate rather than duplicating it.
See Oracle's [OCI locale functions](https://docs.oracle.com/en/database/oracle/oracle-database/19/lnoci/oci-locale-functions.html).

- [ ] Design utilities using `OCINlsCharSetIdToName` and `OCINlsCharSetNameToId` for
  converting Oracle character-set IDs and names. Define invalid-name and unknown-ID errors,
  output types and behavior for clients without the optional functions.
- [ ] Evaluate `OCINlsEnvironmentVariableGet` for reporting the character-set IDs specified
  by `NLS_LANG` and `NLS_NCHAR`. Clearly distinguish those environment-derived values from
  the IDs actually used by an OCI environment handle, which can be queried with
  `OCI_ATTR_ENV_CHARSET_ID` and `OCI_ATTR_ENV_NCHARSET_ID`; Oratcl can explicitly request
  AL32UTF8 even when `NLS_LANG` is unset.
- [ ] Review whether existing `orainfo nlsgetinfo` exposes the needed text and numeric locale
  information and whether a session-handle variant adds value. Specify environment versus
  session semantics, initialization timing and compatibility without changing existing results.
- [ ] Implement the agreed utilities with explicit error handling and client compatibility;
  test valid and invalid conversions, unset and configured environment variables, actual OCI
  environment values, relevant Unicode cases and unchanged `orainfo nlsgetinfo` behavior.
  Update the user and command documentation.

## Story 36: Oracle XML handling (5.1)

Add XML handling for Oracle applications while preserving existing scalar and LOB behavior.
First establish how the current driver handles XMLType and determine a useful Tcl API for
binding and fetching XML; coordinate with inline LOBs (Story 8), object types (Story 34),
and character sets (Story 35). See Oracle's
[OCI XML DB functions](https://docs.oracle.com/en/database/oracle/oracle-database/19/lnoci/oci-xml-db-functions.html)
and [OCI support for XML](https://docs.oracle.com/en/database/oracle/oracle-database/19/lnoci/oci-support-for-xml.html).

- [ ] Probe current XMLType behavior and design Tcl-facing representations, metadata,
  NULL handling and XML bind/fetch operations. Compare textual XML and native or binary XML
  paths; decide whether binary support is needed rather than assuming it is required.
- [ ] Evaluate `OCIXmlDbInitXmlCtx` and `OCIXmlDbFreeXmlCtx`, including XML context and
  document lifetime, ownership, error cleanup, interpreter deletion and connection closure.
- [ ] For binary XML, evaluate `OCIBinXmlCreateReposCtxFromConn`,
  `OCIBinXmlCreateReposCtxFromCPool`, `OCIBinXmlSetReposCtxForConn` and
  `OCIBinXmlSetFormatPref`. Account for the metadata connection or connection pool,
  association with data connections, required client libraries and teardown; do not assume
  a pool exists in the current driver.
- [ ] Implement the chosen API with explicit error reporting, asynchronous-operation safety,
  client/server compatibility and safe handling of untrusted XML. Keep existing scripts
  compatible and document any observable behavior changes.
- [ ] Test XMLType binds and fetches, NULL, empty and large documents, Unicode, malformed XML,
  repeated operations, resource cleanup and unsupported clients; test binary XML and metadata
  contexts if implemented, alongside existing LOB and object behavior.

## Release checklist

The steps that cut a release, in order, as done for 5.0.1. Each one is a manual step today; the two SourceForge steps at
the end are the ones most easily forgotten, because the GitHub-to-SourceForge sync copies the files but does not
change which file SourceForge serves as "Download Latest Version".

1. **Version.** The version string lives in more places than `configure.in`; the 5.0.1 and 5.0.2 bumps
   (`9eebad1`, `c6ba89a`) touched `configure.in` (then regenerate `configure`), `COPYRIGHT`, `README.md`,
   `doc/oratcl.n`, `doc/oratcl.html`, `doc/guide2pdf.py`, `library/oratcl_utils.tcl` (`package provide`),
   `tests/defs.tcl`, `tests/fullrun.test`, `tests/orainfo.test`, `tests/oraclient.test` and `tests/slaveinterps.test`;
   `grep -rn 'OLD_VERSION'` before committing. Add the `CHANGELOG.md` entry, the Users Guide version list and its
   "Upgrading to ..." section (CLAUDE.md), and bump the copyright end-year in `license.terms` and `LICENSE` to the
   release year (CLAUDE.md).
2. **Users Guide PDF.** `doc/guide2pdf.py VERSION` after the last change to the guide; `make dist` puts the PDF in the
   tarball.
3. **Test.** `make test` against a live database on every platform that gets a binary. Without a reachable Oracle
   server, the `gvenzl/oracle-free` container is enough (5.0.1 passes 285/294 and 5.0.2 passes 308/310 with
   only the expected TAF/known-bug skips):
   ```
   docker run -d --name oracle-free -p 1521:1521 -e ORACLE_PASSWORD=... \
       -e APP_USER=oratcl -e APP_USER_PASSWORD=... \
       -v oracle-free-data:/opt/oracle/oradata gvenzl/oracle-free:23.26.3
   ORA_TEST_USER=oratcl ORA_TEST_PW=... ORA_TEST_SERVER=localhost:1521/FREEPDB1 make test
   ```
   `CREATE PUBLIC SYNONYM` and `DROP PUBLIC SYNONYM` granted to the test user un-skip one `oradesc` test. Since 5.0.2
   no SYS grant is needed (`tests/oralob.test` reads the public view `nls_database_parameters`) and `make test` finds
   Homebrew's Tcl library by itself (before, pass `TCLSH_ENV='TCL_LIBRARY=/opt/homebrew/Cellar/tcl-tk/9.1.0/lib/tcl9.1'`);
   one file can be run with `make test TESTFLAGS='-file oralong.test'`. Stop the container with `docker stop -t 120 oracle-free` so Oracle shuts down cleanly.
4. **Tag and tarball.** `git tag oratcl-X.Y.Z && git push origin oratcl-X.Y.Z`; `make dist` writes
   `/tmp/dist/oratcl-X.Y.Z.tar.gz`; `gh release create oratcl-X.Y.Z /tmp/dist/oratcl-X.Y.Z.tar.gz` with the
   CHANGELOG entry as the notes. The release must not be a draft or pre-release, so that GitHub marks it *Latest*.
5. **Binaries.** On each platform, `git checkout oratcl-X.Y.Z`, `./configure ...`, `make package PLATFORM=...`
   (`Oratcl<XYZ>-Windows-x64.zip`, `Oratcl<XYZ>-Darwin-arm64.zip`, ...) and
   `gh release upload oratcl-X.Y.Z Oratcl<XYZ>-<PLATFORM>.zip`.
6. **SourceForge files.** The GitHub integration copies every asset into `files/oratcl-X.Y.Z/` within minutes
   (check https://sourceforge.net/projects/oratcl/files/). It does **not** set the default download, so mark the new
   files with the Release API, one `PUT` per file, using a Releases API key from the SourceForge account page
   (read from the environment, never from a file in the repository):
   ```
   SF=https://sourceforge.net/projects/oratcl/files/oratcl-X.Y.Z
   curl -H "Accept: application/json" -X PUT -d "default=windows" -d "api_key=$SF_API_KEY" "$SF/Oratcl<XYZ>-Windows-x64.zip"
   curl -H "Accept: application/json" -X PUT -d "default=mac"     -d "api_key=$SF_API_KEY" "$SF/Oratcl<XYZ>-Darwin-arm64.zip"
   curl -H "Accept: application/json" -X PUT -d "default=linux&default=bsd&default=solaris&default=others" \
        -d "api_key=$SF_API_KEY" "$SF/oratcl-X.Y.Z.tar.gz"
   ```
   The same call can be done by hand: the **(i)** icon next to each file, "Default Download For".
7. **Website.** Publishing a release runs `.github/workflows/website.yml` (once its key and secrets are set up),
   or `doc/web/deploy.sh <sourceforge-username>` by hand; the download
   links and version text in `doc/web/` are updated as part of the release commit. The CDN keeps the old PDF for up to a
   day.
