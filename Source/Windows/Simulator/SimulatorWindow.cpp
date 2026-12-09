/**
 * @file    SimulatorWindow.cpp
 * @brief   Simulator window - dock layout, online and offline (multi-algo) simulation
 * @version 2.1.0
 * @date    2026-12-08
 * @author  Filip Radojevic
 */

#include "SimulatorWindow.h"
#include "DockTitleBar.h"

#include <QtWidgets>
#include <QtConcurrent>
#include <algorithm>
#include <cmath>
#include <memory>

/*******************************************************************************
 * Local constants and helpers
 ******************************************************************************/
namespace {

QTextEdit *g_logConsole = nullptr;   // Target of logHandler()

// ── Paths ────────────────────────────────────────────────────────────────────
const QString PROJECT_DIR = "/home/filip/Projects/Master";
const QString ICON_DIR    = PROJECT_DIR + "/GUI/Documentation/img";
const QString PARAMS_DIR  = PROJECT_DIR + "/Params";
const QString INPUTS_DIR  = PARAMS_DIR + "/inputs";    // current/, battery/, noise/
const QString FLAGS_DIR   = PARAMS_DIR + "/flags";     // <current name>/flags_<algo>.csv
const QString OUTPUT_DIR  = PARAMS_DIR + "/outputs";   // <date_time>_<current name>/<ALGO>_<PLATFORM>.csv

// ── UI constants ─────────────────────────────────────────────────────────────
constexpr int PLOT_MIN_HEIGHT      = 150;
constexpr int TOOL_BUTTON_SIZE     = 30;
constexpr int TABLE_ROW_HEIGHT     = 28;
constexpr int LED_BLINK_PERIOD_MS  = 500;
constexpr int ONLINE_TIMER_1X_MS   = 10;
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
struct algoChoice_t { const char *label; algoType_e algo; };
const algoChoice_t ALGO_CHOICES[] = {
    { "K0",       ALGO_TYPE_K0             },
    { "K2",       ALGO_TYPE_K2             },
    { "CC",       ALGO_TYPE_CC             },
    { "Adaptive", ALGO_TYPE_ADAPTIVE       },
};

struct periodModeChoice_t { const char *label; algoPeriodMode_e mode; };
const periodModeChoice_t PERIOD_MODE_CHOICES[] = {
    { "From File", ALGO_PERIOD_FROM_FILE },
    { "Fixed",     ALGO_PERIOD_FIXED     },
};

const int BATTERY_CHOICES_MAH[] = { 457, 1000, 2000 };

enum algoTableColumn_e {
    ALGO_TABLE_COL_ALGO = 0,
    ALGO_TABLE_COL_PLATFORM,
    ALGO_TABLE_COL_MODE,
    ALGO_TABLE_COL_PERIOD,
    ALGO_TABLE_COL_BATTERY,
    ALGO_TABLE_COL_COUNT
};

QString algoChoiceLabel(algoType_e algo)
{
    for (const algoChoice_t &choice : ALGO_CHOICES)
        if (choice.algo == algo) return choice.label;
    return QString();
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

/* Name used in the GUI. */
QString algoDisplayName(algoType_e algo)
{
    if (isAdaptiveAlgo(algo)) return "Adaptive";
    switch (algoEstimatorOf(algo)) {
    case ALGO_TYPE_K0: return "K0";
    case ALGO_TYPE_K2: return "K2";
    case ALGO_TYPE_CC: return "CC";
    default:           return "Unknown";
    }
}

/* Short algo name used in file names: CC, K0, K2, Adaptive */
QString algoFileTag(algoType_e algo)
{
    if (isAdaptiveAlgo(algo)) return "Adaptive";
    switch (algoEstimatorOf(algo)) {
    case ALGO_TYPE_K0: return "K0";
    case ALGO_TYPE_K2: return "K2";
    default:           return "CC";
    }
}

/* Flags belong to a current: Params/flags/<current name>/flags_<algo>.csv
 * (written by make_current.py / make_flags.py).
 * Adaptive reads flags_adaptive.csv: P = run one adaptive step (CC every 30 ms). */
QString algoFlagsPath(algoType_e algo, const QString &currentPath)
{
    const QString dir  = FLAGS_DIR + "/" + QFileInfo(currentPath).completeBaseName();
    const QString path = QString("%1/flags_%2.csv").arg(dir, algoFileTag(algo).toLower());
    // Flags generated before LP was renamed to CC are still called flags_lp.csv
    if (!QFileInfo::exists(path) && algoFileTag(algo) == "CC"
        && QFileInfo::exists(dir + "/flags_lp.csv"))
        return dir + "/flags_lp.csv";
    return path;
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

/* Message handler for qDebug/qWarning/qCritical -> log console dock.
 * Installed with qInstallMessageHandler() in the SimulatorWnd constructor. */
void logHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    if (!g_logConsole) return;

    QString prefix;
    switch (type) {
    case QtDebugMsg:    prefix = "[DEBUG] "; break;
    case QtWarningMsg:  prefix = "[WARN]  "; break;
    case QtCriticalMsg: prefix = "[ERROR] "; break;
    default: break;
    }

    // Queued: may be called from the offline worker threads
    QMetaObject::invokeMethod(g_logConsole, "append", Qt::QueuedConnection,
                              Q_ARG(QString, prefix + msg));
}

// ── Algo configuration table ─────────────────────────────────────────────────
void appendAlgoTableRow(QTableWidget *table, const algoTableRow_t &row)
{
    const QString cellText[ALGO_TABLE_COL_COUNT] = {
        algoChoiceLabel(row.algo),
        platformName(row.platform),
        periodModeLabel(row.periodMode),
        row.periodMode == ALGO_PERIOD_FIXED ? QString::number(row.period) : "-",
        batteryLabel(row.batteryMah),
    };
    const QVariant cellData[ALGO_TABLE_COL_COUNT] = {
        (int)row.algo, (int)row.platform, (int)row.periodMode, row.period, row.batteryMah,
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
    row.algo       = static_cast<algoType_e>      (data(ALGO_TABLE_COL_ALGO));
    row.platform   = static_cast<platformType_e>  (data(ALGO_TABLE_COL_PLATFORM));
    row.periodMode = static_cast<algoPeriodMode_e>(data(ALGO_TABLE_COL_MODE));
    row.period     = data(ALGO_TABLE_COL_PERIOD);
    row.batteryMah = data(ALGO_TABLE_COL_BATTERY);
    return row;
}

/* Graph 0 exists in every plot, the next ones are added. */
void plotAlgoSeries(Plot *plot, int graphIdx, const QColor &color, const QString &name,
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
    simulatorContainer = new SimulatorContainer(ALGO_TYPE_K2, PLATFORM_ESP32, this);

    timer    = new QTimer(this);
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
    connect(speedUpBtn,            &QPushButton::clicked, this, &SimulatorWnd::onSpeedUpClicked);
    connect(configBtn,             &QToolButton::clicked, this, &SimulatorWnd::onConfigClicked);
    connect(logInfoBtn,            &QToolButton::clicked, this, &SimulatorWnd::onLogInfoClicked);
    connect(simulationSettingsBtn, &QToolButton::clicked, this, &SimulatorWnd::onSimulationSettingsClicked);

    // Online simulation
    connect(simulatorContainer, &SimulatorContainer::dataSample,
            this, &SimulatorWnd::onOnlineDataSample, Qt::QueuedConnection);
    connect(simulatorContainer, &SimulatorContainer::loadSuccess, this,
            [this] { playBtn->setEnabled(true); });
    connect(simulatorContainer, &SimulatorContainer::loadError, this,
            [](const QString &msg) { qDebug() << "Load error:" << msg; });

    // Timers
    connect(timer,    &QTimer::timeout, this, &SimulatorWnd::onTimerTick);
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

    playBtn    = new QPushButton("Play");
    stopBtn    = new QPushButton("Stop");
    pauseBtn   = new QPushButton("Pause");
    speedUpBtn = new QPushButton("1x");

    auto createToolButton = [this](const QString &iconFile) {
        QToolButton *btn = new QToolButton(this);
        btn->setIcon(QIcon(ICON_DIR + "/" + iconFile));
        btn->setFixedSize(TOOL_BUTTON_SIZE, TOOL_BUTTON_SIZE);
        return btn;
    };
    configBtn             = createToolButton("conf.jpeg");
    logInfoBtn            = createToolButton("info_button.png");
    simulationSettingsBtn = createToolButton("simulation_config_icon.jpeg");

    setToolBarEnabled(/*play*/ false, /*stop*/ false, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ true, /*logInfo*/ false, /*simulationSettings*/ false);

    toolBar->addWidget(playBtn);
    toolBar->addWidget(stopBtn);
    toolBar->addWidget(pauseBtn);
    toolBar->addWidget(speedUpBtn);
    toolBar->addWidget(configBtn);
    toolBar->addWidget(simulationSettingsBtn);
    toolBar->addWidget(logInfoBtn);

    addToolBar(Qt::TopToolBarArea, toolBar);
}

Plot *SimulatorWnd::createPlot(const QString &title, const QString &yLabel)
{
    Plot *plot = new Plot(400, 100, false, this);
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
    logConsole = new QTextEdit(this);
    logConsole->setReadOnly(true);
    logConsole->setMaximumHeight(150);
    logConsole->setStyleSheet("background-color: #1e1e1e; color: #d4d4d4; font-family: monospace;");
    g_logConsole = logConsole;
    qInstallMessageHandler(logHandler);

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
    progressBar->setFixedWidth(400);
    progressBar->setFixedHeight(25);
    progressBar->setTextVisible(true);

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
    dialog->resize(800, 600);

    // ── Graphics: one checkbox per plot dock ─────────────────────────────────
    const QStringList dockLabels = { "Show Current Battery", "Show Current System",
                                     "Show Current Platform", "Show Voltage", "Show SoC" };
    const QList<QDockWidget *> docks = plotDocks();

    QGroupBox   *graphicsGroup  = new QGroupBox("Choose Graphics");
    QVBoxLayout *graphicsLayout = new QVBoxLayout();
    QList<QCheckBox *> dockCheckBoxes;
    for (int i = 0; i < docks.size(); i++) {
        QCheckBox *cb = new QCheckBox(dockLabels[i]);
        cb->setChecked(docks[i]->isVisible());
        graphicsLayout->addWidget(cb);
        dockCheckBoxes << cb;
    }
    graphicsGroup->setLayout(graphicsLayout);

    // ── Input files ──────────────────────────────────────────────────────────
    // Each button opens a file dialog. The default path is used only until a
    // file is picked; after that the last choice is remembered between dialogs.
    // Flags are not picked here: each algo reads FLAGS_DIR/flags_<algo>.csv.
    struct fileRow_t { const char *label; QString *path; QString defaultPath; QLineEdit *edit; };
    fileRow_t fileRows[] = {
        { "Current", &currentPath,    INPUTS_DIR + "/current/realistic_seed1_97min.csv",           nullptr },
        { "Poly",    &ocvPolyPath,    INPUTS_DIR + "/battery/ocv_poly_10.csv",                nullptr },
        { "OCV",     &ocvSocPath,     INPUTS_DIR + "/battery/ocv.csv",                        nullptr },
        { "Params",  &parametersPath, INPUTS_DIR + "/battery/parameters.csv",                 nullptr },
        { "Noise",   &noisePath,      INPUTS_DIR + "/noise/realistic_seed1_97min.csv",             nullptr },
    };

    QGroupBox   *inputFilesGroup  = new QGroupBox("Choose Files");
    QVBoxLayout *inputFilesLayout = new QVBoxLayout();
    inputFilesGroup->setFixedWidth(600);
    inputFilesLayout->setSpacing(6);
    inputFilesLayout->setContentsMargins(8, 8, 8, 8);
    for (fileRow_t &file : fileRows) {
        file.edit = new QLineEdit(file.path->isEmpty() ? file.defaultPath : *file.path);
        file.edit->setReadOnly(true);
        file.edit->setToolTip(file.edit->text());

        QPushButton *pickBtn = new QPushButton(file.label);
        QLineEdit   *edit    = file.edit;
        const QString title  = QString("Select %1 file").arg(file.label);
        connect(pickBtn, &QPushButton::clicked, dialog.get(), [=, dlg = dialog.get()]() {
            const QString picked = QFileDialog::getOpenFileName(
                dlg, title, QFileInfo(edit->text()).absolutePath(), "CSV files (*.csv);;All files (*)");
            if (picked.isEmpty()) return;   // cancelled
            edit->setText(picked);
            edit->setToolTip(picked);
        });

        QHBoxLayout *row = new QHBoxLayout();
        row->setContentsMargins(4, 2, 4, 2);
        row->addWidget(pickBtn);
        row->addWidget(file.edit);
        inputFilesLayout->addLayout(row);
        inputFilesLayout->addStretch();
    }
    inputFilesGroup->setLayout(inputFilesLayout);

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

    // ── Analysis mode ────────────────────────────────────────────────────────
    QGroupBox    *analysisGroup  = new QGroupBox("Choose Analysis");
    QVBoxLayout  *analysisLayout = new QVBoxLayout();
    QRadioButton *onlineRadio    = new QRadioButton("Online Analysis");
    QRadioButton *offlineRadio   = new QRadioButton("Offline Analysis");
    QButtonGroup *analysisBtnGroup = new QButtonGroup(dialog.get());
    analysisBtnGroup->addButton(onlineRadio);
    analysisBtnGroup->addButton(offlineRadio);
    offlineRadio->setChecked(true);
    analysisLayout->addWidget(onlineRadio);
    analysisLayout->addWidget(offlineRadio);
    analysisGroup->setLayout(analysisLayout);

    // ── SoC settings ─────────────────────────────────────────────────────────
    auto createSocSpinBox = [](double valuePct) {
        QDoubleSpinBox *spin = new QDoubleSpinBox();
        spin->setRange(0.0, 100.0);
        spin->setValue(valuePct);
        spin->setSuffix(" %");
        spin->setDecimals(1);
        spin->setFixedWidth(80);
        return spin;
    };
    QDoubleSpinBox *initSocSpin = createSocSpinBox(initialSoC * 100.0);
    QDoubleSpinBox *endSocSpin  = createSocSpinBox(endSoC * 100.0);

    QGroupBox   *socGroup  = new QGroupBox("SoC Settings");
    QVBoxLayout *socLayout = new QVBoxLayout();
    socLayout->setSpacing(6);
    socLayout->setContentsMargins(8, 8, 8, 8);
    for (auto [label, spin] : { std::pair<const char *, QDoubleSpinBox *>{ "Initial SoC:", initSocSpin },
                                std::pair<const char *, QDoubleSpinBox *>{ "End SoC:",     endSocSpin  } }) {
        QHBoxLayout *row = new QHBoxLayout();
        row->addWidget(new QLabel(label));
        row->addWidget(spin);
        socLayout->addLayout(row);
    }
    socLayout->addStretch();
    socGroup->setLayout(socLayout);

    // ── Algo configuration: controls left, table right ───────────────────────
    QComboBox   *algoCombo     = new QComboBox();
    QComboBox   *platformCombo = new QComboBox();
    QComboBox   *modeCombo     = new QComboBox();
    QSpinBox    *periodSpin    = new QSpinBox();
    QComboBox   *batteryCombo  = new QComboBox();
    QPushButton *addBtn        = new QPushButton("+ Add");

    for (const algoChoice_t &choice : ALGO_CHOICES)
        algoCombo->addItem(choice.label, (int)choice.algo);
    for (int p = 0; p < PLATFORM_COUNT; p++)
        platformCombo->addItem(platformName((platformType_e)p), p);
    for (const periodModeChoice_t &choice : PERIOD_MODE_CHOICES)
        modeCombo->addItem(choice.label, (int)choice.mode);
    for (int capacityMah : BATTERY_CHOICES_MAH)
        batteryCombo->addItem(batteryLabel(capacityMah), capacityMah);

    periodSpin->setRange(1, 100000);
    periodSpin->setValue(100);
    periodSpin->setEnabled(false);
    addBtn->setFixedWidth(80);

    connect(modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), [=]() {
        periodSpin->setEnabled(modeCombo->currentData().toInt() == ALGO_PERIOD_FIXED);
    });

    QGridLayout *controlsGrid = new QGridLayout();
    controlsGrid->setSpacing(6);
    const std::pair<const char *, QWidget *> controls[] = {
        { "Algo:", algoCombo }, { "Platform:", platformCombo }, { "Mode:", modeCombo },
        { "Period [samples]:", periodSpin }, { "Battery:", batteryCombo },
    };
    int gridRow = 0;
    for (const auto &[label, widget] : controls) {
        controlsGrid->addWidget(new QLabel(label), gridRow, 0, Qt::AlignRight);
        controlsGrid->addWidget(widget,            gridRow, 1);
        gridRow++;
    }
    controlsGrid->addWidget(addBtn, gridRow, 1, Qt::AlignLeft);
    controlsGrid->setColumnStretch(1, 1);
    controlsGrid->setRowStretch(gridRow + 1, 1);   // push controls up

    QWidget *controlsWidget = new QWidget();
    controlsWidget->setLayout(controlsGrid);
    controlsWidget->setFixedWidth(280);

    QTableWidget *algoTable = new QTableWidget(0, ALGO_TABLE_COL_COUNT);
    algoTable->setHorizontalHeaderLabels({"Algo", "Platform", "Mode", "Period [samples]", "Battery"});
    algoTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    algoTable->verticalHeader()->setVisible(true);
    algoTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    algoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    algoTable->setAlternatingRowColors(true);
    algoTable->setShowGrid(true);
    algoTable->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    algoTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

    for (const algoTableRow_t &row : savedAlgoTableRows)
        appendAlgoTableRow(algoTable, row);

    QPushButton *removeBtn = new QPushButton("Remove Selected");
    removeBtn->setFixedHeight(TABLE_ROW_HEIGHT);

    connect(addBtn, &QPushButton::clicked, [=]() {
        algoTableRow_t row;
        row.algo       = static_cast<algoType_e>      (algoCombo->currentData().toInt());
        row.platform   = static_cast<platformType_e>  (platformCombo->currentData().toInt());
        row.periodMode = static_cast<algoPeriodMode_e>(modeCombo->currentData().toInt());
        row.period     = periodSpin->value();
        row.batteryMah = batteryCombo->currentData().toInt();
        appendAlgoTableRow(algoTable, row);
    });

    connect(removeBtn, &QPushButton::clicked, [=]() {
        QList<int> rows;
        for (QTableWidgetItem *item : algoTable->selectedItems())
            if (!rows.contains(item->row()))
                rows.append(item->row());
        std::sort(rows.rbegin(), rows.rend());   // remove from the bottom up
        for (int r : rows)
            algoTable->removeRow(r);
    });

    QVBoxLayout *tableLayout = new QVBoxLayout();
    tableLayout->addWidget(algoTable, 1);
    tableLayout->addWidget(removeBtn);

    QGroupBox   *algoConfigGroup  = new QGroupBox("Algo Configuration");
    QHBoxLayout *algoConfigLayout = new QHBoxLayout();
    algoConfigLayout->setSpacing(8);
    algoConfigLayout->setContentsMargins(8, 8, 8, 8);
    algoConfigLayout->addWidget(controlsWidget);
    algoConfigLayout->addLayout(tableLayout, 1);
    algoConfigGroup->setLayout(algoConfigLayout);

    // ── Main layout: settings on top, algo configuration below ───────────────
    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->addWidget(graphicsGroup,   1);
    topLayout->addWidget(inputFilesGroup, 3);
    topLayout->addWidget(analysisGroup,   1);
    topLayout->addWidget(socGroup,        1);

    QDialogButtonBox *okCancel = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(okCancel, &QDialogButtonBox::accepted, dialog.get(), &QDialog::accept);
    connect(okCancel, &QDialogButtonBox::rejected, dialog.get(), &QDialog::reject);
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    buttonLayout->addWidget(okCancel);

    QVBoxLayout *mainLayout = new QVBoxLayout(dialog.get());
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(algoConfigGroup, 1);
    mainLayout->addStretch(0);
    mainLayout->addLayout(buttonLayout);

    if (dialog->exec() != QDialog::Accepted) return;

    /* ── Apply ───────────────────────────────────────────────────────────── */

    double newInitSoC = initSocSpin->value() / 100.0;
    double newEndSoC  = endSocSpin->value()  / 100.0;
    if (newInitSoC <= newEndSoC) {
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
    // Every algo needs the flags made for the selected current
    {
        const QString pickedCurrent = fileRows[0].edit->text();
        QStringList missing;
        for (const algoTableRow_t &row : rows) {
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

    clearAlgoTabs();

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

    if (!isOfflineMode) {
        // Online mode simulates only the first table row
        const algoTableRow_t &row = rows.first();

        flagsPath = algoFlagsPath(row.algo, currentPath);
        configureContainer(simulatorContainer, row, flagsPath, false);
        simulatorContainer->loadFiles();
        simulatorContainer->reset(initialSoC);

        speedUpBtn->setEnabled(false);
        speedUpBtn->setText("1x");
        timerPeriodMs = ONLINE_TIMER_1X_MS;
    }
    else {
        // One container per table row, each with its own model objects (threads)
        for (const algoTableRow_t &row : rows) {
            algoTab_t tab;
            tab.algo         = row.algo;
            tab.platform     = row.platform;
            tab.algoName     = algoDisplayName(row.algo);
            tab.platformName = platformName(row.platform);
            tab.container    = new SimulatorContainer(row.algo, row.platform, this);

            configureContainer(tab.container, row, algoFlagsPath(row.algo, currentPath), true);

            connect(tab.container, &SimulatorContainer::loadError, this,
                    [](const QString &msg) { qDebug() << "Load error:" << msg; });

            algoTabs.append(tab);
        }

        for (algoTab_t &tab : algoTabs) {
            if (!tab.container->loadFiles()) return;
            tab.container->reset(initialSoC);
        }

        speedUpBtn->setEnabled(false);
        speedUpBtn->setText("Offline");
    }

    playBtn->setEnabled(true);
    setLed(ledConfigLabel, LED_GREEN);
    statusConfigLabel->setText("Configured");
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
    container->setPlatform(row.platform);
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
    dialog->resize(400, 350);

    // Algorithms
    QGroupBox   *algoGroup  = new QGroupBox("Show Algorithms Plots");
    QVBoxLayout *algoLayout = new QVBoxLayout();
    QList<QCheckBox *> algoCheckBoxes;
    for (int i = 0; i < algoTabs.size(); i++) {
        QCheckBox *cb = new QCheckBox(algoTabs[i].algoName + " [" + algoTabs[i].platformName + "]");
        cb->setChecked(isAlgoVisible(i));
        algoLayout->addWidget(cb);
        algoCheckBoxes << cb;
    }
    algoGroup->setLayout(algoLayout);

    // Outputs
    QGroupBox   *outputGroup  = new QGroupBox("Show Outputs Plots");
    QVBoxLayout *outputLayout = new QVBoxLayout();
    QCheckBox   *socErrorCheckBox = new QCheckBox("Output SoC Difference");
    socErrorCheckBox->setChecked(showSocErrorOutput);
    outputLayout->addWidget(socErrorCheckBox);
    outputGroup->setLayout(outputLayout);

    QDialogButtonBox *okCancel = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(okCancel, &QDialogButtonBox::accepted, dialog.get(), &QDialog::accept);
    connect(okCancel, &QDialogButtonBox::rejected, dialog.get(), &QDialog::reject);
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    buttonLayout->addWidget(okCancel);

    QVBoxLayout *mainLayout = new QVBoxLayout(dialog.get());
    mainLayout->addWidget(algoGroup);
    mainLayout->addWidget(outputGroup);
    mainLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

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
    const QList<Plot *> comparePlots = { socPlot, voltagePlot, currentBatteryPlot, currentPlatformPlot };

    for (Plot *plot : comparePlots) plot->clearAllGraphs();
    currentSystemPlot->clearAllGraphs();
    for (Plot *plot : comparePlots) plot->enableLegend(true);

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

    for (Plot *plot : comparePlots) plot->replotAll();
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
    socErrorDiffPlot = new Plot(400, 100, false, this);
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
    dialog->resize(600, 800);

    QVBoxLayout *layout = new QVBoxLayout(dialog.get());

    // Only offline mode has results tables (online mode: TODO)
    if (isOfflineMode && !algoTabs.isEmpty()) {
        QTabWidget *tabWidget = new QTabWidget(dialog.get());
        for (const algoTab_t &tab : algoTabs)
            tabWidget->addTab(createResultsTable(tab), tab.algoName + " [" + tab.platformName + "]");
        layout->addWidget(tabWidget);
    }

    QDialogButtonBox *closeBtn = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(closeBtn, &QDialogButtonBox::rejected, dialog.get(), &QDialog::reject);
    layout->addWidget(closeBtn);

    dialog->exec();
}

QTableWidget *SimulatorWnd::createResultsTable(const algoTab_t &tab)
{
    const simulationStepValues_t &last       = tab.container->getStepValues();
    const float                   timeS      = tab.container->getTimeS();
    const int                     numSamples = tab.container->getNumberOfSamples();

    QTableWidget *table = new QTableWidget();
    table->setColumnCount(2);
    table->horizontalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setFocusPolicy(Qt::NoFocus);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);

    auto addSeparator = [&](const QString &title) {
        int row = table->rowCount();
        table->insertRow(row);

        QTableWidgetItem *item = new QTableWidgetItem(" " + title);
        QFont font = item->font(); font.setBold(true); item->setFont(font);
        item->setBackground(QColor("#efefef"));
        table->setItem(row, 0, item);

        QTableWidgetItem *empty = new QTableWidgetItem("");
        empty->setBackground(QColor("#efefef"));
        table->setItem(row, 1, empty);

        table->setRowHeight(row, 20);
    };

    auto addRow = [&](const QString &label, const QString &value, bool bold = false) {
        int row = table->rowCount();
        table->insertRow(row);
        table->setItem(row, 0, new QTableWidgetItem(label));

        QTableWidgetItem *valueItem = new QTableWidgetItem(value);
        valueItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (bold) {
            QFont font = valueItem->font(); font.setBold(true); valueItem->setFont(font);
        }
        table->setItem(row, 1, valueItem);
        table->setRowHeight(row, 24);
    };

    auto pct = [](double value, int decimals) { return QString("%1 %").arg(value, 0, 'f', decimals); };
    auto mah = [](double value, int decimals) { return QString::number(value, 'f', decimals) + " mAh"; };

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

    // ── Table ────────────────────────────────────────────────────────────────
    addSeparator("General");
    addRow("Platform",      tab.platformName);
    addRow("Algorithm",     tab.algoName);
    addRow("Total Samples", QString::number(numSamples));

    addSeparator("State of Charge");
    addRow("Initial SoC Battery", pct(initialSoC * 100.0, 1));
    addRow("Final SoC Battery",   pct(last.socBattery,    2));
    addRow("Initial SoC System",  pct(initialSoC * 100.0, 1));
    addRow("Final SoC System",    pct(last.socSystem,     2));

    addSeparator("Voltage");
    addRow("Final Terminal Voltage", QString("%1 V").arg(last.vBat, 0, 'f', 4));

    addSeparator("Current");
    addRow("Avg Battery Current", QString("%1 mA").arg(avgBatCurrMa,           0, 'f', 4));
    addRow("Avg System Current",  QString("%1 mA").arg(avgSysCurrMa,           0, 'f', 4));
    addRow("Platform Current",    QString("%1 mA").arg(platformCurrentMaValue, 0, 'f', 4));

    addSeparator("Electric Charge");
    addRow("Battery Capacity", mah(capacityMah,         4));
    addRow("Charge Battery",   mah(last.charge.battery, 6));
    addRow("Charge System",    mah(last.charge.system,  6));
    addRow("Charge Algo",      mah(last.charge.algo,    6));

    addSeparator("Time");
    addRow("Simulation Time",    simulationTime);
    addRow("Maximal Oper. Time", formatSeconds(maxOpTimeS));
    addRow("System Oper. Time",  formatSeconds(sysOpTimeS));
    addRow("Algo Time Cost",     formatSeconds(algoCostS), true);

    addSeparator("OutputAlgo (SoC Algo)");
    addRow("RMSE",               pct(tab.analysis.rmse,   1), true);
    addRow("MAE",                pct(tab.analysis.mae,    1), true);
    addRow("Max Error",          pct(tab.analysis.maxErr, 1), true);
    addRow("Bias",               pct(tab.analysis.bias,   1), true);
    addRow("Standard Deviation", pct(tab.analysis.stdDev, 1), true);

    return table;
}

/*******************************************************************************
 * Simulation control
 ******************************************************************************/
void SimulatorWnd::onPlayClicked()
{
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
    timer->start(timerPeriodMs);

    emit sigPlay();
}

void SimulatorWnd::onStopClicked()
{
    currentSimState = SIMULATION_STOPPED;
    qDebug() << "Stop Simulation";

    timer->stop();

    if (isOfflineMode) {
        for (algoTab_t &tab : algoTabs)
            tab.container->reset(initialSoC);
    } else {
        simulatorContainer->reset(initialSoC);
        speedUpBtn->setText("1x");
        timerPeriodMs = ONLINE_TIMER_1X_MS;
    }

    for (Plot *plot : { currentBatteryPlot, currentSystemPlot, currentPlatformPlot, voltagePlot, socPlot })
        plot->clearAllGraphs();
    for (Plot *plot : { currentPlatformPlot, socPlot, voltagePlot, currentBatteryPlot })
        plot->enableLegend(false);

    setToolBarEnabled(/*play*/ true, /*stop*/ false, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ true, /*logInfo*/ false, /*simulationSettings*/ false);

    setPlayStatus(LED_RED, "Stopped");
    progressBar->setValue(0);
    currentSample = 0;

    emit sigStop();
}

void SimulatorWnd::onPauseClicked()
{
    if (timer->isActive()) {
        currentSimState = SIMULATION_PAUSED;
        timer->stop();
        pauseBtn->setText("Resume");
        setPlayStatus(LED_YELLOW, "Paused");
    } else {
        currentSimState = SIMULATION_PLAYING;
        timer->start(timerPeriodMs);
        pauseBtn->setText("Pause");
        setPlayStatus(LED_GREEN, "Running");
    }
    emit sigPause();
}

// Online only: 1x (10 ms) -> 2x (5 ms) -> 5x (2 ms) -> 1x
void SimulatorWnd::onSpeedUpClicked()
{
    if (isOfflineMode) return;

    if      (timerPeriodMs == 10) { speedUpBtn->setText("2x"); timerPeriodMs = 5;  }
    else if (timerPeriodMs == 5)  { speedUpBtn->setText("5x"); timerPeriodMs = 2;  }
    else                          { speedUpBtn->setText("1x"); timerPeriodMs = 10; }

    if (timer->isActive()) {
        timer->stop();
        timer->start(timerPeriodMs);
    }

    emit sigSpeedUp();
}

/*******************************************************************************
 * Online simulation
 ******************************************************************************/
void SimulatorWnd::onTimerTick()
{
    simulatorContainer->step();
}

void SimulatorWnd::onOnlineDataSample(float timeS, double vBat, float iSys, float iPlatform,
                                      float iBat, float socPct, float socSystemPct)
{
    if (socPct <= endSoC * 100.0f) {
        timer->stop();

        playBtn->setEnabled(false);
        stopBtn->setEnabled(true);
        pauseBtn->setEnabled(false);
        speedUpBtn->setEnabled(false);
        logInfoBtn->setEnabled(true);

        qDebug() << "Simulation finished, reached end SoC";
        return;
    }

    const double t = timeS;
    currentBatteryPlot->appendData ({(double)iBat},         {t});
    currentSystemPlot->appendData  ({(double)iSys},         {t});
    currentPlatformPlot->appendData({(double)iPlatform},    {t});
    voltagePlot->appendData        ({vBat},                 {t});
    socPlot->appendData            ({(double)socPct},       {t});
    socPlot->appendData2           ({(double)socSystemPct}, {t});

    currentSample++;
    progressBar->setValue((int)((float)currentSample / simulatorContainer->getNumberOfSamples() * 100.0f));
}

/*******************************************************************************
 * Offline simulation - every algo in its own thread, in parallel
 ******************************************************************************/
void SimulatorWnd::startOfflineSimulation()
{
    playBtn->setEnabled(false);
    configBtn->setEnabled(false);
    setPlayStatus(LED_GREEN, "Offline Processing");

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
        // <ALGO>_<PLATFORM>.csv, _2, _3 ... when the same pair is in the table twice
        const QString base = algoFileTag(tab.algo) + "_" + tab.platformName;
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
        // BUG-9: algoTabs[i].analysis is not reset, the error sums keep growing on every run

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
                    int progressPct = (localSample * 100) / container->getNumberOfSamples();
                    QMetaObject::invokeMethod(this, [=]() { progressBar->setValue(progressPct); });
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

    progressBar->setValue(100);
    setPlayStatus(LED_GREEN, "Offline Done");

    setToolBarEnabled(/*play*/ false, /*stop*/ true, /*pause*/ false, /*speedUp*/ false,
                      /*config*/ true, /*logInfo*/ true, /*simulationSettings*/ true);

    qDebug() << "All simulations finished";
}
