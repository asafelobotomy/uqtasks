// Settings: defaults, checked values, the file, and what `config show --json` says.
#include "cli.h"
#include "config.h"

#include <QJsonArray>
#include <QTemporaryDir>
#include <QTest>

using namespace uqtasks;

class TestConfig : public QObject {
    Q_OBJECT
private slots:
    void defaultsAndChanges()
    {
        QTemporaryDir dir;
        Config c(dir.path() + "/c/config.json");
        QCOMPARE(c.text("interval"), QStringLiteral("2"));
        QCOMPARE(c.boolean("show_system"), false);
        QCOMPARE(c.boolean("confirm_end"), true);
        QCOMPARE(c.set("interval", "5"), QString());
        QCOMPARE(c.set("show_system", "on"), QString());
        QVERIFY(!c.set("interval", "3").isEmpty());
        QVERIFY(!c.set("cpu_scale", "irix").isEmpty());
        QVERIFY(!c.set("nope", "1").isEmpty());
        Config again(dir.path() + "/c/config.json");
        QCOMPARE(again.text("interval"), QStringLiteral("5"));
        QCOMPARE(again.boolean("show_system"), true);
        QCOMPARE(again.reset("interval"), QString());
        QCOMPARE(Config(dir.path() + "/c/config.json").text("interval"), QStringLiteral("2"));
        const QJsonObject d = again.describe();
        QCOMPARE(d.value("settings").toArray().size(), int(keys().size()));
    }
    void cli()
    {
        QTemporaryDir dir;
        qputenv("UQTASKS_CONFIG", (dir.path() + "/config.json").toUtf8());
        QString o, e;
        QTextStream out(&o), err(&e);
        QVERIFY(isCliCommand({"config", "show"}));
        QVERIFY(isCliCommand({"--json", "list"}));
        QVERIFY(!isCliCommand({"--new-window"}));
        QVERIFY(!isCliCommand({}));
        QCOMPARE(runCli({"config", "set", "view", "processes"}, out, err), 0);
        QCOMPARE(runCli({"config", "set", "view", "tree"}, out, err), 2);
        QCOMPARE(runCli({"config", "show", "--json"}, out, err), 0);
        out.flush();
        QVERIFY(o.contains("\"value\":\"processes\""));
        QCOMPARE(runCli({"list", "--json"}, out, err), 0);
        out.flush();
        QVERIFY(o.contains("\"groups\":["));
        QCOMPARE(runCli({"--version"}, out, err), 0);
        QCOMPARE(runCli({"bogus"}, out, err), 2);
    }
};

QTEST_GUILESS_MAIN(TestConfig)
#include "tst_config.moc"
