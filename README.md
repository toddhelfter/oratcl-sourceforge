# Oratcl

Oratcl is a [Tcl](https://www.tcl-lang.org/) extension that provides access to an Oracle
Database server via the Oracle Call Interface (OCI). It adds Tcl commands to log in to an
Oracle server, send SQL or PL/SQL, read results back as Tcl lists, manage transactions, and
work with LOBs — without requiring any Oracle-side PL/SQL wrappers for the common cases.

> **Status:** 5.1 in development; 5.0.2 was ported to Tcl 9 and verified against Oracle 23c and 26ai, with the
> remaining work tracked in [TODO.md](TODO.md); see [CHANGELOG.md](CHANGELOG.md) for what changed.
> For the project's origin, ownership history, and related projects, see [WIKI.md](WIKI.md).

## Features

- Multiple simultaneous connections to the same or different Oracle servers
- Send SQL or anonymous PL/SQL blocks to the server
- Row caching for efficient fetches; results returned as Tcl lists
- Cursor variables returned from PL/SQL (Oracle 7.2+)
- User-defined NULL value substitution
- Stored procedure calls with return value access
- Column name/length/datatype introspection (`oradesc`)
- Oracle message/error code feedback
- LOB (CLOB/BLOB) read/write, including a native OCI-based implementation (`oralob2`,
  added in 5.0) alongside the original PL/SQL-wrapper-based implementation (`oralob`)
- Commit / rollback / autocommit control
- TAF (Transparent Application Failover) callback support
- Asynchronous (non-blocking) execution mode

## Quick start

```tcl
package require Oratcl
package require -exact Oratcl 5.1

set lda [oralogon scott/tiger@mydb]
set stm [oraopen $lda]
oraparse $stm "select ename, sal from emp where deptno = :dept"
orabind $stm dept 10
oraexec $stm
while {[orafetch $stm row] == 0} {
    puts $row
}
oraclose $stm
oralogoff $lda
```

Tcl namespace names are case-sensitive. `::Oratcl::` is used for new utilities;
`::oratcl::` is a distinct legacy namespace. Documented lowercase interfaces such as
`::oratcl::codes`, `::oratcl::longread` and `::oratcl::longwrite` retain their names and
remain supported. Existing global commands such as `oralogon` also remain supported.

### Command reference (core)

| Command | Purpose |
|---|---|
| `oralogon` | Connect to an Oracle server |
| `::Oratcl::logonDialog` | Open a Tk dialog to connect (Tk loaded on demand) |
| `::Oratcl::tableWizard` | Browse and edit a table using an existing connection (Tk loaded on demand) |
| `oralogoff` | Disconnect |
| `oraping` | Check whether a connection is live |
| `oraopen` / `oraclose` | Open/close a statement handle |
| `oraparse` | Parse SQL or PL/SQL on a statement handle |
| `orabind` | Bind a value to a placeholder |
| `oraexec` | Execute a parsed statement |
| `orafetch` | Fetch the next row |
| `orasql` | Parse + bind + execute + fetch in one call |
| `orabindexec` | Bind and execute a parsed statement |
| `oraplexec` | Execute PL/SQL and fetch output binds |
| `oracols` | Describe result-set columns |
| `oradesc` | Describe a table's columns |
| `oracommit` / `oraroll` / `oraautocom` | Transaction control |
| `orabreak` | Cancel a long-running operation |
| `oraconfig` | Get/set per-handle configuration |
| `oraclient` | Get/set process-wide Oracle client settings (`suppresserrorurl`, `nls_lang`) |
| `orainfo` | Logon/statement handle introspection |
| `oramsg` | Last Oracle error message/code |
| `oralob2` | Read a CLOB or BLOB with native OCI calls |
| `oralob` | Read/write LOBs (a Tcl procedure over the PL/SQL `DBMS_LOB` package) |
| `oralong` | Read/write `LONG` columns (a Tcl procedure over `::oratcl::longread` / `::oratcl::longwrite`) |
| `::oratcl::longread` / `::oratcl::longwrite` | Read/write `LONG` columns (the commands `oralong` uses) |
| `oraldalist` / `orastmlist` | List the open logon and statement handles |

The full command reference (syntax, arguments, return values) is in
[doc/oratcl.html](doc/oratcl.html) (also available as an nroff man page at
[doc/oratcl.n](doc/oratcl.n)). See [doc/FAQ.html](doc/FAQ.html) for platform build notes,
SQL*NET/`tnsnames.ora` configuration, and date-format troubleshooting.

For a full tutorial-style walkthrough (installation on Windows/macOS/Solaris/Linux,
connection management, transactions, PL/SQL, LOBs, array DML, multithreading, async
processing, CGI usage, and more, with real worked examples), see
[doc/Oratcl_Users_Guide_and_Reference.md](doc/Oratcl_Users_Guide_and_Reference.md) — a Markdown conversion of Todd Helfter's
original 87-page "Oratcl User's Guide and Reference".

## Building

```sh
./configure --with-tcl=/path/to/tclConfig.sh/dir --with-oracle-directory=/path/to/sdk/parent
make
make install
```

Oratcl is built against a working Tcl 9 installation (uses `tclConfig.sh`); no Oracle
client software, headers, or libraries are actually required at build time on any
platform — Oratcl loads the Oracle client library dynamically at runtime instead. Windows
builds are done by cross-compiling from macOS/Linux (including WSL) with the free
`mingw-w64` toolchain — no MSVC/Visual Studio required. See [INSTALL](INSTALL) for the
full set of `configure` options, per-platform notes, and the Windows cross-compile recipe.

## Project links

- [WIKI.md](WIKI.md) — project origin, ownership history, and related/derivative projects
- [ADOPTERS.md](ADOPTERS.md) — known projects/products built on Oratcl
- [TODO.md](TODO.md) — current and planned work
- [CHANGELOG.md](CHANGELOG.md) — detailed version-by-version changes (Markdown, most recent
  first; converted from the original plain-text `ChangeLog`/`ChangeLog.2003`, now removed)

## Bug reports / contributing

Please open an issue or pull request on GitHub. When reporting a problem, please include:

- Oratcl version
- Tcl/Tk version
- Oracle server and OCI client library version
- Operating system
- `configure` switches used (see `config.status`)
- Compiler used
- A minimal SQL/Oratcl reproduction, and relevant table/view/procedure definitions

## License

Oratcl is Copyright (c) 2000-2026 Todd M. Helfter and is released under a permissive
BSD-style license — see [LICENSE](LICENSE) for the full text.
