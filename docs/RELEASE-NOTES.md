### Features
- Automatically use a running AmiNotis service for asynchronous desktop alerts, with a disable option, test control, private-by-default previews and existing quiet/mute/mention rules.
- View a search result in surrounding conversation context and return to the same query and result page.
- Add per-snapshot deletion, disk-usage reporting and configurable automatic expiry for saved text history.
- Add a bounded modeless transfer queue with progress, cancellation, explicit download retry and completed-file actions.
- Add optional account-separated, read-only recent text-history snapshots with a saved-conversation browser and disk-clear control.
- Remember per-conversation reading anchors and the last loaded thread page during a client session.
- Add per-room mute and 15-minute snooze controls, plus separate configurable mention and direct-message sounds.
- Add cached server-capability observations and permission/endpoint feedback without extra probes.

### Enhancements
- Give member profiles a compact avatar header and full-width, spaced detail fields for readable names and addresses.
- Give attachment actions separate wrapping buttons and distinguish mention badges from ordinary unread counts.
- Enlarge dialog and composer controls, strengthen selected-message outlines and add keyboard message, attachment and reaction navigation.
- Distinguish reconnecting, catching up and synchronized rooms/active-conversation states.
- Add actionable transfer-failure categories and retained destination/error details for explicit recovery.
- Add a physical-Amiga acceptance checklist and report template without treating emulator results as hardware certification.
- Add native allocation-pool statistics, system free/largest-block observations and a repeated-layout resource regression check.
- Copy fenced code with its original tabs and spaces and scroll long code lines horizontally.
- Preserve saved text history when migrating the shared-data drawer.
- Validate Aminet upload filenames, required ReadMe metadata and prepared file hashes before connecting to FTP.
- Document Aminet content, licensing, source-distribution and update review requirements.

### Bugs
- Report TCP socket errors and elapsed connection time instead of describing every connection failure as a deadline timeout.
- Bound native REST TCP/TLS handshakes, report login progress, and label locally deferred requests without inventing a server HTTP 429 response.
- Keep unavailable/expired snapshot views read only and bind local drafts to the selected saved conversation.
- Start queued transfers in FIFO order and reject retries that conflict with a pending destination.
- Cancel queued work after account changes and discard queued work when shutting down.
- Preserve existing destination files during interrupted reads, disk-full and write-protection failures.
- Keep saved history read only until a successful live refresh, including across server switches.
- Reject duplicate pending transfer destinations and retain each queued operation's account and generation.
- Reject overflowing native allocation sizes before adding the pool header.
- Keep the Aminet short description free of platform and version details and within 40 characters.
- Wrap generated Aminet ReadMe lines to 78 characters with LF-only line endings.
- Allow in-package runtime ReadMe generation without an Aminet uploader while retaining strict external-submission checks.
