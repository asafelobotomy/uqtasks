#include "cli.h"
#include "config.h"
#include "sampler.h"
#include "windows.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>

namespace uqtasks {

static const char *kUsage =
    "uqtasks " UQTASKS_VERSION " - uQ's task manager\n"
    "\n"
    "Usage:\n"
    "  uqtasks                         open the window (or bring the open one forward)\n"
    "  uqtasks show PID|scheduler      open the window at a process, or at scdr's scheduler\n"
    "  uqtasks list [--all] [--json]   the apps and processes running now, busiest first\n"
    "  uqtasks config show [--json]    every setting with its value and default\n"
    "  uqtasks config set KEY VALUE    change one setting\n"
    "  uqtasks config reset KEY        back to the default\n"
    "  uqtasks --version | --help\n";

bool isCliCommand(const QStringList &argsIn)
{
    QStringList args = argsIn;
    args.removeAll(QStringLiteral("--json"));
    if (args.isEmpty())
        return false;
    static const QStringList cmds = {"config", "list", "--version", "-V", "--help", "-h"};
    return cmds.contains(args.first());
}

static void json(QTextStream &out, const QJsonObject &o)
{
    out << QJsonDocument(o).toJson(QJsonDocument::Compact) << '\n';
}

static int fail(QTextStream &err, const QString &msg, int code = 1)
{
    err << "uqtasks: " << msg << '\n';
    return code;
}

static int config(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err)
{
    Config cfg;
    const QString sub = args.value(1);
    if (sub == "show" && args.size() == 2) {
        if (asJson) {
            json(out, cfg.describe());
        } else {
            for (const Key &k : keys())
                out << k.name << " = " << cfg.value(k.name).toString() << '\n';
        }
        return 0;
    }
    if (sub == "set" && args.size() == 4) {
        const QString e = cfg.set(args.at(2), args.at(3));
        if (!e.isEmpty())
            return fail(err, e, 2);
        out << args.at(2) << " = " << cfg.value(args.at(2)).toString() << '\n';
        return 0;
    }
    if (sub == "reset" && args.size() == 3) {
        const QString e = cfg.reset(args.at(2));
        if (!e.isEmpty())
            return fail(err, e, 2);
        out << args.at(2) << " = " << cfg.value(args.at(2)).toString() << " (default)\n";
        return 0;
    }
    return fail(err, "usage: uqtasks config show|set KEY VALUE|reset KEY", 2);
}

static const char *kindName(Kind k)
{
    return k == Kind::App ? "app" : k == Kind::Background ? "background" : "system";
}

static int list(const QStringList &args, bool asJson, QTextStream &out, QTextStream &err)
{
    const bool all = args.contains(QStringLiteral("--all"));
    if (args.size() > (all ? 2 : 1))
        return fail(err, "usage: uqtasks list [--all] [--json]", 2);
    Sampler sampler;
    sampler.perCore = Config().text("cpu_scale") == QLatin1String("core");
    const QList<Window> windows = readWindows();
    sampler.sample(windows);
    QThread::msleep(500);
    const Snapshot snap = sampler.sample(windows);
    QHash<int, const Row *> byPid;
    for (const Row &r : snap.rows)
        byPid.insert(r.proc.pid, &r);

    struct Line { const Group *g; double cpu; quint64 mem; double gpu; };
    QList<Line> lines;
    for (const Group &g : snap.groups) {
        if (!all && g.kind == Kind::System)
            continue;
        Line l{&g, 0, 0, 0};
        for (int pid : g.pids)
            if (const Row *r = byPid.value(pid)) {
                l.cpu += r->cpu;
                l.mem += r->proc.rss;
                l.gpu += r->gpu;
            }
        lines.append(l);
    }
    std::stable_sort(lines.begin(), lines.end(), [](const Line &a, const Line &b) { return a.cpu > b.cpu; });
    if (asJson) {
        QJsonArray groups;
        for (const Line &l : lines) {
            QJsonArray pids;
            for (int p : l.g->pids)
                pids.append(p);
            groups.append(QJsonObject{{"key", l.g->key}, {"kind", kindName(l.g->kind)}, {"name", l.g->name},
                                      {"icon", l.g->icon}, {"cpu", l.cpu}, {"memory", double(l.mem)},
                                      {"gpu", l.gpu}, {"pids", pids},
                                      {"windows", QJsonArray::fromStringList(l.g->titles)}});
        }
        json(out, {{"cpu", snap.cpu}, {"memory_total", double(snap.memory ? snap.memory->total : 0)},
                   {"memory_available", double(snap.memory ? snap.memory->available : 0)},
                   {"groups", groups}});
        return 0;
    }
    out << QStringLiteral("%1  %2  %3  %4\n").arg("CPU%", 6).arg("MEMORY", 10).arg("KIND", -10).arg("NAME");
    for (const Line &l : lines)
        out << QStringLiteral("%1  %2  %3  %4 (%5)\n")
                   .arg(l.cpu, 6, 'f', 1)
                   .arg(QString::number(double(l.mem) / 1048576.0, 'f', 0) + " MiB", 10)
                   .arg(QString::fromLatin1(kindName(l.g->kind)), -10)
                   .arg(l.g->name)
                   .arg(l.g->pids.size());
    return 0;
}

int runCli(const QStringList &argsIn, QTextStream &out, QTextStream &err)
{
    QStringList args = argsIn;
    const bool asJson = args.removeAll("--json") > 0;
    const QString cmd = args.value(0);
    if (cmd == "--version" || cmd == "-V") {
        out << "uqtasks " << UQTASKS_VERSION << '\n';
        return 0;
    }
    if (cmd == "--help" || cmd == "-h") {
        out << kUsage;
        return 0;
    }
    if (cmd == "config")
        return config(args, asJson, out, err);
    if (cmd == "list")
        return list(args, asJson, out, err);
    return fail(err, "unknown command; see uqtasks --help", 2);
}

} // namespace uqtasks
