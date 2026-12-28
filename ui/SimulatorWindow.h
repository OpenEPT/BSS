#ifndef SIMULATORWND_H
#define SIMULATORWND_H

#include <QMainWindow>
#include <QList>
#include <QVector>
#include <QString>
#include <QColor>
#include <QSharedPointer>
#include <QAtomicInt>
#include <QElapsedTimer>

#include "SimPlot.h"
#include "core/SimulatorContainer.h"
#include "core/measured/MeasuredAlgoRunner.h"
#include "core/measured/MeasurementFile.h"
#include <QPair>
#include <QPointer>
#include <functional>

class QPushButton;
class QToolButton;
class QDockWidget;
class QLabel;
class QProgressBar;
class LogConsole;
class QTableWidget;
class QTimer;
class QActionGroup;
class QDialog;

/*******************************************************************************
 * Types
 ******************************************************************************/
typedef enum simulationState_e {
    SIMULATION_UNINITIALIZED = 0,
    SIMULATION_PLAYING       = 1,
    SIMULATION_STOPPED       = 2,
    SIMULATION_PAUSED        = 3
} simulationState_e;

typedef enum ledColor_e {
    LED_GREY,
    LED_GREEN,
    LED_RED,
    LED_YELLOW
} ledColor_e;

/* Where the battery current and voltage come from.
 *   SIMULATED: current profile from a file, voltage from the battery model
 *              (current generator, platform, battery model, noise)
 *   FILE:      measured current and voltage from a file (offline)
 *   LIVE:      measured current and voltage from a connected device (online)
 * FILE and LIVE feed the same algorithm block (MeasuredAlgoRunner) with the
 * same input, so an offline replay of a recording gives the live result. */
typedef enum dataSource_e {
    DATA_SOURCE_SIMULATED = 0,
    DATA_SOURCE_FILE      = 1,
    DATA_SOURCE_LIVE      = 2
} dataSource_e;

/* All samples of one offline simulation, used for plotting. */
typedef struct simulatorSamples_t {
    QVector<double> time;              // [s]
    struct {
        QVector<double> system;        // [A]
        QVector<double> battery;       // [A]
        QVector<double> platform;      // [A]
    } current;
    struct {
        QVector<double> battery;       // [V]
    } voltage;
    struct {
        QVector<double> system;        // [%] reference from system current
        QVector<double> battery;       // [%] reference from battery current
        QVector<double> algo;          // [%] output of the algorithm
    } soc;
} simulatorSamples_t;

/* Error of the algo SoC against the battery reference SoC (all in [%]). */
typedef struct postSimulationAnalysis_t {
    double rmse            = 0.0;
    double mae             = 0.0;
    double bias            = 0.0;
    double stdDev          = 0.0;
    double maxErr          = 0.0;
    double sumSquaredError = 0.0;
    double sumAbsError     = 0.0;
    double sumError        = 0.0;
} postSimulationAnalysis_t;

/* Results shown in the Simulator Log dialog: sections of label/value rows. */
typedef struct resultRow_t {
    QString label;
    QString value;
    bool    highlight = false;   // key value, shown with a colored background
} resultRow_t;

typedef struct resultSection_t {
    QString              title;   // with unit, e.g. "Voltage [V]"
    QVector<resultRow_t> rows;
} resultSection_t;

/* One row of the "Algo Configuration" table. */
typedef struct algoTableRow_t {
    algoId_t         algo       = 0;     // index in AlgoRegistry
    platformType_e   platform   = PLATFORM_ESP32;
    algoPeriodMode_e periodMode = ALGO_PERIOD_FROM_FILE;
    int              period     = 100;   // [samples], used only in ALGO_PERIOD_FIXED
    int              batteryMah = 457;   // [mAh] nominal battery capacity, the algorithm is told this
    int              socErrorPct = 0;    // [%] the algorithm starts at initial SoC + this (wrong initial SoC)
    int              healthPct  = 100;   // [%] aged battery: real capacity = batteryMah * healthPct / 100
} algoTableRow_t;

/* One simulated algo (one row of the config table) in offline mode. */
typedef struct algoTab_t {
    algoTableRow_t           row;                        // config table row of this run
    algoId_t                 algo              = 0;
    platformType_e           platform          = PLATFORM_ESP32;
    QString                  algoName;
    QString                  platformName;
    SimulatorContainer      *container         = nullptr;
    simulatorSamples_t       samples;
    postSimulationAnalysis_t analysis;
    uint64_t                 sampleNum         = 0;
    double                   avgBatteryCurrent = 0.0;   // [A]
    double                   avgSystemCurrent  = 0.0;   // [A]
} algoTab_t;

/*******************************************************************************
 * SimulatorWnd
 ******************************************************************************/
class SimulatorWnd : public QMainWindow
{
    Q_OBJECT

public:
    explicit SimulatorWnd(QWidget *parent = nullptr);

    /* Live data source: (name, object) of every device that can stream samples.
     * The object must have the signal
     *   sigVoltageCurrentSamplesReceived(QVector<double> voltage [V], QVector<double> current [mA],
     *                                    QVector<double> voltageKeys [ms], QVector<double> currentKeys [ms])
     * (the OpenEPT GUI Device). Without a provider the Live source is disabled
     * (standalone BSS). */
    typedef QList<QPair<QString, QObject *>> liveSourceList_t;
    void setLiveSourceProvider(std::function<liveSourceList_t()> provider) { liveSourceProvider = std::move(provider); }

signals:
    void sigPlay();
    void sigStop();
    void sigPause();
    void sigSpeedUp();
    void sigOpenOutputWindow();

private slots:
    // Simulation control buttons
    void onPlayClicked();
    void onStopClicked();
    void onPauseClicked();
    void setSpeedFactor(int factor);

    // Buttons that open dialogs
    void onConfigClicked();
    void onLogInfoClicked();
    void onSimulationSettingsClicked();

    // Window with the SoC error of every algo
    void onOutputSimulationChecked();

    void onTimerTick();
    void onLedTimerTimeout();
    void onLivePlotTimeout();
    void setupOnlineGraphs();
    void finishOnlineSimulation();
    bool stepOnline();
    bool loadAlgoTabsWithProgress();
    void   startRunProgress();
    void   updateRunProgress(double fraction, double simTimeS);
    void   finishRunProgress(bool done);
    double runFractionOf(const SimulatorContainer *c, int sample) const;

    // Measured data (FILE / LIVE source)
    void onMeasuredSamples(QVector<double> voltage, QVector<double> current,
                           QVector<double> voltageKeys, QVector<double> currentKeys);
    void onMeasuredBins(QVector<double> timeS, QVector<double> voltageV, QVector<double> currentA,
                        QVector<QVector<double>> socPct, QVector<QVector<int>> level);

private:
    // ── UI construction ──────────────────────────────────────────────────────
    void         createToolBar();
    void         createPlotsAndDocks();
    void         createStatusBar();
    SimPlot        *createPlot(const QString &title, const QString &yLabel);
    QDockWidget *createDock(const QString &title, QWidget *content);
    QList<QDockWidget *> plotDocks() const;

    // ── UI state ─────────────────────────────────────────────────────────────
    void setToolBarEnabled(bool play, bool stop, bool pause, bool speedUp,
                           bool config, bool logInfo, bool simulationSettings);
    void setPlayStatus(ledColor_e color, const QString &text);
    void setLed(QLabel *led, ledColor_e color);
    void redistributeDocks();

    // ── Simulation ───────────────────────────────────────────────────────────
    void configureContainer(SimulatorContainer *container, const algoTableRow_t &row,
                            const QString &flagsPath, bool offline);
    void startOfflineSimulation();
    void finishOfflineTab(int tabIndex, double avgBatteryCurrent, double avgSystemCurrent,
                          const simulatorSamples_t &samples,
                          int tabCount, QSharedPointer<QAtomicInt> finishedCount);
    void clearAlgoTabs();

    // ── Measured data (FILE / LIVE) ──────────────────────────────────────────
    bool configureMeasured(const QList<algoTableRow_t> &rows);
    void setupMeasuredGraphs();
    void startMeasuredFile();
    void startMeasuredLive();
    void stopMeasured();
    void finishMeasured();
    void writeMeasuredResults();
    QVector<resultSection_t> measuredResults(int algoIndex) const;
    QWidget                 *createSweepTab(QWidget *parent) const;
    double measuredReferenceAt(double timeS) const;

    // ── Results ──────────────────────────────────────────────────────────────
    bool          isAlgoVisible(int tabIndex) const;
    void          replotAlgoComparison();
    QVector<resultSection_t> computeResults(const algoTab_t &tab) const;
    QTableWidget *createResultsTable(const QStringList &columns,
                                     const QVector<QVector<resultSection_t>> &results);

    // ── Toolbar ──────────────────────────────────────────────────────────────
    QPushButton *playBtn;
    QPushButton *stopBtn;
    QPushButton *pauseBtn;
    QPushButton *speedUpBtn;
    QActionGroup *speedActions;
    QToolButton *configBtn;
    QToolButton *logInfoBtn;
    QToolButton *simulationSettingsBtn;

    // ── Plots (shared by all algos) ──────────────────────────────────────────
    SimPlot *currentBatteryPlot;
    SimPlot *currentSystemPlot;
    SimPlot *currentPlatformPlot;
    SimPlot *voltagePlot;
    SimPlot *socPlot;
    SimPlot *socErrorDiffPlot = nullptr;   // lives in outputDock

    // ── Docks ────────────────────────────────────────────────────────────────
    QDockWidget *currentBatteryDock;
    QDockWidget *currentSystemDock;
    QDockWidget *currentPlatformDock;
    QDockWidget *voltageDock;
    QDockWidget *socDock;
    QDockWidget *logDock;

    LogConsole *logConsole;
    QDockWidget *outputDock = nullptr;

    // ── Status bar ───────────────────────────────────────────────────────────
    QLabel       *ledConfigLabel;
    QLabel       *ledPlaySimulationLabel;
    QLabel       *statusConfigLabel;
    QLabel       *statusPlaySimulationLabel;
    QProgressBar *progressBar;

    // ── Input file paths ─────────────────────────────────────────────────────
    QString currentPath;
    QString ocvPolyPath;
    QString ocvSocPath;
    QString parametersPath;
    QString noisePath;

    // ── Config / display settings ────────────────────────────────────────────
    QList<algoTableRow_t> savedAlgoTableRows;          // restored when config opens again
    QList<bool>           visibleAlgosInCompare;       // per algo tab, default true
    bool                  showSocErrorOutput = true;

    // ── Simulation ───────────────────────────────────────────────────────────
    QList<algoTab_t>    algoTabs;              // offline mode, one per table row

    QTimer *ledTimer;
    QTimer *timer;                             // online mode step timer
    QTimer *livePlotTimer;                     // online mode plot refresh

    simulationState_e currentSimState = SIMULATION_UNINITIALIZED;
    bool   ledBlinkState = false;
    bool   isOfflineMode = false;
    int    timerPeriodMs = 10;
    int    speedFactor   = 1;                  // online: simulation steps per timer tick
    int    currentSample = 0;

    // Run progress shown in the status bar (percent, simulated time, elapsed, time left)
    QElapsedTimer runClock;
    QElapsedTimer pauseClock;
    qint64        pausedMs        = 0;
    double        runFraction     = 0.0;   // 0..1
    double        runSimTimeS     = 0.0;
    double        runTotalSimTimeS = 0.0;
    double initialSoC    = 1.0;
    double endSoC        = 0.0;

    // ── Data source ──────────────────────────────────────────────────────────
    dataSource_e                      dataSource = DATA_SOURCE_SIMULATED;
    QString                           measuredFilePath;
    QString                           liveSourceName;
    bool                              invertMeasuredCurrent = false;
    std::function<liveSourceList_t()> liveSourceProvider;
    QPointer<QObject>                 liveSource;          // connected while a live run is playing
    MeasuredAlgoRunner               *measuredRunner = nullptr;
    measurementData_t                 measuredData;        // FILE source
    QStringList                       measuredLabels;      // "K0 @ 1 s", one per algorithm
    // Everything the runner produced in this run
    QVector<double>          measT, measV, measI, measRef;
    QVector<QVector<double>> measSoc;
    QList<algoTableRow_t>    measuredRows;   // config table rows of the measured run
    QVector<QVector<int>>    measLevel;
};

#endif // SIMULATORWND_H
