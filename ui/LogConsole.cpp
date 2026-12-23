#include "LogConsole.h"

#include <QPointer>
#include <QDateTime>
#include <QFontDatabase>
#include <QMenu>
#include <QContextMenuEvent>

namespace {

QPointer<LogConsole> g_console;
QtMessageHandler     g_previousHandler = nullptr;

constexpr int LOG_MAX_LINES = 5000;   // older lines are dropped
constexpr int LOG_HEIGHT    = 150;    // max height [px], as before

// Colors (dark console)
const char *COLOR_BACKGROUND = "#1e1f22";
const char *COLOR_TEXT       = "#d4d4d4";
const char *COLOR_TIME       = "#6f737a";
const char *COLOR_SELECTION  = "#2f4a6d";

struct level_t { const char *name; const char *color; };

level_t levelOf(int type)
{
    switch (type) {
    case QtDebugMsg:    return { "DEBUG", "#7aa6da" };
    case QtInfoMsg:     return { "INFO ", "#8fbf7f" };
    case QtWarningMsg:  return { "WARN ", "#e5c07b" };
    case QtCriticalMsg:
    case QtFatalMsg:    return { "ERROR", "#f07178" };
    default:            return { "LOG  ", COLOR_TEXT };
    }
}

} // namespace

LogConsole::LogConsole(QWidget *parent)
    : QPlainTextEdit(parent)
{
    setReadOnly(true);
    setMaximumBlockCount(LOG_MAX_LINES);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setFrameShape(QFrame::NoFrame);
    setMinimumHeight(80);
    setMaximumHeight(LOG_HEIGHT);

    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSize(10);
    setFont(font);

    setStyleSheet(QString("QPlainTextEdit { background-color: %1; color: %2;"
                          " selection-background-color: %3; padding: 4px; }")
                      .arg(COLOR_BACKGROUND, COLOR_TEXT, COLOR_SELECTION));
}

LogConsole::~LogConsole()
{
    if (g_console == this) {
        g_console = nullptr;
        qInstallMessageHandler(g_previousHandler);
    }
}

QSize LogConsole::sizeHint() const
{
    return QSize(QPlainTextEdit::sizeHint().width(), LOG_HEIGHT);
}

void LogConsole::installMessageHandler()
{
    g_console = this;
    QtMessageHandler prev = qInstallMessageHandler(&LogConsole::messageHandler);
    if (prev != &LogConsole::messageHandler)
        g_previousHandler = prev;
}

void LogConsole::messageHandler(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    if (g_previousHandler)
        g_previousHandler(type, ctx, msg);   // keep terminal output

    // Queued: may be called from the offline worker threads
    if (g_console)
        QMetaObject::invokeMethod(g_console, "appendMessage", Qt::QueuedConnection,
                                  Q_ARG(int, int(type)), Q_ARG(QString, msg));
}

void LogConsole::appendMessage(int type, const QString &msg)
{
    const level_t level = levelOf(type);
    const QString time  = QTime::currentTime().toString("HH:mm:ss");

    QString text = msg.toHtmlEscaped();
    text.replace(' ', "&nbsp;");

    appendHtml(QString("<span style='color:%1'>%2</span>&nbsp;&nbsp;"
                       "<span style='color:%3'>%4</span>&nbsp;&nbsp;"
                       "<span style='color:%5'>%6</span>")
                   .arg(COLOR_TIME, time, level.color,
                        QString(level.name).replace(' ', "&nbsp;"), COLOR_TEXT, text));
}

void LogConsole::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu *menu = createStandardContextMenu();
    menu->addSeparator();
    menu->addAction("Clear", this, &QPlainTextEdit::clear);
    menu->exec(event->globalPos());
    delete menu;
}
