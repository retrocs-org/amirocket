# Aminet publication requirements

Use these rules for every future AmiRocket Aminet release. Reviewed 2026-11-28:

- http://wiki.aminet.net/Uploading_instructions
- https://wiki.aminet.net/The_Readme_file

Recheck both pages before each submission: upstream requirements can change.
This checklist and the automated checks complement each other; metadata
validation cannot establish copyright ownership or redistribution permission.

## Enforced by the release tooling

- Upload only `AmiRocket.lha` and `AmiRocket.readme`. Names match in case,
  contain permitted characters, are under 30 characters and contain no version.
  Reuse these names for updates. The application name is intentionally retained.
- Put `Short:` first, with a functional description of at most 40 characters.
  Do not repeat the filename, version or platform in that description.
- Include a readable uploader email, the `comm/net` category, the compiled
  `m68k-amigaos >= 3.2.0` architecture and the matching release version.
- Use a header followed by a blank line and descriptive text. Emit plain ASCII,
  LF-only lines of no more than 78 characters, including changelog entries.
- Do not add a restrictive `Distribution:` field to this GPL application.
- Validate metadata, exact submission inventory and prepared file hashes before
  opening FTP. Upload in binary mode to `main.aminet.net`, `/new`, as anonymous
  with the configured uploader email as the password.
- Existing release checks verify archive contents and integrity and include
  corresponding source, GPL licence and third-party notices in the runtime LHA.
  Publication receipts prevent blindly repeating completed or partial uploads.

## Content and release review before submission

- Confirm permission to redistribute every bundled file and preserve its licence.
  Do not include unlicensed commercial software, copyrighted Workbench material,
  protected recordings/samples, music covers or images without permission.
  Do not distribute pictures of people without their agreement, sexual images,
  or insulting/obscene material. Review new assets and dependencies individually.
- Include corresponding source for GNU/GPL software (AmiRocket embeds a Source
  drawer). Never remove source merely to make the archive smaller.
- Check that documentation accurately describes requirements and restrictions.
  If a future package becomes shareware, restricted or a demo, say so explicitly.
  Describe dependencies and memory/chipset requirements; use full Aminet paths
  when naming required Aminet packages. Never invent dependency archive paths.
- Verify archives with UNIX LhA when available; the release builder also verifies
  headers, CRCs, member inventory and bytes, extracting compressed archives.
- For an update, check Aminet's current package version: it must differ, and the
  changes must be clearly listed. Keep the stable upload name. `Replaces:` is
  needed only when retiring differently named old packages; use their full paths.
  Same-name updates do not need that field.
- Avoid frequent updates: Aminet recommends no more than one update per week.
  This is release guidance, not an automatic ban on urgent corrective uploads.
- Keep the archive format supported by Aminet; this pipeline uses LHA. Never
  upload DMS images. If another package type is introduced, review its accepted
  format and ReadMe naming rules before extending the validator.

An accepted FTP transfer means submitted and awaiting moderation, not public.
Do not re-upload the accepted 0.2 package to apply these tooling changes.
