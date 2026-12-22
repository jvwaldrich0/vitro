/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QMainWindow>
#include <QPointer>

class QStyleOptionViewItem;
class QToolBar;
class QWidgetAction;

namespace Vitro
{
class Helper;

/**
 * Finder-like window: no title bar, a sidebar that reaches the top edge and
 * window buttons drawn over it. Replaces what the decoration would provide:
 * buttons, rounded corners, outline, resize borders and double click to maximize.
 * Moving the window is already handled by WindowManager through the toolbar.
 */
class UnifiedWindow : public QObject
{
    Q_OBJECT

public:
    UnifiedWindow(QMainWindow *window, const Helper &helper);

    //* windows that get this treatment
    static bool supports(const QWidget *window);

    //* paint the icon of a places list item in the accent color, instead of its delegate
    static void paintAccentIcon(QPainter *painter, const QStyleOptionViewItem &option);

    //* the instance attached to the widget's window, if any
    static UnifiedWindow *find(const QWidget *widget);

    //* top toolbar that takes the place of the title bar
    QToolBar *toolBar() const;

    //* true for every toolbar sharing the row of the main one
    bool ownsToolBar(const QWidget *toolBar) const;

    //* height of the glass strip that replaces the title bar when there is no toolbar to merge with
    int stripHeight() const;

    //* true for the panel on the left edge, the only one made of glass
    static bool isSidebar(const QWidget *dock);

    //* width of the sidebar on the left edge, 0 if there is none
    int sidebarWidth() const;

    //* false when maximized or full screen: corners are square and edges don't resize
    bool isFloating() const;

    //* opaque surface shared by the toolbar and the contents
    static QColor contentColor(const QPalette &palette);

    //* tint of the translucent sidebar, without opacity
    static QColor sidebarColor(const QPalette &palette);

    //* hairline between the sidebar and the contents
    static QColor dividerColor(const QPalette &palette);

    void paintToolBar(QPainter *painter, const QWidget *toolBar, int sidebarOpacity) const;

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void attach();
    void updateLayout();
    Qt::Edges edgesAt(const QPointF &position) const;
    void setResizeCursor(Qt::Edges edges);

    QMainWindow *_window;
    const Helper &_helper;
    QWidget *_buttons = nullptr;
    QWidget *_outline = nullptr;
    QWidget *_strip = nullptr;
    QPointer<QToolBar> _toolBar;
    QWidgetAction *_spacer = nullptr;
    QPointer<QWindow> _handle;
    QPointer<QWidget> _dragWidget;
    QPointF _dragStart;
    bool _resizeCursor = false;
};
}
