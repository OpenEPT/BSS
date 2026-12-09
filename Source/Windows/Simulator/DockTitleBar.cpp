#include "DockTitleBar.h"

#include <QDockWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QStyle>
#include <QScreen>
#include <QMouseEvent>
#include <QGuiApplication>

DockTitleBar::DockTitleBar(QDockWidget *aDock)
    : QWidget(aDock), dock(aDock)
{
    titleLabel = new QLabel(dock->windowTitle(), this);

    auto makeBtn = [this](QStyle::StandardPixmap icon, const QString &tip) {
        QToolButton *b = new QToolButton(this);
        b->setIcon(style()->standardIcon(icon));
        b->setToolTip(tip);
        b->setAutoRaise(true);
        b->setFocusPolicy(Qt::NoFocus);
        b->setFixedSize(18, 18);
        b->setIconSize(QSize(12, 12));
        return b;
    };
    maxBtn   = makeBtn(QStyle::SP_TitleBarMaxButton,   "Maximize");
    floatBtn = makeBtn(QStyle::SP_TitleBarNormalButton, "Float / dock");
    closeBtn = makeBtn(QStyle::SP_TitleBarCloseButton,  "Close");

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 2, 2, 2);
    layout->setSpacing(2);
    layout->addWidget(titleLabel, 1);
    layout->addWidget(maxBtn);
    layout->addWidget(floatBtn);
    layout->addWidget(closeBtn);

    connect(maxBtn,   &QToolButton::clicked, this, &DockTitleBar::toggleMaximized);
    connect(floatBtn, &QToolButton::clicked, this, [this]() {
        if (maximized) toggleMaximized();
        dock->setFloating(!dock->isFloating());
    });
    connect(closeBtn, &QToolButton::clicked, dock, &QDockWidget::close);
    connect(dock, &QDockWidget::windowTitleChanged, titleLabel, &QLabel::setText);
    connect(dock, &QDockWidget::topLevelChanged, this, &DockTitleBar::onTopLevelChanged);
}

QSize DockTitleBar::sizeHint() const
{
    return QSize(QWidget::sizeHint().width(), 22);
}

QSize DockTitleBar::minimumSizeHint() const
{
    return QSize(QWidget::minimumSizeHint().width(), 22);
}

void DockTitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        toggleMaximized();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void DockTitleBar::toggleMaximized()
{
    changingState = true;
    if (!maximized) {
        wasFloating = dock->isFloating();
        if (wasFloating)
            savedGeometry = dock->geometry();
        else
            dock->setFloating(true);

        QScreen *screen = dock->screen() ? dock->screen() : QGuiApplication::primaryScreen();
        dock->setGeometry(screen->availableGeometry());
        dock->raise();
        dock->activateWindow();
        maximized = true;
    } else {
        maximized = false;
        if (wasFloating)
            dock->setGeometry(savedGeometry);
        else
            dock->setFloating(false);
    }
    changingState = false;
    updateIcons();
}

void DockTitleBar::onTopLevelChanged(bool floating)
{
    // Dock dragged back into the main window while maximized
    if (!changingState && !floating && maximized) {
        maximized = false;
        updateIcons();
    }
}

void DockTitleBar::updateIcons()
{
    maxBtn->setIcon(style()->standardIcon(maximized ? QStyle::SP_TitleBarNormalButton
                                                    : QStyle::SP_TitleBarMaxButton));
    maxBtn->setToolTip(maximized ? "Restore" : "Maximize");
}
