#include "worker.h"
#include "windows.h"

namespace uqtasks {

Looker::Looker() : m_timer(this)
{
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &Looker::look);
}

void Looker::configure(int intervalMs, bool perCore, bool readGpu)
{
    m_timer.setInterval(qBound(500, intervalMs, 10000));
    m_sampler.perCore = perCore;
    m_sampler.readGpu = readGpu;
}

void Looker::setRunning(bool on)
{
    if (on && !m_timer.isActive()) {
        m_timer.start();
        look();
    } else if (!on) {
        m_timer.stop();
    }
}

void Looker::now()
{
    look();
    if (m_timer.isActive())
        m_timer.start(); // a full interval before the next
}

void Looker::look()
{
    emit sampled(m_sampler.sample(readWindows()));
}

Worker::Worker(QObject *parent) : QObject(parent), m_looker(new Looker)
{
    qRegisterMetaType<uqtasks::Snapshot>();
    m_looker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_looker, &QObject::deleteLater);
    connect(m_looker, &Looker::sampled, this, &Worker::sampled, Qt::QueuedConnection);
    m_thread.setObjectName(QStringLiteral("uqtasks-sampler"));
    m_thread.start(QThread::LowPriority);
}

Worker::~Worker()
{
    m_thread.quit();
    m_thread.wait(5000);
}

void Worker::configure(int intervalMs, bool perCore, bool readGpu)
{
    QMetaObject::invokeMethod(m_looker, [=, this] { m_looker->configure(intervalMs, perCore, readGpu); });
}

void Worker::setRunning(bool on)
{
    QMetaObject::invokeMethod(m_looker, [=, this] { m_looker->setRunning(on); });
}

void Worker::refresh()
{
    QMetaObject::invokeMethod(m_looker, [this] { m_looker->now(); });
}

} // namespace uqtasks
