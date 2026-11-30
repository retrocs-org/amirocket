# AmiRocket 0.3 release plan

Release version: 0.3. Prepared for publication on 30 November 2026.
The following scope is implemented and validated as described below. Publication
receipts, rather than this preparation document, record remote release status.
Only completed changes belong in CHANGELOG.md and RELEASE-NOTES.md.
The public website retains its separate public-web/changelog.md and resolves
published downloads from GitHub, independently of the local VERSION.

## Client scope

1. Resource soak and leak investigation: measure idle/busy CPU, free memory,
   largest free block and request counts across repeated room switches,
   thumbnail loads and reconnects. Fix measured regressions first.
2. Transfer manager: replace modal transfer windows with a bounded queue and
   visible status, cancellation and completed-file actions. Stream to disk;
   retain explicit retry and avoid automatic upload replay.
3. Local read-only history: optional bounded disk cache for recently opened
   rooms, account-separated with a clear privacy setting and delete control.
   Reconcile with the server on reconnect; never imply cached content is current.
4. Room-state restoration: remember scroll position and expanded threads per
   conversation so returning to a room does not lose the reading position.
   Preserve the existing draft and first-unread behavior.
5. Rendering polish: selectable/copyable code blocks, horizontal scrolling for
   long code lines, and predictable selection around attachment cards.
6. Notification controls: per-room mute and temporary snooze, distinct mention/DM
   sounds, with existing quiet mode and burst limits preserved.
7. Compatibility diagnostics: show server/API capabilities and actionable
   reasons when an action is unavailable. Cache capability information and avoid
   adding frequent capability probes or presence/typing requests.

Implemented scope limits: text-only offline snapshots (12 messages per record),
64 in-memory reading anchors, one active transfer and eight retained queue entries.
Resource work adds measurements and overflow protection, rather than claiming
an unmeasured CPU or memory improvement. Thread restoration retains the last
loaded page for an explicitly reopened thread during this session.

## Public-web scope

8. Correct stale product text: the FAQ currently claims there is no WebSocket
   support; describe realtime with polling fallback and configurable install paths.
9. Finish visual/accessibility review: contrast and visited-link states, mobile
   navigation, keyboard focus, zoom and screenshot captions. Verify the pending
   stylesheet/caption fixes reach the actual deployment.
10. Add readable HTML release notes/manual pages with links to each release's
    matching documentation; keep downloads tied to published GitHub assets.
11. Add installation/troubleshooting guidance for AmiSSL, datatypes, image
    viewers, reverse-proxy throttling and the low-resource preset.
12. Add a clear cache-refresh timestamp and stale-data message for release
    metadata; keep cached downloads available during API outages.
13. Provide a useful bug-report entry point with version/hardware fields and
    guidance for copying the existing safe diagnostic report. Never solicit tokens.

## Verification status

- Portable suites: 405 core checks, 86 REST checks, eight realtime recovery checks
  and nine WebSocket scenarios passed.
- Website: 39 catalogue checks and 12 preparation/integrity/checksum checks passed.
  Browser checks covered desktop and 375-pixel layouts, support-page navigation,
  content-keyed screenshot selection and the website revision/integrity page.
- Release/installer offline suite: 32 tests passed.
- Native GUI/worker suite: 704 checks passed, zero failed. Across 100 layout
  cycles, tracked pool use remained 92,154 bytes; idle worker check passed with
  11 wakes over three seconds. AmiNotis checks use a native test receiver,
  not the complete service/presenter UI.
- Seven native interface captures completed with sample data and no live login.
  Image names, captions and native screenshot titles omit the application version.
- Physical-machine acceptance remains untested; see docs/testing/REAL-HARDWARE.md.
  Earlier live Rocket.Chat 8.7 testing belongs to 0.2 and is labelled separately.
- Website source and generated dist are prepared locally; deploying the website
  is separate from publishing application archives.

## Release checks

- Keep actual changes under Features, Enhancements and Bugs only.
- Run tests appropriate to changed components; use isolated emulator checks
  without interrupting the user's active session.
- Test upgrade from 0.2, custom destinations, uninstall with settings retained,
  source/archive integrity, and the Aminet rules in AMINET.md.
- Verify website download links still show the published version until 0.3
  is actually released. Publish only when requested.
