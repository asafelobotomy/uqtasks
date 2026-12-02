#include "scdr.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QJsonDocument>

namespace uqtasks {

static const char *kService = "org.scdr.Daemon1";
static const char *kPath = "/org/scdr/Daemon1";
static const char *kInterface = "org.scdr.Daemon1";
static constexpr int kPollMs = 3000;
// Writes can wait for the person's password.
static constexpr int kWriteMs = 120000;

static QDBusMessage call(const char *method, const QVariantList &args = {})
{
    QDBusMessage m = QDBusMessage::createMethodCall(QLatin1String(kService), QLatin1String(kPath),
                                                    QLatin1String(kInterface), QLatin1String(method));
    m.setArguments(args);
    m.setInteractiveAuthorizationAllowed(true);
    return m;
}

template <typename F>
static void whenDone(QObject *ctx, const QDBusMessage &msg, int timeoutMs, F done)
{
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg, timeoutMs), ctx);
    QObject::connect(w, &QDBusPendingCallWatcher::finished, ctx, [w, done] {
        QDBusPendingReply<QString> reply = *w;
        w->deleteLater();
        done(reply);
    });
}

Scdr::Scdr(QObject *parent) : QObject(parent)
{
    m_timer.setInterval(kPollMs);
    connect(&m_timer, &QTimer::timeout, this, &Scdr::poll);
}

static bool refused(const QDBusError &e)
{
    const QString name = e.name();
    return name.endsWith(QLatin1String("AccessDenied")) || name.endsWith(QLatin1String("AuthFailed"))
        || name.endsWith(QLatin1String("NotAuthorized"));
}

void Scdr::setRunning(bool on)
{
    if (on && !m_watching) {
        // State changes are signalled; no need to poll for them.
        m_watching = QDBusConnection::systemBus().connect(
            QLatin1String(kService), QLatin1String(kPath), QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("PropertiesChanged"), this, SLOT(propertiesChanged(QString, QVariantMap, QStringList)));
    }
    if (on && !m_timer.isActive()) {
        readState();
        m_timer.start();
        m_settingsAge = 0;
        poll();
    } else if (!on) {
        m_timer.stop();
    }
}

void Scdr::poll()
{
    if (!QDBusConnection::systemBus().isConnected())
        return;
    whenDone(this, call("Processes"), 5000, [this](const QDBusPendingReply<QString> &r) {
        const bool was = m_available;
        m_available = !r.isError();
        m_priorities = r.isError() ? QHash<int, Priority>() : parseProcesses(r.value().toUtf8());
        emit prioritiesChanged();
        if (was != m_available) {
            emit changed();
            readState();
        }
    });
    // The profiles and rules change rarely: read them every tenth poll, and after a change.
    if (m_settingsAge-- <= 0) {
        m_settingsAge = 10;
        readSettings();
    }
}

void Scdr::readState()
{
    QDBusMessage m = QDBusMessage::createMethodCall(QLatin1String(kService), QLatin1String(kPath),
                                                    QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("Get"));
    m.setArguments({QLatin1String(kInterface), QStringLiteral("State")});
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(m, 5000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, w] {
        QDBusPendingReply<QDBusVariant> r = *w;
        w->deleteLater();
        m_state = r.isError() ? QVariantMap()
                              : QJsonDocument::fromJson(r.value().variant().toString().toUtf8()).toVariant().toMap();
        emit stateChanged();
    });
}

void Scdr::propertiesChanged(const QString &iface, const QVariantMap &changed, const QStringList &invalid)
{
    if (iface != QLatin1String(kInterface))
        return;
    if (changed.contains(QStringLiteral("State"))) {
        m_state = QJsonDocument::fromJson(changed.value(QStringLiteral("State")).toString().toUtf8()).toVariant().toMap();
        emit stateChanged();
    } else if (invalid.contains(QStringLiteral("State"))) {
        readState();
    }
}

void Scdr::explain(int pid)
{
    whenDone(this, call("Explain", {quint32(pid)}), 5000, [this, pid](const QDBusPendingReply<QString> &r) {
        emit explained(pid, r.isError() ? QVariantMap{{"error", r.error().message().left(300)}}
                                        : QJsonDocument::fromJson(r.value().toUtf8()).toVariant().toMap());
    });
}

void Scdr::setPaused(bool paused)
{
    auto *w = new QDBusPendingCallWatcher(
        QDBusConnection::systemBus().asyncCall(call(paused ? "Pause" : "Resume"), kWriteMs), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, w] {
        QDBusPendingReply<> r = *w;
        w->deleteLater();
        if (r.isError())
            emit pauseFailed(refused(r.error()) ? QStringLiteral("cancelled") : r.error().message().left(300));
        readState();
    });
}

void Scdr::readSettings()
{
    whenDone(this, call("Settings"), 10000, [this](const QDBusPendingReply<QString> &r) {
        if (r.isError())
            return;
        const QJsonObject s = QJsonDocument::fromJson(r.value().toUtf8()).object();
        m_layer = s.value(QLatin1String("layer")).toObject();
        m_profiles = profileNames(s);
        emit changed();
    });
}

QVariantMap Scdr::priorityOf(int pid, const QString &program) const
{
    const Priority p = m_priorities.value(pid);
    return {{"profile", p.profile},
            {"role", p.role},
            {"why", describe(p)},
            {"rule", layerProfile(m_layer, program)},
            {"canSet", validRuleName(program)}};
}

void Scdr::finish(const QString &program, const QString &error)
{
    m_busy = false;
    emit busyChanged();
    emit priorityDone(program, error);
    m_settingsAge = 0;
    poll();
}

void Scdr::setPriority(const QString &program, const QString &profile)
{
    if (m_busy)
        return;
    if (!validRuleName(program))
        return emit priorityDone(program, QStringLiteral("\"%1\" can't be a rule name").arg(program));
    m_busy = true;
    emit busyChanged();
    // scdr 0.6 edits the one rule itself; older scdr only takes a whole new settings layer.
    whenDone(this, call("SetAppProfile", {program, profile}), kWriteMs, [this, program, profile](const QDBusPendingReply<QString> &w) {
        if (!w.isError())
            return finish(program, QString());
        if (w.error().type() == QDBusError::UnknownMethod)
            return setPriorityOld(program, profile);
        if (refused(w.error()))
            return finish(program, QStringLiteral("cancelled"));
        qWarning("[UQTASKS-002] scdr refused the priority for %s: %s", qPrintable(program),
                 qPrintable(w.error().message()));
        finish(program, w.error().message().left(300));
    });
}

void Scdr::setPriorityOld(const QString &program, const QString &profile)
{
    // Read the settings again first, so a change made elsewhere since is kept.
    whenDone(this, call("Settings"), 10000, [this, program, profile](const QDBusPendingReply<QString> &r) {
        if (r.isError())
            return finish(program, QStringLiteral("scdr isn't answering: %1").arg(r.error().message()));
        const QJsonObject s = QJsonDocument::fromJson(r.value().toUtf8()).object();
        QString error;
        const QJsonObject layer = withAppProfile(s.value(QLatin1String("layer")).toObject(), program,
                                                 profile, profileNames(s), &error);
        if (!error.isEmpty())
            return finish(program, error);
        const QString doc = QString::fromUtf8(QJsonDocument(layer).toJson(QJsonDocument::Compact));
        whenDone(this, call("SetSettings", {doc}), kWriteMs, [this, program](const QDBusPendingReply<QString> &w) {
            if (!w.isError())
                return finish(program, QString());
            if (refused(w.error()))
                return finish(program, QStringLiteral("cancelled"));
            qWarning("[UQTASKS-002] scdr refused the priority for %s: %s", qPrintable(program),
                     qPrintable(w.error().message()));
            finish(program, w.error().message().left(300));
        });
    });
}

} // namespace uqtasks
