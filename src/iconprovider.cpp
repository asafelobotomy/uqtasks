#include "iconprovider.h"

#include <QFileInfo>
#include <QIcon>
#include <QPainter>
#include <QUrl>

namespace uqtasks {

QPixmap IconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requested)
{
    const int side = requested.isValid() && requested.width() > 0 ? qMin(requested.width(), 256) : 44;
    const QString name = QUrl::fromPercentEncoding(id.toUtf8());
    QIcon icon;
    if (name.startsWith(u'/')) {
        if (QFileInfo(name).isFile())
            icon = QIcon(name);
    } else if (!name.isEmpty() && !name.contains(u'/')) {
        icon = QIcon::fromTheme(name);
        if (icon.isNull())
            icon = QIcon::fromTheme(name.toLower());
    }
    if (icon.isNull())
        icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    QPixmap pm;
    if (!icon.isNull())
        pm = icon.pixmap(QSize(side, side));
    if (pm.isNull()) {
        pm = QPixmap(side, side);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(128, 128, 134, 200));
        const qreal m = side * 0.14;
        p.drawRoundedRect(QRectF(m, m, side - 2 * m, side - 2 * m), side * 0.18, side * 0.18);
        p.setBrush(QColor(255, 255, 255, 150));
        p.drawRect(QRectF(side * 0.3, side * 0.38, side * 0.4, side * 0.07));
        p.drawRect(QRectF(side * 0.3, side * 0.54, side * 0.28, side * 0.07));
    }
    if (size)
        *size = pm.size();
    return pm;
}

} // namespace uqtasks
