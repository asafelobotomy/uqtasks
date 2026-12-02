#include "listing.h"

namespace uqtasks {

bool matches(const QStringList &words, const QStringList &fields)
{
    for (const QString &w : words) {
        bool found = false;
        for (const QString &f : fields)
            if (f.contains(w, Qt::CaseInsensitive)) {
                found = true;
                break;
            }
        if (!found)
            return false;
    }
    return true;
}

static Item procItem(const Row &r, qint64 me, int depth, const QString &icon = {})
{
    Item it;
    it.icon = icon;
    it.type = Item::Proc;
    it.key = QStringLiteral("pid:%1:%2").arg(r.proc.pid).arg(r.proc.start);
    it.name = r.proc.name;
    it.detail = r.proc.cmdline.join(u' ').left(400);
    it.user = r.user;
    it.program = r.proc.name;
    it.cpu = r.cpu;
    it.gpu = r.gpu;
    it.mem = r.proc.rss;
    it.vram = r.vram;
    it.pid = r.proc.pid;
    it.count = 1;
    it.depth = depth;
    it.threads = r.proc.threads;
    it.mine = r.proc.uid == me;
    it.state = r.proc.state;
    it.pids = {r.proc.pid};
    return it;
}

static QStringList procFields(const Row &r)
{
    return {r.proc.name, r.proc.comm, r.proc.cmdline.join(u' '), QString::number(r.proc.pid), r.user};
}

static void sortItems(QList<Item> &items, const QString &sort)
{
    std::stable_sort(items.begin(), items.end(), [&sort](const Item &a, const Item &b) {
        if (sort == QLatin1String("memory") && a.mem != b.mem)
            return a.mem > b.mem;
        if (sort == QLatin1String("gpu") && a.gpu != b.gpu)
            return a.gpu > b.gpu;
        if (sort == QLatin1String("cpu") && a.cpu != b.cpu)
            return a.cpu > b.cpu;
        const int c = a.name.compare(b.name, Qt::CaseInsensitive);
        return c != 0 ? c < 0 : a.pid < b.pid;
    });
}

static QList<Item> processView(const Snapshot &snap, const ListOptions &opt, const QStringList &words)
{
    // Each process shows its app's icon, so the flat list still reads by app.
    QHash<int, QString> icons;
    for (const Group &g : snap.groups)
        for (int pid : g.pids)
            icons.insert(pid, g.icon);
    QList<Item> out;
    for (const Row &r : snap.rows) {
        if (!opt.showSystem && r.proc.uid != snap.me)
            continue;
        if (!words.isEmpty() && !matches(words, procFields(r)))
            continue;
        out.append(procItem(r, snap.me, 0, icons.value(r.proc.pid)));
    }
    sortItems(out, opt.sort);
    return out;
}

QList<Item> buildList(const Snapshot &snap, const ListOptions &opt)
{
    const QStringList words = opt.search.split(u' ', Qt::SkipEmptyParts);
    if (!opt.apps)
        return processView(snap, opt, words);

    QHash<int, const Row *> byPid;
    for (const Row &r : snap.rows)
        byPid.insert(r.proc.pid, &r);

    static const char *const titles[] = {"Apps", "Background processes", "Other users and system"};
    static const char *const keys[] = {"section:apps", "section:background", "section:system"};
    QList<Item> out;
    for (int kind = 0; kind < 3; ++kind) {
        if (kind == int(Kind::System) && !opt.showSystem)
            continue;
        QList<Item> groups;
        QHash<QString, QList<Item>> children;
        for (const Group &g : snap.groups) {
            if (int(g.kind) != kind)
                continue;
            Item it;
            it.type = Item::Group;
            it.key = g.key;
            it.name = g.name;
            it.icon = g.icon;
            it.detail = g.titles.value(0);
            it.pids = g.pids;
            it.mine = true;
            QList<Item> kids;
            bool any = words.isEmpty() || matches(words, QStringList{g.name} + g.titles);
            const bool groupHit = any;
            for (int pid : g.pids) {
                const Row *r = byPid.value(pid);
                if (!r)
                    continue;
                it.cpu += r->cpu;
                it.gpu += r->gpu;
                it.mem += r->proc.rss;
                it.vram += r->vram;
                it.threads += r->proc.threads;
                it.mine = it.mine && r->proc.uid == snap.me;
                if (it.pid == 0) {
                    it.pid = pid;
                    it.user = r->user;
                    it.program = r->proc.name;
                    it.state = r->proc.state;
                    if (it.detail.isEmpty())
                        it.detail = r->proc.cmdline.join(u' ').left(400);
                }
                const bool hit = !words.isEmpty() && matches(words, procFields(*r));
                any = any || hit;
                if (groupHit || hit)
                    kids.append(procItem(*r, snap.me, 1, g.icon));
            }
            if (!any || it.pid == 0)
                continue;
            it.gpu = qMin(it.gpu, 100.0);
            it.count = int(g.pids.size());
            it.expandable = it.count > 1;
            it.expanded = it.expandable && (opt.expanded.contains(g.key) || !words.isEmpty());
            sortItems(kids, opt.sort);
            children.insert(g.key, kids);
            groups.append(it);
        }
        if (groups.isEmpty())
            continue;
        sortItems(groups, opt.sort);
        Item section;
        section.type = Item::Section;
        section.key = QLatin1String(keys[kind]);
        section.name = QLatin1String(titles[kind]);
        section.count = int(groups.size());
        out.append(section);
        for (const Item &g : groups) {
            out.append(g);
            if (g.expanded)
                out.append(children.value(g.key));
        }
    }
    return out;
}

} // namespace uqtasks
