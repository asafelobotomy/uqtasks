// The machine's totals for the meters at the top of the window, with the last minute or so of
// each for its little graph. Filled from every Snapshot.
#pragma once

#include "sampler.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace uqtasks {

class Meters : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("App.meters")
    Q_PROPERTY(double cpu READ cpu NOTIFY changed)
    Q_PROPERTY(QVariantList cores READ cores NOTIFY changed)
    Q_PROPERTY(double memUsed READ memUsed NOTIFY changed)
    Q_PROPERTY(double memTotal READ memTotal NOTIFY changed)
    Q_PROPERTY(double swapUsed READ swapUsed NOTIFY changed)
    Q_PROPERTY(double swapTotal READ swapTotal NOTIFY changed)
    Q_PROPERTY(QVariantMap gpu READ gpu NOTIFY changed)
    Q_PROPERTY(QVariant tempC READ tempC NOTIFY changed)
    Q_PROPERTY(int processes READ processes NOTIFY changed)
    Q_PROPERTY(int threads READ threads NOTIFY changed)
    Q_PROPERTY(QVariantList cpuHistory READ cpuHistory NOTIFY changed)
    Q_PROPERTY(QVariantList memHistory READ memHistory NOTIFY changed)
    Q_PROPERTY(QVariantList gpuHistory READ gpuHistory NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)

public:
    /// Readings kept for each graph.
    static constexpr int kHistory = 60;
    explicit Meters(QObject *parent = nullptr) : QObject(parent) {}
    void update(const Snapshot &snap);

    double cpu() const { return m_cpu; }
    QVariantList cores() const { return m_cores; }
    double memUsed() const { return m_memUsed; }
    double memTotal() const { return m_memTotal; }
    double swapUsed() const { return m_swapUsed; }
    double swapTotal() const { return m_swapTotal; }
    QVariantMap gpu() const { return m_gpu; }
    QVariant tempC() const { return m_temp; }
    int processes() const { return m_processes; }
    int threads() const { return m_threads; }
    QVariantList cpuHistory() const { return m_cpuHist; }
    QVariantList memHistory() const { return m_memHist; }
    QVariantList gpuHistory() const { return m_gpuHist; }
    bool ready() const { return m_ready; }

signals:
    void changed();

private:
    static void push(QVariantList &list, double v);
    double m_cpu = 0, m_memUsed = 0, m_memTotal = 0, m_swapUsed = 0, m_swapTotal = 0;
    QVariantList m_cores, m_cpuHist, m_memHist, m_gpuHist;
    QVariantMap m_gpu;
    QVariant m_temp;
    int m_processes = 0, m_threads = 0;
    bool m_ready = false;
};

} // namespace uqtasks
