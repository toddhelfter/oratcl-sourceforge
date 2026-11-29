# Oratcl TODO

**Current test status**: 189 passed, 0 failed, 4 skipped (NLS mismatch) (prior environment); **169 passed, 0 failed, 0 skipped** against a live Oracle 23c (XEPDB1) database on Ubuntu/WSL2 with Tcl 9.1.0 — see Story 7

## Story 7: Build release packages for multiple platforms — COMPLETE

SourceForge downloads need updating: a fresh source `tar.gz` plus new prebuilt binaries for Windows and possibly macOS, matching the current 5.0 source. Historically these were cross-compiled; we don't currently have direct access to all target platforms, so this is broadly scoped pending investigation of what's actually feasible here.

**Closed out**: all three platforms Todd has hardware access to (Linux, macOS, Windows) now have 5.0 built and runtime-verified with a live Oracle 23c connection (`package require Oratcl` + `oralogon`). Full `make test` suite parity across all three is tracked separately as Story 15, since the Windows test harness needs rework before it can run there at all — that's a test-infrastructure gap, not a packaging gap, so it doesn't block closing this story.

**Current state (as of this writing):** SourceForge's "latest version" default download is still `oratcl45.tar.gz` (293.0 kB, from the 4.5 line) — no 4.6 *source* `tar.gz` was ever published as the default download, even though 4.6 existed on trunk. However, a 4.6 **Windows x64 binary** *was* published and still exists: [`Oratcl46-MSWin32-x64.zip`](https://sourceforge.net/projects/oratcl/files/oratcl/4.6/Oratcl46-MSWin32-x64.zip/download) (95,478 bytes, confirmed live) — so Windows builds for 4.6 did happen, just not a corresponding source release or 32-bit/macOS build. **Resolved**: this was not a mislabeling — contemporaneous email correspondence (October 2017, "Oratcl Windows Build") confirms Todd Helfter and Steve Shaw collaborated on exactly this: Shaw shared his own working Visual C build setup, and Todd confirmed a genuine working "Tcl 8.6.7/Tk 8.6.7 and Oratcl (head) 4.6 build on 64bit windows" — that's the direct origin of this x64 zip. (SourceForge note: the "Default Download" per-file checkbox under each file's settings controls which file is served from the `/files/latest/download` link; uncheck it on the old file / check it on the new one when a replacement is ready.)

- [x] Produce an updated source release tarball (`oratcl-5.0.tar.gz` or similar) from the final `main`/5.0 tree via `make dist` or equivalent — **done**: fixed the `make dist` rule (was missing `LICENSE`/`COPYRIGHT`/`INSTALL`), verified the resulting `oratcl-5.0.tar.gz` extracts and builds cleanly from scratch
- [x] Investigate Windows cross-compilation options from macOS/Linux (e.g. mingw-w64 toolchain) against an Oracle Instant Client SDK for Windows, matching how prior Windows binaries were built — **confirmed working, no Oracle SDK needed, no MSVC needed**:
  - Chosen over native MSVC since Shaw's own 2017 build setup is confirmed out of date (per Steve Shaw) and MSVC itself isn't readily available; `tclconfig/tcl.m4` already has first-class mingw-w64 cross-compile support built in (auto-detects `x86_64-w64-mingw32-gcc`/`ld`/`ar`/`ranlib`/`windres`), so this reuses the exact same `configure.in`/`Makefile.in` already proven on macOS — no separate `win/makefile.vc`/MSVC system needed. Tcl does also support building with MSVC (`win/makefile.vc`), but that's always been a licensed product few contributors actually own, which is itself a good reason to prefer the free mingw-w64 path for this project going forward
  - Confirmed `TEA_ADD_LIBS([])` is empty and Oratcl only ever loads Oracle's library dynamically at runtime (`LoadLibrary`/`GetProcAddress` on Windows, `dlopen`/`dlsym` elsewhere) — so cross-compiling needs **no real Oracle software at all**, not even for headers (verified: a build against a totally empty placeholder `sdk/include/` directory succeeds)
  - Verified end-to-end (standing in for WSL Ubuntu, using the identical `mingw-w64` GCC toolchain `apt install mingw-w64` would provide): cross-built Tcl 9.0.4 itself from source for Windows (`cd win && ./configure --host=x86_64-w64-mingw32 --enable-64bit && make && make install`), then cross-configured and built Oratcl (`./configure --host=x86_64-w64-mingw32 --with-tcl=<tcl-win-install>/lib --with-oracle-directory=<any dir with an empty sdk/include>`), producing a genuine `tcl9Oratcl50.dll` — confirmed via `objdump`: valid PE32+ x86-64 format, `Oratcl_Init` properly exported (matching Tcl's package-load convention), and its only imports are standard Windows CRT/system DLLs
  - Along the way, found and fixed **two real, previously-undiscovered bugs** in the `__WIN32__` code path, which has apparently never been compiled since the Tcl 9 port (no CI, no `win/` directory exists at all): a missing `int` return type on the `EXTERN Oratcl_Init` declaration (implicit-int is a hard error under modern C), and a local variable literally named `bool` in `oraautocom.c` colliding with the real `bool` keyword/macro now that Tcl 9's headers pull in `<stdbool.h>`
  - **Runtime-tested on an actual Windows machine — confirmed working**: Todd tested the published `Oratcl50-Windows-x64.zip` build on native Windows (mingw64-x64 TCL build, `tcltk91`) against Oracle Instant Client 23.26 and a live Oracle 23c (`XEPDB1`) database — set `ORACLE_HOME`/`ORACLE_LIBRARY` env vars and added the Instant Client dir to `PATH`, manually copied the Oratcl files into the Tcl `lib/` location (no installer), then `package require Oratcl` loaded cleanly reporting version `5.0`, and `oralogon oratcl50/<password>@XEPDB1` succeeded (returned logon handle `oratcl1`) after an initial expected `ORA-01005` with a wrong password. **`make test` could not be run in this pass** — the test harness (`tests/all.tcl` and friends) currently assumes a Unix shell/`make` environment and needs rework before it can run under native Windows PowerShell; tracked as Story 15
  - The mingw-w64 cross-compile toolchain itself is confirmed working as the *host* from more than one platform: both macOS (with `mingw-w64` installed via Homebrew) and Windows/WSL (Ubuntu, with `mingw-w64` via `apt`) successfully cross-build Tcl 9 and Oratcl for the `x86_64-w64-mingw32` Windows target, using the same `configure.in`/`Makefile.in` either way — this isn't a novel trick, Tcl's own `win/README` documents `--host=x86_64-w64-mingw32` cross-compiling from Unix as a first-class supported path
  - Exact recipe for WSL Ubuntu: `sudo apt install mingw-w64 build-essential`, then cross-build Tcl 9 from source (`win/configure --host=x86_64-w64-mingw32 --enable-64bit`), then `./configure --host=x86_64-w64-mingw32 --with-tcl=<path> --with-oracle-directory=<any placeholder dir with an empty sdk/include>` for Oratcl itself
  - [`doc/Oratcl_Users_Guide_and_Reference.md`](doc/Oratcl_Users_Guide_and_Reference.md)'s "MS Windows" section has been updated to match this verified workflow — same `ORACLE_HOME`/`ORACLE_LIBRARY` env vars as Unix/macOS (plus `PATH`), manual copy of the built DLL/`pkgIndex.tcl`/`oratcl_utils.tcl` into Tcl's `lib` dir pending an installer, and a note that the same Instant Client major version (23.x) is used consistently across Linux/macOS/Windows — Windows env-var handling across the historical versions of this doc has always been the trickiest part to get right
- [x] Investigate macOS binary builds (native, since we're on macOS) against Oracle Instant Client for macOS (arm64/x86_64), and whether a universal binary is feasible/desired — **confirmed feasible, proof-of-concept built successfully**:
  - `./configure --with-tcl=<tclConfig.sh dir> --with-oracle-directory=<instant client dir>` followed by `make` produces a working `libtcl9Oratcl5.0.dylib` (Mach-O arm64) against Tcl 9.0.2 and Oracle Instant Client 23.3
  - Verified it loads cleanly under `tclsh9.0` (`package require Oratcl`) and registers all expected commands, including the new `oralob2`
  - Set `env(ORACLE_LIBRARY)` to the full path of `libclntsh.dylib` directly when using an Instant Client layout (no `lib/` subdirectory) — the default `$ORACLE_HOME/lib/libclntsh.dylib` lookup only matches a traditional full Oracle Client install layout
  - Along the way, found and fixed a real build-system bug: `oralob2.c` (added in 5.0) was never registered in `configure.in`'s `TEA_ADD_SOURCES`, so every build was silently failing at link time (`undefined symbol _Oratcl_Lob2`) until now
  - **Runtime-tested against a live DB — confirmed working**: `package require Oratcl` loaded cleanly and `oralogon` succeeded against a live Oracle 23c database on macOS, same spot-check level as the Windows test (not the full `make test` suite — see Story 15)
  - Universal (arm64+x86_64) binary and Intel Mac builds not yet attempted
- [x] Native Linux build and full live-database test run — **done, 100% pass rate, confirms the whole Tcl 9 + Oracle 23c compatibility story end-to-end**: Todd built and ran Oratcl 5.0 on Ubuntu/WSL2 (Tcl 9.1.0, Oracle Instant Client 23.26) against a real, live Oracle 23c XE database (`XEPDB1`), producing `libtcl9Oratcl5.0.so` and running the full `make test` suite — **169 passed, 0 failed, 0 skipped**, including `unicode.test` (5/5, validating Story 3's Tcl 9 UTF-8 resolution) and `arraydml.test` (5/5, validating the Oracle 23c array-DML cursor fix). This is the first real-database verification of the entire 5.0 line, and also retroactively validates the Windows cross-compile approach (same `configure.in`/`Makefile.in`, same zero-Oracle-at-build-time design) since the only difference on Windows is the cross-compiler target.
- [x] Determine which Oracle client/SDK versions to target per platform — **decided**: Oracle 23c client is the standard going forward (matches the Oracle 23c compatibility work already done in 5.0)
- [x] Decide packaging/distribution format per platform — **decided**: both `tar.gz` and `.zip`, matching the already-built artifacts (`oratcl-5.0.tar.gz` for source, `.zip` for platform binaries — `.zip` in particular because Windows doesn't typically have `tar` available). **New consideration**: the 4.5 line was also distributed as RPMs ([`Oratcl-4.5-1.i386.rpm`](https://sourceforge.net/projects/oratcl/files/oratcl/4.5/Oratcl-4.5-1.i386.rpm/download), [`Oratcl-4.5-1.x86_64.rpm`](https://sourceforge.net/projects/oratcl/files/oratcl/4.5/Oratcl-4.5-1.x86_64.rpm/download), 2009) alongside `oratcl45_win.zip`/`oratcl45.tar.gz` — decide whether to resume RPM packaging for 5.0 (would need `rpmbuild` or `fpm`, neither currently installed/attempted)
- [x] Once 5.0 packages are ready, update SourceForge's "Default Download" flag to point at the new tarball/binaries instead of `oratcl45.tar.gz` — **done**, confirmed by Todd
- [x] Wire up the resulting artifacts to the GitHub Releases (feeding Story 4's GitHub→SourceForge sync) once built — **done and verified end-to-end**: [Oratcl 5.0](https://github.com/toddhelfter/oratcl-sourceforge/releases/tag/oratcl-5.0) published with `oratcl-5.0.tar.gz`, `Oratcl50-Darwin-arm64.zip`, and `Oratcl50-Windows-x64.zip` attached; the webhook fired and delivered successfully, confirmed live on SourceForge's Files page under `oratcl-5-0` (the `.` in the GitHub tag `oratcl-5.0` gets normalized to `-` in the SourceForge folder name) — the full GitHub→SourceForge release pipeline (Story 4) works
- [x] SourceForge's project-level "Operating System" Trove classifier only listed BSD/Linux/Windows despite shipping a macOS binary — **done**, Todd added the macOS/Darwin classifier via Project Admin → Categorization

## Story 8: Seamless/inline LOB handling (replace the PL/SQL-wrapper mindset)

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

**Moved here from Story 19** (findings made while converting `orafetch`, `oralob` and `oralong`; they
all depend on what becomes of the PL/SQL-wrapper commands and on fetching LONG and LOB values inline):

- [ ] **`orafetch` truncates `LONG` and `LONG RAW` to `longsize` without saying so** (default 40960 bytes): found while
  answering whether LONG can be handled inline. It already can -- `orafetch` returns a LONG column like any other column, up
  to `longsize`, and the manual documents `longsize` as the maximum returned -- but a 100,000-character LONG came back as
  exactly 40,960 characters with no error or warning, so a caller cannot tell a cut value from a complete one. Keep the cap
  but report it (for example in `oramsg`), or fetch it piecewise (`OCI_DYNAMIC_FETCH`, as `Oratcl_LongRead` does in
  `generic/oralong.c`) so there is no limit. The piecewise *write* (`OCI_DATA_AT_EXEC` plus `OCIStmtSetPieceInfo`, as in
  `Oratcl_LongWrite`) is the part that would let `oralong` be replaced by plain `orabind`/`orafetch` (Story 8)
- [x] `library/oralob.tcl`, `library/oralong.tcl`, `library/oralob2c.tcl` and `library/oralong2c.tcl` were stale: the
  generators targeted `tclsh8.4` and `$HOME/work/oratcl-head`, emitted an older C layout than `generic/oralob.c` and
  `generic/oralong.c` now have, and `library/oralob.tcl` had no `writeappend`, so the C files were in effect hand
  maintained. **Deleted in 5.0.1**, together with the `::oratcl::oralob(script)` variable in `generic/oralob.c` that
  named the generator; nothing built, installed or documented them. The Tcl source of `oralob` and `oralong` now lives
  only in `generic/oralob.c` and `generic/oralong.c`
- [ ] Decide whether `-table`/`-column` should keep refusing anything but plain and
  double-quoted names (`oralob2`, 5.0.1). It rejects table aliases, expressions, and database
  links (`table@link`); a view or synonym is the workaround. Revisit if users ask

## Story 9: Reconcile fixes with the HammerDBLtd/Oratcl (HammerDB) fork

HammerDB (now at [TPC-Council/HammerDB](https://github.com/TPC-Council/HammerDB)) still
uses Oratcl for Oracle connectivity, via a dedicated, actively-maintained fork now under
HammerDB's own GitHub organization: [HammerDBLtd/Oratcl](https://github.com/HammerDBLtd/Oratcl)
(originally created by Steve Shaw as `sm-shaw/Oratcl` from an independent SVN export in
2022, then transferred to the `HammerDBLtd` org — `sm-shaw/Oratcl` now 301-redirects
there; last pushed 2025-02-24). That fork has done its own separate Tcl 9 modernization
work in parallel with ours, so there's likely useful fixes to pull in both directions.

- [x] Compare `HammerDBLtd/Oratcl`'s Tcl 9 port approach against ours — notably commit
  `e4ec059` "Fix segfault in oraparse on Linux if utf8 not used in config", which
  redefines `ub4` as `Tcl_Size` in `oratypes.h`; check whether we're exposed to the same
  bug and whether our `5a30fb7` (`Tcl_Size` type mismatch fix) already covers it
  differently — **done, do not adopt `e4ec059`**:
  - Both projects hit the exact same bug: `generic/oraparse.c`'s `stln` variable, passed
    to `Tcl_GetStringFromObj()`, needs to be `Tcl_Size` under Tcl 9.
  - Ours (`5a30fb7`) retypes just that one local variable at its declaration site —
    surgical, leaves Oracle's real `ub4` OCI type (`unsigned int`, 4 bytes) untouched
    everywhere else.
  - Theirs (`e4ec059`) globally `#define ub4 Tcl_Size` in `oratypes.h`. This incidentally
    "fixes" `stln` too (it's declared `ub4`), but also silently changes `ub4`'s type
    across dozens of real OCI function-pointer parameters (`OCIHANDLEFREE`,
    `OCIINITIALIZE`, `OCITERMINATE`, etc. in `oratclTypes.h`). Oracle's actual
    `libclntsh` library is compiled independently with a true 4-byte `unsigned int ub4`
    baked into its ABI — on 64-bit Linux under Tcl 9, `Tcl_Size` is an 8-byte
    `ptrdiff_t`, so this risks passing wrong-sized arguments to real OCI calls across
    the whole codebase, not just the one case it was meant to fix.
  - Root cause trace: their earlier `4a19fc0` (Oct 2024) cast pointers to
    `(Tcl_Size *)` without resizing the underlying storage (`ub4 *alenp`, `ub4 stln`) —
    itself a latent buffer-overflow; `e4ec059` (Feb 2025) papered over the resulting
    segfault 4+ months later with the blanket macro redefinition instead of fixing the
    specific declarations.
- [x] Review their other Tcl 9 commits (`7fc9de3` Windows build, `4a19fc0` compiler
  warnings, `73f2726` initial Tcl 9 update) for anything worth adopting — **done**:
  - `73f2726` and `4a19fc0` mostly duplicate ground we've already covered (`CONST84`→
    `const`, `Tcl_Obj *CONST`→`*const`, per-variable `Tcl_Size` retyping) — nothing new
    to adopt.
  - `7fc9de3` updates `win/makefile.vc` for Tcl 9 (`tclstub86.lib` → `tclstub.lib`,
    since Tcl 9's stub lib dropped the Tcl-version suffix) — **this exposed a real
    gap**: `oratcl-sourceforge` has no `win/` directory at all, on `main` or on
    `oratcl-4-6-branch`. We currently have zero Windows build support; see Story 7
    (multi-platform release packages) for the follow-up.
- [x] Track down where/how the historical Intel-sponsored thread-safety work (bounty via
  Steve Shaw) actually landed — **done, and corrected**: Oratcl's thread-safety shipped
  in version 4.0 (December 2001), funded by Dionisios Pothos and Grid Intelligent
  Systems Ltd, UK (directly sourced in `CHANGELOG.md`) — Shaw and HammerOra (HammerDB's
  original name) were already using Oratcl at the time and needed that thread safety to
  drive TPC-C/TPC-H benchmark workloads with threaded Tcl, so he was a direct
  beneficiary/motivated user, not the funder of its creation. The "Intel bounty" framing
  in `ADOPTERS.md` was unsubstantiated (no corroborating source found) and has been
  corrected: Intel's real connection was conducting chipset performance testing using
  HammerDB, again depending on — not sponsoring — Oratcl's already-existing thread
  safety.
  - Note: Tcl threading support (`--enable-threads`) is a compile-time option, not a
    given — any thread-safety work needs to account for Oratcl being built against both
    threaded and non-threaded Tcl, and the corresponding OCI environment initialization
    mode (`OCI_THREADED` vs. not) needs to match how Tcl itself was built
- [ ] Consider reaching out to Steve Shaw directly, given the shared lineage and
  HammerDB's real-world dependency on Oratcl, to coordinate/share fixes going forward —
  Todd and Shaw have a long history of exactly this kind of direct collaboration (2006
  threading debugging, 2017 Windows build work, both per contemporaneous email
  correspondence — see `ADOPTERS.md`), so this has real precedent. Worth specifically
  asking whether Shaw still has his working Visual C build setup for Oratcl on Windows
  (see Story 7) and whether the `OCIStmtExecute` Windows threading issue they diagnosed
  in 2017 (an Oracle client bug, not Oratcl's) is relevant to the current 5.0 line.
- [x] Independent corroboration found of HammerOra's real-world dependency on Oratcl,
  pre-dating the 2017 Windows collaboration: Todd's own "High Performance Oracle RAC
  Cluster with Infiniband" document, written while at DataPipe (local-only copy in the
  gitignored `Scratch/` folder, not in this repo), shows DataPipe used "hammerora" (the
  "open source oracle load test tool") to run TPC-C-style benchmark workloads comparing
  UDP-over-ethernet vs. UDP-over-Infiniband vs. RDS-over-Infiniband, to determine the
  best network/SAN storage settings for Oracle RAC throughput — concrete evidence
  HammerOra (and thus transitively Oratcl) was in real production use for RAC
  performance tuning at Todd's own employer, independent of Shaw's involvement.


## Story 13: Decide the fate of legacy Unix platform support (HP-UX, Solaris/SPARC, AIX)

While investigating dead code from the old Windows/MSVC build era (see Story 7), found
that `generic/oratcl.c` still has a dedicated `#if defined(__hpux)` dynamic-loading
branch (`shl_load`/`shl_unload`, HP-UX's pre-`dlopen` API) alongside the standard
`dlopen`/`dlsym` path used everywhere else. No equivalent dedicated code path exists for
AIX or Solaris/SPARC specifically — those use the standard `dlopen` branch — but all
three are platforms the project historically supported and that Todd no longer has
access to test or verify:

- HP-UX: no build attempted since before 2005
- Solaris/SPARC: no access to hardware anymore
- AIX: no build attempted in 20+ years

- [ ] Decide whether to keep the HP-UX `shl_load` branch as-is (low cost to leave,
  untested but also unlikely to be exercised by anyone), or remove it and let HP-UX fall
  back to the standard `dlopen` path (uncertain whether modern HP-UX even still needs
  `shl_load`, or has long since supported plain `dlopen` too — would need someone with
  actual HP-UX access to confirm either way)
- [ ] Decide whether Solaris/SPARC and AIX remain officially "supported" platforms for
  5.0 given no ability to test them, and if so, how to message that (e.g. "best effort,
  untested" in README/Users Guide) vs. formally dropping them
- [ ] If any of these are dropped, update the Users Guide's Solaris chapter accordingly
  (currently untouched, written for Solaris 8/9/10 circa mid-2000s)

## Story 11: Learn from bagnongithub/oratcl (ODPI-C reimplementation)

Discovered [bagnongithub/oratcl](https://github.com/bagnongithub/oratcl) (doc site:
https://bagnongithub.github.io/oratcl/), by Miguel Bañón — a full, independent, MIT-licensed
reimplementation of the classic Oratcl API as "Oratcl 9.1", built on **ODPI-C 5.6.4**
instead of raw OCI, targeting Tcl 9. Actively maintained (commits through Aug 2026). This
isn't the HammerDB fork (Story 9) — a separate, unrelated derivative work — but it directly
and substantially overlaps with two of our open stories:

- **Solves Story 8 (inline LOB handling)** via an `inlineLobs` connection config option:
  when enabled, `orafetch` returns raw LOB data instead of LOB handles, transparently.
  Worth studying this design (and its `oralob size|read|write|trim|close` fallback API for
  when `inlineLobs` is off) as a reference before designing our own approach.
- **Solves a mature form of Story 9's thread-safety goal**: one global ODPI context per
  process, per-interpreter isolated handle registries, cross-interpreter connection
  "adoption" (sharing a physical `dpiConn*` via refcounted shared records + a per-connection
  operation gate that serializes all access), a persistent async worker thread pool with
  orphan-safe teardown, and behavioral-policy sync (autocommit, fetch sizes, failover
  policy) across adopters.

- [ ] Review the full `doc/oratcl.html`/`oratcl.n` reference and source at
  `bagnongithub/oratcl` in depth, particularly the per-connection "gate" and connection
  adoption mechanism, as prior art for Story 9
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

## Story 14: Recover content gaps between historical Users Guide drafts and the current living doc

While reviewing old drafts of the Users Guide kept for reference in a local, untracked
`Scratch/` folder (`.gitignore`d, not in the repo), found that two 2017 drafts — "Revision
2" and "Revision 3" (`OraTcl User's Guide and Reference 2-0.doc.pdf` / `3-0.doc.pdf`,
subtitled "Updated for OraTcl Version 4.6") — reorganized and extended the book beyond
"Revision 8" (2009–2012), which is the version [doc/Oratcl_Users_Guide_and_Reference.md](doc/Oratcl_Users_Guide_and_Reference.md)
was actually converted from. Since the current doc's lineage skips straight from Revision
8 to this Markdown conversion, none of Revision 2/3's additions ever made it in. Note:
the source PDFs themselves only exist locally in `Scratch/` right now (gitignored,
temporary) — they'd need to be re-located or re-extracted (`pdftotext -layout`) before
acting on any of this.

- [ ] **Oratcl Compatibility Matrix** — Revision 3 added a "Chapter 22 - Oratcl
  Compatibility Matrix" with a real (if sparsely-filled-in) table cross-referencing Oratcl
  versions (1.0 through 4.4) against Tcl versions (7.4–8.5) and Oracle versions (6 through
  11g), plus Y/N compatibility flags for some rows. Never present in Revision 8 or the
  current doc. Worth recreating as a maintained table extended through 5.0/Tcl 9/Oracle
  23c rather than resurrecting the old partial data verbatim
- [ ] **Consolidated "Environment Variables that influence OraTcl" reference section** —
  both Revision 2 and 3 planned a dedicated chapter documenting `ORACLE_SID`,
  `ORACLE_HOME`, and `ORACLE_LIBRARY` in one place (each got its own one-line stub
  definition, never fully fleshed out). The current doc still only explains these
  contextually, scattered across the Solaris/macOS/Windows platform-specific sections —
  consider adding a single consolidated reference section instead/in addition
- [ ] **"What's New" section** — both 2017 revisions reserved a "What's New" section right
  after the Preface/Acknowledgments, intended as release-note-style summary of changes,
  but it was left completely blank in both drafts and never written. Decide whether the
  living doc should finally add one (could mirror/link `CHANGELOG.md` rather than
  duplicating it). Partly addressed for 5.0.1: the guide now has an "Upgrading to Oratcl
  5.0.1" section (after the Release History) covering the behavior changes that can affect
  existing scripts; a general "What's New" for features is still open
- [ ] Minor/cosmetic, lower priority: Revision 3 split the "Extending TCL" chapter's
  history narrative into explicitly named "Tom Poindexter's recollections" / "Todd
  Helfter's recollections" subheadings — the current doc has the same recollection text
  but without those subheadings; consider adopting for readability

## Story 15: Achieve full `make test` parity on macOS and Windows

All three platforms Todd has hardware for (Linux, macOS, Windows) now have 5.0 built and
spot-checked against a live Oracle 23c database (`package require Oratcl` + `oralogon`
succeed — see Story 7). Only Linux/WSL2 has run the *full* `tests/all.tcl` suite
(169 passed, 0 failed, 0 skipped). macOS and Windows haven't, for different reasons.

- [ ] macOS: no particular blocker identified yet beyond not having prioritized it —
  revisit and run `make test` there now that a live DB connection is confirmed working
- [ ] Windows: currently can't run at all — the test harness assumes a Unix shell/`make`
  environment (`tests/all.tcl`, `tests/defs.tcl`, `tests/startup.tcl`) and PowerShell
  env-var syntax (`$env:VAR=`) differs from what the harness expects; needs investigation
  into whether `tclsh`-driven tests can run standalone without `make`, or whether the
  harness needs a PowerShell-compatible setup path
- [ ] Once both are running, update the top-of-file test status line to reflect combined
  pass/fail counts across all three platforms

## Story 16: Update and version-control the `oratcl.sourceforge.net` project website

`oratcl.sourceforge.net` is SourceForge's separate "Project Web" static-hosting service
(distinct from the Files area and from this git repo) — content is uploaded via
SFTP/SCP/rsync to `web.sourceforge.net:/home/project-web/oratcl/htdocs/`. It's badly
stale: the homepage still says "LATEST VERSION: ORATCL 4.5" (2009), and `manpage.html` is
the man2html-converted man page for Oratcl 4.4 (2006) — neither reflects the 5.0 work
(Tcl 9, Oracle 23c, `oralob2`, etc.). None of this site's HTML sources (`index.html`,
`changelog.html`, `manpage.html`) currently live in this repo, so there's no
version-controlled way to regenerate or diff them; only `doc/FAQ.html` and `doc/oratcl.html`
(the current 5.0 man page, man2html-converted from `doc/oratcl.n`) exist here, and it's
unclear whether `doc/FAQ.html` matches what's actually live on the site.

- [x] Pull down the current live site content (`index.html`, `changelog.html`, any other
  pages/images referenced in its sub-menu) and add it to the repo (e.g. under a new
  `doc/web/` directory) so it's version-controlled going forward — **done**: pulled via
  SFTP into `doc/web/`, renamed to match repo conventions (`manpage.html` → `oratcl.html`,
  `changelog.html` → `CHANGELOG.html`, `OraTcl_Users_Guide_and_Reference.pdf` →
  `Oratcl_Users_Guide_and_Reference.pdf`), `css/` and `images/` (including `backgrounds/`)
  carried over as-is
- [x] Update `index.html`'s "latest version" banner and body text for 5.0 (Tcl 9 port,
  Oracle 23c compatibility, new `oralob2` command, security hardening — see `CHANGELOG.md`)
  — **done**, also fixed dead links (`wiki.tcl.tk` → `wiki.tcl-lang.org`), repointed
  bug/feature links at SourceForge Tickets, added a GitHub repo link
- [x] Regenerate `manpage.html` from the current `doc/oratcl.n`/`doc/oratcl.html` (5.0,
  includes `oralob2`) instead of the stale 4.4 version — **done**, `doc/web/oratcl.html`
  wraps the already-current `doc/oratcl.html` body in the site's nav/CSS template
- [x] Verify `doc/FAQ.html` is current and republish it; update `changelog.html` to point
  at/mirror `CHANGELOG.md` — **done**: the live FAQ.html (pulled from the server) turned
  out to be more current than the in-repo `doc/FAQ.html` despite an older `$Id` tag
  (confirms the site was hand-edited post-2009 without keeping that tag in sync) — used it
  as the baseline, added a Tcl 9/Oracle 23c/5.0 row to the compatibility matrix, and fixed
  several dead/stale links (old CVS, SourceForge forum/bugs/patch URLs, bad email
  addresses). `CHANGELOG.html` now opens with a 5.0/4.6 summary linking to the full
  `CHANGELOG.md` on GitHub, with the original 4.5-and-earlier log preserved below.
- [x] Publish the updated site via SFTP/SCP/rsync per SourceForge's Project Web docs
  (`sftp <user>@web.sourceforge.net`, upload to `/home/project-web/oratcl/htdocs/`) —
  **done**: [`doc/web/deploy.sh`](doc/web/deploy.sh) removes the old stale filenames and
  uploads the renamed content via `sftp`
- [x] Post-publish visual pass (prompted by live screenshots of the deployed site on a
  widescreen monitor) — **done**:
  - The original CSS pinned `#header`/`#content` to 720/750px, leaving huge empty margins
    on widescreen displays; widened to `width:94%; max-width:1600px` (sidebar/mainbar
    split is margin-based, not percentage-based, so this didn't require touching that math)
  - Added `<meta name="viewport">` to all four pages (was missing entirely), bumped base
    font-size from `0.74em` to `1em`, added a `@media (max-width:700px)` breakpoint to
    stack the sidebar below mainbar instead of overflowing on narrow viewports, and
    removed `index.html`'s defunct W3C XHTML validator badge
  - A follow-up `max-width:75ch` added to `#mainbar p` for readability was reverted after
    a live screenshot showed it mismatched against the full-width `<h1>` heading
    underlines — confirmed looking right afterward and redeployed
- [ ] Decide whether to keep this a manual per-release publish step, or automate it (e.g.
  a GitHub Actions step triggered on release, alongside Story 4's GitHub→SourceForge
  Files sync)

## Story 17: Validate Oratcl 5.0 against Oracle 26AI

Oracle 26AI has just been released. We already track Oracle 12c/19c/21c/23c compatibility
(4.6/5.0, per the FAQ's compatibility matrix) — need to confirm 5.0 also works against
this newest release, download the [Instant Client](https://www.oracle.com/database/technologies/instant-client/downloads.html)
for it, and update the compatibility matrix/docs accordingly.

- [x] Run Oratcl 5.0's live-database test suite (`make test`) against a live Oracle 26AI
  server — **done**, from WSL2/Ubuntu (Tcl 9.1.0) using the existing Oracle 23c Instant
  Client (23.26) against a remote 26AI (`FREE`) database — confirms the existing 23c
  client is forward-compatible with a 26AI server; no new Instant Client download was
  actually needed for this pass. Nearly everything passed; two pre-existing tests broke
  due to 26AI wording/behavior changes, not build or connectivity issues:
  - `oradesc-2.0`/`oradesc-2.1` (`tests/oradesc.test`): 26AI capitalizes the error text —
    `ORA-04043: Object ... does not exist` (capital `O`) vs. the lowercase `object` the
    regexes still expect. Needs a test fix (case-insensitive match or updated literal).
  - `oraparse-2.1` (`tests/oraparse.test`): the second bad-SQL case
    (`select * from oratcl___tests v_number = 0`) now raises `ORA-03048` ("SQL reserved
    word '=' is not syntactically valid...") instead of the `ORA-00933` ("SQL command not
    properly ended") a 23c-era server reports for the same statement — a genuine
    server-side parser behavior change in 26AI, not an Oratcl bug. Also reconfirmed the
    existing `# TMH` note in that test: `oraparse` still requires wrapping in `catch` to
    get a usable return code instead of raising a bare Tcl error, which the test works
    around rather than exercises.
  - `orabindexec-1.4` ("too few bind values") newly **fails** against 26AI: binding only
    2 of 3 `:varname` placeholders now returns `0` (success) instead of raising
    `ORA-01008: not all variables bound` — looks like a real behavior change (either in
    26AI's OCI parse/bind validation, or a latent Oratcl bug this exposes) and needs
    investigation in `generic/orabindexec.c`/`generic/orabind.c`, not just a test update.
  - Also noted in passing: `generic/oratcl.c`'s `Oratcl_Checkerr` allocates a fixed
    `ORA_MSG_SIZE` (1000 bytes, `generic/oratclInt.h`) buffer for `OCIErrorGet` — 26AI
    error messages now append a `Help: https://docs.oracle.com/error-help/db/ora-NNNNN/`
    line, making messages meaningfully longer than older Oracle versions produced; worth
    checking whether any real-world message now gets silently truncated by that fixed
    buffer (`OCIErrorGet` gives no truncation indication) and bumping it if so.
- [x] Fix `tests/oradesc.test`'s `oradesc-2.0`/`-2.1` expected-error text for 26AI's
  capitalized `Object` wording — **done**: switched both from `-match regexp` to
  `-match glob` with the literal (now correctly-cased) `Object` text plus a trailing `*`
  to tolerate 26AI's appended `Help: ...` URL line, rather than reaching for a
  case-insensitive regex — a direct string/glob comparison is simpler and was all that
  was actually needed here
- [x] Decide how to handle `oraparse.test`'s version-dependent error codes (`ORA-00933`
  on older servers vs. `ORA-03048` on 26AI for the same malformed SQL) — **done**: split
  the old `tst(1)`/`tst(2)` loop (one test asserting an exact list of hardcoded codes)
  into two separate tests, `oraparse-2.1`/`oraparse-2.2`, one SQL string each, each
  asserting only `-returnCodes {1}` and `-match glob -result {ORA-*}` — no exact code or
  wording pinned down, since that's the server's business, not Oratcl's. Along the way,
  found the `catch` wrapping (and the `# TMH` comment claiming it was needed) was already
  stale: `generic/oraparse.c` has returned `TCL_ERROR` directly on a bad `OCI_StmtPrepare`
  since before this investigation, so both new tests call `oraparse` directly with no
  `catch`. Exact rc/error-text self-consistency is now covered separately in the new
  `oramsg.test` (below), which doesn't depend on which specific code a given server
  version assigns to a given malformed statement either.
- [x] Investigate the `orabindexec-1.4` regression (too-few-bind-values no longer errors)
  against 26AI — **partially done**: read through `generic/orabindexec.c` (a thin
  `Oratcl_Bind()` + `Oratcl_Exec()` wrapper, no logic of its own) and `generic/oraexec.c`
  (plain `OCIStmtExecute()`, no statement caching enabled anywhere) and found nothing in
  Oratcl's own C code that would explain OCI no longer raising `ORA-01008` — root cause
  (genuine 26AI engine behavior change vs. something about the test's 26AI run) is still
  unconfirmed, since diagnosing it further needs an actual 26AI connection this workspace
  doesn't have. Also worth noting: `orabindexec` is legacy Oratcl-2.x-era syntax, now
  superseded by `oraplexec`/`orasql`-style usage (nothing in `library/*.tcl` uses it
  internally, only `oraplexec`) — kept only for backwards compatibility with old scripts.
  Decided for now to just unblock the suite rather than guess at new expected output or
  remove the command: `orabindexec-1.4`/`-1.5` are skipped via a new
  `knownBug_orabindexec14` constraint in `tests/orabindexec.test`, pending either root-
  causing this on a real 26AI connection or a separate future decision to retire
  `orabindexec` outright
- [x] Check whether `ORA_MSG_SIZE` (`generic/oratclInt.h`, currently 1000 bytes) needs to
  be increased given 26AI's longer `Help:`-URL-suffixed error messages, and confirm
  `Oratcl_Checkerr` doesn't need to handle/detect truncation — **done**: bumped
  `ORA_MSG_SIZE` to Oracle's own `OCI_ERROR_MAXMSG_SIZE2` (3072 bytes, added as a new
  constant in `generic/oratclInt.h`), matching Oracle's documented recommendation for
  buffers passed to `OCIErrorGet()` since 26AI's `Help:` URL suffix was introduced.
  `Oratcl_Checkerr` itself doesn't need a code change — 3072 bytes is large enough in
  practice, and the existing code already just takes whatever `OCIErrorGet()` returns
- [x] Add a connection-level option to `oraconfig` to toggle the 26AI `Help:` URL suffix
  on/off per-session (wrapping `OCI_ATTR_SUPPRESS_ERROR_URL` on the environment handle,
  the same effect as the `ORA_SUPPRESS_ERROR_URL` env var but controllable from Tcl) —
  worth doing since some callers may want the shorter message back, or may be parsing/
  matching on exact error text elsewhere the way `tests/oradesc.test`/`oraparse.test` do
  — **done** for 5.0.1 as `oraconfig $stm suppresserrorurl ?bool?`, with tests in
  `tests/oramsg.test` (oramsg-3.x) and docs in the man page/Users Guide. Tested against a
  live 26AI (`FREE`) server: the `Help:` line appears by default and is dropped when set,
  and the `ORA_SUPPRESS_ERROR_URL` env var gives the same result. Found that the OCI client
  applies the attribute **process-wide** even though it's set on one logon's environment
  handle (setting it via one logon changes it for every existing and future logon), so it
  is documented as process-wide rather than per-connection. Setting it true raises a Tcl
  error on clients that lack the attribute; setting it false is a silent no-op there

- [x] Consider moving the bad-SQL/error-message tests out of `oraparse.test` into a
  dedicated `oramsg.test`, since they're really exercising `oramsg`'s error reporting more
  than `oraparse` itself — **done**: added `tests/oramsg.test` (registered in
  `tests/all.tcl`), asserting self-consistency rather than hardcoded codes — `rc` is a
  positive integer, the numeric prefix embedded in `error`'s `ORA-NNNNN:` text matches
  `rc` regardless of which code it is, `all`'s first two elements agree with the `rc`/
  `error` single-option accessors, and `rc`/`error` reset to `0`/`{}` after a subsequent
  successful parse on the same statement handle
- [x] Note any OCI-level incompatibilities or deprecations introduced in 26AI that affect
  `generic/oradefs.h`'s type/constant definitions (same category of work as the 23c SDK
  updates already done) — **done**: compared every `OCI*` macro in `generic/oradefs.h`
  (573) against the Oracle Client 23.26 SDK headers. 561 match. Four differ
  (`OCI_HTYPE_LAST` 29→40, `OCI_DTYPE_LAST` 86→87, `OCI_NON_BLOCKING` `0x40`→`0x80000000`,
  `OCI_DIRPATH_INPUT_UNKNOWN` `0x04`→`0x08`) and five no longer exist
  (`OCI_CACHE`, `OCI_NO_CACHE`, `OCI_KEEP_FETCH_STATE`, `OCI_STMT_SCROLLABLE_READONLY`,
  `OCI_ATTR_NO_CACHE`). None of the nine is referenced by any `generic/*.c` file, so no
  code change was needed; `OCI_ATTR_SUPPRESS_ERROR_URL` (676) was added for the new option
- [x] Once verified, add a 26AI column to the compatibility matrix in `doc/web/FAQ.html`
  (and the in-repo `doc/FAQ.html` if still tracked separately) and mention it in
  `CHANGELOG.md`/`doc/web/CHANGELOG.html` — **done** for 5.0.1: `doc/web/FAQ.html` has a
  `26ai` column (Tcl 9 → Oratcl 5.0.1; Tcl 8.4–8.6 left `Unknown` since only Tcl 9.1 was
  tested against 26AI). `doc/FAQ.html` has no matrix, so it needed no change

## Story 18: `Oratcl::utils` (`library/oratcl_utils.tcl`) packaging gap

While documenting `Oratcl::utils` (`logonBox`, `prettyDesc`, `getLogo`) for the Users
Guide, found that although the standard `./configure && make && make install` process
on Unix correctly installs `oratcl_utils.tcl` alongside `pkgIndex.tcl` (verified directly
in `Makefile.in`'s `install-lib-binaries` target, which iterates `$(PKG_TCL_SOURCES)`),
the **macOS build instructions in the Users Guide never run `make install` at all** —
they stop at `make` — and never mention copying `oratcl_utils.tcl`/`pkgIndex.tcl`
anywhere, unlike the Windows section which explicitly calls both out. Story 7's actual
macOS runtime test only verified `package require Oratcl` + `oralogon`, not
`Oratcl::utils`. The already-published `Oratcl50-Darwin-arm64.zip` (and possibly
`Oratcl50-Windows-x64.zip`, since that was also built via manual copy rather than a
scripted/automated step) may be missing `oratcl_utils.tcl` entirely.

- [x] Download and inspect the contents of the already-published `Oratcl50-Darwin-arm64.zip`
  and `Oratcl50-Windows-x64.zip` from the 5.0 GitHub release / SourceForge Files to confirm
  whether `oratcl_utils.tcl` and `pkgIndex.tcl` (with its `Oratcl::utils` line) are
  actually present — **done**: both zips contain `oratcl_utils.tcl` and a `pkgIndex.tcl`
  with the `Oratcl::utils 5.0` line, so the published 5.0 binaries are not missing them
- [ ] If missing, rebuild and republish corrected zips, and fix the Users Guide's macOS
  section to match the Windows section's explicit file-copy instructions (or to run
  `make install DESTDIR=...` instead of a manual copy) — the zips need no correction;
  the Users Guide's macOS section is still unfixed

Three candidate approaches were discussed for permanently closing this gap (no decision
made yet — Todd wants to think it over):

1. **Packaging script/`make` target** — add a `tools/`-style script (or new `Makefile.in`
   target) that runs `make install DESTDIR=<staging>` and zips the resulting `pkglibdir`
   contents, so every platform's distributable zip is built the same scripted way instead
   of by manual file copying. Lowest risk, smallest change, but doesn't prevent the
   underlying class of bug (a file silently missing from manual packaging) as robustly as
   the other two options — it just makes the *correct* path easier to follow.
2. **Freeze `oratcl_utils.tcl` into the C extension via `Tcl_Eval`** — at build time,
   embed the existing Tcl source as a C string constant and `Tcl_Eval()` it once near the
   end of `Oratcl_Init()` (just defining the procs, not calling them). Since
   `package require Tk` already only appears lazily *inside* `logonBox`/`getLogo`
   (never at file-source time in the current code), this preserves the existing
   "no Tk dependency unless you actually call a GUI proc" safety property automatically —
   nothing new to guard. Fully eliminates the possibility of the file going missing from
   a package (it's baked into the shared library/DLL itself), at the cost of losing
   accurate file/line attribution in Tcl error tracebacks originating from that embedded
   code, plus a small amount of added build complexity to keep the frozen copy in sync
   with the real `.tcl` source.
3. **Full native C reimplementation** (Todd's original instinct, same approach as
   `oralob`/`oralong`) — rewrite `logonBox`/`prettyDesc`/`getLogo` as real C functions
   using Tk's public C API (`Tk_InitStubs`, `Tk_PhotoPutBlock`, etc.) instead of
   evaluating Tcl script text. This is the most work by far (new `.c`/`.h` files, TK_STUBS
   build wiring in `configure.in`), and — unlike option 2 — does *not* get Tk-optionality
   for free: `Tk_InitStubs` must be called defensively (e.g. only when a GUI command is
   actually invoked, checking its return value and raising a normal Tcl error rather than
   hard-failing `Oratcl_Init()`/package load if Tk isn't present), since linking against
   Tk's stub table at all introduces a real dependency that has to be explicitly guarded
   wherever it's used, not just deferred like options 1 and 2 get automatically from the
   current Tcl-level design.

## Story 19: Modernize code standards and development process

Raised during the `oraconfig.c` review for 5.0.1, which fixed that file (single option
table, atomic multi-option sets, descriptive errors, `nullvalue` refcount fix). The same
treatment was then applied to `oralogon.c` and `oralogoff.c`. What's left is applying it to
the remaining files, plus a few follow-ups. **Story 20 (thread safety) is deliberately
sequenced after this story.**

**Standards now in the tree** (files are converted one at a time, as they're touched):
`.clang-format` (4 spaces, no tabs, Linux braces, 100 columns), `.clang-tidy` (the checks
and why some are disabled), and `make lint`, which runs clang-format, `gcc -Wall -Wextra
-Wshadow`, cppcheck and clang-tidy over `LINT_FILES` in `Makefile.in`. The files
converted so far are ticked in the checklist below. A
formatting-only change should be its own commit, verified by comparing the compiled
machine code (`objdump -d`, gcc -O2, with and without `TCL_THREADS`) before and after.

What the analyzers and review found in `oralogon.c`/`oralogoff.c` (all fixed for 5.0.1):
options were matched against `objv[2]` instead of `objv[i]` (so only the first option was
recognized, and `-failovercallback` could read past the end of `objv`); the password copy
was zeroed with `memset` right before `ckfree`, which gcc removes at `-O2`, so the 5.0
binaries never scrubbed it; the `attached` flag was inverted so a failed logon after a
good attach (e.g. a wrong password) skipped `OCI_ServerDetach`; `memset(NULL, ...)` on the
no-argument path; the logon's `ora_err` buffer was never freed.

Found in `oraclose.c`/`oraautocom.c`/`oracommit.c`/`oraroll.c` by reading them (the analyzers
reported nothing): `oraautocom` ignored the result of `Tcl_GetBooleanFromObj`, so a bad value
such as `onn` stored an uninitialized `int` as the logon's autocommit setting and returned
success; its usage error echoed the handle; `oracommit` and `oraroll` re-initialized
`ora_err` without freeing it. **Check each remaining file for the same patterns**, since
`make lint` does not catch them: an ignored `Tcl_Get*FromObj` result; `Tcl_WrongNumArgs(interp,
objc, ...)` (the second argument should be the number of leading words to echo, normally 1;
found in `oradesc.c`, `orainfo.c`, `oratcl.c`); and
`Tcl_DStringInit` on a buffer that may already hold memory (should be `Tcl_DStringSetLength(...,
0)`; the call right after allocating the struct is fine; candidates are in `orabind.c`,
`oradesc.c`, `oraexec.c`, `orainfo.c`, `oralong.c`).

Found in `oraplexec.c`/`orabreak.c`/`orasql.c`/`orabindexec.c`, again by reading (the
analyzers reported nothing): `orabindexec` called with too few arguments jumped to its
cleanup, which does `Tcl_DecrRefCount` on every argument, *before* the matching
`Tcl_IncrRefCount` calls, so it freed the caller's objects and segfaulted after enough
repetitions; `orasql ... -commit` ran the commit even when the statement had failed, and
the commit's `0` replaced the Oracle error message (and the commit's own return code was
ignored); the usage errors echoed the handle; `orabreak` leaked `ora_err`. **Also look for:**
an error return that jumps to a cleanup label before the resources it releases exist, and a
"post-step" (commit, close, free) that runs after a failure and overwrites the result.

The same work found that **`tests/orabindexec.test` had not run any test since `243a732`**
(the 26AI skip in PR #39): that commit replaced the first test's `test ... {` and
`-constraints` lines with a comment, so the file failed to load, and `all.tcl` printed the
error but counted nothing and still exited 0. The file is repaired (its other tests, 1.1 to
1.3 and 1.6, pass; 1.4 and 1.5 stay skipped for the 26AI behavior in Story 17), and
`tests/all.tcl` now lists files that fail to load and files with failing tests at the end
and exits 1, so `make test` fails on either. Worth knowing for Story 17: the claim there that
the rest of the suite was "unblocked" was based on a run that did not include this file.

Found in `oraopen.c`/`oraparse.c`/`oramsg.c`/`orafetch.c` (clang-tidy had one finding, a false
positive; the rest came from reading): `oraopen` called `Oratcl_StmFree` on a failed handle
allocation while the struct's pointer fields (`col_list`, `bind_list`, `nullvalue`,
`array_dml_errors`) were still uninitialized, and never initialized `iters`, which `oraexec`
reads; `orafetch` silently ignored `-datavariable`, `-dataarray` or `-command` given with no
value, and leaked the earlier reference when one was repeated; `oramsg`'s usage error echoed
every extra argument; `oraparse` leaked `ora_err`; stray `;;` and a heap array whose size is a
compile-time constant. **Also look for:** a free or cleanup routine called on a struct that
is only partly initialized, and struct fields that no constructor sets.

Found in `oraexec.c` (the analyzers found one `-Wextra` sign-compare warning; everything else
came from reading, then confirmed against the live database): closing a REF CURSOR handle that
is bound to a pending PL/SQL block, then executing the block, **segfaulted Tcl** (`orabind`
binds the address of a field inside the cursor handle's own struct and keeps its hash-entry
pointer; `oraclose` freed both and `oraexec` dereferenced the dead entry); every array DML
error text was a 3072-character string padded with NULs and stale bytes, because the length
passed to `Tcl_NewStringObj` was `sizeof(errbuf)`; a handle stayed in array DML mode for good
after one `orabind -arraydml`, so an ordinary statement that failed on it reported
`ORA-24381: error(s) in array DML` (and rc 24381) instead of its real error; `oramsg
arraydml_errors` kept reporting the errors of an earlier execute, and each execute leaked the
previous list. Fixed in `oraexec.c`, `oraclose.c` (clears the binding of a closing handle) and
`oraparse.c` (a re-parsed statement is ordinary again). Also restructured so an array DML
execute that fails with no batch errors falls into the normal error path instead of being
treated as success (by reading; I could not construct a case that reaches it). **A lesson
worth keeping:** I first removed the `OCI_HandleAlloc` of the batch-error handle, reasoning
that `OCI_ParamGet` overwrites the pointer, and the error entries came back empty (row 0, code
0, no text). `OCI_ParamGet` fills in a *pre-allocated* handle, so the allocation is required;
`arraydml-2.1` now guards it. **Also look for:** a hash-entry or handle pointer stored in one
object (`bindPtr`) that outlives the object it points to, and state set by one command
(`array_dml`) that no later command resets.

Found in `oralob2.c` (the analyzers reported nothing; `oralob2` had **no tests at all**, so
everything below was found by reading and confirmed against the live database): a CLOB was
silently truncated to about `lobpsize/4` characters (2,500 by default) because the read loop
only continued on `OCI_NEED_DATA`, which a one-piece read never returns, so it stopped after
one `OCILobRead2` call; every BLOB read failed with `ORA-24801` because the read amounts
were set for a character LOB (`char_amt` must be 0 for a BLOB); `-table` and `-column` were
pasted into the SELECT with no check (SQL injection); `-datavariable` naming an array
returned success without storing anything, because the result of `Tcl_ObjSetVar2` was
ignored; a NULL LOB returned an empty result instead of 0; a trailing option with no value was
silently dropped and reported as "all five options are required". Fixed, with a new
`tests/oralob2.test` that reads multi-byte CLOBs and BLOBs at buffer sizes from 1 to 100000.
The name check is a shared function, `Oratcl_IsSqlName` (declared in `oratclExtern.h`).
**Also look for:** a loop whose continue condition is one return code that the call never
produces; a SQL string built with `%s` from a script argument (`oralob.c`, `oralong.c`, and
anything using `snprintf` into SQL); the result of `Tcl_ObjSetVar2`/`Tcl_SetVar2Ex` ignored,
or a `Tcl_NewStringObj` name passed to it and never released.

Found in `oradesc.c` (analyzers again found nothing; the existing 12 tests passed): `oradesc $lda` with no
table name crashed Tcl (`objv[2]` read when `objc` is 2; the check was `objc < 2`); two synonyms pointing at each
other looped forever (`while (ora_rc == 4043)`, now capped at 32 hops, then ORA-01775); the synonym target was
rebuilt unquoted, so a mixed-case target was folded to upper case and not found; a synonym of a view did not work
(the synonym branch only tried `OCI_PTYPE_TABLE` afterwards); `oramsg` after `oradesc` concatenated the message of
every failed lookup (`Tcl_DStringInit` on a string that holds memory, then appends); the column type-name DString
was never freed. Fixed, with 12 new tests. Not a bug, checked: the column descriptors do not leak (RSS flat over
8000 describes of a 100-column table). **Also look for:** `objc` checked with `<` when the code indexes
`objv[n]`; a retry loop whose exit depends on the database eventually answering differently.

Found in `orabind.c` (analyzers: three `-Wextra` warnings and a clang-tidy "garbage value" that pointed at a real
uninitialized read; everything below came from reading, and all but the last four items were then reproduced live): a rebind copied the new value into the
buffer with no length check, so a value longer than `bindsize` overflowed the heap and killed Tcl (the first bind
checked, the rebind did not); the "cursor from the same login handle" test compared `StmPtr->logid` with
`LogPtr->logid`, where `LogPtr` is derived from `StmPtr` (always equal), so it never fired -- it now compares the
cursor's `logid`; the array DML check allowed only UPDATE and INSERT, and set `array_dml = 1` *before* the check, so a
refused `-arraydml` left the statement stuck in array mode; a second `orabind -arraydml` hit `else if (!array_dml)` and
did nothing, so `oraexec` ran the first lists again (rows inserted twice); an unbalanced name and a rebind of an unknown
name were silently ignored; on a failed bind the columns were freed while the OCI bind handles still pointed at
them; `arg_pcp_len` was read uninitialized in array mode; the `unicode` copy used `Tcl_GetUnicodeFromObj` (32-bit
`Tcl_UniChar` in Tcl 9) as 16-bit `utext`; `OCI_ATTR_MAXDATA_SIZE` was set from a `ub2` (truncates above 32 K).
A dead `Tcl_DecrRefCount` in the array callback would have been a double free (the column already releases the
list). Fixed with 11 new tests. The three `oraplexec` tests that passed a trailing name with no value now omit it.
**Also look for:** a check that compares a value with something derived from it; a flag set before the validation that
can refuse it; a "first time only" branch that makes the repeat call do nothing; handles Oracle still holds after the
memory behind them is freed.

Found in `oralob.c` (the analyzers reported nothing, and most of the file is Tcl in string literals, so formatting it
would only rewrap about 1,600 lines of string data; fixed in place instead, as decided with the maintainer): `lob_alloc`
error paths used an undefined `$stm` (the message was `can't read "stm"` instead of Oracle's); `lob_compare` took the
second lob's length from the first (`han2_siz` used `han1_len`), so lobs of different length compared equal; `lob_substr`
was missing a `return -code error` for a lob handle that is not open; `lob_trim` without `-length` trimmed to zero; `lob_write`
and `lob_substr` left `bindsize` changed on an error path; `lob_read` looped forever if a read returned nothing;
`oralob` options were not checked (`-oratcl_ok 5` would have replaced a constant). Fixed with 10 new tests; 8 of them fail
on the old code. **Also look for:** an error path that references a variable of another proc; a `return -code error`
missing after `set err_txt`; configuration changed before a step that can fail and restored only on success.

Found in `orainfo.c` (the analyzers reported only dead `rc` stores, an unused-parameter warning and an odd NULL check
in the list code; the bugs below came from reading, and the first three were not flagged by any tool): `orainfo release` and the numeric `nlsgetinfo` items declared the
output as a pointer (`ub4 *rlsnumb = 0`, `sb4 *nlsnumb = NULL`) and then passed `&rlsnumb`/`&nlsnumb`, so OCI wrote 4 bytes into
an 8-byte pointer and the code read the pointer back as the number; that works only on a little-endian machine (HP-UX,
Solaris/SPARC and AIX in Story 13 are big-endian); `nlsgetinfo` ignored its return code and returned an uninitialized
buffer on failure; `orainfo status` ignored its return code; `Tcl_DStringInit` on the logon handle's error string leaked it;
extra arguments were ignored everywhere; `Tcl_WrongNumArgs(interp, objc, ...)` repeated the arguments. Fixed with 10 new
tests. `orainfo release` reported `23.0.0.0.0` on 26ai because `OCIServerRelease` predates the 18c numbering; it now calls
`OCIServerRelease2` (fallback to the old call for a client older than 18c) and reports `23.26.3.0.0`. The `loginhandle` typo
alias stays. **Also look for:** an output parameter
declared as a pointer instead of a value; an OCI call whose return code is ignored before its output is used.

Found in `oralong.c` (analyzers: four sign-compare warnings and two narrowing conversions; the bugs below came from
reading and were reproduced live). **Security:** the SQL templates were `update %s set %s = :lng where rowid = '%s'` and
`select %s from %s where rowid = '%s'` with the *rowid* pasted in unchecked (unlike `oralob`, where the rowid is a bind
variable), so `oralong alloc ... -rowid "x' or '1'='1"` followed by `oralong write` updated more than one row (it also left
the session in `ORA-03127`, because a piecewise bind cannot run on several rows), and `-rowid "$rid' or id = 3 --"` read or
wrote a row the caller never named. Fixed by validating the rowid (letters, digits, `+`, `/`) and the table name in
`long_alloc`. Other bugs: an empty LONG (stored as NULL) failed to read with `ORA-01405`, raised on the *second* fetch inside
the piece loop; `OCI_NEED_DATA` was passed to `Oratcl_Checkerr` on every piece, so `oramsg` held `ORA-03130` after every
successful read and the text grew with the number of pieces; a read of a missing row returned an empty message;
`[oramsg $handle error]` used the LONG handle (`oralong.0`) where the statement handle `$stm` is needed, so every error was
replaced by `oramsg: handle oralong.0 not valid`; `longpsize` 0 looped forever; `longwrite` crashed on a variable that does
not exist (`Tcl_GetStringFromObj(NULL)`); `Tcl_ObjSetVar2` was unchecked. Checked and correct: the piece arithmetic of the
write loop (round trips at every size around 1, 2 and 3 pieces, for LONG and LONG RAW, match). Fixed with 9 new tests.
**Also look for:** a result code that is a normal *continue* signal (`OCI_NEED_DATA`) being handled as an error;
user text pasted *inside quotes* in SQL (`'%s'`), which escapes with a single `'`.

Found in `oratcl.c` part 1 (setup and lifecycle code; analyzers: unused parameters, wide multiplications, a `sizeof` of a
pointer, and clang-tidy null-dereference warnings that belong to part 2): `package require Oratcl` gave an empty error when
`ORACLE_LIBRARY` named a missing file, and an obscure `can't read "env(ORACLE_HOME)"` (with a leaked buffer) when neither
variable was set (reproduced); the missing-function check tested `OCIInitialize`, which is never called, so a library lacking a
function that is called without a check loaded and crashed later; `Oralob_Init`/`Oralong_Init` results were ignored;
`Oratcl_Checkerr` did `errstr[strlen(errstr) - 1] = '\0'`, one byte *before* the buffer when Oracle returned an empty message
(by reading only, not reproduced), and cut the last character of a message that did not end in a newline;
`Oratcl_ColAlloc` used `sizeof` of the pointer for three arrays (4 times too large), left rows after the first uninitialized
and had empty `if` bodies for failed allocations; `Oratcl_ColFree` tested the address of a LOB slot instead of the locator it
holds. Also: `tests/startup.tcl` exited 0 when `oratcl___tests` existed and stdin was closed, so `make test` passed without
running a test (a stale table from my own interrupted probe run showed it). Fixed, with `tests/load.test`.
**Also look for:** a check that tests a symbol nothing uses; an array index of `strlen(s) - 1` on a possibly empty string;
a test harness that can exit 0 without having run anything. **Note for part 2:** `Oratcl_ColDescribe` allocates the LOB
`valuep` buffer without zeroing it, and `Oratcl_ColFree` now frees the locator in every slot that is not NULL, so part 2 must
zero that buffer (or a failed descriptor allocation frees garbage).

Found in `oratcl.c` part 2 (the column code: `Oratcl_ColAppend`, `Oratcl_ColDescribe`, `Oratcl_Cols`, `Oratcl_Attributes`;
analyzers: sign and widening warnings, two variable scopes, and clang-tidy null-dereference warnings that were false positives
on a path `Oratcl_ColAlloc` already guarded). **Reproduced live:** `BINARY_FLOAT` and `BINARY_DOUBLE` were fetched into a buffer
of their *storage* size (4 and 8 bytes) although their text is longer, so `1.5` came back as `1.5E` and `2.25` as `2.25E+00`,
silently; a BLOB fetched with `orafetch` was built with `strlen`, so a value starting with a NUL byte was empty and any NUL cut
it short; the `unicode` option returned half of every value under Tcl 9 (`Tcl_UniChar` is 32 bits). **By reading:** every
error return in `Oratcl_ColAppend` leaked the result list and the LOB buffer, and none set a message (`orafetch` raised an error
with an empty text; `oraexec` checked only `== -1`); the results of `Tcl_ObjSetVar2` were ignored, so `-datavariable` naming an
array "succeeded"; `Oratcl_ColDescribe` allocated the LOB locator slots without zeroing them and did not give them to the
column until after the allocation loop, so a failure freed garbage and leaked the locators made so far; every early `return -1`
leaked the column list; `(longsize + 1) * fetchrows` was computed in `int`, so a large `longsize` with a large `fetchrows`
under-allocated the fetch buffer (`longsize` goes up to 2147483647); a statement with no columns would have been freed and
then stored in `col_list` (use after free; not reachable today, since only SELECT statements are described);
`Oratcl_Cols` appended to the interpreter's shared result object. **Checked and correct:** multi-byte CLOBs larger than
`lobpsize` (100,000 two-byte characters at `lobpsize` 1000), and LOB columns with `fetchrows` 5. Not changed:
`oracols $stm` without an option returns the names (`mode = 1`), not `all`; the `longsize` cap (see Story 8).
Fixed, with 6 new tests in `tests/orafetch.test`, four of which fail on the old code. **Also look for:** a buffer sized from
a type's *storage* size where the *text* form is what is fetched; a C string function (`strlen`, `strcpy`) applied to binary
data; arithmetic on `int` sizes that are multiplied before they are widened.

- [x] `oralob.c` PL/SQL injection: **checked, not exploitable as first suspected.** `oralob` is Tcl code held
  in C strings (not C), and `lob_alloc` only formats `-table`/`-column` into the PL/SQL block after `oradesc` has
  described the table and the column has matched a described column, so every injection attempt tried (`where`,
  `;`, a subquery, `@dblink`, a union in the column) was refused. The earlier note that an injected value ran
  arbitrary PL/SQL was wrong for `oralob`. What remains: Oracle accepts a comment or whitespace around a name
  (`oratcl_lob/**/`), so the text was not strictly a plain name; `lob_alloc` now also checks `-table` with the
  `oralob2` rule

- [x] Decide whether `oramsg` should keep wrapping its result in a one-element list. It appends
  to the interpreter's result list instead of setting it, so `oramsg $stm error` returned the
  message wrapped in braces whenever it contained spaces or newlines (visible as
  `{ORA-00942: ...}`), and `oramsg $stm all` was a list inside a list — **decided: fix it, for
  5.0.1**. Each option now returns the plain value and `all` a flat list of seven, which is what
  the man page always said (it also omitted `arraydml_errors` from the `all` format; fixed).
  Numeric options are unchanged, so scripts that only test `rc` are unaffected; scripts that
  unwrapped with `lindex` must drop that. Advantages: `string match ORA-* [oramsg $s error]`
  works, `foreach {rc err ...} [oramsg $s all]` works, `library/oralob.tcl` error messages no
  longer contain braces, and the workaround code in `tests/oramsg.test` is gone. Release note
  and the migration advice are in the CHANGELOG and the man page. The affected downstream
  users in ADOPTERS.md were not checked

- [x] Convert the `generic/*.c` files to the project style one at a time (format in its
  own commit, then fix what `make lint` reports). A file is done when it is formatted,
  `make lint` passes with it, and it is listed in `LINT_FILES` in `Makefile.in`. **23 of 23
  done.** Remaining files are listed smallest first (line counts in parentheses):
  - [x] `oraconfig.c` (265)
  - [x] `oralogoff.c` (92)
  - [x] `oralogon.c` (445)
  - [x] `oraclose.c` (69)
  - [x] `oraautocom.c` (70)
  - [x] `oracommit.c` (82)
  - [x] `oraroll.c` (82)
  - [x] `oraplexec.c` (92)
  - [x] `orabreak.c` (107)
  - [x] `orasql.c` (118)
  - [x] `orabindexec.c` (119)
  - [x] `oraopen.c` (155)
  - [x] `oraparse.c` (181)
  - [x] `oramsg.c` (190)
  - [x] `orafetch.c` (246)
  - [x] `oraexec.c` (356)
  - [x] `oralob2.c` (376)
  - [x] `oradesc.c` (465)
  - [x] `orabind.c` (534)
  - [x] `oralob.c` (844; embedded Tcl, bugs fixed in place, deliberately not in `LINT_FILES`)
  - [x] `orainfo.c` (890)
  - [x] `oralong.c` (903; embedded Tcl kept as data between `clang-format off`/`on`)
  - [x] `oratcl.c` (1769; done in two parts: setup and lifecycle code, then the column code)
- [x] Compiler warnings: every one of the 23 `generic/*.c` files is clean under `-Wall -Wextra` (checked 2026-11-29,
  and `make lint` checks 22 of them with `-Wshadow` too), and the build now uses `-Wextra`. It could not be done in
  `Makefile.in`, because `CFLAGS_WARNING` is substituted from the shared TEA macro (`tclconfig/tcl.m4`: `-Wall` for GCC,
  empty for any other compiler); `configure.in` now appends `-Wextra` when `$GCC = yes`. `configure` was patched by hand
  with the same text, because it was generated by Autoconf 2.72 and a regeneration with another version would rewrite the
  whole file (the next regeneration with 2.72 will produce the same result from `configure.in`). A clean rebuild gives no
  warnings
- [x] Add a `.clang-format` and static analysis (`clang-tidy` and/or `cppcheck`) —
  **done** (see above); both run through `make lint`
- [x] Apply the `oraconfig.c` cleanups elsewhere: `ckalloc`'d arrays whose size is known at
  compile time, hand-counted buffer sizes, copy-pasted validation blocks, and the `CONST`
  macro (`oratypes.h`) in favor of `const`. For `goto common_exit`: it is a fine C idiom
  *when the label releases something*, so keep it there, but (a) never jump to it before
  the things it releases have been acquired (`orabindexec.c` did, and crashed), and (b)
  where the label only does `return tcl_return;` (as in most of the small files) prefer a
  plain `return`
  **Done (5.0.1):** the `ckalloc`'d arrays, hand-counted buffers and copy-pasted validation blocks were
  fixed file by file during the conversion; `CONST` is now `const` in every Oratcl source and header (56
  uses; `oratypes.h`, Oracle's own header, still defines it; machine code verified identical for all 23
  files); and a plain `return` replaces `goto common_exit` in `oraautocom.c`, `orabreak.c`, `oraclose.c`,
  `oracommit.c`, `oraexec.c`, `oralogoff.c`, `oraroll.c` and `orasql.c`. The gotos that remain (`oradesc.c`,
  `orafetch.c`, `oralogon.c`, `oralong.c`, `oraparse.c`, `orabindexec.c`, `oraplexec.c`, `oratcl.c`) all
  jump to a label that releases something
- [x] `suppresserrorurl` is process-wide (the OCI client ignores the per-environment scope) while every `oraconfig`
  option is per statement handle. **Resolved in 5.0.1: it moved out of `oraconfig` into a new `oraclient` command** for
  the settings of the Oracle client library, which apply to the whole process (the option had never been released, so
  there is no alias). Tested before deciding: the option, set through one logon, also changed a *new* logon (so it is
  process-wide), and `ORA_SUPPRESS_ERROR_URL` set from Tcl after the first logon changed nothing *when the attribute had
  been set explicitly to 0 first* (an explicit attribute overrides the variable); with no attribute set, a variable set late
  did take effect and stayed in effect after it was removed, so the client's reading of it is not "once, at start". So `oraclient suppresserrorurl` keeps the script's choice under a mutex and `oralogon`
  applies it to each new environment before it attaches, which also covers `oralogon`'s own errors (ORA-01017), the case
  `oraconfig` could not. Rejected: an `oralogon` option (it returns a per-connection handle, but the setting is global,
  so a later logon would silently change every open connection); a per-logon flag that strips the `Help:` line in
  `Oratcl_Checkerr` (depends on Oracle's message format). `oraclient nls_lang` was added with it: the client reads
  `NLS_LANG` once per process, at the first logon (tested), so it is refused afterwards instead of being ignored
  (Story 21). Other process-wide settings that could join `oraclient` later: `TNS_ADMIN`, session pool parameters (Story 22)

## Story 20: Thread safety for Tcl 9 (high priority; starts after Story 19)

Tcl 9 is always threaded, and Oratcl already requires it (`Tcl_InitStubs(interp, "9.0", 0)`
in `Oratcl_Init`), so every Oratcl user is now one `package require Thread` away from running
it on several threads. Thread safety should be treated as a correctness requirement, not an
option. Raised while reviewing `oralogon.c` for 5.0.1.

**Sequencing: start this after Story 19 is finished.** Too many half-finished changes at
once rarely end well, and tasks 2 and 3 below touch `orainfo.c`, `oraexec.c` and
`oratcl.c`, which Story 19 has not converted yet. Doing the style conversion first means
the thread-safety changes land in files that are already formatted and lint-clean, and
stay small and reviewable. The release that carries this work is to be decided then
(provisionally 5.0.2).

**What was checked (2026-11-29):**
- Build configuration is fine: `configure.in` calls `TEA_ENABLE_THREADS` (default on) and the
  generated Makefile defines `-DTCL_THREADS=1 -DUSE_THREAD_ALLOC=1 -D_REENTRANT=1 -D_THREAD_SAFE=1`.
- Per-interpreter state is correct: `OratclState` is the command `clientData`, so each
  interpreter (and so each thread) has its own logon and statement handle tables. Handles are
  therefore not shareable between threads.
- A `Thread`-package stress test (each thread: load package, `oralogon`, `orasql`/`orafetch`,
  a failing parse, `orainfo server`, `oralogoff`) passed with 1, 2 and 4 threads against
  Oracle 26AI (`FREE`), with correct results. With 8 simultaneous threads every logon failed
  with `ORA-12516`: the Free listener refusing a connection burst, not an Oratcl fault, so
  keep the test at 4 threads or fewer.
- The object files show only two mutable file-scope buffers besides the `OCI_*`
  function-pointer table (`nm *.o`).

**Findings, and the four tasks that fix them:**

- [ ] 1. `generic/oralogon.c` requests `OCI_THREADED` only under `#ifdef TCL_THREADS`. With
  Tcl 9 that is a vestige: always set `OCI_THREADED` (the `OCI_EnvCreate` mode is built in
  `envmode`, so this is a two-line change) and drop the `#ifdef`. Decide what
  `--disable-threads` should do now that threads cannot be disabled in Tcl 9: `TEA_ENABLE_THREADS`
  still honors it, which would build a non-threaded OCI environment inside a threaded Tcl
- [ ] 2. Replace the `static` buffer that every thread shares with a local buffer:
  `static char errbuf[ORA_MSG_SIZE]` in `generic/oraexec.c` (the array-DML error path, where
  threads can genuinely overwrite each other's messages). The other one, `static text svr` in
  `generic/orainfo.c`, was removed in 5.0.1 when `orainfo.c` was converted (Story 19)
- [ ] 3. `Oratcl_Init` (`generic/oratcl.c`; since 5.0.1 the load is in `Oratcl_OpenClient` and `Oratcl_LoadSymbols`,
  so the once-only part can wrap those two calls) runs the `dlopen` and rewrites the process-wide
  `OCI_*` function-pointer table once per interpreter, with no lock, while other threads may
  be calling through the table. Resolve the library and symbols exactly once under a
  `Tcl_Mutex` (or equivalent once-flag), keep the per-interpreter setup per-interpreter,
  and decide how a failed load is remembered (and that a later interpreter must not
  `dlclose` a handle another interpreter is using)
- [ ] 4. Add `tests/threads.test` (registered in `tests/all.tcl`): N threads (4 or fewer, see
  `ORA-12516` above) each load Oratcl, log on, run a query and check the fetched value, run a
  failing parse, call `orainfo server`/`version`/`release`, and log off; assert every thread
  got correct results. Use a tcltest constraint that skips it when `package require Thread`
  fails. The stress script used for this review is the model

**Follow-ups found along the way:**

- [ ] Run the threaded test under ThreadSanitizer. It could not be run during the review:
  GCC 11's `libtsan` aborts with "unexpected memory mapping" on this WSL2 kernel
  (6.18, `setarch -R` does not help). It needs `sudo sysctl vm.mmap_rnd_bits=28` or a newer
  compiler. Build the library with `-fsanitize=thread` and run `tclsh` with `libtsan` preloaded.
  Related to the ASan/UBSan item in Story 23
- [ ] Check the TAF failover callback (`callback_fn` in `generic/oralogon.c`): it evaluates a
  Tcl script in `LogPtr->interp` from inside an OCI call. That is only safe if OCI invokes it
  on the interpreter's own thread, which is believed but not verified; if OCI can call it
  from another thread it must hand off with `Tcl_ThreadQueueEvent`
- [ ] Document the threading rules in the Users Guide and man page: one Oratcl interpreter per
  thread, logon and statement handles belong to the interpreter that created them and cannot
  be passed between threads, and each thread opens its own connections

## Story 21: Make the Oracle client character set UTF-8 by default (`NLS_LANG`)

Tcl strings are UTF-8, but Oratcl hands them to OCI as raw bytes and lets the *client*
character set decide what they mean. That set comes from `NLS_LANG`, and when `NLS_LANG` is
unset the Oracle client falls back to `US7ASCII`, which was also the database default when
Oratcl was first written. Oracle 26ai databases default to `AL32UTF8`, so the old default no
longer matches. Found while reviewing `orabind.c` for 5.0.1.

**What was seen (2026-11-29, Oracle 26ai `FREE`, Instant Client 23.26, `NLS_LANG` unset):**
`orabind $s :a héllo` on `select :a from dual` returned `h??llo` (6 characters); the same
script with `NLS_LANG=.AL32UTF8` returned `héllo` (5). `select userenv('language') from dual`
reports `AMERICAN_AMERICA.AL32UTF8` either way, because it describes the database, not the
client, so it does not show the problem. Any non-ASCII text silently becomes `?` unless the
user knows to set `NLS_LANG`.

- [ ] **`oraclient nls_lang` exists (5.0.1)**: it sets `NLS_LANG` from Tcl before the first logon and refuses to
  change it afterwards, because the Oracle client reads `NLS_LANG` once per process, at the first logon (tested: a value
  set after the first logon is ignored by every later logon, so the character set cannot be changed per connection through
  `NLS_LANG`; `OCIEnvNlsCreate` below can). What remains of this story is to make UTF-8 the *default* without the script
  having to ask
- [ ] Decide the approach. Leading option: create the OCI environment in `Oratcl_Logon`
  (`generic/oralogon.c`, the `OCI_EnvCreate` call) with `OCIEnvNlsCreate` and the UTF-8
  character set ids (`OCI_UTF8ID`, 873) so Oratcl always talks UTF-8 to Oracle and ignores
  `NLS_LANG`, since Tcl strings are UTF-8 anyway. Alternative: use UTF-8 only when `NLS_LANG`
  is unset, so an explicit setting still wins. `OCIEnvNlsCreate` must be loaded the same way
  as `OCIEnvCreate` (`DLSYM` in `generic/oratcl.c`, typedef in `generic/oratcl.h`)
- [ ] Decide what the deprecated `oraconfig utfmode` and `unicode` options do afterwards.
  `utfmode` converts a bound value with `Tcl_UtfToExternalDString` (the system encoding), which
  is wrong once the client is UTF-8; `unicode` binds UTF-16 and is already deprecated.
  `unicode` was broken under Tcl 9 on both sides: `oratcl.c` and `orabind.c` read and wrote Oracle's 16-bit `utext` as Tcl's
  `Tcl_UniChar`, which is 32 bits wide in Tcl 9 (`typedef int Tcl_UniChar`), so `select 'abc' from dual` returned
  `U+FFFD U+FFFD c` and a bound `h\u00e9llo` arrived as `h`. **Both are fixed in 5.0.1** (they now convert with
  `Tcl_UtfToChar16DString`/`Tcl_Char16ToUtfDString`, and a test round-trips `h\u00e9llo \u2603`), so the option works again; whether
  to keep it, given that it is deprecated and a UTF-8 client makes it unnecessary, is still open
- [ ] `oraconfig unicode` writes its deprecation warning with `fprintf(stderr, ...)`; a
  library shouldn't write to stderr directly, route it through Tcl's channel/log API
- [ ] Check every place that converts text on the way in or out: `orabind.c`, `orafetch.c`
  and the column buffers, `oraexec.c` (array DML passes the Tcl UTF-8 bytes unconverted),
  `oralong.c`, `oralob.c` and `oralob2.c` (`oralob2` counts CLOB characters, so it depends on
  the client character set), and the error text from `OCIErrorGet`
- [ ] Byte versus character lengths: with a multi-byte client character set a `VARCHAR2(10)`
  column can need up to 40 bytes, so check the fetch buffer sizes (`orafetch`, `oracols`)
  and `bindsize`
- [ ] Tests that put non-ASCII text through bind, fetch, CLOB and error messages; they must not
  depend on the caller's `NLS_LANG`
- [ ] Document it in the Users Guide and man page, and in the "Upgrading to Oratcl 5.0.x"
  section as a behavior change (CLAUDE.md rule), because a script written against a
  single-byte client character set will now see UTF-8

## Story 22: Adopt newer OCI functions and Oracle 26ai features

Oratcl still calls the OCI functions it was written against. Oracle has since added newer
versions of several of them, and the 26ai database adds column types and login methods that
need driver support. Raised by the maintainer while reviewing `orainfo.c` for 5.0.1, where
`OCIServerRelease` reported `23.0.0.0.0` on 26ai and `OCIServerRelease2` reports the full
`23.26.3.0.0` (that one is done). **Sequencing:** start this after Story 19 (most of the
OCI table is loaded in `generic/oratcl.c`, which is the last file to convert) and after
Story 21 (the client character set changes how text lengths are counted).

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
- [ ] `OCIEnvCreate` to `OCIEnvNlsCreate`: already tracked in Story 21 (UTF-8 client)
- [ ] `orainfo server` can use the version text that `OCIServerRelease2` already returns
  instead of a separate `OCIServerVersion` call
- [ ] Session pools (`OCISessionPoolCreate`) instead of one `OCIServerAttach` +
  `OCISessionBegin` per logon: a different kind of change (it affects `oralogon`,
  `oralogoff`, and Story 20's threading rules), so decide whether it belongs here
- [ ] For every call adopted: keep the older call as a fallback while a client older than the
  call is supported (`orainfo release` does this: `OCIServerRelease2` is used when the
  symbol loads, `OCIServerRelease` otherwise), add a test, and add a CHANGELOG entry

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

- [ ] Type names and sizes in `oradesc`/`oracols` for `BOOLEAN`, `VECTOR` and `JSON`
  (`Oratcl_Attributes`), with tests
- [ ] Decide how `VECTOR` and `JSON` should be fetched and bound: as text (works today), or
  natively (a vector as a Tcl list of numbers through `OCI_ATTR_VECTOR_*`, JSON as binary
  `OSON`). Binding a vector from a Tcl list is the part that needs design
- [ ] `BOOLEAN` binds and fetches as a native type (`SQLT_BOL`) rather than as the text `T`/`F`
- [ ] Token-based login for Azure AD and OCI IAM OAuth2 (single sign-on): session attributes
  such as `OCI_ATTR_TOKEN` in `oralogon`, which is a new authentication path rather than a
  column type
- [ ] Unicode 15 text: covered by Story 21 (the client character set)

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

- [ ] Add a short "Oracle 26ai" section to the Users Guide listing which of the above work
  today (with a one-line example each) and which need the changes in this story
- [ ] Add a few tests that exercise 26ai-only SQL through Oratcl (`BOOLEAN`, `VECTOR`,
  `SELECT` without `FROM`, a property graph query), each skipped cleanly on an older database
  with a `testConstraint`

## Story 23: Sanitizers and continuous integration

Everything that checks Oratcl today is run by hand, against a live Oracle database on the
maintainer's machine. These two items were moved here from the Story 19 follow-ups. Notes for
whoever does them, from running the suite many times during Story 19:

- The live suite needs a database and credentials, which it reads only from the environment
  (`ORA_TEST_USER`, `ORA_TEST_PW`, `ORA_TEST_SERVER`); `make test` exits non-zero on a failed test, a test
  file that fails to load, or (since 5.0.1) a leftover `oratcl___tests` table that stops the run
  (`tests/startup.tcl`). `tests/defs.tcl` sets `NLS_LANG` to `AMERICAN_AMERICA.AL32UTF8` when it is unset
  (see Story 21)
- `make lint` needs no database, only `gcc`, `clang-format`, `clang-tidy` and `cppcheck`, so it can be a
  separate, fast CI job
- An ASan/UBSan build means compiling `generic/*.c` with `-fsanitize=address,undefined`; `tclsh` itself is
  not instrumented, so it needs the sanitizer runtime preloaded. ThreadSanitizer cannot be run on the
  maintainer's WSL2 kernel (Story 20), which is another reason to do this in CI

- [ ] Run the live-database suite under AddressSanitizer/UBSan (and/or valgrind) to catch
  lifetime bugs like the `nullvalue` refcount problem fixed in `oraconfig.c`
- [ ] Add CI (GitHub Actions; there is no `.github/` yet): build against Tcl 9 and run the
  full suite against an Oracle Free container, the same edition as the `FREE` database
  used for 26AI validation, so tests no longer only run by hand
