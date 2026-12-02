#include "scdrrules.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSet>

namespace uqtasks {

QHash<int, Priority> parseProcesses(const QByteArray &json)
{
    QHash<int, Priority> out;
    const QJsonArray arr = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        const int pid = o.value(QLatin1String("pid")).toInt();
        const QString profile = o.value(QLatin1String("profile")).toString();
        if (pid <= 0 || profile.isEmpty())
            continue;
        out.insert(pid, {profile.left(64), o.value(QLatin1String("role")).toString().left(32),
                         o.value(QLatin1String("why")).toString().left(300),
                         o.value(QLatin1String("app")).toString().left(200)});
    }
    return out;
}

QStringList profileNames(const QJsonObject &settings)
{
    QSet<QString> names;
    for (const char *part : {"base", "layer"}) {
        const QJsonObject profiles =
            settings.value(QLatin1String(part)).toObject().value(QLatin1String("profile")).toObject();
        for (auto it = profiles.constBegin(); it != profiles.constEnd(); ++it)
            names.insert(it.key());
    }
    QStringList out(names.cbegin(), names.cend());
    out.sort();
    return out;
}

bool validRuleName(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._+@ -]{0,63}$"));
    return re.match(name).hasMatch();
}

// A rule this window would have written: exactly {profile, name} with name a string (or a
// one-name list) equal to `name`.
static bool plainRuleFor(const QJsonValue &v, const QString &name)
{
    const QJsonObject r = v.toObject();
    if (r.size() != 2 || !r.contains(QLatin1String("profile")) || !r.contains(QLatin1String("name")))
        return false;
    const QJsonValue n = r.value(QLatin1String("name"));
    if (n.isString())
        return n.toString() == name;
    const QJsonArray a = n.toArray();
    return a.size() == 1 && a.at(0).toString() == name;
}

QString layerProfile(const QJsonObject &layer, const QString &name)
{
    const QJsonArray rules = layer.value(QLatin1String("rule")).toArray();
    for (const QJsonValue &r : rules)
        if (plainRuleFor(r, name))
            return r.toObject().value(QLatin1String("profile")).toString();
    return {};
}

QJsonObject withAppProfile(QJsonObject layer, const QString &name, const QString &profile,
                           const QStringList &known, QString *error)
{
    if (!validRuleName(name)) {
        *error = QStringLiteral("\"%1\" can't be a rule name (letters, digits and . _ + @ - only)").arg(name);
        return layer;
    }
    if (!profile.isEmpty() && !known.contains(profile)) {
        *error = QStringLiteral("scdr has no profile called \"%1\"").arg(profile);
        return layer;
    }
    const QJsonValue raw = layer.value(QLatin1String("rule"));
    if (!raw.isUndefined() && !raw.isArray()) {
        *error = QStringLiteral("scdr's settings have rules this window can't read");
        return layer;
    }
    QJsonArray kept;
    for (const QJsonValue &r : raw.toArray())
        if (!plainRuleFor(r, name))
            kept.append(r);
    if (!profile.isEmpty())
        kept.append(QJsonObject{{"profile", profile}, {"name", name}});
    if (kept.isEmpty())
        layer.remove(QLatin1String("rule"));
    else
        layer.insert(QLatin1String("rule"), kept);
    return layer;
}

QString describe(const Priority &p)
{
    if (p.profile.isEmpty())
        return QStringLiteral("scdr leaves it as it started");
    if (p.role == QLatin1String("foreground"))
        return QStringLiteral("Boosted: the app you're using");
    if (p.role == QLatin1String("audio"))
        return QStringLiteral("Boosted: playing or recording audio");
    if (p.role == QLatin1String("game"))
        return QStringLiteral("Boosted: a game (GameMode)");
    if (p.role == QLatin1String("background"))
        return QStringLiteral("Held back: the processor is busy and this app isn't focused");
    const QString source = p.why.section(u' ', 0, 0);
    if (source.endsWith(QLatin1String("settings.toml")))
        return QStringLiteral("Your rule");
    if (source.startsWith(u'/'))
        return QStringLiteral("Rule in %1").arg(QFileInfo(source).fileName());
    return p.why;
}

} // namespace uqtasks
