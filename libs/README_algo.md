# Algo prebuilt library

BSS does not contain the Algo (SoC estimation) sources and does not know which
methods are inside. The simulator links a prebuilt static library and includes
one header:

| Path | Content |
|---|---|
| `libs/linux/libalgo.a` | Linux (gcc) |
| `libs/win/libalgo.a`   | Windows, Qt MinGW 64-bit kit |
| `libs/include/algo/openept_algo.h` | registry of algorithms: name + create / reset / step / destroy |
| `libs/include/algo/ALGO_VERSION`   | Algo commit the library was built from |

These files are produced by the private OpenEPT/Algo repository
(`scripts/package_bss.sh`, workflow `bss-library.yml`), which opens a pull
request here whenever the library changes. Do not edit them by hand.

## How the simulator uses it

`Processing/Simulator/AlgoRegistry` lists the library algorithms
(`OPENEPT_ALGO_Count` / `OPENEPT_ALGO_Get`) followed by the user algorithms of
`Processing/Simulator/UserAlgos/`. The Config dialog fills the Algorithm list
from it. `Algo.cpp` only calls `step()` with the measured current, the mean
current since the last run, the voltage and dt, and gets back the SoC, an
execution level (plots/log) and the execution time on the MCU (TimeTable).

## Battery parameters

The algorithms get their battery parameters from the shared data storage
(BSS-DataStorage), the same files the battery model reads: capacity,
`inputs/battery/ocv_poly_10.csv` and `inputs/battery/parameters.csv`
(`openept_algo_params_t`, filled in `SimulatorContainer::loadFiles`). Set
`ALGO_PARAMS_FROM_INPUT_FILES = false` in `SimulatorTypes.h` to use the values
built into the library instead.

The data storage folder is found in this order: environment variable
`BSS_DATA_STORAGE`, `~/BSS-DataStorage`, the former Params folder. Flags are read
from the `flags/` folder of the storage that holds the selected current.

## Adding your own algorithm

1. Copy `UserAlgos/example_cc.c`, implement `create`, `reset`, `step`,
   `level_name`, `destroy` against `openept_algo.h`.
2. Add its descriptor to `USER_ALGOS[]` in `UserAlgos/user_algos.c` and the
   file to `SOURCES` in `OpenEPT.pro`.
3. Give it flags: `Params/flags/<current>/flags_<name>.csv`, where `<name>` is
   the algorithm name in lower case with every other character replaced by `_`.
