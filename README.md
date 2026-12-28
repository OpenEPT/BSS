# Battery Software Simulator (BSS)

BSS simulates battery-powered embedded platforms running State of Charge (SoC) estimation algorithms, and runs the same algorithms on measured data: from a file or live from an OpenEPT device. It is part of the [OpenEPT GUI](https://github.com/OpenEPT/GUI) (git submodule `Source/Simulator`) and also builds as its own program.

This page is a short guide to the simulator window: what each part is, and the steps for the things you usually do with it.

* [The main window](#the-main-window)
* [Config window](#config-window)
* [Use case 1: Simulate an algorithm on a current profile](#use-case-1-simulate-an-algorithm-on-a-current-profile)
* [Use case 2: Run algorithms on a measured file](#use-case-2-run-algorithms-on-a-measured-file)
* [Use case 3: Run algorithms live on an OpenEPT device](#use-case-3-run-algorithms-live-on-an-openept-device)
* [Use case 4: Add your own algorithm](#use-case-4-add-your-own-algorithm)
* [Use case 5: Sweeps and analyses](#use-case-5-sweeps-and-analyses)
* [Comparing results](#comparing-results)
* [Where the files are](#where-the-files-are)
* [Building and developing](#building-and-developing)

Opening the simulator: in the OpenEPT GUI use **Simulator > Battery simulator...**, or start the standalone `BSS` program (see [As its own program](#as-its-own-program-app)). The standalone program has every data source except "Device (live)".

---

## The main window

![Main window](docs/img/main_window.png)

| # | Part | What it does |
|---|------|--------------|
| 1 | **Play / Stop / Pause** | Start, stop and pause a run. Pause exists only for an online simulation. |
| 2 | **Speed / mode** | In an online simulation this is the speed (1x, 2x, ...). In other runs it only shows the mode: *Offline* or *Live*. |
| 3 | **Config** | Opens the [Config window](#config-window). Every run starts here. |
| 4 | **Display settings** | Chooses which algorithms are drawn, and opens the SoC error plot. After an offline simulation, press **Apply** here to draw the results. |
| 5 | **Simulator Log** | Table with the results of every algorithm (SoC, charge, timing, errors). |
| 6 | **Plot tools** | The OpenEPT GUI plot tools, from top to bottom: zoom in, zoom out, fit to data, zoom to area, move, lock the X axis with other locked plots, save as PNG/SVG, tracking (follows the newest data). |
| 7 | **Panel buttons** | Full screen, detach/attach and close for each panel. Detached panels can be moved to another screen. |
| 8 | **Plots** | Battery current, system current, platform current, battery voltage and SoC. Which ones are shown is set in Config. Every algorithm is named with the period it runs at, e.g. `K0 @ 1 s`. Click a name in the legend to hide or show that line (a hidden line has a grey name). |
| 9 | **Log Console** | Messages of the simulator: loaded files, algorithm periods, results and errors. Read it first when something does not work. |
| 10 | **Status** | State of the run and of the configuration (green = OK). |
| 11 | **Progress** | Progress of the run, simulated time and real time spent. For a live run: device, duration and number of samples. |

---

## Config window

![Config window](docs/img/config_simulated.png)

The window opens at most as large as the screen; on a small screen the content scrolls and **Apply** stays at the bottom.

| # | Part | What it does |
|---|------|--------------|
| 1 | **Analysis** | *Online*: all algorithms run step by step and the plots grow while you watch (speed with button 2). *Offline*: every algorithm runs in its own thread as fast as possible; the results are drawn at the end. Used only by the simulated source. |
| 2 | **Initial / End SoC** | SoC at the start, and the SoC at which the run stops. |
| 3 | **Data source** | Where voltage and current come from: *Simulated* (current profile + battery model), *Measured file* or *Device (live)*. See the use cases below. |
| 4 | **Plots** | Which plots the main window shows. |
| 5 | **Input Files** | Current profile, OCV, battery parameters and noise. By default they are taken from `BSS-DataStorage` (see [Where the files are](#where-the-files-are)). Choosing a current also picks the noise file of the same name. |
| 6 | **Algorithm row** | Algorithm, platform (MCU it runs on), mode (*From File*: when the algorithm runs comes from the flags file of the current; *Fixed*: every *Period* samples), **Battery** (nominal capacity, the algorithm is told this one), **SoC error** (the algorithm starts at Initial SoC + this error) and **Health** (aged battery: the real capacity is Battery × Health, the algorithm still assumes Battery). Leave SoC error at 0 % and Health at 100 % for a normal run. |
| 7 | **Add to list** | Adds the row to the table. Add as many algorithms as you want to compare. |
| 8 | **Sweep** | Adds one row per value: the settings of the row above, with one parameter changed. See [Use case 5](#use-case-5-sweeps-and-analyses). |
| 9 | **Algorithm table** | Runs of the next simulation, with the period each one runs at (*From File*: the period of the flags files, e.g. K0 1 s, Adaptive 30 ms). *Remove selected* and *Clear all* are below it. |
| 10 | **Apply** | Saves the configuration and loads the files. The status turns green when everything loaded. |

---

## Use case 1: Simulate an algorithm on a current profile

Everything is simulated: the current profile drives the battery model, the algorithms estimate SoC, and the result is compared with the true SoC of the model.

1. Press **Config** (3).
2. **Data source**: *Simulated*. **Analysis**: *Offline* to compare algorithms quickly, *Online* to watch it run.
3. **Input Files**: pick the **Current** profile. Check that the battery files are the ones you want.
4. Add the algorithms (6, 7), for example CC, K0, K2 and Adaptive.
5. **Apply**, then **Play**.
6. Offline: when the status shows *Offline Done*, open **Display settings** (4) and press **Apply** to draw the results.
7. Open **Simulator Log** (5) for the numbers.

If Play warns about *Missing flags*: mode *From File* needs `flags/<current name>/flags_<algo>.csv`. Generate them with the command shown in the message, or switch the row to mode *Fixed*.

---

## Use case 2: Run algorithms on a measured file

The algorithms get the measured voltage and current from a file, the same way they would get them from a device. No battery model is used.

![Config: measured file](docs/img/config_measured_file.png)

1. **Config** > **Data source**: *Measured file* (1), then **Browse...** and pick the file. Two formats are accepted:
   * an OpenEPT GUI recording (`Voltage,VolTime,Current,CurTime`),
   * a dataset (`time_s,i_A,v_V,soc_true,...`). With `soc_true` the plot also shows the reference SoC, and the log gets RMSE, MAE, max error and bias.
2. **Invert current sign** (2) if your recording has discharge as negative current (the algorithms expect discharge > 0).
3. Add the algorithms (3). With mode *From File* each algorithm keeps its usual period (CC every 10 ms, Adaptive 30 ms, K0 1 s, K2 100 s); use *Fixed* to set your own.
4. **Apply**, then **Play**. The whole file runs at once.

![Measured file result](docs/img/main_measured_file.png)

1. The mode shows *Offline*.
2. SoC of every algorithm, and the reference SoC (dashed) when the file has one.
3. The log shows the result of every algorithm. The results are also written to `outputs/<date>_<file>/measured_results.csv`.

---

## Use case 3: Run algorithms live on an OpenEPT device

The simulator takes the voltage and current samples that the OpenEPT GUI receives from a device, while you measure. Available only inside the OpenEPT GUI.

![Config: device live](docs/img/config_device_live.png)

1. In the OpenEPT GUI connect the device and open its window. Voltage and current both arrive only in **cumulative consumption** mode, so set that in the device window.
2. Simulator **Config** > **Data source**: *Device (live)* (1), and pick the device from the list. Only devices that are connected in the GUI are listed.
3. **Invert current sign** (2) if needed, and add the algorithms (3).
4. **Apply**, then **Play**. Start the acquisition in the device window. You can also start it first; the simulator joins the running stream.
5. **Stop** ends the run. The results go to the log and to `outputs/<date>_live_<device>/measured_results.csv`.

![Device live](docs/img/main_device_live.png)

1. The mode shows *Live*.
2. The SoC of every algorithm grows with the incoming samples. There is no reference SoC live.
3. Device, duration and number of received samples.

If the acquisition is restarted in the device window, the simulator continues from where it was. If the device is no longer connected when you press Play, a message asks you to pick another one in Config.

---

## Use case 4: Add your own algorithm

The library algorithms (CC, K0, K2, Adaptive, ...) come as a prebuilt library (`libs/`). Your own algorithms are plain C files in `core/algo/UserAlgos/`.

1. Copy `core/algo/UserAlgos/example_cc.c` to a new file and rename the functions and the descriptor. It shows everything an algorithm needs: state, `create`, `reset`, `step`, `level_name`, `destroy`.
2. Register the descriptor in `core/algo/UserAlgos/user_algos.c`.
3. Add the new `.c` file to `simulator.pri` (next to `example_cc.c`).
4. Build. The algorithm appears in the **Algorithm** list in Config, next to the library ones, and works with all three data sources.

`step()` gets current (A), average current since the last run (A), voltage (V) and time step (s), and returns SoC and the level. Details are in `libs/README_algo.md`.

---

## Use case 5: Sweeps and analyses

A sweep runs the same algorithm several times with one parameter changed, and the **Sweep** tab of the Simulator Log compares the runs.

1. Press **Config** (3). Set up the row as for one run (6): algorithm, platform, mode, battery.
2. In **Sweep** (8) pick the parameter and type the values, separated by commas:

| Sweep | Values | What it shows |
|-------|--------|---------------|
| Period [samples] | `1, 10, 100, 1000` (1 sample = 10 ms) | How often the algorithm must run: error against the time it costs. Sets the mode to *Fixed*. |
| Platform | `ESP32, NXP, STM32, NRF` | What running on each MCU costs. |
| Battery [mAh] | `457, 1000, 2000` | The same profile on a smaller or larger battery. |
| Initial SoC error [%] | `-20, -10, -5, 0` | Wrong start: the algorithm starts at Initial SoC + error. Shows whether and how fast it corrects itself. |
| Battery health [%] | `100, 90, 80, 70` | Aged battery: the real capacity drops, the algorithm still assumes the nominal Battery capacity. |

3. **Add sweep** adds one row per value. Press it again for the next algorithm, or for a second parameter. The rows get the parameters in their names (`K0 @ 1 s, SoC -10 %`) and in their output files (`K0_ESP32_S-10.csv`; `T` period, `C` capacity, `S` SoC error, `H` health). More than 40 runs asks before adding them.
4. **Apply**, **Play**, then open **Simulator Log** (5) and the **Sweep** tab.

![Sweep: period](docs/img/sweep_period.png)

1. The **Sweep** tab is next to *Comparison* whenever there is more than one run.
2. One line per run: its parameters, the SoC error (RMSE, MAE, max, bias), the time until it converged and what the algorithm cost. **Copy table** copies it.
3. The error against the swept parameter, one line per algorithm. The period is on a log axis.
4. **Accuracy vs cost**: error against *Algo time cost* (operating time the algorithm takes from the battery). Bottom left is best: accurate and cheap.

**Wrong initial SoC.** With an initial SoC error sweep, plot 4 shows the convergence time instead: the time after which |algorithm SoC − reference SoC| stays within 2 % until the end. *never* means it did not get there within the run.

![Sweep: initial SoC error](docs/img/sweep_soc_error.png)

**Aged battery.** The battery model uses Battery × Health, the algorithm Battery. The error grows with the run, as the algorithm counts charge against a capacity the battery no longer has.

![Sweep: battery health](docs/img/sweep_health.png)

On a **measured file** or a **device**, the battery is what it is: Health is not used, Battery is the capacity the algorithm is told, and the SoC error starts the algorithm away from the reference SoC of the file. Without a reference SoC in the file there are no errors, only the table. Platform is not used either, and plot 4 shows the number of executions instead of the time cost.

An Initial SoC + error above 100 % (or below 0 %) is limited to 100 % (0 %). Start lower than 100 % to try positive errors; the Log Console says when a row is limited.

---

## Comparing results

![Display settings](docs/img/display_settings.png)

1. Algorithms drawn in the plots. Uncheck one to hide it.
2. Select all / none.
3. Opens a separate plot with the SoC error (algorithm SoC minus battery SoC) of every algorithm.
4. **Apply** redraws the plots.

![Simulator Log](docs/img/simulator_log.png)

1. *Comparison* puts all algorithms side by side, *Sweep* lists the runs with their parameters (see [Use case 5](#use-case-5-sweeps-and-analyses)). Every run also has its own tab.
2. SoC, voltage, current, charge, timing and errors of the run.
3. **Copy table** copies the table, ready to paste into a spreadsheet.

---

## Where the files are

The simulator reads and writes in **BSS-DataStorage**, found in this order:

1. the environment variable `BSS_DATA_STORAGE`,
2. `~/BSS-DataStorage`.

| Folder | Content |
|--------|---------|
| `inputs/current/` | Current profiles |
| `inputs/battery/` | OCV, OCV polynomial and battery parameters |
| `inputs/noise/` | Noise, one file per current profile |
| `flags/<current name>/` | When each algorithm runs (mode *From File*) |
| `outputs/<date>_<name>/` | Results of every run |

In Qt Creator the environment variable goes in **Projects > Run > Environment**.

---

## Building and developing

### Repository layout

```
docs/img/                screenshots used in this README
simulator.pri            the simulator as a qmake module: the one list of its files
app/BSS.pro              the simulator as its own program (main.cpp)
core/                    backend, no windows: SimulatorContainer (runs a simulation), SimulatorTypes
  battery/               BatteryModel, VoltageEstimator, SocReference
  platform/              PlatformCurrent, BatteryCurrentGenerator, TimeTable (what running the algorithm costs)
  input/                 SimulatorInputProcessing (CSV inputs), NoiseGenerator
  algo/                  Algo, AlgoRegistry (libalgo), UserAlgos/ (your own algorithms)
  measured/              MeasurementFile, MeasuredAlgoRunner (algorithms on measured data, file or live)
ui/                      frontend: SimulatorWindow, SimPlot (GUI Plot + simulator extras), LogConsole, DockTitleBar
resources/               simulator icons (resources/simulator.qrc, served as :/simulator/...)
libs/                    prebuilt Algo library (openept_algo.h + libalgo.a)
```

### As its own program (app/)

The plots, QCustomPlot and the plot icons are the OpenEPT GUI's (see "Display components"), so the program needs a checkout of [OpenEPT/GUI](https://github.com/OpenEPT/GUI). `app/BSS.pro` finds it, first one wins:

1. `qmake OPENEPT_GUI=/path/to/GUI` (in Qt Creator: Projects > Build > qmake > Additional arguments)
2. the environment variable `OPENEPT_GUI`
3. BSS checked out as the GUI submodule (`GUI/Source/Simulator`)
4. a GUI checkout next to BSS, named `GUI` or `OpenEPT-GUI`

```
git clone https://github.com/OpenEPT/GUI
git clone https://github.com/OpenEPT/BSS
cd BSS && qmake app/BSS.pro && make && ./BSS
```

The simulator window opens directly. All data sources except "Device (live)" are available.

### Inside the OpenEPT GUI

The OpenEPT GUI includes this repository as the git submodule `Source/Simulator` and builds it with `include(Simulator/simulator.pri)`; it opens from the GUI's Simulator menu, where the live device source is also available.

### Display components

The simulator draws with the OpenEPT GUI's display components, not copies of them: the GUI `Plot` (`Source/Windows/Plot/plot.h` in the GUI), QCustomPlot (`Source/Chart`) and the plot icons (`images/NewSet` in the GUI's `resource.qrc`). `SimPlot` derives from `Plot` and only adds what the simulator needs on top (several named line graphs, live append with one replot per refresh, level of detail for long runs). A change to the GUI's plot, its style or its tools shows up in the simulator with the next build.

### Adding to the simulator

New modules go to the matching folder in `core/` (a new algorithm to `core/algo/UserAlgos/`), new windows and dialogs to `ui/`, and every new file is listed once in `simulator.pri`. Apart from the display components above, simulator code does not use OpenEPT GUI classes (Device, DataProcessing, ...); what the GUI provides at run time comes in through functions such as `SimulatorWnd::setLiveSourceProvider()`.
