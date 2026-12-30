# eApp SDK

The SDK for games and apps that run on an iPod Classic under RepriseOS. The Homebrew extension lists the packages under Extras. An app runs on Apple's own eApp host. The calls in `eapp_reprise.h` also need RepriseOS, and an app that uses them is [marked as RepriseOS-only](docs/reprise.md).

The licences are [LICENSE-MIT](LICENSE-MIT) and [COPYING](COPYING). [NOTICE](NOTICE) lists the sources.

The [profiling markers](docs/reprise.md#optional-profiling-on-the-stock-host) in `eapp_profile.h` also work on the stock host. They report only when a recorder is attached.

## Layout

| Path | Contents |
|---|---|
| the root | The headers an app includes (`eapp.h` and the `eapp_*.h` beside it), `eapp.mk`, and `eapp-pack` with its Python modules `eapp_package.py`, `firmware_constants.py` and `credits.py`, which writes the Notice and Licence pages from an app's `credits.toml` |
| `licences/` | The licence texts `credits.py` puts on the Licence page, byte copies of the RVX SDK's `licences/` |
| `runtime/` | The runtime linked into every image: startup, import list, host calls, drawing |
| `include/` | The Khronos OpenGL ES 1.1 headers |
| `firmware/` | The firmware symbols header: host interface ids, types and image limits. `reversing.lock` names the [RepriseOS/reversing](https://github.com/RepriseOS/reversing) commit it comes from |
| `tools/` | `firmware_symbols.py`, which checks the header against that commit and copies the header of another commit |
| `examples/` | Example apps |
| `tests/` | Checks that run on the computer: the runtime against host stand-ins, and `eapp-pack`. `tests/device/` holds apps that run checks on an iPod |
| `docs/` | How to write and package an app |

## Build

Download the tarball and SHA256SUMS from [Releases](https://github.com/RepriseOS/eapp-sdk/releases).
Run `sha256sum -c SHA256SUMS` in the download directory and extract the archive.
Alternatively, clone `https://github.com/RepriseOS/eapp-sdk.git`.
Run the commands below from the SDK root. A firmware checkout is unnecessary.

Building an app requires GNU make, Python 3.11 or newer and Rockbox's `arm-elf-eabi-` GCC 9.5.0. An app's Makefile includes `$(SDK)/eapp.mk` from this checkout.

Running `tests/run.py` also requires a C compiler with AddressSanitizer. `HOST_CC` names it, `cc` by default.

```sh
make -C examples/hello CROSS_COMPILE=/path/to/arm-elf-eabi-
python3 tests/run.py
```

## Versions

`EAPP_SDK_MAJOR` and `EAPP_SDK_MINOR` in `eapp.h` are the SDK version an app builds against.

The target is Apple firmware 2.0.5. SDK tags use `vMAJOR.MINOR.PATCH`,
where the first two numbers match the header. Patch releases keep the same API.
Pushing a version tag runs the host tests and builds all examples from the
archive before drafting a release. Run `bash .github/archive.sh v2.32.0`
with the compiler on PATH to check an archive locally at that version.

## Documentation

[docs/](docs/README.md) covers writing, building and packaging an app.

## License

The headers, `runtime/` and `examples/` are MIT (LICENSE-MIT); an app that links the runtime ships a copy. `eapp-pack` puts the MIT text and the runtime's copyright line in `COPYING`. `eapp.mk`, `eapp-pack`, `eapp_package.py`, `firmware_constants.py`, `credits.py`, `tests/`, `tools/` and the symbols header in `firmware/` are GPL-3.0-only (COPYING). NOTICE lists what the repository contains.
