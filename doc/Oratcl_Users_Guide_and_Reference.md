# Oratcl User's Guide and Reference

### Scripting Oracle applications with the Tcl/Tk language

By Todd M. Helfter

> Converted to Markdown from the original 87-page "Oratcl User's Guide and Reference"
> (Revision 8, OpenOffice.org 3.1, originally authored 2009). The source PDF circulated
> publicly includes an identifying home mailing address on its title page, which has been
> redacted here. `Oratcl_Users_Guide_and_Reference.pdf` is generated from this file for each
> release (the 2009 PDF is no longer distributed). Figures/screenshots from the original are
> noted as captions but not reproduced inline. See also the condensed [doc/oratcl.html](oratcl.html)
> man-page-style reference and [doc/FAQ.html](FAQ.html).

## Preface

Tcl is an extraordinary scripting language superior to many other Unix shell languages. It was created by John Ousterhout in the late 80’s. A comprehensive History of Tcl is available in John’s own words from: http://www.tcl.tk/about/history.html

Without this original spark of creative genius and that of Oratcl’s creator Tom Poindexter, there would be no point to this book.

This book is meant to be a guide to all levels of expertise in using the functionality provided by the Oratcl extension of the TCL language. It is assumed that the reader of this book will have a basic understanding of the use of the TCL language. This book will not attempt to instruct in the use of TCL beyond the examples required to demonstrate how to use TCL to interact with the Oracle database. There are many fine books on the Tcl language, I personally can recommend “Practical Programming in TCL and TK” by Brent B. Welch, Ken Jones and Jeffrey Hobbs.. It is particularly important for those considering the use of Oratcl to understand the use of TCL, especially it’s concepts of lists, hashes, and string manipulation.

## Acknowledgments

There are several individuals and organizations I need to thank. I’m sure that there are many more of you, please don’t feel left out.

Tom Poindexter : Tom is the creator and first advocate of Oratcl. He was involved with this project long before I came along. I would like to thank him for his efforts and support and for always having the time for a newcomer with some upgrade requests. Tom asked me to take over as the project administrator in 1999, and since that time, I’ve tried to keep Oratcl as close to his original design as possible.

Purdue University : In the mid 90’s, I became involved with a project at Purdue University called ACmaint 3.0. This project used embedded Tcl interpreters and was designed to be database agnostic. As a database developer with a track record, I was added to the development team to work on migration methods from an older version and Oracle integration and performance tuning. The original design used a pseudo- tty running Sql*Plus and a series of pipelines to allow Tcl (version 7.2) to pattern match the output into success or failure results. The addition of Oratcl to this process allowed for a 60% performance increase. The University as a whole benefited from Oratcl, but personally I must thank a few individuals: John Steele, Scott Ksander and Rob Stanfield for creating a work environment where personal IT interests could be pursued. Go Boilers

Datapipe : My former employer Datapipe, later merged into Rackspace, supported my efforts to write this book with donated hardware and personal encouragement.

My wife Anne : For always suggesting I can do things a little bit better, and for unfailingly showing interest in my computer hobbies.

## Extending TCL

Tcl is an interpreted language. Tcl is embeddable and extensible, and has been widely used since its creation in 1988 by John Ousterhout. There are many available extensions to the Tcl language. Since the addition of the loadable package mechanism to Tcl, these extension are now referred to as packages. Before the package command was added, ‘C’ based extensions to the Tcl language had to be compiled and linked into the Tcl shell program. Thus it is common to see references to ‘oratclsh’ in the early documentation of the Oratcl extension. In fact, Oracle corporation still includes an ‘oratclsh’ program with the database up to and including Oracle 11g. This version of the Oratcl extension is quite old and has some non-public functionality added to it by Oracle. Checking my 11g database, I see that the provided oratclsh uses Tcl version 8.2.3. and a customized Oratcl version, I believe based on the Oratcl 2.3 release. I will have to get Tom Poindexter to confirm.

Tom Poindexter adds the following historic recollection of his efforts.

“I started development of Oratcl after the project I was working on at the time began using Oracle as a database system during the summer of 1993. I had been using Tcl for about one and a half years at a previous job, where I developed Sybtcl, a Tcl interface to the Sybase database system. Developing Sybtcl, and applications using Tcl/Tk and Sybtcl, proved to me that Tcl/Tk was a great tool for rapid development of systems and application programs.”

“I borrowed heavily from Sybtcl while I was developing Oratcl. While the two C interfaces libraries (DB-Lib for Sybase, OCI for Oracle) were quite different, the structure of the two Tcl interfaces roughly followed the same principles, namely that interface should simplify common tasks, while still allowing the programmer access to database specific functionality. In November 1994, I started a consultantcy practice, and landed a long term contract at a large company that had both Sybase and Oratcl database systems, to I was able to make enhancements to both Sybtcl and Oratcl during that time, until 2001 when I closed my consultantcy to join a local technology start-up.”

“I wasn't aware of Oracle developers using Oratcl until I received an email from one of the Oracle Enterprise Manager (OEM) developers. He told me that his team was using Tcl and Oratcl to build the next version of that product (I seem to recall that the first email from the OEM developer was in 1995.) I only exchanged brief emails with that developer, and a patch or two. One of the more strange emails was from Oracle's legal department, asking *me* to accept liability for Oracle using my code. I replied that Oracle was free to use my software, as long as they abided by the terms of the Oratcl license agreement, which was similar to the Tcl/Tk license agreement at the time (BSD style license, but with a notice clause to be printed in any documentation.) Oracle did publish the Oratcl copyright notice in the Oracle Enterprise Manager Administrator's manual for many years, until the original OEM functionality was deprecated by newer code. I believe Oracle continues to ship Tcl and Oratcl code in recent versions, at least the last time I checked.”

My own efforts were a little vague in my own mind. However, having found my old email archive, I've dug up the following efforts.

- Aug. 1997 – Worked with Tom Poindexter to get Oratcl to work with Oracle 7.3 on Windows 95.

- Aug. 1997 – Contributed the idea and sample code for 'orabindexec' and 'orasql -parseonly'. Tom chose a slightly different implementation from the sample code. This came about from a need to batch process a lot of data with Oratcl. (First seen in Oratcl 2.5b1 and working in 2.5b2)

- Aug. 1997 – Bug report : Oratcl caused page fault in Wish4.2 on windows, leaving child processes running in the background. Tom fixed in Oratcl 2.5b2

- Sep. 1998 – Oratcl takes on a large role in batch processing of various education computing tasks at Purdue University.

- Oct. 1998 – Bug report that orafetch mis-handled arguments in Tcl 8.0. Especially after an oraplexec call.

- Dec. 1998 – contributed the first test suite for Oratcl 2.5

- Dec. 1998 – in combination with another developer (John Jackson), contributed an oratcl based DB-backup for Oracle hot backups to the Amanda software community.

- Jul 1999 – Very, very early stab at Oratcl 2.5 in a 64b Solaris (2.7) environment with Tcl8.2

- Jul. 1999 – Scriptics corp. took over responsibility for Oratcl CVS repository.

- Aug. 1999 – A joint effort between myself and John Jackson at Purdue University, we contributed the 'oraldalist' and 'oracurlist' functions for Oratcl 2.6. Corrected the argument handling of the Oratcl_Fetchall() 'C' routine to properly handle list arguments. Removed several calls to strcpy(), bcopy() and memset() for even better performance. And utilized GetListObjElements() instead of the older string based version SplitList() for proper return values from Orafetch().

- Aug. 1999 – Determined that calling TclpUnloadFile() on the Oracle library file caused core dumps on exit. (This condition existed up through Oracle 9i and possibly 10). This was caused by the Oracle library performing an atexit() call. If the library was unloaded, the atexit() was pointing to a null address and core dumped. This all started with some of the new features of Tcl 8.1.0 and did not occur in Tcl 8.0.5. As a result the Tcl team rewrote the package commands to allow the unload to be skipped.

- Aug. 1999 – Contributed the code for Oratcl 2.6 to use Tcl slave and secure interpreters. Improved the 'oraopen' command to only allow it to open statement handles on login handles opened in the same interpreter. Enhanced the oralogoff command to only close connections opened in the same interpreter.

- Apr. 2000 – Converted Oratcl to use OCI8, released as Oratcl 2.8 and shortly after, renamed to Oratcl 3.0 by request for Tom Poindexter. This was primarily because 3.0 was not 100% backwards compatible with 2.x. It was at this time that Tom officially passed the 'official developer' torch for Oratcl to me.

- Jun 2000 – Oratcl 3.0 released for production.

- Aug 2001 – Oratcl 4.0 released, this is the first thread-safe version of Oratcl, compatible with the 'thread' Tcl package.

## Oratcl Release History

Version 1.0, July, 1993 Version 2.0, November, 1993 Version 2.1, February, 1994 Version 2.11, April, 1994 Version 2.2, October, 1994 Version 2.3, August, 1995 Version 2.4, September 1996 Version 2.41, December 1996 Version 2.5, November 1997 Version 2.6 September, 1999 Version 2.7 August, 1999 Version 3.0 June, 2000 Version 3.0.1 August, 2000 Version 3.1 October, 2000 Version 3.2 March, 2001 Version 3.3 August, 2001 Version 4.3 November, 2004 Version 4.4 March, 2005 Version 5.0 October, 2026 Version 5.0.1 Version 5.0.2

## Upgrading to Oratcl 5.1

**Table Wizard.** `::Oratcl::tableWizard` was previously unavailable and is now included in `package require Oratcl`. Existing scripts need no changes unless they define their own command by that name. It uses a caller-owned connection and can commit or roll back all work on it; see the GUI utilities section before using it.

Earlier 5.1 development builds could destroy an existing application window and return
an error if its name conflicted with the wizard, or replace an existing Tcl command.
The wizard now skips occupied names. Use its returned window path rather than assuming
a name; scripts that retried after a collision may no longer need to.

Earlier 5.1 development builds displayed and edited DATE and TIMESTAMP values with
fixed formats including an era. The wizard now uses the session's `NLS_DATE_FORMAT`
and `NLS_TIMESTAMP_FORMAT` for both display and input. Before editing, choose formats
that include the time, fractional seconds, century and era when those are needed:
Oracle can default omitted components and change the stored value. Unchanged values
and the original values used for row matching retain their full precision.

**Logon dialog.** `::Oratcl::utils::logonBox` is removed. Replace calls, including imported `logonBox` calls, with `::Oratcl::logonDialog`, which is supplied by `package require Oratcl` without requiring `Oratcl::utils`. The new dialog rejects unknown options, incomplete option-value pairs, invalid `-type` values and a second concurrent dialog instead of printing, ignoring or replacing them; update callers accordingly. Closing the window cancels the modal dialog, edited usernames and passwords are no longer truncated to 30 characters, credentials are passed as data rather than evaluated as Tcl, passwords are cleared from its internal variable on exit, and it does not attempt an optional `topmost` command. The internal `limitEntry` helper is removed, and the logo uses a namespaced image name; scripts relying on either must change. Tk is still required only when the dialog is invoked.

**Utility package.** The separate `Oratcl::utils` package is removed; `package require Oratcl::utils` no longer works with the 5.1 distribution. Replace it with `package require Oratcl`, which includes the logon dialog. Its Tcl source remains in the source distribution for building, not as a separate runtime package.

The dialog now accepts `--image path` to replace its default logo; this option was previously rejected. Scripts may remove any workaround for that rejection. Use a format supported by the installed Tk image handlers (for example PNG); an unreadable or unsupported file raises an error.

The dialog now accepts `-async boolean`, previously an unknown option, and has an asynchronous connection toggle. It defaults to off, preserving synchronous connections. Set `-async 1` or select the toggle to pass `-async` to `oralogon`; scripts using an async connection must handle pending operations as described under asynchronous transaction processing.

**Formatted table descriptions.** `Oratcl::utils::prettyDesc` previously printed a formatted table description and has been removed. Replace `Oratcl::utils::prettyDesc $handle $table` with `puts [oradesc $handle $table --format table]`. Earlier 5.1 development builds accepted `-format sqlplus`; use `--format table` or `-format table` instead. The option returns a formatted string without printing it and omits the old leading blank lines and trailing padding; `oradesc` without the option still returns the structured list. Its wrong-argument message now includes the option, so scripts matching that text must allow for the change.

**Connection tracing labels.** Previously `oraconfig` rejected a logon handle; it now accepts one for `module`, `action` and `clientidentifier`. Existing statement-handle options and scripts need no changes, except scripts that relied on a logon handle being rejected. Labels are opt-in and can be set or cleared as shown below.

**Connection autocommit.** Earlier 5.1 development builds rejected `oraconfig $lda autocommit` and did not show the mode in Table Wizard. The option now reads or sets the same per-logon mode as `oraautocom`, and `oraconfig $lda` includes an `autocommit` pair. Scripts comparing the complete option list must allow the additional pair; scripts relying on this option being rejected must change. The wizard displays the mode and periodically refreshes it. Setting the mode does not itself commit or roll back pending work; Commit and Rollback remain available.

**Async operations must finish before the connection is reused.** Earlier versions could treat an incomplete async commit or rollback as an error, advance a composite command prematurely, or allow another operation onto the same connection. `oracommit`, `oraroll`, `oraping`, `oraparse`, `oraexec`, `orafetch`, `orasql`, `orabindexec` and `oraplexec` can return `OCI_STILL_EXECUTING` (-3123). Repeat the same command with the same arguments until it completes, or cancel it with `orabreak`. A conflicting command now raises `{ORATCL ASYNC_BUSY}`, including in a variable trace while async fetch assigns its output; a changed retry raises `{ORATCL ASYNC_RETRY}`. `oramsg` and `orastmlist` remain available while waiting. `orabreak` can now take a logon handle for a pending operation as well as a statement handle. Cancellation and some internal metadata, LOB, LONG and logoff calls wait synchronously, even on an async connection, and can block without a built-in deadline. Scripts that relied on an incomplete commit being an error, changed arguments while polling, or overlapped commands must change accordingly.

**Async cancellation recovery.** Previously, if the interrupted call and reset both returned ORA-01013, `orabreak` reported the reset error and left the connection unavailable. It now makes one best-effort recovery ping and reset when `OCIPing` is available; interpreter cleanup does the same. The ping can flush queued OCI work, and cancellation cannot establish whether an interrupted transaction took effect. Recovery can block without a deadline and is not guaranteed. Scripts that relied on this particular error must handle a possible success; on failure, continue to retry `orabreak` before reusing the connection and reconcile transaction outcomes as needed.

**Package version and native BOOLEAN.** This development version provides `Oratcl 5.1`; change exact 5.0.2 package requirements to 5.1. Previously BOOLEAN columns were fetched as text, and binds were strings. That remains the default. To fetch native BOOLEAN as `1`/`0`, set `oraconfig $stm nativeboolean 1` before parsing the query. Use `orabind $stm -boolean :b true` for a native Boolean bind and `orabind $stm -boolean :b {}` for SQL NULL. Existing `nullvalue` handling applies to fetched NULLs. `oraconfig $stm` now includes `nativeboolean` in its option list; scripts comparing the entire list must allow the new pair. Native support depends on the Oracle client and server; an older client may describe a SQL BOOLEAN as another type, in which case this option does not change it.

**Ordinary binds are incremental, and missing binds are checked before execution.** Previously a later `orabind` could only replace names bound by the first call; it can now add names, and values not rebound remain in use on the parsed statement. Bind every placeholder before `oraexec`, `orabindexec` or `oraplexec`. Previously Oracle normally reported ORA-01008, but a freshly described SELECT could execute without reporting an unbound placeholder. Oratcl now raises an error before execution for SELECT, DML and anonymous PL/SQL, sets `oramsg $stm rc` to 1008 itself (this is not an Oracle return code in this case), and sets Tcl's `-errorcode` to `{ORATCL MISSING_BIND}`. Scripts that match Oracle's error text should instead check that error code or `oramsg rc`. After this pre-execution error, bind the missing value and retry `oraexec` or `orabindexec`; `oraplexec` parses again, so supply all bindings when retrying it.

## Upgrading to Oratcl 5.0.2

Oratcl 5.0.2 has a few changes that an existing script could notice.

**The client character set is UTF-8 unless NLS_LANG names one.** When NLS_LANG is unset, or has no character set part (AMERICAN_AMERICA), Oratcl now asks the Oracle client for AL32UTF8. Before, the client fell back to US7ASCII, so a non-ASCII character in a bind value, a statement or a fetched row became a question mark unless the script set NLS_LANG itself. A script that set NLS_LANG=.AL32UTF8 (or any NLS_LANG with a character set) behaves as before: an NLS_LANG that names a character set always wins.

**oraconfig utfmode and unicode are removed.** They are now an error like any unknown option, and oraconfig no longer lists them. utfmode converted values to and from the system encoding, which is wrong for a UTF-8 client, and unicode (deprecated since 5.0) bound and fetched UTF-16. Delete them from scripts and let the client character set be UTF-8: leave NLS_LANG unset, or use .AL32UTF8. If you must use a client character set that is not UTF-8, set NLS_LANG for it; Oratcl no longer converts, so it passes Tcl's UTF-8 bytes as they are, and only ASCII text is safe.

**oradesc and oracols name the Oracle 23ai and 26ai column types.** A BOOLEAN, VECTOR or JSON column used to be reported as UNKNOWN, and a VECTOR or JSON column as 8200 bytes with a meaningless precision and scale. They are now named BOOLEAN, VECTOR and JSON, and the precision of a VECTOR is its number of dimensions (0 for a flexible vector) and the scale 0. They are fetched as text (a BOOLEAN as T or F, a VECTOR as `[1.5E+000,2.5E+000]`, a JSON column as its document), and this needs an Oracle 23ai or later client: a 19c client describes a VECTOR as a CLOB and fetches a BOOLEAN as 1 or 0. Before, a VECTOR whose text was longer than 8200 bytes, or a JSON document longer than that, came back cut off without any error; a VECTOR is now fetched whole (the buffer is sized from its dimensions and format), and a JSON document uses longsize (default 40960 bytes) and is an error that names longsize if it does not fit.

**A LONG or LONG RAW value longer than longsize is an error.** orafetch used to cut it off at longsize (40960 by default) without a word, so a script could not tell a cut value from a complete one. It now raises an error that names the column and longsize (`column V: the LONG value is longer than 40960 characters; raise longsize with oraconfig`), as it already did for a JSON document. If a script fetches long values, set longsize (`oraconfig $stm longsize N`) to the largest value it expects; a LONG RAW is fetched as hexadecimal text, so it needs twice its size in bytes.

**orabindexec remains supported.** Oratcl 5.0.2 deprecated it and announced its removal in 5.1, but that decision has been reversed. Existing scripts need no change. The command is equivalent to orabind followed by oraexec; with `-commit`, it passes that option to oraexec.

**The -failovercallback procedure's result** is now passed back to Oracle for an OCI_FO_ERROR event: a procedure that returns 25410 ($::oratcl::codes(OCI_FO_RETRY)) asks the client to try the failover again. Before, the result was ignored. Any other result, which includes the value of the last command in a procedure that does not return one on purpose, still means no retry, so a callback written for 5.0.1 or earlier behaves as before.

## Upgrading to Oratcl 5.0.1

Oratcl 5.0.1 fixes a number of bugs. Most fixes cannot affect a working script, but the ones below change behavior that existing scripts may have relied on, so look for them when you upgrade from 5.0 or earlier.

**oramsg** returns plain values. Oratcl 5.0 and earlier wrapped every result in an extra one-element list: an error message containing spaces came back in braces, for example {ORA-00904: "C": invalid identifier}, and oramsg all returned a list that held the list of values. Each option now returns the plain value and all returns a flat list of seven values (rc, error, rows, peo, ocicode, sqltype, arraydml_errors). Remove any lindex that was only unwrapping the result, such as lindex [oramsg $cur error] 0, because on a plain message it now returns just the first word. Numeric values such as rc and rows are unchanged.

**oralogon** recognizes every option, wherever it appears. Before, only the option immediately after the connect string was honored, so oralogon $conn -sysdba -async logged on in the default blocking mode. That call now enables asynchronous mode. If a script passed -async that way and relied on blocking calls, remove the option or add the polling loop asynchronous mode requires. -failovercallback without a procedure name is now an error.

**oraconfig** requires the full option name (oraconfig $cur lobp is now an error; use lobpsize). When several options are set in one call, every value is checked before any is applied, so a bad value leaves the statement unchanged, and the error names the option and its allowed range. The new suppresserrorurl option turns the Help: URL that Oracle 26ai appends to error messages off or on for the whole process.

**oraautocom** raises a Tcl error for a value that is not a Tcl boolean. Before, a value such as onn was accepted and stored an undefined autocommit setting.

**orafetch** raises an error when -datavariable, -dataarray or -command is given without its argument. Before, the option was silently ignored.

**orasql with -commit** now commits only a statement that executed. Before, it committed after a failed statement as well, and the error you saw was just the number 0 instead of the Oracle message.

**Array DML** (orabind -arraydml, oraexec and oramsg arraydml_errors) behaves more consistently. Each entry in oramsg arraydml_errors now holds the message text itself; it used to be padded out to 3072 characters with NUL bytes, so scripts that trimmed it can stop. A statement handle now returns to ordinary mode when you parse a new statement on it; before, it stayed in array DML mode, so an ordinary statement that failed on a handle used earlier for array DML reported ORA-24381 instead of its own error. oramsg arraydml_errors is cleared by each oraexec and oraparse, so it no longer repeats the errors of an earlier execute. Closing a REF CURSOR handle that is still bound to a pending PL/SQL block, and then running the block, is now an error instead of a crash.

**oralob2 read** (new in 5.0) now reads the whole LOB. In Oratcl 5.0 a CLOB was silently cut off after about a quarter of the oraconfig lobpsize setting in characters (by default 2,500 characters), and every BLOB read failed with ORA-24801. Both are fixed, so a script that worked around the truncation can drop the workaround. Three behaviors also changed. The -table and -column values are placed into the SELECT that fetches the LOB, so they must now be plain names (letters, digits, _, $ and #, or a double-quoted name, with an optional owner. prefix on -table); a value such as a table alias, an expression or anything containing a space, quote or parenthesis is an error. An option with no value, a -datavariable that names an array, and a rowid that matches no row are errors instead of being ignored or reported misleadingly. A NULL LOB now returns 0, like any other read, and sets the variable to an empty string.

**oradesc** is stricter and more reliable. It now requires exactly a logon handle and a table name; before, extra arguments were ignored and a missing table name crashed Tcl. A synonym chain is followed to the table or view at the end of it, including a synonym of a view and a target with a mixed-case name, and a loop of synonyms fails with ORA-01775 instead of never returning. oramsg after oradesc now reports only the last call, not the failed lookups that came before it.

**orabind** is stricter, and several silent failures are now errors. A :name with no value after it is an error (before, the last name was dropped, and the statement then failed with ORA-01008 at oraexec, or ran with the old value). When a statement is bound again, every name must be one the first orabind bound; before, an unknown name was ignored. A value that does not fit the statement's bindsize is an error on a rebind, as it already was on the first bind. -arraydml now works for DELETE and MERGE as well as INSERT and UPDATE. Calling orabind -arraydml again on a statement now binds the new lists; in 5.0 it was ignored and the first lists ran again. The unicode option now binds correctly, but it is deprecated and the fetch side still does not work under Tcl 9, so use NLS_LANG=.AL32UTF8 instead.

**oralob** (the PL/SQL based command) fixes several bugs and checks its input. oralob compare of two lobs of different length without -length used to report them equal and now reports a difference. oralob alloc now reports Oracle's error message; before, a failed alloc only said that a Tcl variable did not exist. oralob trim without -length used to cut the LOB to zero length; the manual always said -length is required, and now it is. The -table value of oralob alloc must be a plain name, a double-quoted name, or either with an owner. prefix, so an alias, a database link or a name with a comment in it is an error, the same rule as oralob2. An option that a sub-command does not know is an error instead of being ignored, and read, substr, write and writeappend now say when -datavariable is missing.

**orafetch** returns column values more faithfully. A `BINARY_FLOAT` or `BINARY_DOUBLE` column used to be cut short (1.5 came back as `1.5E`) and now returns the whole value. A BLOB column used to be cut at its first NUL byte, so a value starting with a NUL came back empty; it now returns the exact bytes, which you can read with `lindex` on the fetched row and examine with `binary scan`. The deprecated `unicode` option works again under Tcl 9. A `-datavariable` that names an array is now an error instead of quietly storing nothing, and a column whose fetch buffer would be too large for `longsize` times `fetchrows` is reported by name instead of overflowing.

**oraclient** is new in 5.0.1 and holds the settings of the Oracle client library that apply to the whole process: suppresserrorurl, which was added to oraconfig earlier in the 5.0.1 work and is now only in oraclient (so it also covers the errors of oralogon itself), and nls_lang, which sets the client character set from Tcl before the first oralogon.

**Loading the Oracle client library** is friendlier. If `package require Oratcl` cannot load the library, the error now lists every path that was tried and the system's reason, where it used to be empty. On Unix and macOS, when `ORACLE_LIBRARY` is set, only that file is tried, as before. When it is not set, Oratcl tries `$ORACLE_HOME/lib/libclntsh`, then `$ORACLE_HOME/libclntsh` (the layout of an Instant Client directory), then `libclntsh` from the system library search path (`LD_LIBRARY_PATH` on Linux), so Instant Client now works with only `ORACLE_HOME` or `LD_LIBRARY_PATH` set. Windows loads `OCI.DLL` using the Windows DLL search path.

**oralong** now checks what it pastes into SQL. The -rowid must look like a ROWID (letters, digits, + and /); before, any text was accepted, and a rowid such as `x' or '1'='1` made oralong write update every row of the table. The -table follows the same rule as oralob2 (a plain or double-quoted name, optionally with an owner. prefix). An option that oralong does not know is an error, -datavariable is required for read and write, and a write that changes no row is an error. Reading an empty LONG now returns an empty string instead of failing with ORA-01405, and the oramsg error text after a successful read is empty instead of ORA-03130.

**orainfo, oraldalist and orastmlist** now reject extra arguments; before, `orainfo server $lda anything` and `oraldalist x` quietly ignored the extra word. A failed `orainfo nlsgetinfo` now returns the Oracle error. The usage message of `orainfo nlsgetinfo` no longer repeats the arguments you passed. `orainfo release` now returns the full five-part version of the database (23.26.3.0.0 for Oracle 26ai); before, it returned only the base release (23.0.0.0.0), so a script that compared it with that value must be updated. An Oracle client older than 18c still reports the base release.

The text of several wrong # args messages also changed: they no longer repeat the arguments you passed, so a script that matches that text needs updating.

Getting Started with Oratcl

## Minimum Requirements for proper Oratcl operation

Before we can start with the programming examples, we must first make sure that our environment has the minimum requirements for the examples to function. There are three basic requirements that must exist in the environment before we can write Oratcl applications.

1. a Tcl/Tk installation

2. the Oratcl package

3. an Oracle client

The versions of these individual pieces will determine the list of features available. Let’s work through some sample architectures and configurations. Each of these three items are loaded in states.

## Tested configurations

These are recorded test runs, not a complete compatibility matrix or a guarantee for other
combinations. All used Oracle 26ai Free as the database. Some 5.0.2 runs were made before the
last tests were added; a dash means the version was not recorded for that run. See the
[CHANGELOG](../CHANGELOG.md) for details and additional runs.

| Oratcl | Operating system | Tcl | Oracle client | Result (passed / skipped / failed) |
|---|---|---|---|---|
| 5.0.1 | macOS, Apple Silicon | 9.1.0 | 23.26 | 283 / 2 / 0 |
| 5.0.1 | macOS 12, Intel | 9.1.0 | 19.16 | 276 passed, 2 failed |
| 5.0.1 | Windows 11 | 9.1.0 | 23.26 | 276 / 9 / 0 |
| 5.0.2 | Linux x86-64, WSL2 | — | 23.26 | 308 / 2 / 0 |
| 5.0.2 | Oracle Linux 8.10 | 9.0.3 | — | 292 / 2 / 0 |
| 5.0.2 | Debian 12 arm64, Raspberry Pi 5 | 9.1.0 | 23.26.1 | 298 / 2 / 0 |
| 5.0.2 | macOS, Apple Silicon | 9.1.0 | 23.26 | 292 / 2 / 0 |
| 5.0.2 | macOS 12, Intel | 9.1.0 | 19.16 | 286 / 14 / 0 |
| 5.0.2 | Windows 11 | 9.1.0 | 23.26 | 289 / 11 / 0 |

The two 5.0.1 Intel failures were tests that assumed a newer Oracle client; the tests were
fixed for 5.0.2. Skips depend on the platform, client, privileges and optional facilities
such as the Thread package and a RAC service; they are not evidence that those paths were
tested. Test counts differ because the suite grew during 5.0.2 development.

## Environment variables

Set client-loading variables before `package require Oratcl`. Once loaded successfully, the
Oracle client library is shared by the process. Oracle client settings may also have their
own timing requirements.

| Variable | Use |
|---|---|
| `ORACLE_LIBRARY` | On Unix and macOS, the path to the Oracle client shared library. If set, Oratcl tries only this path, even if it cannot be loaded. It is not used by Oratcl's Windows loader. |
| `ORACLE_HOME` | On Unix and macOS, if `ORACLE_LIBRARY` is unset, Oratcl tries `lib/libclntsh` and then `libclntsh` under this directory, with the platform's shared-library suffix, before trying the system library search path. Oracle client software may also use `ORACLE_HOME` for its own configuration. |
| `PATH` / `LD_LIBRARY_PATH` | The operating system's library search path: Windows loads `OCI.DLL` using the Windows DLL search path, including `PATH`; Linux uses `LD_LIBRARY_PATH` when searching for `libclntsh` and its dependencies. Set the search path before starting Tcl when required by the operating system. |
| `ORACLE_SID` | Oracle's default local database instance identifier, used by the Oracle client for a local connection. A remote connection with a connect identifier does not need it. |
| `NLS_LANG` | Oracle language, territory and client character set. In 5.0.2, if it is unset or names no character set, Oratcl requests AL32UTF8; an explicitly named character set is used as is. The client reads it at the first logon. See `oraclient nls_lang` below before using a non-UTF-8 character set. |
| `ORA_SUPPRESS_ERROR_URL` | Oracle client setting for suppressing error-message help URLs. `oraclient suppresserrorurl` reports the environment setting until explicitly set through `oraclient`, which takes precedence. |
| `TNS_ADMIN` / `HOME` | The themed logon dialog uses `TNS_ADMIN` to look for `tnsnames.ora` and `HOME` to look for `.tnsnames.ora` when building its TNS list. It also checks under `ORACLE_HOME`; Oracle's client has its own network-configuration search rules. |

The live database test suite additionally reads these variables; they are not required by
applications:

| Variable | Use |
|---|---|
| `ORA_TEST_USER`, `ORA_TEST_PW`, `ORA_TEST_SERVER` | Test username, password and remote connect identifier. The suite prompts for any that are unset; an empty server selects a local connection. Supply credentials through the environment, not a file. |
| `ORA_TEST_THREADS` | Integer number of worker threads for the threaded logon test; the default is 16. The test needs the Thread package. |
| `ORATCL_TEST_TK`, `ORATCL_TEST_TK_LIVE` | Set the first to `1` for display-based dialog and table wizard tests; also set the second to `1` for live login and table wizard tests using the `ORA_TEST_*` credentials. The normal `make test` harness also requires those credentials. The live wizard tests create and drop uniquely named tables, including one with an explicit index, and require permission to create them. |
| `ORA_TEST_TAF_CONNECT` | Connect string, including credentials and a TAF-enabled descriptor or alias, for the failover tests. Without it those tests skip; the main test user also needs `ALTER SYSTEM`. |
| `ORA_TEST_TAF_COMPLETE` | When set along with `ORA_TEST_TAF_CONNECT`, enables the test expecting failover to complete, for example on RAC. Use `1` when that outcome is expected. |

The test harness also prompts for `ORACLE_HOME` if it is unset, and sets `NLS_LANG` to
`AMERICAN_AMERICA.AL32UTF8` when it is unset or empty.

## Tcl / Tk

First a Tcl shell is created, typically with the `tclsh` (`tclsh9.0.exe` on Windows, `tclsh9.0` on Unix/macOS) command. After Tcl is running we instruct Tcl to load the Oratcl package via the `package require Oratcl` command. When the environment is properly initialized, the Oratcl library will dynamically link to the Oracle client library at this time; when successful, `package require` returns the version number of the package loaded. When the environment is not correct, the Oratcl package will fail to load at which time an error will be displayed.

### Namespaces

Tcl namespace names are case-sensitive: `::Oratcl::` and `::oratcl::` are distinct.
New utilities use `::Oratcl::`. The lowercase `::oratcl::` is a legacy namespace;
documented interfaces such as `::oratcl::codes`, `::oratcl::longread` and
`::oratcl::longwrite` retain their names and remain supported. Existing global
commands such as `oralogon` also remain supported. Other implementation variables
and helpers are internal.

## MS Windows

Oratcl 5.0 targets Tcl 9, and the build approach has changed significantly since the
ActiveTcl 8.4 era this chapter originally described. ActiveTcl/ActiveState's packaged
installer hasn't kept pace with Tcl 9, and the old 32-bit, `C:\Oracle`-drag-and-drop
workflow is no longer representative of how Oratcl is actually built today. This section
has been rewritten to reflect the current, verified approach.

The recommended way to build Oratcl for Windows is to **cross-compile it from Linux**
(including WSL on Windows itself) using the free `mingw-w64` toolchain — no Visual Studio
or MSVC license is required, and critically, **no Oracle software is required at build
time at all**: Oratcl only loads the Oracle client library (`OCI.DLL`) dynamically at
runtime via `LoadLibrary`, never linking against it at compile time. Oratcl's own build
system (`configure.in`/`Makefile.in`, via TEA) already has mingw-w64 cross-compilation
support built in, so no separate Windows-specific project files are needed.

### Cross-compiling (from Linux or WSL Ubuntu)

```bash
# 1. Install the mingw-w64 cross-compiler toolchain
sudo apt install -y mingw-w64 build-essential wget

# 2. Cross-build Tcl 9 itself for Windows (guarantees ABI compatibility with Oratcl)
wget https://downloads.sourceforge.net/tcl/tcl9.0.4-src.tar.gz
tar xzf tcl9.0.4-src.tar.gz && cd tcl9.0.4/win
./configure --host=x86_64-w64-mingw32 --enable-64bit --prefix=$HOME/tcl9-win
make && make install
cd ../..

# 3. Clone and cross-compile Oratcl itself. The --with-oracle-directory argument
#    only needs to point at a directory containing an (even empty) sdk/include
#    subfolder to satisfy a configure check -- no real Oracle SDK is required.
git clone https://github.com/toddhelfter/oratcl-sourceforge.git
cd oratcl-sourceforge
mkdir -p /tmp/fake-oracle/sdk/include
./configure --host=x86_64-w64-mingw32 \
    --with-tcl=$HOME/tcl9-win/lib \
    --with-oracle-directory=/tmp/fake-oracle
make
```

This produces `tcl9Oratcl501.dll` along with `pkgIndex.tcl`.
`make package PLATFORM=Windows-x64` collects both, with `license.terms` and `README.md`,
into `Oratcl501-Windows-x64.zip` (the zip attached to each release; it needs `zip`). Copy
the files to a directory on the target Windows machine, alongside a native Windows Tcl 9
installation.

### Oracle Instant Client for Windows

Even though no Oracle software is needed to *build* Oratcl, you still need a real Oracle
client library present at *runtime* to actually connect to a database. Download the
Oracle Instant Client "Basic" package for Windows x64 from Oracle's Instant Client page
(a free download; an Oracle account is required, but no license cost). Extract it
somewhere on the target machine. There's no need to track down a version matching some
particular Oracle server release — the same Instant Client major version (e.g. 23.x) used
on Linux and macOS works equally well on Windows against the same database.

As with earlier Windows versions, Windows will only load a DLL it can find in its search
path — the current working directory or a location listed in the `PATH` environment
variable. The simplest option is to add the Instant Client directory to the system `PATH`.
If you can't change the system `PATH`, you can instead set it from within your Tcl script
before loading the package:

```tcl
append env(PATH) ";C:\\oracle\\instantclient_23_3"
package require Oratcl
```

For example, set the Instant Client directory on `PATH` before starting `tclsh`:

```powershell
$env:Path += ";C:\instantclient_23_26"
```

The Windows loader calls `LoadLibrary` for `OCI.DLL`; unlike the Unix/macOS loader, it does
not use `ORACLE_LIBRARY` or `ORACLE_HOME` to select the DLL. Oracle itself may use
`ORACLE_HOME` for client configuration.

Until an installer/package exists, copy the built `tcl9Oratcl501.dll` and `pkgIndex.tcl`
directly into your Tcl installation's `lib` directory (alongside the
other packages Tcl auto-discovers) rather than relying on `package require` to find them
in an arbitrary location.

### Testing the build

```tcl
cd path\to\your\oratcl\package\directory
source pkgIndex.tcl
package require Oratcl
```

A successful `package require` returns the Oratcl version number. If it fails, the most
common cause (as above) is that Windows can't find `oci.dll` in its search path.

This full workflow — cross-compiled DLL, Instant Client 23.26, manual install into Tcl's
`lib` directory, and the Instant Client directory on `PATH` — has been verified
end-to-end on a real Windows machine: `package require Oratcl` loaded successfully and
`oralogon` connected to a live Oracle 23c database.

## macOS

Oratcl also builds natively on macOS (both Apple Silicon/arm64 and Intel/x86_64), using
the same `configure`/`make` workflow, with Tcl 9 and an Oracle Instant Client for macOS
installed (e.g. via Homebrew for Tcl, and Oracle's Instant Client download for the client
library). Homebrew installs under `/opt/homebrew` on Apple Silicon and `/usr/local` on
Intel, so the `--with-tcl` path differs:

```bash
./configure --with-tcl=/opt/homebrew/lib --with-oracle-directory=/path/to/instantclient   # Apple Silicon
./configure --with-tcl=/usr/local/lib    --with-oracle-directory=/path/to/instantclient   # Intel
make
make install
```

The Instant Client is per architecture: Oracle ships 23.x for Apple Silicon and 19.16
(the final Intel release, as a `.dmg`) for Intel Macs. Both connect to current Oracle
servers, including 26ai.

`make install` puts the library and `pkgIndex.tcl` together in the package directory
under Tcl's `lib` directory. To build a zip to
copy to other Macs instead, run `make package PLATFORM=Darwin-arm64` (or `Darwin-x86_64`):
it creates `Oratcl501-Darwin-arm64.zip` (or `Oratcl501-Darwin-x86_64.zip`) holding the
library, `pkgIndex.tcl`, `license.terms` and `README.md`. Unpack it
into a directory that Tcl searches for packages, for example one listed in `TCLLIBPATH`.
The release page offers both zips; the arm64 one is the default macOS download on
SourceForge, so Intel users pick `Darwin-x86_64` from the file list.

For a plain Instant Client download, which places `libclntsh.dylib` in its root, set
`env(ORACLE_HOME)` to that directory or `env(ORACLE_LIBRARY)` to the full path of
`libclntsh.dylib` before loading the package. Alternatively, the library can be found
through the system library search path.

## Solaris 8,9 & 10

A little special consideration needs to be taken into account when working in a Sun Solaris environment. The most frequently asked question that I have seen regarding Oratcl on solaris has to do with 32 vs. 64 bit. Starting with 10g, Oracle stopped producing a 32 bit version of the database software for solaris, In 9i you could choose to install a 32 bit or a 64 bit version. This decision is most likely tied to the fact that Solaris 10 is only 64 bit as well. In Solaris 9, you could chose to operate in 32 bit or 64 bit mode, so both versions of the Oracle database had to be produced. Oratcl is fully capable of functioning in both modes, but must be compiled properly to do so. In fact, if Oracle, Tcl and Oratcl are all 32 bit or all 64 bit, nothing special has to be done at all. Later in this section, I’ll explain how to use a 32bit Tcl/Oratcl combination with a 64bit database. For now, lets focus a little bit on how to build the various versions. Luckily, it is very easy to build software in the unix environment with a few commonly installed utilities. Source code for Tcl and Oratcl is available from the SourceForge group pages for each package and also available via the anonymous CVS method.

First lets show the 64 bit build process for Sun Solaris. First we will create a work area to perform the compilations and obtain the software via CVS. In the anonymous CVS process we must first log in to the remote

source repository using a null password. (just hit enter). Then we can check out from the source tree the version of Tcl that we would like to use. We will also need to log into the Oratcl cvs repository.

First, there are some things about my environment that I need to convey. I have several packages installed (gcc, cvs). And a little configuration of my account as well. I have a $HOME/.cvsrc file with a few settings that I find helpful. Please check the CVS man page or a reference book for specifics. I include this here so that those following along the book will see the same results that I do.

```
cvs -z9 –q
update -Pd
checkout -P
rtag -a
```

I have a Solaris 10 installation and Oracle 10g database install. It is essential that the ORACLE_HOME environment variable be set in your configuration.

One additional point of interest. You do not need any Oracle software installed on the server to compile Oratcl. As demonstrated in the Windows section, Oratcl dymanically loads the Oracle client libraries at run time. So it is possible to build the code on one server and replicate it to other servers in your environment.

```
jumpgate: [20] > uname -a
SunOS jumpgate 5.10 Generic_118833-24 sun4u sparc SUNW,Ultra-5_10
jumpgate: [21] > echo $ORACLE_HOME
/app/oracle/product/10.2.0/db_1
jumpgate: [22] > gcc -v
Reading specs from /opt/sfw/lib/gcc/sparc-sun-solaris2.10/3.4.2/specs
Configured
with:
../gcc-3.4.2/configure
--prefix=/opt/sfw
--with-
ld=/usr/ccs/bin/ld --with-gnu-as --with-as=/opt/sfw/bin/gas --enable-shared 
--disable-libgcj
Thread model: posix
gcc version 3.4.2
```

Note: for make install to work, /usr/ccs/bin needs to be in your $PATH

![Raw CVS pserver login commands](images/guide-cvs-raw-login.png)

And as you can see from the previous example, the command line syntax can get very tedious. To assist with this, I use a little shell script that was written given to me by a Tcl developer many years ago. I call it ‘sfacvs’ (source forge anonymous cvs). And this greatly simplifies the whole CVS process for me. Here is the script. I place this script in my personal bin directory which I’ve added to my path.

```
#!/bin/bash
# sfacvs
rdir=$1
shift
cvs -d:pserver:anonymous@${rdir}.cvs.sourceforge.net:/cvsroot/$rdir $*
```

So here is the first example over again, using the script, much easier to perform, and much less likely to be frustrated with long command lines and mistyped arguments.

![Logging in with the sfacvs script](images/guide-cvs-sfacvs-login.png)

Now lets obtain the source code. For this operation it is useful to know some of the CVS tags, so that we can obtain specific versions. A tag is a way for source code developers to assign a consistent public label to a group of source files, so that when we check out that tag we get all the right files. Tcl tags follow this name scheme: core-MAJOR-MINOR-branch. So if, for instance, we want the Tcl 8.4 branch, the tag is core-8-4-branch.

```
core-8-3-branch
core-8-4-branch
core-8-5-branch
```

![Checking out Tcl 8.4 with sfacvs](images/guide-cvs-checkout-tcl.png)

Oratcl uses a similar tag naming scheme: These are all the tags available in the CVS repository. Although all these versions are available via CVS. Each version has additional features and bug fixes available. The current version is 4.4, and that is the one we will use in this example. In a later chapter that covers the history and feature improvement of the various versions, there will be a compatibility matrix to assist with determining which versions are right for you. If you are just starting with a project, then the current production releases are Tcl 8.4.17 and Oratcl 4.4. These versions are fully compatible with the modern Oracle database versions 8i, 9i, 10g and 11g. If an older version of Oracle or legacy Oratcl code is being maintained, then the chapter on upgrading will be a good place to start.

```
scriptics-sc-2-7-branch
oratcl-3-0-branch
oratcl-3-0-1-branch
oratcl-3-1-branch
oratcl-3-2-branch
oratcl-3-3-branch
oratcl-4-0-branch
oratcl-4-1-branch
oratcl-4-2-branch
oratcl-4-3-branch
oratcl-4-4-branch
oratcl-4-5-branch (not yet created)
```

Utilizing the sfacvs script listed above, we must check out the Oratcl version we want to build.

![Checking out Oratcl 4.4 with sfacvs](images/guide-cvs-checkout-oratcl.png)

### Tcl Building and Installing

We now have all the source code we will need. So first we will build a 64 bit version of Tcl for solaris. To do so, we need to know where the software will be installed. The installing user has to have write access to the install location. For system administrators with root access, the install location can be one visible system wide. For those without root access, a location in your home directory can be a candidate. In this example I will use $HOME/app as the install location.

```
jumpgate: [23] > ls
./
../
oratcl4.4/
tcl8.4/
jumpgate: [24] > mkdir $HOME/app
jumpgate: [25] > cd tcl8.4/unix
```

Building Tcl is a three step process. A configure step that samples the environment, a make step to compile the code and an installation step. First we must run the configure utility to create the Makefiles. ./configure –help lists all the possible options. We need two of them for a 64bit Solaris build. These are –enable-64bit and --enable-64bit-vis

```
jumpgate: [26] > ./configure --prefix=$HOME/app/tcl8.4 --enable-64bit --enable-
64bit-vis
… snip …
jumpgate: [27] > make
… snip …
jumpgate: [28] > make install
… snip …
jumpgate: [29] > ls -al $HOME/app/tcl8.4/
total 12
drwxr-xr-x 6 tmh other 512 Dec 8 12:10 ./
drwxr-xr-x 3 tmh other 512 Dec 8 12:10 ../
drwxr-xr-x 2 tmh other 512 Dec 8 12:10 bin/
drwxr-xr-x 2 tmh other 512 Dec 8 12:10 include/
drwxr-xr-x 3 tmh other 512 Dec 8 12:10 lib/
drwxr-xr-x 5 tmh other 512 Dec 8 12:10 man/
```

I took the additional step of adding $HOME/app/tcl8.4/bin to my PATH environment variable.

```
jumpgate: [32] > which tclsh8.4
/export/home/tmh/app/tcl8.4/bin/tclsh8.4
jumpgate: [33] > tclsh8.4
% info patchlevel
```

8.4.17

### Oratcl Building and Installing

Now we can proceed with the Oratcl build using the same method as we did for Tcl (configure/make/make install).

```
jumpgate: [37] > cd chap2/oratcl4.4/
jumpgate: [38] > ./configure --prefix=$HOME/app/tcl8.4 --enable-64bit --enable-
64bit-vis
jumpgate: [39] > make
jumpgate: [40] > make install
```

When installed with this method, the Oratcl library files are placed in a directory located inside the Tcl lib directory. To be on the safe side lets compare the ELF versions for all the relevant files.

![Comparing ELF versions of the 32-bit and 64-bit instant client libraries](images/guide-elf-version-check.png)

Ok we are good to go, all files have the same ELF version. We are ready for Oratcl scripting.

Success!

So now lets cover the alternative configuration. 32 bit Tcl and Oratcl with the 64 bit database. Since Oratcl dynamically loads the Oracle client library at run time, it has to know where to look for the file. Lucky for us, Oracle has provided a 32 bit compatibility library. In order for Oratcl to make use of this library, it has to know where to look for it. To simplify matters an additional environment variable is recognized by Oratcl to help with locating the Oracle client library. The variable ORACLE_LIBRARY should be set to the location of the Oracle client library libclntsh.so when needed. For this demonstration, I’ve compiled Tcl and Oratcl in 32 bit mode. The steps are the same as above, only the –enable-64bit and –enable-64bit-vis parameters are eliminated.

```
jumpgate: [93] > $HOME/app/tcl8.4-32/bin/tclsh8.4
% package require Oratcl
Oratcl_Init(): Failed to load /app/oracle/product/10.2.0/db_1/lib/libclntsh.so 
with
error
ld.so.1:
tclsh8.4:
fatal: 
/app/oracle/product/10.2.0/db_1/lib/libclntsh.so: wrong ELF class: ELFCLASS64
```

Well that clearly did not work. When Tcl is 32 bit and Oracle is 64 we have compatibility problems. Let’s provide a hint to Oratcl to look in a non-standard location, namely the 32 bit compatibility libraries provided by Oracle.

```
% set ::env(ORACLE_LIBRARY) $::env(ORACLE_HOME)/lib32/libclntsh.so
/app/oracle/product/10.2.0/db_1/lib32/libclntsh.so
% package require Oratcl
4.4
```

![Successful oralogon after setting ORACLE_LIBRARY](images/guide-oralogon-success.png)

### Oracle Instant Client for Solaris Installation

It is often practical to use the Oracle Instant client for Solaris.: Oracle provides an instant download for the Solaris operating environment as well as many others. There are two versions to choose from: a 32-bit and 64-bit version. I downloaded both versions for this chapter. I began by creating an oracle32 and an oracle64 directory. I

placed each file in the respective directory and unzipped the archive. The archives unzip into an instantclient_10_2 directory.

```
jumpgate: [40] > ls oracle*/*.zip
oracle32/instantclient-basic-solaris6432-10.2.0.3-20070101.zip
oracle64/instantclient-basic-solaris64-10.2.0.3-20070101.zip
```

These are the files I have:

![Confirming ELF versions for the Solaris instant client libraries](images/guide-elf-version-check-2.png)

So we are all set to use both 32-bit and 64-bit Tcl binaries.

**NOTE** with Oracle instant client for Solaris, Oratcl always requires the ORACLE_LIBRARY environment variable to be set. And the instant client location has to be appended to the LD_LIBRARY_PATH environment variable before tclsh is started.

Figure 1 Solaris with 32 bit Oracle instant client (csh/tcsh) example

![Figure 1 Solaris with 32 bit Oracle instant client (csh/tcsh) example](images/guide-solaris-32bit-csh.png)

Figure 2 Solaris with 64 bit Oracle instant client (csh/tcsh) example

![Figure 2 Solaris with 64 bit Oracle instant client (csh/tcsh) example](images/guide-solaris-64bit-shell.png)

Once the package is able to load, then the Tcl interpreter is ready for the rest of the examples in this book. Before we depart the Solaris section, I think a few error conditions should be covered.

Figure 3 Solaris with 32 bit Oracle instant client (sh/bash) example

![Figure 3 Solaris with 32 bit Oracle instant client (sh/bash) example](images/guide-solaris-32bit-sh.png)

Figure 4 Solaris with 64 bit Oracle instant client (sh/bash) example

![Figure 4 Solaris with 64 bit Oracle instant client (sh/bash) example](images/guide-solaris-64bit-shell.png)

## RedHat Enterprise Linux 3, 4, 5

### Tcl rpm download and install for x86 linux

The installation of Oratcl on linux is quite possibly the easiest of all platforms. Unlike the Solaris OE or on Windows, Tcl is included in many Linux distributions. I’ve two test environments at my disposal and I regularly use both. In fact, my primary development platform is a Pentium based HP server running RedHat ES 5. Whether your server uses ‘yum’ or ‘up2date’, or if you are installing from a CD, there is very likely a tcl rpm available for an automatic install. To determine if you have tcl installed use the rpm query command

```
[oracle@dl320 ~]$ rpm -qa | grep tcl
tclx-8.4.0-5.fc6
tcl-8.4.13-3.fc6
```

On my server, tcl is already installed. Not a particularly new version by any means, but quite suitable for our purposes. If a newer version of Tcl is preferred, refer to the CVS checkout and compile methods in the Solaris section of this chapter. The steps to build from source code and install are identical in linux. If you are happy with the Tcl prebuilt for linux, then one of the many available rpm’s will suffice. For example, with the yum package maintenance utility: yum install tcl will do the trick, and when using up2date, up2date tcl will also work.

```
[oracle@dl320 ~]$ which tclsh
/usr/bin/tclsh
[oracle@dl320 ~]$ tclsh
% info patchlevel       
8.4.13
% package require Oratcl
can't find package Oratcl
% exit
```

### Oratcl rpm download and install for x86 linux

There are several download files available from the Oratcl project pages at http://oratcl.sourceforge.net. Included in the list of downloads is a preconfigured rpm for x86 linux.. Either browse on over to the project page in your favorite web browser, or use any http style download utility. The two commands below were all I needed for the installation.

```
wget http://downloads.sourceforge.net/oratcl/oratcl-4.4-1.i386.rpm
rpm –i oratcl-4-4-1.i386.rpm
```

A snapshot of the installation

```
 [root@dl320 oracle]# wget http://downloads.sourceforge.net/oratcl/oratcl-4.4-
1.i386.rpm
--16:49:16--  http://downloads.sourceforge.net/oratcl/oratcl-4.4-1.i386.rpm
Resolving downloads.sourceforge.net... 66.35.250.203
Connecting to downloads.sourceforge.net|66.35.250.203|:80... connected.
HTTP request sent, awaiting response... 302 Found
Location: http://superb-west.dl.sourceforge.net/sourceforge/oratcl/oratcl-4.4-
1.i386.rpm [following]
--16:49:16--  http://superb-west.dl.sourceforge.net/sourceforge/oratcl/oratcl-
4.4-1.i386.rpm
Resolving superb-west.dl.sourceforge.net... 209.160.59.253
Connecting to superb-west.dl.sourceforge.net|209.160.59.253|:80... connected.
HTTP request sent, awaiting response... 200 OK
Length: 37613 (37K) [application/x-redhat-package-manager]
Saving to: `oratcl-4.4-1.i386.rpm'
100%
[=============================================================================>] 
37,613       118K/s   in 0.3s   
16:49:17 (118 KB/s) - `oratcl-4.4-1.i386.rpm' saved [37613/37613]
[root@dl320 oracle]# 
[root@dl320 oracle]# rpm -i oratcl-4.4-1.i386.rpm
```

And now Oratcl is installed in /usr/lib/Oratcl4.4 and tclsh is able to locate it.

```
% package require Oratcl
4.4
```

### Oracle Instant Client for Linux Installation for x86 linux

### Tcl rpm download and install for x86-64 linux

### Oratcl rpm download and install for x86-64 linux

### Oracle Instant Client for Linux Installation for x86-64 linux

## Managing Oracle connections

### oralogon

In order for Oratcl to perform database operations, we must first connect to a database. Oratcl provides the oralogon command to Tcl. This command is used to establish connections to one or many oracle databases. The oralogon command will return a handle-string that will be used as a parameter to other Oratcl commands. The handle-string returned by oralogon is a unique value that will allow other the other commands to uniquely identify the memory structures created during a database connection. Through out this book and the example code, this return value will be referred to as the logon-handle. The login-handle is a string composed of the word “oratcl” concatenated with a numeric sequence. The first logon-handle returned after loading the library will be “oratcl0”, the next “oratcl1” etc. The syntax for the command is presented here.

```
oralogon connect-string \
?-sysdba? \
?-sysoper? \
?-sysasm? \
?-async? \
?-failovercallback procname?
```

The oralogon command always requires a connect-string parameter as the first argument.

#### local connections

Here is a simple example using a database running on the same server. The first step is to make sure that the required environment variables are set. For the local database connection, the connect-string is in the form of username/password.

```
[thelfter@dl320 ~]$ tclsh8.5
% set ::env(ORACLE_HOME) /u01/app/oracle/product/11.1.0/db_1
/u01/app/oracle/product/11.1.0/db_1
% set ::env(ORACLE_SID) orcl11g
orcl11g
% package require Oratcl
4.4
% oralogon scott/tiger
oratcl0
```

For a local database connection like the one shown above, the same environment variables that you would need to have set for Sql*Plus to work, are also required for Oratcl. Oratcl uses the same connection libraries as Sql*Plus. As show in the example, the logon-handle string returned is in the form of ‘oratcl’ concatenated with a unique digit, in this case a 0. So the logon-handle string is ‘oratcl0’

#### remote connections using local naming (TNSNAMES)

For a remote database connection, the connect string takes on a new form of username/password@connect_identifier. This type of connection requires fewer environment variables, as the

ORACLE_SID variable is no longer required to identify the target database. You may choose to utilize any of the Sql*Net provided network naming mechanisms.

```
ORCL11G =
  (DESCRIPTION =
    (ADDRESS = (PROTOCOL = TCP)(HOST = dl320)(PORT = 1521))
    (CONNECT_DATA =
      (SERVER = DEDICATED)
      (SERVICE_NAME = orcl11g)
    )
  )
ORCL10G =
  (DESCRIPTION =
    (ADDRESS = (PROTOCOL = TCP)(HOST = dl320)(PORT = 1522))
    (CONNECT_DATA =
      (SERVER = DEDICATED)
      (SERVICE_NAME = orcl10g)
    )
  )
```

This example shows how to use local naming (tnsnames.ora). The tnsnames.ora file used by the reference system is included below. Two entries are listed, one for a 11gR1 database and one for a 10gR2 database. Two database connections are made, one to each of the local database instances.

```
[thelfter@dl320 ~]$ tclsh8.5
% set ::env(ORACLE_HOME) /u01/app/oracle/product/11.1.0/db_1
/u01/app/oracle/product/11.1.0/db_1
% package require Oratcl
4.4
% oralogon scott/tiger@orcl11g 
oratcl0
% oralogon scott/tiger@orcl10g
oratcl1
```

As demonstrated by this example, one of the more useful features of Oratcl is the ability to connect to multiple databases simultaneously.

If local naming is not available, then you may specify the full Sql*Net name as part of the connect string.

```
[thelfter@dl320 chapter4]$ tclsh8.5
% set ::env(ORACLE_HOME) /u01/app/oracle/product/11.1.0/db_1
/u01/app/oracle/product/11.1.0/db_1
% package require Oratcl
4.4
% oralogon scott/tiger@(DESCRIPTION=(ADDRESS=(PROTOCOL=tcp)(HOST=dl320)
(PORT=1521))(CONNECT_DATA=(SERVICE_NAME=orcl11g)))
oratcl0
% oralogon scott/tiger@(DESCRIPTION=(ADDRESS=(PROTOCOL=tcp)(HOST=dl320)
(PORT=1522))(CONNECT_DATA=(SERVICE_NAME=orcl10g)))
oratcl2
```

Now is when a little Tcl scripting starts to really become useful. Trying to get connect strings like these formatted properly every time it is used can become an easy point of failure. A little helper function can be very useful at a time like this. Here is the last example again with a user defined procedure to help with the formatting.

Note : The rest of the examples in this chapter are presented in Tcl script format.

```
set ::env(ORACLE_HOME) /u01/app/oracle/product/11.1.0/db_1
package require Oratcl
proc build_connect_string {user pass proto host port service} {
set addr [format {ADDRESS=(PROTOCOL=%s)(host=%s)(port=%s)} \
$proto \
$host \
$port] 
set data [format {CONNECT_DATA=(SERVICE_NAME=%s)} $service]
set desc [format {(DESCRIPTION=(%s)(%s))} $addr $data]
set conn [format {%s/%s@%s} $user $pass $desc]
return $conn
} 
set cs1 [build_connect_string scott tiger tcp dl320 1521 orcl11g]
oralogon $cs1
set cs2 [build_connect_string scott tiger tcp dl320 1522 orcl10g]
oralogon $cs2
```

#### remote connections using Easy Connect

Starting with Oracle 10g and including the 10g Instant Client, Oracle introduced another way of connecting to a networked data source. A method that will at once feel easier to read and easier to code. Oracle refers to this method as an Easy Connect (URL) style service name and it is formatted as follows:

```
//host:[port][/service name]
```

Using the reference environment, these are valid Easy Connect (URL) style connect commands:

```
set ::env(ORACLE_HOME) /u01/app/oracle/product/11.1.0/db_1
package require Oratcl
oralogon scott/tiger@//dl320:1521/orcl11g
oralogon scott/tiger@//dl320:1522/orcl10g
```

#### SYSDBA, SYSOPER and SYSASM connections (Oratcl 4.5)

Using the latest version 4.5 of Oratcl, local or remote SYSDBA, SYSOPER or SYSASM connections have been implemented. These types of connections can be obtained with commands that use the one of the new command options –sysdba, -sysoper or –sysasm. It is important to note that SYSASM connections are only possible to an Oracle 11g ASM instance.

```
# sysdba connections
oralogon scott/tiger –sysdba
oralogon scott/tiger@orcl11g -sysdba
oralogon scott/tiger@//dl320:1521/orcl11g -sysdba
# sysoper connections
oralogon scott/tiger –sysoper
oralogon scott/tiger@orcl11g -sysoper
oralogon scott/tiger@//dl320:1521/orcl11g -sysoper
```

If you use more than one of these options, Oratcl will use the last one. The following command would result in a SYSDBA connection.

```
oralogon scott/tiger –sysdba –sysoper -sysdba
```

#### local SYSDBA and SYSOPER connections (Oratcl 4.1 -> Oratcl 4.4)

Using Oratcl versions 4.1 through 4.4, it is possible to obtain a SYSDBA or SYSOPER connection only to a locally running database.

```
[thelfter@dl320 ~]$ tclsh8.5
% set ::env(ORACLE_HOME) /u01/app/oracle/product/11.1.0/db_1
/u01/app/oracle/product/11.1.0/db_1
% set ::env(ORACLE_SID) orcl11g
orcl11g
% package require Oratcl
4.4
% oralogon sysdba
oratcl0
% oralogon sysoper
oratcl1
```

#### Additional options to oralogon

The optional -async argument enables nonblocking OCI calls. `oraping`, `oracommit`, `oraroll`, `oraparse`, `oraexec`, `orafetch`, `orasql`, `orabindexec` and `oraplexec` can return -3123 while pending; retry with the same arguments. Some internal calls, including metadata and LOB work, wait synchronously and can block. See Asynchronous Transaction Processing for overlap and cancellation rules.

The optional -failovercallback procname arguments provide Transparent Applicaton Failover (TAF) functionality to Oratcl. The given procname is invoked automatically on a TAF failover event. It is often used to re-execute "alter session" statements after the automatic reconnect to another RAC node. The procedure is called with the logon handle, the failover type and the failover event, on the thread that owns the interpreter. ::oratcl::codes holds the events (OCI_FO_BEGIN, OCI_FO_END, OCI_FO_ABORT, OCI_FO_REAUTH, OCI_FO_ERROR) and the types (OCI_FO_NONE, OCI_FO_SESSION, OCI_FO_SELECT, OCI_FO_TXNAL). For an OCI_FO_ERROR event, returning $::oratcl::codes(OCI_FO_RETRY) asks the client to try the failover again; any other result means no retry. The retry has not been verified against a RAC database. Here is an example.

#### Error codes and handling.

Limitations:

It is not possible to say what the maximum number of connections to a particular database will be. The functional limit depends on the specific Oracle database. If establishing a dedicated server connection, the limit can be estimated by subtracting the number of existing processes from the processes init.ora parameter. For instance, if you have processes=500 in your init.ora (or spfile) and a relatively unused (no other users connected) database, then you can expect to be able to open about 485 connections. If operating with the shared server configuration, then thousands of connections are possible depending on the shared server configuration. Refer to the Oracle net services for additional information. In addition to these limits, if the user account has been assigned to a profile that limits connections, then that will also impact the total number of connections.

Behind the Scenes: What does oralogon do?

For those Tcl API programmers out there, the logon-handle string is a Tcl_HashEntry created with Tcl_CreateHashEntry(). A pointer to the Oratcl LogPtr structure is stored as the hash value. This allows the other Oratcl commands requiring access to the LogPtr structure an efficient way to access the data structure without passing large amounts of data through the Tcl command API..

While this is not an OCI programming manual. I do believe that a short listing of the various OCI API functions utilized by the oralogon command will be helpful. Since the source code is readily available, I will not be including the actual code. The Oracle API calls (in order) used by this function are:

```
OCIEnvCreate();
OCIHandleAlloc(…, OCI_HTYPE_ERROR, …);
OCIHandleAlloc(…, OCI_HTYPE_SERVER, …);
OCIHandleAlloc(…, OCI_HTYPE_SVCCTX, …);
OCIServerAttach()
OCIAttrSet()
OCIHandleAlloc(…, OCI_HTYPE_SESSION, …);
OCIAttrSet(…, OCI_ATTR_USERNAME, …);
OCIAttrSet(…, OCI_ATTR_PASSWORD, …);
OCISessionBegin()
if –failovercallback then 
  OCIAttrSet(…, OCI_ATTR_FOCBK, …);
if –async then 
  OCIAttrSet(…, OCI_ATTR_NONBLOCKING_MODE, …);
```

Historic information:

If you have been tasked with maintaining or even upgrading applications that use older versions of Oratcl (3.0 or older), you will see that the documentation and programs refer to a LDA. A logon-data-area (LDA) was a data structure provided by oracle in the OCI6 and OCI7 (maybe even older) API. It is very common to see Oratcl code referring to an lda variable such as in the following sample. In fact I still refer to the logon-handle return string as an lda in most of the automatic tests and in many of my programs as well.

```
set lda [oralogon scott/tiger]
```

There is nothing wrong with referring to the logon-string as an lda, as in the context of the Oratcl application, this is really only a variable name and it has enough historic contexts for others reading your code to understand what you mean.

### oraping

```
oraping logon-handle
```

`oraping` checks an open connection using Oracle's `OCIPing`. It returns `0` on success and raises a Tcl error on failure. A normal success clears the logon handle's previous `oramsg` diagnostics. If Oracle returns success with information, the command still returns `0`, and `oramsg $logon-handle rc` and `oramsg $logon-handle error` contain the warning. OCI failures also update these diagnostics; argument and compatibility errors do not.

The command requires a client library that provides `OCIPing`; otherwise it raises an error with `-errorcode {ORATCL UNSUPPORTED OCIPing}` without preventing Oratcl from loading. On an async connection it can return `OCI_STILL_EXECUTING` (-3123), also recorded in `oramsg $logon-handle rc`; repeat `oraping` on the same handle until it returns 0 or raises an error.

A successful ping confirms liveness only at that moment; it does not guarantee that a later operation will succeed or reconnect a failed session. It can block because of network conditions or concurrent use, subject to Oracle client configuration.

```
if {[catch {oraping $lh} message]} {
    puts stderr "Connection check failed: $message"
}
```

For an async handle, poll until the call completes:

```
while {[oraping $lh] == $::oratcl::codes(OCI_STILL_EXECUTING)} {
    after 1
}
```

### orabreak

`orabreak statement-handle` cancels a pending operation on that handle's async connection. For a pending operation, `orabreak logon-handle` also works. It synchronously finishes the interrupted OCI call and resets the connection, returning 0 on success; this can block without a built-in deadline. If both the interrupted call and the first reset return ORA-01013 and `OCIPing` is available, Oratcl attempts one ping and another reset. The ping may flush queued OCI work; recovery is best-effort, not guaranteed. If cancellation or recovery fails, the command raises an error and the connection remains unavailable for other work; retry `orabreak` before reusing it. Cancellation does not establish whether an interrupted transaction took effect.

### oralogoff

Once we have created oracle sessions, the next natural question is how are they closed. The oralogoff command provides the ability to disconnect the session identified by the logon-handle parameter. It has a very simple syntax.

```
oralogoff logon-handle
```

The logon-handle passed to the oralogoff command must have been previously created by the oralogon command. In addition to disconnecting the Oracle session, oralogoff performs the following functions:

- All uncommitted DML transactions are committed (for all statement-handles created with oraopen and this logon-handle).

- All statement-handles created with the oraopen command using the logon-handle are closed.

- All memory structures associated with the logon-handle and the now closed statement-handles is freed.

- The logon-handle string is removed from the internal Tcl hash causing all subsequent Oratcl commands to raise an error if the logon-handle string is used as a parameter.

A properly coded application will specifically close any sessions that it has opened when it is through with them. On interpreter deletion Oratcl attempts to cancel pending work and close sessions. If cancellation or reset fails, it reports the failure on standard error and retains the affected resources rather than freeing memory that OCI may still use.

The example for oralogoff is quite simple.

```
set lh [oralogon scott/tiger]
oralogoff $lh
```

Error codes and handling

The oralogoff command will return a number value return code. Unlike many other return code systems where a 1 is a success and a 0 is a failure, Oratcl return codes operate using OCI return values. The return code OCI_SUCCESS is equal to 0. Therefore a return code of 0 is a success.

Behind the Scenes: What does oralogoff do?

The Oracle API calls used by this function are:

```
OCISessionEnd();
OCIServerDetach();
```

## Managing Oracle transactions

### oracommit

```
oracommit logon-handle
```

In many database programs, it is helpful to allow for periodic commits. The purpose of the oracommit command it to issue a commit to the oracle database. When issued, the commit affects all DML performed by any statement-handle opened with the logon-handle. This is an important consideration to take into effect when writing programs using Oratcl. It is possible, even desirable to open multiple statement-handles using a single connection to the database, the concept is similar to having multiple cursors in a pl/sql procedure. The Oracle API calls that arrange for the commit operate on the logon-handle data structures and thus issue the commit (or rollback) to the entire connection.

Best practices. In the old days of Oracle, before the UNDO tablespace and auto expanding data files, it was common to run into the dreaded snapshot too old error. This error was typically encountered when the rollback segment assigned to the user’s session filled up. The Oracle database of today is much more forgiving in this area, but even so, it is best to have your applications perform a commit periodically. Just like programming in pl/sql, proper commit handling can have a serious impact on your application's performance. Committing every transaction immediately is likely a good step for OLTP applications, but for large data set loading and processing, committing too frequently will seriously impact database performance.

Error codes and handling.

An error will be raised if the logon-handle parameter is invalid.

On an async connection, `oracommit` can return -3123 while the commit is pending. Repeat the same call until it returns 0 or raises an error; do not start another operation on that connection in between.

Behind the Scenes: What does oracommit do?

The Oracle API call used by this function is:

```
OCITransCommit();
```

### oraroll

```
oraroll logon-handle
```

The alternative to committing a pending transaction is the rollback. Issuing the rollback will undo any DML transactions performed by any statement-handle opened with the logon-handle since the last time the logon-

handle was commited. Even DML statements issued with a statement-handle that has been closed with oraclose, will be rolled back.

Error codes and handling.

Again an error is raised if the logon-handle parameter is invalid.

On an async connection, `oraroll` can return -3123 while rollback is pending. Repeat the same call until it returns 0 or raises an error.

Behind the Scenes: What does oraroll do?

The Oracle API call used by this function is:

```
OCITransRollback();
```

### oraautocom

```
oraautocom logon-handle boolean
```

There are times in applications, where data integrity is more important than performance, many OLTP applications are constructed in this way. When DML transactions are important enough to require instant committing, Oratcl has made this easy for you by providing an oraautocom command. This command has two parameters, a logon handle and a boolean. The command enables or disables the automatic commit of SQL manipulation statements using any statement-handle opened through the connection specified by logon-handle. The boolean parameter may be any value that Tcl will evaluate to boolean true (1, on, true) to enable automatic commit, or boolean false (0, off, false) to disable. After setting the new automatic commit status, oraautocom returns the new commit status (1 for on, 0 for off) for validation purposes. The automatic commit feature defaults to "off".

```
# turn on autocommit
oraautocom $lh 1
oraautocom $lh on
oraautocom $lh true
# turn off autocommit
oraautocom $lh 0
oraautocom $lh off
oraautocom $lh false
```

In function, all this command does is set or unset a flag that is used by the oraexec command. This flag sets an OCI level value that instructs the oracle database to perform a commit for the session after executing the command passed.

Use `oraconfig $lh autocommit` to read the same setting, or `oraconfig $lh autocommit boolean` to set it. Neither setter itself commits or rolls back pending work.

## Performing SQL Queries and DML Statements

Now that we have the basic fundamentals of package loading and establishing database connections out of the way, its now time to get to where the real action is, running those SQL queries and DML statements is what we are here for. Programmers of PL/Sql packages might notice some similarities between the procedures used here and those used in PL/Sql.

### Oratcl statement-handle

All DML and SQL operations are performed in Oratcl using a statement-handle parameter. A statement- handle in Oratcl is the glue between Tcl and an Oracle OCI handle.

Before detailing each command individually, lets start with a small example. Using the sample schema loaded into the scott/tiger oracle account. Here is a sample script to insert a row into the EMP table of the scott/tiger sample schema.

```
package require Oratcl
set lh [oralogon scott/tiger]
set sh [oraopen $lh]
set sql {insert into emp (empno, ename, job, mgr, sal, deptno) \
values (8000,'WELLS','VP', 7439, 4000, 10)}
oraparse $sh $sql
oraexec $sh
oracommit $lh
oraclose $sh
oralogoff $lh
```

### oraopen

```
oraopen logon-handle
```

The purpose of oraopen is to create a statement-handle. The oraopen command returns a handle string to be used with subsequent Oratcl commands that require a statement-handle parameter. The logon-handle parameter must be a valid login-handle previously obtained from oralogon. It is possible and even desirable to open multiple statement handles using a single logon-handle. The oraopen command raises a Tcl error if the logon-handle specified is not valid.

#### statement-handle limits

The limit to the number of simultaneous open statement-handles is determined per connection by the Oracle database configuration, the init.ora parameter open_cursors determines the actual limit to the statement-handle count.

Behind the Scenes: What does oraopen do?

The Oracle API call used by this function is:

```
OCIHandleAlloc(…, OCI_HTYPE_STMT, …);
```

### oraclose

```
oraclose statement-handle
```

Close the specified statement-handle and free any memory segments linked to it. The oraclose command raises a Tcl error if the statement-handle specified is not open. Now that we can open and close statement- handles, we can move on towards using them to perform SQL queries which will take the form of:

Behind the Scenes: What does oraclose do?

The Oracle API call used by this function is:

```
OCIHandleFree();
```

Now that we can open and close statement-handles, we can move on towards using them to perform SQL queries which will take the form of:

```
oraparse 
Send the SQL statement to the database to be parsed
Determine the columns being selected 
orabind
optional step:
links data values from Tcl to placeholders in the SQL statement
oraexec
send the SQL statement to the database for execution
orafetch
obtain the result set from the database
```

A DML statement will follow a similar course, only omitting the orafetch, as there will not be return data for an INSERT, UPDATE, DELETE statement.

```
oraparse
Send the SQL statement to the database to be parsed
Determine the columns being selected 
orabind
optionally step:
link data values stored in Tcl to placeholders in the SQL statement
oraexec
send the SQL query to the database for execution
```

Similarly an anonymous PL/SQL statement uses the same commands

```
oraparse 
Send the PL/SQL statement to the database to be parsed
Determine the pl/sql parameters 
orabind
optional step:
links data values from Tcl to placeholders in the PL/SQL statement
oraexec
send the PL/SQL statement to the database for execution
orafetch
obtain the OUT parameters returned by the PL/SQL from the database
```

### oraparse

```
oraparse statement-handle statement-text
```

Send the SQL statement statement-text to the Oracle server for decomposition. The statement-text can be either a SQL or anonymous PL/SQL statement. There are a great many Oracle API calls made by this command especially for SELECT sql commands. The statement-text may contain bind variable placeholders that begin with a colon ':' character that orabind will use later for value substitution.

Examples:

```
oraparse $sh {select sysdate from dual}
oraparse $sh {delete from scott.emp where ename = ‘WELLS’}
oraparse $sh {delete from scott.emp where ename = :ename}
oraparse $sh {declare time number; begin :time := dbms_utility.get_time; end;}
```

Error conditions:

The statement-handle must be a valid handle previously opened with oraopen.

Return codes:

The oraparse command returns the numeric return code for OCI_SUCCESS a 0 on successful parsing of the statement-text, and the error code returned by the Oracle API when parsing fails. Oraparse raises a Tcl error if the statement-handle specified is not open, or if the statement-text is syntactically incorrect.

Behind the Scenes: What does oraparse do?

The Oracle API calls used by this function are:

```
OCIStmtPrepare();
OCIAttrGet(…, OCI_ATTR_STMT_TYPE, );
if (SELECT) then
  OCIStmtExecute(…,OCI_DESCRIBE_ONLY);
  if (ERROR) then
    OCIAttrGet(…, OCI_ATTR_PARSE_ERROR_OFFSET, …);
  OCIAttrGet(…, OCI_ATTR_SQLFNCODE, …);
  OCIAttrGet(…, OCI_ATTR_PARAM_COUNT, …);
  foreach parameter loop
    OCIParamGet();
    OCIAttrGet(… , OCI_ATTR_NAME, …);
    OCIAttrGet(…, OCI_ATTR_DATA_SIZE, …);
    OCIAttrGet(…, OCI_ATTR_DATA_TYPE, …);
    OCIAttrGet(…, OCI_ATTR_PRECISION, …);
    OCIAttrGet(…, OCI_ATTR_IS_NULL, …);
    if (NAMED TYPE) then
      OCIAttrGet(…, OCI_ATTR_TYPE_NAME, …);
  end loop;
end if (SELECT)
```

### orabind

```
orabind statement-handle ?-arraydml|-boolean? ?:varname value ...?
```

The orabind command is used to link Tcl strings to SQL variables in a previously parsed SQL statement. This is done for efficiency so that Oracle can parse the SQL statement once and then use it multiple times to perform similar actions. Orabind may be executed repeatedly on a previously parsed statement. Binding should only be done in conjunction with sql types (1-4, 16) select, insert, update, delete, merge and with the PL/SQL types (8-9) begin and declare statements. Optional :varname value pairs allow substitutions on SQL bind variables. Ordinary binds may be supplied across multiple calls; rebinding one name leaves the others unchanged. All placeholders must be bound before execution. Parsing a new statement or closing the handle clears its binds.

For native Boolean binds, `orabind $cur -boolean :flag true` binds all pairs in that call as `SQLT_BOL`. Values may be any Tcl Boolean, or an empty string for SQL NULL. Rebinding with `-boolean` changes a prior ordinary bind to native Boolean; rebinding without it changes a native bind back to an ordinary string. PL/SQL IN OUT values return as `1`, `0` or the configured `nullvalue`. Native Boolean binds cannot be mixed with array DML on the same parsed statement; reparse first. Other binds can be supplied in separate ordinary calls.

Example:

```
set sql {insert into scott.emp(empno, ename) values(:empno, :ename)}
oraparse $cur $sql
orabind $cur :empno 1234 :ename {Todd Helfter}
oraexec $cur
```

**Cumulative binding:** Ordinary `orabind` calls on the same parsed statement add new names or replace the values of names already bound. Names omitted from a call keep their values, so a script can build the bindings as values become available without assembling one large Tcl list. All placeholders must be bound before execution. For example, with an open statement handle `$cur`:

```
oraparse $cur {select :a, :b, :c, :d from dual}
orabind $cur :a one :b two
orabind $cur :c three :d initial
oraexec $cur
orafetch $cur -datavariable row
puts $row
```

This prints `one two three initial`. The same parsed statement can then be executed in a loop with only the fourth value changed:

```
foreach value {first second third} {
  orabind $cur :d $value
  oraexec $cur
  orafetch $cur -datavariable row
  puts $row
}
```

The rows are `one two three first`, `one two three second` and `one two three third`. The other three values remain bound across successful executions. Parsing another statement or closing the handle clears the bindings; an Oracle execution error can also clear them, so bind all required values again before retrying.

Error conditions:

- The statement-handle must have been opened with oraopen.
- An SQL or PL/SQL statement must have been previously parsed by the oraparse command using the same statement-handle.
- The binding placeholders must be prefixed by a colon ":".
- It is not an error to call orabind without any :varname value pairs, but no binding will occur.

Orabind return codes:

- 0 All bindings are successful.
- 1003 Binding placeholders do not match the parsed SQL or the SQL statement has not been parsed.
- Refer to Oracle error numbers and messages for other possible values.

Before executing SELECT, DML or anonymous PL/SQL, oraexec (and therefore orabindexec and oraplexec) checks for missing placeholders. It raises a Tcl error with `-errorcode {ORATCL MISSING_BIND}` and sets `oramsg $cur rc` to 1008 assigned by Oratcl. For oraexec or orabindexec, bind the missing value and retry; oraplexec parses again, so supply all required bindings when retrying it.

Using SQL bind variables is more efficient than letting Oracle reparse SQL statements. Use a combination of oraparse / orabind / oraexec for maximum efficiency:

```
set sql {insert into scott.emp(empno, ename) values(:empno, :ename)}
oraparse $cur $sql
foreach numb [list 1235 1236 1237 1238] name [list Ted Alice John Sue] {
  orabind $cur :empno $numb :ename $name
  oraexec $cur
}
```

2447 microseconds per iteration

Is faster and incurs less load on the database than:

```
foreach numb [list 1235 1236 1237 1238] name [list Ted Alice John Sue] {
  set sql "insert into scott.emp(empno, ename) values ($numb, '$name')"
  oraparse $cur $sql
  oraexec $cur
}
```

3475 microseconds per iteration

Behind the Scenes: What does orabind do?

The Oracle API calls used by this function are performed for each bind field:

```
if (string data) then
  if (unicode) then
    OCIBindByName();
    OCIAttrSet(…, OCI_ATTR_CHARSET_ID, );
    OCIAttrSet(…, OCI_ATTR_MAXDATA_SIZE, );
  else
    OCIBindByName();
    if (arraydml) then
      OCIBindDynamic)
    endif
else
  if (refcursor data) then
    OCIBindByName(…, SQLT_RSET, …);
  endif
endif
```

AUTHORS NOTE: In my own applications, I always use bind variables for every SQL statement, even those that are executed only once. Here are some reasons why:

- orabind removes the burden of escaping the single quote characters in your character data.
- orabind reduces the number of SQL statements in the Oracle parse cache keeping other statements in the cache from being swapped out.
- orabind provides the database and the DBA a single SQL statement for purposes of tuning and execution path analysis

### oraexec

```
oraexec statement-handle ?-commit?
```

Execute a previously parsed and optionally bound SQL statement. Statement-handle must be a valid handle previously opened with oraopen. An SQL statement must have previously been parsed by the oraparse command. Orabind and oraexec commands may be repeatedly issued after a statement is parsed.

The optional -commit argument specifies that the SQL will be committed upon successful execution.

### orafetch

```
orafetch statement-handle ?options ...?
```

The orafetch command retrieves data from a prior sequence of oraparse, orabind and oraexec commands. Values are generally returned as strings; BLOBs are byte arrays, ref_cursors appear as empty strings, and native BOOLEAN values are Tcl Booleans (`1` or `0`). The default BOOLEAN fetch remains text; see `oraconfig nativeboolean`. Orafetch returns 0 for a row, 1403 for no more data, or -3123 when asynchronous execution is still in progress.

The following options can also be specified.

- -datavariable Specifies the variable to be set with a list containing the row of data fetched. The list returned in the datavariable by orafetch contains the values of the selected columns in the order specified by select.

- -dataarray Specifies the array in which the individual columns of data fetched will be set.

- -indexbyname When combinded with the -dataarray option, orafetch will use the column names from the query as the index (hash) values of the array.

- -indexbynumber When combinded with the -dataarray option, orafetch will use the column positon number from the query as the index (hash) values of the array.

- -command Specifies a script to eval when orafetch retrieves a row of data. This script may reference the variable and array specified by other options.

Orafetch raises a Tcl error if the statement-handle specified is not open, or if an unknown option is specified.

## Oracle 23ai and 26ai

Most of what Oracle added in 23ai and 26ai needs nothing from Oratcl: it is SQL, and it goes through orasql, oraparse and oraexec like any other statement. This section says what was tried against Oracle 26ai Free with a 23.26 client (`tests/types26.test` and `tests/sql26.test`) and what Oratcl does not do yet. The new tests are skipped on an older database.

**The new column types** come back as text by default:

```
% orafetch $stm -datavariable row
0
% set row
1 T {[1.5E+000,2.5E+000,3.5E+000]} {{"a":1,"b":[2,3]}}
```

That row is a BOOLEAN (`T` or `F`), a VECTOR and a JSON document; a NULL is an empty string, as for every column. oradesc and oracols name the three types (`BOOLEAN`, `VECTOR`, `JSON`), and the precision of a VECTOR is its number of dimensions (`oracols $stm precision`). A VECTOR is fetched whole, and a LONG, LONG RAW or JSON value that does not fit longsize is an error that names the column (raise longsize with oraconfig).

**Binding:** Bind a vector or a JSON document as text and convert it in the SQL:

```
oraparse $stm {insert into docs (id, vec, doc) values (1, to_vector(:v), json(:d))}
orabind $stm :v {[1.5,2.5,3.5]} :d {{"a":1}}
oraexec $stm
```

A VECTOR column cannot be created in the SYSTEM tablespace (ORA-43853): name another tablespace.

**SQL that works as it is**, each with a test in `tests/sql26.test`:

```
select 1 + 1 as two, 'a' || 'b' as ab                            ;# SELECT without FROM
select mod(id, 2) as parity, count(*) from t group by parity      ;# GROUP BY a column alias
update t set t.n = u.n from u where t.id = u.id                   ;# a direct join in UPDATE
delete t from u where t.id = u.id                                 ;# and in DELETE
select * from graph_table (g match (v is item where v.tag = 'a')
    columns (v.id as id))                                         ;# SQL property graph query
```

(GROUP BY a column position, `group by 1`, is not accepted by Oracle 26ai Free.) Creating a property graph needs the CREATE PROPERTY GRAPH privilege. JSON Relational Duality views, lock-free reservations, priority transactions, data use case domains, schema privileges, SQL Firewall and the other features of the release that are SQL or server settings are ordinary statements to Oratcl, but they have not been tried.

**An older client** reports less: an Oracle 19c client describes a VECTOR as a CLOB, fetches a BOOLEAN as `1` or `0`, and does not append the error help URL to messages (so there is nothing to suppress). Oratcl works with such a client; only the new column types look different.

**Not supported yet:** a vector fetched or bound as a Tcl list of numbers and JSON as binary OSON. Each needs a design of its own and is on the TODO list. Oracle Net-managed OAuth2 token login works in the configuration below; an Oratcl API for an application-supplied token has not been implemented.

### Native BOOLEAN fetches and binds

Oratcl 5.1 can fetch and bind Oracle BOOLEAN values using OCI's native `SQLT_BOL` type. Both features are opt-in: existing scripts retain ordinary string binds and the Oracle client's text representation when fetching. With the tested 23.26 client, that representation is `T` or `F`; other clients can return something different.

**Fetching.** Set `nativeboolean` on each statement handle before parsing a query to fetch columns the client describes as BOOLEAN as Tcl `1` or `0`. SQL NULL is returned as the statement's `nullvalue`, which defaults to the empty string. Changing the option affects the next parse, not a query already parsed; a REF CURSOR is described at execution. The following example uses an open statement handle `$stm` and sets a visible NULL marker:

```tcl
set sql {select flag from (
    select 1 id, true flag from dual
    union all select 2, false from dual
    union all select 3, cast(null as boolean) from dual
) order by id}

foreach mode {0 1} {
    oraconfig $stm nativeboolean $mode nullvalue NULL
    oraparse $stm $sql
    oraexec $stm
    set values {}
    while {[orafetch $stm -datavariable row] == 0} {
        lappend values [lindex $row 0]
    }
    puts "$mode: $values"
}
```

With the tested client, this prints:

```text
0: T F NULL
1: 1 0 NULL
```

`nativeboolean` defaults to `0` for each new statement. Set it back to `0` and reparse to use the client's legacy representation again. `nullvalue` is also per statement; choose a marker appropriate for the application.

**Binding.** Use `-boolean` to bind one or more name/value pairs as `SQLT_BOL`. Tcl Boolean values such as `true`, `false`, `1`, and `0` are accepted; an empty string (`{}`) means SQL NULL, and an invalid Boolean is an error. This example binds and fetches each value using the same open `$stm`:

```tcl
oraconfig $stm nativeboolean 1 nullvalue NULL
oraparse $stm {select case when :b = true then true
                           when :b = false then false
                           else cast(null as boolean) end from dual}
foreach value {true false {}} {
    orabind $stm -boolean :b $value
    oraexec $stm
    orafetch $stm -datavariable row
    puts [lindex $row 0]
}
```

The output is `1`, `0`, and `NULL` on separate lines. `nativeboolean` controls fetches only; it is not required for `-boolean` binds. All pairs in a `-boolean` call are native Boolean binds. Supply non-Boolean values in separate ordinary `orabind` calls. Rebinding a name with or without `-boolean` changes its bind type accordingly. Native Boolean binds and array DML cannot be mixed on the same parsed statement; reparse before switching. `orabindexec` and `oraplexec` also accept `-boolean`.

For example, a PL/SQL IN OUT bind returns its changed value through `orafetch`:

```tcl
oraplexec $stm {begin :b := not :b; end;} -boolean :b true
orafetch $stm -datavariable row
puts [lindex $row 0]
```

This prints `0`. Native PL/SQL IN OUT values return `1`, `0`, or the configured `nullvalue`.

**Compatibility.** Native support depends on the client and database. SQL BOOLEAN fetch and bind were tested with Oracle 26ai and client 23.26; PL/SQL Boolean binding was also tested with client 18.5. An older client can describe a SQL BOOLEAN as another type, so `nativeboolean` will not convert that column even when enabled. An older database server has not yet been tested. Leave native features off for existing scripts or combinations that do not support them; Oratcl does not automatically substitute a compatible native type.

### OAuth2 token login with Keycloak: an isolated lab

Oratcl can use an access token **without an Oratcl code change** when the Oracle client is configured to read the token from a file. `oralogon /@alias` uses OCI external credentials; Oracle Net reads and presents the token. Neither Oratcl nor SQL*Plus obtains or refreshes it in this flow.

Oratcl's external-credentials support and Oracle's OAuth2 login both predate this lab: Oracle documents Azure AD OAuth2 access-token login for [Oracle Database 19.16](https://docs.oracle.com/en/database/oracle/oracle-database/19/dbseg/updates-oracle-database-security-19c.html). What is new in [23.26.4](https://docs.oracle.com/en/database/oracle/oracle-database/26/ddscg/changes-this-release-oracle-deep-data-security.html) is the configurable `OAUTH2` identity-provider type, with Keycloak as its initial supported provider. We have not tested this token-file login with older clients or databases.

This lab was tested with Oratcl 5.1, Instant Client 23.26.4, Oracle AI Database 26ai Free 23.26.4, Keycloak 26.8.4 and rootless Podman 4.9 on Oracle Linux 8. SQL*Plus and Oratcl both logged in as the Keycloak user over TCPS using TLS 1.3. The Oracle session was schema-less (`XS$NULL`); `ORA_END_USER_CONTEXT.username` identified the user, and the mapped data role and `CREATE SESSION` privilege were active. The original password login still worked over TCP and TCPS. Oracle lists the configurable `OAUTH2` identity provider as new in 23.26.4.

This establishes technical behavior in that combination, **not** licensing entitlement: confirm the applicable Oracle Free terms. Microsoft Entra ID, OCI IAM, older clients and servers, expired tokens and invalid tokens were not tested. Keycloak does not prove provider-specific Entra ID or OCI IAM behavior. See Oracle's [direct-logon setup](https://docs.oracle.com/en/database/oracle/oracle-database/26/ddscg/iam-managed-users-connecting-directly-5.html), [database IAM configuration](https://docs.oracle.com/en/database/oracle/oracle-database/26/ddscg/configure-database-iam-integration.html) and [SQL-client configuration](https://docs.oracle.com/en/database/oracle/oracle-database/26/ddscg/configure-sql-client-end-user-direct-logon.html).

**Use a disposable test VM and PDB.** The example enables Keycloak development mode, uses its embedded development database, disables client-certificate authentication for the test listener and installs a private test CA into the VM's system trust store. The CA is then trusted by *all* applications using that store. This is not a production deployment. Restrict the HTTPS and TCPS ports to trusted hosts; Keycloak's admin console is also reachable on its HTTPS port. Never commit or print passwords, private keys or tokens. Use trusted TLS and certificate name matching; do not disable certificate validation to make a connection work.

The examples use the following names; replace hostnames, addresses, paths and the PDB GUID consistently. `db.example.test` must resolve to the VM from both the database and the client. A stable address is preferable: if the address changes, a container bound to the old address cannot start.

| Item | Lab value |
|---|---|
| VM / database host | `db.example.test` |
| Keycloak HTTPS | `https://db.example.test:8443` |
| Keycloak realm / user | `oratcl` / `oratcl-test` |
| Public client / database audience | `oratcl-sql` / `oratcl-db` |
| Keycloak realm role / Oracle data role | `ORATCL_USER` / `ORATCL_OAUTH_DATA` |
| Oracle PDB / TCPS port | `FREEPDB1` / `2484` |

#### 1. Run Keycloak with HTTPS

On the VM, as the lab user, set a private working directory and the VM's bridged address. Use the actual address in place of `192.0.2.10`. This procedure creates new files, a Podman secret and a volume; choose another name if they already exist.

```sh
umask 077
export LAB="$HOME/oratcl-keycloak-lab"
export HOST=db.example.test
export BIND_ADDRESS=192.0.2.10
mkdir -m 700 "$LAB" "$LAB/tls"
```

Create a test CA and a Keycloak certificate. The separate CA configuration avoids duplicate certificate extensions. Keep `ca.key`, `server.key` and the password file private. The certificate is valid for one year; replace it before expiry.

```sh
openssl genrsa -out "$LAB/ca.key" 2048
cat > "$LAB/ca-ext.cnf" <<'EOF'
[req]
distinguished_name=dn
prompt=no
x509_extensions=ca_extensions
[dn]
CN=Oratcl Keycloak Test CA
[ca_extensions]
basicConstraints=critical,CA:TRUE
keyUsage=critical,keyCertSign,cRLSign
subjectKeyIdentifier=hash
authorityKeyIdentifier=keyid:always
EOF
openssl req -new -x509 -sha256 -days 730 -key "$LAB/ca.key" \
  -out "$LAB/ca.crt" -config "$LAB/ca-ext.cnf"
openssl genrsa -out "$LAB/tls/server.key" 2048
openssl req -new -sha256 -key "$LAB/tls/server.key" \
  -out "$LAB/server.csr" -subj "/CN=$HOST"
printf '%s\n' 'basicConstraints=critical,CA:FALSE' \
  'keyUsage=critical,digitalSignature,keyEncipherment' \
  'extendedKeyUsage=serverAuth' "subjectAltName=DNS:$HOST" > "$LAB/server-ext.cnf"
openssl x509 -req -sha256 -days 365 -in "$LAB/server.csr" \
  -CA "$LAB/ca.crt" -CAkey "$LAB/ca.key" -CAcreateserial \
  -out "$LAB/tls/server.crt" -extfile "$LAB/server-ext.cnf"
openssl verify -CAfile "$LAB/ca.crt" -verify_hostname "$HOST" "$LAB/tls/server.crt"
```

Pull the pinned image and create a persistent volume and a temporary bootstrap-admin password. The Podman secret keeps the password out of the container command line; the owner-only file lets the lab administrator retrieve it locally. Do not send its contents to another person or paste it into a ticket.

```sh
podman pull quay.io/keycloak/keycloak:26.8.4
openssl rand -hex 24 | tr -d '\n' > "$LAB/admin-password"
podman secret create oratcl-keycloak-admin "$LAB/admin-password"
podman volume create oratcl-keycloak-data
```

Create the container and a user service. `:Z` is for an SELinux-enforcing host. `start-dev` and the embedded database are strictly for this lab. The tested Podman version generates a systemd unit with `podman generate systemd`; that command is deprecated in newer Podman releases, where [Quadlet](https://docs.podman.io/en/latest/markdown/podman-systemd.unit.5.html) is preferred.

```sh
sudo loginctl enable-linger "$USER"
podman create --name oratcl-keycloak --userns keep-id \
  -p "$BIND_ADDRESS:8443:8443" \
  -e KC_BOOTSTRAP_ADMIN_USERNAME=admin \
  --secret source=oratcl-keycloak-admin,type=env,target=KC_BOOTSTRAP_ADMIN_PASSWORD \
  -v oratcl-keycloak-data:/opt/keycloak/data \
  -v "$LAB/tls:/etc/keycloak/tls:ro,Z" \
  quay.io/keycloak/keycloak:26.8.4 start-dev \
  --hostname="https://$HOST:8443" --http-enabled=false \
  --https-certificate-file=/etc/keycloak/tls/server.crt \
  --https-certificate-key-file=/etc/keycloak/tls/server.key
mkdir -p "$HOME/.config/systemd/user"
cd "$HOME/.config/systemd/user"
podman generate systemd --new --name --restart-policy=on-failure --files oratcl-keycloak
podman rm oratcl-keycloak
systemctl --user daemon-reload
systemctl --user enable --now container-oratcl-keycloak.service
systemctl --user is-active container-oratcl-keycloak.service
curl --noproxy '*' --fail --show-error --cacert "$LAB/ca.crt" \
  "https://$HOST:8443/realms/master/.well-known/openid-configuration"
```

The removal command above removes only the newly created container definition after generating the unit, not its volume; the service creates the container again. Wait for discovery to respond. The test service was also restarted and the realm remained available. Before using the console at `https://db.example.test:8443/admin/`, arrange for the browser to trust `ca.crt` using its supported trust-store procedure. The `admin` bootstrap account is temporary: create a permanent administrator and remove the bootstrap account after verifying the replacement. Do not distribute or install `ca.key`.

#### 2. Create the realm and token claims

In the Keycloak admin console:

1. Create realm `oratcl` and realm role `ORATCL_USER`. Create an enabled user `oratcl-test`, fill in its required profile fields, set a non-temporary test password and assign the role. The lab used a non-deliverable `example.invalid` address.
2. Create OpenID Connect client `oratcl-sql` as a **public** client. Enable Standard Flow, require PKCE with `S256`, and disable Direct Access Grants and implicit flow. Allow only `http://127.0.0.1:8765/callback` and `http://localhost:8765/callback` as redirect URIs.
3. In the client's dedicated scope, add a hard-coded audience mapper: custom audience `oratcl-db`, included in the **access token**. Add a User Realm Role mapper: claim name `roles`, multivalued, included in the access token. The claim must be a top-level array, not `realm_access.roles`.
4. Evaluate a token for the test user. Confirm its `iss`, `aud`, `preferred_username`, `azp` and top-level `roles` claims. Do not print or save the token in the repository. Keycloak used `azp` for the public client ID; `client_id` was absent in this test.

The database uses the realm URL as the issuer and retrieves signing keys from its `protocol/openid-connect/certs` endpoint. A database audience and role mapping are necessary; a valid token for an unrelated audience is not sufficient.

#### 3. Create Oracle wallets and configure the PDB

Back up the test database and existing Oracle Net files before changing them. The steps below require the Oracle software owner and a SYSDBA. They restart the database and listener. Do not replace an existing `WALLET_ROOT` or wallet: integrate with the existing configuration instead.

For this lab, create an auto-login-only server wallet containing a self-signed database certificate and the Keycloak CA. Protect the wallet: an auto-login wallet containing a private key can be used by anyone who can read it. The subject and SAN must match the database hostname the client uses.

```sh
export ORACLE_HOME=/opt/oracle/product/26ai/dbhomeFree
mkdir -m 700 "$LAB/db-wallet" "$LAB/client-wallet"
"$ORACLE_HOME/bin/orapki" wallet create -wallet "$LAB/db-wallet" -auto_login_only
"$ORACLE_HOME/bin/orapki" wallet add -wallet "$LAB/db-wallet" \
  -dn "CN=$HOST" -asym_alg RSA -keysize 2048 -sign_alg sha256 \
  -self_signed -validity 365 -addext_san "DNS:$HOST" -auto_login_only
"$ORACLE_HOME/bin/orapki" wallet add -wallet "$LAB/db-wallet" \
  -trusted_cert -cert "$LAB/ca.crt" -auto_login_only
"$ORACLE_HOME/bin/orapki" wallet export -wallet "$LAB/db-wallet" \
  -dn "CN=$HOST" -cert "$LAB/db-cert.crt"
"$ORACLE_HOME/bin/orapki" wallet create -wallet "$LAB/client-wallet" -auto_login_only
"$ORACLE_HOME/bin/orapki" wallet add -wallet "$LAB/client-wallet" \
  -trusted_cert -cert "$LAB/db-cert.crt" -auto_login_only
"$ORACLE_HOME/bin/orapki" wallet display -wallet "$LAB/client-wallet"
```

The client wallet should contain the database certificate under **Trusted Certificates** and no user certificate or private key. Find the PDB GUID as a database administrator:

```sql
SELECT name, RAWTOHEX(guid) FROM v$pdbs;
SHOW PARAMETER wallet_root
```

If `WALLET_ROOT` is unset, install the server wallet under a new wallet root, readable only by the Oracle software owner:

```sh
export WALLET_ROOT=/opt/oracle/admin/FREE/oratcl-wallet
export PDB_GUID=0123456789ABCDEF0123456789ABCDEF
sudo install -d -o oracle -g oinstall -m 750 "$WALLET_ROOT/$PDB_GUID/tls"
sudo install -o oracle -g oinstall -m 600 "$LAB/db-wallet/cwallet.sso" \
  "$WALLET_ROOT/$PDB_GUID/tls/cwallet.sso"
```

Replace the example GUID with the one returned by Oracle. Once the installed wallet is verified, protect or remove the extra `$LAB/db-wallet/cwallet.sso` copy, which also contains the database private key. The database's HTTPS request to Keycloak needed OS trust as well as the CA in the wallet. On this isolated Oracle Linux VM:

```sh
sudo install -o root -g root -m 644 "$LAB/ca.crt" \
  /etc/pki/ca-trust/source/anchors/oratcl-keycloak-test-ca.crt
sudo update-ca-trust extract
curl --noproxy '*' --fail --show-error \
  "https://$HOST:8443/realms/oratcl/.well-known/openid-configuration"
```

This changes trust for the entire VM. Obtain approval first and use a restricted test CA; do not do this on a shared production server merely to run the example.

Connect locally as `SYSDBA`, confirm `SHOW CON_NAME` is `CDB$ROOT`, and set the new root and restart. `WALLET_ROOT` is an instance-wide static parameter. After startup, confirm that `FREEPDB1` is read-write and open it if necessary.

```sql
ALTER SYSTEM SET WALLET_ROOT='/opt/oracle/admin/FREE/oratcl-wallet' SCOPE=SPFILE;
SHUTDOWN IMMEDIATE
STARTUP
SHOW PARAMETER WALLET_ROOT
SHOW PDBS
```

In the test PDB, confirm the current identity provider is `NONE` before changing it. The compact JSON omits `unique_id_claim` and `roles_claim`, whose documented defaults are `sub` and `roles`. The Oracle database rejected the longer configuration used initially with `ORA-32021`, reporting a 255-character parameter limit. The lab configuration contains only ASCII, so its character and byte counts are the same. If your hostname makes this example too long, use an appropriately shorter resolvable test hostname and matching certificates; do not omit required fields.

```sql
ALTER SESSION SET CONTAINER=FREEPDB1;
SHOW PARAMETER identity_provider
ALTER SYSTEM SET IDENTITY_PROVIDER_TYPE=OAUTH2 SCOPE=BOTH;
ALTER SYSTEM SET IDENTITY_PROVIDER_CONFIG='{"issuer":"https://db.example.test:8443/realms/oratcl","jwks_uri":"https://db.example.test:8443/realms/oratcl/protocol/openid-connect/certs","audience":"oratcl-db","username_claim":"preferred_username","application_id_claim":"azp"}' SCOPE=BOTH;

CREATE DATA ROLE ORATCL_OAUTH_DATA MAPPED TO 'ROLE=ORATCL_USER';
CREATE ROLE ORATCL_OAUTH_LOGIN;
GRANT CREATE SESSION TO ORATCL_OAUTH_LOGIN;
GRANT ORATCL_OAUTH_LOGIN TO ORATCL_OAUTH_DATA;
```

This grants login only, not a schema or application data access. Configure additional data roles and grants deliberately for your application.

#### 4. Enable TCPS and token authentication

Back up `$ORACLE_HOME/network/admin/listener.ora` and `sqlnet.ora`. Preserve the existing TCP and IPC addresses. In the listener's existing address list add:

```text
(ADDRESS = (PROTOCOL = TCPS)(HOST = db.example.test)(PORT = 2484))
```

Add these listener settings, replacing `<PDB_GUID>`:

```text
WALLET_LOCATION = (SOURCE = (METHOD = FILE)
  (METHOD_DATA = (DIRECTORY = /opt/oracle/admin/FREE/oratcl-wallet/<PDB_GUID>/tls)))
TLS_CLIENT_AUTHENTICATION = FALSE
```

The lab's server `sqlnet.ora` retained its existing name-resolution settings and added:

```text
SQLNET.AUTHENTICATION_SERVICES = (BEQ, TOKENAUTH)
TLS_CLIENT_AUTHENTICATION = FALSE
SQLNET.IGNORE_ANO_ENCRYPTION_FOR_TCPS = TRUE
```

These settings affect the VM's network configuration, not just this PDB; they can affect other authentication methods. Do not replace existing settings on a shared server without reviewing them. Oracle 26ai uses `WALLET_ROOT` for the database server wallet; the listener still needs `WALLET_LOCATION`.

As the Oracle software owner, restart the listener and verify that both TCP and TCPS endpoints and the `freepdb1` service appear:

```sh
export ORACLE_HOME=/opt/oracle/product/26ai/dbhomeFree
"$ORACLE_HOME/bin/lsnrctl" stop
"$ORACLE_HOME/bin/lsnrctl" start
"$ORACLE_HOME/bin/lsnrctl" status
```

In the lab, `lsnrctl reload` returned success but did not add the TCPS endpoint; a restart did. Dynamic PDB service registration may take a short time.

#### 5. Configure the client and obtain a token

On the client, create a private directory separate from the existing Oracle Net configuration. Copy **only** the client trust wallet and the public Keycloak CA certificate from the VM over an authenticated channel. The server wallet and CA private key must stay on the VM. Substitute the VM account and paths below:

```sh
umask 077
export TNS_ADMIN="$HOME/.oratcl-oauth-client"
mkdir -m 700 "$TNS_ADMIN" "$TNS_ADMIN/wallet" "$TNS_ADMIN/token"
scp labuser@db.example.test:/home/labuser/oratcl-keycloak-lab/client-wallet/cwallet.sso \
  "$TNS_ADMIN/wallet/cwallet.sso"
scp labuser@db.example.test:/home/labuser/oratcl-keycloak-lab/ca.crt "$TNS_ADMIN/keycloak-ca.crt"
chmod 600 "$TNS_ADMIN/wallet/cwallet.sso" "$TNS_ADMIN/keycloak-ca.crt"
```

In the isolated `$TNS_ADMIN/sqlnet.ora`, substitute the absolute client wallet path:

```text
WALLET_LOCATION = (SOURCE = (METHOD = FILE)
  (METHOD_DATA = (DIRECTORY = /home/labuser/.oratcl-oauth-client/wallet)))
TLS_SERVER_DN_MATCH = TRUE
SSL_SERVER_DN_MATCH = TRUE
TLS_CLIENT_AUTHENTICATION = FALSE
```

In `$TNS_ADMIN/tnsnames.ora`, substitute the absolute token directory and certificate DN:

```text
ORATCL_OAUTH =
  (DESCRIPTION =
    (ADDRESS = (PROTOCOL = TCPS)(HOST = db.example.test)(PORT = 2484))
    (CONNECT_DATA = (SERVICE_NAME = FREEPDB1))
    (SECURITY =
      (SSL_SERVER_DN_MATCH = TRUE)
      (SSL_SERVER_CERT_DN = "CN=db.example.test")
      (TOKEN_AUTH = OAUTH)
      (TOKEN_LOCATION = /home/labuser/.oratcl-oauth-client/token))
  )
```

Oracle Net reads the access token from the file named `token` in `TOKEN_LOCATION`. The tested client returned `ORA-25704` with only the newer `TLS_SERVER_DN_MATCH` spelling in the alias; the legacy `SSL_SERVER_DN_MATCH` and `SSL_SERVER_CERT_DN` spellings shown above worked. Both matching settings are **true**; this does not disable server verification. Oracle is deprecating the `SSL_` names, so check the documentation for your client version.

Obtain a short-lived **access token**, not an ID token, from Keycloak using authorization code with PKCE and put only its token value in `$TNS_ADMIN/token/token`, owned by the client user and mode `600`. Use a trusted OAuth client that supports PKCE and the registered redirect URI; SQL*Plus and Oratcl do not open a browser for this Keycloak flow. The lab exercised the authorization-code flow with PKCE, verified the issuer, audience and top-level role claims, and transferred the token securely into this file. Token acquisition, expiry and refresh remain the application's or operator's responsibility. The token must be refreshed before a new login after it expires; an existing session is a separate matter governed by Oracle's session policies. Never print the token or put it in a connect string.

For a reproducible **test-only** example, save the following as `get-keycloak-token.py` outside the repository. It prompts for the test user's password, verifies Keycloak's certificate against the supplied CA, performs the same authorization-code/PKCE exchange as the lab, and atomically writes the access token with mode `600`. It automates Keycloak's login form and can break if that form changes or requires another authentication step. For production, use a maintained browser-based OAuth client instead of automating password entry. Claim inspection here checks the expected values; Oracle validates the token and its signature when connecting.

```python
import base64
import getpass
import hashlib
import html.parser
import http.cookiejar
import json
import os
import secrets
import ssl
import tempfile
import urllib.parse
import urllib.request

base = os.environ["KEYCLOAK_URL"].rstrip("/")
ca = os.environ["KEYCLOAK_CA"]
token_file = os.environ["TOKEN_FILE"]
redirect = "http://127.0.0.1:8765/callback"
verifier = secrets.token_urlsafe(64)
challenge = base64.urlsafe_b64encode(
    hashlib.sha256(verifier.encode()).digest()
).decode().rstrip("=")
state = secrets.token_urlsafe(24)

if not base.startswith("https://"):
    raise SystemExit("Keycloak URL must use HTTPS")
password = getpass.getpass("Keycloak test-user password: ")

class Callback(Exception):
    def __init__(self, url):
        self.url = url

class RedirectHandler(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if newurl.startswith(redirect + "?"):
            raise Callback(newurl)
        return super().redirect_request(req, fp, code, msg, headers, newurl)

class LoginForm(html.parser.HTMLParser):
    def __init__(self):
        super().__init__()
        self.action = None

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if tag == "form" and attrs.get("id") == "kc-form-login":
            self.action = attrs.get("action")

context = ssl.create_default_context(cafile=ca)
opener = urllib.request.build_opener(
    urllib.request.ProxyHandler({}),
    urllib.request.HTTPSHandler(context=context),
    urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()),
    RedirectHandler(),
)
params = {
    "client_id": "oratcl-sql",
    "response_type": "code",
    "scope": "openid",
    "redirect_uri": redirect,
    "state": state,
    "code_challenge": challenge,
    "code_challenge_method": "S256",
}
auth = base + "/realms/oratcl/protocol/openid-connect/auth?"
with opener.open(auth + urllib.parse.urlencode(params), timeout=20) as response:
    form = LoginForm()
    form.feed(response.read().decode())
if not form.action or not form.action.startswith(base + "/"):
    raise SystemExit("Expected Keycloak login form not found")

login = urllib.parse.urlencode({
    "username": "oratcl-test", "password": password, "credentialId": ""
}).encode()
try:
    with opener.open(urllib.request.Request(form.action, data=login), timeout=20):
        raise SystemExit("Login did not redirect to the expected callback")
except Callback as callback:
    args = urllib.parse.parse_qs(urllib.parse.urlsplit(callback.url).query)
if args.get("state") != [state] or len(args.get("code", [])) != 1:
    raise SystemExit("Authorization callback missing code or matching state")

body = urllib.parse.urlencode({
    "grant_type": "authorization_code",
    "client_id": "oratcl-sql",
    "redirect_uri": redirect,
    "code_verifier": verifier,
    "code": args["code"][0],
}).encode()
url = base + "/realms/oratcl/protocol/openid-connect/token"
with opener.open(urllib.request.Request(url, data=body), timeout=20) as response:
    token = json.load(response)["access_token"]
payload = token.split(".")[1]
claims = json.loads(base64.urlsafe_b64decode(payload + "=" * (-len(payload) % 4)))
audience = claims.get("aud", [])
if isinstance(audience, str):
    audience = [audience]
if (claims.get("iss") != base + "/realms/oratcl"
        or "oratcl-db" not in audience
        or "ORATCL_USER" not in claims.get("roles", [])):
    raise SystemExit("Access token has unexpected issuer, audience or roles")

directory = os.path.dirname(os.path.abspath(token_file))
fd, temporary = tempfile.mkstemp(prefix=".token-", dir=directory)
try:
    with os.fdopen(fd, "w", encoding="utf-8") as output:
        output.write(token)
    os.replace(temporary, token_file)
finally:
    if os.path.exists(temporary):
        os.unlink(temporary)
print("Access token written to the private token file.")
```

Run it on the client after copying the CA certificate. It replaces the existing token file, if any; the token directory must already exist and be private.

```sh
export KEYCLOAK_URL=https://db.example.test:8443
export KEYCLOAK_CA="$TNS_ADMIN/keycloak-ca.crt"
export TOKEN_FILE="$TNS_ADMIN/token/token"
python3 get-keycloak-token.py
```

First use SQL*Plus as a control:

```sh
export TNS_ADMIN="$HOME/.oratcl-oauth-client"
sqlplus /@ORATCL_OAUTH
```

Then, with the same environment and an unexpired token:

```tcl
package require Oratcl 5.1
set lda [oralogon /@ORATCL_OAUTH]
set stm [oraopen $lda]
orasql $stm {select ora_end_user_context.username,
                    sys_context('userenv','network_protocol') from dual}
orafetch $stm -datavariable row
puts $row
oraclose $stm
oralogoff $lda
```

The test returned the Keycloak username and `tcps`. `SELECT role_name FROM v$end_user_data_role` returned `ORATCL_OAUTH_DATA`; `SELECT privilege FROM session_privs` included `CREATE SESSION`. Remove the short-lived token file when finished. To troubleshoot, check the listener and PDB, token expiry and claims, both certificate trust paths, and Oracle's alert log. `ORA-29024` while fetching the JWKS endpoint indicated that the database host did not yet trust the Keycloak CA in this lab.

## Altering Oratcl’s default behavior

### oraconfig

```
oraconfig statement-handle
oraconfig statement-handle ?option-name?
oraconfig statement-handle ?option-name ?option-value?
oraconfig logon-handle ?option-name ?option-value? ...?
```

The oraconfig command gets or sets statement or connection options, depending on the handle. With just a handle it returns a list of option-name and option-value pairs; with a name it returns that value; with name/value pairs it sets them. Option names must be given in full.

On a logon handle the options include `module` (up to 48 UTF-8 bytes), `action` (32 bytes), and `clientidentifier` (64 bytes). An empty string clears a label. NUL characters, overlong values, and a client identifier beginning with `:` are rejected. All supplied values, including `autocommit`, are checked before any are set; if a later OCI call fails, earlier successfully set options remain applied. Oracle receives the labels on a subsequent round trip. They are intended for monitoring, not authentication; do not put passwords in them.

Readback reports the values set through Oratcl, initially empty, not the server's actual state. Oracle or another API can set different values; for example, Oracle may choose a default module. Applications that reuse a connection must clear or replace labels for the next user or request. Test coverage includes Linux Instant Client 18.5 and 23.26.4 with Oracle 26ai.

```
oraconfig $lda module OrderService action Checkout clientidentifier customer123
set action [oraconfig $lda action]
oraconfig $lda action {} clientidentifier {}
```

The logon option `autocommit` reads or sets a Tcl Boolean, initially false, shared with `oraautocom`. It applies to subsequent executions on all statement handles of that connection, including existing handles. Setting it does not itself commit or roll back pending work. Like other connection options, it cannot be read or changed while an asynchronous operation is pending.

The following options apply to statement handles.

Option Description

bindsize The size of the reusable buffer created for each bind column by orabind, orabindexec and oraplexec for storing bind variable values. The default is 4000 bytes and the maximum is 214744647 bytes.

datesize Sets or returns the amount of data (in characters) used to represent a date column. Datesize defaults to 75 characters and the maximum is 7500 characters.

fetchrow s

Configure the number of rows fetched and cached by orafetch. The orafetch command will bulk fetch ‘fetchrows’ rows from the Oracle server with a single network round iteration. Fetchrows defaults to 10 rows and the maximum is dependent upon available memory.

lobpsize The amount of data (in characters) used in piecewise reads and writes to LOB types with the oralob command. The default is 10,000 characters and the maximum is 214744647 characters

longpsiz e

Sets or returns the amount of data (in characters) used in piecewise reads and writes to LONG types in the oralong command. Longpsize defaults to 50,000 characters and the maximum is 2,147,4.4,648 characters.

longsize The maximum amount of LONG, LONG RAW or JSON data returned by orafetch for each column of that type. The default is 40960 characters and the maximum is 2147483647. A LONG, LONG RAW or JSON value that does not fit is an error that names the column and longsize (before 5.0.2 a LONG or LONG RAW value was cut off without a word). A LONG RAW value is fetched as hexadecimal text, two characters a byte.

nullvalue Manage the NULL value substitution behavior. A value of "default" causes orafetch to substitute zeros for NULLs in numeric columns and null strings "{}" for NULLs in character columns. Any other value causes that value to be returned as a string for all NULLs. The default is "default".

nativeboolean When true, columns described as Oracle BOOLEAN are defined as `SQLT_BOL` and fetched as Tcl `1` or `0`. NULL uses `nullvalue` (empty by default). False is the default and preserves the client's text representation. Set it before parsing a query; a change affects the next parse, not existing fetch buffers. A REF CURSOR is described when executed. Older clients may describe BOOLEAN as another type, to which this option does not apply.

numbsiz e

Sets or returns the amount of data (in characters) used to represent a number column. Numbsize defaults to 40 characters and the maximum is 4000 characters.

Error conditions. For numeric values, a value less than or equal to zero or greater than the stated maximum will cause Oratcl to raise a TCL error.

- Setting the fetchrows to larger numbers for queries that return many rows may dramatically decrease the time spent fetching the rows. Changes to fetchrows only affects subsequent oratcl commands.

## Oracle DATE types

### oraclient

The oraclient command gets or sets the settings of the Oracle client library. They belong to the whole process rather than to a statement or logon handle: the Oracle client reads them once and applies them to every logon. With no arguments oraclient returns a list of the names and values, with a name it returns that value, and with a name and a value it sets it. Names must be given in full.

Option Description

suppresserrorurl Whether the Oracle client omits the "Help: <url>" line it appends to error messages (Oracle 23c/26AI clients). It applies to every connection, including connections that are already open, and to the errors of oralogon itself, so it can be set before the first logon. It has the same effect as the ORA_SUPPRESS_ERROR_URL environment variable (which the client honors by itself if you never use oraclient, and oraclient then reports it), but a value set with oraclient takes precedence over the variable. Setting it to true raises a Tcl error if a logon is open and the Oracle client does not support it. The default is false.

nls_lang The NLS_LANG environment variable, which decides the character set the client uses to talk to Oracle. The value has the form language_territory.characterset and each part is optional; a character set alone needs its leading dot, as in .AL32UTF8, which is the right setting for Tcl because Tcl strings are UTF-8. An empty value removes the variable. The Oracle client reads NLS_LANG only once per process, when the first oralogon creates its environment, so oraclient nls_lang can change it only before the first oralogon; afterwards a different value raises a Tcl error (setting the value it already has is accepted). The client uses NLS_LANG from the environment by itself, so oraclient is needed only to set it from Tcl; oraclient nls_lang returns the value the client will use or has used, which after the first logon is the value it read even if the variable has been changed since. When NLS_LANG is not set, or names no character set, Oratcl asks the client for UTF-8 (AL32UTF8), the encoding of Tcl strings, so non-ASCII text arrives intact (before 5.0.2 the client fell back to US7ASCII and replaced every character it could not represent with a question mark). A NLS_LANG that names a character set is used as it is, and Oratcl then passes Tcl's UTF-8 bytes unconverted, so text outside that character set is not stored correctly; use .AL32UTF8, or leave NLS_LANG unset.

```
package require Oratcl
oraclient nls_lang .AL32UTF8
oraclient suppresserrorurl true
set lda [oralogon scott/tiger@orcl]
```

### Querying Date Fields

Tcl handles all data as strings and lists. Oracle has very particular patterns to use with date literals in SQL. On queries, date literals will be converted to Tcl strings using the date format in effect at the time of the query. For insert and update statements, Tcl strings will be converted to date literals using the date format in effect at the time. Of course in both cases, the user can override any default behaviors with the TO_CHAR and TO_DATE Oracle functions. What follows are a series of examples that show what behaviors you can expect in the handling of date colums.

Example 1: Default date format DD-MON-YY

```
oraparse $cur {select empno, hiredate from emp where deptno=10}
oraexec $cur
while {[orafetch $cur -datavariable row] == 0} { puts $row }
8000 16-DEC-07
7782 09-JUN-81
7839 17-NOV-81
7934 23-JAN-82
```

Example 2 : Change returned date format using ‘alter session’ SQL.

```
# Use alter session to change returned date strings
oraparse $cur {alter session set nls_date_format='DD-MON-YYYY HH24:MI:SS’}
oraexec $cur
oraparse $cur {select empno, hiredate from emp where deptno=10}
oraexec $cur
while {[orafetch $cur -datavariable row] == 0} { puts $row }
8000 {16-DEC-2007 05:30:00}
7782 {09-JUN-1981 00:00:00}
7839 {17-NOV-1981 00:00:00}
7934 {23-JAN-1982 00:00:00}
```

Example 3: Change returned date format using the to_char function.

```
oraparse $cur { \
  select empno, to_char(hiredate,'DD-MON-YYYY HH24:MI:SS') from emp where deptno=10 \
}
oraexec $cur
while {[orafetch $cur -datavariable row] == 0} { puts $row } 
8000 {16-DEC-2007 05:30:00}
7782 {09-JUN-1981 00:00:00}
7839 {17-NOV-1981 00:00:00}
7934 {23-JAN-1982 00:00:00}
```

Example 4: Change returned date languages using ‘alter session’.

```
oraparse $cur {alter session set nls_date_format='Day : Month : YYYY HH:MI:SS am'}
oraexec $cur
oraparse $cur {alter session set nls_date_language='spanish'}
oraexec $cur
oraparse $cur {select empno, hiredate from emp where deptno=10}
oraexec $cur
while {[orafetch $cur -datavariable row] == 0} { puts $row }
8000 {Miercoles : Diciembre  : 2007 08:15:00 AM}
7782 {Martes    : Junio      : 1981 12:00:00 AM}
7839 {Martes    : Noviembre  : 1981 12:00:00 AM}
7934 {Sabado    : Enero      : 1982 12:00:00 AM}
```

### Inserting and Updating Date Fields

Example 5: Update a date field using the default database format.

```
oraparse $cur { \
  update scott.emp \
  set hiredate='17-DEC-07' \
  where empno = '8000'
}
oraexec $cur
oracommit $lda
oraparse $cur { \
  select empno, to_char(hiredate,'DD-MON-YYYY HH24:MI:SS') \
  from emp where empno=8000 \
}
oraexec $cur
while {[orafetch $cur -datavariable row] == 0} { puts $row }
8000 17-DEC-07
```

Example 6: Use alter session to change the date format.

```
oraparse $cur {alter session set nls_date_format='DD-MON-YYYY HH24:MI:SS'}
oraexec $cur
oraparse $cur { \
  update scott.emp \
  set hiredate='18-DEC-07 08:00:00' \
  where empno = '8000'
}
oraexec $cur
oracommit $lda
oraparse $cur { \
  select empno, hiredate from emp where empno=8000 \
}
oraexec $cur
while {[orafetch $cur -datavariable row] == 0} { puts $row }
8000 {18-DEC-0007 08:00:00}
```

Example 7: Use Oracle to_date function to convert strings to dates.

```
oraparse $cur { \
  update scott.emp \
  set hiredate=to_date('19-DEC-2007 8:15:00', 'DD-MON-YYYY HH24:MI:SS') \
  where empno = '8000'
}
oraexec $cur
oracommit $lda
oraparse $cur { \
  select empno, to_char(hiredate,'DD-MON-YYYY HH24:MI:SS') \
  from emp where empno=8000 \
}
oraexec $cur
while {[orafetch $cur -datavariable row] == 0} { puts $row }
8000 {19-DEC-2007 08:15:00}
```

## PL/SQL stored procedures

Similar to Oratcl’s handling of DML and SELECT statements, Oratcl can also submit PL/SQL statements to the database for execution. These statements must take the form of an ANONYMOUS PL/SQL statement. That is, they must begin with either a DECLARE or a BEGIN and they also must have a trailing END; The trailing semi colon is required. The handling of PL/SQL statements is performed with the same steps as a SELECT. First the statement is parsed with oraparse. Then optional parameters are bound to the statement with orabind. Finally the statement is executed with oraexec. Parameters substituted by the Oracle database are retrieved with a single call to orafetch. A properly formatted PL/SQL procedure invocation would look like this.

```
set plsql {BEGIN my_procedure(); END;}
oraparse $stm $plsql
oraexec $stm
orafetch $stm –datavariable res
```

Since that is such a simple example, let me give one that is more complex. Again we will make use of the EMP schema that Oracle provides. Using the following PL/SQL package we can perform a number of operations on that package from TCL. The package has both a procedure and a function so that using both can be demonstrated.

```
CREATE OR REPLACE PACKAGE oratcl_emp_8 AS
        procedure get_name (p_empno in emp.empno%type, p_ename out emp.ename%type);
        function max_sal return emp.sal%type;
END;
CREATE OR REPLACE PACKAGE BODY oratcl_emp_8 AS
        procedure get_name (p_empno in emp.empno%type, p_ename out emp.ename%type) is
        begin
                select ename into p_ename from emp
                where emp.empno = p_empno;
        end;
        function max_sal return emp.sal%type is
                res     number; 
        begin
                select max(sal) into res from emp;
                return res;
        end max_sal;
END;
```

In the very first example, my_procedure() has no parameters, so a call to orabind is not required. However the oratcl_emp_8 package does have parameters for the procedure and a return value from the function. The PL/SQL stored procedures may use IN, OUT and/or IN OUT parameters.

So first, let’s use the get_name procedure of the oratcl_emp_8 PL/SQL package. It has two parameters, the empno (an IN parameter) and ename (an OUT parameter).

```
#
# example8_1.tcl
#
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
oraparse $cur1 {begin oratcl_emp_8.get_name(:empno, :ename); end;}
orabind $cur1 :empno 8000 :ename {}
oraexec $cur1
while {[orafetch $cur1 -datavariable row] == 0} {
        puts $row
        puts "Name = [lindex $row 1]"
}
oraclose $cur1
oralogoff $lda
[thelfter@dl320 chapter8]$ tclsh example8_1.tcl 
8000 HELFTER
Name = HELFTER
```

As mentioned previously, orafetch with the –datavariable option is used to obtain the parameter values returned by the Oracle database. The parameters are returned as a TCL list, in exactly the same order that they are bound with the orabind command. Thus changing the above example to:

```
#
# example8_2.tcl
#
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
oraparse $cur1 {begin oratcl_emp_8.get_name(:empno, :ename); end;}
orabind $cur1 :ename {} :empno 8000
oraexec $cur1
while {[orafetch $cur1 -datavariable row] == 0} {
        puts $row
        puts "Name = [lindex $row 1]"
}
oraclose $cur1
oralogoff $lda
```

Is still accurate, but changes the return parameter list to something that is very likely to be different from the programmer’s intention.

```
[thelfter@dl320 chapter8]$ tclsh example8_2.tcl 
HELFTER 8000
Name = 8000
```

It is the responsibility of the application programmer, to pull the parameter values back out of the TCL list at the proper list index. Remember that TCL list indexes begin with position 0.

Once a statement handle has been parsed, that handle can be reused multiple times. In the following example, oraparse is invoked only once, but orabind, oraexec, and orafetch may be re-issued with the same or different values for as long as the statement handle is not reparsed or closed.

```
#
# example8_3.tcl
#
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
oraparse $cur1 {begin oratcl_emp_8.get_name(:empno, :ename); end;}
orabind $cur1 :empno 8000 :ename {}
oraexec $cur1
while {[orafetch $cur1 -datavariable row] == 0} {
        puts "Name = [lindex $row 1]"
}
orabind $cur1 :empno 7369 :ename {}
oraexec $cur1
while {[orafetch $cur1 -datavariable row] == 0} {
        puts "Name = [lindex $row 1]"
}
orabind $cur1 :empno 7499 :ename {}
oraexec $cur1
while {[orafetch $cur1 -datavariable row] == 0} {
        puts "Name = [lindex $row 1]"
}
oraclose $cur1
oralogoff $lda
[thelfter@dl320 chapter8]$ tclsh example8_3.tcl 
Name = HELFTER
Name = SMITH
Name = ALLEN:
```

‘

For PL/SQL functions, the code is much the same. In fact, only the PL/SQL statement itself takes a slightly different form to take into account the return value.

```
#
# example8_4.tcl
#
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
oraparse $cur1 {begin :sal := oratcl_emp_8.max_sal(); end;}
orabind $cur1 :sal {}
oraexec $cur1
while {[orafetch $cur1 -datavariable row] == 0} {
        puts $row
        puts "sal = [lindex $row 0]"
}
oraclose $cur1
oralogoff $lda
[thelfter@dl320 chapter8]$ tclsh example8_4.tcl
5000
sal = 5000
```

## PL/SQL REF CURSOR variables

A REF CURSOSR is a data type in the PL/SQL language. It is a representation of a result set., as opposed to a static value. In Oratcl, a REF CURSOR variable may be bound to a statement handle and the orafetch command can be used to obtain the results. Sounds complicated, but it is really quite easy. Let’s start with an example.

First we need a little PL/SQL package (I prefer packages, but a procedure or function would work as well).

```
CREATE OR REPLACE PACKAGE oratcl_emp_9 AS
        TYPE CurType IS REF CURSOR RETURN emp%ROWTYPE;
        PROCEDURE select_emp (ref_cur OUT CurType);
END;
CREATE OR REPLACE PACKAGE BODY oratcl_emp_9 AS
        PROCEDURE select_emp (ref_cur OUT CurType) IS
        BEGIN
                OPEN ref_cur FOR SELECT * FROM emp;
        END select_emp;
END;
```

And a sample Oratcl script to use the package.

```
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
set cur2 [oraopen $lda]
oraparse $cur1 {begin oratcl_emp_9.select_emp(:res); end;}
orabind $cur1 :res $cur2
oraexec $cur1
while {[orafetch $cur2 -datavariable row] == 0} {
        puts $row
}
oraclose $cur1
oraclose $cur2
oralogoff $lda
```

Note that two statement handles are required to make use of REF CURSOR variables. One for Oratcl to parse and execute the PL/SQL command, and another for Oratcl to fetch the REF CURSOR result sets. For this to work, the 2nd statement handle has to be bound to the pl/sql parameter with orabind. Both statement handles may be re-used for other operations.

```
[thelfter@dl320 chapter9]$ tclsh example9_1.tcl 
8000 HELFTER VP 7439 19-DEC-07 5000 0 10
7369 SMITH CLERK 7902 17-DEC-80 800 0 20
7499 ALLEN SALESMAN 7698 20-FEB-81 1600 300 30
7521 WARD SALESMAN 7698 22-FEB-81 1250 500 30
7566 JONES MANAGER 7839 02-APR-81 2975 0 20
7654 MARTIN SALESMAN 7698 28-SEP-81 1250 1400 30
7698 BLAKE MANAGER 7839 01-MAY-81 2850 0 30
7782 CLARK MANAGER 7839 09-JUN-81 2450 0 10
7788 SCOTT ANALYST 7566 19-APR-87 3000 0 20
7839 KING PRESIDENT 0 17-NOV-81 5000 0 10
7844 TURNER SALESMAN 7698 08-SEP-81 1500 0 30
7876 ADAMS CLERK 7788 23-MAY-87 1100 0 20
7900 JAMES CLERK 7698 03-DEC-81 950 0 30
7902 FORD ANALYST 7566 03-DEC-81 3000 0 20
7934 MILLER CLERK 7782 23-JAN-82 1300 0 10
```

Utilizing REF CURSOR PL/SQL variables, it is possible for the code developer to place all of the DML and select statements used in an application in one or more PL/SQL packages. This method keeps control of the data and return values at the database level and allows the end user application to remain highly generic.

Using the oracols command on the REF CURSOR result after execution, it is possible to obtain the name, type and precision of each of the columns in the result set.

```
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
set cur2 [oraopen $lda]
oraparse $cur1 {begin oratcl_emp_9.select_emp(:res); end;}
orabind $cur1 :res $cur2
oraexec $cur1
foreach col [oracols $cur2 all] {
        puts $col
}
oraclose $cur1
oraclose $cur2
oralogoff $lda
```

You will find out in the next chapter that oracols returns a list of lists. One element of the list represents each column, and that element contains the column name, size, type, precision, scale and nullok (if the column is defined as not null, then nullok is 0 otherwise it is 1).

```
[thelfter@dl320 chapter9]$ tclsh example9_2.tcl 
EMPNO 22 NUMBER 4 0 0
ENAME 10 VARCHAR2 {} {} 1
JOB 9 VARCHAR2 {} {} 1
MGR 22 NUMBER 4 0 1
HIREDATE 7 DATE {} {} 1
SAL 22 NUMBER 7 2 1
COMM 22 NUMBER 7 2 1
DEPTNO 22 NUMBER 2 0 1 
```

## Oracle Error Handling and Introspection

Oratcl provides several commands that allow you to obtaining meta-data information from the Oracle database. These commands include the ability to display error information, desc tables, views and synonyms, describe column data for currently executing SQL and to obtain a list of logon handles and statement handles. First among these is error handling

### oramsg

```
oramsg  statement-handle ?option?
```

The oramsg command is used to obtain status and error information from the Oracle database.

```
oramsg  statement-handle rows
```

The first and most common use case for the oramsg command is to obtain the row count during a fetch operation. From a programmer’s perspective, it can be very important to know what the current row number is. The rows option will return the number of rows affected by an INSERT, UPDATE, or DELETE statement as well.

```
#
# example10_1.tcl
#
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
oraparse $cur1 {select ename from emp}
oraexec $cur1
while {[orafetch $cur1 -datavariable ename] == 0} {
        puts "row( [oramsg $cur1 rows] ) = $ename"
}
oraclose $cur1
oralogoff $lda
[thelfter@dl320 chapter10]$ tclsh8.6 example10_1.tcl 
row( 1 ) = HELFTER
row( 2 ) = SMITH
row( 3 ) = ALLEN
row( 4 ) = WARD
row( 5 ) = JONES
row( 6 ) = MARTIN
row( 7 ) = BLAKE
row( 8 ) = CLARK
row( 9 ) = SCOTT
row( 10 ) = KING
row( 11 ) = TURNER
row( 12 ) = ADAMS
row( 13 ) = JAMES
row( 14 ) = FORD
row( 15 ) = MILLER
```

In the earlier versions of Oratcl, (version 2.X and 3.X), the row number result was stored in an oramsg global hash (array). This was changed in Oratcl 4.X to a command based on a statement handle so that Oratcl could function in conjunction with the thread package to create multithreaded applications.

```
oramsg  statement-handle sqltype
```

The next use for the oramsg command, is to provide the type of SQL statement being executed. Oracle’s OCI library classifies each SQL statement type with a type code. The sqltype parameter causes oramsg to return the code set by the last SQL or PL/SQL to be parsed with oraparse. Valid values are:

```
1
SELECT
corresponds to OCI_STMT_SELECT
2
UPDATE
corresponds to OCI_STMT_UPDATE
3
DELETE
corresponds to OCI_STMT_DELETE
4
INSERT
corresponds to OCI_STMT_INSERT
5
CREATE
corresponds to OCI_STMT_CREATE
6
DROP
corresponds to OCI_STMT_DROP
7
ALTER
corresponds to OCI_STMT_ALTER
8
BEGIN
corresponds to OCI_STMT_BEGIN
9
DECLARE
corresponds to OCI_STMT_DECLARE
16
MERGE
corresponds to OCI_STMT_MERGE
```

Here is an example program, demonstrating the use of the sqltype parameter.

```
#
# example10_2.tcl
#
package require Oratcl
proc get_sqltype {sqltype} {
        switch $sqltype {
                1 { return SELECT }
                2 { return UPDATE }
                3 { return DELETE }
                4 { return INSERT }
                5 { return CREATE }
                6 { return DROP }
                7 { return ALTER }
                8 { return BEGIN }
                9 { return DECLARE }
                16 { return MERGE }
        }
}
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
set sql {select ename from emp}
oraparse $cur1 $sql
set sqltype [oramsg $cur1 sqltype]
puts "$sqltype [get_sqltype $sqltype] is \"$sql\""
set sql  {drop table emp}
oraparse $cur1 $sql
set sqltype [oramsg $cur1 sqltype]
puts "$sqltype [get_sqltype $sqltype] is \"$sql\""
oraclose $cur1
oralogoff $lda
[thelfter@dl320 chapter10]$ tclsh8.6 example10_2.tcl 
1 SELECT is "select ename from emp"
6 DROP is "drop table emp
oramsg  statement-handle rc
oramsg  statement-handle error
oramsg  statement-handle peo
```

There are three parameters to the oramsg command that are designed to be used in combination. These are rc, error, and peo. The rc parameter, or return code, causes oramsg to return the rc value from the last executed command. The rc value comes from the Oracle database. The error, or error string, returns the corresponding full error text from the database. And the peo, or parse error offset, returns the position in the error string where the error occurs.

```
#
# example10_3.tcl
#
package require Oratcl
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
set sql {select a,b,c from emp}
catch {oraparse $cur1 $sql}
puts "rc = [oramsg $cur1 rc]"
puts "error = [oramsg $cur1 error]"
puts "peo = [oramsg $cur1 peo]"
puts {}
puts $sql
puts [string repeat { } [oramsg $cur1 peo]]^
oraclose $cur1
oralogoff $lda
[thelfter@dl320 chapter10]$ tclsh8.6 example10_3.tcl 
rc = 904
error = ORA-00904: "C": invalid identifier
peo = 11
select a,b,c from emp
           ^
```

There are many values that Oracle may return as a return code that do not have an error text associated with them. That is because these are return codes that are not errors, but status codes. Some examples are:

```
0
Function completed normally
```

144 Fetch results exhausted. End of data in orafetch command

1406 Fetched column was truncated.

-3123 Asynchronous command still processing

I will cover the use of the asynchronous return code more completely in a chapter devoted to that topic.

```
oramsg  statement-handle ocicode
```

The oramsg parameter ocicode, is used to obtain the OCI_ATTR_SQLFNCODE attribute from a statement handle after it is executed. Before the statement handle is executed with oraexec, this value has no meaning. I’ve never actually used this function for anything. I’m not even sure why I implemented it. Time to check the Oracle OCI documentation for it’s real purpose. Oh yeah, it is an even more fine grained description of the SQL statement. A careful review of the code shows that this functionality is completely broken. This is now fixed in version 4.5 and back ported in CVS to version 4.4

There are almost 200 possible return values for this attribute. I recommend the Oracle documentation for a complete list:

http://download.oracle.com/docs/cd/B19306_01/appdev.102/b14250/ociaahan.htm#sthref6013

```
#
# example10_4.tcl
#
package require Oratcl
proc get_sqlfncode {fncode} {
        switch $fncode {
                4 { return SELECT }
                9 { return DELETE }
                52 { return {ALTER SESSION} }
        }
}
set lda [oralogon scott/tiger]
set cur1 [oraopen $lda]
set sql {select ename from emp}
oraparse $cur1 $sql
oraexec $cur1
set ocicode [oramsg $cur1 ocicode]
puts "$ocicode [get_sqlfncode $ocicode] is \"$sql\""
set sql  {alter session set NLS_DATE_FORMAT='YYYY-MON-DD HH24:MI:SS'}
oraparse $cur1 $sql
oraexec $cur1
set ocicode [oramsg $cur1 ocicode]
puts "$ocicode [get_sqlfncode $ocicode] is \"$sql\""
set sql  {delete from emp where empno=9999}
oraparse $cur1 $sql
oraexec $cur1
set ocicode [oramsg $cur1 ocicode]
puts "$ocicode [get_sqlfncode $ocicode] is \"$sql\""
oraclose $cur1
oralogoff $lda
[thelfter@dl320 chapter10]$ tclsh8.6 example10_4.tcl 
4 SELECT is "select ename from emp"
52 ALTER SESSION is "alter session set NLS_DATE_FORMAT='YYYY-MON-DD 
HH24:MI:SS'"
9 DELETE is "delete from emp where empno=9999"
oramsg  statement-handle arraydml
```

A recent addition to Oratcl in version 4.5 is the ability to perform bulk inserts and updates. This feature called arrraydml has an associated oramsg parameter to assist with the status and error handling of arraydml commands.

```
oramsg  statement-handle all
```

Invoking oramsg with the all parameter has oramsg return all values as a list of values in the following order: rc, error, rows, peo, ocicode, sqltype, arraydml. With this feature, a programmer can call oramsg once and use lindex to pull out the particular values of interest. This can be more efficient than invoking oramsg multiple times (see example10_3.tcl). The time saving is marginal in either case.

Oramsg raises a TCL error if the statement-handle is invalid.

Each option returns the plain value, and all returns a flat list of the seven values. Oratcl 5.0 and earlier wrapped every oramsg result in an extra one-element list, so an error message containing spaces came back in braces (for example {ORA-00904: "C": invalid identifier}) and all returned a list that contained the list of values. Scripts that unwrapped the result with lindex (for example lindex [oramsg $cur1 error] 0) need that call removed. Numeric values such as rc and rows are unchanged.

```
[thelfter@dl320 chapter10]$ tclsh8.6
% package require Oratcl
% oramsg oratc0.0 rc
oramsg: handle oratc0.0 not valid
```

### oradesc

```
oradesc logon-handle table-name ?--format table?
```

Describes the columns of table-name. Returns a list containing lists in the format {name size type precision scale nullok} for each column of the table. Oradesc will also describe the columns of a table refer enced by a private or public synonym when given the name of a synonym as the table-name argument. Oradesc will describe an object in the connecting schema before describing a public synonym when the names are the same.

By default, oradesc returns a Tcl list of lists. Each column in the table makes up a list element with six members.

- name Column name

- size Column size

- type Column type

- precision Column precision

- scaleColumn

- nullok Column NULL allowed (1 if NULL allowed, 0 if not allowed)

For example, lets compare Sql*Plus with Oratcl on the SCOTT.DEPT table. Sql*Plus would desc the table as follows.

```
SQL> desc dept
 Name                                      Null?    Type
 ----------------------------------------- -------- -------------------------
 DEPTNO                                    NOT NULL NUMBER(2)
 DNAME                                              VARCHAR2(14)
 LOC                                                VARCHAR2(13)
```

Oratcl describes the table in a more programmatic way.

```
%set lh [oralogon scott/tiger]
oratcll0
%oradesc $lh dept
{DEPTNO 22 NUMBER 2 0 0} {DNAME 14 VARCHAR2 0 0 1} {LOC 13 VARCHAR2 0 0 1}
```

For a tabular description, `--format table` returns a formatted string with
column names, nullability and types. `-format table` is also accepted. It does
not print the string; use `puts` to display it. Unsupported formats are errors.

```tcl
puts [oradesc $lh dept --format table]
```

### oraldalist

```
oraldalist
```

Return a list of all opened logon-handles.

```
orastmlist logon-handle
```

Return a list of all opened statement-handles associated with the logon-handle.

```
orainfo option ?args?
```

Retrieves information about oratcl. The option may be one of "version", "server", or "logonhandle".

"orainfo version" returns the current oratcl version.

"orainfo server" requires a valid logon-handle previously opened with oralogon as an argument and returns the oracle server information.

"orainfo status" requires a valid logon-handle previously opened with oralogon as an argument and returns the oracle server connection status (1 connected, 0 not connected).

"orainfo logonhandle" requires a statement-handle previously opened with oraopen and returns the login- handle that the statement handle was opened under.

EXAMPLES

puts [orainfo version]

set lda [oralogon username/password@db]

puts [orainfo server $lda]

set sth [oraopen $lda]

set mylda [orainfo loginhandle $sth]

### oracols

```
oracols statement-handle ?option?
```

Return the names of the columns from the last orasql, orafetch, or oraplexec command as a Tcl list. The oracols may be used after oraplexec, in which case the bound variable names are returned. The option parameter can be used to alter the result as follows:

- all returns all values as a list of lists in the format {{name size type precision scale nullok} {...}}

- name returns a list of column names. This is the default.

- size returns a list of column sizes.

- type returns a list of column types.

- precision returns a list of column precisions.

- scale returns a list of column scales.

- nullok returns a list of column "NULLOK" values. "NULLOK" will be 1 if the column may be NULL, or 0 otherwise.

The oracols command raises a Tcl error if the statement-handle specified is not open. The oracols command raises a Tcl error if the option is not valid.

## Oracle LONG and LONG RAW types

The maximum amount of LONG or LONG RAW data returned by orafetch is ultimately dependent on Oratcl's ability to malloc() maxlong bytes of memory for each LONG/LONG RAW column retrieved. configuring maxlong to too high a value may cause core dumps or memory shortages.

```
oralong sub-command handle ?options ...?
```

Perform operations on Oracle LONG column-types.

Handle must be either a valid statement–handle previously opened with oraopen or a LONG handle created with the alloc sub-command. Both LONG and LONG RAW columns are supported by the oralong command.

The following sub-commands are available:

```
oralong alloc statement-handle -table $table -column $column -rowid $rowid
```

Create and return a LONG handle that refers to the LONG specified by ($table, $column, $rowid). statement-handle must be a statement handle previously created with oraopen and will be used implicitly by the other oralong sub-commands that operate on this LONG.

```
oralong free LONG-handle
```

Destroy the LONG handle and free any resources associated with it.

```
oralong read LONG-handle -datavar varname
```

Read the LONG specified by LONG-handle into the variable identified by varname.

```
oralong write LONG-handle -datavar varname
```

Write the data in the variable identified by varname into the LONG specified by LONG-handle.

LONG Example

```
# Assume that $sth is a valid statement-handle
# opened earlier with logon handle $lda
set chr_data [string repeat 0123456789---------- 10000]
# Find the ROWID for the LONG handle
oraparse $sth {select rowid from oratcl_long \
where field = 'value'}
oraexec $sth
orafetch $sth -datavariable rowid
set longid [oralong alloc $sth -table oratcl_long \
-column mp3 -rowid $rowid]
oralong write $longid -datavar chr_data
oracommit $lda
oralong read $longid -datavar out_data
oralong free $longid
if {[string equal $chr_data $out_data]} {
puts "write/read results are equal"
}
```

## Operations with BLOB and CLOB data types.

### oralob

Perform operations on Oracle Long Objects (LOBs).

```
oralob sub-command handle ?options …?
```

Handle must be either a valid statement-handle previously opened with oraopen or a LOB handle created with the alloc sub-command. Both Binary Long Object (BLOB) and Character Long Object (CLOB) columns are supported by the oralob command.

The following sub-commands are available:

```
oralob alloc statement-handle -table $table -column $column -rowid $rowid
```

Create and return a LOB handle that refers to the LOB specified by ($table, $column, $rowid). statement- handle must be a statement-handle previously created with oraopen and will be used implicitly by the other oralob sub-commands that operate on this LOB.

```
oralob free LOB-handle
```

Destroy the LOB handle and free any resources associated with it.

```
oralob read LOB-handle -datavar varname
```

Read the LOB specified by LOB-handle into the variable identified by varname.

```
oralob substr LOB-handle -start $start -stop $stop -datavar
```

Reads character from the LOB specified by LOB-handle, beginning at $startpos and ending at $stoppos, into varname. $startpos and $stoppos both default to 0.

```
oralob write LOB-handle -datavar varname
```

Write the data in the variable identified by varname into the LOB specified by LOB-handle.

```
 oralob writeappend LOB-handle -datavar varname
```

Append the data in the variable identified by varname to the end of the LOB specified by LOB-handle.

```
oralob append LOB-handle1 LOB-handle2
```

Appends the contents of the LOB specified by LOB-handle2 to the LOB specified by LOB-handle1. Both LOBs must be of the same type (Binary or Character).

```
oralob erase LOB-handle -start $start -stop $stop
```

Overwrites the data in the LOB specified by LOB-handle from $start to $stop with NULL characters. $start and $stop both default to 0.

```
oralob trim LOB-handle -length $length
```

Trims the LOB specified by LOB-handle to $length characters or bytes.

```
oralob length LOB-handle
```

Returns the length (in characters or bytes) of the LOB specified by the LOB-handle.

```
oralob instr LOB-handle -pattern $pattern -start $start -nth $nth
```

Returns the position in the LOB specified by LOB-handle at which the $nth occurrence of the pattern $pattern appears. The search is started at $start. $start defaults to 0 and $nth defaults to 1.

```
oralob compare LOB-handle1 LOB-handle2 -start1 $start1 -start2 $start2 -length $length
```

Compares the two LOBs specified by LOB-handle1 and LOB-handle2. The comparison is begun at the position indicated by $start1 (in LOB 1) and $start2 (LOB 2) and continues for $length positions. A return value of 0 indicates that the two LOBs are identical through the positions specified. A non-zero return value indicates that the two LOBs differ.

The oralob commands are a collection of TCL and anonymous PL/SQL wrappers for the Oracle dbms_lob PL/SQL package and therefore require the rowid (as well as the table name and column name) of the LOB in order to operate. The rowid of a row may be determined easily, as shown in the example below.

LOB Example

```
# Assume that $sth is a valid statement-handle
# opened earlier
oraparse $sth "select rowid from my_table where my_key = 'keyvalue'"
oraexec $sth
orafetch $sth -datavariable rowid
set data "abcdeabcdeabcde"
set lobid [oralob alloc $sth -table "my_table" \
-column "clob_col" -rowid $rowid]
oralob write $lobid -datavar data
set l [oralob length $lobid]
# $l == 15
set data ""
oralob read $lobid -datavar data
# $data contains "abcdeabcdeabcde"
set i [oralob instr $lobid -pattern "eab" -start 3 -nth 2]
# $i == 9 -- TCL-like indexing, not Oracle indexing
```

NOTE: The PL/SQL DBMS_LOB package used by the oralob command requires BLOB and CLOB fields to be initialized before they may be operated upon. You may automatically initialize a LOB field by using EMPTY_BLOB() or EMPTY_CLOB() in the DEFAULT clause of a table definition or initialize before use by inserting an EMPTY_BLOB() or EMPTY_CLOB().

Table Definition Example:

```
create table test_lob_1 (
lob_key
varchar2(10)
primary key,
lob_clob
clob
default empty_clob(),
lob_blob
blob
default empty_blob()
)
        Initialize Before Use Example:
          # Assume the following table definition:
          # create table test_lob_2 (
          #   lob_key   varchar2(10),
          #   lob_clob  clob,
          #   lob_blob  blob
          # )
set sql { \
insert into test_lob_2 \
(lob_key, lob_clob, lob_blob) \
values (:lob_key, empty_clob(), empty_blob() )\
}
orasql $sth $sql -parseonly
# Create a new row in test_lob_2 with lob_clob
# and lob_blob properly initialized.
orabindexec $sth :lob_key "AAAAAAAAAA"
```

## Historic Shortcut Commands

As it was in the beginning. When I started using Oratcl in the mid 90’s There were fewer commands and a lot less options available. Oratcl had once command for SQL and another for PL/Sql. The ability to parse SQL and then use bind variables to execute a statement multiple times was not yet added to the package. I’m having a hard time remembering exactly what version the –parseonly option was added to orasql and an orabindexec command was added. Somewhere in the 2.6 to 2.7 time window.

Of course when Oracle introduced the completely revamped Oracle Call Interface, it was time to implement Oratcl commands a little differently. But backwards compatibility was always in my mind while introducing new features. In fact, the removal of the oramsg array and the changes to orafetch are truly the only non- backwards compatible operations introduced up through Oratcl 4.5. These topics will be covered more completely in the chapter on migrations.

The following commands are kept in the library to be backwards compatible. They are still usable, but have been implemented at the ‘C’ level as calls to the Oratcl primitive functions oraparse, orabind and oraexec.

### orasql

```
orasql statement-handle sql-statement ?-parseonly? ?-commit?
```

Execute the SQL statement sql-statement on the Oracle server. Statement-handle must be a valid handle previously opened with oraopen. Orasql will return the numeric return code "0" on successful execution of the sql-statement.

The optional -parseonly argument causes orasql to parse but not execute the SQL statement. The SQL statement may contain bind variables that begin with a colon (':'). The statement may then be executed with the orabindexec command, allowing bind variables to be substituted with values. Bind variables should only be used for SQL statements select, insert, update, or delete.

The optional -commit argument specifies the that SQL will be committed upon successful execution.

Orasql raises a Tcl error if the statement-handle specified is not open, or if the SQL statement is syntactically incorrect.

Table inserts made with orasql should follow conversion rules in the Oracle SQL Reference manual.

### orabindexec

```
orabindexec statement-handle ?-commit? ?:varname value ...?
```

The 5.0.2 deprecation and planned 5.1 removal have been reversed; orabindexec remains supported. It is equivalent to orabind followed by oraexec: `orabindexec $sth :a 1 :b 2` is `orabind $sth :a 1 :b 2` and then `oraexec $sth`, and `-commit` is passed to `oraexec`.

Execute a previously parsed SQL statement, optionally binding values to SQL variables. Statement-handle must be a valid handle previously opened with oraopen. An SQL statement must have previously been parsed by executing oraparse or orasql with the -parseonly option. Orabindexec may be repeatedly executed after a statement is parsed with bind variables substituted on each execution. Orabindexec does not re-parse SQL statements before execution.

The optional -commit argument specifies the that SQL will commit upon successful execution.

Optional :varname value pairs allow substitutions on SQL bind variables before execution. As many :varname value pairs should be specified as there are defined in the previously parsed SQL statement. Varnames must be prefixed by a colon ":".

Orabindexec will return "0" when the SQL is executed successfully; "1003" if a previous SQL has not been parsed with orasql; "1008" if not all SQL bind variables have been specified. Refer to Oracle error numbers and messages for other possible values.

### oraplexec

```
oraplexec statement-handle pl-block ?:varname value ...?
```

Execute an anonymous PL block, optionally binding values to PL/SQL variables. Statement-handle must be a valid handle previously opened with oraopen. Pl-block may either be a complete PL/SQL procedure or a call to a stored procedure coded as an anonymous PL/SQL block. Optional :varname value pairs may follow the pl- block. Varnames must be prefixed by a colon ":", and match the subsitution bind names used in the procedure. Any :varname that is not matched with a value is ignored. If a :varname is used for output, the value should be coded as a null list, {}.

Ref-cursor variables may be returned from a PL/SQL block by specifying an open statement-handle as the bind value for a :varname bind variable. The handle must have previously been opened by oraopen using the same logon-handle as the cursor used to execute the oraplexec command. After oraplexec completes, the handle may be used to fetch result rows by using orafetch; column information is available by using oracols.

Oraplexec will return "0" when executed successfully. Use the command orafetch to retrieve the bind results.

Oraplexec raises a Tcl error if the cursor handle specified is not open, or if the PL/SQL block is in error.

## Slave Interpreters

Oratcl may be used in a Tcl slave interpreter. However, logon-handles and statement-handles are only accessible from the interpreter in which they are created. The test suite provides examples of slave interpreter interaction. A common use for this type of configuration is in graphical applications built with Tk. One does not want the UI to stop responding during database layer interactions, so running the DB layer in a slave interpreter is one way of creating GUI tools that remain responsive to their users.

```
interp create s
s eval set env(ORACLE_HOME) $env(ORACLE_HOME)
load {} Oratcl s
set s_ora_lda [s eval {oralogon scott/tiger@orcl11g}]
set s_ora_cur [s eval “oraopen $s_ora_lda”]
s eval “oraclose $s_ora_cur”
s eval “oralogoff $s_ora_lda”
interp delete s
```

## Array DML

Beginning with the Oratcl 4.5 version of the package, it is now possible to bulk load data into the target database. Thanks to a very useful patch submitted by Jeremy Collins (an Oratcl user) about four years ago that I left molding in my inbox for way too long, we can now pass lists of values to Oracle insert/update DML statements. Array DML is a bit of a misnomer, because we actually use Tcl lists not arrays, but the name sticks because of its Oracle Call Interface connotations. In the OCI documentation, this feature is referred to as the ‘OCI Array Interface’

I’ll delve into the actual syntax for this operation in a moment. But first I would say that this new feature could be hugely important for those of you that use Oratcl to load data. In my testing with 1000 row inserts, I’ve found that the array dml feature can insert those rows in about 5% of the time as a traditional loop {orabind … ; oraexec …;} would take.

The syntax is not hard, but it essential to start with balanced Tcl lists. I.E. a list for every column in the insert of equal length. Oratcl will check and raise an error if passed lists of unequal length. It will also raise an error if arraydml is attempted on any statement that is not an INSERT or UPDATE statement.

```
#!/opt/tcl8.6/bin/tclsh8.6
# chapter 14
# arrayins.tcl
package require Oratcl
set lda [oralogon tmh/tmh2]
set stm [oraopen $lda]
puts [time {
set sql { \
        insert into arraydml (v_number, v_char, v_varchar2) \
        values \
        (:vn, :vc, :v2) \
}
oraparse $stm $sql
set vnl [list 10 11 12 13 14 15 16 17 18 19]
set vcl [list aa bb cc dd ee ff gg hh ii jj]
set v2l [list AA BB CC DD EE FF GG HH II JJ]
orabind $stm -arraydml :vn $vnl :vc $vcl :v2 $v2l
oraexec $stm
oracommit $lda
}]
oraclose $stm
oralogoff $lda
exit
```

The above code sample inserts 10 rows of data with a single set of calls to orabind and oraexec. This results in fewer network round trips to the database server and a great increase in performance.

```
SQL> select * from arraydml;
  V_NUMBER V_DATE    V_ V_VARCHAR2
---------- --------- -- --------------------
        10           aa AA
        11           bb BB
        12           cc CC
        13           dd DD
        14           ee EE
        15           ff FF
        16           gg GG
        17           hh HH
        18           ii II
        19           jj JJ
10 rows selected.
```

Similarly, one can update rows with the same commands:

```
#!/opt/tcl8.6/bin/tclsh8.6
package require Oratcl
set lda [oralogon tmh/tmh2]
set stm [oraopen $lda]
puts [time {
set sql { \
        insert into arraydml (v_number, v_char, v_varchar2) \
        values \
        (:vn, :vc, :v2) \
}
oraparse $stm $sql
set vnl [list 10 11 12 13 14 15 16 17 18 19]
set vcl [list aa bb cc dd ee ff gg hh ii jj]
set v2l [list AA BB CC DD EE FF GG HH II JJ]
orabind $stm -arraydml :vn $vnl :vc $vcl :v2 $v2l
oraexec $stm
oracommit $lda
}]
oraclose $stm
oralogoff $lda
exit
```

This script will update the 10 rows created in the first sample program.

```
SQL> /
  V_NUMBER V_DATE    V_ V_VARCHAR2
---------- --------- -- --------------------
        20           aa ZZ
        21           bb ZZ
        22           cc ZZ
        23           dd ZZ
        24           ee ZZ
        25           ff ZZ
        26           gg ZZ
        27           hh ZZ
        28           ii ZZ
        29           jj ZZ
10 rows selected.
```

This works because of the use of the OCIBindDynamic API. and the iters parameter. An important note from Oracle is that ROW TRIGGERS are fired as each row is manipulated.

insert 10 rows update 10 rows insert 100000 rows update 10000 rows

arra y

5769 microseconds

7056 microseconds

560806 microseconds 6202343 microseconds

loop 7100 microseconds

8832 microseconds

25526825 microseconds

275875794 microseconds

Also, I should check and see what happens if an attempt to use an existing statement handle and parsed sql more than once (reuse) by calling orabind and oraxec multiple times on the same parsed statement handle.

## Multithreading

The Oratcl 4.* package may be used in combination with the Tcl thread extension to create multithreaded Tcl applications. It was for this reason that the few backwards incompatibilities with Oratcl 3 had to be introduced. One cannot have global result variables with multiple threads. The best known (to me) application created with Tcl, Oratcl and Thread, is hammer ora. http://hammerora.sourceforge.net. This application is used by many to benchmark Oracle databases.

Steve Shaw, author of hammerora writes the following :

“I know I have said this before, but Oratcl really is remarkable in that when I looked for the best language to write a load test tool the main requirements were a scripted Oracle interface (thread safe) with a multi-threaded capability and only TCL and Oratcl met this requirement and as far as I know still do. Another thing that is impressive is the level of efficiency and scalability in a multithreaded environment, I run tests in a lab environment when I can and I have 2 Itanium servers as load generators and I have compared the database workload between running 1 and 2 load generators. So far without thinktime i have tested up to 48 threads running as fast as possible and the database server always maxes out before the load generator. This is in comparison to a presentation I saw at Oracle Openworld this year on performance where the presenter advised against more than 10-15 threads in a java VM for testing.”

### Threading rules

Oratcl is thread safe under Tcl 9, which is always built with threads. The rules are:

- Use one Oratcl interpreter per thread. Each thread loads the package itself (`package require Oratcl`), and many threads may do so at the same time: the Oracle client library is loaded once per process.
- Logon handles and statement handles belong to the interpreter that created them. They cannot be passed to another thread (or to a slave interpreter); each thread opens its own connections.
- Oratcl creates every Oracle environment with `OCI_THREADED`, so separate threads may use separate connections at the same time.
- The Oracle client's settings are process wide (see `oraclient`): `NLS_LANG` is read once, at the first logon of the process, and `suppresserrorurl` applies to every connection.
- A small Oracle database may refuse a burst of simultaneous logons with `ORA-12516` or a related listener error. That comes from the database listener, not from Oratcl; retry the logon after a short pause.

Before we get into the coding aspects, let’s make sure our environment is configured properly for threads. I seriously recommend compiling this all from source code, especially if you are not sure of your runtime environment.

## Asynchronous Transaction Processing

When a command returns -3123, only its identical retry, `oramsg`, `orastmlist`, or `orabreak` may use that connection until it completes. Conflicting operations also cannot run from a variable trace while an async fetch assigns its output. They raise `{ORATCL ASYNC_BUSY}`; changing a retry's arguments or switching to a different command for the same pending step raises `{ORATCL ASYNC_RETRY}`. Other connections remain independent. Cancellation, metadata operations such as `orainfo server`, `orainfo release` and `oradesc`, LOB and LONG helpers, and logoff may wait synchronously; they do not have a Tcl polling contract or a built-in timeout.

```
   set lda [oralogon scott/tiger -async]
   set sth [oraopen $lda]
   set sql {select empno, ename from emp where job = :job}
   #parse phase
   while {[oraparse $sth $sql] == $::oratcl::codes(OCI_STILL_EXECUTING)} {
     ...
     process other events
     ...
   }
   #bind phase
   orabind $sth :job ANALYST
   #execution phase
   while {[oraexec $sth] == $::oratcl::codes(OCI_STILL_EXECUTING)} {
     ...
     process other events
     ...
   }
   #fetch one row
   while {[orafetch $sth -datavar row] == $::oratcl::codes(OCI_STILL_EXECUTING)} {
     ...
     process other events
     ...
   }
   #while row found, process and fetch another row
   while {[oramsg $sth rc] == 0} {
     puts "row [oramsg $sth rows] == $row"
     while {[orafetch $sth -datavar row] == $::oratcl::codes(OCI_STILL_EXECUTING)} {
        ...
        process other events
        ...
     }
   }
```

## Linking Oratcl to ‘C’ programs

It’s a fairly common question, Can Oratcl be used directly from ‘C’ programs. The answer is yes, this can be done quite easily. I’ve found the combination of Oratcl and ‘C’ is most useful in programs that require the fine grain control that ‘C’ can provide, and the flexibility of a ‘script’ for the database interaction. There would not be much point in creating an exclusively ‘C’ Oratcl program, one might as well use OCI and avoid the Tcl/Oratcl overhead at that point. But for adding a DB interface to ‘C’ this works quite well. Here I will present a little sample. This quick program will create an initialize a Tcl Interpreter, initialize the Oratcl library and execute the specified Oratcl script file.

Because the test environment was linux, it was also necessary to set the LD_LIBRARY_PATH env. variable. I’ve Tcl 8.5 installed in /opt/tcl8.5 and Oratcl 4.5 installed in /opt/tcl8.5/lib/Oratcl4.5. Additionally, the ORACLE_HOME and perhaps the ORACLE_SID environment variables will also be required.

```
# > export LD_LIBRARY_PATH=/opt/tcl8.5/lib:/opt/tcl8.5/lib/Oratcl4.5:$ORACLE_HOME/lib
```

This example contains three files, a sample Makefile, a short main.c and a script file test.tcl. When compiled, the main.c is converted into a binary ‘test’. This binary will create a Tcl interpreter and execute the test.tcl script file, which will, in turn, fetch the instance name from the database and print it.

### Makefile

```
PROGRAM=
test
OBJS=
main.o
CC=
gcc
CCOPTIONS=
-O2 -Wall
LDOPTIONS=
-L$(TOPDIR)/lib -L/opt/tcl8.5/lib -L/opt/tcl8.5/lib/Oratcl4.5
INCLUDES=
-I/opt/tcl8.5/include
LIBS=
-lOratcl4.5 -ltcl8.5
CFLAGS=
$(CCOPTIONS) $(BDOPTIONS) $(OPTIONS) $(INCLUDES)
LDFLAGS=
$(LDOPTIONS)
all:
$(PROGRAM) $(PROGTCL)
$(PROGRAM):
$(OBJS) 
$(CC) $(CFLAGS) $(LDFLAGS) -o $(PROGRAM) $(OBJS) $(LIBS)
```

### main.c

```
#include <tcl.h>
int
main(argc, argv)
int
argc;
char
**argv;
{
char
      *fn="main";
Tcl_Interp
*interp;
int          i;
Tcl_FindExecutable(argv[0]);
      if ((interp = Tcl_CreateInterp()) == NULL) {
                return NULL
      }
      if (Tcl_Init(interp) != TCL_OK) {
                fprintf(stderr,
                       "%s(): Tcl_Init: %s",
                       fn,
                       Tcl_GetStringResult(interp));
                return NULL;
      }
      if (Oratcl_Init(interp) != TCL_OK) {
                fprintf(stderr,
                       "%s(): Oratcl_Init: %s",
                       fn,
                       Tcl_GetStringResult(interp));
                return NULL;
      }
i = Tcl_EvalFile(interp, "test.tcl");
if (i != TCL_OK) {
                fprintf(stderr,
                       "%s(): Tcl_EvalFile: %s",
                       fn,
                       Tcl_GetStringResult(interp));
                return NULL;
}
return (0);
}
```

### test.tcl

```
set lda [oralogon scott/tiger@orcl11g]
puts "logon-handle = $lda"
set cur [oraopen $lda]
puts "statement-handle = $cur"
oraparse $cur {select instance_name from v$instance}
oraexec $cur
while {[orafetch $cur -datavariable instance] == 0} {
puts "instance = $instance"
}
oraclose $cur
oralogoff $lda
```

Scripts of any complexity can be added to ‘C’ programs in this way.

### Case Study:

In a place I once worked, a large set of daemon tools was created, combining ‘C’ and Tcl, these tools used an Oracle data store and interacted with the database using Oratcl. The daemons had all the power of ‘C’, the ability to fork, setuid(), execute from a known directory, manipulate restricted TCP and UDP ports and other various features associated with daemons.

The internals of the daemons were coded in Tcl scripts loaded by the daemon into an interpreter created for each inbound user. The ‘C’ code kept a hash of the Tcl interpreters, one interpreter being assigned to each client. This allowed the developers of the internal functionality the ability to write those functions in a high level language. This configuration mdade code testing and deployment very efficient. This also kept security at a maximum, each end user had in essence a virtual daemon, as each user session could in no way interact with the others.

## Loading Oratcl from a starkit

One day while casually browsing through the comp.lang.tcl newsgroup, I came across the a question on how to properly load Oratcl in a starkit, that will work everywhere the starkit is installed. What is a starkit, was my first question. Time to hit the wiki: http://www.tcl.tk/starkits/.

A Starkit is a single file packaging of Tcl scripts, platform specific compiled code and application data; designed to facilitate simple deployment of cross platform applications. The name comes from STandAlone Runtime.

An additional twist to the issue, was that Oracle clients were only installed on some of the questioner’s systems and in fact, he really couldn’t control where or even if Oracle is installed. Knowing that Oratcl requires an Oracle client install of some kind in order to obtain the OCI libraries needed, my first thought was to combine Oratcl with the base files from the Oracle instant client.

### MS Windows starkit using Oratcl and the Oracle instant client.

In order to load Oratcl into a starkit, a non standard pkgIndex..tcl file must be authored. Here is a sample pkgIndex.tcl file contributed by an Oratcl user.

```
package ifneeded Oratcl 4.4  [ list OraLoad $dir ] 
proc OraLoad { dir } { 
  global env 
  foreach file [ glob $dir/*.dll ] { 
    catch {
      file copy -force $file [file join $env(TEMP) [file tail $file]]
    } 
  } 
  catch {
    file copy -force $dir/msvcr70.dll \
     [file join [file dirname [info nameofexecutable] ] msvcr70.dll]
  } 
  append env(PATH) ";$env(TEMP);" 
  load $env(TEMP)/oratcl44.dll 
} 
```

Inside of the Oratcl4.4 directory you should have these files which will generate a fully featured version and a .exe file of about 30m.

```
File
Source
oratcl44.dll
Oratcl distribution
msvcr70.dll
Microsoft Visual C runtime
oci.dll
Oracle instant client
orannzsbb10.dll
Oracle instant client
oraociei10.dll
Oracle instant client
```

It is possible to generate a lite version supporting only English, unicode and western characters. The .exe file created is only 7M. To create the lite version, replace oraociei10.dll by oraociicus10.dll, which also may be obtained from the Oracle instant client.

## Using Oratcl in CGI scripts

The other day, I received an email support request from an Oratcl user Don, who was having some trouble getting his tclsh and expect scripts to load the Oratcl package. All code worked fine from the command line, but the package loading mechanism was hanging when run under apache cgi. The following script was supplied as a test case.

```
#!/usr/bin/tclsh
puts "content-type: text/html\n\n"
puts "asdf"
set auto_path [linsert $auto_path 0 /usr/local/lib/oracle] ;# libOratcl4.4.so
package require Oratcl
puts "asdf"
```

With this simple test case, a command line invocation produced a pair of ‘asdf’ outputs, while the apache CGI produced only the first line, and then hung. The operating system was CentOS in a VMware instance.

Right off the bat, this felt to me like an environment issue. However, I’ve no experience whatsoever with CGI scripting, but I do know what you must do to fire Oracle scripts from a cron job and this just felt similar. After several iterations of suggestions involving environment variables, such as make sure ORACLE_HOME is set, what does LD_LIBRARY_PATH include, and have these been set before the invocation of the tclsh script, Don came back with the solution. I include it here for anyone else who might have this issue.

Success!

I added the following two lines to .htaccess

SetEnv LD_LIBRARY_PATH /usr/lib/oracle/10.2.0.3/client/lib SetEnv ORACLE_HOME /usr/lib/oracle/10.2.0.3/client

Only the LD_LIBRARY_PATH was necessary, as the other one could be set after launch.

Thanks TONS for sticking with me on this and giving me your guidance.

Don

What Don is referring to, with “the other one could be set after launch” is that you can alter the ORACLE_HOME environment variable in a Tcl script before running the package require command, but setting the LD_LIBRARY_PATH variable (which tells the OS where to look for libraries) after a binary program has already been started, in this case tclsh, is not effective

This works:

```
#!/usr/bin/tclsh
set ENV(ORACLE_HOME) /usr/lib/oracle/10.2.0.3/client
package require Oratcl
```

This does not, because the LD_LIBRARY_PATH must be set before the program (tclsh) executes.

```
#!/usr/bin/tclsh
set ENV(LD_LIBRARY_PATH) /usr/lib/oracle/10.2.0.3/client/lib
package require Oratcl
```

## Oratcl GUI utilities

The logon dialog and table wizard are embedded in the Oratcl extension. Their maintained
Tcl sources are included in the source distribution, but no separate utility package is needed.

```tcl
package require Oratcl
```

### logonDialog

`::Oratcl::logonDialog ?options?` displays a Tk GUI database connection
dialog (username/password/service, with TNS-name or host/port/service
"Easy Connect" style entry) and calls `oralogon` on the caller's behalf when
the user clicks "Login". It supports both classic Tk widgets and themed `ttk`
widgets. It is included in `package require Oratcl`; Tk is loaded only when the
dialog is invoked, and a missing Tk or display produces a Tcl error.
The former `::Oratcl::utils::logonBox` entry point is removed; use
`::Oratcl::logonDialog` instead.

Recognized options:

| Option | Description |
| --- | --- |
| `-user` / `-u` | Pre-fill the username field |
| `-password` / `-p` | Pre-fill the password field |
| `-service` / `-s` | Pre-fill the TNS service/database name |
| `-host` | Pre-fill the host, for `-type url` (Easy Connect) mode |
| `-port` | Pre-fill the port, for `-type url` mode (defaults to 1521) |
| `-async` *boolean* | Set the initial state of the asynchronous connection toggle (default false) |
| `-type` | `tns` (default) or `url` (Easy Connect host:port/service) |
| `-tilewidgets` / `-tw` *theme* | Use `ttk` themed widgets instead of classic `tk`, with the given theme |
| `--image` *path* | Replace the default logo with an image file supported by the installed Tk image handlers |

The dialog waits for a successful login or cancellation while processing Tk
events. It returns the logon handle on success or an empty string on cancel
or window close. Login errors are displayed in the dialog so the user can
retry. Unknown options, incomplete pairs and unsupported `-type` values
raise Tcl errors.

Selecting **Asynchronous connection** passes `-async` to `oralogon`. Certain
operations may then return OCI_STILL_EXECUTING (-3123) and must be retried;
other operations may still block. See asynchronous transaction processing.

Images larger than 90 by 87 pixels are scaled down to fit that area while
preserving their aspect ratio; smaller images are not enlarged. The default
logo is used when `--image` is omitted. Invalid paths and unsupported image
formats raise Tcl errors. PNG is supported by modern Tk; JPEG requires an
installed Tk image handler that supports it.

```tcl
package require Oratcl
set lda [::Oratcl::logonDialog -tw clam]
if {$lda ne {}} {
	set sth [oraopen $lda]
	# ... proceed as usual
} else {
	puts "connection cancelled"
}
```

### tableWizard

`::Oratcl::tableWizard logon-handle table ?owner?` opens a nonmodal Tk window and
returns its window path. Supply the table and optional schema exactly as stored in
Oracle's dictionary (ordinary unquoted names are uppercase). The owner defaults to
the current schema. Tk is loaded only when the command is invoked. It requires an
accessible table on Oracle 12c or newer; synonyms and views are not supported.
The wizard chooses a window path not already used by a Tk window or Tcl command;
use the returned path instead of assuming its name.

```tcl
package require Oratcl
set window [::Oratcl::tableWizard $lda EMPLOYEES HR]
```

The browser shows 30 rows per page and refreshes on request. Click a supported column
heading to sort ascending or descending on the server. Concurrent inserts and
deletes can shift pages. It discovers an enabled, validated, nondeferrable primary
key; without a usable key the table is read-only. CHAR, VARCHAR2, NCHAR, NVARCHAR2,
NUMBER, FLOAT, DATE and TIMESTAMP without time zone are editable; virtual and identity
columns are read-only, and other types are shown as unsupported rather than fetched.
Inserts distinguish omitted defaults from SQL NULL; Oracle treats an empty string as
NULL. Input and original values used in conditions are limited to 3999 UTF-8 bytes
and cannot contain NUL; exceeding a limit is an error, not truncation.

Dates use the session's `NLS_DATE_FORMAT`; timestamps use `NLS_TIMESTAMP_FORMAT`.
Numbers use the session's numeric characters. Oracle also applies the session
calendar, date language and territory. **Editing a date or timestamp can lose
components omitted by its session format**, such as time, fractional seconds,
century or era. Set a format containing all needed components before editing.
Unchanged values and row-matching snapshots retain full precision. If the session's
date or timestamp format, date language, territory, calendar or numeric characters
change, refresh before editing. The wizard never changes session NLS settings.

The wizard uses quoted identifiers and bound values. Updates compare the key and
edited original values; deletes compare the key and all supported original values.
These checks do not detect changes to unsupported columns or changes that are later
reversed. Refresh and retry if a row has changed or disappeared.

**Transactions are shared.** Commit and Rollback ask for confirmation and apply to
all pending work on the logon handle, including work outside the wizard. The wizard
displays autocommit and refreshes its status every 500 ms while the event loop runs;
if it cannot read the mode, it displays the error and retries. With autocommit on,
statement executions may commit pending work immediately. The wizard does not change the mode, and its transaction controls
remain available even when it is on, since enabling it does not resolve pending work. Closing the
window neither commits nor rolls back nor closes the caller's connection. The wizard
uses its own statement handles. Operations, including retries on an async connection,
run synchronously and may block the GUI.

## Biography

Todd M. Helfter received the B.S. degree in computer science from Purdue University, West Lafayette, Indiana in 1995. After several years as a student assistant with Purdue's IT department, he took a full time position in that department in 1994. During the next ten years he improved, developed and deployed applications and services related to computer account provisioning and identity and access management. He assisted in several migrations from mainframe databases into the client/server architecture using AIX, Solaris and Oracle 7, 8 and 9 and with the integration of the university's core systems with various products.

In 1996 Mr. Helfter became active in the open source movement specifically in the area of the Tcl/Tk scripting language and in 1999 took over the role of primary developer for the Oratcl open source project which provides the glue between Tcl and Oracle. In the intervening years, he coordinated the addition of new features and re-implemented the project to use the newer OCI version 8 for Oracle 8i and newer.

In 2005, Mr. Helfter joined Datapipe Inc., where he was responsible for supporting highly available Oracle database services in a managed hosting environment utilizing Oracle RAC and other methods of HA computing. In 2006 he was promoted to Senior Oracle DBA and was responsible for managing the Oracle database group.

Mr. Helfter's certifications include:

- Oracle 9i Database Administrator Certified Professional (OCP)
- Oracle 10g Database Administrator Certified Professional (OCP)
- Oracle 11g Database Administrator Certified Professional (OCP)
- Oracle Database 10g: Managing Oracle on Linux Certified Expert (OCE)
- Oracle Database 10g: Real Applications Clusters Administrator Certified Expert (OCE)

## Glossary

logon-handle. The string value returned by oralogon used as the primary parameter for : oralogoff, oraopen, oracommit, oraroll, oraautocom, oradesc, orastmlist and the special command oramsg. The logon- handle refers to the top context for the database connection.

statement-handle The statement-handle is obtained as a return value from oraopen. It is the primary parameter for: oraclose, oraparse, orabind, oraexec, orafetch, oracols, oralob, oralong, orasql, orabindexec, oraplexec, and also the special command oramsg.

starkit A single file packaging of Tcl scripts, platform specific compiled code and application data; designed to facilitate simple deployment of cross platform applications. The name comes from STandAlone Runtime.
