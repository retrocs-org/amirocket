# Native screenshots

Website images are captured from AmiRocket's actual ReAction interface running
inside AmigaOS 3.2 on the Amiga Workbench emulator (68060 profile). They are not
HTML mockups. Workspace names and conversations are deterministic sample data;
no account, credentials or network connection is used.

Captions, asset filenames and native window titles omit the application version.
Screenshots illustrate the interface rather than guaranteeing feature availability
in every installed release. Capture dates and test provenance belong in this
document, not image overlays. The website labels development interface examples.

The fixture in `tools/screenshots.c` includes the application's GUI renderer and
uses its real room tree, message layout, themes and Preferences panels. It does
not demonstrate a live connection to a Rocket.Chat server. The second workspace
is intentionally offline to show that sidebar state.

To reproduce, wait for other emulator sessions to close, then run from the root:

```sh
make build/amiga/AmiRocket-Screenshots
mkdir -p work/screenshots
"/Applications/Amiga Workbench.app/Contents/MacOS/AmigaWorkbench" \
  --workbench latest --mount "AmiRocket:$PWD/build/amiga" \
  --mount "Shots:$PWD/work/screenshots" \
  --mount "Samples:$PWD/public-web/assets" \
  --test qa/screenshots.json --output /tmp/amirocket-screenshots-unique
```

The runner copies guest mounts into its disposable profile. Captures are PPMs in
`profile/Installations/workbench-3.2.3/CPUs/68060/TestShared/Shots` under the output
directory. Convert them losslessly to PNG (for example with `sips -s format png`)
and place them in `public-web/assets/screenshots`. No retouching, recolouring or
compositing is applied. Captures include the native window border and title bar. The fixture uses
version-free screen titles, synthetic transfer progress and two RAM-only saved
conversation snapshots. It captures transfer manager, saved conversations and
notification controls in addition to the chat, General and Plugins panes.
Saved-history, search and thread capture hooks exist only with AR_WEBSITE_SCREENSHOTS; they do
not change the installed client. Never capture a private account for this gallery.
Run `python3 public-web/prepare.py` to update the served site.

Latest capture: 3 December 2026, disposable AmigaOS 3.2.3 / emulated 68060 profile.
The capture set also covers writing a multiline draft, attachment cards with a
local image thumbnail, search results and surrounding context, and thread actions.
The full gallery uses nineteen captures without application versions.
The refresh includes the cleaned room/composer toolbars, attachment
links and cloud downloads, download tabs, full-width profile details, narrow profiles, workspace
emoji, theme editing and Classic Blue. The latest refresh includes drawn sidebar
disclosure icons, group unread totals, search match highlighting and resizable
member/profile panels. It also shows compact attachment cards, the explicit
Send control, local notification pause choices and the optional large toolbar
with a native keyboard focus outline.
Search and thread responses are supplied to the actual native handlers from
deterministic fixtures; no message is sent. The attachment uses the project
rocket icon loaded from the Samples mount through installed picture datatypes.
The notification capture shows automatic AmiNotis detection enabled and message
previews disabled, matching the defaults.

The attachment refresh uses outlined cards on the chat background, with the
page icon and extension in a left column. Filename and size are centered vertically; inline buttons are replaced by
file links and image cloud icons. Native checks cover transparent card interiors,
clipped centered labels and distinct image-viewer/cloud-download targets.

The 3 December 2026 refresh was captured in the isolated native screenshot run
from the current attachment implementation. All nineteen PNGs were regenerated
from native PPM output; unchanged views remain byte-identical. The gallery now
provides category filters and a modal full-size viewer, with ordinary image links
and all categories available when JavaScript is disabled.
