/**
 * @file    SimulatorWindow.cpp
 * @brief   Simulator window - dock layout, online and offline (multi-algo) simulation
 * @version 2.1.0
 * @date    2026-12-08
 * @author  Filip Radojevic
 */

#include "SimulatorWindow.h"
#include "DockTitleBar.h"
#include "LogConsole.h"

#include <QtWidgets>
#include <QtConcurrent>
#include <algorithm>
#include <cmath>
#include <memory>

/*******************************************************************************
 * Local constants and helpers
 ******************************************************************************/
namespace {

// ── Paths ────────────────────────────────────────────────────────────────────
// Shared data storage (BSS-DataStorage on the Drive): battery parameters,
// currents, noise and flags. Location, first one found:
//   1. environment variable BSS_DATA_STORAGE
//   2. ~/BSS-DataStorage
//   3. the former Params folder
QString findDataStorage()
{
    const QString env = qEnvironmentVariable("BSS_DATA_STORAGE");
    if (!env.isEmpty() && QDir(env).exists()) return QDir(env).absolutePath();
    const QString home = QDir::homePath() + "/BSS-DataStorage";
    if (QDir(home).exists()) return home;
    return "/home/filip/Projects/Master/Params";
}

const QString PARAMS_DIR  = findDataStorage();
const QString INPUTS_DIR  = PARAMS_DIR + "/inputs";    // current/, battery/, noise/
const QString FLAGS_DIR   = PARAMS_DIR + "/flags";     // <current name>/flags_<algo>.csv
const QString OUTPUT_DIR  = PARAMS_DIR + "/outputs";   // <date_time>_<current name>/<ALGO>_<PLATFORM>.csv

// ── UI constants ─────────────────────────────────────────────────────────────
constexpr int PLOT_MIN_HEIGHT      = 150;
constexpr int TOOL_BUTTON_SIZE     = 30;
constexpr int TOOL_TEXT_BUTTON_WIDTH = 80;
constexpr int LOG_DIALOG_WIDTH       = 1000;
constexpr int CONFIG_DIALOG_WIDTH    = 1150;
constexpr int CONFIG_DIALOG_HEIGHT   = 900;
constexpr int CONFIG_CONTROLS_WIDTH  = 300;
constexpr int CONFIG_TABLE_MIN_HEIGHT = 160;
constexpr int DISPLAY_DIALOG_WIDTH   = 480;
constexpr int DISPLAY_DIALOG_HEIGHT  = 380;
constexpr int LOG_DIALOG_HEIGHT      = 850;
constexpr int RESULTS_FONT_SIZE      = 11;
constexpr int RESULTS_ROW_HEIGHT     = 30;
constexpr int RESULTS_SECTION_HEIGHT = 28;
constexpr int TABLE_ROW_HEIGHT     = 28;
constexpr int LED_BLINK_PERIOD_MS  = 500;

// Shared look of the Config / Display Settings dialogs (same colors as Simulator Log)
const QString DIALOG_STYLE =
    "QGroupBox { font-weight: bold; border: 1px solid #cfd8e3; border-radius: 4px;"
    "            margin-top: 24px; padding: 10px 8px 8px 8px; }"
    "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left;"
    "                   left: 2px; top: 2px; color: #2c3e55; }"
    "QGroupBox > * { font-weight: normal; }";   // title above the frame, contents normal
constexpr int ONLINE_TIMER_1X_MS   = 10;
const QList<int> SPEED_FACTORS     = { 1, 2, 5, 10, 50, 100 };   // online speed menu
constexpr int LIVE_PLOT_PERIOD_MS  = 40;    // online plots refresh at 25 fps
constexpr int LOAD_STEPS_PER_ALGO  = 6;     // input files per algo (SimulatorContainer::loadFiles)
constexpr int LOAD_DIALOG_WIDTH    = 460;
constexpr int PROGRESS_BAR_WIDTH   = 560;
constexpr int COMPARE_LINE_WIDTH   = PLOT_LINE_WIDTH - 1;

const QList<QColor> COMPARE_COLORS = {
    QColor(40,  110, 255), QColor(255, 100,   0), QColor(0,   180,   0),
    QColor(180,   0, 180), QColor(255,   0,   0), QColor(0,   200, 200),
    QColor(255, 200,   0), QColor(0,   100, 100), QColor(255,   0, 150),
    QColor(100, 100,   0), QColor(0,    50, 200), QColor(200, 100,  50),
    QColor(100, 200,   0), QColor(200,   0,  50), QColor(0,   150, 255),
    QColor(150,   0, 255), QColor(255, 150,   0), QColor(0,   200, 100),
    QColor(200, 200,   0), QColor(100,   0, 200),
};

const QList<QColor> SOC_ERROR_COLORS = {
    QColor(  0, 114, 178), QColor(213,  94,   0), QColor(  0, 158, 115),
    QColor(204, 121,  33), QColor( 86, 180, 233), QColor(230, 159,   0),
    QColor(240, 228,  66),
};

// ── Choices of the config dialog (label shown in combo box and table) ───────
// Algorithms are not listed here: they come from AlgoRegistry (prebuilt Algo
// library + UserAlgos/).

struct periodModeChoice_t { const char *label; algoPeriodMode_e mode; };
const periodModeChoice_t PERIOD_MODE_CHOICES[] = {
    { "From File", ALGO_PERIOD_FROM_FILE },
    { "Fixed",     ALGO_PERIOD_FIXED     },
};

enum algoTableColumn_e {
    ALGO_TABLE_COL_ALGO = 0,
    ALGO_TABLE_COL_PLATFORM,
    ALGO_TABLE_COL_MODE,
    ALGO_TABLE_COL_PERIOD,
    ALGO_TABLE_COL_BATTERY,
    ALGO_TABLE_COL_SOC_ERROR,
    ALGO_TABLE_COL_HEALTH,
    ALGO_TABLE_COL_COUNT
};

/* Parameters a sweep can vary: one table row per value */
enum sweepParam_e {
    SWEEP_PERIOD = 0,
    SWEEP_PLATFORM,
    SWEEP_BATTERY,
    SWEEP_SOC_ERROR,
    SWEEP_HEALTH,
    SWEEP_COUNT
};
struct sweepChoice_t { const char *label; const char *defaultValues; const char *hint; };
const sweepChoice_t SWEEP_CHOICES[SWEEP_COUNT] = {
    { "Period [samples]",      "1, 10, 100, 1000",       "Fixed period in samples of 10 ms" },
    { "Platform",              "ESP32, NXP, STM32, NRF", "Platform names" },
    { "Battery [mAh]",         "457, 1000, 2000",        "Nominal battery capacity" },
    { "Initial SoC error [%]", "-20, -10, -5, 0",        "The algorithm starts at initial SoC + error (kept within 0..100 %)" },
    { "Battery health [%]",    "100, 90, 80, 70",        "Real capacity = Battery x health, the algorithm assumes Battery" },
};

const int    DEFAULT_BATTERY_MAH       = 457;
const double SOC_CONVERGENCE_BAND_PCT  = 2.0;   // [%] converged: |algo - reference| stays inside this band

QString algoChoiceLabel(algoId_t algo)
{
    return AlgoRegistry::name(algo);
}

QString periodModeLabel(algoPeriodMode_e mode)
{
    for (const periodModeChoice_t &choice : PERIOD_MODE_CHOICES)
        if (choice.mode == mode) return choice.label;
    return QString();
}

QString batteryLabel(int capacityMah)
{
    return QString("%1 mAh").arg(capacityMah);
}

/* Name used in the GUI: the name the algorithm gives itself. */
QString algoDisplayName(algoId_t algo)
{
    const QString n = AlgoRegistry::name(algo);
    return n.isEmpty() ? QString("Unknown") : n;
}

/* Samples (10 ms each) between two runs of the algorithm. "From File": the
 * period of the BSS-DataStorage flags files (make_flags.py), which is also
 * used on measured data, where there are no flags. */
int defaultPeriodSamples(algoId_t algo)
{
    const QString n = AlgoRegistry::name(algo).toLower();
    if (n == "adaptive") return 3;
    if (n == "k0")       return 100;
    if (n == "k2")       return 10000;
    return 1;
}

int effectivePeriodSamples(const algoTableRow_t &row)
{
    return row.periodMode == ALGO_PERIOD_FIXED ? std::max(1, row.period) : defaultPeriodSamples(row.algo);
}

/* 1 -> "10 ms", 3 -> "30 ms", 100 -> "1 s", 10000 -> "100 s" */
QString periodText(int samples)
{
    const int ms = samples * 10;
    if (ms < 1000) return QString("%1 ms").arg(ms);
    return QString("%1 s").arg(QString::number(ms / 1000.0, 'g', 6));
}

/* Name with the period, used in legends, tabs and tables: "K0 @ 1 s" */
QString algoLabel(algoId_t algo, int periodSamples)
{
    return algoDisplayName(algo) + " @ " + periodText(periodSamples);
}

/* Size of a dialog: the wanted size, but at most 90 % of the screen the parent is
 * on (the rest scrolls inside the dialog), centered on that screen. */
void fitDialogToScreen(QDialog *dialog, QWidget *parent, QSize wanted)
{
    QScreen *screen = parent && parent->window()->windowHandle() ? parent->window()->windowHandle()->screen()
                                                                 : QGuiApplication::primaryScreen();
    if (!screen) { dialog->resize(wanted); return; }
    const QRect avail = screen->availableGeometry();
    const QSize size(std::min(wanted.width(),  avail.width()  * 9 / 10),
                     std::min(wanted.height(), avail.height() * 9 / 10));
    dialog->resize(size);
    dialog->move(avail.center() - QPoint(size.width() / 2, size.height() / 2));
}

/* Label of a config table row: "K0 @ 1 s" plus every parameter that is not the default,
 * e.g. "K0 @ 1 s, 1000 mAh, SoC +10 %, health 80 %" */
QString rowLabel(const algoTableRow_t &row)
{
    QStringList parts{ algoLabel(row.algo, effectivePeriodSamples(row)) };
    if (row.batteryMah != DEFAULT_BATTERY_MAH) parts << QString("%1 mAh").arg(row.batteryMah);
    if (row.socErrorPct != 0)  parts << QString("SoC %1%2 %").arg(row.socErrorPct > 0 ? "+" : "").arg(row.socErrorPct);
    if (row.healthPct != 100)  parts << QString("health %1 %").arg(row.healthPct);
    return parts.join(", ");
}

/* File name suffix with the same parameters: "_T100_C1000_S+10_H80" */
QString rowFileSuffix(const algoTableRow_t &row)
{
    QString s;
    if (row.periodMode == ALGO_PERIOD_FIXED)   s += QString("_T%1").arg(row.period);
    if (row.batteryMah != DEFAULT_BATTERY_MAH) s += QString("_C%1").arg(row.batteryMah);
    if (row.socErrorPct != 0) s += QString("_S%1%2").arg(row.socErrorPct > 0 ? "+" : "").arg(row.socErrorPct);
    if (row.healthPct != 100) s += QString("_H%1").arg(row.healthPct);
    return s;
}

/* 4.2 -> "4.2 s", 754 -> "12 min 34 s", 4000 -> "1 h 06 min" */
QString shortDuration(double s)
{
    if (s < 60.0)   return QString("%1 s").arg(s, 0, 'f', 1);
    const int t = static_cast<int>(std::lround(s));
    if (t < 3600)   return QString("%1 min %2 s").arg(t / 60).arg(t % 60, 2, 10, QChar('0'));
    return QString("%1 h %2 min").arg(t / 3600).arg((t % 3600) / 60, 2, 10, QChar('0'));
}

QString socErrorText(int pct) { return pct == 0 ? QString("0 %") : QString("%1%2 %").arg(pct > 0 ? "+" : "").arg(pct); }

/* Time [s] from the start after which |algo - ref| stays inside the band until the end.
 * -1: it never gets there (or the last sample is still outside). */
double convergenceTimeS(const QVector<double> &t, const QVector<double> &algo, const QVector<double> &ref,
                        double bandPct)
{
    const int n = std::min({ t.size(), algo.size(), ref.size() });
    if (n == 0) return -1.0;
    int lastOutside = -1;
    for (int k = 0; k < n; k++)
        if (std::fabs(algo[k] - ref[k]) > bandPct) lastOutside = k;
    if (lastOutside == n - 1) return -1.0;
    return t[lastOutside + 1] - t[0];
}

/* Algo name used in file names: letters and digits, every other run of
 * characters becomes one '_' (e.g. "K0", "Adaptive", "User CC (example)" -> "User_CC_example") */
QString algoFileTag(algoId_t algo)
{
    QString tag;
    for (const QChar c : AlgoRegistry::name(algo)) {
        if (c.isLetterOrNumber())  tag += c;
        else if (!tag.endsWith('_')) tag += '_';
    }
    while (tag.endsWith('_')) tag.chop(1);
    return tag.isEmpty() ? QString("Unknown") : tag;
}

/* Flags belong to a current: Params/flags/<current name>/flags_<algo>.csv
 * (written by make_current.py / make_flags.py).
 * Adaptive reads flags_adaptive.csv: P = run one adaptive step (CC every 30 ms). */
QString algoFlagsPath(algoId_t algo, const QString &currentPath)
{
    // Flags live in the same data storage as the current: <root>/inputs/current/x.csv
    // -> <root>/flags/x/ (falls back to FLAGS_DIR)
    QDir root = QFileInfo(currentPath).absoluteDir();
    const bool inStorage = root.cdUp() && root.cdUp() && QDir(root.filePath("flags")).exists();
    const QString flagsDir = inStorage ? root.filePath("flags") : FLAGS_DIR;
    const QString dir  = flagsDir + "/" + QFileInfo(currentPath).completeBaseName();
    const QString tag  = algoFileTag(algo).toLower();

    // 1. the algorithm's own flags
    // 2. flags_default.csv: generic flags for algorithms without their own
    //    (e.g. user algorithms)
    // 3. the CC flags (run every sample); flags generated before LP was
    //    renamed to CC are still called flags_lp.csv
    const QString candidates[] = {
        QString("%1/flags_%2.csv").arg(dir, tag),
        dir + "/flags_default.csv",
        dir + "/flags_cc.csv",
        dir + "/flags_lp.csv",
    };
    for (const QString &path : candidates)
        if (QFileInfo::exists(path)) return path;
    return candidates[0];
}

/* One folder per Play: Params/outputs/<yyyy-MM-dd_HH-mm-ss>_<current name>/ */
QString createRunOutputDir(const QString &currentPath)
{
    const QString dir = QString("%1/%2_%3").arg(OUTPUT_DIR,
        QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss"),
        QFileInfo(currentPath).completeBaseName());
    QDir().mkpath(dir);
    return dir;
}

/* totalSeconds -> "hh'h' mm'm' ss's'" */
QString formatSeconds(float totalSeconds)
{
    int h = (int)(totalSeconds / 3600);
    int m = (int)((totalSeconds - h * 3600) / 60);
    int s = (int)(totalSeconds - h * 3600 - m * 60);
    return QString("%1h %2m %3s")
        .arg(h, 2, 10, QChar('0'))
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

ledColor_e ledColorOf(simulationState_e state)
{
    switch (state) {
    case SIMULATION_PLAYING: return LED_GREEN;
    case SIMULATION_STOPPED: return LED_RED;
    case SIMULATION_PAUSED:  return LED_YELLOW;
    default:                 return LED_GREY;
    }
}

// ── Algo configuration table ─────────────────────────────────────────────────
void appendAlgoTableRow(QTableWidget *table, const algoTableRow_t &row)
{
    const QString cellText[ALGO_TABLE_COL_COUNT] = {
        algoChoiceLabel(row.algo),
        platformName(row.platform),
        periodModeLabel(row.periodMode),
        row.periodMode == ALGO_PERIOD_FIXED
            ? QString("%1 (%2)").arg(periodText(row.period)).arg(row.period)
            : periodText(defaultPeriodSamples(row.algo)),
        batteryLabel(row.batteryMah),
        socErrorText(row.socErrorPct),
        QString("%1 %").arg(row.healthPct),
    };
    const QVariant cellData[ALGO_TABLE_COL_COUNT] = {
        (int)row.algo, (int)row.platform, (int)row.periodMode, row.period, row.batteryMah,
        row.socErrorPct, row.healthPct,
    };

    int r = table->rowCount();
    table->insertRow(r);
    table->setRowHeight(r, TABLE_ROW_HEIGHT);

    for (int c = 0; c < ALGO_TABLE_COL_COUNT; c++) {
        QTableWidgetItem *item = new QTableWidgetItem(cellText[c]);
        item->setData(Qt::UserRole, cellData[c]);
        item->setTextAlignment(Qt::AlignCenter);
        table->setItem(r, c, item);
    }
}

algoTableRow_t readAlgoTableRow(const QTableWidget *table, int r)
{
    auto data = [&](algoTableColumn_e c) { return table->item(r, c)->data(Qt::UserRole).toInt(); };

    algoTableRow_t row;
    row.algo       = static_cast<algoId_t>        (data(ALGO_TABLE_COL_ALGO));
    row.platform   = static_cast<platformType_e>  (data(ALGO_TABLE_COL_PLATFORM));
    row.periodMode = static_cast<algoPeriodMode_e>(data(ALGO_TABLE_COL_MODE));
    row.period     = data(ALGO_TABLE_COL_PERIOD);
    row.batteryMah = data(ALGO_TABLE_COL_BATTERY);
    row.socErrorPct = data(ALGO_TABLE_COL_SOC_ERROR);
    row.healthPct  = data(ALGO_TABLE_COL_HEALTH);
    return row;
}

/* Graph 0 exists in every plot, the next ones are added. */
void plotAlgoSeries(SimPlot *plot, int graphIdx, const QColor &color, const QString &name,
                    const QVector<double> &y, const QVector<double> &x, int lineWidth)
{
    if (graphIdx == 0) {
        plot->setGraphName(0, name);
        plot->setGraphLineWidth(0, lineWidth);
        plot->setData(y, x);
    } else {
        plot->addLineGraph(color, name);
        plot->setGraphLineWidth(graphIdx, lineWidth);
        plot->setGraphData(graphIdx, y, x);
    }
}

void finalizeAnalysis(postSimulationAnalysis_t &a, int n)
{
    a.rmse   = (n > 0) ? std::sqrt(a.sumSquaredError / n) : 0.0;
    a.mae    = (n > 0) ? (a.sumAbsError / n)              : 0.0;
    a.bias   = (n > 0) ? (a.sumError / n)                 : 0.0;
    a.stdDev = (n > 0) ? std::sqrt(std::max(0.0, a.rmse * a.rmse - a.bias * a.bias)) : 0.0;   // σ² = RMSE² - Bias²
}

} // namespace

/*******************************************************************************
 * Constructor
 ******************************************************************************/
SimulatorWnd::SimulatorWnd(QWidget *parent)
    : QMainWindow(parent)
{
    timer    = new QTimer(this);
    livePlotTimer = new QTimer(this);
    livePlotTimer->setInterval(LIVE_PLOT_PERIOD_MS);
    ledTimer = new QTimer(this);
    ledTimer->setInterval(LED_BLINK_PERIOD_MS);
    ledTimer->start();

    createToolBar();
    createPlotsAndDocks();
    createStatusBar();

    // Buttons
    connect(playBtn,               &QPushButton::clicked, this, &SimulatorWnd::onPlayClicked);
    connect(stopBtn,               &QPushButton::clicked, this, &SimulatorWnd::onStopClicked);
    connect(pauseBtn,              &QPushButton::clicked, this, &SimulatorWnd::onPauseClicked);
    connect(configBtn,             &QToolButton::clicked, this, &SimulatorWnd::onConfigClicked);
    connect(logInfoBtn,            &QToolButton::clicked, this, &SimulatorWnd::onLogInfoClicked);
    connect(simulationSettingsBtn, &QToolButton::clicked, this, &SimulatorWnd::onSimulationSettingsClicked);

    // Timers
    connect(timer,    &QTimer::timeout, this, &SimulatorWnd::onTimerTick);
    connect(livePlotTimer, &QTimer::timeout, this, &SimulatorWnd::onLivePlotTimeout);
    connect(ledTimer, &QTimer::timeout, this, &SimulatorWnd::onLedTimerTimeout);

    connect(this, &SimulatorWnd::sigOpenOutputWindow, this, &SimulatorWnd::onOutputSimulationChecked);
}

/*******************************************************************************
 * UI construction
 ******************************************************************************/
void SimulatorWnd::createToolBar()
{
    QToolBar *toolBar = new QToolBar(this);
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    toolBar->setStyleSheet("QToolBar { spacing: 4px; padding: 3px 6px; }");

    playBtn    = new QPushButton(style()->standardIcon(QStyle::SP_MediaPlay),        "Play");
    stopBtn    = new QPushButton(style()->standardIcon(QStyle::SP_MediaStop),        "Stop");
    pauseBtn   = new QPushButton(style()->standardIcon(QStyle::SP_MediaPause),       "Pause");
    speedUpBtn = new QPushButton(style()->standardIcon(QStyle::SP_MediaSeekForward), "1x");
    speedUpBtn->setToolTip("Simulation speed (online)");
    QMenu *speedMenu = new QMenu(speedUpBtn);
    speedActions = new QActionGroup(speedUpBtn);
    speedActions->setExclusive(true);
    for (int factor : SPEED_FACTORS) {
        QAction *a = speedMenu->addAction(QString("%1x").arg(factor));
        a->setData(factor);
        a->setCheckable(true);
        a->setChecked(factor == 1);
        speedActions->addAction(a);
        connect(a, &QAction::triggered, this, [this, factor]() { setSpeedFactor(factor); });
    }
    speedUpBtn->setMenu(speedMenu);
    for (QPushButton *btn : { playBtn, stopBtn, pauseBtn, speedUpBtn }) {
        btn->setMinimumWidth(TOOL_TEXT_BUTTON_WIDTH);
        btn->setFixedHeight(TOOL_BUTTON_SIZE);
        btn->setIconSize(QSize(16, 16));
    }

    auto createToolButton = [this](const QString &iconFile, const QString &tip) {
        QToolButton *btn = new QToolButton(this);
        btn->setIcon(QIcon(":/simulator/" + iconFile));
        btn->setIconSize(QSize(20, 20));
        btn->setToolTip(tip);
        btn->setAutoRaise(true);
        btn->setFixedSize(TOOL_BUTTON_SIZE, TOOL_BUTTON_SIZE);
        return btn;
    };
    configBtn             = createToolButton("configure.svg",        "Configure");
    logInfoBtn            = createToolButton("log.svg",              "Simulator log");
    simulationSettingsBtn = createToolButton("display_settings.svg", "Simulation display settings");

    setToolBarEnabled(/*play*/ false, /*stop*/ false, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ true, /*logInfo*/ false, /*simulationSettings*/ false);

    toolBar->addWidget(playBtn);
    toolBar->addWidget(stopBtn);
    toolBar->addWidget(pauseBtn);
    toolBar->addWidget(speedUpBtn);
    toolBar->addSeparator();
    toolBar->addWidget(configBtn);
    toolBar->addWidget(simulationSettingsBtn);
    toolBar->addWidget(logInfoBtn);

    addToolBar(Qt::TopToolBarArea, toolBar);
}

SimPlot *SimulatorWnd::createPlot(const QString &title, const QString &yLabel)
{
    SimPlot *plot = new SimPlot(400, 100, false, this);
    plot->setTitle(title);
    plot->setYLabel(yLabel);
    plot->setXLabel("[s]");
    plot->setMinimumHeight(PLOT_MIN_HEIGHT);
    return plot;
}

QDockWidget *SimulatorWnd::createDock(const QString &title, QWidget *content)
{
    QDockWidget *dock = new QDockWidget(title, this);
    dock->setWidget(content);
    dock->setTitleBarWidget(new DockTitleBar(dock));
    return dock;
}

void SimulatorWnd::createPlotsAndDocks()
{
    // Plots
    currentBatteryPlot  = createPlot("Battery Current",  "[A]");
    currentSystemPlot   = createPlot("System Current",   "[A]");
    currentPlatformPlot = createPlot("Platform Current", "[A]");
    voltagePlot         = createPlot("Battery Voltage",  "[V]");
    socPlot             = createPlot("Battery SoC",      "[%]");

    // Log console
    logConsole = new LogConsole(this);
    logConsole->installMessageHandler();

    // Docks
    currentBatteryDock  = createDock("Battery Current",  currentBatteryPlot);
    currentSystemDock   = createDock("System Current",   currentSystemPlot);
    currentPlatformDock = createDock("Platform Current", currentPlatformPlot);
    voltageDock         = createDock("Battery Voltage",  voltagePlot);
    socDock             = createDock("SoC",              socPlot);
    logDock             = createDock("Log Console",      logConsole);

    addDockWidget(Qt::BottomDockWidgetArea, logDock);
    addDockWidget(Qt::LeftDockWidgetArea,   currentBatteryDock);
    addDockWidget(Qt::LeftDockWidgetArea,   currentSystemDock);
    addDockWidget(Qt::LeftDockWidgetArea,   currentPlatformDock);
    addDockWidget(Qt::RightDockWidgetArea,  voltageDock);
    addDockWidget(Qt::RightDockWidgetArea,  socDock);

    splitDockWidget(currentBatteryDock, currentSystemDock,   Qt::Vertical);
    splitDockWidget(currentSystemDock,  currentPlatformDock, Qt::Vertical);
    splitDockWidget(voltageDock,        socDock,             Qt::Vertical);

    resize(1600, 1000);
}

void SimulatorWnd::createStatusBar()
{
    statusBar()->setStyleSheet("border-top: 1px solid palette(mid); padding: 2px;");

    ledConfigLabel            = new QLabel(this);
    ledPlaySimulationLabel    = new QLabel(this);
    statusConfigLabel         = new QLabel(this);
    statusPlaySimulationLabel = new QLabel(this);

    progressBar = new QProgressBar(this);
    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->setFixedWidth(PROGRESS_BAR_WIDTH);
    progressBar->setFixedHeight(25);
    progressBar->setTextVisible(true);
    progressBar->setAlignment(Qt::AlignCenter);
    progressBar->setFormat("Ready");

    ledConfigLabel->setFixedSize(16, 16);
    ledPlaySimulationLabel->setFixedSize(16, 16);

    setLed(ledConfigLabel, LED_GREY);
    setLed(ledPlaySimulationLabel, LED_GREY);

    statusConfigLabel->setText("Not Configured");
    statusPlaySimulationLabel->setText("Not Initialized");

    statusBar()->addWidget(statusPlaySimulationLabel);
    statusBar()->addWidget(ledPlaySimulationLabel);
    statusBar()->addWidget(statusConfigLabel);
    statusBar()->addWidget(ledConfigLabel);
    statusBar()->addPermanentWidget(progressBar);
}

QList<QDockWidget *> SimulatorWnd::plotDocks() const
{
    return { currentBatteryDock, currentSystemDock, currentPlatformDock, voltageDock, socDock };
}

/*******************************************************************************
 * UI state
 ******************************************************************************/
void SimulatorWnd::setToolBarEnabled(bool play, bool stop, bool pause, bool speedUp,
                                     bool config, bool logInfo, bool simulationSettings)
{
    playBtn->setEnabled(play);
    stopBtn->setEnabled(stop);
    pauseBtn->setEnabled(pause);
    speedUpBtn->setEnabled(speedUp);
    configBtn->setEnabled(config);
    logInfoBtn->setEnabled(logInfo);
    simulationSettingsBtn->setEnabled(simulationSettings);
}

void SimulatorWnd::setPlayStatus(ledColor_e color, const QString &text)
{
    setLed(ledPlaySimulationLabel, color);
    statusPlaySimulationLabel->setText(text);
}

void SimulatorWnd::setLed(QLabel *led, ledColor_e color)
{
    QString light, dark;
    switch (color) {
    case LED_GREEN:  light = "#90ff90"; dark = "#006600"; break;
    case LED_RED:    light = "#ff9090"; dark = "#660000"; break;
    case LED_YELLOW: light = "#ffff90"; dark = "#666600"; break;
    case LED_GREY:
    default:         light = "#cccccc"; dark = "#444444"; break;
    }

    led->setStyleSheet(QString(
                           "background-color: qradialgradient("
                           "cx:0.3,cy:0.3,radius:0.7,fx:0.3,fy:0.3,"
                           "stop:0 white,stop:0.3 %1,stop:1 %2);"
                           "border-radius:8px;border:1px solid #333;").arg(light).arg(dark));
}

void SimulatorWnd::onLedTimerTimeout()
{
    ledBlinkState = !ledBlinkState;
    setLed(ledPlaySimulationLabel, ledBlinkState ? ledColorOf(currentSimState) : LED_GREY);
}

void SimulatorWnd::redistributeDocks()
{
    QList<QDockWidget *> visible;
    for (QDockWidget *dock : plotDocks())
        if (dock->isVisible()) visible << dock;
    if (visible.isEmpty()) return;

    int eachHeight = (this->height() - 50) / visible.size();
    QList<int> sizes;
    for (int i = 0; i < visible.size(); i++) sizes << eachHeight;
    resizeDocks(visible, sizes, Qt::Vertical);
}

/*******************************************************************************
 * onConfigClicked
 ******************************************************************************/
void SimulatorWnd::onConfigClicked()
{
    std::unique_ptr<QDialog> dialog(new QDialog(this));
    dialog->setWindowTitle("Config");
    dialog->setSizeGripEnabled(true);
    dialog->setStyleSheet(DIALOG_STYLE);

    // ── Simulation: analysis mode and SoC range ──────────────────────────────
    QRadioButton *onlineRadio  = new QRadioButton("Online (live, all algorithms)");
    QRadioButton *offlineRadio = new QRadioButton("Offline (all algorithms, compare)");
    QButtonGroup *analysisBtnGroup = new QButtonGroup(dialog.get());
    analysisBtnGroup->addButton(onlineRadio);
    analysisBtnGroup->addButton(offlineRadio);
    offlineRadio->setChecked(true);

    auto createSocSpinBox = [](double valuePct) {
        QDoubleSpinBox *spin = new QDoubleSpinBox();
        spin->setRange(0.0, 100.0);
        spin->setValue(valuePct);
        spin->setSuffix(" %");
        spin->setDecimals(1);
        spin->setFixedWidth(100);
        return spin;
    };
    QDoubleSpinBox *initSocSpin = createSocSpinBox(initialSoC * 100.0);
    QDoubleSpinBox *endSocSpin  = createSocSpinBox(endSoC * 100.0);
    initSocSpin->setToolTip("SoC the battery and all algorithms start from");
    endSocSpin->setToolTip("Simulation stops when the battery reaches this SoC");

    QVBoxLayout *modeLayout = new QVBoxLayout();
    modeLayout->setSpacing(4);
    modeLayout->addWidget(onlineRadio);
    modeLayout->addWidget(offlineRadio);

    QFormLayout *simulationForm = new QFormLayout();
    simulationForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    simulationForm->setHorizontalSpacing(12);
    simulationForm->setVerticalSpacing(8);
    simulationForm->addRow("Analysis:",    modeLayout);
    simulationForm->addRow("Initial SoC:", initSocSpin);
    simulationForm->addRow("End SoC:",     endSocSpin);

    // ── Data source: simulated, measured file or live device ────────────────
    QRadioButton *srcSimRadio  = new QRadioButton("Simulated (current profile + battery model)");
    QRadioButton *srcFileRadio = new QRadioButton("Measured file (offline)");
    QRadioButton *srcLiveRadio = new QRadioButton("Device (live)");
    QButtonGroup *sourceBtnGroup = new QButtonGroup(dialog.get());
    sourceBtnGroup->addButton(srcSimRadio,  DATA_SOURCE_SIMULATED);
    sourceBtnGroup->addButton(srcFileRadio, DATA_SOURCE_FILE);
    sourceBtnGroup->addButton(srcLiveRadio, DATA_SOURCE_LIVE);
    srcSimRadio->setToolTip("Current from the Current file; voltage, platform current and noise are simulated");
    srcFileRadio->setToolTip("Measured voltage and current: an OpenEPT recording (Voltage,VolTime,Current,CurTime)\n"
                             "or a dataset (time_s,i_meas_A,v_meas_V[,soc_true]). Nothing is simulated.");
    srcLiveRadio->setToolTip("Measured voltage and current streamed by a connected OpenEPT device");

    QLineEdit   *measuredEdit = new QLineEdit(measuredFilePath);
    measuredEdit->setPlaceholderText("OpenEPT recording or dataset .csv");
    QPushButton *measuredBtn  = new QPushButton(style()->standardIcon(QStyle::SP_DirOpenIcon), "Browse...");
    connect(measuredBtn, &QPushButton::clicked, dialog.get(), [=, dlg = dialog.get()]() {
        const QString picked = QFileDialog::getOpenFileName(
            dlg, "Select measured data", measuredEdit->text().isEmpty() ? PARAMS_DIR : QFileInfo(measuredEdit->text()).absolutePath(),
            "CSV / text (*.csv *.txt);;All files (*)");
        if (!picked.isEmpty()) measuredEdit->setText(picked);
    });
    QHBoxLayout *measuredRow = new QHBoxLayout();
    measuredRow->addWidget(measuredEdit, 1);
    measuredRow->addWidget(measuredBtn);

    QComboBox *liveCombo = new QComboBox();
    if (liveSourceProvider)
        for (const auto &d : liveSourceProvider()) liveCombo->addItem(d.first);
    const bool liveAvailable = liveCombo->count() > 0;
    if (!liveAvailable)
        liveCombo->addItem(liveSourceProvider ? "(no connected device)" : "(only inside the OpenEPT GUI)");
    if (liveAvailable && liveCombo->findText(liveSourceName) >= 0)
        liveCombo->setCurrentIndex(liveCombo->findText(liveSourceName));
    srcLiveRadio->setEnabled(liveAvailable);

    QCheckBox *invertCheck = new QCheckBox("Invert current sign (algorithms expect > 0 = discharge)");
    invertCheck->setChecked(invertMeasuredCurrent);

    QVBoxLayout *sourceLayout = new QVBoxLayout();
    sourceLayout->setSpacing(4);
    sourceLayout->addWidget(srcSimRadio);
    sourceLayout->addWidget(srcFileRadio);
    sourceLayout->addLayout(measuredRow);
    sourceLayout->addWidget(srcLiveRadio);
    sourceLayout->addWidget(liveCombo);
    sourceLayout->addWidget(invertCheck);
    simulationForm->addRow("Data source:", sourceLayout);

    (dataSource == DATA_SOURCE_LIVE && liveAvailable ? srcLiveRadio
     : dataSource == DATA_SOURCE_FILE ? srcFileRadio : srcSimRadio)->setChecked(true);

    QGroupBox *simulationGroup = new QGroupBox("Simulation");
    simulationGroup->setLayout(simulationForm);

    // ── Plots: one checkbox per plot dock ────────────────────────────────────
    const QStringList dockLabels = { "Battery current", "System current",
                                     "Platform current", "Battery voltage", "SoC" };
    const QList<QDockWidget *> docks = plotDocks();

    QGridLayout *plotsLayout = new QGridLayout();
    plotsLayout->setHorizontalSpacing(16);
    plotsLayout->setVerticalSpacing(6);
    QList<QCheckBox *> dockCheckBoxes;
    for (int i = 0; i < docks.size(); i++) {
        QCheckBox *cb = new QCheckBox(dockLabels[i]);
        cb->setChecked(docks[i]->isVisible());
        plotsLayout->addWidget(cb, i % 3, i / 3);
        dockCheckBoxes << cb;
    }
    plotsLayout->setRowStretch(3, 1);

    QGroupBox *plotsGroup = new QGroupBox("Plots");
    plotsGroup->setLayout(plotsLayout);

    // ── Input files ──────────────────────────────────────────────────────────
    // The default path is used only until a file is picked; after that the
    // last choice is remembered between dialogs.
    // Flags are not picked here: each algo reads FLAGS_DIR/flags_<algo>.csv.
    // usedByMeasured: the measured sources only need the battery files of the algorithms
    struct fileRow_t { const char *label; QString *path; QString defaultPath; bool usedByMeasured;
                       QLineEdit *edit; QPushButton *button; };
    fileRow_t fileRows[] = {
        { "Current",    &currentPath,    INPUTS_DIR + "/current/realistic_seed1_97min.csv", false, nullptr, nullptr },
        { "OCV poly",   &ocvPolyPath,    INPUTS_DIR + "/battery/ocv_poly_10.csv",           true,  nullptr, nullptr },
        { "OCV",        &ocvSocPath,     INPUTS_DIR + "/battery/ocv.csv",                   false, nullptr, nullptr },
        { "Parameters", &parametersPath, INPUTS_DIR + "/battery/parameters.csv",            true,  nullptr, nullptr },
        { "Noise",      &noisePath,      INPUTS_DIR + "/noise/realistic_seed1_97min.csv",   false, nullptr, nullptr },
    };

    QGridLayout *filesGrid = new QGridLayout();
    filesGrid->setHorizontalSpacing(8);
    filesGrid->setVerticalSpacing(6);
    filesGrid->setColumnStretch(1, 1);
    int fileRowIdx = 0;
    for (fileRow_t &file : fileRows) {
        file.edit = new QLineEdit(file.path->isEmpty() ? file.defaultPath : *file.path);
        file.edit->setReadOnly(true);
        file.edit->setToolTip(file.edit->text());
        file.edit->setCursorPosition(0);

        QPushButton *pickBtn = new QPushButton(style()->standardIcon(QStyle::SP_DirOpenIcon), "Browse...");
        file.button          = pickBtn;
        QLineEdit   *edit    = file.edit;
        const QString title  = QString("Select %1 file").arg(file.label);
        connect(pickBtn, &QPushButton::clicked, dialog.get(), [=, dlg = dialog.get()]() {
            const QString picked = QFileDialog::getOpenFileName(
                dlg, title, QFileInfo(edit->text()).absolutePath(), "CSV files (*.csv);;All files (*)");
            if (picked.isEmpty()) return;   // cancelled
            edit->setText(picked);
            edit->setToolTip(picked);
        });

        filesGrid->addWidget(new QLabel(QString(file.label) + ":"), fileRowIdx, 0, Qt::AlignRight);
        filesGrid->addWidget(file.edit, fileRowIdx, 1);
        filesGrid->addWidget(pickBtn,   fileRowIdx, 2);
        fileRowIdx++;
    }

    QGroupBox *inputFilesGroup = new QGroupBox("Input Files");
    inputFilesGroup->setLayout(filesGrid);

    // Measured sources: no current profile, no battery model, no End SoC;
    // a file always runs offline, a device always live
    auto updateSourceWidgets = [=, rows = &fileRows]() {
        const int  src       = sourceBtnGroup->checkedId();
        const bool simulated = src == DATA_SOURCE_SIMULATED;
        onlineRadio->setEnabled(simulated);
        offlineRadio->setEnabled(simulated);
        endSocSpin->setEnabled(simulated);
        measuredEdit->setEnabled(src == DATA_SOURCE_FILE);
        measuredBtn->setEnabled(src == DATA_SOURCE_FILE);
        liveCombo->setEnabled(src == DATA_SOURCE_LIVE);
        invertCheck->setEnabled(!simulated);
        for (fileRow_t &f : *rows) {
            f.edit->setEnabled(simulated || f.usedByMeasured);
            f.button->setEnabled(simulated || f.usedByMeasured);
        }
    };
    connect(sourceBtnGroup, &QButtonGroup::idToggled, dialog.get(), [=](int, bool on) { if (on) updateSourceWidgets(); });
    updateSourceWidgets();

    // Picking a current also picks its own noise (inputs/noise/<current name>.csv,
    // written by make_current.py / make_noise.py) when that file exists.
    {
        QLineEdit *currentEdit = fileRows[0].edit;
        QLineEdit *noiseEdit   = fileRows[4].edit;
        connect(currentEdit, &QLineEdit::textChanged, dialog.get(), [=](const QString &current) {
            const QString noise = INPUTS_DIR + "/noise/" + QFileInfo(current).completeBaseName() + ".csv";
            if (QFileInfo::exists(noise)) {
                noiseEdit->setText(noise);
                noiseEdit->setToolTip(noise);
            }
        });
    }

    // ── Algorithms: controls left, table right ───────────────────────────────
    QComboBox   *algoCombo     = new QComboBox();
    QComboBox   *platformCombo = new QComboBox();
    QComboBox   *modeCombo     = new QComboBox();
    QSpinBox    *periodSpin    = new QSpinBox();
    QSpinBox    *batterySpin   = new QSpinBox();
    QSpinBox    *socErrorSpin  = new QSpinBox();
    QSpinBox    *healthSpin    = new QSpinBox();
    QPushButton *addBtn        = new QPushButton("Add to list  →");
    QComboBox   *sweepCombo    = new QComboBox();
    QLineEdit   *sweepEdit     = new QLineEdit();
    QPushButton *sweepBtn      = new QPushButton("Add sweep  →");

    for (algoId_t id = 0; id < AlgoRegistry::count(); id++)
        algoCombo->addItem(AlgoRegistry::name(id), (int)id);
    for (int p = 0; p < PLATFORM_COUNT; p++)
        platformCombo->addItem(platformName((platformType_e)p), p);
    for (const periodModeChoice_t &choice : PERIOD_MODE_CHOICES)
        modeCombo->addItem(choice.label, (int)choice.mode);
    for (int p = 0; p < SWEEP_COUNT; p++)
        sweepCombo->addItem(SWEEP_CHOICES[p].label, p);

    batterySpin->setRange(10, 100000);
    batterySpin->setValue(DEFAULT_BATTERY_MAH);
    batterySpin->setSuffix(" mAh");
    batterySpin->setToolTip("Nominal battery capacity, the algorithm is told this capacity");
    socErrorSpin->setRange(-100, 100);
    socErrorSpin->setValue(0);
    socErrorSpin->setSuffix(" %");
    socErrorSpin->setToolTip("Wrong initial SoC: the algorithm starts at initial SoC + this error.\n"
                             "The Simulator Log shows how long it takes to converge.");
    healthSpin->setRange(10, 100);
    healthSpin->setValue(100);
    healthSpin->setSuffix(" %");
    healthSpin->setToolTip("Aged battery: the real capacity is Battery x health,\n"
                           "the algorithm still assumes the nominal Battery capacity.\n"
                           "Simulated source only (a measured battery is what it is).");
    sweepEdit->setText(SWEEP_CHOICES[0].defaultValues);
    sweepEdit->setToolTip(SWEEP_CHOICES[0].hint);
    sweepBtn->setToolTip("Add one row per value: the settings above, with the swept parameter changed");
    connect(sweepCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), [=](int p) {
        sweepEdit->setText(SWEEP_CHOICES[p].defaultValues);
        sweepEdit->setToolTip(SWEEP_CHOICES[p].hint);
    });

    periodSpin->setRange(1, 100000);
    periodSpin->setValue(100);
    periodSpin->setSuffix(" samples");
    periodSpin->setEnabled(false);
    periodSpin->setToolTip("Used only when Mode is fixed period");

    connect(modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), [=]() {
        periodSpin->setEnabled(modeCombo->currentData().toInt() == ALGO_PERIOD_FIXED);
    });

    QFormLayout *controlsForm = new QFormLayout();
    controlsForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    controlsForm->setHorizontalSpacing(10);
    controlsForm->setVerticalSpacing(8);
    controlsForm->addRow("Algorithm:", algoCombo);
    controlsForm->addRow("Platform:",  platformCombo);
    controlsForm->addRow("Mode:",      modeCombo);
    controlsForm->addRow("Period:",    periodSpin);
    controlsForm->addRow("Battery:",   batterySpin);
    controlsForm->addRow("SoC error:", socErrorSpin);
    controlsForm->addRow("Health:",    healthSpin);
    controlsForm->addRow("",           addBtn);
    QFrame *sweepLine = new QFrame();
    sweepLine->setFrameShape(QFrame::HLine);
    sweepLine->setFrameShadow(QFrame::Sunken);
    controlsForm->addRow(sweepLine);
    controlsForm->addRow("Sweep:",     sweepCombo);
    controlsForm->addRow("Values:",    sweepEdit);
    controlsForm->addRow("",           sweepBtn);

    QWidget *controlsWidget = new QWidget();
    QVBoxLayout *controlsOuter = new QVBoxLayout(controlsWidget);
    controlsOuter->setContentsMargins(0, 0, 0, 0);
    controlsOuter->addLayout(controlsForm);
    controlsOuter->addStretch();
    controlsWidget->setFixedWidth(CONFIG_CONTROLS_WIDTH);

    QTableWidget *algoTable = new QTableWidget(0, ALGO_TABLE_COL_COUNT);
    algoTable->setHorizontalHeaderLabels({"Algorithm", "Platform", "Mode", "Period", "Battery", "SoC error", "Health"});
    algoTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);   // no cut values
    algoTable->horizontalHeader()->setStretchLastSection(true);
    algoTable->verticalHeader()->setVisible(true);
    algoTable->verticalHeader()->setDefaultAlignment(Qt::AlignCenter);
    algoTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    algoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    algoTable->setAlternatingRowColors(true);
    algoTable->setShowGrid(false);
    algoTable->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    algoTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

    for (const algoTableRow_t &row : savedAlgoTableRows)
        appendAlgoTableRow(algoTable, row);

    QPushButton *removeBtn = new QPushButton(style()->standardIcon(QStyle::SP_TrashIcon), "Remove selected");
    QPushButton *clearBtn  = new QPushButton("Clear all");
    QLabel      *countLabel = new QLabel();
    auto updateAlgoCount = [=]() {
        const int n = algoTable->rowCount();
        countLabel->setText(n == 0 ? "No algorithms - add at least one"
                                   : QString("%1 run%2 to simulate").arg(n).arg(n == 1 ? "" : "s"));
        removeBtn->setEnabled(n > 0);
        clearBtn->setEnabled(n > 0);
    };
    updateAlgoCount();

    auto rowFromControls = [=]() {
        algoTableRow_t row;
        row.algo        = static_cast<algoId_t>        (algoCombo->currentData().toInt());
        row.platform    = static_cast<platformType_e>  (platformCombo->currentData().toInt());
        row.periodMode  = static_cast<algoPeriodMode_e>(modeCombo->currentData().toInt());
        row.period      = periodSpin->value();
        row.batteryMah  = batterySpin->value();
        row.socErrorPct = socErrorSpin->value();
        row.healthPct   = healthSpin->value();
        return row;
    };

    connect(addBtn, &QPushButton::clicked, [=]() {
        appendAlgoTableRow(algoTable, rowFromControls());
        updateAlgoCount();
    });

    QDialog *dialogPtr = dialog.get();
    connect(sweepBtn, &QPushButton::clicked, [=]() {
        const int param = sweepCombo->currentData().toInt();
        const QStringList values = sweepEdit->text().split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
        QList<algoTableRow_t> newRows;
        QStringList bad;
        for (const QString &v : values) {
            algoTableRow_t row = rowFromControls();
            bool ok = true;
            if (param == SWEEP_PLATFORM) {
                ok = false;
                for (int p = 0; p < PLATFORM_COUNT; p++)
                    if (QString(platformName((platformType_e)p)).compare(v, Qt::CaseInsensitive) == 0) {
                        row.platform = (platformType_e)p;
                        ok = true;
                    }
            } else {
                const int n = v.toInt(&ok);
                switch (param) {
                case SWEEP_PERIOD:    ok = ok && n >= 1 && n <= 100000; row.periodMode = ALGO_PERIOD_FIXED; row.period = n; break;
                case SWEEP_BATTERY:   ok = ok && n >= 10 && n <= 100000; row.batteryMah = n;  break;
                case SWEEP_SOC_ERROR: ok = ok && n >= -100 && n <= 100;  row.socErrorPct = n; break;
                case SWEEP_HEALTH:    ok = ok && n >= 10 && n <= 100;    row.healthPct = n;   break;
                }
            }
            if (ok) newRows << row; else bad << v;
        }
        if (!bad.isEmpty() || newRows.isEmpty()) {
            QMessageBox::warning(dialogPtr, "Sweep",
                QString("Values not understood: %1\n\n%2, separated by commas.")
                    .arg(bad.isEmpty() ? QString("(none)") : bad.join(", "), SWEEP_CHOICES[param].hint));
            return;
        }
        if (algoTable->rowCount() + newRows.size() > 40 &&
            QMessageBox::question(dialogPtr, "Sweep",
                QString("The list will have %1 runs. Each run simulates the whole data set, "
                        "so this can take a while. Continue?").arg(algoTable->rowCount() + newRows.size()))
                != QMessageBox::Yes)
            return;
        for (const algoTableRow_t &row : newRows) appendAlgoTableRow(algoTable, row);
        updateAlgoCount();
    });

    connect(removeBtn, &QPushButton::clicked, [=]() {
        QList<int> rows;
        for (QTableWidgetItem *item : algoTable->selectedItems())
            if (!rows.contains(item->row()))
                rows.append(item->row());
        std::sort(rows.rbegin(), rows.rend());   // remove from the bottom up
        for (int r : rows)
            algoTable->removeRow(r);
        updateAlgoCount();
    });

    connect(clearBtn, &QPushButton::clicked, [=]() {
        algoTable->setRowCount(0);
        updateAlgoCount();
    });

    QHBoxLayout *tableButtons = new QHBoxLayout();
    tableButtons->addWidget(countLabel);
    tableButtons->addStretch();
    tableButtons->addWidget(removeBtn);
    tableButtons->addWidget(clearBtn);

    QVBoxLayout *tableLayout = new QVBoxLayout();
    tableLayout->addWidget(algoTable, 1);
    tableLayout->addLayout(tableButtons);

    QGroupBox   *algoConfigGroup  = new QGroupBox("Algorithms");
    QHBoxLayout *algoConfigLayout = new QHBoxLayout();
    algoConfigLayout->setSpacing(16);
    algoConfigLayout->addWidget(controlsWidget);
    algoConfigLayout->addLayout(tableLayout, 1);
    algoConfigGroup->setLayout(algoConfigLayout);

    // ── Main layout ──────────────────────────────────────────────────────────
    //   Simulation | Plots
    //              | Input Files
    //   Algorithms
    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->setSpacing(12);
    // Plots and Input Files share the right column, so the Algorithms get the height
    QVBoxLayout *rightColumn = new QVBoxLayout();
    rightColumn->setSpacing(12);
    plotsGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    rightColumn->addWidget(plotsGroup);
    rightColumn->addWidget(inputFilesGroup);
    rightColumn->addStretch();
    topLayout->addWidget(simulationGroup, 2);
    topLayout->addLayout(rightColumn,     3);

    QDialogButtonBox *okCancel = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    okCancel->button(QDialogButtonBox::Ok)->setText("Apply");
    connect(okCancel, &QDialogButtonBox::accepted, dialog.get(), &QDialog::accept);
    connect(okCancel, &QDialogButtonBox::rejected, dialog.get(), &QDialog::reject);

    // Everything but Apply/Cancel scrolls, so the dialog fits any screen
    QWidget     *content       = new QWidget();
    QVBoxLayout *contentLayout = new QVBoxLayout(content);
    contentLayout->setSpacing(12);
    contentLayout->setContentsMargins(14, 10, 14, 4);
    contentLayout->addLayout(topLayout);
    contentLayout->addWidget(algoConfigGroup, 1);
    algoTable->setMinimumHeight(CONFIG_TABLE_MIN_HEIGHT);

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidget(content);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    content->setAutoFillBackground(false);
    scroll->viewport()->setAutoFillBackground(false);

    QVBoxLayout *mainLayout = new QVBoxLayout(dialog.get());
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(0, 0, 0, 12);
    okCancel->setContentsMargins(14, 0, 14, 0);
    mainLayout->addWidget(scroll, 1);
    mainLayout->addWidget(okCancel);

    fitDialogToScreen(dialog.get(), this, QSize(CONFIG_DIALOG_WIDTH, CONFIG_DIALOG_HEIGHT));

    if (dialog->exec() != QDialog::Accepted) return;

    /* ── Apply ───────────────────────────────────────────────────────────── */

    const dataSource_e newSource = static_cast<dataSource_e>(sourceBtnGroup->checkedId());
    const bool         measured  = newSource != DATA_SOURCE_SIMULATED;
    if (newSource == DATA_SOURCE_FILE && !QFileInfo::exists(measuredEdit->text().trimmed())) {
        QMessageBox::warning(this, "No measured file", "Select the file with the measured voltage and current.");
        return;
    }

    double newInitSoC = initSocSpin->value() / 100.0;
    double newEndSoC  = endSocSpin->value()  / 100.0;
    if (!measured && newInitSoC <= newEndSoC) {
        QMessageBox::warning(this, "Invalid SoC Settings", "Initial SoC must be greater than End SoC.");
        return;
    }
    initialSoC = newInitSoC;
    endSoC     = newEndSoC;

    // Each table row is one algo to simulate
    // TODO: periodMode/period are not passed to the container yet (BUG-10)
    QList<algoTableRow_t> rows;
    for (int r = 0; r < algoTable->rowCount(); r++)
        rows << readAlgoTableRow(algoTable, r);

    if (rows.isEmpty()) {
        QMessageBox::warning(this, "No Algo", "Add at least one algorithm.");
        return;
    }
    // Every algo needs the flags made for the selected current (simulated source only)
    if (!measured) {
        const QString pickedCurrent = fileRows[0].edit->text();
        QStringList missing;
        for (const algoTableRow_t &row : rows) {
            if (row.periodMode == ALGO_PERIOD_FIXED) continue;   // Fixed mode needs no flags
            const QString f = algoFlagsPath(row.algo, pickedCurrent);
            if (!QFileInfo::exists(f) && !missing.contains(f)) missing << f;
        }
        if (!missing.isEmpty()) {
            QMessageBox::warning(this, "Missing flags",
                QString("No flags for this current:\n%1\n\nGenerate them in the Params folder with:\n"
                        "python scripts/make_flags.py --current %2")
                    .arg(missing.join("\n"), QDir(PARAMS_DIR).relativeFilePath(pickedCurrent)));
            return;
        }
    }

    savedAlgoTableRows = rows;
    for (const algoTableRow_t &row : rows) {
        const double startPct = (measured ? 100.0 : initialSoC * 100.0) + row.socErrorPct;
        if (!measured && (startPct > 100.0 || startPct < 0.0)) {
            qDebug().noquote() << QString("%1: initial SoC %2 % + error %3 % is outside 0..100 %, the algorithm starts at %4 %")
                                      .arg(rowLabel(row)).arg(initialSoC * 100.0).arg(row.socErrorPct)
                                      .arg(std::clamp(startPct, 0.0, 100.0));
        }
    }

    clearAlgoTabs();
    stopMeasured();
    dataSource            = newSource;
    measuredFilePath      = measuredEdit->text().trimmed();
    liveSourceName        = liveCombo->currentText();
    invertMeasuredCurrent = invertCheck->isChecked();

    isOfflineMode = offlineRadio->isChecked();

    for (const fileRow_t &file : fileRows)
        *file.path = file.edit->text();

    for (int i = 0; i < docks.size(); i++)
        docks[i]->setVisible(dockCheckBoxes[i]->isChecked());
    redistributeDocks();

    currentBatteryPlot->clear();
    currentSystemPlot->clear();
    currentPlatformPlot->clear();
    voltagePlot->clear();
    socPlot->clear();

    if (measured) {
        // Measured V/I: only battery voltage, battery current and SoC have data
        currentSystemDock->setVisible(false);
        currentPlatformDock->setVisible(false);
        redistributeDocks();
        if (!configureMeasured(rows)) return;
        isOfflineMode = newSource == DATA_SOURCE_FILE;
        speedUpBtn->setEnabled(false);
        speedUpBtn->setText(isOfflineMode ? "Offline" : "Live");
        playBtn->setEnabled(true);
        setLed(ledConfigLabel, LED_GREEN);
        statusConfigLabel->setText(isOfflineMode ? "Configured: measured file" : "Configured: live device");
        return;
    }

    // One container per table row, each with its own model objects.
    // Online: all step together on the timer. Offline: each runs in its own thread.
    for (const algoTableRow_t &row : rows) {
        algoTab_t tab;
        tab.row          = row;
        tab.algo         = row.algo;
        tab.platform     = row.platform;
        tab.algoName     = rowLabel(row);
        tab.platformName = platformName(row.platform);
        tab.container    = new SimulatorContainer(row.algo, row.platform, this);

        configureContainer(tab.container, row, algoFlagsPath(row.algo, currentPath), isOfflineMode);

        connect(tab.container, &SimulatorContainer::loadError, this,
                [](const QString &msg) { qDebug() << "Load error:" << msg; });

        algoTabs.append(tab);
    }

    if (!loadAlgoTabsWithProgress()) {
        QMessageBox::warning(this, "Loading failed",
                             "Loading the input files failed, see the Log Console for details.");
        return;
    }

    speedUpBtn->setEnabled(false);
    if (isOfflineMode) {
        speedUpBtn->setText("Offline");
    } else {
        timerPeriodMs = ONLINE_TIMER_1X_MS;
        setSpeedFactor(1);
        setupOnlineGraphs();
    }

    playBtn->setEnabled(true);
    setLed(ledConfigLabel, LED_GREEN);
    statusConfigLabel->setText("Configured");
}

/*******************************************************************************
 * Run progress in the status bar
 *   "42%   sim 01:23:10 / 04:51:40   elapsed 0:12   ~0:16 left"
 ******************************************************************************/
namespace {
QString formatClock(double seconds, bool alwaysHours)
{
    const int total = std::max(0, (int)std::lround(seconds));
    const int h = total / 3600, m = (total / 60) % 60, s = total % 60;
    if (h > 0 || alwaysHours)
        return QString("%1:%2:%3").arg(h, 2, 10, QChar('0')).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}
}

/* How far a run is: by samples, or by SoC when End SoC is reached earlier. */
double SimulatorWnd::runFractionOf(const SimulatorContainer *c, int sample) const
{
    const int    n        = c->getNumberOfSamples();
    const double bySample = (n > 0) ? double(sample) / n : 0.0;
    const double socRange = (initialSoC - endSoC) * 100.0;
    const double bySoc    = (socRange > 0.0)
                                ? (initialSoC * 100.0 - c->getStepValues().socBattery) / socRange : 0.0;
    return std::clamp(std::max(bySample, bySoc), 0.0, 1.0);
}

void SimulatorWnd::startRunProgress()
{
    runClock.start();
    pausedMs         = 0;
    runFraction      = 0.0;
    runSimTimeS      = 0.0;
    runTotalSimTimeS = algoTabs.isEmpty() ? 0.0
                     : algoTabs[0].container->getNumberOfSamples() * SAMPLE_PERIOD_S;
    updateRunProgress(0.0, 0.0);
}

void SimulatorWnd::updateRunProgress(double fraction, double simTimeS)
{
    runFraction = fraction;
    runSimTimeS = simTimeS;

    const double elapsedS = (runClock.elapsed() - pausedMs) / 1000.0;
    QString text = QString("%p%   sim %1 / %2   elapsed %3")
                       .arg(formatClock(simTimeS, true), formatClock(runTotalSimTimeS, true),
                            formatClock(elapsedS, false));
    if (fraction > 0.002 && elapsedS > 2.0)   // enough to estimate the rate
        text += QString("   ~%1 left").arg(formatClock(elapsedS * (1.0 - fraction) / fraction, false));
    else
        text += "   estimating...";

    progressBar->setFormat(text);
    progressBar->setValue((int)(fraction * 100.0));
}

void SimulatorWnd::finishRunProgress(bool done)
{
    if (!done) {                                   // stopped
        progressBar->setValue(0);
        progressBar->setFormat("Stopped");
        return;
    }
    const double elapsedS = (runClock.elapsed() - pausedMs) / 1000.0;
    progressBar->setValue(100);
    progressBar->setFormat(QString("Done   sim %1   in %2")
                               .arg(formatClock(runSimTimeS, true), formatClock(elapsedS, false)));
}

/* Loads the input files of every algo in a worker thread, so the window stays
 * responsive, and shows which file is being loaded and how far it is. */
bool SimulatorWnd::loadAlgoTabsWithProgress()
{
    const int tabCount  = algoTabs.size();
    const int stepCount = LOAD_STEPS_PER_ALGO;

    QProgressDialog progress("Loading...", QString(), 0, tabCount * stepCount, this);
    progress.setWindowTitle("Loading configuration");
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setMinimumWidth(LOAD_DIALOG_WIDTH);
    progress.setAutoClose(false);
    progress.setAutoReset(false);
    progress.setValue(0);

    QList<SimulatorContainer *> containers;
    for (int i = 0; i < tabCount; i++) {
        containers << algoTabs[i].container;
        const QString name = algoTabs[i].algoName + " [" + algoTabs[i].platformName + "]";
        connect(algoTabs[i].container, &SimulatorContainer::loadProgress, &progress,
                [&progress, i, tabCount, stepCount, name](int step, int, const QString &fileName) {
                    progress.setValue(i * stepCount + step);
                    progress.setLabelText(QString("%1   (%2 of %3)\nLoading %4 ...")
                                              .arg(name).arg(i + 1).arg(tabCount).arg(fileName));
                }, Qt::QueuedConnection);
    }

    QFutureWatcher<bool> watcher;
    QEventLoop           loop;
    connect(&watcher, &QFutureWatcher<bool>::finished, &loop, &QEventLoop::quit);
    watcher.setFuture(QtConcurrent::run([containers]() {
        for (SimulatorContainer *c : containers)
            if (!c->loadFiles()) return false;
        return true;
    }));
    loop.exec();   // GUI keeps running (progress updates) until loading is done

    const bool ok = watcher.result();
    if (ok) {
        progress.setLabelText("Preparing simulation ...");
        progress.setValue(tabCount * stepCount);
        for (algoTab_t &tab : algoTabs)
            tab.container->reset(initialSoC);
    }
    return ok;
}

void SimulatorWnd::configureContainer(SimulatorContainer *container, const algoTableRow_t &row,
                                      const QString &flagsPath, bool offline)
{
    container->setCurrentPath(currentPath);
    container->setOcvPolyPath(ocvPolyPath);
    container->setOcvSocPath(ocvSocPath);
    container->setParamsPath(parametersPath);
    container->setNoisePath(noisePath);
    container->setFlagsPath(flagsPath);
    container->setSelectedAlgo(row.algo);
    container->setPeriodMode(row.periodMode, row.period);
    container->setPlatform(row.platform);
    // Aged battery: the model has the real capacity, the algorithm assumes the nominal one
    container->setBatteryCapacityMah(row.batteryMah * row.healthPct / 100.0);
    container->setAlgoCapacityMah(row.batteryMah);
    container->setAlgoSocOffset(row.socErrorPct / 100.0);
    container->setOfflineMode(offline);
}

void SimulatorWnd::clearAlgoTabs()
{
    for (algoTab_t &tab : algoTabs)
        delete tab.container;
    algoTabs.clear();
}

/*******************************************************************************
 * onSimulationSettingsClicked
 ******************************************************************************/
void SimulatorWnd::onSimulationSettingsClicked()
{
    if (algoTabs.isEmpty()) {
        QMessageBox::information(this, "No Simulation", "Run a simulation first.");
        return;
    }

    std::unique_ptr<QDialog> dialog(new QDialog(this));
    dialog->setWindowTitle("Simulation Display Settings");
    dialog->resize(DISPLAY_DIALOG_WIDTH, DISPLAY_DIALOG_HEIGHT);
    dialog->setSizeGripEnabled(true);
    dialog->setStyleSheet(DIALOG_STYLE);

    // Algorithms, each with the color it has in the plots
    QVBoxLayout *algoLayout = new QVBoxLayout();
    algoLayout->setSpacing(6);
    QList<QCheckBox *> algoCheckBoxes;
    for (int i = 0; i < algoTabs.size(); i++) {
        QPixmap swatch(14, 14);
        swatch.fill(COMPARE_COLORS[i % COMPARE_COLORS.size()]);
        QCheckBox *cb = new QCheckBox(algoTabs[i].algoName + "   [" + algoTabs[i].platformName + "]");
        cb->setIcon(QIcon(swatch));
        cb->setChecked(isAlgoVisible(i));
        algoLayout->addWidget(cb);
        algoCheckBoxes << cb;
    }

    QPushButton *allBtn  = new QPushButton("Select all");
    QPushButton *noneBtn = new QPushButton("Select none");
    connect(allBtn,  &QPushButton::clicked, dialog.get(), [=]() { for (QCheckBox *cb : algoCheckBoxes) cb->setChecked(true);  });
    connect(noneBtn, &QPushButton::clicked, dialog.get(), [=]() { for (QCheckBox *cb : algoCheckBoxes) cb->setChecked(false); });
    QHBoxLayout *selectLayout = new QHBoxLayout();
    selectLayout->addWidget(allBtn);
    selectLayout->addWidget(noneBtn);
    selectLayout->addStretch();
    algoLayout->addSpacing(4);
    algoLayout->addLayout(selectLayout);

    QGroupBox *algoGroup = new QGroupBox("Algorithms shown in the plots");
    algoGroup->setLayout(algoLayout);

    // Outputs
    QVBoxLayout *outputLayout     = new QVBoxLayout();
    QCheckBox   *socErrorCheckBox = new QCheckBox("SoC error difference (algo SoC - battery SoC)");
    socErrorCheckBox->setChecked(showSocErrorOutput);
    outputLayout->addWidget(socErrorCheckBox);

    QGroupBox *outputGroup = new QGroupBox("Output plots");
    outputGroup->setLayout(outputLayout);

    QDialogButtonBox *okCancel = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    okCancel->button(QDialogButtonBox::Ok)->setText("Apply");
    connect(okCancel, &QDialogButtonBox::accepted, dialog.get(), &QDialog::accept);
    connect(okCancel, &QDialogButtonBox::rejected, dialog.get(), &QDialog::reject);

    QVBoxLayout *mainLayout = new QVBoxLayout(dialog.get());
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(14, 10, 14, 12);
    mainLayout->addWidget(algoGroup);
    mainLayout->addWidget(outputGroup);
    mainLayout->addStretch();
    mainLayout->addWidget(okCancel);

    if (dialog->exec() != QDialog::Accepted) return;

    visibleAlgosInCompare.clear();
    for (QCheckBox *cb : algoCheckBoxes)
        visibleAlgosInCompare << cb->isChecked();
    showSocErrorOutput = socErrorCheckBox->isChecked();

    replotAlgoComparison();

    if (showSocErrorOutput)
        emit sigOpenOutputWindow();
}

/*******************************************************************************
 * Results: plots
 ******************************************************************************/
bool SimulatorWnd::isAlgoVisible(int tabIndex) const
{
    return (tabIndex < visibleAlgosInCompare.size()) ? visibleAlgosInCompare[tabIndex] : true;
}

void SimulatorWnd::replotAlgoComparison()
{
    // Plots that show one graph per algo
    const QList<SimPlot *> comparePlots = { socPlot, voltagePlot, currentBatteryPlot, currentPlatformPlot };

    for (SimPlot *plot : comparePlots) plot->clearAllGraphs();
    currentSystemPlot->clearAllGraphs();
    for (SimPlot *plot : comparePlots) plot->enableLegend(true);

    // System current and system SoC are the same for every algo -> taken from the first tab
    const simulatorSamples_t &first = algoTabs[0].samples;

    socPlot->setGraphLineStyle(0, Qt::DotLine, QColor(0, 0, 0), "SoC Isys");
    socPlot->setGraphLineWidth(0, COMPARE_LINE_WIDTH);
    socPlot->setGraphData(0, first.soc.system, first.time);

    currentSystemPlot->setGraphData(0, first.current.system, first.time);

    int socGraphIdx = 1;   // graph 0 is "SoC Isys"
    int graphIdx    = 0;

    for (int i = 0; i < algoTabs.size(); i++) {
        if (!isAlgoVisible(i)) continue;

        const algoTab_t          &tab   = algoTabs[i];
        const simulatorSamples_t &s     = tab.samples;
        QColor                    color = COMPARE_COLORS[i % COMPARE_COLORS.size()];

        // SoC: battery reference (dashed) + algo output
        socPlot->addLineGraphWithStyle(color.lighter(140), tab.algoName + " SoCBat", Qt::DashLine, COMPARE_LINE_WIDTH);
        socPlot->setGraphData(socGraphIdx++, s.soc.battery, s.time);

        socPlot->addLineGraph(color, tab.algoName + " AlgoSoC");
        socPlot->setGraphLineWidth(socGraphIdx, COMPARE_LINE_WIDTH);
        socPlot->setGraphData(socGraphIdx++, s.soc.algo, s.time);

        plotAlgoSeries(voltagePlot,         graphIdx, color, tab.algoName, s.voltage.battery,  s.time, COMPARE_LINE_WIDTH);
        plotAlgoSeries(currentBatteryPlot,  graphIdx, color, tab.algoName, s.current.battery,  s.time, COMPARE_LINE_WIDTH);
        plotAlgoSeries(currentPlatformPlot, graphIdx, color, tab.algoName, s.current.platform, s.time, COMPARE_LINE_WIDTH);
        graphIdx++;
    }

    for (SimPlot *plot : comparePlots) plot->replotAll();
}

void SimulatorWnd::onOutputSimulationChecked()
{
    // Already open -> just bring it to front
    if (outputDock) {
        outputDock->show();
        outputDock->raise();
        outputDock->activateWindow();
        return;
    }

    // Same kind of dock as the other plots (maximize, float, dock, close),
    // but it starts floating. Closing it deletes it.
    socErrorDiffPlot = new SimPlot(400, 100, false, this);
    socErrorDiffPlot->setTitle("SoC Error Difference");
    socErrorDiffPlot->setYLabel("[%]");
    socErrorDiffPlot->setXLabel("[s]");
    socErrorDiffPlot->clearAllGraphs();
    socErrorDiffPlot->enableLegend(true);

    outputDock = createDock("Output Simulation", socErrorDiffPlot);
    outputDock->setAttribute(Qt::WA_DeleteOnClose);
    connect(outputDock, &QObject::destroyed, this, [this]() {
        outputDock       = nullptr;
        socErrorDiffPlot = nullptr;
    });
    addDockWidget(Qt::RightDockWidgetArea, outputDock);
    outputDock->setFloating(true);
    outputDock->resize(1000, 600);
    outputDock->move(geometry().center() - QPoint(500, 300));

    int graphIdx = 0;
    for (int i = 0; i < algoTabs.size(); i++) {
        if (!isAlgoVisible(i)) continue;

        const algoTab_t          &tab = algoTabs[i];
        const simulatorSamples_t &s   = tab.samples;

        // Algo SoC - battery reference SoC [%]
        int size = qMin(s.soc.algo.size(), s.soc.battery.size());
        QVector<double> socError;
        socError.reserve(size);
        double sumSq = 0.0, sumAbs = 0.0, sum = 0.0, maxAbs = 0.0;
        for (int j = 0; j < size; j++) {
            const double e = s.soc.algo[j] - s.soc.battery[j];
            socError.append(e);
            sumSq  += e * e;
            sumAbs += std::abs(e);
            sum    += e;
            maxAbs  = std::max(maxAbs, std::abs(e));
        }

        // Legend: name + error statistics over the whole run [%]
        QString label = tab.algoName;
        if (size > 0) {
            label += QString("   RMSE %1 %   MAE %2 %   max %3 %   bias %4 %")
                         .arg(std::sqrt(sumSq / size), 0, 'f', 2)
                         .arg(sumAbs / size,           0, 'f', 2)
                         .arg(maxAbs,                  0, 'f', 2)
                         .arg(sum / size,              0, 'f', 2);
        }

        plotAlgoSeries(socErrorDiffPlot, graphIdx, SOC_ERROR_COLORS[i % SOC_ERROR_COLORS.size()],
                       label, socError, s.time, PLOT_LINE_WIDTH);
        graphIdx++;
    }

    socErrorDiffPlot->replotAll();
    outputDock->show();
}

/*******************************************************************************
 * Results: log info dialog
 ******************************************************************************/
void SimulatorWnd::onLogInfoClicked()
{
    std::unique_ptr<QDialog> dialog(new QDialog(this));
    dialog->setWindowTitle("Simulator Log");
    fitDialogToScreen(dialog.get(), this, QSize(LOG_DIALOG_WIDTH, LOG_DIALOG_HEIGHT));
    dialog->setSizeGripEnabled(true);

    QVBoxLayout *layout = new QVBoxLayout(dialog.get());
    QTableWidget *copySource = nullptr;

    // Offline simulation and measured data have results tables (simulated online: TODO)
    QStringList                       columns;
    QVector<QVector<resultSection_t>> results;
    if (dataSource != DATA_SOURCE_SIMULATED && measuredRunner && !measT.isEmpty()) {
        const QStringList names = measuredLabels;
        for (int i = 0; i < names.size(); i++) {
            columns << names[i];
            results << measuredResults(i);
        }
    } else if (dataSource == DATA_SOURCE_SIMULATED && isOfflineMode) {
        for (const algoTab_t &tab : algoTabs) {
            columns << tab.algoName + " [" + tab.platformName + "]";
            results << computeResults(tab);
        }
    }
    if (!columns.isEmpty()) {

        QTabWidget *tabWidget = new QTabWidget(dialog.get());
        tabWidget->setDocumentMode(true);

        // All algos side by side, so values are easy to compare
        if (columns.size() > 1) {
            copySource = createResultsTable(columns, results);
            tabWidget->addTab(copySource, "Comparison");
        }
        for (int i = 0; i < columns.size(); i++) {
            QTableWidget *table = createResultsTable({ columns[i] }, { results[i] });
            if (!copySource) copySource = table;
            tabWidget->addTab(table, columns[i]);
        }
        // Sweep: runs side by side with the swept parameters, plus plots
        if (columns.size() > 1)
            tabWidget->insertTab(1, createSweepTab(tabWidget), "Sweep");
        connect(tabWidget, &QTabWidget::currentChanged, dialog.get(), [&copySource, tabWidget](int) {
            QWidget *w = tabWidget->currentWidget();
            copySource = qobject_cast<QTableWidget *>(w);
            if (!copySource && w) copySource = w->findChild<QTableWidget *>();
        });
        layout->addWidget(tabWidget);
    }

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    QPushButton *copyBtn = buttons->addButton("Copy table", QDialogButtonBox::ActionRole);
    copyBtn->setToolTip("Copy the shown table (tab separated, pastes into Excel/LibreOffice)");
    copyBtn->setEnabled(copySource != nullptr);
    connect(copyBtn, &QPushButton::clicked, dialog.get(), [&copySource]() {
        if (!copySource) return;
        QStringList lines;
        for (int r = 0; r < copySource->rowCount(); r++) {
            QStringList cells;
            for (int c = 0; c < copySource->columnCount(); c++) {
                QTableWidgetItem *item = copySource->item(r, c);
                cells << (item ? item->text().trimmed() : QString());
            }
            lines << cells.join('\t');
        }
        QStringList header;
        for (int c = 0; c < copySource->columnCount(); c++) {
            QTableWidgetItem *h = copySource->horizontalHeaderItem(c);
            header << (h ? h->text() : QString());
        }
        QGuiApplication::clipboard()->setText(header.join('\t') + '\n' + lines.join('\n'));
    });
    connect(buttons, &QDialogButtonBox::rejected, dialog.get(), &QDialog::reject);
    layout->addWidget(buttons);

    dialog->exec();
}

/* Sweep tab of the Simulator Log: one table row per run with its parameters and
 * results, a plot of the error against the swept parameter and, depending on the
 * sweep, the convergence time (initial SoC error) or accuracy vs cost. */
QWidget *SimulatorWnd::createSweepTab(QWidget *parent) const
{
    struct sweepRun_t {
        algoTableRow_t row;
        QString        label;
        QString        platform;
        double rmse = 0.0, mae = 0.0, maxErr = 0.0, bias = 0.0;
        double cost = 0.0;        // simulated: algo time cost [s], measured: executions
        double chargeAlgo = -1.0; // [mAh], simulated only
        double convS = -1.0;      // [s], -1: not converged
        bool   haveError = true;
    };
    const bool measured = dataSource != DATA_SOURCE_SIMULATED;
    QVector<sweepRun_t> runs;

    if (measured) {
        const bool haveRef = !measRef.isEmpty();
        for (int a = 0; a < measSoc.size() && a < measuredRows.size(); a++) {
            sweepRun_t r;
            r.row       = measuredRows[a];
            r.row.healthPct = 100;   // not used on measured data
            r.label     = measuredLabels.value(a);
            r.platform  = "-";
            r.cost      = measuredRunner->executions(a);
            r.haveError = haveRef && measRef.size() == measSoc[a].size();
            if (r.haveError) {
                for (int k = 0; k < measRef.size(); k++) {
                    const double e = measSoc[a][k] - measRef[k];
                    r.rmse += e * e; r.mae += std::fabs(e); r.bias += e;
                    r.maxErr = std::max(r.maxErr, std::fabs(e));
                }
                r.rmse = std::sqrt(r.rmse / measRef.size());
                r.mae /= measRef.size();
                r.bias /= measRef.size();
                r.convS = convergenceTimeS(measT, measSoc[a], measRef, SOC_CONVERGENCE_BAND_PCT);
            }
            runs << r;
        }
    } else {
        for (const algoTab_t &tab : algoTabs) {
            sweepRun_t r;
            r.row      = tab.row;
            r.label    = tab.algoName;
            r.platform = tab.platformName;
            r.rmse     = tab.analysis.rmse;
            r.mae      = tab.analysis.mae;
            r.maxErr   = tab.analysis.maxErr;
            r.bias     = tab.analysis.bias;
            r.convS    = convergenceTimeS(tab.samples.time, tab.samples.soc.algo, tab.samples.soc.battery,
                                          SOC_CONVERGENCE_BAND_PCT);
            // Algo time cost as in the results table: operating time lost to the algorithm
            // (maximal - system operating time = charge algo / avg system current)
            const simulationStepValues_t &last = tab.container->getStepValues();
            const double avgSysCurrMa = tab.avgSystemCurrent * 1000.0;
            r.chargeAlgo = last.charge.algo;
            r.cost = avgSysCurrMa > 0.0 ? last.charge.algo / avgSysCurrMa * 3600.0 : 0.0;
            runs << r;
        }
    }

    // Which parameters differ between the runs
    auto paramValue = [](const sweepRun_t &r, int p) -> double {
        switch (p) {
        case SWEEP_PERIOD:    return effectivePeriodSamples(r.row);
        case SWEEP_PLATFORM:  return r.row.platform;
        case SWEEP_BATTERY:   return r.row.batteryMah;
        case SWEEP_SOC_ERROR: return r.row.socErrorPct;
        case SWEEP_HEALTH:    return r.row.healthPct;
        }
        return 0.0;
    };
    // Swept: two runs of the same algorithm with different values (the default
    // periods of different algorithms do not count as a period sweep)
    QList<int> varying;
    for (int p = 0; p < SWEEP_COUNT; p++) {
        if (measured && (p == SWEEP_PLATFORM || p == SWEEP_HEALTH)) continue;
        bool differs = false;
        for (int i = 0; i < runs.size() && !differs; i++)
            for (int j = i + 1; j < runs.size() && !differs; j++)
                differs = runs[i].row.algo == runs[j].row.algo && paramValue(runs[i], p) != paramValue(runs[j], p);
        if (differs) varying << p;
    }
    // Plot against the first numeric parameter that changes, platform only if nothing else does
    int xParam = -1;
    for (int p : varying) if (p != SWEEP_PLATFORM) { xParam = p; break; }
    if (xParam < 0 && varying.contains(SWEEP_PLATFORM)) xParam = SWEEP_PLATFORM;

    const QLocale numLocale(QLocale::English);
    auto num = [&](double v, int d) { return numLocale.toString(v, 'f', d); };

    // ── Table ────────────────────────────────────────────────────────────────
    QStringList header{ "Run", "Algorithm", "Platform", "Period", "Battery", "SoC error", "Health",
                        "RMSE [%]", "MAE [%]", "Max error [%]", "Bias [%]",
                        QString("Converged (±%1 %)").arg(SOC_CONVERGENCE_BAND_PCT) };
    header << (measured ? "Executions" : "Charge algo [mAh]");
    if (!measured) header << "Algo time cost [s]";

    QTableWidget *table = new QTableWidget(runs.size(), header.size());
    table->setHorizontalHeaderLabels(header);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::ContiguousSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->setSortingEnabled(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(false);
    QFont valueFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    valueFont.setPointSize(RESULTS_FONT_SIZE);

    for (int i = 0; i < runs.size(); i++) {
        const sweepRun_t &r = runs[i];
        QStringList cells{ QString::number(i + 1), algoDisplayName(r.row.algo), r.platform,
                           periodText(effectivePeriodSamples(r.row)), batteryLabel(r.row.batteryMah),
                           socErrorText(r.row.socErrorPct), measured ? QString("-") : QString("%1 %").arg(r.row.healthPct) };
        if (r.haveError)
            cells << num(r.rmse, 3) << num(r.mae, 3) << num(r.maxErr, 3) << num(r.bias, 3)
                  << (r.convS < 0.0 ? QString("never") : shortDuration(r.convS));
        else
            cells << "-" << "-" << "-" << "-" << "-";
        if (measured) cells << numLocale.toString(static_cast<qlonglong>(r.cost));
        else          cells << num(r.chargeAlgo, 6) << num(r.cost, 3);
        for (int c = 0; c < cells.size(); c++) {
            QTableWidgetItem *item = new QTableWidgetItem(cells[c]);
            item->setTextAlignment(c <= 2 ? int(Qt::AlignLeft | Qt::AlignVCenter) : int(Qt::AlignRight | Qt::AlignVCenter));
            if (c >= 7) item->setFont(valueFont);
            if (c == 7) item->setBackground(QColor("#fff4d6"));
            table->setItem(i, c, item);
        }
    }

    // ── Plots ────────────────────────────────────────────────────────────────
    const QString xName = xParam >= 0 ? QString(SWEEP_CHOICES[xParam].label) : QString("Run");
    auto xOf = [&](const sweepRun_t &r, int index) { return xParam >= 0 ? paramValue(r, xParam) : index + 1.0; };

    // One line per group of runs that differ only in the plotted parameter
    auto groupKey = [&](const sweepRun_t &r) {
        algoTableRow_t key = r.row;
        switch (xParam) {
        case SWEEP_PERIOD:    key.periodMode = ALGO_PERIOD_FIXED; key.period = 0; break;
        case SWEEP_PLATFORM:  key.platform = PLATFORM_ESP32; break;
        case SWEEP_BATTERY:   key.batteryMah = DEFAULT_BATTERY_MAH; break;
        case SWEEP_SOC_ERROR: key.socErrorPct = 0; break;
        case SWEEP_HEALTH:    key.healthPct = 100; break;
        default: return QString("All runs");
        }
        QString name = algoDisplayName(key.algo);
        if (xParam != SWEEP_PERIOD) name = algoLabel(key.algo, effectivePeriodSamples(key));
        if (!measured && xParam != SWEEP_PLATFORM && varying.contains(SWEEP_PLATFORM))
            name += QString(" [%1]").arg(platformName(key.platform));
        if (xParam != SWEEP_BATTERY && key.batteryMah != DEFAULT_BATTERY_MAH) name += QString(", %1 mAh").arg(key.batteryMah);
        if (xParam != SWEEP_SOC_ERROR && key.socErrorPct != 0) name += ", SoC " + socErrorText(key.socErrorPct);
        if (xParam != SWEEP_HEALTH && key.healthPct != 100 && !measured) name += QString(", health %1 %").arg(key.healthPct);
        return name;
    };
    QStringList groups;
    for (const sweepRun_t &r : runs) if (!groups.contains(groupKey(r))) groups << groupKey(r);

    auto makePlot = [&](const QString &title, const QString &xLabel, const QString &yLabel, bool lines,
                        std::function<bool(const sweepRun_t &)> use,
                        std::function<double(const sweepRun_t &, int)> x,
                        std::function<double(const sweepRun_t &)> y) {
        SimPlot *plot = new SimPlot(300, 220, false, nullptr, true);
        plot->setTitle(title);
        plot->setXLabel(xLabel);
        plot->setYLabel(yLabel);
        for (int g = 0; g < groups.size(); g++) {
            QVector<QPair<double, double>> pts;
            for (int i = 0; i < runs.size(); i++)
                if (groupKey(runs[i]) == groups[g] && use(runs[i])) pts << qMakePair(x(runs[i], i), y(runs[i]));
            std::sort(pts.begin(), pts.end());
            QVector<double> xs, ys;
            for (const auto &p : pts) { xs << p.first; ys << p.second; }
            const QColor color = COMPARE_COLORS[g % COMPARE_COLORS.size()];
            if (g == 0) plot->setGraphLineStyle(0, Qt::SolidLine, color, groups[g]);
            else        plot->addLineGraph(color, groups[g]);
            QCPGraph *graph = plot->getGraph(g);
            graph->setLineStyle(lines ? QCPGraph::lsLine : QCPGraph::lsNone);
            graph->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc, color, color, 8));
            plot->setGraphLineWidth(g, PLOT_LINE_WIDTH);
            plot->setGraphDataOnly(g, ys, xs);
        }
        // Platform on the x axis: names instead of numbers
        if (plot->graphCount() > 0 && (xParam == SWEEP_PLATFORM || xParam < 0) && xLabel == xName) {
            QSharedPointer<QCPAxisTickerText> ticker(new QCPAxisTickerText);
            if (xParam == SWEEP_PLATFORM)
                for (int p = 0; p < PLATFORM_COUNT; p++) ticker->addTick(p, platformName((platformType_e)p));
            else
                for (int i = 0; i < runs.size(); i++) ticker->addTick(i + 1, QString::number(i + 1));
            plot->getGraph(0)->keyAxis()->setTicker(ticker);
        }
        plot->enableLegend(groups.size() > 1);
        QCPAxis *xa = plot->getGraph(0)->keyAxis();
        QCPAxis *ya = plot->getGraph(0)->valueAxis();
        // Period: 1 ... 10000 samples, a log axis keeps the short periods apart
        const bool logX = xParam == SWEEP_PERIOD && xLabel == xName;
        if (logX) {
            xa->setScaleType(QCPAxis::stLogarithmic);
            xa->setTicker(QSharedPointer<QCPAxisTickerLog>(new QCPAxisTickerLog));
        }
        plot->replotOnly();
        // Some room around the points
        double xMin = 0, xMax = 0, yMax = 0; bool any = false;
        for (int g = 0; g < plot->graphCount(); g++)
            for (auto it = plot->getGraph(g)->data()->constBegin(); it != plot->getGraph(g)->data()->constEnd(); ++it) {
                if (!any) { xMin = xMax = it->key; any = true; }
                xMin = std::min(xMin, it->key); xMax = std::max(xMax, it->key); yMax = std::max(yMax, it->value);
            }
        if (any) {
            if (logX) xa->setRange(xMin / 2.0, xMax * 2.0);
            else {
                const double dx = xMax > xMin ? (xMax - xMin) * 0.08 : std::max(std::fabs(xMax) * 0.2, 0.5);
                xa->setRange(xMin - dx, xMax + dx);
            }
            ya->setRange(0.0, yMax > 0.0 ? yMax * 1.15 : 1.0);
        }
        xa->parentPlot()->replot();
        return plot;
    };

    QWidget *w = new QWidget(parent);
    QVBoxLayout *layout = new QVBoxLayout(w);
    layout->setContentsMargins(0, 6, 0, 0);

    const bool anyError = std::any_of(runs.begin(), runs.end(), [](const sweepRun_t &r) { return r.haveError; });
    QString info = varying.isEmpty() ? QString("The runs have the same parameters, plotted by run number.")
                                     : QString("Swept: ");
    if (!varying.isEmpty()) {
        QStringList names;
        for (int p : varying) names << SWEEP_CHOICES[p].label;
        info += names.join(", ") + QString(". Plots against %1.").arg(xName);
    }
    info += QString(" Converged: time after which |algo - reference SoC| stays within %1 %.")
                .arg(SOC_CONVERGENCE_BAND_PCT);
    if (!anyError) info += " No reference SoC in the data, so no errors.";
    QLabel *infoLabel = new QLabel(info);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);

    QSplitter *splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(table);
    if (anyError) {
        QWidget *plots = new QWidget();
        QHBoxLayout *plotsLayout = new QHBoxLayout(plots);
        plotsLayout->setContentsMargins(0, 0, 0, 0);
        auto withError = [](const sweepRun_t &r) { return r.haveError; };
        plotsLayout->addWidget(makePlot("RMSE vs " + xName, xName, "RMSE [%]", true, withError, xOf,
                                        [](const sweepRun_t &r) { return r.rmse; }));
        if (xParam == SWEEP_SOC_ERROR)
            plotsLayout->addWidget(makePlot("Convergence time vs " + xName, xName, "Time to converge [s]", true,
                                            [](const sweepRun_t &r) { return r.haveError && r.convS >= 0.0; }, xOf,
                                            [](const sweepRun_t &r) { return r.convS; }));
        else
            plotsLayout->addWidget(makePlot(measured ? "Accuracy vs executions" : "Accuracy vs cost",
                                            measured ? "Executions" : "Algo time cost [s]", "RMSE [%]", false,
                                            withError, [](const sweepRun_t &r, int) { return r.cost; },
                                            [](const sweepRun_t &r) { return r.rmse; }));
        splitter->addWidget(plots);
        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 2);
    }
    layout->addWidget(splitter, 1);
    return w;
}

QVector<resultSection_t> SimulatorWnd::computeResults(const algoTab_t &tab) const
{
    const simulationStepValues_t &last       = tab.container->getStepValues();
    const float                   timeS      = tab.container->getTimeS();
    const int                     numSamples = tab.container->getNumberOfSamples();

    // Units are in the section titles, values are plain numbers
    const QLocale numLocale(QLocale::English);   // 1,750,000.25 independent of the system language
    auto num = [&](double value, int decimals) { return numLocale.toString(value, 'f', decimals); };

    // ── Calculations ─────────────────────────────────────────────────────────
    float platformCurrentMaValue = static_cast<float>(platformCurrentMa(tab.platform));

    QString simulationTime = QTime::fromMSecsSinceStartOfDay(static_cast<int>(timeS * 1000))
                                 .toString("hh'h' mm'm' ss's'");

    // Battery capacity from the consumed charge and the SoC drop
    double deltaSocPct = (initialSoC * 100.0) - last.socBattery;
    double capacityMah = (deltaSocPct > 0.0) ? (last.charge.battery / deltaSocPct) * 100.0 : 0.0;

    double avgSysCurrMa = tab.avgSystemCurrent  * 1000.0;   // [A] -> [mA]
    double avgBatCurrMa = tab.avgBatteryCurrent * 1000.0;   // [A] -> [mA]

    // Operating times from the average system current
    double effectiveCapacityMah = capacityMah - last.charge.algo;
    double maxOpTimeS = (avgSysCurrMa > 0.0) ? (capacityMah          / avgSysCurrMa) * 3600.0 : 0.0;
    double sysOpTimeS = (avgSysCurrMa > 0.0) ? (effectiveCapacityMah / avgSysCurrMa) * 3600.0 : 0.0;
    double algoCostS  = maxOpTimeS - sysOpTimeS;

    // ── Sections ─────────────────────────────────────────────────────────────
    return {
        { "General", {
            { "Platform",      tab.platformName },
            { "Algorithm",     tab.algoName },
            { "Total samples", numLocale.toString(numSamples) },
        }},
        { "State of Charge [%]", {
            { "Initial SoC battery", num(initialSoC * 100.0, 1) },
            { "Final SoC battery",   num(last.socBattery,    2) },
            { "Initial SoC system",  num(initialSoC * 100.0, 1) },
            { "Final SoC system",    num(last.socSystem,     2) },
        }},
        { "Voltage [V]", {
            { "Final terminal voltage", num(last.vBat, 4) },
        }},
        { "Current [mA]", {
            { "Avg battery current", num(avgBatCurrMa,           4) },
            { "Avg system current",  num(avgSysCurrMa,           4) },
            { "Platform current",    num(platformCurrentMaValue, 4) },
        }},
        { "Electric Charge [mAh]", {
            { "Battery capacity", num(capacityMah,         4) },
            { "Charge battery",   num(last.charge.battery, 6) },
            { "Charge system",    num(last.charge.system,  6) },
            { "Charge algo",      num(last.charge.algo,    6) },
        }},
        { "Time [h m s]", {
            { "Simulation time",    simulationTime },
            { "Maximal oper. time", formatSeconds(maxOpTimeS) },
            { "System oper. time",  formatSeconds(sysOpTimeS) },
            { "Algo time cost",     formatSeconds(algoCostS), true },
        }},
        { "SoC Algo Error [%]", {
            { "RMSE",               num(tab.analysis.rmse,   2), true },
            { "MAE",                num(tab.analysis.mae,    2), true },
            { "Max error",          num(tab.analysis.maxErr, 2), true },
            { "Bias",               num(tab.analysis.bias,   2), true },
            { "Standard deviation", num(tab.analysis.stdDev, 2), true },
        }},
    };
}

/* Table with the row labels in column 0 and one value column per algo.
 * All entries of results must have the same sections and rows. */
QTableWidget *SimulatorWnd::createResultsTable(const QStringList &columns,
                                               const QVector<QVector<resultSection_t>> &results)
{
    const QColor highlightBg("#fff4d6");

    const QColor sectionBg("#e6ecf3");
    const QColor sectionFg("#2c3e55");

    QTableWidget *table = new QTableWidget();
    table->setColumnCount(1 + columns.size());
    table->setHorizontalHeaderLabels(QStringList("") + columns);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::ContiguousSelection);
    table->setFocusPolicy(Qt::NoFocus);   // no highlighted first cell when the dialog opens
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setWordWrap(false);

    QFont font = table->font();
    font.setPointSize(RESULTS_FONT_SIZE);
    table->setFont(font);
    table->horizontalHeader()->setFont(font);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignRight | Qt::AlignVCenter);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    for (int c = 1; c <= columns.size(); c++)
        table->horizontalHeader()->setSectionResizeMode(c, QHeaderView::Stretch);

    QFont sectionFont = font;
    sectionFont.setWeight(QFont::DemiBold);   // section banner slightly bold

    // Values in a font with equal digit widths, so numbers line up
    QFont valueFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    valueFont.setPointSize(RESULTS_FONT_SIZE);

    if (results.isEmpty()) return table;
    const QVector<resultSection_t> &layoutSections = results.first();

    for (int s = 0; s < layoutSections.size(); s++) {
        // Section header row
        int row = table->rowCount();
        table->insertRow(row);
        table->setRowHeight(row, RESULTS_SECTION_HEIGHT);
        for (int c = 0; c < table->columnCount(); c++) {
            QTableWidgetItem *item = new QTableWidgetItem(c == 0 ? "  " + layoutSections[s].title : "");
            item->setBackground(sectionBg);
            item->setForeground(sectionFg);
            item->setFont(sectionFont);
            table->setItem(row, c, item);
        }

        // Value rows
        for (int r = 0; r < layoutSections[s].rows.size(); r++) {
            const resultRow_t &first = layoutSections[s].rows[r];
            row = table->rowCount();
            table->insertRow(row);
            table->setRowHeight(row, RESULTS_ROW_HEIGHT);

            QTableWidgetItem *label = new QTableWidgetItem("    " + first.label + "    ");
            if (first.highlight) label->setBackground(highlightBg);
            table->setItem(row, 0, label);

            for (int c = 0; c < results.size(); c++) {
                const resultRow_t &cell = results[c][s].rows[r];
                QTableWidgetItem *value = new QTableWidgetItem(cell.value + "  ");
                value->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                value->setFont(valueFont);
                if (cell.highlight) value->setBackground(highlightBg);
                table->setItem(row, c + 1, value);
            }
        }
    }
    return table;
}

/*******************************************************************************
 * Simulation control
 ******************************************************************************/
void SimulatorWnd::onPlayClicked()
{
    if (dataSource == DATA_SOURCE_FILE) { startMeasuredFile(); return; }
    if (dataSource == DATA_SOURCE_LIVE) { startMeasuredLive(); return; }

    if (isOfflineMode) {
        qDebug() << "Run Offline Simulation";
        startOfflineSimulation();
        return;
    }

    qDebug() << "Run Online Simulation";
    currentSimState = SIMULATION_PLAYING;

    playBtn->setEnabled(false);
    stopBtn->setEnabled(true);
    pauseBtn->setEnabled(true);
    speedUpBtn->setEnabled(true);
    configBtn->setEnabled(false);

    setPlayStatus(LED_GREEN, "Running");
    startRunProgress();
    timer->start(timerPeriodMs);
    livePlotTimer->start();

    emit sigPlay();
}

void SimulatorWnd::onStopClicked()
{
    currentSimState = SIMULATION_STOPPED;
    qDebug() << "Stop Simulation";

    if (dataSource != DATA_SOURCE_SIMULATED) {
        // Measured data: keep the plots and results, only stop the input
        stopMeasured();
        livePlotTimer->stop();
        onLivePlotTimeout();
        setToolBarEnabled(/*play*/ true, /*stop*/ false, /*pause*/ false, /*speedUp*/ false,
                          /*config*/ true, /*logInfo*/ !measT.isEmpty(), /*simulationSettings*/ false);
        setPlayStatus(LED_RED, "Stopped");
        finishRunProgress(false);
        emit sigStop();
        return;
    }

    timer->stop();
    livePlotTimer->stop();

    for (algoTab_t &tab : algoTabs)
        tab.container->reset(initialSoC);
    if (!isOfflineMode)
        setSpeedFactor(1);

    for (SimPlot *plot : { currentBatteryPlot, currentSystemPlot, currentPlatformPlot, voltagePlot, socPlot })
        plot->clearAllGraphs();
    for (SimPlot *plot : { currentPlatformPlot, socPlot, voltagePlot, currentBatteryPlot })
        plot->enableLegend(false);

    setToolBarEnabled(/*play*/ true, /*stop*/ false, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ true, /*logInfo*/ false, /*simulationSettings*/ false);

    setPlayStatus(LED_RED, "Stopped");
    finishRunProgress(false);
    currentSample = 0;

    if (!isOfflineMode && !algoTabs.isEmpty())
        setupOnlineGraphs();   // empty graphs ready for the next Play

    emit sigStop();
}

void SimulatorWnd::onPauseClicked()
{
    if (timer->isActive()) {
        currentSimState = SIMULATION_PAUSED;
        timer->stop();
        livePlotTimer->stop();
        onLivePlotTimeout();
        pauseClock.start();
        pauseBtn->setText("Resume");
        setPlayStatus(LED_YELLOW, "Paused");
    } else {
        currentSimState = SIMULATION_PLAYING;
        if (pauseClock.isValid()) pausedMs += pauseClock.elapsed();
        timer->start(timerPeriodMs);
        livePlotTimer->start();
        pauseBtn->setText("Pause");
        setPlayStatus(LED_GREEN, "Running");
    }
    emit sigPause();
}

// Online only: how many simulation steps per 10 ms timer tick
void SimulatorWnd::setSpeedFactor(int factor)
{
    speedFactor = factor;
    if (!isOfflineMode) speedUpBtn->setText(QString("%1x").arg(factor));
    for (QAction *a : speedActions->actions())
        a->setChecked(a->data().toInt() == factor);
    emit sigSpeedUp();
}

/*******************************************************************************
 * Online simulation
 ******************************************************************************/
/* Graphs for live plotting, same layout as the offline comparison:
 *   SoC:             graph 0 = system SoC, then per algo: battery SoC (dashed) + algo SoC
 *   System current:  graph 0 (same for every algo)
 *   Other plots:     graph i = algo i */
void SimulatorWnd::setupOnlineGraphs()
{
    const QList<SimPlot *> perAlgoPlots = { voltagePlot, currentBatteryPlot, currentPlatformPlot };

    for (SimPlot *plot : { currentBatteryPlot, currentSystemPlot, currentPlatformPlot, voltagePlot, socPlot })
        plot->clearAllGraphs();
    for (SimPlot *plot : perAlgoPlots) plot->enableLegend(true);
    socPlot->enableLegend(true);

    socPlot->setGraphLineStyle(0, Qt::DotLine, QColor(0, 0, 0), "SoC Isys");
    socPlot->setGraphLineWidth(0, COMPARE_LINE_WIDTH);

    int socGraphIdx = 1;
    for (int i = 0; i < algoTabs.size(); i++) {
        const QColor  color = COMPARE_COLORS[i % COMPARE_COLORS.size()];
        const QString name  = algoTabs[i].algoName;

        socPlot->addLineGraphWithStyle(color.lighter(140), name + " SoCBat", Qt::DashLine, COMPARE_LINE_WIDTH);
        socPlot->addLineGraph(color, name + " AlgoSoC");
        socPlot->setGraphLineWidth(socGraphIdx + 1, COMPARE_LINE_WIDTH);
        socGraphIdx += 2;

        for (SimPlot *plot : perAlgoPlots) {
            if (i == 0) {
                plot->setGraphLineStyle(0, Qt::SolidLine, color, name);
                plot->setGraphLineWidth(0, COMPARE_LINE_WIDTH);
            } else {
                plot->addLineGraph(color, name);
                plot->setGraphLineWidth(i, COMPARE_LINE_WIDTH);
            }
        }
    }
}

/* One simulation step of every algo; points are only appended here,
 * the plots are redrawn by livePlotTimer. */
void SimulatorWnd::onTimerTick()
{
    // speedFactor simulation steps per timer tick (1x = real time)
    for (int k = 0; k < speedFactor; k++)
        if (!stepOnline()) break;
}

/* One simulation step of every algo. Returns false when the run is finished. */
bool SimulatorWnd::stepOnline()
{
    if (algoTabs.isEmpty()) return false;

    const double endSocPct = endSoC * 100.0;
    bool allDone = true;
    for (int i = 0; i < algoTabs.size(); i++) {
        SimulatorContainer *c = algoTabs[i].container;
        if (c->isFinished()) continue;
        if (currentSample > 0 && c->getStepValues().socBattery <= endSocPct) continue;   // reached End SoC

        c->step();
        const simulationStepValues_t &v = c->getStepValues();
        const QVector<double>         t = { (double)c->getTimeS() };

        if (i == 0) {
            currentSystemPlot->appendGraphDataOnly(0, { v.iSys },      t);
            socPlot->appendGraphDataOnly          (0, { v.socSystem }, t);
        }
        socPlot->appendGraphDataOnly            (1 + 2 * i, { v.socBattery },      t);
        socPlot->appendGraphDataOnly            (2 + 2 * i, { v.algoSoc * 100.0 }, t);
        voltagePlot->appendGraphDataOnly        (i, { v.vBat },      t);
        currentBatteryPlot->appendGraphDataOnly (i, { v.iBat },      t);
        currentPlatformPlot->appendGraphDataOnly(i, { v.iPlatform }, t);

        if (v.socBattery > endSocPct && !c->isFinished())
            allDone = false;
    }

    currentSample++;
    runFraction = runFractionOf(algoTabs[0].container, currentSample);
    runSimTimeS = algoTabs[0].container->getTimeS();

    if (allDone) {
        finishOnlineSimulation();
        return false;
    }
    return true;
}

void SimulatorWnd::onLivePlotTimeout()
{
    if (dataSource == DATA_SOURCE_LIVE) {
        statusPlaySimulationLabel->setText(QString("Live: %1 s").arg(runSimTimeS, 0, 'f', 1));
        if (!measT.isEmpty())
            progressBar->setFormat(QString("Live from %1   %2   %3 samples")
                                       .arg(liveSourceName, formatClock(runSimTimeS, true)).arg(measT.size()));
    } else {
        updateRunProgress(runFraction, runSimTimeS);
    }

    for (SimPlot *plot : { currentBatteryPlot, currentSystemPlot, currentPlatformPlot, voltagePlot, socPlot })
        plot->refreshLive();
}

void SimulatorWnd::finishOnlineSimulation()
{
    timer->stop();
    livePlotTimer->stop();
    onLivePlotTimeout();
    finishRunProgress(true);

    playBtn->setEnabled(false);
    stopBtn->setEnabled(true);
    pauseBtn->setEnabled(false);
    speedUpBtn->setEnabled(false);
    logInfoBtn->setEnabled(true);

    qDebug() << "Simulation finished, reached end SoC";
}

/*******************************************************************************
 * Offline simulation - every algo in its own thread, in parallel
 ******************************************************************************/
void SimulatorWnd::startOfflineSimulation()
{
    playBtn->setEnabled(false);
    configBtn->setEnabled(false);
    setPlayStatus(LED_GREEN, "Offline Processing");
    startRunProgress();

    const int tabCount = algoTabs.size();
    QSharedPointer<QAtomicInt> finishedCount(new QAtomicInt(0));

    // New output folder for every Play: one CSV per table row + run_info.txt
    const QString runDir = createRunOutputDir(currentPath);
    QStringList usedNames;
    QFile info(runDir + "/run_info.txt");
    if (info.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&info);
        out << "started:     " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n"
            << "current:     " << currentPath    << "\n"
            << "noise:       " << noisePath      << "\n"
            << "ocv poly:    " << ocvPolyPath    << "\n"
            << "ocv table:   " << ocvSocPath     << "\n"
            << "parameters:  " << parametersPath << "\n"
            << "initial SoC: " << initialSoC * 100.0 << " %\n"
            << "end SoC:     " << endSoC * 100.0     << " %\n"
            << "runs:\n";
        for (const algoTab_t &tab : algoTabs)
            out << "  " << algoFileTag(tab.algo) << " on " << tab.platformName
                << "  flags: " << algoFlagsPath(tab.algo, currentPath) << "\n";
    }
    for (algoTab_t &tab : algoTabs) {
        // <ALGO>_<PLATFORM><parameters>.csv, _2, _3 ... when the same row is in the table twice
        const QString base = algoFileTag(tab.algo) + "_" + tab.platformName + rowFileSuffix(tab.row);
        QString name = base;
        for (int n = 2; usedNames.contains(name); n++) name = QString("%1_%2").arg(base).arg(n);
        usedNames << name;
        tab.container->startOutput(runDir + "/" + name + ".csv");
    }
    qDebug() << "Simulation output:" << runDir;

    for (int i = 0; i < tabCount; i++) {
        algoTabs[i].container->reset(initialSoC);
        algoTabs[i].avgBatteryCurrent = 0.0;
        algoTabs[i].avgSystemCurrent  = 0.0;
        algoTabs[i].samples           = simulatorSamples_t{};
        algoTabs[i].analysis          = postSimulationAnalysis_t{};

        (void)QtConcurrent::run([this, i, tabCount, finishedCount]() {
            SimulatorContainer       *container = algoTabs[i].container;
            postSimulationAnalysis_t &analysis  = algoTabs[i].analysis;
            const double              endSocPct = endSoC * 100.0;

            simulatorSamples_t s;
            double sumBatteryCurrent = 0.0;
            double sumSystemCurrent  = 0.0;
            double maxErr            = 0.0;
            int    localSample       = 0;

            while (!container->isFinished()) {
                container->step();

                const simulationStepValues_t &v = container->getStepValues();
                const double socPct     = v.socBattery;
                const double algoSocPct = v.algoSoc * 100.0;

                s.time.push_back(container->getTimeS());
                s.voltage.battery.push_back(v.vBat);
                s.current.battery.push_back(v.iBat);
                s.current.system.push_back(v.iSys);
                s.current.platform.push_back(v.iPlatform);
                s.soc.battery.push_back(socPct);
                s.soc.system.push_back(v.socSystem);
                s.soc.algo.push_back(algoSocPct);

                // Error statistics (finalised in finishOfflineTab)
                double socErr = algoSocPct - socPct;
                analysis.sumSquaredError += socErr * socErr;
                analysis.sumAbsError     += std::abs(socErr);
                analysis.sumError        += socErr;
                maxErr = std::max(maxErr, std::abs(socErr));

                sumBatteryCurrent += v.iBat;
                sumSystemCurrent  += v.iSys;
                localSample++;

                if (socPct <= endSocPct) break;   // end SoC from config reached

                // Progress bar follows the first algo
                if (i == 0 && localSample % 1000 == 0) {
                    const double fraction = runFractionOf(container, localSample);
                    const double simTimeS = container->getTimeS();
                    QMetaObject::invokeMethod(this, [=]() { updateRunProgress(fraction, simTimeS); });
                }
            }

            double avgBatteryCurrent = (localSample > 0) ? sumBatteryCurrent / localSample : 0.0;
            double avgSystemCurrent  = (localSample > 0) ? sumSystemCurrent  / localSample : 0.0;

            algoTabs[i].sampleNum = localSample;
            analysis.maxErr       = maxErr;

            // Back to the GUI thread
            QMetaObject::invokeMethod(this, [=]() {
                finishOfflineTab(i, avgBatteryCurrent, avgSystemCurrent, s, tabCount, finishedCount);
            });
        });
    }
}

void SimulatorWnd::finishOfflineTab(int tabIndex, double avgBatteryCurrent, double avgSystemCurrent,
                                    const simulatorSamples_t &samples,
                                    int tabCount, QSharedPointer<QAtomicInt> finishedCount)
{
    algoTab_t &tab = algoTabs[tabIndex];
    tab.avgBatteryCurrent = avgBatteryCurrent;
    tab.avgSystemCurrent  = avgSystemCurrent;
    tab.samples           = samples;
    finalizeAnalysis(tab.analysis, static_cast<int>(tab.sampleNum));

    qDebug() << "Tab" << tab.algoName << "finished";

    int done = finishedCount->fetchAndAddOrdered(1) + 1;
    if (done != tabCount) return;

    // All algos finished
    visibleAlgosInCompare.clear();
    for (int i = 0; i < algoTabs.size(); i++) visibleAlgosInCompare << true;

    runSimTimeS = algoTabs[0].container->getTimeS();
    finishRunProgress(true);
    setPlayStatus(LED_GREEN, "Offline Done");

    setToolBarEnabled(/*play*/ false, /*stop*/ true, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ true, /*logInfo*/ true, /*simulationSettings*/ true);

    qDebug() << "All simulations finished";
}

/*******************************************************************************
 * Measured data: FILE (offline) and LIVE (device) sources
 *
 * The algorithms of the config table run on measured voltage and current
 * through MeasuredAlgoRunner; the current generator, platform and battery
 * model are not used. Plots: battery voltage and battery current (measured),
 * SoC of every algorithm (+ the file's reference SoC when it has one).
 ******************************************************************************/
namespace {

int measuredPeriodBins(const algoTableRow_t &row)
{
    return effectivePeriodSamples(row);
}

} // namespace

bool SimulatorWnd::configureMeasured(const QList<algoTableRow_t> &rows)
{
    if (!measuredRunner) {
        measuredRunner = new MeasuredAlgoRunner(this);
        connect(measuredRunner, &MeasuredAlgoRunner::sigBins, this, &SimulatorWnd::onMeasuredBins);
    }

    measuredData = measurementData_t{};
    if (dataSource == DATA_SOURCE_FILE) {
        QString info;
        if (!MeasurementFile::load(measuredFilePath, &measuredData, &info)) {
            QMessageBox::warning(this, "Measured file", info);
            return false;
        }
        qDebug().noquote() << QString("Measured file %1: %2, %3 samples, %4 s%5")
                                  .arg(QFileInfo(measuredFilePath).fileName(), measuredData.format)
                                  .arg(measuredData.keysMs.size())
                                  .arg((measuredData.keysMs.last() - measuredData.keysMs.first()) / 1000.0, 0, 'f', 1)
                                  .arg(measuredData.socTruePct.isEmpty() ? "" : ", with reference SoC");
        if (!info.isEmpty()) qDebug().noquote() << info;
    }

    MeasuredAlgoRunner::config_t cfg;
    for (const algoTableRow_t &row : rows) {
        cfg.algos             << row.algo;
        cfg.periodBins        << measuredPeriodBins(row);
        cfg.capacitiesMah     << row.batteryMah;   // health: the measured battery is what it is
        cfg.initialSocOffsets << row.socErrorPct / 100.0;
    }
    measuredRows = rows;
    cfg.parametersCsv = parametersPath;
    cfg.ocvPolyCsv    = ocvPolyPath;
    cfg.capacityMah   = BATTERY_CAPACITY_MAH;
    cfg.binMs         = SAMPLE_PERIOD_S * 1000.0;
    // A file with a reference SoC starts the algorithms from it; otherwise Initial SoC
    cfg.initialSoc    = measuredData.socTruePct.isEmpty() ? initialSoC
                                                          : measuredData.socTruePct.first() / 100.0;

    QString error;
    if (!measuredRunner->configure(cfg, &error)) {
        QMessageBox::warning(this, "Algorithms", error);
        return false;
    }
    for (int i = 0; i < cfg.algos.size(); i++)
        qDebug().noquote() << QString("%1: runs every %2 samples (%3 ms)")
                                  .arg(AlgoRegistry::name(cfg.algos[i])).arg(cfg.periodBins[i])
                                  .arg(cfg.periodBins[i] * cfg.binMs);
    measuredLabels.clear();
    bool healthIgnored = false;
    for (algoTableRow_t row : rows) {
        healthIgnored |= row.healthPct != 100;
        row.healthPct = 100;   // not used on measured data
        measuredLabels << rowLabel(row);
    }
    if (healthIgnored)
        qDebug().noquote() << "Battery health is not used on measured data (the measured battery is what it is)";
    setupMeasuredGraphs();
    return true;
}

void SimulatorWnd::setupMeasuredGraphs()
{
    for (SimPlot *plot : { currentBatteryPlot, currentSystemPlot, currentPlatformPlot, voltagePlot, socPlot })
        plot->clearAllGraphs();

    const QStringList names = measuredLabels;
    voltagePlot->setGraphLineStyle(0, Qt::SolidLine, COMPARE_COLORS[0], "Measured");
    currentBatteryPlot->setGraphLineStyle(0, Qt::SolidLine, COMPARE_COLORS[1], "Measured");
    for (int i = 0; i < names.size(); i++) {
        const QColor color = COMPARE_COLORS[i % COMPARE_COLORS.size()];
        if (i == 0) socPlot->setGraphLineStyle(0, Qt::SolidLine, color, names[0]);
        else        socPlot->addLineGraph(color, names[i]);
        socPlot->setGraphLineWidth(i, COMPARE_LINE_WIDTH);
    }
    if (!measuredData.socTruePct.isEmpty()) {
        socPlot->addLineGraphWithStyle(QColor(0, 0, 0), "Reference", Qt::DashLine, COMPARE_LINE_WIDTH);
    }
    socPlot->enableLegend(true);
    voltagePlot->enableLegend(false);
    currentBatteryPlot->enableLegend(false);

    measT.clear(); measV.clear(); measI.clear(); measRef.clear();
    measSoc   = QVector<QVector<double>>(names.size());
    measLevel = QVector<QVector<int>>(names.size());
}

void SimulatorWnd::startMeasuredFile()
{
    measuredRunner->reset();
    setupMeasuredGraphs();
    setToolBarEnabled(false, false, false, false, false, false, false);
    setPlayStatus(LED_GREEN, "Measured file");
    startRunProgress();
    for (SimPlot *plot : { currentBatteryPlot, voltagePlot, socPlot }) plot->setReplotActive(false);

    QVector<double> current = measuredData.currentMa;
    if (invertMeasuredCurrent)
        for (double &c : current) c = -c;

    // Same input as a live device: batches of samples in V, mA, ms
    const int total = measuredData.keysMs.size();
    const int chunk = 50000;
    for (int k = 0; k < total; k += chunk) {
        const int n = std::min(chunk, total - k);
        measuredRunner->onVoltageCurrentSamples(measuredData.voltageV.mid(k, n), current.mid(k, n),
                                                measuredData.keysMs.mid(k, n), measuredData.keysMs.mid(k, n));
        runSimTimeS = measT.isEmpty() ? 0.0 : measT.last();
        updateRunProgress(double(k + n) / total, runSimTimeS);
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    }
    measuredRunner->flush();
    finishMeasured();
    finishRunProgress(true);
    setToolBarEnabled(/*play*/ true, /*stop*/ false, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ true, /*logInfo*/ true, /*simulationSettings*/ false);
    setPlayStatus(LED_GREEN, "Done");
}

void SimulatorWnd::startMeasuredLive()
{
    QObject *device = nullptr;
    if (liveSourceProvider)
        for (const auto &d : liveSourceProvider())
            if (d.first == liveSourceName) device = d.second;
    if (!device) {
        QMessageBox::warning(this, "Live", QString("Device \"%1\" is not connected any more. Open Config and pick a device.")
                                               .arg(liveSourceName));
        return;
    }
    const bool ok = connect(device, SIGNAL(sigVoltageCurrentSamplesReceived(QVector<double>,QVector<double>,QVector<double>,QVector<double>)),
                            this,   SLOT(onMeasuredSamples(QVector<double>,QVector<double>,QVector<double>,QVector<double>)));
    if (!ok) {
        QMessageBox::warning(this, "Live", "The selected device has no voltage/current sample signal.");
        return;
    }
    liveSource = device;
    measuredRunner->reset();
    setupMeasuredGraphs();
    for (SimPlot *plot : { currentBatteryPlot, voltagePlot, socPlot }) plot->setReplotActive(true);

    currentSimState = SIMULATION_PLAYING;
    setToolBarEnabled(/*play*/ false, /*stop*/ true, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ false, /*logInfo*/ false, /*simulationSettings*/ false);
    setPlayStatus(LED_GREEN, "Live: waiting for samples");
    progressBar->setValue(0);
    progressBar->setFormat(QString("Live from %1 - start the acquisition in the device window").arg(liveSourceName));
    runSimTimeS = 0.0;
    livePlotTimer->start(LIVE_PLOT_PERIOD_MS);
    qDebug().noquote() << "Live run on" << liveSourceName;
}

void SimulatorWnd::stopMeasured()
{
    if (liveSource) {
        disconnect(liveSource, nullptr, this, nullptr);
        liveSource = nullptr;
        finishMeasured();
    }
}

void SimulatorWnd::onMeasuredSamples(QVector<double> voltage, QVector<double> current,
                                     QVector<double> voltageKeys, QVector<double> currentKeys)
{
    if (!measuredRunner) return;
    if (invertMeasuredCurrent)
        for (double &c : current) c = -c;
    measuredRunner->onVoltageCurrentSamples(voltage, current, voltageKeys, currentKeys);
}

double SimulatorWnd::measuredReferenceAt(double timeS) const
{
    // Last file sample at or before the end of the bin
    const QVector<double> &keys = measuredData.keysMs;
    auto it  = std::upper_bound(keys.begin(), keys.end(), timeS * 1000.0 - 1e-6);
    int  idx = int(it - keys.begin()) - 1;
    idx = std::clamp(idx, 0, int(measuredData.socTruePct.size()) - 1);
    return measuredData.socTruePct[idx];
}

void SimulatorWnd::onMeasuredBins(QVector<double> timeS, QVector<double> voltageV, QVector<double> currentA,
                                  QVector<QVector<double>> socPct, QVector<QVector<int>> level)
{
    measT += timeS;
    measV += voltageV;
    measI += currentA;
    for (int a = 0; a < socPct.size() && a < measSoc.size(); a++) {
        measSoc[a]   += socPct[a];
        measLevel[a] += level[a];
    }
    if (!measuredData.socTruePct.isEmpty())
        for (double t : timeS) measRef.append(measuredReferenceAt(t));
    if (!timeS.isEmpty()) runSimTimeS = timeS.last();

    if (dataSource != DATA_SOURCE_LIVE) return;   // file: drawn once in finishMeasured()

    // Live: append, livePlotTimer redraws
    voltagePlot->appendGraphDataOnly(0, voltageV, timeS);
    currentBatteryPlot->appendGraphDataOnly(0, currentA, timeS);
    for (int a = 0; a < socPct.size(); a++) socPlot->appendGraphDataOnly(a, socPct[a], timeS);
}

/* Full redraw, results to the log and to Params/outputs/<date>_<name>/ */
void SimulatorWnd::finishMeasured()
{
    if (dataSource == DATA_SOURCE_FILE) {
        for (int a = 0; a < measSoc.size(); a++) socPlot->setGraphDataOnly(a, measSoc[a], measT);
        if (!measRef.isEmpty()) socPlot->setGraphDataOnly(measSoc.size(), measRef, measT);
        voltagePlot->setGraphDataOnly(0, measV, measT);
        currentBatteryPlot->setGraphDataOnly(0, measI, measT);
    }
    for (SimPlot *plot : { currentBatteryPlot, voltagePlot, socPlot }) {
        plot->setReplotActive(true);
        plot->replotOnly();
    }
    if (measT.isEmpty()) return;

    const QStringList names = measuredLabels;
    for (int a = 0; a < names.size(); a++) {
        const QVector<resultSection_t> r = measuredResults(a);
        QStringList parts;
        for (const resultSection_t &sec : r)
            for (const resultRow_t &row : sec.rows) parts << row.label + " " + row.value;
        qDebug().noquote() << names[a] + ": " + parts.join(", ");
    }
    writeMeasuredResults();
}

QVector<resultSection_t> SimulatorWnd::measuredResults(int a) const
{
    const QLocale numLocale(QLocale::English);
    auto num = [&](double value, int decimals) { return numLocale.toString(value, 'f', decimals); };

    double rmse = 0.0, mae = 0.0, maxErr = 0.0, bias = 0.0;
    const bool haveRef = !measRef.isEmpty() && measRef.size() == measSoc[a].size();
    if (haveRef) {
        for (int k = 0; k < measRef.size(); k++) {
            const double e = measSoc[a][k] - measRef[k];
            rmse += e * e; mae += std::fabs(e); bias += e;
            maxErr = std::max(maxErr, std::fabs(e));
        }
        rmse = std::sqrt(rmse / measRef.size());
        mae /= measRef.size();
        bias /= measRef.size();
    }
    double sumI = 0.0;
    for (double i : measI) sumI += i;
    const double avgIma   = measI.isEmpty() ? 0.0 : sumI / measI.size() * 1000.0;
    const double chargeMah = sumI * SAMPLE_PERIOD_S / 3.6;   // [A*s] -> [mAh]

    QVector<resultSection_t> r = {
        { "General", {
            { "Source",     dataSource == DATA_SOURCE_LIVE ? "Live: " + liveSourceName
                                                           : QFileInfo(measuredFilePath).fileName() },
            { "Algorithm",  measuredLabels.value(a) },
            { "Executions", numLocale.toString(measuredRunner->executions(a)) },
            { "Samples (10 ms)", numLocale.toString(measT.size()) },
            { "Duration",   formatSeconds(measT.last() - measT.first()) },
        }},
        { "State of Charge [%]", {
            { "Initial SoC algo", num(measSoc[a].first(), 2) },
            { "Final SoC algo",   num(measSoc[a].last(),  2), true },
        }},
        { "Measured", {
            { "Final voltage [V]",       num(measV.last(), 4) },
            { "Avg current [mA]",        num(avgIma, 3) },
            { "Charge [mAh]",            num(chargeMah, 4) },
        }},
    };
    if (haveRef) {
        r[1].rows << resultRow_t{ "Final SoC reference", num(measRef.last(), 2) };
        r << resultSection_t{ "SoC Algo Error vs reference [%]", {
            { "RMSE",      num(rmse,   3), true },
            { "MAE",       num(mae,    3), true },
            { "Max error", num(maxErr, 3), true },
            { "Bias",      num(bias,   3), true },
        }};
    }
    return r;
}

void SimulatorWnd::writeMeasuredResults()
{
    const QString name = dataSource == DATA_SOURCE_LIVE ? QString("live_%1").arg(liveSourceName)
                                                        : measuredFilePath;
    const QString dir  = createRunOutputDir(QString(name).replace(QRegularExpression("[^A-Za-z0-9_./-]"), "_"));
    QFile f(dir + "/measured_results.csv");
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "Cannot write" << f.fileName();
        return;
    }
    QTextStream out(&f);
    const QStringList names = measuredRunner->algoNames();
    out << "time_s,v_V,i_A";
    if (!measRef.isEmpty()) out << ",soc_ref_pct";
    for (const QString &n : names) out << ",soc_" << n << "_pct,level_" << n;
    out << "\n";
    for (int k = 0; k < measT.size(); k++) {
        out << QString::number(measT[k], 'f', 3) << ',' << QString::number(measV[k], 'f', 5) << ','
            << QString::number(measI[k], 'f', 6);
        if (!measRef.isEmpty()) out << ',' << QString::number(measRef[k], 'f', 4);
        for (int a = 0; a < measSoc.size(); a++)
            out << ',' << QString::number(measSoc[a][k], 'f', 4) << ',' << measLevel[a][k];
        out << "\n";
    }
    qDebug().noquote() << "Results written to" << f.fileName();
}
