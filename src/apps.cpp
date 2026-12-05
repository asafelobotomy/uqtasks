#include "apps.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QSet>

namespace uqtasks {

static QString execProgram(const QString &exec)
{
    const QStringList words = exec.split(u' ', Qt::SkipEmptyParts);
    for (int i = 0; i < words.size(); ++i) {
        QString w = words.at(i);
        w.remove(u'"');
        if (w == QLatin1String("env") || w.contains(u'='))
            continue;
        return appKey(QFileInfo(w).fileName());
    }
    return {};
}

void DesktopIndex::add(const QString &id, const QByteArray &text)
{
    if (m_byId.contains(stemKey(id)))
        return;
    bool inEntry = false;
    QString name, icon, wmClass, exec, type;
    for (const QByteArray &raw : text.split('\n')) {
        const QByteArray line = raw.trimmed();
        if (line.startsWith('[')) {
            inEntry = line == "[Desktop Entry]";
            continue;
        }
        const int eq = line.indexOf('=');
        if (!inEntry || eq <= 0)
            continue;
        const QByteArray key = line.left(eq).trimmed();
        const QString value = QString::fromUtf8(line.mid(eq + 1).trimmed());
        if (key == "Name")
            name = value;
        else if (key == "Icon")
            icon = value;
        else if (key == "StartupWMClass")
            wmClass = value;
        else if (key == "Exec")
            exec = value;
        else if (key == "Type")
            type = value;
    }
    if (name.isEmpty() || (!type.isEmpty() && type != QLatin1String("Application")))
        return;
    const int at = int(m_apps.size());
    m_apps.append({id, name.left(80), icon});
    m_byId.insert(stemKey(id), at);
    if (!wmClass.isEmpty() && !m_byClass.contains(appKey(wmClass)))
        m_byClass.insert(appKey(wmClass), at);
    const QString prog = execProgram(exec);
    if (!prog.isEmpty() && !m_byExec.contains(prog))
        m_byExec.insert(prog, at);
    const QString tail = appKey(id.section(u'.', -1));
    if (!m_byTail.contains(tail))
        m_byTail.insert(tail, at);
}

void DesktopIndex::load(const QStringList &dataDirs)
{
    for (const QString &d : dataDirs) {
        QDir dir(d + QLatin1String("/applications"));
        const QStringList files = dir.entryList({QStringLiteral("*.desktop")}, QDir::Files);
        for (const QString &f : files) {
            QFile file(dir.filePath(f));
            if (file.open(QIODevice::ReadOnly))
                add(f.chopped(8), file.read(65536));
        }
    }
}

const DesktopApp *DesktopIndex::find(const QString &key) const
{
    // The key as written first (Telegram's org.telegram.desktop is an id, not a file name),
    // then without a ".desktop".
    for (const QString &k : {stemKey(key), appKey(key)}) {
        if (k.isEmpty())
            return nullptr;
        for (const auto *map : {&m_byId, &m_byClass, &m_byExec, &m_byTail}) {
            const auto it = map->constFind(k);
            if (it != map->constEnd())
                return &m_apps.at(*it);
        }
    }
    return nullptr;
}

QStringList DesktopIndex::defaultDirs()
{
    QStringList dirs;
    const QString home = qEnvironmentVariable("XDG_DATA_HOME");
    dirs << (QDir::isAbsolutePath(home) ? home : QDir::homePath() + QLatin1String("/.local/share"));
    QString sys = qEnvironmentVariable("XDG_DATA_DIRS");
    if (sys.isEmpty())
        sys = QStringLiteral("/usr/local/share:/usr/share");
    dirs << sys.split(u':', Qt::SkipEmptyParts);
    dirs << QDir::homePath() + QLatin1String("/.local/share/flatpak/exports/share")
         << QStringLiteral("/var/lib/flatpak/exports/share");
    dirs.removeDuplicates();
    return dirs;
}

QList<Window> parseClients(const QByteArray &json)
{
    QList<Window> out;
    const QJsonArray arr = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        const int pid = o.value(QLatin1String("pid")).toInt();
        if (pid <= 0)
            continue;
        QString cls = o.value(QLatin1String("class")).toString();
        if (cls.isEmpty())
            cls = o.value(QLatin1String("initialClass")).toString();
        out.append({pid, cls, o.value(QLatin1String("title")).toString().left(200)});
    }
    return out;
}

namespace {

struct Builder {
    const QList<Process> &procs;
    const DesktopIndex &index;
    QHash<int, int> at;                 // pid -> index in procs
    QHash<int, const Window *> window;  // pid -> its first window
    QMap<QString, Group> groups;        // key -> group, kept in key order until sorted

    QString windowAncestor(int pid) const
    {
        for (int steps = 0; pid > 1 && steps < 32; ++steps) {
            if (window.contains(pid))
                return windowKey(pid);
            const auto it = at.constFind(pid);
            if (it == at.constEnd())
                return {};
            pid = procs.at(*it).ppid;
        }
        return {};
    }
    QString windowKey(int pid) const
    {
        const Process &p = procs.at(at.value(pid));
        if (!p.app.isEmpty())
            return p.app;
        const DesktopApp *d = index.find(window.value(pid)->cls);
        return d ? stemKey(d->id) : stemKey(window.value(pid)->cls);
    }
};

} // namespace

QList<Group> groupProcesses(const QList<Process> &procs, const QList<Window> &windows, qint64 me,
                            const DesktopIndex &index)
{
    Builder b{procs, index, {}, {}, {}};
    for (int i = 0; i < procs.size(); ++i)
        b.at.insert(procs.at(i).pid, i);
    for (const Window &w : windows)
        if (!b.window.contains(w.pid) && b.at.contains(w.pid))
            b.window.insert(w.pid, &w);

    for (const Process &p : procs) {
        QString key;
        Kind kind = Kind::Background;
        QString app;
        if (p.uid != me) {
            kind = Kind::System;
        } else {
            app = !p.app.isEmpty() ? p.app : b.windowAncestor(p.pid);
            if (!app.isEmpty())
                kind = Kind::App;
        }
        if (kind == Kind::App)
            key = QLatin1String("app:") + app;
        else if (p.unit.endsWith(QLatin1String(".service")))
            key = QLatin1String("unit:") + p.unit;
        else
            key = QLatin1String("pid:") + QString::number(p.pid);
        Group &g = b.groups[key];
        if (g.key.isEmpty()) {
            g.key = key;
            g.kind = kind;
            const DesktopApp *d = kind == Kind::App ? index.find(app) : nullptr;
            g.name = d ? d->name
                       : key.startsWith(QLatin1String("unit:")) ? p.unit.chopped(8) : p.name;
            g.icon = d && !d->icon.isEmpty() ? d->icon : (kind == Kind::App ? app : QString());
        }
        g.pids.append(p.pid);
        if (const Window *w = b.window.value(p.pid)) {
            for (const Window &each : windows)
                if (each.pid == w->pid && !each.title.isEmpty() && !g.titles.contains(each.title))
                    g.titles.append(each.title);
            if (kind == Kind::App && !index.find(app) && g.name == p.name && !w->cls.isEmpty())
                g.name = w->cls;
        }
    }
    QList<Group> out = b.groups.values();
    std::stable_sort(out.begin(), out.end(), [](const Group &a, const Group &c) {
        return int(a.kind) != int(c.kind) ? int(a.kind) < int(c.kind)
                                          : a.name.compare(c.name, Qt::CaseInsensitive) < 0;
    });
    return out;
}

} // namespace uqtasks
