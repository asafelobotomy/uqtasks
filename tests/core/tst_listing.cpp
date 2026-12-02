// The window's rows: sections, groups and their processes, sorting, searching, both views.
#include "listing.h"

#include <QTest>

using namespace uqtasks;

static Row row(int pid, qint64 uid, const QString &name, double cpu, quint64 rss, const QString &cmd = {})
{
    Row r;
    r.proc.pid = pid;
    r.proc.uid = uid;
    r.proc.name = name;
    r.proc.comm = name;
    r.proc.cmdline = cmd.isEmpty() ? QStringList{name} : cmd.split(u' ');
    r.proc.start = 100 + pid;
    r.cpu = cpu;
    r.proc.rss = rss;
    r.user = uid == 0 ? "root" : "me";
    return r;
}

static Snapshot snapshot()
{
    Snapshot s;
    s.me = 1000;
    s.rows = {row(1, 0, "systemd", 0.1, 10), row(10, 1000, "firefox", 5, 500),
              row(11, 1000, "firefox", 20, 300, "firefox -contentproc tab"), row(20, 1000, "kitty", 1, 50),
              row(30, 1000, "pipewire", 0.5, 20)};
    s.groups = {Group{"app:firefox", Kind::App, "Firefox", "firefox", {10, 11}, {"Hello"}},
                Group{"app:kitty", Kind::App, "kitty", "kitty", {20}, {}},
                Group{"unit:pipewire.service", Kind::Background, "pipewire", {}, {30}, {}},
                Group{"pid:1", Kind::System, "systemd", {}, {1}, {}}};
    return s;
}

static QStringList keys(const QList<Item> &items)
{
    QStringList out;
    for (const Item &i : items)
        out.append(i.key);
    return out;
}

class TestListing : public QObject {
    Q_OBJECT
private slots:
    void appsView()
    {
        ListOptions opt;
        QList<Item> items = buildList(snapshot(), opt);
        QCOMPARE(keys(items), QStringList({"section:apps", "app:firefox", "app:kitty", "section:background",
                                           "unit:pipewire.service"}));
        const Item &ff = items.at(1);
        QCOMPARE(ff.cpu, 25.0);
        QCOMPARE(ff.mem, quint64(800));
        QCOMPARE(ff.count, 2);
        QVERIFY(ff.expandable && !ff.expanded);
        QCOMPARE(ff.pid, 10);
        QCOMPARE(ff.detail, QStringLiteral("Hello"));
        QCOMPARE(ff.program, QStringLiteral("firefox"));
        QVERIFY(!items.at(2).expandable);
        QCOMPARE(items.at(0).count, 2);

        opt.expanded.insert("app:firefox");
        opt.showSystem = true;
        items = buildList(snapshot(), opt);
        QCOMPARE(keys(items), QStringList({"section:apps", "app:firefox", "pid:11:111", "pid:10:110", "app:kitty",
                                           "section:background", "unit:pipewire.service", "section:system", "pid:1"}));
        QCOMPARE(items.at(2).depth, 1);
        QVERIFY(!items.last().mine);
    }
    void sorting()
    {
        ListOptions opt;
        opt.sort = "name";
        opt.showSystem = true;
        QList<Item> items = buildList(snapshot(), opt);
        QCOMPARE(items.at(1).name, QStringLiteral("Firefox"));
        opt.sort = "memory";
        opt.apps = false;
        items = buildList(snapshot(), opt);
        QCOMPARE(keys(items).first(), QStringLiteral("pid:10:110"));
        QCOMPARE(items.first().icon, QStringLiteral("firefox"));   // its app's icon
        QCOMPARE(items.size(), 5);
        opt.showSystem = false;
        QCOMPARE(buildList(snapshot(), opt).size(), 4);
    }
    void searching()
    {
        ListOptions opt;
        opt.search = "contentproc";
        QList<Item> items = buildList(snapshot(), opt);
        // The group shows, opened, with only the process that matched.
        QCOMPARE(keys(items), QStringList({"section:apps", "app:firefox", "pid:11:111"}));
        opt.search = "FIRE hello";
        items = buildList(snapshot(), opt);
        QCOMPARE(keys(items), QStringList({"section:apps", "app:firefox", "pid:11:111", "pid:10:110"}));
        opt.search = "30";
        QCOMPARE(keys(buildList(snapshot(), opt)), QStringList({"section:background", "unit:pipewire.service"}));
        opt.search = "nothing at all";
        QVERIFY(buildList(snapshot(), opt).isEmpty());
        QVERIFY(matches({"a", "B"}, {"xAx", "yby"}));
        QVERIFY(!matches({"a", "c"}, {"xAx", "yby"}));
    }
};

QTEST_GUILESS_MAIN(TestListing)
#include "tst_listing.moc"
