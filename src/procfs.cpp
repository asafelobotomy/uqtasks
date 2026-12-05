#include "procfs.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

namespace uqtasks {

std::optional<Stat> parseStat(const QByteArray &text)
{
    const int open = text.indexOf('(');
    const int close = text.lastIndexOf(')');
    if (open < 0 || close < open)
        return std::nullopt;
    const QList<QByteArray> f = text.mid(close + 1).simplified().split(' ');
    // After the name: state(0) ppid(1) pgrp(2) session(3) tty(4) tpgid(5) flags(6) minflt(7)
    // cminflt(8) majflt(9) cmajflt(10) utime(11) stime(12) cutime(13) cstime(14) priority(15)
    // nice(16) num_threads(17) itrealvalue(18) starttime(19).
    if (f.size() < 20 || f.at(0).isEmpty())
        return std::nullopt;
    bool ok1 = false, ok2 = false, ok3 = false;
    Stat s;
    s.comm = QString::fromUtf8(text.mid(open + 1, close - open - 1));
    s.state = f.at(0).at(0);
    s.ppid = f.at(1).toInt(&ok1);
    s.ticks = f.at(11).toULongLong(&ok2) + f.at(12).toULongLong(&ok3);
    if (!ok1 || !ok2 || !ok3)
        return std::nullopt;
    s.nice = f.at(16).toInt();
    s.threads = qMax(1, f.at(17).toInt());
    s.start = f.at(19).toULongLong();
    return s;
}

quint64 parseRss(const QByteArray &statm, quint64 pageSize)
{
    const QList<QByteArray> f = statm.simplified().split(' ');
    return f.size() > 1 ? f.at(1).toULongLong() * pageSize : 0;
}

qint64 parseUid(const QByteArray &status)
{
    for (const QByteArray &line : status.split('\n')) {
        if (!line.startsWith("Uid:"))
            continue;
        const QList<QByteArray> f = line.mid(4).simplified().split(' ');
        bool ok = false;
        const qint64 uid = f.value(0).toLongLong(&ok);
        return ok ? uid : -1;
    }
    return -1;
}

QStringList parseCmdline(const QByteArray &text)
{
    QStringList out;
    for (const QByteArray &a : text.split('\0'))
        if (!a.isEmpty())
            out.append(QString::fromUtf8(a));
    return out;
}

QString parseUnit(const QByteArray &cgroup)
{
    for (const QByteArray &line : cgroup.split('\n')) {
        if (!line.startsWith("0::"))
            continue;
        const QList<QByteArray> parts = line.mid(3).split('/');
        for (auto it = parts.crbegin(); it != parts.crend(); ++it)
            if (it->endsWith(".scope") || it->endsWith(".service"))
                return QString::fromUtf8(*it);
        return {};
    }
    return {};
}

static QString unescapeUnit(QString s)
{
    static const QRegularExpression hex(QStringLiteral("\\\\x([0-9a-fA-F]{2})"));
    QRegularExpressionMatch m;
    while ((m = hex.match(s)).hasMatch())
        s.replace(m.capturedStart(), m.capturedLength(), QChar(m.captured(1).toInt(nullptr, 16)));
    return s;
}

QString appFromUnit(const QString &unit)
{
    if (!unit.startsWith(QLatin1String("app-")))
        return {};
    QString body = unit.mid(4);
    if (body.endsWith(QLatin1String(".service"))) {
        body.chop(8);
        const int at = body.indexOf(u'@');
        if (at >= 0)
            body.truncate(at);
    } else if (body.endsWith(QLatin1String(".scope"))) {
        body.chop(6);
        const int dash = body.lastIndexOf(u'-');
        if (dash <= 0)
            return {};
        body.truncate(dash); // the random part
    } else {
        return {};
    }
    // `<launcher>-<id>`: launchers have no dash or dot in their name; ids escape their dashes.
    const int dash = body.indexOf(u'-');
    if (dash > 0 && !body.left(dash).contains(u'.'))
        body = body.mid(dash + 1);
    // A unit names the desktop id without ".desktop" (Telegram's is org.telegram.desktop).
    return body.isEmpty() ? QString() : stemKey(unescapeUnit(body));
}

QString appKey(const QString &id)
{
    QString s = unescapeUnit(id);
    if (s.endsWith(QLatin1String(".desktop")))
        s.chop(8);
    return stemKey(s);
}

QString stemKey(const QString &stem)
{
    QString s = unescapeUnit(stem);
    for (QChar &c : s)
        if (!(c.isLetterOrNumber() && c.unicode() < 128) && c != u'-' && c != u'_')
            c = u'_';
    return s.toLower();
}

QString programName(const QString &exeTarget, const QStringList &cmdline, const QString &comm)
{
    QString exe = exeTarget;
    if (exe.endsWith(QLatin1String(" (deleted)")))
        exe.chop(10);
    if (!exe.isEmpty())
        return QFileInfo(exe).fileName();
    if (!cmdline.isEmpty()) {
        const QString a0 = QFileInfo(cmdline.first().section(u' ', 0, 0)).fileName();
        if (!a0.isEmpty())
            return a0;
    }
    return comm;
}

static QByteArray slurp(const QString &path, qint64 max = 65536)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.read(max);
}

std::optional<Process> readProcess(const QString &procRoot, int pid, quint64 pageSize,
                                   bool kernelThreads)
{
    const QString dir = procRoot + u'/' + QString::number(pid);
    const auto st = parseStat(slurp(dir + QLatin1String("/stat"), 4096));
    if (!st)
        return std::nullopt;
    Process p;
    p.pid = pid;
    p.ppid = st->ppid;
    p.comm = st->comm;
    p.state = st->state;
    p.nice = st->nice;
    p.threads = st->threads;
    p.ticks = st->ticks;
    p.start = st->start;
    p.cmdline = parseCmdline(slurp(dir + QLatin1String("/cmdline"), 8192));
    p.rss = parseRss(slurp(dir + QLatin1String("/statm"), 512), pageSize);
    if (!kernelThreads && p.cmdline.isEmpty() && p.rss == 0)
        return std::nullopt;
    p.uid = parseUid(slurp(dir + QLatin1String("/status"), 4096));
    p.unit = parseUnit(slurp(dir + QLatin1String("/cgroup"), 4096));
    p.app = appFromUnit(p.unit);
    p.name = programName(QFile::symLinkTarget(dir + QLatin1String("/exe")), p.cmdline, p.comm);
    return p;
}

QList<int> listPids(const QString &procRoot)
{
    QList<int> out;
    const QStringList names = QDir(procRoot).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &n : names) {
        bool ok = false;
        const int pid = n.toInt(&ok);
        if (ok && pid > 0)
            out.append(pid);
    }
    return out;
}

} // namespace uqtasks
