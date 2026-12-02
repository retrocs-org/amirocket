# Theme SDK

All bundled and third-party themes use `.artheme`, an ASCII text format. Start
with `example.artheme`, which uses the Classic AmigaOS palette. The format is
non-executable, versioned and limited to 4096 bytes. IDs contain 1–31 lowercase
letters, digits, hyphens or underscores; names contain 1–63 printable ASCII
characters. Bundled IDs are reserved by the import/editor UI: choose a new ID.

The first non-comment line is `AmiRocket-Theme 1`. Include `id`, `name`, `mode`
(`palette` or `system`) and every one of the 16 colour roles shown in the example.
Colours use six hexadecimal RGB digits, with an optional `#`. `;` starts a
whole-line comment. Unknown fields, duplicate keys, missing colours and future
format versions are rejected. `system` uses the real Workbench colours;
`palette` uses the listed colours. Enable “Theme on its own screen” for the
palette to colour the native screen chrome as well as conversation content.

Roles map to background/text, 3D shine/shadow, accent/accent text, highlights,
screen-bar colours, selected surfaces, secondary text and four avatar colours.
Use readable background/text and accent/accent-text contrast. Classic AmigaOS
and High Contrast are useful starting points for accessibility.

Validate and package on the host:

```
python3 tools/package-extension.py --theme themes/example.artheme --check
python3 tools/package-extension.py --theme themes/example.artheme --license MY-LICENSE --output my-theme.zip
```

To import: extract the ZIP, open **AmiRocketPrefs → Appearance → Import**, and
select the `.artheme`. Choose **Use** for the session or **Save** for persistence.
Importing installs a validated file in the application’s shared `Themes` drawer.
The editor’s **Save as new** writes exactly this same format. **Export** writes a
self-contained `.artheme` you can share or package with your license.

The bundled `kick13` palette is shown as **Classic AmigaOS Blue (Kickstart 1.3)**: deep navy background (`#000020`), blue controls/selections (`#0055AA`), white text (`#FFFFFF`) and orange highlights (`#FF8A00`), sampled from the supplied early Preferences reference. Clone it in the editor for an Amiga 1.x starting point. The separate `classic` palette provides the later grey AmigaOS look.
