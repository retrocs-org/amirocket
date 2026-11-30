# Recorded compatibility evidence

## Development checks

Recorded 30 November 2026 for AmiRocket 0.3 (development). Native checks ran in a
disposable Amiga Workbench AmigaOS 3.2.3 / emulated 68060 profile, with
deterministic data and local transport fault tests. They did not use a physical
Amiga or establish compatibility with a production server release.

- Portable core: 405 passed, zero failed.
- Native GUI/worker: 704 passed, zero failed.
- Automatic AmiNotis detection and explicit disable/fallback behavior.
- AmiNotis adapter: native SDK requests to an isolated test service, private
  previews, quiet/mention rules, bounded queues, stale profiles, timeouts and
  protocol-error handling. This is not a full AmiNotis service/presenter UI test.
- Covered bounded search context, return navigation, stale replies, keyboard
  shortcuts, recovery phases, transfers, saved history and native layout checks.
- 100 repeated layout cycles: tracked native pool 92,154 -> 92,154 bytes.
- One earlier native run had an intermittent clipboard fixture failure; subsequent full runs passed. This does not establish a reproducible client
  clipboard defect or physical-hardware acceptance.

Retained local evidence: `outputs/aminotis-website-validation/` in the
canonical development checkout. These private build logs are not website assets.
The package build also completed its portable/server integration, release,
installer, archive-content and checksum checks. No publication was performed.

## Earlier live-server checks

The earlier published 0.2 client's retained validation record identifies
Rocket.Chat 8.7. It records successful verified HTTPS authentication, one-person
self-chat checks, authenticated WebSocket subscriptions, delivery/edit/delete,
forced disconnect, resubscription and recovery of missed messages. Temporary
messages were removed; no cleanup remained pending.

The host soak lasted 7,200,042 ms with 23 successful forced reconnections,
zero duplicate messages and zero HTTP errors. A separate two-profile native
emulator soak lasted 7,200 seconds and passed 1,644 checks, zero failed.

Source: the retained `outputs/realtime-validation-0.2/realtime-validation.json`.
Only the non-private results are summarized here. Hostnames, accounts and tokens
are deliberately omitted. These results apply to that earlier build and tested
server deployment, not automatically to the development client or other servers.
See [the reproduction procedure](../REALTIME-VALIDATION.md).

## Physical hardware

No physical-machine acceptance report is recorded. See
[hardware results](HARDWARE-RESULTS.md) and [the test checklist](REAL-HARDWARE.md).
A 68020+ minimum requirement is not evidence that every accelerator or network
stack has passed a real-hardware test.
