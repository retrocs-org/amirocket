# Standard emoji assets

`make emoji` (Python with Pillow) regenerates the core Unicode matcher and
packed native bitmaps entirely offline. Generated files are committed, so
ordinary application builds need no Pillow or downloads.

Coverage is Unicode Emoji 17.0: 3,953 emoji and components; all 5,225 sequences
in the official emoji-test.txt, including presentation variants. A UTF-8 byte
trie matches the longest sequence. A three-byte internal marker carries a
14-bit index without introducing NUL, space or newline bytes. It is never
sent to a server; outgoing messages retain their original UTF-8.

Existing original artwork remains at its original indices. Additional artwork
comes from the pinned Twemoji 17.0.3 archive. Five font-matched sizes (8, 10,
12, 14 and 16 pixels) share a 16-colour palette; two pixels fit in each byte.
The 1,502,140 bytes of packed bitmap data use a single 256-byte decode buffer.
No per-message bitmap allocations or image downloads are needed.

`data/sources.json` records input URLs and SHA-256 hashes. The generator fails
on missing artwork or mismatched inputs. Unicode and upstream artwork/metadata
licenses are included under the repository licenses directory and installed
with the client. Never substitute unlicensed assets.

Run `python3 tests/test_emoji.py` for all official sequence matches, marker
round trips, shortcode aliases, skin tones and malformed-input checks. Native
GUI QA validates every bitmap at every size and extended-index measurement.
Server-specific custom emoji are outside this standard Unicode set.

Legacy shortcode compatibility also uses the pinned GitHub gemoji catalogue in `data/gemoji.json` (MIT; see `licenses/Gemoji-MIT.txt`). Its aliases take precedence over generated Unicode-name aliases, and every canonical picker name is checked against its own image.

Rocket.Chat desktop embeds the workspace web client. Its native emoji generator uses JoyPixels shortcodes with Emojibase fallback; `joypixels.json` and `emojibase.json` are pinned from emojibase-data 18.0.0 (MIT), with Rocket.Chat’s legacy backfill in `legacyEmojioneMap.ts`. These mappings take precedence over other alias datasets. Unicode categories also come from the pinned emoji-test.txt. Tests validate every supported mapping, canonical insertion, category pagination and custom alias search.
