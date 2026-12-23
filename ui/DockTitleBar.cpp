#include "DockTitleBar.h"

#include <QDockWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QStyle>
#include <QScreen>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QGuiApplication>

DockTitleBar::DockTitleBar(QDockWidget *aDock)
    : QWidget(aDock), dock(aDock)
{
    titleLabel = new QLabel(dock->windowTitle(), this);

    setObjectName("dockTitleBar");
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet("#dockTitleBar { background-color: palette(button);"
                  " border-bottom: 1px solid palette(mid); }");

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
    maxBtn   = makeBtn(QStyle::SP_TitleBarMaxButton,   "Full screen");
    floatBtn = makeBtn(QStyle::SP_TitleBarNormalButton, "Detach / attach (detached dock can be moved and resized)");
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
        restore();
        dock->setFloating(!dock->isFloating());
    });
    connect(closeBtn, &QToolButton::clicked, this, [this]() {
        restore();
        dock->close();
    });
    connect(dock, &QDockWidget::windowTitleChanged, titleLabel, &QLabel::setText);
}

DockTitleBar::~DockTitleBar()
{
    // Dock is being destroyed while maximized: the content goes with the window
    if (maxWindow) {
        maxWindow->removeEventFilter(this);
        maxWindow->deleteLater();
    }
}

QSize DockTitleBar::sizeHint() const
{
    return QSize(QWidget::sizeHint().width(), 24);
}

QSize DockTitleBar::minimumSizeHint() const
{
    return QSize(QWidget::minimumSizeHint().width(), 24);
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

bool DockTitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == maxWindow) {
        if (event->type() == QEvent::Close) {          // window's X -> back to the dock
            event->ignore();
            restore();
            return true;
        }
        if (event->type() == QEvent::KeyPress &&
            static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
            restore();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void DockTitleBar::toggleMaximized()
{
    if (maxWindow) restore();
    else           maximize();
}

void DockTitleBar::maximize()
{
    if (maxWindow || !dock->widget()) return;

    // Screen the dock is on now
    const QPoint center = dock->mapToGlobal(dock->rect().center());
    QScreen *screen = QGuiApplication::screenAt(center);
    if (!screen) screen = dock->window()->screen();
    if (!screen) screen = QGuiApplication::primaryScreen();

    content = dock->widget();
    savedMaxHeight = content->maximumHeight();      // e.g. log console is capped in the dock
    content->setMaximumHeight(QWIDGETSIZE_MAX);

    placeholder = new QLabel("Shown in full screen (Esc to return)");
    static_cast<QLabel *>(placeholder.data())->setAlignment(Qt::AlignCenter);
    dock->setWidget(placeholder);

    // Separate top level window shown full screen on the monitor the dock is on.
    maxWindow = new QWidget(nullptr, Qt::Window);
    maxWindow->setAttribute(Qt::WA_DeleteOnClose, false);
    maxWindow->setWindowTitle(dock->windowTitle());
    QVBoxLayout *l = new QVBoxLayout(maxWindow);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(0);

    // Bar on top with the title and a visible way out of full screen
    QWidget *bar = new QWidget(maxWindow);
    bar->setObjectName("fullScreenBar");
    bar->setStyleSheet("#fullScreenBar { border-bottom: 1px solid palette(mid); }");
    bar->setAttribute(Qt::WA_StyledBackground);
    QHBoxLayout *barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(8, 2, 4, 2);
    barLayout->addWidget(new QLabel(dock->windowTitle(), bar), 1);
    QToolButton *exitBtn = new QToolButton(bar);
    exitBtn->setIcon(style()->standardIcon(QStyle::SP_TitleBarNormalButton));
    exitBtn->setText("Exit full screen (Esc)");
    exitBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    exitBtn->setAutoRaise(true);
    exitBtn->setFocusPolicy(Qt::NoFocus);
    connect(exitBtn, &QToolButton::clicked, this, &DockTitleBar::restore);
    barLayout->addWidget(exitBtn);
    l->addWidget(bar);

    l->addWidget(content);
    content->show();
    maxWindow->installEventFilter(this);

    QRect start(QPoint(0, 0), screen->availableGeometry().size() * 0.8);
    start.moveCenter(screen->availableGeometry().center());
    maxWindow->setGeometry(start);
    maxWindow->showFullScreen();
    maxWindow->raise();
    maxWindow->activateWindow();

    updateIcons();
}

void DockTitleBar::restore()
{
    if (!maxWindow) return;

    QWidget *win = maxWindow;
    maxWindow = nullptr;
    win->removeEventFilter(this);

    if (content) {
        content->setMaximumHeight(savedMaxHeight);
        dock->setWidget(content);       // reparents the plot back into the dock
        content->show();
    }
    if (placeholder) placeholder->deleteLater();
    win->hide();
    win->deleteLater();

    updateIcons();
}

void DockTitleBar::updateIcons()
{
    const bool maximized = !maxWindow.isNull();
    maxBtn->setIcon(style()->standardIcon(maximized ? QStyle::SP_TitleBarNormalButton
                                                    : QStyle::SP_TitleBarMaxButton));
    maxBtn->setToolTip(maximized ? "Exit full screen (Esc)" : "Full screen");
}
