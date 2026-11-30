# Confirmed limitations

This describes AmiRocket 0.3. These are scoped limitations with
workarounds, not a list of speculative defects or already-resolved bugs.

## Image previews

Inline preview decoding requires a suitable picture datatype. Normal preview
limits are 2 MiB encoded and one million pixels; low-memory mode is stricter.
Compressed size alone cannot predict decoded memory use. Original images are
opened externally by default and remain subject to the viewer's memory limits.
Use server thumbnails, Open with an external viewer, or Save the original.
See README.md, "Full-size images open externally by default" and "Image previews",
and the Images section of docs/AmiRocket.guide. Those files ship with the client.

## Saved history

Saved history is optional, account-separated, partial and read only. It retains
up to 12 recent text messages per snapshot and up to 64 room snapshots; it does
not archive attachments. Expiry is checked when the cache is accessed, rather
than by a background system service. Undated records expire under finite expiry.
Reconnect and refresh before sending or relying on a snapshot as current.
See the saved-history controls in docs/AmiRocket.guide and the development
validation summary for cache deletion, expiry and read-only checks.

## Unconfirmed uploads

If a connection drops after upload bytes are sent, a missing successful reply
cannot establish whether the file reached the conversation. Uploads are not
automatically retried. Check the conversation before uploading again.
Download retries are explicit and retain their destination; this does not make
an upload retry safe. See the transfer section of docs/AmiRocket.guide and the
transfer checks recorded in the development validation summary.

## Server capabilities

Search, threads, reactions, editing and deletion depend on endpoint support,
account permissions and room-specific policy. Capability observations cache
actual results rather than probing every endpoint. A previous success does not
guarantee a later action or another room. Review Diagnostics and the capability
report, and ask the server administrator to check the reported status.
See docs/REALTIME-VALIDATION.md for the server-check procedure.

## Reporting

No public issue IDs are invented for these limitations. The website links to
these confirmed reports and the reproduction procedures. New reproducible bugs
can be filed at https://github.com/retrocs-org/amirocket/issues/new?template=bug_report.md
with the client build, environment and safe diagnostics; omit credentials.
