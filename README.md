# Jet Force Gemini

Nintendo 64 · Matching decompilation · [Build](#build) · [recomp.fyi](.recomp.json)

**All three retail releases rebuild byte for byte.** The USA and European versions of *Jet Force Gemini* and the Japanese release, *Star Twins*, each have 100% of their CPU code matched in C and reviewed MIPS assembly.

![USA CPU progress. All 2,897 ranges match. Green shows 2,783 C ranges and blue shows 114 reviewed MIPS ranges.](progress.svg)

| Release | CPU ranges | C bytes | MIPS bytes | Matched bytes | Fallback bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| USA · Jet Force Gemini | 2,897 / 2,897 | 1,469,184 | 27,120 | 1,496,304 | 0 |
| Europe · Jet Force Gemini | 2,920 / 2,920 | 1,472,816 | 27,120 | 1,499,936 | 0 |
| Japan · Star Twins | 2,925 / 2,925 | 1,469,840 | 27,136 | 1,496,976 | 0 |

Each block in the USA map represents a CPU code range. Green marks compiled C and blue marks reviewed MIPS assembly. Larger blocks generally contain more code. The smallest blocks are enlarged for visibility.

The totals cover the game, its overlays and the linked SDK code. Each build also compares the full cartridge, including boot data, game assets, linker fill and RSP microcode. Those bytes are outside the CPU totals.

## Build

Use Ubuntu 24.04 on x86-64 Linux or WSL 2. Run the commands from the project root in a path without spaces. Both the project and the system temporary directory must allow execution.

### Install the tools

```sh
sudo apt update
sudo apt install make binutils-mips-linux-gnu python3 python3-venv wget ca-certificates
make setup
```

Setup creates a Python environment, installs the [dependencies](requirements.txt) and checks the [IDO 5.3 compiler](https://github.com/decompals/ido-static-recomp/releases/tag/v1.2) download against its SHA-256. The build runs offline after setup.

### Supply the SDK and cartridges

Use an authorized local source tree compatible with [Jet-Force-Gemini revision `76f5dda`](https://github.com/Ryan-Myers/Jet-Force-Gemini/tree/76f5ddadbebfdcf266748d6e065b0462b148e156). Replace the example path with the directory containing `include/` and `libultra/`. The importer verifies 263 SDK files against the [manifest](tools/sdk_inputs.json) before installing them locally.

```sh
python3 tools/import_sdk.py /path/to/Jet-Force-Gemini
```

Place your own 32 MiB big-endian cartridge dumps in `baseroms/`. The European and Japanese builds also need the USA dump to identify RunLink symbols.

| Cartridge | Local path | SHA-1 |
| --- | --- | --- |
| USA | `baseroms/baserom.us.z64` | `493ced9008dbe932d6e91179b68e8630cf23a023` |
| Europe | `baseroms/baserom.pal.z64` | `50651c4e0c46332f7f0b45870263f0a8b9a49602` |
| Japan | `baseroms/baserom.jpn.z64` | `15099233760b36e7afad7da36b9464da1512c4b1` |

### Rebuild

```sh
make -j8 all
```

For one release, run `make -j8 us`, `make pal` or `make jpn`. Each target compares its output with your original dump. The resulting files are `build/jfg.us.z64`, `build/jfg.pal.z64` and `build/jfg.jpn.z64`.

## Credits

This independent project builds on the code, symbols, tools and matching work of [Ryan-Myers and the Jet Force Gemini contributors](https://github.com/Ryan-Myers/Jet-Force-Gemini). We used AI to help reconstruct code, check matches and write documentation. The original project declines AI-sourced contributions. Please keep this work separate from its contribution process.

Cartridge dumps, extracted assets and SDK inputs stay local. Where original function names were unavailable, the project uses descriptive names based on the code.
