#ifndef DOCKTITLEBAR_H
#define DOCKTITLEBAR_H

#include <QWidget>
#include <QPointer>

class QDockWidget;
class QLabel;
class QToolButton;

// Title bar for plot docks: title, maximize/restore, float and close buttons.
// Maximize moves the dock content into a normal window that the window manager
// maximizes; restore (same button, Esc, or closing that window) puts it back.
// Double click on the title also toggles maximize.
class DockTitleBar : public QWidget
{
    Q_OBJECT
public:
    explicit DockTitleBar(QDockWidget *dock);
    ~DockTitleBar() override;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void toggleMaximized();

private:
    void maximize();
    void restore();
    void updateIcons();

    QDockWidget *dock;
    QLabel      *titleLabel;
    QToolButton *maxBtn;
    QToolButton *floatBtn;
    QToolButton *closeBtn;

    QPointer<QWidget> maxWindow;     // window holding the content while maximized
    QPointer<QWidget> content;       // the dock's widget (plot)
    QPointer<QWidget> placeholder;   // shown in the dock meanwhile
};

#endif // DOCKTITLEBAR_H
