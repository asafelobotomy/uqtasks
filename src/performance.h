// The Performance view's devices, in the order its side list shows them: the processor, memory,
// each disk, each network adapter, each graphics card, and pressure. Each is a plain map for QML:
// {id, kind, name, model, unit ("percent" or "rate"), series: [{name, values}], value, ...raw
// readings for its details}, with the last minute or so of every series. Filled from every
// Snapshot; formatting is QML's (logic.js).
#pragma once

#include "sampler.h"

#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace uqtasks {

class Performance : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("App.performance")
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(QVariantList coreHistory READ coreHistory NOTIFY changed)

public:
    static constexpr int kHistory = 60;
    explicit Performance(QObject *parent = nullptr) : QObject(parent) {}
    void update(const Snapshot &snap);
    QVariantList devices() const { return m_devices; }
    /// One history per core, for the processor's small graphs.
    QVariantList coreHistory() const { return m_cores; }

signals:
    void changed();

private:
    QVariantList series(const QString &id, const QStringList &names, const QList<double> &now, bool record);
    QHash<QString, QList<QList<double>>> m_hist;
    QVariantList m_devices;
    QVariantList m_cores;
    QList<QList<double>> m_coreHist;
};

} // namespace uqtasks
