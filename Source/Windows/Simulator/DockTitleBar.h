#ifndef DOCKTITLEBAR_H
#define DOCKTITLEBAR_H

#include <QWidget>
#include <QRect>

class QDockWidget;
class QLabel;
class QToolButton;

// Title bar for plot docks: title, maximize/restore, float and close buttons.
// Maximize makes the dock float and fill the screen it is on; restore puts it
// back where it was (docked or floating). Double click on the title does the same.
class DockTitleBar : public QWidget
{
    Q_OBJECT
public:
    explicit DockTitleBar(QDockWidget *dock);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private slots:
    void toggleMaximized();
    void onTopLevelChanged(bool floating);

private:
    void updateIcons();

    QDockWidget *dock;
    QLabel      *titleLabel;
    QToolButton *maxBtn;
    QToolButton *floatBtn;
    QToolButton *closeBtn;

    bool  maximized    = false;
    bool  wasFloating  = false;
    bool  changingState = false;
    QRect savedGeometry;
};

#endif // DOCKTITLEBAR_H
