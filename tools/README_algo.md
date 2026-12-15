# Algo prebuilt library

BSS does not contain the Algo (SoC estimation) sources. The simulator links a
prebuilt static library and includes only the public headers it needs:

| Path | Content |
|---|---|
| `libs/linux/libalgo.a` | Linux (gcc) build of `openept_bsalgo` |
| `libs/win/libalgo.a`   | Windows build for the Qt MinGW 64-bit kit |
| `libs/include/algo/`   | public headers (state structs, Init/Step API, configs) |
| `libs/include/algo/ALGO_VERSION` | Algo commit the library was built from |

## Rebuild after a change in Algo

```
git clone -b feature/cmake https://github.com/OpenEPT/Algo.git ../Algo   # private repo
tools/make_algo_lib.sh ../Algo linux
tools/make_algo_lib.sh ../Algo win      # from Linux needs x86_64-w64-mingw32-gcc
git add libs/linux/libalgo.a libs/win/libalgo.a libs/include/algo
```

The header list is `tools/algo_public_headers.txt`. If `Algo.h`/`Algo.cpp`
start using another Algo header, add it there.
