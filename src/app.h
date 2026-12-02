// The glue between the window and the machine: settings, the sampler thread, the list, the
// meters, scdr, and ending tasks. QML sees it as the `App` singleton.
#pragma once

#include "config.h"
#include "meters.h"
#include "scdr.h"
#include "taskmodel.h"
#include "theme.h"
#include "worker.h"

#include <QFileSystemWatcher>
#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

namespace uqtasks {

class App : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(uqtheme::Watcher *theme READ theme CONSTANT)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(uqtasks::TaskModel *tasks READ tasks CONSTANT)
    Q_PROPERTY(uqtasks::Meters *meters READ meters CONSTANT)
    Q_PROPERTY(uqtasks::Scdr *scdr READ scdr CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    explicit App(QObject *parent = nullptr);
    ~App() override;
    static App *create(QQmlEngine *, QJSEngine *);

    uqtheme::Watcher *theme() { return &m_theme; }
    QVariantMap settings() const { return m_settings; }
    TaskModel *tasks() { return &m_tasks; }
    Meters *meters() { return &m_meters; }
    Scdr *scdr() { return &m_scdr; }
    QString version() const { return QStringLiteral(UQTASKS_VERSION); }
    /// The window is shown: look at the machine. Hidden or minimised: stop looking.
    bool active() const { return m_active; }
    void setActive(bool on);

    /// Saves one setting (as `uqtasks config set`); "" when saved, else why not.
    Q_INVOKABLE QString setSetting(const QString &key, const QString &value);
    /// Ends the processes (SIGTERM, or SIGKILL when `force`). Others' processes go through
    /// pkexec. The outcome arrives as `ended`.
    Q_INVOKABLE void endTask(const QVariantList &pids, bool force, const QString &name);
    Q_INVOKABLE void copyText(const QString &text);
    /// Looks again now.
    Q_INVOKABLE void refresh() { m_worker.refresh(); }

signals:
    void settingsChanged();
    void activeChanged();
    void raiseRequested();
    /// `ok`: the signal was sent; `message`: what to tell the person.
    void ended(bool ok, const QString &message);

private:
    void loadSettings();
    void applySettings();
    uqtheme::Watcher m_theme;
    Config m_config;
    QVariantMap m_settings;
    QFileSystemWatcher m_configWatch;
    Scdr m_scdr;
    TaskModel m_tasks;
    Meters m_meters;
    Worker m_worker;
    bool m_active = false;
};

} // namespace uqtasks
