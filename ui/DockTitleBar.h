#ifndef DOCKTITLEBAR_H
#define DOCKTITLEBAR_H

#include <QWidget>
#include <QPointer>

class QDockWidget;
class QLabel;
class QToolButton;

// Title bar for plot docks: title, full screen, detach/attach and close buttons.
// Full screen moves the dock content into its own window shown full screen on
// the dock's monitor; the same button or Esc puts it back. Double click on the
// title also toggles full screen.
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

    QPointer<QWidget> maxWindow;     // window holding the content while full screen
    QPointer<QWidget> content;       // the dock's widget (plot)
    QPointer<QWidget> placeholder;   // shown in the dock meanwhile
    int               savedMaxHeight = QWIDGETSIZE_MAX;
};

#endif // DOCKTITLEBAR_H
