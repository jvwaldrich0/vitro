/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "vitrounifiedwindow.h"

#include "vitrohelper.h"
#include "vitroopacity.h"
#include "vitrostyleconfigdata.h"

#include <KColorUtils>
#include <KIconLoader>

#include <QAbstractItemView>
#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QStyleOptionViewItem>
#include <QToolBar>
#include <QWidgetAction>
#include <QWindow>

namespace Vitro
{

namespace
{
constexpr int ButtonSize = 13;
constexpr int ButtonGap = 8;
constexpr int ButtonsLeft = 18;
constexpr int ButtonsWidth = 3 * ButtonSize + 2 * ButtonGap;
constexpr int ResizeBorder = 5;
constexpr int ToolBarHeight = 48;
constexpr int StripHeight = 34;

void toggleMaximized(QWidget *window)
{
    if (window->isMaximized())
        window->showNormal();
    else
        window->showMaximized();
}

//* close, minimize and maximize
class WindowButtons : public QWidget
{
public:
    explicit WindowButtons(QWidget *parent)
        : QWidget(parent)
    {
        setFixedSize(ButtonsWidth, ButtonSize + 4);
        setAttribute(Qt::WA_Hover);
        setCursor(Qt::ArrowCursor);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        static const QColor colors[] = {QColor(255, 95, 87), QColor(254, 188, 46), QColor(40, 200, 64)};
        const bool dark(qGray(palette().color(QPalette::Window).rgb()) < 110);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        for (int i = 0; i < 3; ++i) {
            const QRectF rect(buttonRect(i));
            // like macOS, the colors only show on the active window or under the cursor
            QColor color(isActiveWindow() || underMouse() ? colors[i] : dark ? QColor(95, 95, 99) : QColor(205, 205, 209));
            if (_pressed == i)
                color = color.darker(120);
            painter.setBrush(color);
            painter.setPen(QPen(QColor(0, 0, 0, 40), 0.5));
            painter.drawEllipse(rect.adjusted(0.25, 0.25, -0.25, -0.25));

            if (!underMouse())
                continue;
            painter.setPen(QPen(QColor(0, 0, 0, 150), 1.3, Qt::SolidLine, Qt::RoundCap));
            const QPointF c(rect.center());
            const qreal r(2.6);
            if (i == 0) {
                painter.drawLine(c + QPointF(-r, -r), c + QPointF(r, r));
                painter.drawLine(c + QPointF(-r, r), c + QPointF(r, -r));
            } else {
                painter.drawLine(c + QPointF(-r - 0.6, 0), c + QPointF(r + 0.6, 0));
                if (i == 2 && !window()->isMaximized())
                    painter.drawLine(c + QPointF(0, -r - 0.6), c + QPointF(0, r + 0.6));
            }
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        _pressed = event->button() == Qt::LeftButton ? buttonAt(event->position()) : -1;
        update();
        event->accept();
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        const int pressed(std::exchange(_pressed, -1));
        update();
        event->accept();
        if (pressed < 0 || buttonAt(event->position()) != pressed)
            return;

        // closing may delete this widget: nothing can run after it
        if (pressed == 0)
            window()->close();
        else if (pressed == 1)
            window()->showMinimized();
        else
            toggleMaximized(window());
    }

private:
    static QRectF buttonRect(int index)
    {
        return QRectF(index * (ButtonSize + ButtonGap), 2, ButtonSize, ButtonSize);
    }

    static int buttonAt(const QPointF &position)
    {
        for (int i = 0; i < 3; ++i) {
            if (buttonRect(i).adjusted(-2, -2, 2, 2).contains(position))
                return i;
        }
        return -1;
    }

    int _pressed = -1;
};

//* glass title strip for windows without a top toolbar
class TitleStrip : public QWidget
{
public:
    TitleStrip(QWidget *parent, const Helper &helper)
        : QWidget(parent)
        , _helper(helper)
    {
        connect(parent, &QWidget::windowTitleChanged, this, qOverload<>(&QWidget::update));
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const QPalette &palette(window()->palette());
        QPainter painter(this);
        QColor color(UnifiedWindow::sidebarColor(palette));
        if (window()->testAttribute(Qt::WA_TranslucentBackground)) {
            _helper.renderTransparentArea(&painter, rect());
            color = sidebarGlass(color, StyleConfigData::dolphinSidebarOpacity());
        }
        painter.fillRect(rect(), color);

        QFont title(font());
        title.setWeight(QFont::DemiBold);
        painter.setFont(title);
        painter.setPen(palette.color(isActiveWindow() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
        // the placeholder marks where the modified state goes
        QString text(window()->windowTitle());
        text.replace(QLatin1String("[*]"), window()->isWindowModified() ? QStringLiteral("•") : QString());
        // same margin on both sides, so the title is centered on the window and clears the buttons
        const int margin(ButtonsLeft + ButtonsWidth + 12);
        const QRect area(rect().adjusted(margin, 0, -margin, 0));
        painter.drawText(area, Qt::AlignCenter, QFontMetrics(title).elidedText(text.trimmed(), Qt::ElideMiddle, area.width()));
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        _pressed = event->button() == Qt::LeftButton;
        _start = event->position();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (_pressed && (event->position() - _start).manhattanLength() >= QApplication::startDragDistance()) {
            _pressed = false;
            window()->windowHandle()->startSystemMove();
        }
    }

    void mouseReleaseEvent(QMouseEvent *) override
    {
        _pressed = false;
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton)
            toggleMaximized(window());
    }

private:
    const Helper &_helper;
    bool _pressed = false;
    QPointF _start;
};

//* cuts the window corners and draws the hairline around it
class WindowOutline : public QWidget
{
public:
    WindowOutline(QWidget *parent, const UnifiedWindow *unified)
        : QWidget(parent)
        , _unified(unified)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (!_unified->isFloating())
            return;

        const bool dark(qGray(palette().color(QPalette::Window).rgb()) < 110);
        const qreal radius(StyleConfigData::cornerRadius());
        const QRectF frame(QRectF(QPointF(0, 0), parentWidget()->size()));

        QPainterPath corners;
        corners.setFillRule(Qt::OddEvenFill);
        // the native window can be a pixel larger than the widget at fractional scales
        corners.addRect(rect());
        corners.addRoundedRect(frame, radius, radius);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
        painter.fillPath(corners, Qt::black);

        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(dark ? QColor(255, 255, 255, 50) : QColor(0, 0, 0, 45), 1));
        painter.drawRoundedRect(frame.adjusted(0.5, 0.5, -0.5, -0.5), radius - 0.5, radius - 0.5);
    }

private:
    const UnifiedWindow *_unified;
};
}

//____________________________________________________________________
UnifiedWindow::UnifiedWindow(QMainWindow *window, const Helper &helper)
    : QObject(window)
    , _window(window)
    , _helper(helper)
{
    setObjectName(QStringLiteral("_vitro_unified_window"));
    // a native window created before the style asked for translucency has no alpha channel:
    // recreate it while it is still hidden, keeping the QWindow others may be connected to
    if (QWindow *handle = window->windowHandle(); handle && !window->isVisible() && handle->format().alphaBufferSize() < 8) {
        struct Access : QWidget {
            static void recreate(QWidget *widget)
            {
                (widget->*(&Access::create))(0, true, true);
            }
        };
        handle->destroy();
        window->setAttribute(Qt::WA_WState_Created, false);
        window->setAttribute(Qt::WA_TranslucentBackground);
        Access::recreate(window);
    }
    window->installEventFilter(this);
    if (window->isVisible())
        attach();
}

//____________________________________________________________________
UnifiedWindow *UnifiedWindow::find(const QWidget *widget)
{
    return widget ? widget->window()->findChild<UnifiedWindow *>(QStringLiteral("_vitro_unified_window"), Qt::FindDirectChildrenOnly) : nullptr;
}

//____________________________________________________________________
QToolBar *UnifiedWindow::toolBar() const
{
    // a visible menu bar sits above the toolbars: they can't replace the title bar then
    if (const QWidget *menu = _window->menuWidget(); menu && menu->isVisible() && menu->height() > 0)
        return nullptr;

    QToolBar *first = nullptr;
    const auto toolBars = _window->findChildren<QToolBar *>(Qt::FindDirectChildrenOnly);
    for (QToolBar *toolBar : toolBars) {
        if (!toolBar->isVisible() || toolBar->isFloating() || _window->toolBarArea(toolBar) != Qt::TopToolBarArea)
            continue;
        if (!first || toolBar->y() < first->y() || (toolBar->y() == first->y() && toolBar->x() < first->x()))
            first = toolBar;
    }
    return first;
}

//____________________________________________________________________
bool UnifiedWindow::ownsToolBar(const QWidget *widget) const
{
    const QToolBar *main(toolBar());
    return main && widget->parentWidget() == _window && widget->y() == main->y();
}

//____________________________________________________________________
int UnifiedWindow::stripHeight() const
{
    return _strip && !_strip->isHidden() ? _strip->height() : 0;
}

//____________________________________________________________________
bool UnifiedWindow::supports(const QWidget *window)
{
    return window->inherits("DolphinMainWindow") || window->inherits("Konsole::MainWindow") || window->inherits("SettingsBase");
}

//____________________________________________________________________
void UnifiedWindow::paintAccentIcon(QPainter *painter, const QStyleOptionViewItem &option)
{
    const auto view(qobject_cast<const QAbstractItemView *>(option.widget));
    if (!view || option.state & QStyle::State_Selected || !view->inherits("KFilePlacesView"))
        return;

    // same position as KFilePlacesViewDelegate, which picks the icon colors itself right before painting
    constexpr int margin(4);
    const int size(qMin(view->iconSize().width(), view->iconSize().height()));
    const int x(option.direction == Qt::LeftToRight ? option.rect.left() + margin : option.rect.right() - margin - size);
    const QRect rect(x, option.rect.top() + (option.rect.height() - size) / 2, size, size);

    QPalette palette(option.palette);
    palette.setColor(QPalette::WindowText, palette.color(QPalette::Highlight));
    KIconLoader::global()->setCustomPalette(palette);
    // the delegate doesn't fill the index of the option
    const QPixmap pixmap(view->indexAt(option.rect.center()).data(Qt::DecorationRole).value<QIcon>().pixmap(rect.size(), painter->device()->devicePixelRatioF()));
    KIconLoader::global()->resetPalette();
    painter->drawPixmap(rect.topLeft(), pixmap);

    // keep the delegate from painting its own icon on top
    const QRegion everything(view->viewport()->rect());
    painter->setClipRegion(everything - rect, painter->hasClipping() ? Qt::IntersectClip : Qt::ReplaceClip);
}

//____________________________________________________________________
bool UnifiedWindow::isSidebar(const QWidget *dock)
{
    return dock->isVisible() && !dock->isWindow() && dock->x() == 0 && dock->objectName() != QLatin1String("terminalDock");
}

//____________________________________________________________________
int UnifiedWindow::sidebarWidth() const
{
    static const QRegularExpression names(QStringLiteral("^(places|folders|info)Dock$"));
    const auto docks = _window->findChildren<QWidget *>(names, Qt::FindDirectChildrenOnly);
    for (const QWidget *dock : docks) {
        if (isSidebar(dock))
            return dock->width();
    }
    return 0;
}

//____________________________________________________________________
bool UnifiedWindow::isFloating() const
{
    return !_window->isMaximized() && !_window->isFullScreen();
}

//____________________________________________________________________
QColor UnifiedWindow::contentColor(const QPalette &palette)
{
    return palette.color(QPalette::Base);
}

//____________________________________________________________________
QColor UnifiedWindow::sidebarColor(const QPalette &palette)
{
    // on dark themes the scheme already makes it lighter than the contents
    return palette.color(QPalette::Window);
}

//____________________________________________________________________
QColor UnifiedWindow::dividerColor(const QPalette &palette)
{
    // a dark line would vanish next to black contents
    return qGray(palette.color(QPalette::Window).rgb()) < 110 ? QColor(255, 255, 255, 31) : QColor(0, 0, 0, 35);
}

//____________________________________________________________________
void UnifiedWindow::paintToolBar(QPainter *painter, const QWidget *toolBar, int sidebarOpacity) const
{
    const QRect rect(toolBar->rect());
    const int split(qMax(0, sidebarWidth() - toolBar->x()));
    const QRect side(0, 0, split, rect.height());

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, false);
    if (split > 0) {
        _helper.renderTransparentArea(painter, side);
        painter->fillRect(side, sidebarGlass(sidebarColor(_window->palette()), sidebarOpacity));
    }
    painter->fillRect(rect.adjusted(split, 0, 0, 0), contentColor(_window->palette()));
    if (split > 0)
        painter->fillRect(QRect(split - 1, 0, 1, rect.height()), dividerColor(_window->palette()));
    painter->restore();
}

//____________________________________________________________________
void UnifiedWindow::attach()
{
    QWindow *handle(_window->windowHandle());
    if (!handle)
        return;

    if (_handle != handle) {
        if (_handle)
            _handle->removeEventFilter(this);
        _handle = handle;
        handle->installEventFilter(this);
        // set on the native window only: changing the widget flags would recreate and hide it
        handle->setFlag(Qt::FramelessWindowHint, true);
    }

    if (!_buttons) {
        _strip = new TitleStrip(_window, _helper);
        _strip->hide();
        _buttons = new WindowButtons(_window);
        _outline = new WindowOutline(_window, this);
        _buttons->show();
        _outline->show();
    }
    updateLayout();
}

//____________________________________________________________________
void UnifiedWindow::updateLayout()
{
    if (!_buttons)
        return;

    QToolBar *current(toolBar());
    if (current != _toolBar) {
        if (_toolBar) {
            _toolBar->removeEventFilter(this);
            _toolBar->removeAction(_spacer);
            _toolBar->setMinimumHeight(0);
        }
        _toolBar = current;
        if (current)
            current->installEventFilter(this);
    }

    // the toolbar items start after the sidebar, or after the buttons when it is hidden
    if (current) {
        if (!_spacer) {
            auto spacer(new QWidget);
            spacer->setAttribute(Qt::WA_TransparentForMouseEvents);
            _spacer = new QWidgetAction(this);
            _spacer->setDefaultWidget(spacer);
        }
        // toolbars are rebuilt when the user edits them, so the position is checked every time
        const auto actions(current->actions());
        if (actions.isEmpty() || actions.first() != _spacer)
            current->insertAction(actions.isEmpty() ? nullptr : actions.first(), _spacer);

        const int left(qMax(sidebarWidth(), ButtonsLeft + ButtonsWidth + 8) - current->x() + 4);
        if (_spacer->defaultWidget()->width() != left)
            _spacer->defaultWidget()->setFixedWidth(left);
        if (current->minimumHeight() != ToolBarHeight)
            current->setMinimumHeight(ToolBarHeight);
        current->update();
    }

    const bool showStrip(!current && !_window->isFullScreen());
    _strip->setGeometry(0, 0, _window->width(), StripHeight);
    _strip->setVisible(showStrip);
    _strip->raise();
    const QMargins margins(0, showStrip ? StripHeight : 0, 0, 0);
    if (_window->contentsMargins() != margins)
        _window->setContentsMargins(margins);

    const int center(current ? current->y() + current->height() / 2 : StripHeight / 2);
    _buttons->move(ButtonsLeft, center - _buttons->height() / 2);
    _buttons->setVisible(!_window->isFullScreen());
    _buttons->raise();
    _outline->setGeometry(_window->rect().adjusted(0, 0, 1, 1));
    _outline->raise();
}

//____________________________________________________________________
Qt::Edges UnifiedWindow::edgesAt(const QPointF &position) const
{
    Qt::Edges edges;
    if (!isFloating())
        return edges;
    if (position.x() < ResizeBorder)
        edges |= Qt::LeftEdge;
    else if (position.x() >= _window->width() - ResizeBorder)
        edges |= Qt::RightEdge;
    if (position.y() < ResizeBorder)
        edges |= Qt::TopEdge;
    else if (position.y() >= _window->height() - ResizeBorder)
        edges |= Qt::BottomEdge;
    return edges;
}

//____________________________________________________________________
void UnifiedWindow::setResizeCursor(Qt::Edges edges)
{
    if (!edges) {
        if (std::exchange(_resizeCursor, false))
            QApplication::restoreOverrideCursor();
        return;
    }

    Qt::CursorShape shape(Qt::SizeHorCursor);
    if (edges == (Qt::TopEdge | Qt::LeftEdge) || edges == (Qt::BottomEdge | Qt::RightEdge))
        shape = Qt::SizeFDiagCursor;
    else if (edges == (Qt::TopEdge | Qt::RightEdge) || edges == (Qt::BottomEdge | Qt::LeftEdge))
        shape = Qt::SizeBDiagCursor;
    else if (edges & (Qt::TopEdge | Qt::BottomEdge))
        shape = Qt::SizeVerCursor;

    if (_resizeCursor)
        QApplication::changeOverrideCursor(shape);
    else
        QApplication::setOverrideCursor(shape);
    _resizeCursor = true;
}

//____________________________________________________________________
bool UnifiedWindow::eventFilter(QObject *object, QEvent *event)
{
    // resize borders: handled on the native window, before any widget sees the event
    if (_handle && object == _handle) {
        switch (event->type()) {
        case QEvent::MouseMove: {
            auto mouse(static_cast<QMouseEvent *>(event));
            if (mouse->buttons() == Qt::NoButton) {
                setResizeCursor(edgesAt(mouse->position()));
            } else if (_dragWidget && (mouse->position() - _dragStart).manhattanLength() >= QApplication::startDragDistance()) {
                // the compositor takes the pointer: release the button outside of it, so it isn't clicked
                QWidget *widget(std::exchange(_dragWidget, nullptr));
                QMouseEvent release(QEvent::MouseButtonRelease, QPointF(-1, -1), mouse->globalPosition(), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(widget, &release);
                return _handle->startSystemMove();
            }
            break;
        }
        case QEvent::MouseButtonPress: {
            auto mouse(static_cast<QMouseEvent *>(event));
            const Qt::Edges edges(edgesAt(mouse->position()));
            if (mouse->button() == Qt::LeftButton && edges) {
                setResizeCursor({});
                return _handle->startSystemResize(edges);
            }
            // the empty part of the location bar is a button that fills most of the toolbar
            _dragWidget = nullptr;
            QWidget *child(_window->childAt(mouse->position().toPoint()));
            if (mouse->button() == Qt::LeftButton && child && child->inherits("KDEPrivate::KUrlNavigatorToggleButton") && _toolBar && _toolBar->isAncestorOf(child)) {
                _dragWidget = child;
                _dragStart = mouse->position();
            }
            break;
        }
        case QEvent::MouseButtonRelease:
            _dragWidget = nullptr;
            break;
        case QEvent::Leave:
        case QEvent::Hide:
        case QEvent::Close:
            setResizeCursor({});
            break;
        default:
            break;
        }
        return false;
    }

    if (object == _window) {
        switch (event->type()) {
        case QEvent::Show:
            attach();
            break;
        case QEvent::Resize:
        case QEvent::LayoutRequest:
        case QEvent::WindowStateChange:
            updateLayout();
            break;
        case QEvent::WindowActivate:
        case QEvent::WindowDeactivate:
            if (_buttons) {
                _buttons->update();
                _strip->update();
            }
            break;
        case QEvent::ChildAdded:
        case QEvent::ChildRemoved:
            // keep the outline above panels created later
            if (_outline)
                QMetaObject::invokeMethod(this, &UnifiedWindow::updateLayout, Qt::QueuedConnection);
            break;
        default:
            break;
        }
        return false;
    }

    if (_toolBar && object == _toolBar) {
        if (event->type() == QEvent::MouseButtonDblClick && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            toggleMaximized(_window);
            return true;
        }
        if (event->type() == QEvent::Move || event->type() == QEvent::Resize || event->type() == QEvent::Hide || event->type() == QEvent::ActionAdded)
            QMetaObject::invokeMethod(this, &UnifiedWindow::updateLayout, Qt::QueuedConnection);
    }
    return false;
}
}
