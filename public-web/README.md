# AmiRocket website

A responsive PHP website with a light editorial design, restrained blue accents,
screenshot-led product sections, gallery filters and an accessible full-size
screenshot viewer. Shared navigation and footer components also serve the online
manual and support pages. No Composer packages, external fonts or tracking.
PHP 8.1+ is required to host it; preparation also needs Python 3.9+.
The chat and Preferences images are real native emulator screenshots with sample conversations. See SCREENSHOTS.md for provenance and reproduction steps.

Website changes are recorded separately in [changelog.md](changelog.md).
The application changelog remains in the repository root; preparation copies it
to `dist/docs/changelog.md` and the website changelog to `dist/changelog.md`.

## Prepare and preview

```sh
python3 public-web/prepare.py
php -S 127.0.0.1:8080 -t public-web/dist
```

Open http://127.0.0.1:8080. Preparation copies page assets, release helpers and
current documentation, renders the PHP offline, and checks page links. It does
not require a local application build or release archives. Serve `dist` only.
Upload its contents to a PHP-enabled host with `index.php` as the directory index.
No special routing is needed. The website has not been deployed.

## GitHub releases

`includes/releases.php` adapts NovaDock’s release catalogue. The repository is
`https://github.com/retrocs-org/amirocket`; change `AR_RELEASE_REPO` and
`AR_RELEASE_API` together if the repository moves. No API token is used.

Web requests fetch public releases with a four-second timeout and a 2 MiB response
limit, TLS verification and no redirects. Metadata is cached outside the web root
in the system temporary directory for 15 minutes, with ETag revalidation,
non-blocking refresh locks and a one-minute retry interval after failures.
A previous successful catalogue remains available during outages. PHP needs cURL
or HTTPS URL streams plus a writable system temporary directory for refreshes.

Only non-draft releases with valid version tags/asset names are displayed.
Download URLs must exactly match fully uploaded, non-empty assets in this GitHub repository. Runtime LHA,
SDK ZIP, source ZIP and runtime checksum links come from the API; absent assets
stay unavailable. Published prereleases are labelled as previews. Runtime, SDK and source download counts and file sizes come from each GitHub asset and refresh every 15 minutes. Counts measure asset downloads, not unique users or installations. Missing counts are omitted rather than invented; a reported zero is shown as zero. No download
URLs are guessed, and no local application archives are served.

`releases.json` is an empty optional offline fallback until a release is published.
Do not populate it with planned/unpublished assets. CLI rendering stays offline;
web requests refresh automatically. With no published release, the page shows
“First release coming soon”. During a fetch failure it also explains that GitHub
could not be checked. Release versions and links are independent of root VERSION.

Run `php public-web/tests/releases.php` to check normalization, asset validation,
draft rejection, caching, outages and the no-release state without network access.

Edit `index.php`, `styles.css`, `app.js` or the helper, then prepare again.
Generated `dist` is ignored and excluded from application source archives.
Website code is GPL-3.0-or-later. NovaDock-derived release code retains the MIT
notice in `licenses/NovaDock.txt`. The icon is the existing application icon.

The HTML `releases.php` page renders escaped GitHub release notes and links to
the manual and README at each published tag. The homepage FAQ covers installation,
network/proxy, image and memory troubleshooting plus safe bug reporting.
The last successful catalogue check is shown in UTC; failed refreshes retain
that timestamp and cached links. Website downloads never follow development
VERSION until that version is published on GitHub.

## Compatibility, verification and deployment identity

- `compatibility.php` separates emulator, earlier live-server and untested
  combinations, linked to sanitized validation reports. Update evidence when a
  new combination is actually tested; do not infer hardware results.
- `verify.php` explains per-archive SHA-256 checks on macOS, Linux, Windows and
  Amiga workflows. `known-issues.php` lists confirmed limits and workarounds.
- `prepare.py` hashes the complete prepared public file set into `site.json`.
  The content revision is stable when file contents do not change; the UTC
  preparation timestamp is separate and is not a deployment timestamp.
- Each PHP page sends `X-AmiRocket-Site-Revision`; its footer links to
  `site-info.php`. `site-info.php?format=json` returns the revision, preparation
  time and an on-demand manifest-file integrity check with no-store headers.
  This detects missing/changed manifest files after an incomplete upload.
  It does not detect extra files outside the manifest or independently know
  which local build you intended to deploy. Compare against your local revision.
- Upload the entire `dist` together, then compare the full live revision and
  require `integrity.status` to be `complete`. Use a fresh query parameter if
  a reverse proxy is configured to cache PHP responses. Preparation alone is
  not deployment; GitHub release-cache freshness is independent.

Run `python3 public-web/tests/site.py` for identity stability, changed/missing
file detection, invalid manifests and checksum pass/fail examples. Run
`php public-web/tests/releases.php` for the separate release catalogue checks.

## Homepage FAQ and online AmigaGuide

The homepage FAQ uses native collapsible details/summary controls and works
without JavaScript. `help.php` redirects to `index.php#faq`; `source.php` redirects
to the GitHub repository. These compatibility routes overwrite old pages during
an upload, while the build guide and its homepage content are removed.

`manual.php` reads the prepared `docs/AmiRocket.guide` directly. Topic navigation
(`?node=INSTALL`), contents, previous/next and text search (`?q=themes`) work
without JavaScript. No second HTML manual needs to be maintained. The renderer
supports this manual's NODE/ENDNODE sections, internal LINK commands and basic
bold/italic/underline formatting. This is a reader for the bundled manual, not a
complete AmigaGuide emulator: external databases and Amiga executable commands
are not followed or run. Unknown commands remain inert. The downloadable original
manual is retained. The source must use UTF-8; the current manual is ASCII-compatible.

Run `php public-web/tests/manual.php` for parser, link and escaped-content checks.
