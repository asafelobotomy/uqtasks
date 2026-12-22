#include "app.h"
#include "endtask.h"

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QProcess>

namespace uqtasks {

static App *s_instance = nullptr;

App::App(QObject *parent) : QObject(parent), m_scdr(this), m_tasks(&m_scdr, this)
{
    s_instance = this;
    loadSettings();
    m_tasks.setAppsView(m_config.text(QStringLiteral("view")) != QLatin1String("processes"));
    m_tasks.setSort(m_config.text(QStringLiteral("sort")));
    m_configWatch.addPath(QFileInfo(m_config.path()).absolutePath());
    if (QFileInfo::exists(m_config.path()))
        m_configWatch.addPath(m_config.path());
    connect(&m_configWatch, &QFileSystemWatcher::fileChanged, this, &App::loadSettings);
    // A save that replaces the file drops it from the watch: watch it again.
    connect(&m_configWatch, &QFileSystemWatcher::directoryChanged, this, [this] {
        if (QFileInfo::exists(m_config.path()) && !m_configWatch.files().contains(m_config.path()))
            m_configWatch.addPath(m_config.path());
        loadSettings();
    });
    connect(&m_worker, &Worker::sampled, this, [this](const Snapshot &snap) {
        m_meters.update(snap);
        m_performance.update(snap);
        m_tasks.setSnapshot(snap);
    });
}

App::~App()
{
    if (s_instance == this)
        s_instance = nullptr;
}

App *App::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

QVariantMap App::defaults() const
{
    QVariantMap d;
    for (const Key &k : keys())
        d.insert(k.name, k.fallback);
    return d;
}

void App::loadSettings()
{
    m_config.load();
    QVariantMap s;
    for (const Key &k : keys())
        s.insert(k.name, m_config.value(k.name));
    if (s != m_settings) {
        m_settings = s;
        applySettings();
        emit settingsChanged();
    }
}

void App::applySettings()
{
    m_worker.configure(m_config.text(QStringLiteral("interval")).toInt() * 1000,
                       m_config.text(QStringLiteral("cpu_scale")) == QLatin1String("core"),
                       m_config.boolean(QStringLiteral("gpu_per_process")));
    m_tasks.setShowSystem(m_config.boolean(QStringLiteral("show_system")));
}

void App::setActive(bool on)
{
    if (m_active == on)
        return;
    m_active = on;
    m_worker.setRunning(on);
    m_scdr.setRunning(on);
    emit activeChanged();
}

QString App::setSetting(const QString &key, const QString &value)
{
    const QString err = m_config.set(key, value);
    if (err.isEmpty())
        loadSettings();
    return err;
}

void App::endTask(const QVariantList &pids, bool force, const QString &name)
{
    QList<int> others;
    int sent = 0, gone = 0;
    for (const QVariant &v : pids) {
        const int pid = v.toInt();
        switch (signalProcess(pid, force)) {
        case Sent::Ok: ++sent; break;
        case Sent::Gone: ++gone; break;
        case Sent::NotAllowed: others.append(pid); break;
        case Sent::Refused: break;
        }
    }
    const QString verb = force ? QStringLiteral("Forced %1 to end") : QStringLiteral("Asked %1 to end");
    if (others.isEmpty()) {
        m_worker.refresh();
        if (sent == 0 && gone > 0)
            emit ended(true, QStringLiteral("%1 had already ended").arg(name));
        else
            emit ended(sent > 0, sent > 0 ? verb.arg(name) : QStringLiteral("%1 can't be ended from here").arg(name));
        return;
    }
    // Another user's or the system's: an administrator's password, once for all of them.
    auto *p = new QProcess(this);
    p->setProgram(QStringLiteral("pkexec"));
    p->setArguments(pkexecArgs(others, force));
    p->setStandardInputFile(QProcess::nullDevice());
    connect(p, &QProcess::finished, this, [this, p, verb, name](int code, QProcess::ExitStatus) {
        p->deleteLater();
        m_worker.refresh();
        // pkexec: 126 the password prompt was dismissed, 127 not authorised.
        if (code == 0)
            emit ended(true, verb.arg(name));
        else if (code == 126 || code == 127)
            emit ended(false, QStringLiteral("%1 is still running: it needs an administrator's password").arg(name));
        else {
            qWarning("[UQTASKS-001] couldn't end %s: pkexec kill exited with %d", qPrintable(name), code);
            emit ended(false, QStringLiteral("Couldn't end %1").arg(name));
        }
    });
    connect(p, &QProcess::errorOccurred, this, [this, p, name](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;
        p->deleteLater();
        qWarning("[UQTASKS-001] couldn't end %s: pkexec isn't installed", qPrintable(name));
        emit ended(false, QStringLiteral("Couldn't end %1: polkit's pkexec isn't installed").arg(name));
    });
    p->start();
}

void App::copyText(const QString &text)
{
    if (QClipboard *c = QGuiApplication::clipboard())
        c->setText(text);
}

} // namespace uqtasks
