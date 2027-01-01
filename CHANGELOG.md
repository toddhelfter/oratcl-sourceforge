# Oratcl ChangeLog

> Converted from the original `ChangeLog` (2004-2026) and `ChangeLog.2003`
> (1993-2003) into a single Markdown file, most recent changes first. Entry
> text is otherwise preserved as written at the time.

## Unreleased

- **Behavior change (Story 44, 5.1):** `oraconfig $logon` now includes `autocommit`; `oraconfig $logon autocommit` reads it, and an additional Boolean sets the same per-connection mode as `oraautocom` (default off). Scripts comparing the complete logon option list must allow the new pair; scripts that expected this option to be rejected must be updated. The mode applies to existing statement handles, but setting it does not itself commit or roll back pending work. Table Wizard displays and refreshes the mode, while keeping its shared-connection Commit and Rollback controls available. Tested validation, connection isolation, interoperability, pending work, existing statements, async operations and multiple wizard windows with live Oracle, Tk and async mocks; 50 tests and `make lint` passed.
- **Story 29 complete (5.1):** Oratcl's GUI utilities are embedded from maintained Tcl source and available with `package require Oratcl`; Tk loads only when a GUI command is invoked. The separate `Oratcl::utils` package and legacy `logonBox` are removed, `::Oratcl::logonDialog` supports a custom image, and `oradesc --format table` replaces `prettyDesc`. The independently implemented `::Oratcl::tableWizard` browses and edits keyed tables using bound values and warns about shared transactions and autocommit. The embedded procedures do not retain source-file locations in tracebacks. GUI and headless behavior was tested, including a real Oracle login on WSL with Tk 9.1, a mock login on Raspberry Pi, and live wizard CRUD, stale-row, transaction and NLS checks. Observable changes and upgrade guidance are detailed below and in the Users Guide.
- **Behavior change (Story 29):** Table Wizard now skips window names already used by application windows or Tcl commands. Earlier 5.1 development builds could return an error and destroy an existing window, or replace a Tcl command. Use the returned window path rather than assuming a name; scripts that retried after a collision may no longer need to.
- **Behavior change (Story 29):** Table Wizard DATE and TIMESTAMP values now display and accept the session's `NLS_DATE_FORMAT` and `NLS_TIMESTAMP_FORMAT` instead of fixed formats with an era. Editing can lose components omitted by those formats; choose formats with the required precision before editing. Original values remain full-precision for row matching.
- **Behavior change (Story 29):** `package require Oratcl` now supplies `::Oratcl::tableWizard`, previously an unknown command. The embedded Tk table browser uses an existing logon, discovers primary keys, binds data, and offers explicit shared-connection Commit and Rollback controls. Tk loads on invocation; the wizard does not change autocommit. See the command reference for supported types, NLS handling and safety limits.
- **Behavior change (Story 29):** The separate `Oratcl::utils` package is removed. Replace `package require Oratcl::utils` with `package require Oratcl`; the logon dialog is embedded in Oratcl. The runtime package index and binary distributions no longer need a separate Tcl utility file.
- **Behavior change (Story 29):** `::Oratcl::logonDialog` now accepts `-async boolean`, previously an unknown option, and offers an asynchronous connection toggle. It defaults to off; when enabled, the dialog passes `-async` to `oralogon`.
- **Behavior change (Story 29):** `::Oratcl::utils::logonBox` is removed. Replace calls with `::Oratcl::logonDialog`, supplied by `package require Oratcl`.
- **Behavior change (Story 29):** `::Oratcl::logonDialog` accepts `--image path`, which the old `logonBox` rejected. Tk-supported image files replace the default logo and are scaled down to fit its 90-by-87-pixel area; invalid or unsupported files raise an error. JPEG support depends on the installed Tk image handlers; PNG is a portable alternative.
- **Behavior change (Story 29):** `package require Oratcl` now provides the embedded `::Oratcl::logonDialog`; Tk is loaded only when the dialog is invoked. Unlike the old `logonBox`, it rejects invalid options and concurrent dialogs, handles window closure and repeated use, no longer truncates edited usernames and passwords to 30 characters, clears the password on exit, and passes credentials to `oralogon` as data. It does not attempt the optional `topmost` command; the old internal `limitEntry` helper is removed and the logo image has a namespaced name.
- **Behavior change (Story 29):** `Oratcl::utils::prettyDesc`, which printed a formatted table description, is removed. Use `puts [oradesc $handle $table --format table]` instead; the option returns the description without printing it. Earlier 5.1 development builds used `-format sqlplus`; replace that with `--format table` (or `-format table`). The default `oradesc` result remains a structured list; its wrong-argument message now includes the option.
- **Internal refactor:** Moved column allocation, metadata, fetch conversion and `oracols` from `generic/oratcl.c` to `generic/oracols.c`. No intended behavior change.
- **OAuth2 interoperability (Story 22):** Verified `oralogon /@alias` using an Oracle Net token file and Keycloak on Oracle 26ai Free and Instant Client 23.26.4, without driver changes. SQL*Plus and Oratcl logged in over certificate-verified TLS; identity, role mapping and password login were checked. The Users Guide documents the isolated lab and its limitations. Licensing entitlement remains to be confirmed.
- **Header static analysis (Story 33):** Renamed four reserved include guards and parenthesized four negative OCI constants. `make lint` now includes Oratcl's own headers in its clang-tidy diagnostics while excluding Oracle and other third-party headers. The cumulative Linux warning total fell from 61,537 to 61,207; the remainder includes repeated third-party diagnostics. Verified the filter, `make lint`, a clean rebuild with identical machine-code disassembly before and after, and isolated constants and ping tests on Linux Instant Client 18.5 and 23.26.4. No runtime behavior changed.
- **Behavior change (async cancellation):** When both the interrupted OCI call and the first reset return ORA-01013, `orabreak` now attempts one recovery ping and another reset instead of immediately reporting the reset error. Interpreter cleanup uses the same recovery. This is best-effort, may flush queued OCI work, and can block without a deadline; it does not determine the outcome of an interrupted transaction. Other errors remain errors and failed recovery keeps the connection unavailable.
- **Behavior change:** `oraconfig` now accepts a logon handle, previously an error, to set or inspect the connection's `module`, `action` and `clientidentifier` tracing labels. Statement options are unchanged. Values are optional, can be cleared, and are validated against Oracle's byte limits before setting.
- **Oratcl 5.1 feature:** `oraping logon-handle` checks connection liveness with `OCIPing`. It returns 0 on success, raises a Tcl error on failure, and returns `OCI_STILL_EXECUTING` (-3123) while an async ping is pending. Warnings and Oracle errors are available through `oramsg`. A client without `OCIPing` is rejected explicitly.
- **Behavior change (async connections):** `oracommit` and `oraroll` return -3123 while pending rather than treating an incomplete OCI call as an error. Retry the same command with the same arguments until it completes. `orasql`, `orabindexec` and `oraplexec` likewise resume their pending step. Conflicting operations now raise `{ORATCL ASYNC_BUSY}`, including during fetch variable traces, and a changed retry raises `{ORATCL ASYNC_RETRY}`; diagnostics and cancellation remain available. `orabreak` also accepts a logon handle for a pending operation. Cancellation and internal metadata, LOB, LONG and logoff operations may synchronously wait on an async connection and can block.
- **Behavior change (Story 22, Oratcl 5.1):** `oraconfig` lists the new per-statement `nativeboolean` option, off by default. When enabled before a query is parsed, native Oracle BOOLEAN values are fetched as Tcl `1`/`0` instead of the client's legacy text representation; NULL still uses `nullvalue`. `orabind -boolean` explicitly binds Tcl Boolean values (or an empty string for SQL NULL) with `SQLT_BOL`; ordinary binds are unchanged. Native Boolean binds and array DML cannot be mixed. Oracle client and server support is required.
- **Oratcl 5.1 development:** The package and utility package versions are now 5.1; scripts requesting `-exact Oratcl 5.0.2` must request 5.1 when loading this build.
- **Behavior change (Story 26):** Ordinary `orabind` calls can add placeholders incrementally; values not rebound remain in use. Before executing SELECT, DML and anonymous PL/SQL, `oraexec` now detects missing binds and raises a Tcl error with `-errorcode {ORATCL MISSING_BIND}` and `oramsg rc` 1008 assigned by Oratcl. Previously Oracle normally reported ORA-01008, but a newly described SELECT could execute without reporting a missing bind. This also applies to `orabindexec` and `oraplexec`.
- **`orabindexec` will remain supported.** The 5.0.2 deprecation and planned 5.1 removal are reversed; HammerDB's Oracle trace converter generates calls to it. No command behavior changed.

## 2026-12-19

- **Users Guide reference (Story 14):** added an environment-variable reference based on the client loader, `oraclient`, `Oratcl::utils` and test suite, and a tested-configurations table based on the recorded 5.0.1 and 5.0.2 runs. Corrected the Windows and macOS client-loading instructions to match the current loader. No code or behavior changed.

## 2026-12-17  Todd Helfter <thelfter@gmail.com>

- `doc/web/` (`index.html`, `FAQ.html`, `oratcl.html`, `CHANGELOG.html`): the website says 5.0.2. Its version text and download links were still at 5.0.1, because the 5.0.2 release commit did not update them (step 7 of the release steps in TODO.md). `CHANGELOG.html` has a 5.0.2 summary, and the web man page's `package require -exact` example and version line match `doc/oratcl.html` again.

## 2026-12-01  Todd Helfter <thelfter@gmail.com>

- **Oratcl 5.0.2 released.** Summary (the detailed entries are below, newest first; the behavior changes that can affect a script are in the Users Guide, "Upgrading to Oratcl 5.0.2"):
  - **Thread safety for Tcl 9** (Story 20): the Oracle client library and the `OCI_*` table load once per process under a mutex, `OCI_THREADED` is always set, a shared error buffer is gone, `NLS_LANG` is read through the interpreter's `::env`; `tests/threads.test` runs 32 threads loading and 16 using the package. ThreadSanitizer, Helgrind, valgrind memcheck, AddressSanitizer and UBSan found nothing in Oratcl's own code.
  - **A UTF-8 client character set by default** (Story 21), and `oraconfig utfmode` and `unicode` are removed (a behavior change).
  - **Oracle 23ai and 26ai** (Story 22): `oradesc` and `oracols` name `BOOLEAN`, `VECTOR` and `JSON`; a `VECTOR` or `JSON` value longer than 8200 bytes is no longer silently cut off; a Users Guide section and `tests/sql26.test` say what works.
  - **`orafetch` raises an error for a `LONG` or `LONG RAW` longer than `longsize`** instead of silently cutting it (Story 30; a behavior change and a bug fix).
  - **TAF:** the failover callback's result is passed back to Oracle for an `OCI_FO_ERROR` event, and `::oratcl::codes` has the `OCI_FO_*` constants.
  - **`orabindexec` is deprecated** (use `orabind` then `oraexec`); it is removed in 5.1.
  - **Tested** against Oracle 26ai Free on Linux x86-64, Oracle Linux 8, Linux arm64 (Raspberry Pi 5), macOS (Apple Silicon and Intel) and Windows; the website is deployed from GitHub Actions.

- **Memory and undefined-behavior checks before 5.0.2 (TODO.md Story 23):** the whole suite (310 tests: 308 passed, 2 skipped, 0 failed, the same as without the tools) ran under valgrind memcheck, and again with Oratcl built with `-fsanitize=address,undefined` (Ubuntu 22.04, GCC 11, valgrind 3.18.1, Oracle 26ai Free, client 23.26). **memcheck found no invalid read or write, no use after free and no mismatched free in Oratcl; none of its 577 leak records (35 definite, 58 indirect, 484 possible, at exit) has an Oratcl function on its stack; and AddressSanitizer and UBSan reported nothing.** memcheck's 46 uninitialised-value reports (45 conditional jumps and one `write` of the packet sent by `OCIServerVersion`) are all inside Oracle's client libraries (`libclntsh`, `libnnz`, `legacy.so`), called from `OCIServerAttach` and the other logon calls, not Oratcl's memory. How: Tcl 9.1.0 built with `-DPURIFY` (`./configure --enable-symbols CFLAGS="-DPURIFY -g -O1"`), because Tcl's own block allocator hides overflows from valgrind; Oratcl built `-g -O1` against it; the suite run in one process, `tclsh9.1 tests/all.tcl -singleproc 1` (a child `tclsh` would not run under valgrind); `valgrind --tool=memcheck --leak-check=full --show-leak-kinds=definite,indirect,possible --num-callers=40` (about 15 minutes). For the sanitizers, `make CFLAGS_DEFAULT="-g -O1 -fsanitize=address,undefined" SHLIB_LD="gcc -shared -fsanitize=address,undefined"` and `LD_PRELOAD="libasan.so.6 libubsan.so.1" ASAN_OPTIONS=detect_leaks=0:verify_asan_link_order=0` (`tclsh` is not instrumented, so the runtimes are preloaded; the leak checker is off because Tcl keeps memory at exit).
- **Oracle 23ai and 26ai: tests and a Users Guide section (TODO.md Story 22)** (`tests/sql26.test` (new, 6 tests, registered in `tests/all.tcl`), `doc/Oratcl_Users_Guide_and_Reference.md`): the guide has a new section, "Oracle 23ai and 26ai", that says which of the new column types and SQL features work through Oratcl as they are (with an example each) and which are not supported yet (a vector as a Tcl list, native JSON, a native BOOLEAN bind, token login). `tests/sql26.test` runs `SELECT` without `FROM`, `GROUP BY` a column alias, a direct join in `UPDATE` and `DELETE`, a `BOOLEAN` bind compared with `TRUE`, and a SQL property graph query (SQL/PGQ); they are skipped on a database older than 23 (the graph test also without the `CREATE PROPERTY GRAPH` privilege). No code changed. Not done on purpose: `orainfo server` keeps `OCIServerVersion`, because `OCIServerRelease2` returns the text with an extra `Version 23.26.3.0.0` line.
- **The website is deployed from GitHub Actions (TODO.md Story 24)** (`.github/workflows/website.yml`, `doc/web/deploy.sh`): when a release is published, when `doc/web/` or the Users Guide changes on `main`, or by hand (Actions, Website, Run workflow), the workflow builds the Users Guide PDF with `doc/guide2pdf.py` and uploads `doc/web/` to SourceForge's Project Web with `deploy.sh`, which has a new unattended mode (`SFTP_IDENTITY`, `SFTP_KNOWN_HOSTS`: key login in sftp batch mode, SourceForge's host key pinned). It needs the repository secrets `SOURCEFORGE_USER` and `SOURCEFORGE_SSH_KEY` (a key made for it and registered in the SourceForge account's SSH settings). The manual `deploy.sh <user>` with a password works as before. The site's CDN still keeps a changed file for up to a day.
- **`orafetch`: a LONG or LONG RAW value longer than `longsize` is an error, not a silent cut-off (TODO.md Story 30; a behavior change, a bug fix)** (`generic/oratcl.c`, `tests/orafetch.test` (4 new tests), `doc/oratcl.n` and its HTML copies, `doc/Oratcl_Users_Guide_and_Reference.md`): `orafetch` fetched a `LONG` or `LONG RAW` into a buffer of `longsize` characters (40960 by default) and returned whatever fitted, so a 100,000 character `LONG` came back as 40,960 characters with no error and no way to tell it was cut. Oracle sets the column's return code to `ORA-01406` when it cuts a value; `Oratcl_ColValue` now checks it and raises `column V: the LONG value is longer than 40960 characters; raise longsize with oraconfig` (`LONG RAW` for a `LONG RAW`), the same as for a `JSON` document in 5.0.2. A value of exactly `longsize` characters still fits. A `LONG RAW` is fetched as hexadecimal text, so `longsize` counts two characters a byte. Scripts that fetch long values and relied on the cut-off must raise `longsize` (`oraconfig`); the guide's "Upgrading to Oratcl 5.0.2" section says so. Fetching without a limit (piecewise, `OCI_DYNAMIC_FETCH`) stays in Story 8 for 5.1.
- **`orabindexec` is deprecated (TODO.md Story 24); it will be removed in 5.1 (Story 26).** `doc/oratcl.n` and its HTML copies (`doc/oratcl.html`, `doc/web/oratcl.html`), `doc/Oratcl_Users_Guide_and_Reference.md` (the command reference and "Upgrading to Oratcl 5.0.2") and `README.md`: the command is only `orabind` followed by `oraexec` (`orabindexec $s :a 1 :b 2` becomes `orabind $s :a 1 :b 2` then `oraexec $s`; `-commit` becomes `oraexec $s -commit`). It works exactly as before in 5.0.2: no code changed, and it prints no warning.

## 2026-11-30  Todd Helfter <thelfter@gmail.com>

- **The test suite passes on Linux arm64 (Raspberry Pi 5, 8 GB, Debian 12 aarch64, GCC 12.2, Tcl 9.1.0 built from source with `Thread`, Oracle Instant Client 23.26.1 for Linux ARM (aarch64))**, against Oracle 26ai Free on the x86-64 Oracle Linux VM over the network (no database on the Pi): 300 tests, 298 passed, 2 skipped (`taf.test`, which needs a RAC service), 0 failed, no compiler warnings. It built with `./configure --with-tcl=$HOME/tcl91/lib --with-oracle-directory=$HOME/instantclient/instantclient_23_26 && make` and ran with `LD_LIBRARY_PATH` set to the client directory, so no change was needed for aarch64. This is the first non-x86 Linux run. A 32-bit Raspberry Pi OS (armhf) cannot be tested: Oracle ships no Instant Client for it.
- `TODO.md` (Story 13), `generic/oraexec.c`: HP-UX is end of support and no longer a target. A byte-order audit of every OCI call that writes through a pointer found no big-endian problem (details in Story 13); the one oddity, `OCI_ATTR_DML_ROW_OFFSET` (`ub4`) read into an `int` in the batch-error path of `oraexec`, is now a `ub4` (no change in behavior). The suite also passes when built with `-funsigned-char`, the `char` of arm64 Linux.
- `doc/Oratcl_Users_Guide_and_Reference.md`, `doc/web/index.html`: the macOS section gives the Intel `--with-tcl` path (`/usr/local/lib`, where Homebrew installs on Intel) next to the Apple Silicon one, says which Instant Client goes with which Mac (23.x for Apple Silicon, 19.16 for Intel, Oracle's last Intel release) and names both release zips (`Darwin-arm64`, `Darwin-x86_64`); the website says prebuilt 5.0.1 binaries exist for both. A `Oratcl501-Darwin-x86_64.zip` built on an Intel Mac was added to the 5.0.1 release.

## 2026-11-29  Todd Helfter <thelfter@gmail.com>

- **The test suite has now run on every platform (TODO.md Story 15)**, against Oracle 26ai Free: Linux (WSL2, client 23.26), Oracle Linux 8.10 (GCC 8.5, Tcl 9.0.3), macOS Apple Silicon (Tcl 9.1.0, client 23.26) and Intel (macOS 12, Tcl 9.1.0, Instant Client 19.16), and **Windows 11 (native Tcl 9.1.0, MinGW build, client 23.26)**. 5.0.1: 285 tests with 0 failed on Windows (276 passed, 9 skipped) and on Apple Silicon (283 passed, 2 skipped); Intel gave 276 passed and 2 failed, both tests that assumed a 23c-or-later client (fixed in 5.0.2, see above). 5.0.2 (300 tests): Windows 289 passed, 11 skipped, 0 failed (the skips are `client_unix` 6, `load_unix` 1, `taf.test` 2 and `threads.test` 2, which needs the `Thread` package that this Tcl build lacks), Intel 286 passed, 14 skipped, 0 failed. The Windows run needs no `make`: `tests/all.tcl` is plain Tcl and runs with `tclsh91 tests\all.tcl` from PowerShell. On Windows set `TCLLIBPATH` to the directory of the unpacked package (forward slashes) instead of using `-load`, because PowerShell 5.1 mangles an argument that contains spaces and brackets, and redirect with `cmd /c "... > out 2>&1"` (PowerShell's `*>` writes UTF-16).
- `README.md`: the command table listed neither `oraclient` (new in 5.0.1) nor `oralob2`, `oralob`, `oralong`, `oraldalist` or `orastmlist`; it does now.
- **Older Oracle clients (found with Instant Client 19.16 on an Intel Mac against 26ai Free)** (`tests/oraplexec.test`, `tests/oraclient.test`, `tests/types26.test`, docs): three tests assumed a 23ai-era client. `oraplexec-2.4` expected the error text *not* to equal its four lines, because a 23c or later client appends a `Help:` line; a 19c client does not, so it now compares the first four lines and passes either way. `oraclient-2.1` sets `suppresserrorurl` to true, which a client without `OCI_ATTR_SUPPRESS_ERROR_URL` refuses (as documented), so it needs the `helpurl` constraint like the other tests of that option. `types26.test` is skipped for a client older than 23: a 19c client describes a `VECTOR` column as a `CLOB` and fetches a `BOOLEAN` as `1`/`0`, so the new type names need a 23ai or later client (documented in the Users Guide). With 19.16, the 5.0.2 suite on macOS Intel runs 300 tests with 0 failed once these are fixed.
- **26ai column types (TODO.md Story 22)** (`generic/oratcl.c`, `generic/oratclInt.h`, `generic/oradefs.h`, `tests/types26.test` (new, registered in `tests/all.tcl`), docs): `oradesc` and `oracols` name `BOOLEAN` (type code 252), `VECTOR` (127) and `JSON` (119); they said `UNKNOWN`, with a size of 8200 and, for `VECTOR`, a meaningless precision and scale (2 and 4). The precision of a `VECTOR` is now its number of dimensions (`OCI_ATTR_VECTOR_DIMENSION`; `oracols precision` shows it) and the scale 0; `BOOLEAN` and `JSON` have none. **Behavior change, a bug fix: a `VECTOR` or `JSON` value longer than 8200 bytes was silently cut off** (a 1500 dimension `FLOAT32` vector came back as 8200 characters of invalid text, `[1.25E+000,...,9.3E+00`). A `VECTOR` is now fetched whole: the buffer is sized from `OCI_ATTR_VECTOR_MAX_STRING_SIZE` when the client reports it (23.26 returns 0) and otherwise from the dimensions and the format (17 bytes an element for `FLOAT32`, 25 for `FLOAT64`, 5 for `INT8`; a flexible vector uses `longsize`). A `JSON` document is fetched as text in `longsize` bytes (default 40960; Oracle reports no usable size), and a document or vector that fills the buffer is an error (`column DOC: the JSON document is not shorter than 10000 bytes; raise longsize with oraconfig`) because Oracle cuts it off without an indicator. `longsize` therefore also limits `JSON`. Not changed: they are still fetched as text, and a vector cannot be bound from a Tcl list (Story 22, driver work). Notes from testing: a `VECTOR` column cannot be in the `SYSTEM` tablespace (`ORA-43853`), a bind longer than 32767 bytes fails with `ORA-01460` in a SQL expression such as `json(:d)`, and `select :d from dual` describes as `VARCHAR2(2000)` (an existing quirk). `tests/types26.test` (6 tests) is skipped when the database lacks the types or a `USERS` tablespace.
- **Test suite fixes found on macOS (TODO.md Story 15)** (`Makefile.in`, `tests/all.tcl`, `tests/oralob.test`): the suite ran on macOS (Apple Silicon, Tcl 9.1 from Homebrew, Oracle 26ai Free in a container): 5.0.1 285 tests (283 passed, 2 skipped, 0 failed) and 5.0.2 294 tests (292 passed, 2 skipped, 0 failed). Fixed: `make test` set `TCL_LIBRARY` from `TCL_SRC_DIR`, which a packaged Tcl reports as its (deleted) build directory, so `package require tcltest` failed; `TCLSH_ENV` now asks the tclsh for `info library` when `$(TCL_SRC_DIR)/library` is missing; `oralob.test` read `sys.props$`, which needs a SYS grant, and now reads the public view `nls_database_parameters`; `tests/all.tcl` ignored tcltest's `-file` and `-notfile`, and now honors them (`make test TESTFLAGS='-file oralong.test'`). A test user needs `CREATE PUBLIC SYNONYM` and `DROP PUBLIC SYNONYM` for the public-synonym test in `oradesc.test`, which skips without them.
- **UTF-8 client character set by default (TODO.md Story 21)** (`generic/oralogon.c`, `generic/oraclient.c`, `generic/oratcl.c`, `generic/oratclTypes.h`, `generic/oradefs.h`, `generic/orabind.c`, `generic/oralong.c`, `generic/oraparse.c`, `generic/oraconfig.c`, `generic/oraopen.c`, `generic/oratclInt.h`, `tests/`, docs): **behavior change.** `oralogon` creates its OCI environment with `OCIEnvNlsCreate` and the character set AL32UTF8 when `NLS_LANG` is unset or names no character set (`AMERICAN_AMERICA`); an `NLS_LANG` that names one (`.AL32UTF8`, `AMERICAN_AMERICA.US7ASCII`) is used as it is. Before, the client fell back to US7ASCII, so `orabind $s :a "h\u00e9llo"` came back as `h??llo` unless the script set `NLS_LANG`. The choice uses `::env(NLS_LANG)` before the first logon and the value the client read at that logon afterwards (see `oraclient nls_lang`). **`oraconfig utfmode` and `oraconfig unicode` are removed** (an unknown option now): `utfmode` converted with the system encoding, which is wrong for a UTF-8 client, and `unicode` bound and fetched UTF-16 (deprecated since 5.0); with them go the UTF-8/system-encoding/UTF-16 conversions in `orabind`, `orafetch`, `oraparse` and `oralong` and the stderr deprecation notice of `oraconfig` (`fprintf(stderr, ...)`). Values now go to Oracle as the UTF-8 bytes Tcl holds. With an explicit non-UTF-8 `NLS_LANG` nothing is converted, so text outside ASCII is not stored correctly; the Users Guide says so. Checked live on 26ai: a `varchar2(10 char)` of ten accented characters (40 bytes) fetches whole (the column sizes come from OCI), a CLOB and an error message with non-ASCII text come back intact. `OCIEnvNlsCreate` is loaded like `OCIEnvCreate` and is now required. `tests/oraclient.test` 6.0 to 6.4 run a child `tclsh` with `NLS_LANG` unset, without a character set, `.AL32UTF8` and `US7ASCII`; `oraconfig-3.2` checks the removed options; `orabind-3.6` (unicode bind) is gone and `orafetch-3.4` is a plain UTF-8 round trip. The Makefile does not track header dependencies: after `generic/oratclInt.h` changed (two struct fields removed), only `make clean && make` gave a library that did not crash.
- **TAF failover callback** (`generic/oralogon.c`, `generic/oradefs.h`, `generic/oratcl.c`, `tests/taf.test`, `tests/codes.test`): the callback's result is now passed back to Oracle for an `OCI_FO_ERROR` event: returning `$::oratcl::codes(OCI_FO_RETRY)` (25410) asks the client to try the failover again, as the OCI documentation describes. Before, the callback always returned 0, so a script could not ask for a retry. Any other result still means no retry, so existing callbacks, which leave the value of their last command, behave as before. `::oratcl::codes` gains `OCI_FO_END`, `OCI_FO_ABORT`, `OCI_FO_REAUTH`, `OCI_FO_BEGIN`, `OCI_FO_ERROR`, `OCI_FO_NONE`, `OCI_FO_SESSION`, `OCI_FO_SELECT`, `OCI_FO_TXNAL` and `OCI_FO_RETRY`. **Not verified against RAC**: `tests/taf.test` (needs `ORA_TEST_TAF_CONNECT`, a connect string with `FAILOVER_MODE`, and skips otherwise) shows on a single instance 26ai database that the callback runs on the interpreter's own thread with the failover type and event, but there the failover begins and aborts; `taf-1.1` (set `ORA_TEST_TAF_COMPLETE=1`) expects the failover to finish and the fetch to reach the last row, for whoever can run it against RAC.
- `configure.in`, `configure`, `library/oratcl_utils.tcl`, `tests/`, `doc/oratcl.n`, `doc/oratcl.html`, `README.md`, `COPYRIGHT`, `doc/guide2pdf.py`: version bumped to 5.0.2 (`doc/web/` stayed at 5.0.1 until the release).
- Oratcl 5.0.2, thread safety for Tcl 9 (TODO.md Story 20). `generic/oratcl.c`: the Oracle client library is loaded and the process-wide `OCI_*` function table is filled in once per process, under a mutex (`Oratcl_LoadClient`). Before, every interpreter did it again with no lock, so two threads loading the package at the same time wrote the table while a third could be calling through it; the values written were the same, so it went unnoticed, but Helgrind (valgrind 3.18) reports a race on every `OCI_*` entry with the old code and none with the new. A failed load is not remembered, so a later interpreter can try again. `generic/oralogon.c`: every Oracle environment is created with `OCI_THREADED`; it used to depend on `TCL_THREADS`, which is always set for Tcl 9 (`--disable-threads` no longer changes anything for Oratcl). `generic/oraexec.c`: the buffer for array DML error text was `static`, so threads that failed an array DML at the same moment could overwrite each other's messages; it is now local to the call. `tests/threads.test` (new, registered in `tests/all.tcl`): 32 threads load the package at once, and 16 threads (`ORA_TEST_THREADS` sets the count; 100 was run) each log on, bind and fetch, fail a parse, fail an array DML and call `orainfo`, checking that every value and error is their own; a logon refused by the database listener (`ORA-12516` and its relatives) is retried. The races fixed here did not make the old code fail this test, so it guards against regressions rather than proving the fix. A second ThreadSanitizer run with Tcl 9.0.3 and 9.1.0 (and their `Thread` packages) also built with TSAN ran the whole suite (288 passed, 2 skipped, 0 failed): every warning (262 on 9.0.3, 242 on 9.1.0) is in Tcl's own sources (`PMutexLock`, the threaded allocator's `GetBlocks`, `Tcl_InitStubs`, `UnloadLibrary`), none in Oratcl. ThreadSanitizer (GCC 14, Oracle Linux 8) found 40 races in `Oratcl_LoadSymbols` in 5.0.1 when 8 threads load the package at once, none in 5.0.2, and `threads.test` ran clean under it with 4 and 8 threads. `generic/oraclient.c`: `NLS_LANG` is read through the interpreter's `::env` instead of `getenv`, which can race with another thread changing the process environment. Docs: the `-failovercallback` text (man pages, Users Guide) says which thread the callback runs on (the interpreter's own, checked on a live database) and that the retry has not been verified against RAC; threading rules in the Users Guide ("Multithreading") and the man page.

## 2026-11-29  Todd Helfter <thelfter@gmail.com>

- Release Oratcl 5.0.1: the 5.0 release predates the Oracle 26AI validation fixes.
- `generic/oratclInt.h`: `ORA_MSG_SIZE` raised from 1000 to 3072 (`OCI_ERROR_MAXMSG_SIZE2`) so Oracle 26AI error messages, which append a "Help: <url>" line, are not truncated.
- `generic/oraclient.c` (new), `generic/oralogon.c`, `generic/oratcl.c`, `generic/oratcl.h`, `generic/oratclExtern.h`, `generic/oradefs.h`, `configure.in`, `configure`, `Makefile.in`: **new `oraclient` command for the settings of the Oracle client library, which apply to the whole process** (they are not options of `oraconfig`, which belongs to a statement handle). `oraclient suppresserrorurl ?bool?` wraps `OCI_ATTR_SUPPRESS_ERROR_URL` to turn the 26AI "Help: <url>" line off or on. The OCI client applies it process-wide, so it affects every logon, not just the one used to set it; unlike the `oraconfig` option it replaces (never released), it needs no open statement handle, and `oralogon` applies it to each new environment before it attaches, so it also covers the errors of `oralogon` itself (ORA-01017 and the like). Setting it true raises a Tcl error if a logon is open and the client lacks the attribute. `oraclient nls_lang ?value?` gets or sets the `NLS_LANG` environment variable after checking its form (`language_territory.characterset`, each part optional; a character set alone needs its leading dot, as in `.AL32UTF8`). The Oracle client reads `NLS_LANG` once per process, when the first `oralogon` creates its environment (tested: a value set after the first logon is ignored by every later logon), so `oraclient nls_lang` raises an error for a different value once a logon has been made, instead of silently doing nothing; setting the value it already has is accepted. The client uses `NLS_LANG` from the environment by itself, so `oraclient` is needed only to set it; `oraclient nls_lang` returns the value the client will use or has used (the value it read at the first logon, even if the variable is changed afterwards). `oraclient suppresserrorurl` returns the script's choice or, if there is none, reflects `ORA_SUPPRESS_ERROR_URL`; a value set with `oraclient` takes precedence over the variable (an explicit attribute overrides it, tested). The settings are kept under a mutex because every interpreter of the process shares them. `oraconfig` no longer has a `suppresserrorurl` option.
- `generic/oraconfig.c`: restructured around a single option table (`configOpts`) that drives reading, validation and setting. Fixes: `nullvalue` no longer leaks the previous value and now holds a proper reference; a multi-option `oraconfig` call validates every value before applying any, so a bad value leaves the statement unchanged; error messages now name the option and the allowed range (`oraconfig: option numbsize: expected integer between 1 and 4000 but got "abc"`). Behavior change: option names must now be given in full (`TCL_EXACT`); abbreviations such as `lobp` are rejected. Removed a dead `#if 0` bindsize check.
- `generic/oratcl.c`, `generic/oratclExtern.h`: `Oratcl_ErrorMsg` takes `const char *` message arguments.
- `generic/oralogon.c`, `generic/oralogoff.c`, `generic/oratcl.c`: fixes found by static analysis and review. `oralogon` matched options against `objv[2]` instead of `objv[i]`, so only the first option after the connect string was recognized and `-failovercallback` could read past the end of the argument list; all options are now parsed before any OCI call and `-failovercallback` without a procedure name is an error. The password copy was zeroed with `memset` right before `ckfree`, which the optimizer removes at `-O2`, so credentials were left in freed memory; it is now scrubbed with a non-elidable loop. A failed logon after a successful attach (for example a wrong password) skipped `OCI_ServerDetach` because the `attached` flag was set on the wrong branch. `memset(NULL, ...)` on the no-argument path, an unfreed error buffer in `Oratcl_LogFree`, and `sprintf` replaced by `snprintf`.
- `generic/oraautocom.c`, `generic/oracommit.c`, `generic/oraroll.c`, `generic/oraclose.c`: `oraautocom` now rejects an invalid boolean with the standard Tcl error; before, the result of `Tcl_GetBooleanFromObj` was ignored and an uninitialized value was stored as the logon's autocommit setting (so a typo such as `onn` could silently change it) while returning success. Its usage message no longer echoes the handle. `oracommit` and `oraroll` no longer leak the logon's error buffer. All four conform to the project style and are in `LINT_FILES`. `tests/oracommit.test`: tests for these, including that autocommit is per logon.
- `generic/oraplexec.c`, `generic/orabreak.c`, `generic/orasql.c`, `generic/orabindexec.c`: `orabindexec` called with too few arguments released argument references it had never taken, which freed the caller's objects and segfaulted after enough repetitions; `orasql ... -commit` ran the commit even when the statement had failed and the commit's `0` replaced the Oracle error message, and now commits only after a successful execute and returns the commit's own result; usage errors no longer echo the handle; `orabreak` no longer leaks the statement's error buffer. All four conform to the project style and are in `LINT_FILES`.
- `tests/orabindexec.test`: restored; it had failed to load, and so run no tests, since the 26AI skip change. `tests/all.tcl`: a test file that fails to load, or one with failing tests, is now reported at the end and makes `make test` exit non-zero. New tests in `orasql.test`, `orabindexec.test` and `oraplexec.test`.
- `generic/oraopen.c`, `generic/oraparse.c`, `generic/oramsg.c`, `generic/orafetch.c`: `oraopen` no longer frees a partly initialized statement when handle allocation fails and now initializes every field of a new statement (`iters` was left uninitialized); `orafetch` now raises an error when `-datavariable`, `-dataarray` or `-command` is given without a value (it was silently ignored) and releases the earlier reference when an option is repeated; `oramsg` and `oraparse` usage errors no longer echo the user's arguments; `oraparse` and `orafetch` no longer leak the statement's error buffer. All four conform to the project style and are in `LINT_FILES`; new tests in `oramsg.test`, `oraparse.test` and `orafetch.test`.
- `generic/oramsg.c`, `doc/oratcl.n`, `doc/oratcl.html`, `doc/Oratcl_Users_Guide_and_Reference.md`: **behavior change.** `oramsg` now sets its result instead of appending to the interpreter's result list. Before, every value was wrapped in a one-element list, so an error message containing spaces came back in braces (`{ORA-00942: ...}`) and `oramsg $stm all` was a list holding the list of values. Each option now returns the plain value and `all` returns a flat list of seven values (`rc error rows peo ocicode sqltype arraydml_errors`), as the man page always said. Numeric options are unchanged. Scripts that unwrapped the result with `lindex` (for example `lindex [oramsg $stm error] 0`) must drop that call. Docs updated, including the `all` format, which had omitted `arraydml_errors`. Tests that tolerated or encoded the braces (`oramsg.test`, `oraplexec.test`, `oradesc.test`) now assert the real contract; `oraplexec-2.2` previously asserted two strings were not equal and could only pass.
- `doc/Oratcl_Users_Guide_and_Reference.md`: new "Upgrading to Oratcl 5.0.1" section, after the Release History, listing the behavior changes that can affect existing scripts (`oramsg`, `oralogon`, `oraconfig`, `oraautocom`, `orafetch`, `orasql -commit`, usage message text); 5.0 and 5.0.1 added to the version list. `CLAUDE.md`: rule that behavior changes are documented in the CHANGELOG, the Users Guide upgrade section and the man page.
- `generic/oraexec.c`, `generic/oraclose.c`, `generic/oraparse.c`: closing a REF CURSOR handle that was bound to a pending PL/SQL block, then running the block, no longer crashes Tcl: `oraclose` clears the binding and `oraexec` reports `oraexec: the REF CURSOR handle bound to :c was closed; parse and bind the statement again`. Array DML: each error entry from `oramsg arraydml_errors` is now the message text itself (it was a 3072-character string padded with NULs and stale bytes); a statement handle returns to ordinary mode when a new statement is parsed on it (it stayed in array DML mode, so an ordinary statement that failed reported `ORA-24381` instead of its real error); the errors of an earlier execute are no longer reported again and no longer leak. An array DML execute that fails without batch errors now reports the error. The usage message no longer echoes the handle, and the statement's error buffer is no longer leaked. `oraexec.c` conforms to the project style and is in `LINT_FILES`; new tests in `arraydml.test` and `oraexec.test`.
- `generic/oralob2.c`, `generic/oratclExtern.h`: `oralob2 read` was broken for both LOB types. A CLOB was silently truncated to about `lobpsize/4` characters (2,500 by default) because the read loop ended after one `OCILobRead2` call, and every BLOB read failed with `ORA-24801` because the read amounts were set for a character LOB. It now reads in chunks from the offset where the last call stopped until the whole LOB is read, counting bytes for a BLOB and characters for a CLOB, and verifies multi-byte data at buffer sizes down to one character. **Behavior changes:** `-table` and `-column` are pasted into the SELECT, so they are now checked (`Oratcl_IsSqlName`, declared in `oratclExtern.h` for `oralob.c` to use): plain or double-quoted names only, with an optional `owner.` on `-table`; an option with no value, a `-datavariable` that names an array, and a rowid that matches no row are errors; a NULL LOB returns 0. Also: the buffer is allocated with `Tcl_AttemptAlloc` so a huge `lobpsize` is an error instead of a panic. New `tests/oralob2.test` (9 tests; `oralob2` had none), registered in `tests/all.tcl`; `oralob2.c` conforms to the project style and is in `LINT_FILES`.
- `generic/oradesc.c`, `tests/oradesc.test`: `oradesc` with only a logon handle (no table name) crashed Tcl; it now reports `wrong # args` (and `Tcl_WrongNumArgs` no longer repeats the arguments). Two synonyms that pointed at each other made `oradesc` loop forever; the chain is now followed for at most 32 synonyms and then fails with `ORA-01775: looping chain of synonyms`. A synonym chain is rebuilt with each part double-quoted, so a synonym whose target has a mixed-case name is found instead of folded to upper case, and a synonym of a view now works. `oramsg` after `oradesc` held the messages of every failed attempt (the table lookup that fails before a view or synonym is found), concatenated; it now reports only the final call. **Behavior change:** `oradesc` with extra arguments is an error. The describe code is now split into small helpers, uses `snprintf` instead of temporary Tcl objects for numbers, and frees the type-name string and column name on every exit. 12 new tests in `tests/oradesc.test` (21 in all); `oradesc.c` conforms to the project style and is in `LINT_FILES`.
- `generic/orabind.c`, `tests/orabind.test`, `tests/arraydml.test`, `tests/oraplexec.test`: `orabind` rewritten from one 450-line function into small helpers. Bugs fixed: rebinding a value longer than the statement's `bindsize` wrote past the end of the buffer and crashed Tcl (a first bind was checked, a rebind was not); the check that a REF CURSOR belongs to the same logon handle compared the statement's logon handle with itself, so a cursor from another connection was accepted; `-arraydml` was refused for `DELETE` and `MERGE` and, when refused, left the statement in array mode so every later `orabind` on it failed too; a second `orabind -arraydml` on the same statement was silently ignored, so `oraexec` ran the first lists again (a batch of rows inserted twice); a `:varname` with no value, and a rebind of a name that was never bound, were silently ignored; after a failed bind, the buffers Oracle still pointed at were freed; the `unicode` option bound the value through `Tcl_GetUnicodeFromObj`, which is 32 bits per character in Tcl 9 while Oracle expects 16, so only the first character arrived (it now converts with `Tcl_UtfToChar16DString`); the `bindsize` memory is allocated with `Tcl_AttemptAlloc`, so a huge `bindsize` is an error instead of a panic. **Behavior changes:** a name with no value, and a rebind of a name that the first call did not bind, are now errors (`wrong # args` and `was not bound by the first orabind`); a value that is too large says `bind value for :name is too large for bindsize` and no longer prints the whole value; `-arraydml` is accepted for `DELETE` and `MERGE`. 7 new `orabind` tests and 4 new `arraydml` tests; the `oraplexec` tests that passed a trailing name with no value now omit it; `orabind.c` conforms to the project style and is in `LINT_FILES`.
- `generic/oralob.c`, `tests/oralob.test`: `oralob.c` holds the Tcl `oralob` procedures as C string literals (the old generator `library/oralob2c.tcl` no longer matches it), so the fixes are made in those strings. `oralob alloc` reported `can't read "stm": no such variable` instead of the Oracle error, because its error paths used a variable that does not exist there; `oralob compare` of two lobs of different length without `-length` returned 0 (equal), because the length of the second lob was taken from the first; `oralob substr` on a lob handle that is not open fell through to an array-element error; `oralob trim` without `-length` silently trimmed the LOB to zero length (the manual says `-length` is required); `oralob write` and `oralob substr` left the statement's `bindsize` changed after an error; `oralob read` looped forever if a read returned no data; the `instr` result used an unbraced `expr`; and a duplicate `clob_read` template was removed. The table name was already refused unless Oracle could describe it, but Oracle accepts a comment or whitespace around a name and the text is pasted into a PL/SQL block, so it is now also checked against the same plain-name rule as `oralob2`. **Behavior changes:** `-table` must be a plain or double-quoted name, optionally `owner.`-qualified (a database link, alias, comment or surrounding space is an error); an option that a sub-command does not know, or a word that is not an option, is an error; `-datavariable` is required for `read`, `substr`, `write` and `writeappend`; `trim` requires `-length`. 10 new tests in `tests/oralob.test` (40 in all). `oralob.c` is deliberately not in `LINT_FILES`: it is string data, not C.
- `generic/orainfo.c`, `tests/orainfo.test`: `orainfo` rewritten as one small function per option, with the 62 NLS items in one table instead of three parallel lists (an enum, a name list and a `switch`). `orainfo release` and the numeric `nlsgetinfo` items (`NLS_CHARSET_MAXBYTESZ`, `NLS_CHARSET_FIXEDWIDTH`) passed the address of a *pointer* as the output variable and read the pointer back as the number, which only worked on a little-endian machine; `nlsgetinfo` ignored the OCI return code, so a failed call returned whatever was in an uninitialized buffer; `orainfo status` ignored its return code; `orainfo server`/`release`/`client` formatted into a `static` buffer shared by every thread (now local, one of the two buffers Story 20 listed); `orainfo server` and `release` re-initialized the logon handle's error string, leaking its memory; and the `wrong # args` text repeated the arguments you passed (`orainfo nlsgetinfo oratcl0 lda_handle nls_parameter`). `orainfo release` now calls `OCIServerRelease2` (Oracle client 18c and later; `OCIServerRelease` is still used by older clients), which reports the full version `23.26.3.0.0` where `OCIServerRelease` said `23.0.0.0.0`, decoded with the `OCI_SERVER_RELEASE_*` macros (added to `oradefs.h`; they handle both the old and the 18c encoding). **Behavior changes:** `orainfo release` returns the full version on an 18c or later client (`23.26.3.0.0`, not `23.0.0.0.0`); every `orainfo` option, `oraldalist` and `orastmlist` now rejects extra arguments (before they were ignored); `nlsgetinfo` returns the Oracle error if the call fails; `orainfo client` is an error, not `0.0.0.0.0`, when the Oracle client has no `OCIClientVersion`. The man page and its HTML copies now describe `orainfo release`. 10 new tests in `tests/orainfo.test` (15 in all); `orainfo.c` conforms to the project style and is in `LINT_FILES`.
- `generic/oralong.c`, `tests/oralong.test`: `oralong` is Tcl procedures held as C strings plus two C functions, `Oratcl_LongRead` and `Oratcl_LongWrite` (the piecewise OCI calls); the Tcl source is kept as data between `clang-format off`/`on` markers so the file can be formatted and linted. **Security: `-rowid` was pasted into the SQL as `where rowid = '%s'` without any check**, so `oralong write $h` with a rowid of `x' or '1'='1` updated every row of the table (and a read returned another row); the rowid must now look like a ROWID, and `-table` is checked against the same plain-name rule as `oralob2` (Oracle accepts a comment or whitespace around a name, so `oralob`/`oralong` had only relied on `oradesc` to refuse bad table names). Reading an empty LONG failed with `ORA-01405` (an empty value is stored as NULL), and every successful read left `ORA-03130` in `oramsg` (the `NEED_DATA` return code was treated as an error and its text appended once per piece); a read of a row that does not exist returned an empty error message; `oralong read` and `write` reported `oramsg: handle oralong.0 not valid` instead of the real error, because they passed the LONG handle where a statement handle is needed; `longpsize` 0 made a read loop forever; `longwrite` crashed Tcl when the variable did not exist; the result of storing into `-datavariable` was ignored; the piece buffer is allocated with `Tcl_AttemptAlloc` so a huge `longpsize` is an error instead of a panic; `Tcl_DStringInit` on the statement and logon error strings leaked them; and the `wrong # args` text of `longread`/`longwrite` omitted `data_type` and repeated the arguments. **Behavior changes:** `-rowid` and `-table` are validated; unknown options are errors; `-datavariable` is required for `read` and `write`; a write that changes no row is an error; an empty LONG reads as the empty string instead of failing. 9 new tests in `tests/oralong.test` (15 in all); `oralong.c` conforms to the project style and is in `LINT_FILES`.
- `generic/oratcl.c`, `tests/load.test`, `tests/startup.tcl` (part 1 of 2: the setup and lifecycle code; the column code follows in the next change): `package require Oratcl` returned an **empty error message** when the Oracle client library could not be loaded (with `ORACLE_LIBRARY` pointing at a missing file), and `can't read "env(ORACLE_HOME)": no such variable` (leaking a buffer) when neither variable was set; the error now says what was tried and what the loader reported. When `ORACLE_LIBRARY` is not set Oratcl now also tries `$ORACLE_HOME/libclntsh` (the Instant Client layout) and `libclntsh` from the system library search path, so Instant Client works with only `ORACLE_HOME` or `LD_LIBRARY_PATH` set. The check for a missing OCI function tested `OCIInitialize`, which Oratcl never calls; it now checks every function that is called without a NULL check and names the one that is missing. The results of `Oralob_Init` and `Oralong_Init` were ignored, so a failure to evaluate their Tcl source left the package loaded without `oralob`/`oralong`. **`Oratcl_Checkerr` wrote one byte before its buffer** (`errstr[strlen(errstr) - 1] = '\0'`) whenever Oracle returned an empty message, and always removed the last character even when it was not a newline; it now removes only trailing newlines, and uses a stack buffer instead of a `ckalloc` per call. `Oratcl_ColAlloc` sized its three arrays with `sizeof` of the *pointer* (4 times too large), left rows after the first uninitialized, and had empty `if` bodies where it checked for a failed allocation (it now returns NULL after cleaning up); `Oratcl_ColFree` tested the address of a LOB locator slot (always true) instead of the locator, so a never-filled slot was passed to `OCIDescriptorFree`. `Oratcl_Init` is now a table of commands and one of the `::oratcl::codes` constants instead of 200 lines of repeated calls (the same 52 commands and 7 codes). `tests/startup.tcl` exited with status 0 when `oratcl___tests` existed and stdin was closed, so `make test` reported success although no test had run; it now exits 1. **Behavior change:** the Oracle client library is found in more places when `ORACLE_LIBRARY` is not set. 1 new test in `tests/load.test`.
- `generic/oratcl.c`, `tests/orafetch.test`, `Makefile.in` (part 2 of 2: the column code; `oratcl.c` is complete and now in `LINT_FILES`, so every source file conforms except `oralob.c`, which is Tcl source in C strings): **`BINARY_FLOAT` and `BINARY_DOUBLE` values were silently truncated** by `orafetch` (`1.5` came back as `1.5E`), because the buffer was sized from the 4- and 8-byte storage size instead of the text length; **a BLOB fetched with `orafetch` lost its data at the first NUL byte** (a value starting with a NUL came back empty) because it was built with `strlen`, and is now returned as binary; the deprecated `unicode` option returned half of every value under Tcl 9 (and the bind side only the first character) because Oracle's 16-bit `utext` was read as Tcl's 32-bit `Tcl_UniChar`; it now converts with `Tcl_Char16ToUtfDString`; `Oratcl_ColAppend` leaked the result list and the LOB buffer on every error and set no message (`orafetch` raised an error with empty text, `oraexec` ignored all codes but -1); it now returns 0 or -1 with the message set, and a failure to store into `-datavariable`/`-dataarray` (for example a name that is an array) is reported instead of ignored; `Oratcl_ColDescribe` allocated the LOB locator slots without zeroing them and a failed descriptor allocation freed garbage and leaked what had been made, and every early return leaked the column list; the buffer size `(longsize + 1) * fetchrows` was computed in `int` and could overflow (it is now checked and reported); `Oratcl_Cols` built its result in the interpreter's shared result object (it now builds a new list). **Behavior changes:** `orafetch` returns a BLOB column as its exact bytes; `BINARY_FLOAT`/`BINARY_DOUBLE` are returned whole; `-datavariable` naming an array is an error; a column that needs more than `INT_MAX` bytes per row, or more memory than can be allocated, is an error naming the column. 6 new tests in `tests/orafetch.test` (11 in all); `oratcl.c` conforms to the project style and is in `LINT_FILES`.
- `configure.in`, `configure`: the build now uses `-Wall -Wextra` with GCC (it was `-Wall`), since every source file compiles without a warning under it; any other compiler is unchanged. `configure` was edited by hand with the same text as `configure.in`, to avoid rewriting it with a different Autoconf version.
- `generic/*.c`, `generic/oratclTypes.h`: code-style clean-up that does not change behavior. `const` replaces the `CONST` macro in every Oratcl source and header (56 uses; machine code verified identical for all 23 files; `oratypes.h`, Oracle's own header, still defines `CONST`). A plain `return` replaces `goto common_exit` in `oraautocom.c`, `orabreak.c`, `oraclose.c`, `oracommit.c`, `oraexec.c`, `oralogoff.c`, `oraroll.c` and `orasql.c`, where the label only returned; the remaining gotos each jump to a label that releases something. `Tcl_WrongNumArgs` in `oralogoff.c` and `oralogon.c` no longer passes `objc` (the message was already correct because the check fires only when `objc` is 1).
- `library/oralob.tcl`, `library/oralong.tcl`, `library/oralob2c.tcl`, `library/oralong2c.tcl`, `generic/oralob.c`: removed the four stale files. The two generators targeted `tclsh8.4` and `$HOME/work/oratcl-head` and produced an older C layout than `oralob.c` and `oralong.c` have now, and `oralob.tcl` had no `writeappend`, so the C files had long been maintained by hand; nothing built, installed or documented the Tcl files. The `::oratcl::oralob(script)` variable that named the generator is gone with them. The Tcl source of `oralob` and `oralong` now lives only in `generic/oralob.c` and `generic/oralong.c`.
- `.clang-format`, `.clang-tidy`, `Makefile.in` (`make lint`): project style (4 spaces, no tabs) and static-analysis configuration; `oraconfig.c`, `oralogon.c`, `oralogoff.c`, `oraautocom.c`, `oraclose.c`, `oracommit.c`, `oraroll.c`, `oraplexec.c`, `orabreak.c`, `orasql.c`, `orabindexec.c`, `oraopen.c`, `oraparse.c`, `oramsg.c`, `orafetch.c`, `oraexec.c`, `oralob2.c`, `oradesc.c`, `orabind.c`, `orainfo.c`, `oralong.c` and `oratcl.c` conform and are in `LINT_FILES`.
- `tests/oraconfig.test` (new, registered in `tests/all.tcl`): tests for oraconfig. `tests/oraclient.test` (new, 16 tests, registered in `tests/all.tcl`): the `oraclient` options, including `suppresserrorurl` on open connections and on a failed logon and `nls_lang` before and after the first logon (in a new process). `tests/oralogon.test`: tests for option parsing and repeated failed logons.
- `generic/oradefs.h`: audited against the Oracle Client 23.26 SDK headers: 561 of 573 `OCI*` macros match; `OCI_HTYPE_LAST`, `OCI_DTYPE_LAST`, `OCI_NON_BLOCKING` and `OCI_DIRPATH_INPUT_UNKNOWN` differ and five (`OCI_CACHE`, `OCI_NO_CACHE`, `OCI_KEEP_FETCH_STATE`, `OCI_STMT_SCROLLABLE_READONLY`, `OCI_ATTR_NO_CACHE`) are gone, but Oratcl's C code uses none of them, so no change was needed.
- `tests/orabindexec.test`, `tests/oradesc.test`, `tests/oraparse.test`: fixes for Oracle 23c / 26AI behavior changes. `orabindexec-1.4` and `-1.5` (too few bind values) are no longer skipped: on 26AI the first execute of a freshly parsed SELECT with a placeholder left unbound returns success instead of `ORA-01008` (a plain OCI program that describes the statement first behaves the same, so this is Oracle's behavior, not Oratcl's); every later execute raises the error. The tests now run the statement once with all values bound before the run with one missing.
- `generic/orabind.c`, `generic/oratcl.c`, `generic/oralong.c`, `generic/orafetch.c`, `generic/oraexec.c`, `generic/oralob.c`: details of the 5.0.1 code review that are not stated above. `OCI_ATTR_MAXDATA_SIZE` was set from a `ub2`, which truncated a `bindsize` above 32 K (it is a `ub4`); `arg_pcp_len` was read uninitialized in array mode; a dead `Tcl_DecrRefCount` in the array callback would have been a double free (the column already releases the list); `orafetch` silently ignored `-datavariable`, `-dataarray` or `-command` given with no value and leaked the earlier reference when one was repeated; `oraexec` array DML: the batch-error handle must be allocated before `OCI_ParamGet` fills it in (`arraydml-2.1` guards it); `oralob alloc` was checked for the PL/SQL injection first suspected and is not exploitable (every attempt was refused by `oradesc`), only tightened as described above; `Oratcl_ColDescribe` now zeroes the LOB locator slots, takes ownership only after the allocation loop, and no longer leaks the column list on an early return, and `(longsize + 1) * fetchrows` is computed in a wide type (a large `longsize` with a large `fetchrows` under-allocated the buffer); `Oratcl_Cols` no longer appends to the interpreter's shared result object. Checked and found correct, no change: the piece arithmetic of `oralong write` at every size around 1, 2 and 3 pieces (LONG and LONG RAW); multi-byte CLOBs larger than `lobpsize`, and LOB columns with `fetchrows` 5; the column descriptors of `oradesc` do not leak (RSS flat over 8000 describes of a 100-column table). Not changed: `oracols $stm` without an option returns the names only, and `orafetch` still truncates a `LONG` to `longsize` without saying so (tracked in TODO.md, Story 8).
- `Makefile.in`, `doc/Oratcl_Users_Guide_and_Reference.md`: new `make package [PLATFORM=name]` target that builds the prebuilt-binary zip (`Oratcl501-<platform>.zip`) from the library, `pkgIndex.tcl`, `oratcl_utils.tcl` (the `Oratcl::utils` package), `license.terms` and `README.md`, and stops if one of them is missing, so the zip is no longer assembled by hand. The Users Guide's macOS section never ran `make install` or mentioned `oratcl_utils.tcl`; it now does, and describes the zip; the Windows section names `tcl9Oratcl501.dll`. The 5.0 zips were checked and were not missing `oratcl_utils.tcl`.
- `README`, `Makefile.in`: removed the old plain-text `README` (a 3.x-era file that described Oratcl 3 and pointed at 1997 book sources); `README.md` is the only README, and `make dist` now copies just that. `README.md` now says 5.0.1.
- `tests/oramsg.test`: new tests; error matching tolerates a missing `ORA-` prefix and brace wrapping.
- `doc/oratcl.n`, `doc/oratcl.html`, `doc/Oratcl_Users_Guide_and_Reference.md`: document `oraclient` (`suppresserrorurl` and `nls_lang`).
- **Oracle 26AI validation** (the work behind this release): the live-database suite was run against a 26AI server (`FREE`) with the 23.26 Instant Client, which is forward-compatible, so no new client was needed. The 26AI changes that broke tests were wording and codes, not Oratcl: `oradesc-2.0`/`2.1` match the capitalized `Object` text (glob, with a trailing `*` for the `Help:` line); `oraparse-2.1` was split into `oraparse-2.1`/`2.2`, each asserting only a return code of 1 and an `ORA-*` message, because 26AI reports `ORA-03048` where 23c said `ORA-00933` for the same SQL (the `catch` wrapping and its `# TMH` comment were already stale, since `oraparse` returns `TCL_ERROR` directly); `tests/oramsg.test` (new) checks that `rc`, `error` and `all` agree with each other without pinning any code. `generic/oradefs.h` was compared with the 23.26 SDK headers, as listed above. `doc/FAQ.html` has no compatibility matrix, so only `doc/web/FAQ.html` changed.
- `doc/web/` (new), `doc/web/deploy.sh`: the `oratcl.sourceforge.net` project website is now version controlled. It was pulled from the server (`manpage.html` became `oratcl.html`, `changelog.html` became `CHANGELOG.html`, the PDF was renamed to match), redesigned (HTML5/CSS, widescreen and mobile layout, a viewport tag, dead links fixed, SourceForge Tickets and the GitHub repository linked), and updated for 5.0 and then 5.0.1. `deploy.sh <user>` publishes it by `sftp` to `/home/project-web/oratcl/htdocs` and removes the stale old files; it is still a manual step per release.
- `doc/web/FAQ.html`: add a 26ai column to the version compatibility table.
- `doc/web/CHANGELOG.html`: add a 5.0.1 summary.
- `teapot.txt`: no longer tracked; it is generated by configure from `teapot.txt.in`.
- `configure.in`, `configure`, `library/oratcl_utils.tcl`, `tests/`, `doc/oratcl.n`, `doc/oratcl.html`, `README.md`, `COPYRIGHT`: version bumped to 5.0.1.

## 2026-10-17  Todd Helfter <thelfter@gmail.com>

- `LICENSE`, `license.terms`: bump copyright year to 2026 for Oratcl 5.0.
- Release packages for 5.0: `oratcl-5.0.tar.gz` (the `make dist` rule was missing `LICENSE`, `COPYRIGHT` and `INSTALL`), `Oratcl50-Darwin-arm64.zip` and `Oratcl50-Windows-x64.zip`, published as a GitHub release that SourceForge mirrors. The Windows DLL is cross-compiled with the free mingw-w64 toolchain (no MSVC and no Oracle software needed at build time, since the Oracle library is loaded at run time); the recipe is in the Users Guide's "MS Windows" section. Building for Windows found and fixed two bugs in the `__WIN32__` path, which had not been compiled since the Tcl 9 port: `Oratcl_Init` was declared without a return type, and `oraautocom.c` named a local variable `bool`, which collides with the `<stdbool.h>` macro that Tcl 9's headers pull in. `oralob2.c` had never been listed in `configure.in`, so every build failed at link time (`undefined symbol Oratcl_Lob2`). The macOS and Windows packages were runtime-tested against Oracle 23c (`package require Oratcl`, `oralogon`), and Linux ran the full suite (169 tests, 0 failed). Oracle client 23.x is the target on every platform.
- Review of the HammerDB fork, [HammerDBLtd/Oratcl](https://github.com/HammerDBLtd/Oratcl) (its own Tcl 9 port, done in parallel), for fixes worth adopting: nothing was adopted. Both ports hit the same bug, `Tcl_GetStringFromObj` needing a `Tcl_Size` in `oraparse.c`. Oratcl retypes that one variable (`5a30fb7`); the fork's `e4ec059` instead defines `ub4` as `Tcl_Size` in `oratypes.h`, which also changes the type of every OCI function-pointer parameter, although Oracle's library uses a true 4-byte `unsigned int` (`Tcl_Size` is 8 bytes on 64-bit Linux under Tcl 9), so it risks wrong-sized arguments to real OCI calls; the segfault it papers over came from the fork's earlier cast of pointers to `(Tcl_Size *)` without resizing the storage. Its other Tcl 9 commits (`CONST84` and `Tcl_Obj *CONST` clean-up, per-variable `Tcl_Size`) duplicate work already done, and its `win/makefile.vc` update is not needed since Windows builds use mingw-w64 (above). Oratcl's thread safety dates from 4.0 (December 2001), funded by Dionisios Pothos and Grid Intelligent Systems Ltd (UK); Steve Shaw's HammerOra was a user of it, not the sponsor, and the "Intel bounty" in `ADOPTERS.md` was corrected.

## 2026-03-20  Todd Helfter <thelfter@gmail.com>

- `generic/oralob2.c` (new): C implementation of LOB read using OCILobRead2 for direct OCI-level LOB access without PL/SQL DBMS_LOB wrappers. Usage: `oralob2 read $stm -table T -column C -rowid R -lobtype clob|blob -datavariable V`.
- `generic/oratypes.h`: add oraub8/orasb8 types for 64-bit LOB offsets.
- `generic/oratcl.c`, `generic/oratcl.h`, `generic/oratclTypes.h`: register the oralob2 command, add OCILobRead2/OCILobGetLength2 typedefs and DLSYM loading.

## 2026-03-20  Todd Helfter <thelfter@gmail.com>

- `generic/oraconfig.c`: print a deprecation warning when the `unicode` option is set to true.
- `tests/unicode.test`: remove `oraconfig unicode true` from all unicode tests; the default UTF-8 code path now handles unicode natively with Tcl 9 + NLS_LANG=AL32UTF8.
- `tests/defs.tcl`: add NLS_LANG=AMERICAN_AMERICA.AL32UTF8 default so the plain UTF-8 path is exercised.

## 2026-03-20  Todd Helfter <thelfter@gmail.com>

- `tests/arraydml.test`: arraydml-1.1 and arraydml-1.5 now use a separate statement handle (stm2) for the SELECT query after an array DML insert, avoiding ORA-24338 (Oracle 23c no longer allows reparsing a SELECT on the same handle after array DML execution).

## 2026-03-20  Todd Helfter <thelfter@gmail.com>

- `generic/oralob.c`, `library/oralob.tcl`: fix blob LOB read/write using HEXTORAW/RAWTOHEX, cap blob piece size to 16383.
- `tests/orabind.test`, `tests/orabindexec.test`, `tests/oradesc.test`, `tests/oraplexec.test`, `tests/arraydml.test`: fix ORA error message matching for Oracle 23c.
- `tests/slaveinterps.test`: fix scoping.

## 2026-03-20  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: fix Tcl_InitStubs version check for the Tcl 9 port.
- `tests/defs.tcl` and other `tests/*.test` files: qualify global vars (needed under Tcl 9's stricter scoping), add environment-variable support for test credentials, fix version regex matching for Oracle 23c.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oraconfig.c`: validate fetchrows against a new upper bound (and tighten the lower bound from 0 to 1) to prevent integer overflow in ckalloc size calculations (e.g. valuesz * fetchrows).
- `generic/oratclInt.h`: add MAX_FETCH_ROWS (100000) constant.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: guard library-loading diagnostics behind #ifdef ORATCL_DEBUG; remove fprintf from dead-code paths that can't be reached.
- `generic/oralob.c`, `generic/oralong.c`: guard init debug output behind #ifdef ORATCL_DEBUG; remove unused debug variable.
- `generic/oradesc.c`, `generic/oralogon.c`: remove fprintf(stderr) from error paths that already return error codes.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oralogon.c`: fix a stack buffer overflow and Tcl script injection in the TAF failover callback by replacing sprintf+Tcl_Eval with Tcl_EvalObjv on a proper Tcl list.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oralogon.c`: memset() the connect string to zero before ckfree(), so credentials don't linger in freed heap memory; initialize con_len to 0 for safety on early error paths.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/orainfo.c`: fix OCI_NLS_WRITING_DIR typo to OCI_NLS_WRITINGDIR.
- `generic/oradefs.h`: add SQLT_JSON, SQLT_REC, SQLT_TAB, SQLT_BOL column types; add OCI_SYSBKP/OCI_SYSDGD/OCI_SYSKMT/OCI_SYSRAC auth modes; add OCI_HTYPE_ADMIN/OCI_HTYPE_EVENT handle types and new OCI descriptor types (75-86) for Oracle 23.3 SDK compatibility.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oratclExtern.h`, `generic/oratcl.c`: replace all _ANSI_ARGS_-wrapped declarations with standard ANSI C prototypes.
- `generic/oratclInt.h`: remove the _ANSI_ARGS_ fallback definition.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: remove #if TCL_MAJOR_VERSION/TCL_MINOR_VERSION conditionals guarding Tcl 8.3 compatibility code, keeping only the modern code paths; simplify Oratcl_Init by removing unused DString-based path joining and old-style stubs guard.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `configure.in`: replace AC_HELP_STRING with AS_HELP_STRING, split AC_OUTPUT([...]) into AC_CONFIG_FILES + AC_OUTPUT per modern autoconf conventions; regenerate configure.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- remove 34 legacy CVS metadata directories (102 files), no longer needed now that the project is managed with git.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oraconfig.c`, `generic/orafetch.c`, `generic/orainfo.c`, `generic/oralob.c`, `generic/oralong.c`, `generic/oramsg.c`, `generic/oratcl.c`: remove CONST84 compatibility macro (pre-Tcl 8.4 support), replace all usages with plain 'const'.
- `generic/oratclInt.h`: remove the #ifndef CONST84 fallback.
- `generic/oraexec.c`: fix a truncated OCI_AttrGet call missing OCI_ATTR_SQLFNCODE/errhp arguments.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oratclInt.h`: define CONST84 fallback as 'const' for Tcl 9 compatibility.
- `generic/oratcl.c`, `generic/oraexec.c`, `generic/orafetch.c`, `generic/oralong.c`, `generic/oraparse.c`: replace (ub4) 0 with NULL in OCI_AttrGet calls to fix -Wnon-literal-null-conversion warnings.
- `generic/oratcl.c`: remove unused variable rc in Oratcl_Init.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oraautocom.c`, `generic/orabind.c`, `generic/orabindexec.c`, `generic/orabreak.c`, `generic/oraclose.c`, `generic/oracommit.c`, `generic/oraconfig.c`, `generic/oradesc.c`, `generic/oraexec.c`, `generic/orafetch.c`, `generic/orainfo.c`, `generic/oralob.c`, `generic/oralogoff.c`, `generic/oralogon.c`, `generic/oralong.c`, `generic/oramsg.c`, `generic/oraopen.c`, `generic/oraparse.c`, `generic/oraplexec.c`, `generic/oraroll.c`, `generic/orasql.c`, `generic/oratcl.c`: convert all K&R style function definitions to ANSI C prototypes for C23 compatibility.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: remove unused variable iTcl in Oratcl_ColAppend.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/orabind.c`, `generic/orabindexec.c`, `generic/oradesc.c`, `generic/oraexec.c`, `generic/oralogon.c`, `generic/oralong.c`, `generic/oraparse.c`, `generic/oratcl.c`: fix Tcl_Size type mismatches for Tcl 9 where Tcl_Size changed from int to ptrdiff_t.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `tclconfig/tcl.m4`, `tclconfig/install-sh`: update TEA from 3.6 to 3.13.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oratclInt.h`: fix _ANSI_ARGS_ macro for Tcl 9.
- `generic/oratcl.c`: fix TCL_MAJOR_VERSION conditionals for Tcl 9, include dlfcn.h unconditionally on POSIX.
- `configure.in`: bump version to 5.0, update TEA_INIT to 3.13, add --with-oracle-directory option for Oracle SDK include path.

## 2026-02-17  Todd Helfter <thelfter@gmail.com>

- `generic/oralogon.c`: fix arg processing loop for -sysdba, -sysoper, -sysasm options. Was incorrectly using objv[2] instead of objv[i] causing only the first option to be checked repeatedly.

## 2017-11-23  Todd Helfter <thelfter@gmail.com>

- `library/oratcl_utils.tcl`: add function `::Oratcl::utils::getLogo` to expose the Oratcl-powered logo as a Tk image for external use.

## 2017-11-22  Todd Helfter <thelfter@gmail.com>

- Converted to SVN for source code management (explains the `git-svn-id` trailers on commits from this point through the eventual move to git).

## 2017-10-12  Todd Helfter <thefter@gmail.com>

- `generic/oratcl.c`: sourceforge bug #71 - fix query results for 'long' column types that were not properly handling the 'oraconfig longsize' values.

## 2017-10-07  Todd Helfter <thefter@gmail.com>

- `orabind.c`: 
- `oraexec.c`: fix cast and type warnings

## 2017-10-04  Todd Helfter <thefter@gmail.com>

- `oralogon.c`: convert int to size_t

## 2017-10-02  Todd Helfter <thefter@gmail.com>

- `Makefile.in`: update to match the latest sampleextension

## 2017-09-29  Todd Helfter <thefter@gmail.com>

- `configure`, `configure.in`, `tclconfig/tcl.m4`: update to TEA 3.10

## 2017-09-24  Todd Helfter <thefter@gmail.com>

- `generic/oradefs.h`, `generic/oralogon.c`: set attribute for OCI_ATTR_DRIVER_NAME. This will show 'Oratcl' as the CLIENT_DRIVER field in v$session_connect_info view. Example: select osuser, client_driver from v$session_connect_info;
OSUSER                         CLIENT_DRIVER ------------------------------ ------------------------------ thelfter                       Oratcl thelfter                       Oratcl thelfter                       Oratcl oracle                         SQL*PLUS oracle                         SQL*PLUS oracle                         SQL*PLUS

## 2017-09-24  Todd Helfter <thefter@gmail.com>

- `generic/oralogon.c`: correct a parameter to :OCI_ServerAttach

## 2017-09-23  Todd Helfter <thefter@gmail.com>

- `tests/oralob.test`: use the new [orainfo nlsgetinfo] to compare NLS_CHARACTER_SET and skip certain lob tests that fail when the character sets do not match between the client and the server.

## 2017-09-22  Todd Helfter <thefter@gmail.com>

- `generic/oratcl.c`, `generic/orainfo.c`, `generic/oratclTypes.h`: expand the 'orainfo' command with 'release' to return server release string in #.#.#.#.# format. orainfo client and orainfo server now return the same format. orainfo version still returns the full oracle banner text.

## 2017-09-21  Todd Helfter <thefter@gmail.com>

- `generic/orainfo.c`: correct number conversion of wide int and code beautification.

## 2017-09-21  Todd Helfter <thefter@gmail.com>

- `generic/oratcl.c`, `generic/oratclTypes.h`: expand the 'orainfo nlsgetinfo' command with additional numberic NLS_PARAMETERS:  NLS_CHARSET_MAXBYTESZ, NLS_CHARSET_MAXBYTESZ

## 2017-09-21  Todd Helfter <thefter@gmail.com>

- `doc/oratcl.html`, `doc/oratcl.n`, `generic/oratcl.c`, `generic/orainfo.c`, `generic/oradefs.h`, `generic/oratclTypes.h`: expand the 'orainfo' command with 'nlsgetinfo' to return NLS_PARAMETER values such as NLS_CHARACTER_SET

## 2017-09-21  Todd Helfter <thefter@gmail.com>

- `update copyright dates`

## 2017-09-21  Todd Helfter <thefter@gmail.com>

- `tests/oralogon.test`: use regexp to detect oracle error codes instead of specific pattern matches.

## 2017-09-21  Todd Helfter <thefter@gmail.com>

- `update copyright dates`

## 2016-03-29  Todd Helfter <thefter@gmail.com>

- `doc/oratcl.html`, `doc/oratcl.n`, `generic/oralob.c`, `generic/oralong.c`, `library/oralob.tcl`, `library/oralong.tcl`, `tests/oralob.test`, `tests/oralong.test`: implement feature request #10  submitted by Andrew Martin.  oralong, oralob and orafetch should use -datavariable parameter consistently.  This change may not be backward compatible.

## 2016-03-29  Todd Helfter <thefter@gmail.com>

- `tests/oralogon.test`: update error codes for 12c

## 2012-07-18  Andreas Kupries <andreask@activestate.com>

- `generic/oraconfig.c`, `generic/orafetch.c`, `generic/orainfo.c`, `generic/oramsg.c`, `generic/oratcl.c`: add 'static' to declaration of elements in Tcl_GetIndexFromObj() calls;

## 2009-11-06  Todd Helfter <thelfter@gmail.com>

- `library/oratcl_utils.tcl`: prettyDesc() - if number type has precision 0, do not print the precision and scale.

## 2009-11-06  Todd Helfter <thelfter@gmail.com>

- `library/oratcl_utils.tcl`: removed a debugging print

## 2009-10-28  Todd Helfter <thelfter@gmail.com>

- `tests/slaveinterps.test`: use -exact instead of exact in package require.  Apparently newer versions of TCL are more forgiving on the exact syntax.

## 2009-10-27  Todd Helfter <thelfter@gmail.com>

- `tests/oradesc.test`: handle the case where OS authentication allows the username parameter in the test to be NULL.  If username is NULL, query the CURRENT_SCHEMA from the database.

## 2009-10-26  Todd Helfter <thelfter@gmail.com> <Andreas Kupries>

- `.cvsignore`: added teapot.txt

## 2009-10-26  Todd Helfter <thelfter@gmail.com> <Andreas Kupries>

- `teapot_oratcl.txt.in`: removed file
- `teapot.txt.in`: added file
- `configure.in`: add code for teapot.txt build
- `configure`: regenerated
- `makefile.in`: add code to install teapot.txt in package lib dir.

## 2009-10-22  Todd Helfter <thelfter@gmail.com> <Andreas Kupries>

- `configure.in`: generate teapot_oratcl.txt
- `configure`: regenerated
- `teapot_oratcl.txt.in`: added file

## 2009-10-22  Todd Helfter <thelfter@gmail.com>

- `tests/oradesc.test`: complete rewrite of the oradesc test script. The test now determines if the object creation was successful and only attempts the test if the object to be described could be created. This avoids a false error when the database user does not have a particular permission such as 'CREATE PUBLICY SYNONYM'.

## 2009-10-15  Andreas Kupries

- `generic/orabind.c`, `generic/oratcl.c`, `generic/oratclInt.h`, `generic/oratclTypes.h`: 1) remove c++ style comments // as AIX does not support them. : 2) move function pointer declarations into oratcl.c and creat declarations in oratclTypes.h - this ensures the variables are defined only once and shared by all and allows OSX builds to compile. : 3). mv strcasecmp -> strnicmp definition to oratclInt.h so that oralogon.c (which now uses it) can acces it properly.

## 2009-10-15  Todd Helfter <thelfter@gmail.com>

- `tests/fullrun.test`: use package require -exact
- `tests/slaveinterps.test`: 

## 2009-10-14  Todd Helfter <thelfter@gmail.com>

- `tests/defs.tcl`: [BUG 2878142] increase version number to 4.6 in CVS head

## 2009-10-07  Todd Helfter <thelfter@gmail.com>

- `library`: oratcl_utils.tcl - bump version to 4.5 and add new procedure prettyDesc
Version 4.5, Production

## 2009-10-02  Todd Helfter <thelfter@gmail.com>

- `all`: branched the oratcl-4-5-branch set the version to 4.6 in the CVS head for development

## 2009-09-30  Todd Helfter <thelfter@gmail.com>

- `tests/all.tcl`: remove printing of globals, using namespaces keeps the main interp clean.

## 2009-09-29  Todd Helfter <thelfter@gmail.com>

- `tests/orabind.test`: update for proper usage of ::tcltest
- `tests/oraexec.test`: 
- `tests/orabindexec.test`: 
- `tests/oraplexec.test`: 
- `tests/oracols.test`: 
- `tests/oralong.test`: 
- `tests/async.test`: 
- `tests/merge.test`: 
- `tests/oralob.test`: 
- `tests/unicode.test`: 

## 2009-09-29  Todd Helfter <thelfter@gmail.com>

- `tests/orafetch.test`: update for proper usage of ::tcltest

## 2009-09-29  Todd Helfter <thelfter@gmail.com>

- `tests/usertype.test`: update usertype.test tests for proper usage of ::tcltest

## 2009-09-29  Todd Helfter <thelfter@gmail.com>

- `tests/codes.test`: update codes.test tests for proper usage of ::tcltest

## 2009-09-29  Todd Helfter <thelfter@gmail.com>

- `tests/oratcl.c`: remove Oratcl_SafeInit : Tcl no longer exposes the '::env' global array to safe interps.  Oracle libraries require the env(ORACLE_HOME) to be set, so there is no longer any reason to support trying to load Oratcl into a safe interp.
- `tests/all.tcl`: remove call to safe.test, add call to slaveinterps.test
- `tests/safe.tcl`: file removed
- `tests/slaveinterps.test`: file added
since there is now only a single cleanup function.

## 2009-09-27  Todd Helfter <thelfter@gmail.com>

- `tests/oratcl.c`: [BUG 2817940] moved contents of Oratcl_Clean() into Oratcl_Delete since there is now only a single cleanup function.

## 2009-09-27  Todd Helfter <thelfter@gmail.com>

- `tests/oratcl.c`: [BUG 2817940] improve null pointer detection in Oratcl_Clean

## 2009-09-27  Todd Helfter <thelfter@gmail.com>

- `tests/oratcl.c`: [BUG 2817940] remove unnecessary exit handler Oratcl_Exit

## 2009-09-27  Todd Helfter <thelfter@gmail.com>

- `tests/oratcl.h`: [BUG 2817940] remove unused function header Oratcl_Kill

## 2009-09-22  Todd Helfter <thelfter@gmail.com>

- `tests/oraopen.test`: Apply constraints that require oraopen and oraclose procs.

## 2009-09-22  Todd Helfter <thelfter@gmail.com>

- `tests/oralogon.test`: Apply constraints that require oralogon and oralogoff procs.

## 2009-09-22  Todd Helfter <thelfter@gmail.com>

- `tests/orainfo.test`: Improve error code testing and update to tcltest v2.

## 2009-09-22  Todd Helfter <thelfter@gmail.com>

- `generic/oraclose.test`: update oraclose to return 0 instead of null on success.
- `tests/oraopen.test`: 

## 2009-09-22  Todd Helfter <thelfter@gmail.com>

- `tests/oraopen.test`: Improve error code testing and update to tcltest v2.

## 2009-09-22  Todd Helfter <thelfter@gmail.com>

- `tests/oralogon.test`: Improve error code testing and update to tcltest v2.

## 2009-06-24  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: BUG 2811878] Correct the [oracols $stm name] functionality for pl/sql.

## 2008-12-22  Todd Helfter <thelfter@gmail.com>

- `generic/oraparse.c`: Correct the [oramsg $stm ocicode] functionality.
- `generic/oraexec.c`: 

## 2008-12-21  Todd Helfter <thelfter@gmail.com>

- `generic/oramsg.c`: The ARRAYDML patch, caused core dumps in oramsg.c. This has been corrected.

## 2008-08-30  Todd Helfter <thelfter@gmail.com>

- `tests/safe.test`: BUG [2078194] Safe Interps can [package require] since Tcl 8.5.3.  The safe test will fail on Tcl older than 8.5.3

## 2008-08-13  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: BUG [2049761] remove an unneeded ckfree() call.

## 2007-12-17  Todd Helfter <thelfter@gmail.com>

- `generic/oraexec.c`: XOR the various oci_mode options together; such as OCI_COMMIT_ON_SUCCESS and OCI_BATCH_ERRORS.  This allows arraydml and autocommit to work properly in the same oraexec.

## 2007-12-17  Todd Helfter <thelfter@gmail.com>

- `tests/arraydml.test`: add additional tests for arraydml.

## 2007-12-17  Todd Helfter <thelfter@gmail.com>

- `library/oratcl_utils.tcl`: allow caller to specify tile them as a parameter

## 2007-12-17  Todd Helfter <thelfter@gmail.com>

- `tests/all.tcl, tests/arraydml.test`: new test file for array dml
- `generic/oraexec.c`: oraexec now returns oracle API error message for array dml operations instead of a pre-set value.

## 2007-12-16  Todd Helfter <thelfter@gmail.com>

- `Makefile.in`: 
- `configure, configure.in`: 
- `tclconfig/tcl.m4`: update to TEA 3.6

## 2007-12-16  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: correct the offset computation in the ColAppend to account for the '\0' null byte.

## 2007-12-14  Todd Helfter <thelfter@gmail.com>

- `library/oratcl_utils.tcl`: new file
- `configure.in`, `configure`, `Makefile.in`: provide a new package 'Oratcl::utils' with additional features including GUI login dialog boxes.

## 2007-12-13  Todd Helfter <thelfter@gmail.com>

- `generic/oratclInt.h`: BUG [1708729] set the default LOBPSIZE back to 10000, a value that works with the pl/sql wrappers in the oralob command, but is too small for DML lob support performance.

## 2007-12-13  Todd Helfter <thelfter@gmail.com>

- `generic/orabind.c`, `generic/oraexec.c`: correct issues with -arraydml flag to orabind. Poor logic in orabind.c caused abort.  List error handling part from original patch not applied to oraexec.c

## 2007-12-12  Todd Helfter <thelfter@gmail.com>

- `generic/oraplexec.c`, `generic/orabindexec.c`: #1725882 : memory leak in oralob alloc/free This was really a leak of Tcl_Obj from the objv duplication methods in		oraplexec and orabindexec.  Corrected this leak.

## 2007-12-11  Todd Helfter <thelfter@gmail.com>

- `generic/orabind.c`, `generic/oratclTypes.h`: Slight correction of the OCIBindDynamic() prototype and some (dvoid *) castes to eliminate compile warning about changin pointer types in the new arraydml code.

## 2007-12-10  Todd Helfter <thelfter@gmail.com>

- `doc/oratcl.n`, `generic/orabind.c`, `generic/oramsg.c`, `generic/oraopen.c`, `generic/oratcl.c`, `generic/oratclInt.h`, `generic/oratclTypes.h`: Implement an array dml feature for bulk loading data (insert/update) using a patch submitted by Jeremy Collins about four years ago.  1000 row inserts using array dml execute in about 5% of the time as a traditional loop, bind, exec.

## 2007-12-09  Todd Helfter <thelfter@gmail.com>

- `doc/oratcl.n`, `doc/oratcl.html`: Correct a typo

## 2007-12-08  Todd Helfter <thelfter@gmail.com>

- `generic/oradefs.h`, `generic/oralob.c`, `generic/oralong.c`, `generic/oratcl.c`, `generic/oratcl.h`, `generic/oratclInt.h`, `generic/oratypes.h`, `tests/async.test`, `tests/codes.test`, `tests/orabind.test`, `tests/orabindexec.test`, `tests/oracols.test`, `tests/oracommit.test`, `tests/oradesc.test`, `tests/oraexec.test`, `tests/orafetch.test`, `tests/orainfo.test`, `tests/oralob.test`, `tests/oralogin.test`, `tests/oralogon.test`, `tests/oralong.test`, `tests/oraopen.test`, `tests/oraparse.test`, `tests/oraplexec.test`, `tests/orasql.test`, `tests/safe.test`, `tests/usertype.test`: update copyright date

## 2007-12-08  Todd Helfter <thelfter@gmail.com>

- `configure.in`, `configure`: reoganize .c modules build list for neatness

## 2007-12-08  Todd Helfter <thelfter@gmail.com>

- `generic/oraparse.c`: new file
- `generic/orasql.c`: new file
- `configure.in`, `configure`, `generic/oratcl.c`: Break up oratcl.c source file into smaller units for easier

## 2007-12-07  Todd Helfter <thelfter@gmail.com>

- `generic/orabind.c`: new file
- `generic/orabindexec.c`: new file
- `generic/orabreak.c`: new file
- `generic/oraconfig.c`: new file
- `generic/oradesc.c`: new file
- `generic/oraexec.c`: new file
- `generic/orafetch.c`: new file
- `generic/oraplexec.c`: new file
- `configure.in`, `configure`, `generic/oratcl.c`: Break up oratcl.c source file into smaller units for easier management and revision control.

## 2007-12-07  Todd Helfter <thelfter@gmail.com>

- `generic/oralogon.c`: remove unneeded code that was ifdef'd out.

## 2007-12-07  Todd Helfter <thelfter@gmail.com>

- `generic/oralogon.c`: new file
- `generic/oralogoff.c`: new file
- `configure.in`, `configure`, `generic/oratcl.c`: Break up oratcl.c source file into smaller units for easier management and revision control.

## 2007-12-07  Todd Helfter <thelfter@gmail.com>

- `generic/oraautocom.c`: new file
- `generic/oraclose.c`: new file
- `generic/oracommit.c`: new file
- `generic/orainfo.c`: new file
- `generic/oramsg.c`: new file
- `generic/oraopen.c`: new file
- `generic/oraroll.c`: new file
- `generic/oratclExtern.h`: new file
- `configure.in`, `configure`, `generic/oratcl.c`: Break up oratcl.c source file into smaller units for easier management and revision control.

## 2007-11-29  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`, `generic/oralob.c`, `generic/oralong.c`, `doc/oratcl.html`, `doc/oratcl.n`, `tests/orainfo.test`: standardize naming of a 'logonhandle'. Since the relevent function is 'oralogon' the item returned is a logonhandle.  The 'orainfo' command inccorectly had an option for the 'loginhandle' (misspelled).  'orainfo', now accepts 'logonhandle' and a future version of OraTcl will deprecate the 'loginhandle' option. ** Future code incompatibility

## 2007-11-29  Todd Helfter <thelfter@gmail.com>

- `generic/oradefs.h`, `generic/oratcl.c`, `doc/oratcl.n`, `doc/oratcl.html`: add 3 new options to 'oralogon'.  -sysdba, -sysoper and -sysasm

## 2007-11-29  Todd Helfter <thelfter@gmail.com>

- `doc/oratcl.n`, `doc/oratcl.html`: bump version number to 4.5 and unset release date.

## 2007-11-24  Todd Helfter <thelfter@gmail.com>

- `tests/all.tcl`, `tests/unicode.tcl`, `generic/oratcl.c`: add new unicode processing to orabind and orafetch triggered by the unicode flag which is set with oraconfig.

## 2007-10-29  Todd Helfter

- `generic/oratclInt.h`, `generic/oratcl.c`: add a unicode flag to the Statement Handle structure. allow oraconfig to set and get the unicode flag.

## 2007-10-27  Todd Helfter <thelfter@gmail.com>

- `tests/oradesc.test`, `generic/oratcl.c`: implemented #876838 : oradesc on views

## 2007-10-27  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: add BINARY_FLOAT and BINARY_DOUBLE to the list of known types

## 2007-10-27  Todd Helfter <thelfter@gmail.com>

- `generic/oradefs.h`, `tests/all.tcl`, `tests/merge.test`, `generic/oralob.c`: fixed #1815636 [oramsg rows] returns 0 after 'MERGE' statement

## 2007-10-27  Todd Helfter <thelfter@gmail.com>

- `generic/oralob.c`: fixed #1806291 regression: orafetch -command doesn't return rc code

## 2007-10-15  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`, `generic/oratclInt.h`, `generic/oratcl.n`, `generic/oratcl.html`: restoring the 'utfmode' configuration options.. Unicode will be added as a separate feature.

## 2007-10-15  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`, `generic/oratclInt.h`, `generic/oratcl.n`, `generic/oratcl.html`: converted the 'utfmode' configuration option to 'unicode' for oraconfig.  Oratcl finally can read and write Unicode objects in to and out of the database.  So far tested on RedHat EL 5, with Oracle 11g and Tcl 8.5b1.   Note that Unicode LOBS are not yet implemented.

## 2007-02-01  Todd Helfter <thelfter@gmail.com>

- `generic/oradefs.h`, `generic/oratcl.c`: add code to correctly report new 10g types SQLT_IBFLOAT and SQLT_IBDOUBLE as BINARY_FLOAT and BINARY_DOUBLE when describing columns or tables.  This change affects the 'oradesc' and 'oracols' functions.  Previously, these would have returned UNKNOWN as the type.

## 2006-06-30  Todd Helfter

- `doc/FAQ.html`: update FAQ

## 2006-05-11  Todd Helfter

- `changing version to 4.5 for cvs-head, development occurs here.`

## 2006-05-11  Todd Helfter

- `generic/oralob.c`, `generic/oralong.c`: Reorganize so variable declarations come before for loops

## 2006-04-13  Todd Helfter <

- `generic/oratcl.c`: initialize ColPtr->dty to SQLT_STR.

## 2006-03-23  Todd Helfter <

- `generic/oratcl.c`: 
- `generic/oratclInt.h`: Found that the entire global linked list of Oratcl state pointers OratclSLP was unnecessary, the interp delete callback is sufficient to clean up from slave interps..

## 2006-03-21  Todd Helfter <

- `generic/oratcl.c`: New [orainfo client] command will return 0.0.0.0.0 if the client version is not 10g or higher.  The OCI function does not exist in the 8i and 9i libraries.  Also added some Tcl_IsShared() tests to orasql and oraplexec.

## 2006-03-16  Todd Helfter <

- `generic/oratcl.c`: 
- `generic/oratclInt.h`: Massive cleanup of oratcl.c concerning Tcl_Objs and refCounts.

## 2006-03-16  Todd Helfter <

- `generic/oralob.c`: 
- `generic/oralong.c`: Fix error message format to use %zu for (size_t) and fix message typo.

## 2006-03-16  Todd Helfter <thelfter@gmail.com>

- `Oratcl is now able to execute the test suite aka. 'make test' using Tcl 8.5. The test suite works in both threaded and non-threaded 8.5a4 and 8.4.13`

## 2006-03-16  Todd Helfter <thelfter@gmail.com>

- `tests/oralong.test`: recode test so that write + read operations occur in the same test proc.  simultaneous read and write of the same row will result in an Oracle error being returned and the Tcl 8.5 test suite runs each test in a separate thread, concurrently.

## 2006-03-15  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: Fix 3 castes for OCI parameters to correct compiler warnings.

## 2006-03-15  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: Recode Oratcl_LongWrite() to work properly with 10g libraries.

## 2006-03-15  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: New functionality [orainfo client] returns the oracle client library
- `generic/oratclTypes.h`: version information.  I.E. 9.2.0.7.0 or 10.2.0.1.0
- `doc/oratcl.n`: 
- `doc/oratcl.html`: 

## 2006-03-15  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: 
- `generic/oratclInt.h    remove member sub_len from OratclStms.`

## 2006-03-15  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: 
- `generic/oratclInt.h    remove typedef OratclSubs and member sub_list from OratclStms.`

## 2006-03-14  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: check for ckalloc() returning NULL. only call ckfree() if object is not NULL.

## 2006-03-14  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: 
- `generic/oratclInt.h`: remove global Tcl_Obj OMV_null.

## 2006-03-13  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: 
- `generic/oratclInt.h`: remove unused tListObjType global variable

## 2006-03-13  Todd Helfter <thelfter@gmail.com>

- `generic/oradefs.h`: Add string representations of some numbers to avoid code conversions
- `generic/oratcl.c`: Use string rep. instead of number conversion to strings.
- `generic/oratcl.c`: Oratcl_Checkerr() Use dynamic string buffer, eliminate static char buffer.

## 2006-03-13  Todd Helfter <thelfter@gmail.com>

- `generic/oratclInt.h`: remove unused members lobid and lobHash from struct OratclState

## 2006-03-12  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: Oratcl_Checkerr() improve Tcl_Obj handling.
- `generic/oratcl.c`: Oratcl_Bind() correct error handling.

## 2006-03-11  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: Oratcl_Exec() will now return specific Oracle error message instead of the generic message it previously returned.

## 2006-03-11  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c Oratcl_Open() eliminated a memory leak caused by initializing the StmPtr->nullvalue twice.`

## 2006-03-11  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c Oratcl_ErrorMsg()  Use Tcl_AppendObjToObj() eliminating a needless string conversion.`

## 2006-03-10  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c improve handling of temporary Tcl_Obj with proper calls to Tcl_IncrRefCount and Tcl_DecrRefCount.`

## 2006-03-10  Todd Helfter <thelfter@gmail.com>

- `tests/codes.test tests/oracommit.test tests/orainfo.test test/oraopen.test test/oraparse.test  changes to use the features of the tcltest package.`

## 2006-03-09  Todd Helfter <thelfter@gmail.com>

- `generic/oralob.c correct several usages of the tcl 'return' function. -errorinfo is not a recognized parameter (anymore?)`, `tests/oralob.test I get an ORA-01460 error for lob pieces > 32500`, `tests/oralob.test Compare the results of 'oralob read' and 'select from table'`

## 2006-01-25  Jeff Hobbs  <jeffh@ActiveState.com>

- `Makefile.in`: 
- `configure, configure.in`: update to TEA 3.5
- `tclconfig/tcl.m4`: TEA rcs 1.89 2006/01/25 21:25:02

## 2005-12-16  Todd Helfter <thelfter@gmail.com>

- `generic/oratclInt.h Increase default value of ORA_LOBP_SIZE`

## 2005-12-16  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c Allow for the direct reading of LOBS using SQL select. maximum value of lobpsize (oraconfig) increased.  Original idea and sample code contributed by Peter Schindler with Synchronicity Inc. <pschindler@synchronicity.com>`

## 2005-11-18  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c Recognize a new environment variable ORACLE_LIBRARY. On platforms where libclntsh has to be loaded (WIN32 uses OCI.DLL), allow for an environment variable to specify where to find the file at load time.  Default behavior is to load this library: ORACLE_HOME/lib/libcltntsh.SHLIB_SUFFIX`
now if ORACLE_LIBRARY environment variable is set.  The contents of that variable will be passed to the dlopen() function call.

Example 1: For 10gR2 instant client on solaris. Bash:  export ORACLE_LIBRARY=/path/to/libclntsh.so.10.1 Csh:   setenv ORACLE_LIBRARY /path/to/libclntsh.so.10.1

Example 2: For 32 bit tcl on 64 bit solaris with 64 bit oracle. Bash:  export ORACLE_LIBRARY=$ORACLE_HOME/lib32/libclntsh.so Csh:   setenv ORACLE_LIBRARY $ORACLE_HOME/lib32/libclntsh.so

## 2005-06-21  Todd Helfter <thelfter@gmail.com>

- `generic/oralob.c Add a missing Tcl_DecrRefCount() to the error condition. Fixes BugID 1221820 Thanks to Markus Elfring <elfring@users.sourceforge.net> for the patch.`

## 2005-05-25  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c increase the amount of memory allocated for columns of type SQLT_RID and SQLT_RDD from 23 bytes to 140 bytes.`

## 2005-05-15  Todd Helfter <thelfter@gmail.com>

- `generic/oralong.c Add a missing Tcl_DecrRefCount() to the error condition. Fixes BugID 1221820 Thanks to Markus Elfring <elfring@users.sourceforge.net> for the patch.`

## 2005-04-22  Todd Helfter <thelfter@gmail.com>

- `generic/oralob.c  Handle return codes from Tcl_SetVar2(), replace calls to Tcl_Eval with Tcl_EvalObjEx()`
- `generic/oralong.c  Handle return codes from Tcl_SetVar2(), replace calls to Tcl_Eval with Tcl_EvalObjEx()`
Thanks to Markus Elfring <elfring@users.sourceforge.net> for the patch.

## 2005-03-23  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c  Fix path generation to work with Tcl 8.3`

## 2005-03-22  Todd Helfter <thelfter@gmail.com>

- `generic/oratcl.c`: Handle ORA-28002 'warning password is about to expire.  Allow login, but place message in oramsg buffer.

## 2005-03-18  Jeff Hobbs  <jeffh@ActiveState.com>

- `Makefile.in (AR)`: use @AR@
- `configure, configure.in, tclconfig/tcl.m4: TEA 3.2 update`

## Feb 14 2005

Relocate a Tcl_DecrRefCount() call to after the call to DLOPEN. Thanks to Miguel Bagnon (miguel@bagnon.com) for the patch.

## 2005-01-28  Jeff Hobbs  <jeffh@ActiveState.com>

- `generic/oratcl.c`: include dl.h on hpux
- `Makefile.in (pkgIndex.tcl)`: generate pkgIndex.tcl by hand instead of with pkg_mkIndex.  This ensures correct creation even when the oracle client libraries are not on the build machine.
Oratcl change history

Version 4.4,  Beta

Add support for information returned by the dlerror() system call. HPUX still needs to be supported. Thanks to Miguel Bagnon (miguel@bagnon.com) for the patch.

Version 4.3,  Nov, 2004

## Jan 06 2005

If configured with --enable-threads, the -DTCL_THREADS macro is defined. If TCL_THREADS is defined, call OCIEnvInit with multiple modes: OCI_OBJECT | OCI_THREADED

## Jan 06 2005

Streamlined and improved error handling and memory cleanup in Oratcl_Commit. Streamlined and improved error handling and memory cleanup in Oratcl_Rollback.

## Jan 05 2005

Streamlined and improved error handling and memory cleanup in Oratcl_Logon. Logon function pays more attention to return codes from OCI layer. Logon function returns Oracle error code and message.

I.E.

% oralogon log/bad_pass@good_db ORA-01017: invalid username/password; logon denied % oralogon log/good_pass@bad_db ORA-12154: TNS:could not resolve service name

## Dec 17 2004

Add code to obtain additional symbols in the oracle library: OCIDescriptorAlloc OCIDescriptorFree OCILobRead OCILobGetLength These library functions are not yet used but will be needed to read CLOB and BLOB columns directly with SQL.

## Nov 29 2004

**  Incorporate patches provided by Christian Traber (christian@traber-net.de) These patches add a new TAF failover functionality to Oratcl.. "Its a new option (-failovercallback <procanme>) for the oralogon command. The given procedure is called from OCI on TAF failover. I use it to reexecute "alter session" statements after the automatic reconnect in case of failover to another RAC node."

## Nov 29 2004

add .cvsignore file in root directory Renamed oraconst.h to oradefs.h Fix oratypes.h to work in windows and unix. Update COPYRIGHT info in each file Remove the RTLD_NODELETE flag from dlopen()

## Nov 22 2004

Improvements to the autoconf scripts provide more introspection.

## Nov 20 2004

- `Dynamic loading of oracle share library now builds a path containing these elements: env(ORACLE_HOME) lib libclntsh.so for unix.`, `Oratcl_Init() returns an error if env(ORACLE_HOME) is not defined for unix.`, `Removed all code supporting Oracle 8.0, I can not find a way to detect the Oracle version from the client library contents: API/symbols.`
**** Notice of potential incompatability *** slave interpreters need to have the env(ORACLE_HOME) set before Oratcl can be loaded.  See oratcl/tests/safe.test for an example.

## Nov 14 2004

Converted to TEA build system.

- `test directory moved to tests`, `comfig directory removed`, `tclconfig directory added`, `configure & configure.in replaced`

## Nov 14 2004

Converted to dynamic loading oracle share library.

- `hard coded to load 'oci.dll' for windows.`, `hard coded to load /opt/oracle/product/9.2.0/lib/libclntsh.so for unix.`

## Version 4.2 May, 2003

**08-MAY-2003**

- Corrected massive memory leak of column names in 'oradesc'. This decreases the memory loss in the 'oralong' and 'oralob' commands. Thanks to Manfred Frey (Manfred.Frey@ZF-Lenksysteme.com) for the alert.

**18-MAY-2003**

- Oralogon:: set char * initialization to NULL.  This fixes a core dump when multiple calls are mede to oralogon with no args (an error) when tcl is compiled with --enable-symbols=mem.

**11-Aug-2003**

- Correct compiler warnings with use of the Tcl_GetIndexFromObj(). These were introduced by the CONST prototypes introduced in Tcl 8.4. Thanks to Miguel Bagnon (miguel@bagnon.com) for the patch.
- Revised the error checking code to read the error messages for all the error conditions that the OCI programming guide tells about giving info. For example, OCI_SUCCESS_WITH_INFO is not an error, but still gives info. Thanks to Miguel Bagnon (miguel@bagnon.com) for the patch.

**20-Aug-2003**

- Added a test to the oraexec.test file for the new error detections. Thanks to Miguel Bagnon (miguel@bagnon.com) for the patch.

**01-SEP-2003**

- Added "oralob writeappend" wrapper around  DBMS_LOB.WRITEAPPEND. Thanks to Peter Schindler (pschindler@synchronicity.com) for contributing this enhancement.  Peter provides this comment: "We had a lot of serialization errors with just WRITE, the way oracle handles the storage of CLOBs. With this new function, we were able to reduce the likelihood of a serialization error."

**02-SEP-2003**

- Altered the "oralong read" command.   Changed the "indp" arguement to (void *) 0 in calls to OCIBindByName() and OCIStmtSetPieceInfo(). This fixes an oracle error encountered in "oralong read".

## Version 4.1 August, 2002

- The 'oralob' and 'oralong' commands have been implemented in 'C'. This will make those commands available in slave interps and in other situations where the old tcl file sourcing was made difficult due to auto_path idiosyncracies.  The files 'oralob.tcl' and 'oralong.tcl' will persist in the library directory as a baseline for the new 'oralob.c' and 'oralong.c' files which are created from them.
- Fixed a bug in oraparse that prevented asynchronous transactions from parsing properly with the supplied examples. Thanks to Miguel Bagnon (bagnonm@safelayer.com) for the alert.

**17-SEP-2002**

- Added support for describing user defined types to Oracols and Oradesc.  Began work for a test suite file. Thanks to Olly Stephens (ollystephens@sourceforge.net) for the patch.
- Changed a bogus error message in [orainfo server $lda].
- Added a 'status' option to 'orainfo' that returns the server status. Example: orainfo status $lda Returns 1 if server status is OCI_SERVER_NORMAL Returns 0 if server status is OCI_SERVER_NOT_CONNECTED This is useful for detected loss of server, due to crash or shutdown.
- Rebuilt Oratcl_ColAppend() to use a Tcl_DString instead of a Tcl_Obj ** in the building of the -datavariable option result. This eliminates a Tcl_Obj (24 byte) leak for each result column.

**22-NOV-2002**

- Added support for sysdba and sysoper connections to 'oralogon' usage: oralogon sysdba usage: oralogon sysoper Thanks to Aleksey Kurbatov (akurbatov@borlas.ru) for the patch.

**04-DEC-2002**

- Fixed a bug in orasql that prevented the commit option from working Thanks to Christian Traber (christian@traber-net.de) for the alert.

**12-DEC-2002**

- Changed 'oralogon' to pay attention to the return code from OCIInitialize.  If the return code is not OCI_SUCCESS raise an error. This will avoid a core dump if the ORACLE_HOME environment variable is not set on a unix platform.

**13-DEC-2002**

- Corrected an incorrect word in the documentation, the man page indicated a 'sqlcode' option to the oramsg command.  The option is really 'sqltype'

## Version 4.0 December, 2001

- `Thanks to Dionisios Pothos and Grid Intelligent Systems Ltd, UK for their financial sponsorship of this upgrade.`
- **** oramsg **** array has been removed.  This is not backwards compatible.  The remaining values that were accessed through the oramsg array can be obtained with the new _oramsg_ command.
- Oratcl is now thread safe.
- Added new commands: oraparse - ::oratcl::oraparse - Oratcl_Parse() orabind  - ::oratcl::orabind  - Oratcl_Bind() oraexec  - ::oratcl::oraexec  - Oratcl_Exec() orabreak - ::oratcl::orabreak - Oratcl_Break() These commands operate in normal and async mode. These commands operate on either SQL or PL/SQL statements.
- The commands: orasql, orabindexec, and oraplexec have new internals built out of the primitives Oratcl_Parse, Oratcl_Bind and Oratcl_Exec. Oratcl_Sql is implemented with: Oratcl_Parse() Oratcl_Exec() Oratcl_Bindexec is implemented with: Oratcl_Bind() Oratcl_Exec() Oratcl_Plexec is implemented with: Oratcl_Parse() Oratcl_Bind() Oratcl_Exec()
- **** oraplexec **** no longer returns the bind values as a list, but rather returns the return code like orasql and orabindexec. Use orafetch to retrieve the binded columns.
- **** orafetch **** has a completely new API.  See the man page for details.  This is not backwards compatible.  Also see the test suite for examples.
- Oratcl now works in 64 bit solaris with 64 bit Oracle.
- Correct oradesc to continue describing synonyms until the base table is reached.  Added nested synonym test to oradesc.test. Thanks to Lawrence Little for the alert.
- Reduce dependency on autodetection of EOL i.e. '\0' by using actual string lengths as arguements instead of relying on -1 behavior.
- Enabled proper behavior for new internal datatypes in Oracle 9i in the functions oradesc and oracols.  Since these types are defined in the 8i OCI files, this should be safe for all versions. TIMESTAMP TIMESTAMP WITH TIME ZONE INTERVAL YEAR TO MONTH INTERVAL DAY TO SECOND TIMESTAMP WITH LOCAL TIME ZONE
- Corrected a gaping memory leak in orafetch.  Use of the -dataarray option leaked memory for each column name or number used as the array hash.
- Correct a bug in the oraconfig command.  Attempting to query the fetchrows value incorrectly reports the bindsize. Thanks to Christian Traber (christian@traber-net.de) for the alert.
- Correct a bug in the oralob command that prevented reading or writing a one character string. Thanks to Christian Traber (christian@traber-net.de) for the alert.
- Add two new options to oraconfig:
- numbsize : amount of space to allocate for the data returned for number columns.  Default is 40.
- datesize : amount of space to allocate for the data returned for date columns.  Default is 75.
- Enable binding of clobs when compiled with Oracle 9i.
- 05-MAY-2002 (tmh) fixed compiler warnings about 'const' mismatches.
- 29-MAY-2002 (tmh) change Makefile.in to use TCL_LD_FLAGS.  This lets the --enable-64bit-vis options work when using 64 bit solaris, 64 bit Oracle and the same option in the tcl build.
- Place the new 9i columns inside a #define, not defined in oracle 8.1.5 TIMESTAMP TIMESTAMP WITH TIME ZONE INTERVAL YEAR TO MONTH INTERVAL DAY TO SECOND TIMESTAMP WITH LOCAL TIME ZONE Thanks to Miguel Bagnon (bagnonm@safelayer.com) for the alert.
- Removed several unused variables eliminating compile warnings. Thanks to Miguel Bagnon (bagnonm@safelayer.com) for the alert.

## Version 3.3 September, 2001

Todd M. Helfter, Purdue University tmh@purdue.edu

- fixed an oversight in oradesc that was not describing the table when given the name of a synonym.  This will also fix the problem in oralong, that prevented long operations on a synonym.
- Oracle 9i (9.0.1) returns a precision value for VARCHAR2 and CHAR datatypes.  Prior to this, the precision was always 0 for these datatypes.  /test/oradesc.test has been altered to allow for this.
- Attempt a different method of library directory detection.
- Alter configuration to detect and use Oracle 9i in a unix build.
- Corrected the eval of library files (oralob.tcl, oralong.tcl) from within the 'C' code.  This fixes crash when calling Tcl_GetNameOfExecutable() without having first called Tcl_Init(interp).
- Correct a bug affecting the oralong command.  Attempting to write a zero length string into a long column, put the statement handle in an unrecoverable state. Thanks to Ulrich Schoebel (SchoebelU@spardat.at) for the alert.

## Version 3.2 March, 2001

Todd M. Helfter, Purdue University tmh@purdue.edu

- changed Makefile.in to depend on generic/*.h files.
- changed package to eval library files (oralob.tcl, oralong.tcl) from within the 'C' code.  This change removes the source lines from the pkgIndex.tcl file.  This allows the commands implemented in these files to be available with [interp create] and to those linking directly to the library.  The files will not be sourced with the [interp create -safe] as file I/O has been restricted in this case.
- added statement handle option utfmode to the oraconfig command. Setting this option to true causes oratcl to use the functions: Tcl_UtfToExternalDstring and Tcl_ExternalToUtfDString on string values in orasql, orabindexec, oraplexec, orafetch and oralong. (Note :: oralob is implemented with oraplexec, so it to is affected.)
- fixed a bug in oracols that was not reporting the correct precision of number fields on big-endian systems.

## Version 3.1 October, 2000

Todd M. Helfter, Purdue University tmh@purdue.edu

- applied patches from Don Libes (libes@cme.nist.gov) that allow Oracle 8.0.x to be used with this library.  The basic problem is that Oracle 8.0.x OCI library does not seem to know about LOB types.
- updated oratcl.c to build clean on a windows system.
- relocated configuration files to be common to unix and windows.
- corrected bug in Oratcl_Logon preventing remote_os_authent access. Thanks to Cesar Perez Fernandez (cpf06@tid.es) for the correction.
- added "loginhandle" option to orainfo to facilitate conversions from statement handle back to loginhandle.
- added the library file oralob.tcl to implement a new oralob command.
- added "lobpsize" to oraconfig to manage the piece size in oralob read/writes.
- added the library file oralong.tcl to implement a new oralong command.
- added "longpsize" to oraconfig to manage the piece size in oralong read/writes.
- reorganized the windows prebuilt files directory once again.

## Version 3.0.1 August, 2000

Todd M. Helfter, Purdue University tmh@purdue.edu

- oraautocom change to accept any value acceptable to Tcl_GetBooleanFromObj and to return the setting as "0" for off and "1" for on. This is a fix for TR#3573 and TR#3583.
- all commands changed to use Tcl_Hash values and a clientData structure.
- Handle limits are now imposed by the database/hardware. Modified the test suite to match.
- The define variables ORATCLLDAS and ORATCLSMTS no longer exist.
- oracols now takes optional arguments, array variable no longer set.
- Change oracols to accept optional configuration settings to retrieve information formerly available in the oramsg() array.
- add new command oraconfig to allow memory management of long fields binding, and fetch rows and null values.
- add new command oradesc to allow table describes.
- changed oracols to return the oracle defined byte size instead of the oratcl defined storage size.
- fixed a memory management problem with Oratcl_Clean().

## Version 3.0 June, 2000

Todd M. Helfter, Purdue University tmh@purdue.edu

- OCI 8 calls used exclusively.
- All oracle 7 and 6 support removed entirely.
- async support removed completely. Thus the commands orabreak, oracancel and orapoll no longer exist.
- add -commit flag to orasql and orabindexec.
- add command orainfo to return the output from OCIServerVersion(). extended orainfo to return oratcl version information.
- modified test suite.
- renamed oracurlist to orastmlist

## Version 2.7 August, 1999

Todd M. Helfter, Purdue University tmh@purdue.edu

- use Tcl_Obj type constructs for all commands.
- 2 new functions available in tcl as oraldalist - return a list of all opened ldas oracurlist $lda - return a list of all opened curs for an lda
- Oratcl_Fetch (orafetch) returns the correct number of spaces between columns.  Because of Tcl list operations, this is still a valid list.
old "@0 @1 @2" "foo  bar  rod" new "@0 @1 @2" "foo bar rod"

- Oratcl_FetchAll changed extensively. handle both of the following properly orafetch $cur {} {} foo 1 bar 2 orafetch $cur {} {} {foo 1 bar 2}
Greater tuning of the evaluation string.  No calls to strcpy, bcopy, or memset are used to find the replacement columns. So all the following work more efficiently

orafetch $cur {puts "@0 @1 @2"} orafetch $cur {puts "@0 @1 @2"} {}

## Version 2.6 September, 1999

Mariam Tariq, Scriptics Corporation mtariq@scriptics.com -Note: Oracle 7 OCI API is still used. Oracle 8 libraries still support the Oracle 7 calls. However, new Oracle 8 features such as functions to manipulate LOB's are not accessible by Oratcl. Oratcl needs to be rewritten with the new Oracle 8 API's to take advantage of the new features. -add support for Internationalization features of Tcl8.1 -add stub awareness -OCI 7 call called orlon does not work with some versions of Oracle 8i(e.g. version 8.1.5 on NT). So Oracle 8 OCILogon is used for logging in. The service context handle is then converted to an lda such that the Oracle 7 calls can be used again. Default is to use OCILogon. If using an Oracle 7 DB then -DVERSION7DB compile flag must be used to use orlon

## Version 2.5, November 1997

Change oratcl.c - add support for cursor variables returned by oraplexec, add 'parseonly'  option to orasql, add 'orabindexec' command, add 'async' option for orasql, add 'orapoll' and 'orabreak' commands, add windows .dll support, change orawritelong to allow writing of zero length file, add 'version' element to oramsg.  add tclvars to be bound on orafetch /w commands.  former keywords (async,parseonly,all,etc.) are now recognized as options (-async,-parseonly,-all,etc.)  check orafetch rc code for errors, return tcl_error on failure.  add atexit handler to call Oratcl_Kill, remove call to Oratcl_Kill on command deletion. Fix a problem in FetchAll where the argv[] command string is manipulated, caused problems in Tcl 8.0  Added 'rowid' element to oramsg array, valid after insert, update, delete, or select for update SQL statements.

configure/makefile - configure: change default to --enable-shared, makefile:  now makes libOratcl with a version number.  reorganize distribution directory with generic,unix,mac,win,doc,misc,samples directories.  Add explicit link with '-lc', might fix some problems.

win directory - windows makefile, .dll

include Osql from Dan R. Schenck in samples

wosql - modified to run without requiring TclX, remove unix-only code to allow to run in windows also.

## Version 2.41, December 1996

Change oratcl.c - zero out lda and hda before logon

Configure/makefile - fix problem when --exec-prefix= is different from --prefix,  include extra paths in library search, include compile time lib search flag since linker may prefer shared libs over static when both are present.

Change wosql - add server names from ~/.tnsnames.ora and Oracle home $ORACLE_HOME/network/admin/tnsnames.ora

## Version 2.4, September 1996

Change oratcl.c - add support for Tcl 7.5 packages.  fix orafetchall to quote two occurance of substiution char, and to accept a user defined substitution char.  add oramsg(ociinfo) index for features of how oratcl was compiled.  add initialized flag check to prevent reinitializing on subsequent 'load'.

Change wosql - add 'package require' for TclX. Include ODDIS as sample program.

changes to Makefile/configure - nearly a total rewrite, should allow Oratcl to be nearly independent of Tcl/Tk/TclX source directories.  Relies on Tcl/Tk/TclX to be installed properly, using tclConfig.sh (et.al) to get version numbers, library info, tclAppInit.c files, etc.  Also build libOratcl.so on request, using Oracle shared lib also.  Installs or updates and pkgIndex.tcl files in lib/tcl7.5.  Support Oracle 7.3.2 libraries (libclient.a, etc.)

New! - oratcl-capi, a C interface for Oratcl.  Experimental.  Feedback is welcome.

## Version 2.3, August, 1995

Change oratcl.c - support Tcl 7.4 release, hda area to support 64 bit Dec Alpha.  Always set oramsg(rows) to row processed count after oexec.  Fix bug in FetchAll that sometimes tries to reference beyond actual columns.

Change wosql - support Tk 4.0 release.

Change make/install to use newer autoconf 2.2.  Check for __fstd.o on Solaris, and mili.exp on AIX.

## Version 2.2, October, 1994

Change oratcl.c - change default nullvalue to "default", which performs current behavior, set oramsg(nullvalue) "" will give true null elements even for numeric data (potential incompatibility.)  clean up left over public functions to Oratcl_xxxx.  add last parameter to orlon(), which caused connect problems for some.

Change make/install to use autoconf.

## Version 2.11, April, 1994

Change oratcl.c - fix orasql to only call parse_columns() after DML, fixes bogus error in V7 after DDL.

## Version 2.1, February, 1994

Change oratcl.c - add optional commands to "orafetch" command, add colprecs and colscales to oracols (thanks to Dan Schenck); change init function to (int); avoid possible core dump in oralogon when connect to server failed; change how cursor handles are made

Wosql - use new orafetch when possible

## Version 2.0, November, 1993

Change oratcl.c to support Tcl 7.0+.  Change wosql for new pack syntax in Tk 3.3. Add oracancel to man page, and fixed reference to "errortxt"

New - Makefile and appinit.sed script.

## Version 1.0,  July, 1993

First general release, borrowed on concepts from my Sybtcl package.
