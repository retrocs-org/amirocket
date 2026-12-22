<p align="center">
  <img src="assets/icon/normal.png" alt="AmiRocket logo" width="92" height="92">
</p>

# AmiRocket

A native **Rocket.Chat client for AmigaOS 3.2**, built with ReAction.
Bring your workspaces, channels and private conversations to Workbench.

[Website](https://amirocket.retrocs.org) · [Downloads](https://github.com/retrocs-org/amirocket/releases) · [Report an issue](https://github.com/retrocs-org/amirocket/issues)

## Features

- Multiple workspaces, channels and direct messages.
- Realtime updates, search, threads, reactions and unread indicators.
- Image previews, an image viewer and attachment downloads.
- Custom themes, a theme editor, plugins and ARexx integration.

## Requirements

AmigaOS 3.2, a 68020 or newer processor, a `bsdsocket.library` TCP/IP stack
and **AmiSSL 5.1+** for HTTPS. Image previews use installed picture datatypes.

## Getting started

1. Download and extract the latest release, then open **Install**.
2. Add your workspace in **AmiRocketPrefs**.
3. Launch **AmiRocket** and connect.

**Enter** sends a message; **Shift+Enter** adds a new line. **Amiga+Enter** also sends.
The full manual is included with the application.

## Building

With an Amiga cross-compiler and SDK installed:

```sh
make amiga AMIGA_PREFIX=/path/to/toolchain BUILDS_DIR="$PWD/work/native/AmiRocket"
```

See [build and test instructions](docs/BUILDING.md), the [plugin SDK](sdk/README.md)
and [theme format](sdk/themes/README.md).

## Support

Visit [Support & FAQ](https://amirocket.retrocs.org/#support), check the
[known issues](docs/KNOWN-ISSUES.md), or open a GitHub issue with your version,
system details and steps to reproduce the problem.

See the [changelog](CHANGELOG.md) for development changes.

## Licence

[GPL-3.0-or-later](LICENSE). Third-party notices are listed in [COPYRIGHT](COPYRIGHT).
