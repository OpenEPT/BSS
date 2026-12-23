# BSS User Guide

A short guide to the Battery Software Simulator window: what each part is, and the steps for the four things you usually do with it.

* [The main window](#the-main-window)
* [Config window](#config-window)
* [Use case 1: Simulate an algorithm on a current profile](#use-case-1-simulate-an-algorithm-on-a-current-profile)
* [Use case 2: Run algorithms on a measured file](#use-case-2-run-algorithms-on-a-measured-file)
* [Use case 3: Run algorithms live on an OpenEPT device](#use-case-3-run-algorithms-live-on-an-openept-device)
* [Use case 4: Add your own algorithm](#use-case-4-add-your-own-algorithm)
* [Comparing results](#comparing-results)
* [Where the files are](#where-the-files-are)

Opening the simulator: in the OpenEPT GUI use **Simulator > Battery simulator...**, or start the standalone `BSS` program (see the README, "As its own program"). The standalone program has every data source except "Device (live)".

---

## The main window

![Main window](img/main_window.png)

| # | Part | What it does |
|---|------|--------------|
| 1 | **Play / Stop / Pause** | Start, stop and pause a run. Pause exists only for an online simulation. |
| 2 | **Speed / mode** | In an online simulation this is the speed (1x, 2x, ...). In other runs it only shows the mode: *Offline* or *Live*. |
| 3 | **Config** | Opens the [Config window](#config-window). Every run starts here. |
| 4 | **Display settings** | Chooses which algorithms are drawn, and opens the SoC error plot. After an offline simulation, press **Apply** here to draw the results. |
| 5 | **Simulator Log** | Table with the results of every algorithm (SoC, charge, timing, errors). |
| 6 | **Plot tools** | The OpenEPT GUI plot tools, from top to bottom: zoom in, zoom out, fit to data, zoom to area, move, lock the X axis with other locked plots, save as PNG/SVG, tracking (follows the newest data). |
| 7 | **Panel buttons** | Full screen, detach/attach and close for each panel. Detached panels can be moved to another screen. |
| 8 | **Plots** | Battery current, system current, platform current, battery voltage and SoC. Which ones are shown is set in Config. |
| 9 | **Log Console** | Messages of the simulator: loaded files, algorithm periods, results and errors. Read it first when something does not work. |
| 10 | **Status** | State of the run and of the configuration (green = OK). |
| 11 | **Progress** | Progress of the run, simulated time and real time spent. For a live run: device, duration and number of samples. |

---

## Config window

![Config window](img/config_simulated.png)

| # | Part | What it does |
|---|------|--------------|
| 1 | **Analysis** | *Online*: all algorithms run step by step and the plots grow while you watch (speed with button 2). *Offline*: every algorithm runs in its own thread as fast as possible; the results are drawn at the end. Used only by the simulated source. |
| 2 | **Initial / End SoC** | SoC at the start, and the SoC at which the run stops. |
| 3 | **Data source** | Where voltage and current come from: *Simulated* (current profile + battery model), *Measured file* or *Device (live)*. See the use cases below. |
| 4 | **Plots** | Which plots the main window shows. |
| 5 | **Input Files** | Current profile, OCV, battery parameters and noise. By default they are taken from `BSS-DataStorage` (see [Where the files are](#where-the-files-are)). Choosing a current also picks the noise file of the same name. |
| 6 | **Algorithm row** | Algorithm, platform (MCU it runs on), mode (*From File*: when the algorithm runs comes from the flags file of the current; *Fixed*: every *Period* samples) and battery capacity. |
| 7 | **Add to list** | Adds the row to the table. Add as many algorithms as you want to compare. |
| 8 | **Algorithm table** | Algorithms of the next run. *Remove selected* and *Clear all* are below it. |
| 9 | **Apply** | Saves the configuration and loads the files. The status turns green when everything loaded. |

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

![Config: measured file](img/config_measured_file.png)

1. **Config** > **Data source**: *Measured file* (1), then **Browse...** and pick the file. Two formats are accepted:
   * an OpenEPT GUI recording (`Voltage,VolTime,Current,CurTime`),
   * a dataset (`time_s,i_A,v_V,soc_true,...`). With `soc_true` the plot also shows the reference SoC, and the log gets RMSE, MAE, max error and bias.
2. **Invert current sign** (2) if your recording has discharge as negative current (the algorithms expect discharge > 0).
3. Add the algorithms (3). With mode *From File* each algorithm keeps its usual period (CC every 10 ms, Adaptive 30 ms, K0 1 s, K2 100 s); use *Fixed* to set your own.
4. **Apply**, then **Play**. The whole file runs at once.

![Measured file result](img/main_measured_file.png)

1. The mode shows *Offline*.
2. SoC of every algorithm, and the reference SoC (dashed) when the file has one.
3. The log shows the result of every algorithm. The results are also written to `outputs/<date>_<file>/measured_results.csv`.

---

## Use case 3: Run algorithms live on an OpenEPT device

The simulator takes the voltage and current samples that the OpenEPT GUI receives from a device, while you measure. Available only inside the OpenEPT GUI.

![Config: device live](img/config_device_live.png)

1. In the OpenEPT GUI connect the device and open its window. Voltage and current both arrive only in **cumulative consumption** mode, so set that in the device window.
2. Simulator **Config** > **Data source**: *Device (live)* (1), and pick the device from the list. Only devices that are connected in the GUI are listed.
3. **Invert current sign** (2) if needed, and add the algorithms (3).
4. **Apply**, then **Play**. Start the acquisition in the device window. You can also start it first; the simulator joins the running stream.
5. **Stop** ends the run. The results go to the log and to `outputs/<date>_live_<device>/measured_results.csv`.

![Device live](img/main_device_live.png)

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

## Comparing results

![Display settings](img/display_settings.png)

1. Algorithms drawn in the plots. Uncheck one to hide it.
2. Select all / none.
3. Opens a separate plot with the SoC error (algorithm SoC minus battery SoC) of every algorithm.
4. **Apply** redraws the plots.

![Simulator Log](img/simulator_log.png)

1. *Comparison* puts all algorithms side by side. Every algorithm also has its own tab.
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
