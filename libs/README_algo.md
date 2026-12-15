# Algo prebuilt library

BSS does not contain the Algo (SoC estimation) sources. The simulator links a
prebuilt static library and includes only the public headers it needs:

| Path | Content |
|---|---|
| `libs/linux/libalgo.a` | Linux (gcc) |
| `libs/win/libalgo.a`   | Windows, Qt MinGW 64-bit kit |
| `libs/include/algo/`   | public headers; `ALGO_VERSION` = Algo commit |

These files are produced by the private OpenEPT/Algo repository
(`scripts/package_bss.sh`, workflow `bss-library.yml`), which opens a pull
request here whenever the library changes. Do not edit them by hand.
