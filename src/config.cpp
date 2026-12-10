#include "config.h"

#include <QDir>

namespace uqtasks {

const QList<Key> &keys()
{
    static const QList<Key> all = {
        {"interval", "choice", QStringLiteral("2"), {"1", "2", "5"}, {},
         "Seconds between updates."},
        {"view", "choice", QStringLiteral("apps"), {"apps", "processes", "performance"}, {},
         "Open on Apps (processes grouped by app), every process in one list, or Performance."},
        {"show_system", "bool", false, {}, {},
         "List other users' and the system's processes too, not only yours."},
        {"cpu_scale", "choice", QStringLiteral("machine"), {"machine", "core"}, {},
         "Processor use as a share of the whole machine, or of one core (100% is one core busy)."},
        {"gpu_per_process", "bool", true, {}, {},
         "Show each app's graphics card use (AMD, Intel and open drivers; not NVIDIA's own)."},
        {"confirm_end", "bool", true, {}, {},
         "Ask before ending an app or process."},
        {"sort", "choice", QStringLiteral("cpu"), {"name", "cpu", "memory", "gpu"}, {},
         "The column the list is sorted by."},
    };
    return all;
}

const Key *findKey(const QString &name) { return uqsettings::find(keys(), name); }

QString configPath() { return uqsettings::configPath("UQTASKS_CONFIG", QStringLiteral("uqtasks")); }

} // namespace uqtasks
