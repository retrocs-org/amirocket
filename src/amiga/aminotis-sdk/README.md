# AmiNotis SDK snapshot

The three SDK files in this directory are copied verbatim from the user-provided
AmiNotis/SDK checkout on 30 November 2026, at the user's explicit request to use
that SDK. `aminotis_wire.h` is the SDK's own queue/ownership contract.

The adapter uses asynchronous `an_submit` / `an_receive`; it never calls the
synchronous `an_call` wrapper from the GUI. The service is optional and must be
started independently. No service binary or service settings are bundled.
Update these three files together when adopting another compatible SDK revision.

Imported file SHA-256 values:

- aminotis.c: `14d370003ccb6fb694f94b5ba97076abaab9e49148e6f7482fec554eb0224bc7`
- aminotis.h: `26eb5dd69e4fd32ec99557b827e86e2fec10ba7c1ab5eaf81095b410ec3e874d`
- aminotis_wire.h: `6218db306919d75109b04932825acf5a2cd0fa1a8db6ddefda1e9494da1b93b1`
