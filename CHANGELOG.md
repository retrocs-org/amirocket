# AmiRocket changelog

## 0.4-dev - Unreleased

### Features
- Outline attachment cards on the chat background, group their icon and extension on the left, and center filename/size vertically on the right. Replace inline buttons with file-card downloads, image cloud downloads and image-to-viewer clicks.
- Add optional 32-pixel toolbar icons with larger targets, a two-pixel keyboard focus outline, and Text +/- controls in Appearance.
- Add all-workspace local notification pauses for 15 minutes, one hour or eight hours; retain unread counts and drop paused queued alerts. Persist per-room mute/snooze settings and extend room snooze choices.
- Show Sending, server-confirmed Sent and durable Unconfirmed states; replace the send control with Retry for unconfirmed deliveries while retaining the original delivery ID.
- Present files in compact type/size cards with folded-page icons; keep photo previews on the conversation background.
- Replace sidebar text branches with drawn disclosure triangles, subtle section separators, unread group totals and single-space channel glyphs; fix selected server contrast in Classic Blue.
- Hide the healthy connection badge after transient feedback expires and omit redundant Connected text from server rows.
- Standardize shared dialog spacing and keyboard focus; clarify offline, loading and empty search states.
- Mark the first literal search match and add cyclic Next match navigation without modifying message text.
- Open cached thumbnails in a native fit/zoom/pan image preview, with bounded decoding and an Open original action.
- Make member/profile panels resizable and retain their width alongside existing sidebar and composer sizing.
- Keep composer Enter/Shift+Enter and caret arrows independent of stale chat selections; message actions use right-click or Amiga+T.
- Remove Back/Forward and diagnostics buttons from the channel toolbar; expose connection diagnostics in Project and retain the Preferences diagnostics page.
- Prioritize self-status reads and recover from stalled status/profile requests with explicit Refresh / Retry and stale-reply rejection.
- Keep profile/status read transport failures separate from chat recovery, while retaining server-wide rate limits.
- Remove the selected-message toolbar; retain context-menu and keyboard actions.
- Separate room titles, topics and status feedback; enlarge and group header actions with active-sidebar highlighting.
- Fully repaint the composer after focus changes and resizing to clear partial inactive stippling without changing draft contents.
- Preserve reading anchors through image loading, history insertion and window resizing; retain unread badges while scrolled up and add a Latest banner.
- Add named preview sizes that fit the chat pane, persistent download metadata with search/clear/show-drawer controls, and interrupted-save draft recovery with close warnings.
- Extend message keyboard navigation, icon/sidebar help, and compact window menus.
- Show photo previews on the chat background and replace empty transfer slots with Downloads, Completed and Failed tabs.
- Add calm connection states with diagnostics, explicit sidebar loading/empty/error states and Retry.
- Add selected-message actions, a reaction picker, clickable author profiles with larger avatars, draft badges, Back/Forward history and a filtered recent-conversation switcher.
- Add attachment type/date details, staged compact layout controls, and Saved Replies / Quote Selection plugins with optional SDK chooser and attribution callbacks.
- Remove the First unread / Retry send row and duplicate header search icon; keep the actions in menus and the composer search.
- Evict stale user-avatar cache entries and encode the online-member status filter correctly.
- Keep local image-size rejections and optional asset failures out of chat connection recovery; retain real server throttles.
- Split channel tools into header icons with focused inspector controls; default members to online users.
- Warm custom emoji in a bounded background disk cache; refresh picker images as replies arrive.
- Add a shared, versioned theme format for bundled and user themes, with Preferences import/export and an integrated colour editor that saves new palettes.
- Include Classic AmigaOS, a clearly named blue Kickstart 1.3 palette, AmiRocket Dark, Amber Terminal and High Contrast palettes.
- Add disabled-by-default plugin import/export, extension packaging tools and theme/plugin SDK guides, plus Checklist and Meeting Notes plugins.
- Extend the channel sidebar with member profiles and direct-message actions, paged search/mentions, attachment browsing and room information.
- Browse a searchable emoji popup with category pages, mouse/keyboard selection and workspace custom emoji; insert into the draft without sending.
- Change your own workspace presence and optionally replace or clear a custom status message from the main window.
- Add an on-demand channel/group members sidebar with search, online filtering and paged navigation.
- Load workspace custom emoji and aliases for messages, reactions and autocomplete, with bounded image caching.

### Enhancements
- Use grouped graphical composer buttons with native help hints and keyboard access.
- Show available workspace raster icons and channel/group avatars in the connection tree.
- Bundle the Unicode 17.0 emoji set with skin tones, flags, keycaps and joined sequences, shared by message and reaction rendering, with packed offline artwork.
- Add an Iconify button beside Create New in the main window to minimize AmiRocket to Workbench.

### Bugs
- Match Rocket.Chat JoyPixels/Emojibase names and legacy aliases, including thermometer_face, in messages, reactions and suggestions.
- Recognize legacy chat emoji shortcodes such as metal, kiss and beer without confusing Unicode names with shortcode aliases.
- Render saluting_face emoji in messages and reactions using a bundled bitmap instead of the shortcode text.

## 0.3 - 2026-11-30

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

## 0.2 - 2026-11-27

### Features
- Add restart-safe delivery IDs and an explicit Retry send flow for unconfirmed composer messages, with server-side delivery checks before retrying.
- Add a one-click low-resource preset and copyable connection diagnostics covering DNS, TLS, authentication, throttling and WebSocket fallback.
- Add visible First unread and Retry send controls, Ctrl+Tab conversation switching, Ctrl+K conversation search and Ctrl+U next unread.

- Add clickable reaction badges and an original bundled 8SVX notification chime.
- Add cached notification sound files, a Notifications preferences page with playback testing, and burst limiting while respecting per-server alert rules.
- Add a native transfer progress bar, interruptible active download cancellation, configurable media-cache/download drawers and preformatted code fences with lightweight syntax colours.
- Open full-size images directly in a configured external viewer, with inline thumbnails and a bounded temporary-original cache.
- Add message quotes, paged thread viewing and replies, editing/deleting own messages and reaction add/remove actions.
- Add per-server mentions-only alerts, system beep/flash and quiet mode while preserving unread badges.
- Add authenticated realtime WebSocket event subscriptions, coalesced delta synchronization, heartbeat handling and automatic polling fallback.
- Show connection health and retry countdowns in server roots and the chat header.
- Recover per-account conversation drafts after restart, with periodic checkpoints and bounded, atomic private storage.
- Search conversation history with paginated results and a full-text preview.
- Stream attachment uploads with progress, cancellation and the media upload/confirmation API.
- Add per-server request pacing, adaptive polling, shared cooldowns, network diagnostics and bounded persistent avatar caching.
- Record custom installation locations in the shared configuration and detect them automatically on subsequent installer runs.

### Enhancements
- Show attachment transfer speed and estimated time remaining, external-viewer handoff feedback and temporary action messages in the chat header.
- Load older unread history only on explicit request, within configured retention and request pacing limits; Escape stops further paging or cancels transfers.


- Keep shared resources, plugins, sounds and the default cache in SYS:AmiRocket, allow an Expert shared-data destination, and preserve custom plugins and drafts when moving it.

- Installation shows its summary before a final Finish or Finish and start AmiRocket choice, then exits quietly without a completion popup behind the client.

- Fresh installations place the client directly in SYS:Utilities and the manual in HELP:, without an AmiRocket application subdrawer.
- Select the installed bundled notification chime during installation and migrate old blank sound settings while preserving custom sounds.
- Replace attachment links with compact cards, separate Preview/Open/Save actions, non-blocking loading and Retry, cached aspect-preserving thumbnails, and text-only/on-click/automatic preview settings.
- Show installed paths on completion and offer a one-time client launch without enabling autostart.
- Install the client in Utilities and AmiRocketPrefs in Prefs without copying the installer; allow separate destinations in Intermediate/Expert mode and a shared configuration drawer in Expert mode.
- Offer 160, 320 and 640-pixel image preview widths with a low-memory cap.
- Check the actual network worker idle wake budget and sustained request pacing during release testing.
- Add a draggable composer divider with a four-row default and remembered height.
- Add automated REST/WebSocket recovery checks and opt-in live-server and native multi-profile stability runs.
- Add a live realtime toggle in Network preferences, bounded stream buffers and proxy-aware upgrade/reconnect pacing.
- Keep read-only ARexx status and subscriptions responsive during transfers while guarding UI-changing commands.
- Add dynamic low-memory controls for message retention, image-cache size, avatar/emoji rendering and media-cache clearing.
- Prioritise user actions over cosmetic requests, coalesce pending refreshes and keep searches local without typing-triggered requests.
- Novice mode installs fresh copies to SYS:Utilities/AmiRocket automatically and offers Update or Uninstall for existing copies. Directory selection remains available in Intermediate and Expert modes.
- Use the current packaging date for LHA and ZIP members, share one timestamp across release archives and record it in build metadata.

### Bugs
- Detach list nodes before closing search and message-action windows to prevent cleanup stalls in the native GUI regression suite.
- Keep private recovery data and delivery IDs scoped to their server account and conversation; failed sends are never replayed automatically.


- Create icons and resolve client paths correctly for custom drawers, assign roots and trailing separators.

- Installer detection no longer mistakes a leftover AmiRocket drawer for the installed client after uninstall.
- Stream file downloads to disk to avoid file-sized memory allocations, bring MultiView forward on Workbench, and hide code fences outside editing.
- Keep file-transfer progress updating beyond the first three events by collecting GUI acknowledgements during downloads.
- Use server-generated image URLs for previews while retaining original attachment URLs for downloads, and apply byte limits to the preview itself.
- Prevent the network worker from spinning on cancelled timer replies and consuming a CPU while idle.
- Preserve a reconnect queued after a disconnect while cancelling older work, and retain same-origin rate-limit cooldowns across manual reconnects.
- Match default-port WebSocket Host headers to REST for hostname-based proxy routing.
- Bound TCP, TLS and WebSocket upgrade negotiation with one monotonic deadline, keep stream reads nonblocking and start retry backoff after an attempt finishes.
- Allow queued transfer cancellation during server cooldowns and keep draft buffers safe when recovery storage is full or unavailable.
- Respect Retry-After and back off with jitter after throttling, server errors or transport failures to reduce proxy overload.
- Prevent insert-volume requesters when probing missing assigns or stale saved installation paths.
- Fix GitLab publication failing with HTTP 302 during the final latest-release verification.
- Fix packaged files displaying 1 January 1980 after extraction.

## 0.1 - 2026-11-18

### Features
- Native AmigaOS 3.2 Rocket.Chat client with multiple servers, channel and direct-message trees, unread navigation, mentions and server event views.
- Multiline messages, code blocks, clipboard support, clickable links, attachment downloads and expandable image previews.
- Native plugin SDK with Timestamp and Quick Reply examples, plus ARexx commands, state snapshots and sequenced notifications.
- Workbench iconification and separate Preferences with session-only Use, persistent Save and one shared configuration file.

### Enhancements
- Themes, configurable fonts and polling, avatar and emoji controls, and a message-formatting toolbar.
- Download progress and cancellation, and reconnect recovery without automatic message replay.
- Installer maintenance choices for Update or Uninstall, with optional settings removal, preservation of custom files and no Workbench autostart registration.
- Verified runtime, SDK and source packages, checksums, build provenance and GitHub, GitLab and Aminet publication tooling.
- PHP website with native emulator screenshots and automatic GitHub release versions, asset links, sizes and download counts.

### Bugs
- Fixed text contrast with the Workbench theme and long group-message labels in the sidebar.
- Fixed arrow-key selection in user suggestions, Enter-to-send and Shift+Enter for new lines.
- Fixed Preferences Use/Save handling and attachment download and image expansion failures.
