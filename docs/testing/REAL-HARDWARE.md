# AmiRocket 0.3 real-hardware acceptance check

Status: awaiting a physical Amiga run. Emulator results do not certify hardware.
Use the matching development LHA and keep a private settings backup. Do not
publish your configuration file, tokens or private conversation screenshots.
Copy this report, fill it in, and keep results separate for each machine.

## Machine and build

- Report date:
- Archive filename and SHA-256:
- Amiga model / accelerator / CPU / clock:
- Chip RAM / Fast RAM:
- AmigaOS version / graphics mode / resolution / font:
- TCP/IP stack / network hardware:
- AmiSSL version / image datatypes / external viewer:
- Server version (no tokens or private URLs):
- Installed client / shared-data / download locations:

## Baseline and normal operation

Use the same room and settings when comparing builds. Let each build settle
before measuring. Other tasks can change system free-memory figures; also record
the native tracked-pool figure from Tools and saved data / Resource diagnostics.

| Check | Measurement / observation | Pass or issue |
| --- | --- | --- |
| Cold startup to usable window | seconds | |
| Initial room load | seconds | |
| Connected idle after two minutes | CPU from your task monitor; pool/free/largest block | |
| Scroll through a text-heavy room | responsiveness; pool before/after | |
| Repeat 50 room switches | pool/free/largest block; any growth after settling | |
| Load/hide image previews repeatedly | peak and settled memory; visual errors | |
| Iconify, receive events, restore | responsiveness and unread state | |
| Disconnect/reconnect five times | catch-up; request/cooldown observations | |
| Repeat using low-resource preset | CPU, memory and usability | |
| Quit and reopen | clean exit; settings/drafts preserved | |

Compare settled allocation counts rather than expecting every system allocation
to return immediately. Native tracked pool usage should plateau during repeated
work. Record the smallest free block and any allocation errors. Do not claim a
performance improvement from one sample or from emulator CPU percentages.

## Transfers and failure recovery

Use disposable copies and a dedicated test download drawer. Keep an existing
sentinel destination file and its checksum to confirm failed transfers preserve
it. Choose a temporary self-chat for uploads and delete your test messages later.
Never fill the system disk: use a dedicated expendable test volume if you choose
to test capacity limits on real hardware. Otherwise use the isolated injected
fault tests and mark hardware disk-full testing as not run.

- Queue several downloads; switch rooms while they run. Check FIFO order, live
  progress and retained destination details.
- Interrupt the network mid-download. Check the original destination is unchanged,
  the failure is useful, and an explicit retry works after reconnecting.
- Test a write-protected destination. Check the error category and original file.
- If using an expendable test volume, exhaust its free space. Record disk-full
  handling and recovery after freeing space. Do not reuse a volume holding data.
- Change server-account settings while a job is queued. It must cancel rather
  than execute with replacement account credentials.
- Cancel an active transfer, then quit. Check clean exit and no partial destination
  replacement. On reopening, uploads must not replay automatically.
- Reopen a failed transfer's Details. Confirm its destination is retained; the
  Copy path action must work for failed jobs as well as completed jobs.

## Saved text history

- Enable snapshots, visit two conversations, and check room count and disk usage.
- Delete one snapshot; the other and the server conversations must remain.
- Choose 7/30/90-day expiry or indefinite retention. Retention is checked on cache
  access. Undated legacy snapshots expire under a finite policy.
- With the server unavailable, open a saved conversation. Check the read-only
  label and that send/reaction/edit actions cannot run against cached text.
- Clear the cache and verify no snapshots remain. Disabling capture alone does
  not erase existing private snapshots.

## Result

- Passed checks:
- Failed checks with exact steps:
- Not-run checks and reason:
- Safe diagnostic/resource reports attached after review:
- Overall acceptance: pending / pass / fail
