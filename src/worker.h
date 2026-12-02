// Looks at the machine off the window's thread: a Sampler on its own QThread, every `interval`
// ms, sending each Snapshot back. Paused while the window is hidden or minimised.
#pragma once

#include "sampler.h"

#include <QObject>
#include <QThread>
#include <QTimer>

Q_DECLARE_METATYPE(uqtasks::Snapshot)

namespace uqtasks {

class Looker : public QObject {
    Q_OBJECT
public:
    Looker();
    void configure(int intervalMs, bool perCore, bool readGpu);
    void setRunning(bool on);
    void now();

signals:
    void sampled(const uqtasks::Snapshot &snap);

private:
    void look();
    Sampler m_sampler;
    QTimer m_timer;
};

class Worker : public QObject {
    Q_OBJECT
public:
    explicit Worker(QObject *parent = nullptr);
    ~Worker() override;
    void configure(int intervalMs, bool perCore, bool readGpu);
    void setRunning(bool on);
    /// Looks again now (after an end task), without waiting for the timer.
    void refresh();

signals:
    void sampled(const uqtasks::Snapshot &snap);

private:
    QThread m_thread;
    Looker *m_looker;
};

} // namespace uqtasks
