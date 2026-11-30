# Guidance for AI assistants working on Oratcl

## Copyright year

The copyright end-year in [license.terms](./license.terms) and [LICENSE](./LICENSE)
(`Copyright (c) 2000-YYYY Todd M. Helfter`) has historically been bumped at each
release, not left static — e.g. `2000-2004` for 4.3, `2000-2005` for 4.5,
`2000-2017` for 4.6, `2000-2026` for 5.0.

**When cutting a new release, bump the end-year in both `license.terms` and
`LICENSE` to match the release year**, following that historical pattern.
`COPYRIGHT` does not carry a year and does not need updating.

If this repo (`oratcl-sourceforge`) and `oratcl-source` are both still active,
apply the same bump in both places.

## Documenting behavior changes

When a change alters what an existing script would observe, such as the shape of a
result, an error that used to be silent, an option that is now rejected or newly honored,
or the text of an error message, record it in three places:

- `CHANGELOG.md`, marked **behavior change**.
- The "Upgrading to ..." section of the Users Guide
  ([doc/Oratcl_Users_Guide_and_Reference.md](./doc/Oratcl_Users_Guide_and_Reference.md)):
  what the old behavior was, what it is now, and what a script has to change.
- The command's entry in the man page ([doc/oratcl.n](./doc/oratcl.n)) and its HTML
  copies ([doc/oratcl.html](./doc/oratcl.html), `doc/web/oratcl.html`).

A bug fix that cannot affect a working script only needs the CHANGELOG entry.

## Code style and static analysis

Every `generic/*.c` file follows the project style (`.clang-format`: 4 spaces, no tabs, Linux
braces, 100 columns; `.clang-tidy`) and `make lint` runs clang-format, `gcc -Wall -Wextra
-Wshadow`, cppcheck and clang-tidy over `LINT_FILES` in `Makefile.in`. A new source file must
be added to `LINT_FILES`, and to `configure.in` and `configure` (`TEA_ADD_SOURCES`). The one
exception is `generic/oralob.c`, which is Tcl source in C strings. A formatting-only change is
its own commit, verified by compiling before and after (gcc -O2) and comparing `objdump -d`.
`oralong.c` keeps its embedded Tcl between `/* clang-format off */` and `/* clang-format on */`
(the comment text must be exactly that).

The analyzers miss most real bugs, so when touching a file also read it for these patterns
(each one was found in the 5.0.1 clean-up):

- the result of `Tcl_Get*FromObj`, `Tcl_ObjSetVar2`/`Tcl_SetVar2Ex` or an OCI call ignored
  before the output is used;
- `Tcl_WrongNumArgs(interp, objc, ...)` (the second argument is the number of leading words
  to echo, normally 1); `objc` checked with `<` when the code reads `objv[n]`;
- `Tcl_DStringInit` on a buffer that may already hold memory (use `Tcl_DStringSetLength(...,
  0)`);
- an error return that jumps to a cleanup label before the resources it releases exist, a
  cleanup routine called on a partly initialized struct, and struct fields no constructor
  sets;
- a "post-step" (commit, close, free) that runs after a failure and overwrites the result;
- an output parameter declared as a pointer instead of a value; a buffer sized from a type's
  storage size when its text form is fetched; `strlen`/`strcpy` on binary data; `int` sizes
  multiplied before they are widened; `strlen(s) - 1` on a possibly empty string;
- SQL built with `%s` from a script argument (use a bind variable or `Oratcl_IsSqlName`;
  `'%s'` escapes with a single quote);
- a loop whose continue condition is a return code the call never produces, and a normal
  continue code (`OCI_NEED_DATA`) handled as an error;
- state set by one command that no later command resets, a flag set before the validation
  that can refuse it, and a "first time only" branch that makes the repeat call do nothing;
- a pointer or hash entry kept in one object that outlives the object it points to, and
  memory Oracle still holds a handle to being freed;
- `OCI_HandleAlloc` of a handle that `OCI_ParamGet` fills in: the allocation is required
  (`arraydml-2.1` guards it);
- a test harness that can exit 0 without having run a test.

## Build gotcha

The Makefile has no header dependencies. After changing a header in `generic/` (a struct in
`oratclInt.h`, a typedef in `oratclTypes.h`), run `make clean && make`; a plain `make` rebuilds
only the `.c` files you touched and the mixed layouts crash (`Oratcl_Fetch` segfaulted that way).

## Users Guide PDF

`doc/Oratcl_Users_Guide_and_Reference.pdf` is generated from the Markdown guide for each
release (`doc/guide2pdf.py VERSION`; needs the Python `markdown` package and Google Chrome).
Regenerate it after the last change to the guide and before the release tag, because
`make dist` puts it in the source tarball.

## Known accepted risk: exposed release-integration credential

A credential for the SourceForge release integration was exposed in this repository's
history before it was noticed. It could not be regenerated, the impact is believed low,
and the decision is to accept it. **Do not rewrite git history or report this as a new
finding**, unless new information changes that assessment. Do not search for it, quote
it, or record in the repository where it can be found.
