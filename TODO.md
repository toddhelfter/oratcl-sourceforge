# Oratcl TODO

**Current test status** (Oratcl 5.0.2, in progress; against a live Oracle 26ai Free database): Linux (WSL2, client 23.26) 310 tests, 308 passed, 2 skipped, 0 failed (the other platforms below ran 300 tests, before the four `orafetch` tests of Story 30 and the six tests of `sql26.test`); Oracle Linux 8.10 (GCC 8.5) 292 passed, 2 skipped, 0 failed; macOS Apple Silicon 292 passed, 2 skipped, 0 failed; macOS Intel (Instant Client 19.16) 286 passed, 14 skipped, 0 failed; Windows 11 (native Tcl 9.1, client 23.26) 289 passed, 11 skipped, 0 failed. The skips are the tests that need a RAC (`taf.test`), a Unix child process (`load_unix`, `client_unix`), a 23ai or later client (`types26`, `helpurl`) or the `Thread` package.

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
The unrelated ones were split out: Story 28 (`oralob2 -table`/`-column`), Story 29 (`Oratcl::utils`) and Story 30
(`LONG` truncation, a bug).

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

## Story 14: Users Guide gaps left from the 2017 drafts

Reviewed 2026-12-01. This story came from two 2017 drafts ("Revision 2" and "Revision 3", for Oratcl 4.6) that were
kept in a local `Scratch/` folder; that folder and the PDFs are gone, so nothing is left to recover from them, and two
of the four original items are no longer worth doing (a "What's New" section is covered by the CHANGELOG and the
"Upgrading to ..." sections of the guide, and the "Tom's / Todd's recollections" subheadings are cosmetic). Two items
are still worth doing, as plain documentation work for any release:

- [ ] **Environment variables reference.** The guide explains `ORACLE_HOME`, `ORACLE_LIBRARY` and `NLS_LANG` only in
  the platform sections (Windows, macOS, Solaris). One consolidated section should list every variable Oratcl reads:
  `ORACLE_HOME`, `ORACLE_LIBRARY`, `ORACLE_SID`, `NLS_LANG` (the UTF-8 default of 5.0.2), `ORA_SUPPRESS_ERROR_URL`
  (`oraclient`), and the ones the test suite reads (`ORA_TEST_USER`, `ORA_TEST_PW`, `ORA_TEST_SERVER`,
  `ORA_TEST_THREADS`, `ORA_TEST_TAF_CONNECT`)
- [ ] **A tested-with table** (replaces the "Compatibility Matrix" idea): Oratcl version against Tcl version, Oracle
  client version and operating system, filled from the CHANGELOG results (5.0.1 and 5.0.2 on Linux x86-64 and arm64,
  Oracle Linux, macOS Intel and Apple Silicon, Windows) rather than from the old, sparsely filled 2017 table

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

- [ ] `OCIBindByName2` and `OCIDefineByPos2`: 64-bit (`sb8`) buffer lengths instead of
  `sb4`. `orabind` casts every length to `sb4`, and `orafetch`/`oracols` cap column sizes
  (`OratclDesc.size` is a `ub2`). This is the natural place to remove those limits, and it
  ties into the 16-bit size fields met while converting `orabind.c`
- [ ] `OCIStmtPrepare2` (with `OCIStmtRelease`): client-side statement caching, so a
  statement parsed in a loop is not parsed again. Changes the lifetime of the statement
  handle, so check `oraparse`, `oraclose` and the REF CURSOR handling first
- [ ] `OCILobWrite2`, `OCILobTrim2`, `OCILobErase2`, `OCILobWriteAppend2`: the 64-bit LOB
  calls. `oralob2` only reads today and the old `oralob` writes through the PL/SQL
  `DBMS_LOB` package; these are what an inline LOB write path (Story 8) would use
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
| `OCIBindByName`, `OCIDefineByPos` | `...2` (11g): 64-bit lengths | removes the `sb4` ceiling; Oratcl's column sizes are `ub2`/`ub4` | high | later, redesign lengths first |
| `OCIStmtPrepare` | `OCIStmtPrepare2` + `OCIStmtRelease` (10gR2) | client statement cache; changes handle lifetime in close, parse and REF CURSOR paths | high | later, opt-in |
| `OCISessionBegin` + `OCIServerAttach` | `OCISessionGet` / `OCISessionRelease` (9i) | session pools and caching; changes the logon model | high | later |
| PL/SQL `DBMS_LOB` writes in `oralob` | `OCILobWrite2`, `OCILobTrim2`, `OCILobErase2`, `OCILobWriteAppend2` | native LOB writes with 64-bit offsets | high | with Story 8 |
| `OCIAttrGet` / `OCIAttrSet` | no replacement; new attributes only | add only what a feature needs | medium | keep |
| (none) | `OCIPing` (10g) | liveness check, one round trip | medium | only if asked |
| (none) | `OCITypeByFullName` | object types | high | skip |

Suggested order for 5.0.2, smallest and safest first: (1) make `oradesc`/`oracols` name and describe the 26ai
`BOOLEAN`, `VECTOR` and `JSON` columns (`SQLT_BOL` 252, `SQLT_VEC` 127, `SQLT_JSON` 119), keeping the text fetch;
(2) tests for 26ai SQL that already works, each skipped on an older database; (3) reuse `OCIServerRelease2`'s text in
`orainfo server` (dropped, see above). Defer native boolean binds, vector and JSON representations, token login, statement caching and
64-bit binds, each of which changes semantics and needs its own design.

### Part B: Oracle 26ai database features

**Probed 2026-11-29** (Oracle 26ai `FREE`, Instant Client 23.26): a table with `BOOLEAN`,
`VECTOR(3, FLOAT32)` and `JSON` columns fetches without any change to Oratcl, as text:
`orafetch` returned `1 T {[1.5E+000,2.5E+000,3.5E+000]} {{"a":1,"b":[2,3]}}`. What is
missing is smaller: `oradesc` reports the type of all three as `UNKNOWN` (no entry for
type codes 252 `SQLT_BOL`, 127 `SQLT_VEC` and 119 `SQLT_JSON` in `Oratcl_Attributes`,
`generic/oratcl.c`), and for `VECTOR` and `JSON` it reports a size of `8200` and, for
`VECTOR`, a meaningless precision and scale. Test notes: a vector column cannot be created
in the `SYSTEM` tablespace (`ORA-43853`), so the test table needs `TABLESPACE USERS`; and a
`BOOLEAN` bind needs a boolean expression (`where :b = true`, not `where :b`).

Features that need driver work:

- [x] Type names and sizes in `oradesc`/`oracols` for `BOOLEAN`, `VECTOR` and `JSON`
  (`Oratcl_Attributes`), with tests — **done in 5.0.2**, and it also fixed a silent cut-off of a `VECTOR` or `JSON` value
  longer than 8200 bytes (see the CHANGELOG)
- [ ] Decide how `VECTOR` and `JSON` should be fetched and bound: as text (works today), or
  natively (a vector as a Tcl list of numbers through `OCI_ATTR_VECTOR_*`, JSON as binary
  `OSON`). Binding a vector from a Tcl list is the part that needs design
- [ ] `BOOLEAN` binds and fetches as a native type (`SQLT_BOL`) rather than as the text `T`/`F`
- [ ] Token-based login for Azure AD and OCI IAM OAuth2 (single sign-on): session attributes
  such as `OCI_ATTR_TOKEN` in `oralogon`, which is a new authentication path rather than a
  column type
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
ticket 112af76b09 asking for a 9.0.x backport; the `UnloadLibrary` patch is the best first new ticket.

- [ ] **Decide whether to contribute to Tcl.** Tcl is on Fossil: tickets go to https://core.tcl-lang.org/tcl/tktnew, not to
  GitHub pull requests. What was found when the reports were read against the 9.1.0 source, none of it Oratcl's:
  - the `Tcl_MutexLock` lazily-created-mutex race is **already fixed on Tcl trunk** (ticket 112af76b09, commit 2a5c8f5388,
    11 Nov 2026, acquire/release macros) and not in 9.1.0 or `core-9-0-branch`; a comment on that ticket could ask for a
    9.0.x backport;
  - `UnloadLibrary` (`generic/tclLoad.c`, 9.1.0 line 931) copies both reference counts into locals under `libraryMutex` and
    then tests the fields without the lock; testing the locals is a one-line fix, patch in the session files
    (`tcl-tclLoad-unload-refcount.patch`, against 9.1.0), a good first ticket;
  - the unlocked read of `PMutex.thread` in `PMutexLock` (`unix/tclUnixThrd.c:101`) is logically safe but a data race by the
    C standard (`volatile` is not atomic); a relaxed atomic access would fix it, but `pthread_t` is a pointer on macOS
    and an integer on Linux, so it needs care;
  - left alone as deliberate or idempotent: the dirty read of `numFree` in `GetBlocks` (documented in a comment) and the
    store to `tclStubsPtr` in `Tcl_InitStubs` (every thread stores the same value; the stubs library cannot use Tcl's
    atomic macros)

## Story 24: Oratcl 5.0.2

The next release. When it is cut, follow the [Release checklist](#release-checklist) at the end of this file. It
carries three existing stories and two items of its own:

- **Story 20** (thread safety for Tcl 9; done and removed from this file, see the CHANGELOG; its TAF items are Story 27 and its Tcl upstream notes are Story 23)
- **Story 21** (UTF-8 client character set by default; done and removed from this file, see the CHANGELOG)
- **Story 22** (newer OCI calls and 26ai features); it had to come after Story 21, because the client character set
  changes how text lengths are counted
- the two items below: deprecate `orabindexec` (removal is Story 26), and deploy the website from GitHub Actions
- **Story 30** (`LONG` truncation, a bug), fixed in 5.0.2

Story 21 and Story 22 change behavior visible to scripts, so record each change in the CHANGELOG, the Users Guide
"Upgrading to ..." section and the man page (CLAUDE.md), and decide whether the version is still 5.0.2 or becomes 5.1
once the scope is known (`orabindexec` is only deprecated here, so it does not change behavior; its removal is Story 26, for 5.1).

- [x] **Deprecate `orabindexec`** (decided 2026-12-01: deprecate in 5.0.2, remove in 5.1; see Story 26). It is a
  holdover from Oratcl 2.x, kept only as a stop gap between the old and the new syntax (`orabindexec $stm ?-commit?
  :name value ...` is `orabind` followed by `oraexec`). 5.0.2 changes no behavior: the man page and its HTML copies, the
  Users Guide (the command reference and "Upgrading to Oratcl 5.0.2") and the README command table say it is
  deprecated and give the replacement for each form.
- [x] **Deploy the website from GitHub Actions** (done 2026-12-01: the run on merge and a manual run both succeeded in about 30 seconds; the live PDF and `oratcl.html` were replaced) (this is what remained of the old Story 16: the site was published by
  hand with `doc/web/deploy.sh <user>`, which prompts for a SourceForge password). **Written and run 2026-12-01:**
  `.github/workflows/website.yml` builds the Users Guide PDF (`doc/guide2pdf.py`, version taken from `configure.in`)
  and runs `doc/web/deploy.sh` in its new unattended mode (`SFTP_IDENTITY` and `SFTP_KNOWN_HOSTS`: key login in sftp batch
  mode, SourceForge's host key pinned and checked against the maintainer's own `known_hosts`) when a release is published,
  when `doc/web/` or the guide changes on `main`, or by hand ("Run workflow"). It runs only in
  `toddhelfter/oratcl-sourceforge`. The CDN keeps a changed page or PDF for up to a day (`max-age=86400`). It was switched on with these steps (kept in case the key has to be replaced):
  1. make a key used for nothing else: `ssh-keygen -t ed25519 -N '' -C 'github-actions oratcl website' -f sf_deploy`
  2. add `sf_deploy.pub` at SourceForge: Account Settings, SSH Settings (it is an account key, with the access of your
     own login: SourceForge has no per-project deploy keys, so keep the secret to this one repository)
  3. add the secrets (from the repository, with `gh secret set SOURCEFORGE_SSH_KEY < sf_deploy` and
     `gh secret set SOURCEFORGE_USER`; the key never goes into the repository or a chat), then delete `sf_deploy` and
     `sf_deploy.pub` from the machine
  4. run it once by hand (Actions, Website, Run workflow) and check `oratcl.sourceforge.net`; SourceForge may take a few
     minutes to start accepting a new key
  - [x] one workflow file per job in `.github/workflows/` (`website.yml` now; the CI workflow, Story 31, will be `ci.yml`)

## Story 26: Oratcl 5.1

The release after 5.0.2. It removes what 5.0.2 deprecated, and carries what was deferred from 5.0.2; add to it as
more is deprecated or deferred. Follow the
[Release checklist](#release-checklist). It carries:

- **Story 8** (seamless/inline LOB handling), deferred from 5.0.2 on 2026-12-01; **Story 11** (learning from
  bagnongithub/oratcl) is its prior-art review and goes with it, and the `DBMS_LOB`/`OCILobWrite2` rows of Story 22's
  survey table are the write path it would use
- **Story 28** (the `oralob2 -table`/`-column` name checks) and **Story 29** (`Oratcl::utils` hardening), both split out
  of Story 8 on 2026-12-01
- **Story 27** (TAF, only if someone has a RAC) and **Story 13** (legacy Unix platforms) when they are decided
- the items below

- [ ] **Remove `orabindexec`.** It is a holdover from Oratcl 2.x, kept only as a stop gap between the old and the new
  syntax (`orabindexec $stm ?-commit? :name value ...` is `orabind` followed by `oraexec`). Nothing in Oratcl or its
  Tcl libraries calls it (`generic/orabindexec.c` is a thin wrapper around `Oratcl_Bind` and `Oratcl_Exec`).
  To do:
  - remove `generic/orabindexec.c`, its entry in the command table (`generic/oratcl.c`), the declaration in
    `generic/oratcl.h`, `configure.in`/`configure` (`TEA_ADD_SOURCES`), `LINT_FILES` in `Makefile.in`, and
    `tests/orabindexec.test` (and its line in `tests/all.tcl`), and the calls in `tests/oralong.test` and `tests/i18n.test`; keep the `orabind` + `oraexec` coverage, and check that
    the 26ai "first execute of a new SELECT" note in `tests/orabindexec.test` is still covered somewhere (the
    behavior is Oracle's, see CHANGELOG 5.0.1);
  - remove it from the man page and its HTML copies, and from the Users Guide (the command reference, the `bindsize`,
    `longsize` option text that names it, the `oralob` example near the end and the history note can stay as
    history), pointing at `orabind` + `oraexec` and `oraplexec` instead;
  - this is a **behavior change**: record it in the CHANGELOG, the Users Guide "Upgrading to ..." section and the man
    page (CLAUDE.md), with the replacement for each form (`orabindexec $s :a 1 :b 2` becomes `orabind $s :a 1 :b 2`
    then `oraexec $s`; `-commit` becomes `oraexec $s -commit`);
  - check the users in `ADOPTERS.md`, and any bug reports since 5.0.2, for use of the command before removing it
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

## Story 30: `orafetch` silently truncates LONG and LONG RAW (a bug; fixed in 5.0.2)

Split out of Story 8 on 2026-12-01: it is a bug, and the same kind Story 22 fixed for `VECTOR` and `JSON` in 5.0.2 (a value
that fills the buffer was cut off without a word), so it should be considered for 5.0.2 and not wait for the inline LOB
work.

- [ ] **`orafetch` truncates `LONG` and `LONG RAW` to `longsize` without saying so** (default 40960 bytes): found while
  answering whether LONG can be handled inline. It already can -- `orafetch` returns a LONG column like any other column, up
  to `longsize`, and the manual documents `longsize` as the maximum returned -- but a 100,000-character LONG came back as
  exactly 40,960 characters with no error or warning, so a caller cannot tell a cut value from a complete one. Keep the cap
  but report it (for example in `oramsg`), or fetch it piecewise (`OCI_DYNAMIC_FETCH`, as `Oratcl_LongRead` does in
  `generic/oralong.c`) so there is no limit. The piecewise *write* (`OCI_DATA_AT_EXEC` plus `OCIStmtSetPieceInfo`, as in
  `Oratcl_LongWrite`) is the part that would let `oralong` be replaced by plain `orabind`/`orafetch` (Story 8)
- [x] **The fix for 5.0.2, the same as `JSON` and `VECTOR` (implemented 2026-12-01):** `Oratcl_ColAlloc` already allocates a return-code array
  for every column (`col->rcodep`, passed to `OCIDefineByPos`), and OCI documents the column code `1406` ("fetched column
  value was truncated") for a value that does not fit (**not yet checked for a `LONG` on a live database**; if the code is
  not set, compare the returned length with `longsize`, as `JSON` does). Test it in `Oratcl_ColValue` and raise an error that names the column
  and says to raise `longsize` with `oraconfig`, as `JSON` and `VECTOR` do (`column DOC: the JSON document is not shorter
  than 10000 bytes; raise longsize with oraconfig`). That is a **behavior change** (a script that got a cut-off value
  silently now gets an error), so record it in the CHANGELOG, the Users Guide "Upgrading to Oratcl 5.0.2" section and the
  man page (CLAUDE.md). It needs a test against a `LONG` and a `LONG RAW` longer than `longsize`, and a check that
  `orafetch` with `fetchrows` greater than 1 reports the right column. The unlimited alternative (fetch piecewise, as
  `Oratcl_LongRead` does) is a larger change and stays in Story 8
- [x] Decided 2026-12-01: the error in 5.0.2; the unlimited piecewise fetch is Story 8 (5.1)
- [x] Verified 2026-12-01 against a live database (26ai Free, client 23.26): Oracle sets `1406` for a `LONG` and a `LONG RAW`, a
  `LONG RAW` is fetched as hex, a value of exactly `longsize` characters fits; `orafetch-4.1` to `4.4` fail without the fix and
  pass with it, and the whole suite passes (304 tests, 302 passed, 2 skipped, 0 failed)

## Story 31: Continuous integration on GitHub Actions (not tied to a release)

Everything that checks Oratcl is still run by hand, against a live Oracle database on the maintainer's machine. The only
workflow so far is `.github/workflows/website.yml` (Story 24); CI would be one more file, `.github/workflows/ci.yml`.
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
   server, the `gvenzl/oracle-free` container is enough (5.0.1 and the 5.0.2 work in progress both pass 285/294 with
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
7. **Website.** Publishing a release runs `.github/workflows/website.yml` (Story 24; once its key and secrets are set up),
   or `doc/web/deploy.sh <sourceforge-username>` by hand; the download
   links and version text in `doc/web/` are updated as part of the release commit. The CDN keeps the old PDF for up to a
   day.
