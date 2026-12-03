# AmiRocket website changelog

Website changes are tracked separately from the application changelog in
the repository root `CHANGELOG.md`.

## Unreleased

- Switch the website to a dark navy palette with pale blue controls, layered screenshot surfaces and matching support/documentation pages. Remove GitHub from the top menu; keep repository and issue links in Support and the footer.

- Remove the website manual reader, parser and downloadable .guide; route the old manual URL to Support. The client manual remains bundled with the application.

- Expand the homepage FAQ into Support with manual links, GitHub bug-reporting steps and feature requests; keep the collapsible FAQ and existing topic anchors.

- Remove the standalone Source build guide and homepage build instructions; keep GitHub as the source destination.
- Move Help into eight collapsible homepage FAQ entries, retaining old Help and Source URLs as redirects.

- Rebuild the website around a light, high-contrast visual system, centered product introduction, screenshot-led feature sections and a distinct download area.
- Share the new navigation and grouped footer across the homepage, Source guide, manual and support pages. Keep GitHub downloads, screenshot filters and the online AmigaGuide working.
- Reserve screenshot dimensions to prevent anchor jumps during lazy loading, and adapt navigation for small phones.

- Refine attachment captures with transparent cards, centered metadata, file-name downloads and image cloud/viewer actions.

- Show accessible toolbars, local notification pauses, explicit Send controls and compact attachment cards in the native gallery.

- Update the gallery for drawn sidebar disclosures, group unread totals, search match highlighting and resizable profile panels.

- Refresh all native UI captures and add member profiles, narrow profile layout, workspace emoji, theme editing and Classic Blue examples.

- Keep usage screenshots on the homepage with anchor navigation and categorized search, thread and client-control galleries.

### Features

- Add a dedicated native usage gallery covering message writing, attachments, search context and thread actions.

- Add a compatibility table with scoped validation reports and explicit untested combinations.
- Add checksum verification and confirmed-limitations pages with workarounds.
- Add content revisions, preparation timestamps and live manifest-integrity diagnostics.

- Add HTML release history with release-matched manual and usage links.
- Add installation, networking, image and low-resource troubleshooting pages.
- Add a bug-report entry point and a hardware/version diagnostic template.

- Add a responsive PHP landing page with a dark design.
- Introduce Rocket.Chat and link to its official website.
- Show native Amiga emulator screenshots of the client and Preferences.
- Fetch published release versions, download links, asset sizes and download
  counts from the AmiRocket GitHub repository.
- Provide links to the application manual, release guide, source and plugin SDK.

### Enhancements

- Show optional AmiNotis alert and privacy controls in the notification capture.
- Refresh native captures and add transfer, saved-history and notification views without application versions in titles or captions.
- Link support pages from downloads, help and navigation.

- Show the last successful GitHub release metadata check in UTC and retain it
  alongside cached downloads when GitHub is unavailable.
- Render release-note headings and lists safely as HTML.
- Improve mobile navigation, metadata sizing and documentation readability.

- Cache GitHub release information for 15 minutes and retain saved information
  during temporary outages.
- Clearly show when no release or downloadable asset is available.
- Keep website changes in a dedicated changelog included in the prepared site.

### Bugs

- Correct the FAQ to describe realtime updates and polling fallback.
- Explain the default and customizable shared configuration location.

- Improve download-card link contrast, including visited and focused links, and
  refresh cached styles automatically when the stylesheet changes.
- Remove the screenshot sample-conversation label and shorten its caption.

- Validate release assets and page links during website preparation.

## Website redesign — 3 December 2026

- Replace the layered legacy stylesheet with a navy and mint design, larger typography, responsive feature cards and consistent documentation pages.
- Add screenshot category filters, a Classic Blue hero preview and an accessible full-size screenshot viewer. Image links and the full gallery remain available without JavaScript.
- Recapture all nineteen website images from the current native client, including the outlined attachment cards and image cloud-download controls.
- Verify desktop and mobile layouts, theme switching, gallery filtering, Escape/Close and unchanged release catalogue behavior.

## Source and online manual — 3 December 2026

- Replace Releases navigation with the GitHub repository and add a homepage Source section with a detailed manual cross-compilation guide.
- Add a browser-based AmigaGuide reader using the shipped manual, with contents, direct topic links, previous/next navigation, text search and the original download.
- Keep Amiga executable commands inert and escape manual/query content. Check all ten topics, unsupported commands and desktop/mobile layouts.
