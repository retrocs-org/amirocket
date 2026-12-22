# Building AmiRocket

## Native Amiga client

The project uses the AmigaPorts `m68k-amigaos-gcc` toolchain with AmigaOS
NDK/ReAction headers and libraries, AmiSSL SDK headers and the `-noixemul` runtime.
The default CPU target is 68020. Development builds use macOS.

```sh
git clone https://github.com/retrocs-org/amirocket.git
cd amirocket
make amiga \
  AMIGA_PREFIX=/path/to/m68k-amigaos-gcc \
  BUILDS_DIR="$PWD/work/native/AmiRocket"
```

Replace the toolchain path with your installation. Its compiler is expected at
`bin/m68k-amigaos-gcc`. Alternatively, pass `AMIGA_CC=/path/to/bin/m68k-amigaos-gcc`.
Without an override, the Makefile uses
`~/Development/tools/amiga/m68k-amigaos-gcc-16.2`.

The output is in `build/amiga`, including AmiRocket, AmiRocketPrefs, plugins,
themes, icons and sounds. Keep these resources together when copying to an
Amiga or emulator. `BUILDS_DIR` controls optional developer staging; its default
is `~/Development/builds/AmiRocket`.

Use `AMIGA_CPU=-m68040` or `-m68060` for a CPU-specific build. Run `make clean`
before changing compiler or CPU options so old objects are not reused.
Icons, emoji data and sounds are committed; a normal build does not regenerate them.

For a complete 68020 rebuild with provenance recording, install Python 3 and run:

```sh
AMIGA_CC=/path/to/bin/m68k-amigaos-gcc sh scripts/build-amiga.sh
```

For installer archives, source packages and publication, see
[the release workflow](RELEASING.md).

## Host tests

The portable core builds on macOS and Linux with a host C compiler, Python 3
and OpenSSL development files. The Makefile uses `pkg-config` or Homebrew's
`openssl@3` to locate OpenSSL.

```sh
make host
make test
```

These run portable core and mock-server checks. They do not replace native UI testing.

## Native emulator checks

The Makefile targets use `/Applications/Amiga Workbench.app` from AmigaMac:

```sh
make qa-selftest
make qa-gui
```

Results are written under `qa-results/`. Use isolated test sessions and leave
any existing emulator session untouched. `make qa-probe` additionally needs
network access and checks DNS, TCP and verified TLS against the configured
public probe target.

See [validation results](testing/VALIDATION-SUMMARY.md) and the
[real-hardware checklist](testing/REAL-HARDWARE.md) for coverage and limits.
