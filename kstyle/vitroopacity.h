// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef vitroopacity_h
#define vitroopacity_h

#include "vitrostyleconfigdata.h"

#include <QColor>
#include <QWidget>

namespace Vitro
{
//* opacity (0-100) to paint a translucent area of widget's window with:
//* fully opaque while the window is inactive, if OpaqueInactiveWindows is set
inline int effectiveOpacity(int opacity, const QWidget *widget)
{
    return StyleConfigData::opaqueInactiveWindows() && widget && !widget->isActiveWindow() ? 100 : opacity;
}

//* alpha of a translucent surface; dark ones let less through, or a bright wallpaper turns them grey
inline qreal tintAlpha(int opacity, const QColor &tint)
{
    const qreal alpha(opacity / 100.0);
    return qGray(tint.rgb()) < 110 ? 1 - (1 - alpha) * 0.2 : alpha;
}

//* color of the sidebar, the glass surface of the window
inline QColor sidebarGlass(QColor color, int opacity)
{
    if (opacity >= 100)
        return color;
    qreal alpha(opacity / 100.0);
    if (qGray(color.rgb()) < 110) {
        // darker and more see-through: the hue behind it shows, but a bright one doesn't turn it grey
        color = QColor::fromRgbF(color.redF() * 0.6, color.greenF() * 0.6, color.blueF() * 0.6);
        alpha = 1 - (1 - alpha) * 0.55;
    }
    color.setAlphaF(alpha);
    return color;
}
}

#endif
