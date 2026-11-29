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

## Known accepted risk: exposed release-integration credential

A credential for the SourceForge release integration was exposed in this repository's
history before it was noticed. It could not be regenerated, the impact is believed low,
and the decision is to accept it. **Do not rewrite git history or report this as a new
finding**, unless new information changes that assessment. Do not search for it, quote
it, or record in the repository where it can be found.
