// `image://appicon/<name>`: an app's icon from the icon theme (or a path from its desktop
// entry), else the theme's generic program icon, else a plain grey tile. Loaded synchronously:
// theme lookups must stay on the window's thread.
#pragma once

#include <QQuickImageProvider>

namespace uqtasks {

class IconProvider : public QQuickImageProvider {
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requested) override;
};

} // namespace uqtasks
