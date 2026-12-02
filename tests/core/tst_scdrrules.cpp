// scdr's answers and the settings-layer edit that gives a program a profile.
#include "scdrrules.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QTest>

using namespace uqtasks;

static QJsonObject obj(const char *json) { return QJsonDocument::fromJson(json).object(); }

class TestScdrRules : public QObject {
    Q_OBJECT
private slots:
    void processes()
    {
        const auto p = parseProcesses("[{\"pid\": 10, \"name\": \"firefox\", \"profile\": \"foreground\", \"role\": \"foreground\","
                                           "\"why\": \"foreground: in the focused window app\", \"app\": \"firefox\"},"
                                          "{\"pid\": 11, \"profile\": \"build\", \"role\": null, \"why\": \"/etc/scdr/rules.d/x.toml #3: name=make\"},"
                                          "{\"pid\": 0, \"profile\": \"x\"}, {\"pid\": 12, \"profile\": \"\"}]");
        QCOMPARE(p.size(), 2);
        QCOMPARE(p.value(10).role, QStringLiteral("foreground"));
        QCOMPARE(describe(p.value(10)), QStringLiteral("Boosted: the app you're using"));
        QCOMPARE(describe(p.value(11)), QStringLiteral("Rule in x.toml"));
        QCOMPARE(describe({"build", {}, "/var/lib/scdr/settings.toml \x23" "0: name=code", {}}), QStringLiteral("Your rule"));
        QCOMPARE(describe({}), QStringLiteral("scdr leaves it as it started"));
        QVERIFY(parseProcesses("nope").isEmpty());
    }
    void profiles()
    {
        const QJsonObject s = obj("{\"base\": {\"profile\": {\"audio\": {}, \"build\": {}}}, \"layer\": {\"profile\": {\"mine\": {}, \"build\": {}}}}");
        QCOMPARE(profileNames(s), QStringList({"audio", "build", "mine"}));
        QVERIFY(profileNames({}).isEmpty());
    }
    void names()
    {
        QVERIFY(validRuleName("firefox"));
        QVERIFY(validRuleName("Web Content"));
        QVERIFY(validRuleName("python3.12"));
        QVERIFY(!validRuleName("fire*"));
        QVERIFY(!validRuleName("-rf"));
        QVERIFY(!validRuleName(""));
        QVERIFY(!validRuleName(QString(65, u'a')));
    }
    void editLayer()
    {
        const QStringList known = {"build", "indexer", "game"};
        const QJsonObject layer = obj("{\"pressure\": {\"high\": 40}, \"rule\": ["
            "{\"profile\": \"build\", \"name\": \"make\"},"
            "{\"profile\": \"indexer\", \"name\": [\"baloo\"], \"uid\": 1000},"
            "{\"profile\": \"game\", \"name\": [\"steam\"]}]}");
        QCOMPARE(layerProfile(layer, "steam"), QStringLiteral("game"));
        QCOMPARE(layerProfile(layer, "baloo"), QString());   // has more conditions: not ours
        QString err;
        QJsonObject next = withAppProfile(layer, "steam", "build", known, &err);
        QVERIFY(err.isEmpty());
        QCOMPARE(layerProfile(next, "steam"), QStringLiteral("build"));
        QCOMPARE(next.value("rule").toArray().size(), 3);
        QCOMPARE(next.value("pressure").toObject().value("high").toInt(), 40);

        next = withAppProfile(next, "steam", "", known, &err);
        QCOMPARE(next.value("rule").toArray().size(), 2);
        QCOMPARE(layerProfile(next, "steam"), QString());
        next = withAppProfile(obj("{\"rule\": [{\"profile\": \"build\", \"name\": \"make\"}]}"), "make", "", known, &err);
        QVERIFY(!next.contains("rule"));

        withAppProfile(layer, "fire*", "build", known, &err);
        QVERIFY(err.contains("can't be a rule name"));
        err.clear();
        withAppProfile(layer, "steam", "turbo", known, &err);
        QVERIFY(err.contains("no profile"));
        err.clear();
        const QJsonObject odd = obj("{\"rule\": {\"profile\": \"x\"}}");
        QCOMPARE(withAppProfile(odd, "steam", "build", known, &err), odd);
        QVERIFY(!err.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestScdrRules)
#include "tst_scdrrules.moc"
