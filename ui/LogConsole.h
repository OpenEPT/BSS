#ifndef LOGCONSOLE_H
#define LOGCONSOLE_H

#include <QPlainTextEdit>

// Log console for the simulator: receives qDebug/qInfo/qWarning/qCritical
// (also from worker threads) and shows them with time and a colored level.
class LogConsole : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit LogConsole(QWidget *parent = nullptr);
    ~LogConsole() override;

    // Route Qt messages into this console (previous handler still gets them)
    void installMessageHandler();

    QSize sizeHint() const override;

public slots:
    void appendMessage(int type, const QString &msg);

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    static void messageHandler(QtMsgType type, const QMessageLogContext &ctx, const QString &msg);
};

#endif // LOGCONSOLE_H
