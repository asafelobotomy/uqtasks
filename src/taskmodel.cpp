#include "taskmodel.h"
#include "endtask.h"
#include "scdr.h"

namespace uqtasks {

TaskModel::TaskModel(Scdr *scdr, QObject *parent) : QAbstractListModel(parent), m_scdr(scdr)
{
    connect(m_scdr, &Scdr::prioritiesChanged, this, [this] {
        if (!m_items.isEmpty())
            emit dataChanged(index(0), index(int(m_items.size()) - 1), {ProfileRole, PriorityWhyRole});
    });
}

int TaskModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant TaskModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const Item &it = m_items.at(index.row());
    static const char *const types[] = {"section", "group", "process"};
    switch (role) {
    case TypeRole: return QString::fromLatin1(types[it.type]);
    case KeyRole: return it.key;
    case NameRole: return it.name;
    case DetailRole: return it.detail;
    case IconRole: return it.icon;
    case UserRole: return it.user;
    case ProgramRole: return it.program;
    case CpuRole: return it.cpu;
    case GpuRole: return it.gpu;
    case MemRole: return double(it.mem);
    case VramRole: return double(it.vram);
    case PidRole: return it.pid;
    case CountRole: return it.count;
    case DepthRole: return it.depth;
    case ThreadsRole: return it.threads;
    case ExpandedRole: return it.expanded;
    case ExpandableRole: return it.expandable;
    case MineRole: return it.mine;
    case StateRole: return QString(QChar::fromLatin1(it.state));
    case ProfileRole:
        return it.type == Item::Section ? QString() : m_scdr->priorities().value(it.pid).profile;
    case PriorityWhyRole:
        return it.type == Item::Section ? QString() : describe(m_scdr->priorities().value(it.pid));
    default: return {};
    }
}

QHash<int, QByteArray> TaskModel::roleNames() const
{
    return {{TypeRole, "type"}, {KeyRole, "key"}, {NameRole, "name"}, {DetailRole, "detail"},
            {IconRole, "iconName"}, {UserRole, "user"}, {ProgramRole, "program"}, {CpuRole, "cpu"},
            {GpuRole, "gpu"}, {MemRole, "memory"}, {VramRole, "vram"}, {PidRole, "pid"},
            {CountRole, "count"}, {DepthRole, "depth"}, {ThreadsRole, "threads"},
            {ExpandedRole, "expanded"}, {ExpandableRole, "expandable"}, {MineRole, "mine"},
            {StateRole, "procState"}, {ProfileRole, "profile"}, {PriorityWhyRole, "priorityWhy"}};
}

void TaskModel::setSnapshot(const Snapshot &snap)
{
    m_snap = snap;
    rebuild();
}

void TaskModel::rebuild()
{
    QList<Item> next = buildList(m_snap, m_opt);
    bool same = next.size() == m_items.size();
    for (qsizetype i = 0; same && i < next.size(); ++i)
        same = next.at(i).key == m_items.at(i).key && next.at(i).expanded == m_items.at(i).expanded;
    if (same) {
        m_items = std::move(next);
        if (!m_items.isEmpty())
            emit dataChanged(index(0), index(int(m_items.size()) - 1));
    } else {
        emit aboutToRebuild();
        beginResetModel();
        m_items = std::move(next);
        endResetModel();
        emit rebuilt();
    }
    emit listed();
}

int TaskModel::shown() const
{
    int n = 0;
    for (const Item &it : m_items)
        n += it.type == Item::Section ? 0 : 1;
    return n;
}

void TaskModel::setAppsView(bool on)
{
    if (m_opt.apps == on)
        return;
    m_opt.apps = on;
    emit optionsChanged();
    rebuild();
}

void TaskModel::setSort(const QString &s)
{
    static const QStringList ok = {"name", "cpu", "memory", "gpu"};
    if (m_opt.sort == s || !ok.contains(s))
        return;
    m_opt.sort = s;
    emit optionsChanged();
    rebuild();
}

void TaskModel::setSearch(const QString &s)
{
    if (m_opt.search == s)
        return;
    m_opt.search = s.left(200);
    emit optionsChanged();
    rebuild();
}

void TaskModel::setShowSystem(bool on)
{
    if (m_opt.showSystem == on)
        return;
    m_opt.showSystem = on;
    emit optionsChanged();
    rebuild();
}

void TaskModel::toggle(const QString &key)
{
    if (!m_opt.expanded.remove(key))
        m_opt.expanded.insert(key);
    rebuild();
}

QString TaskModel::reveal(int pid)
{
    const Row *row = nullptr;
    for (const Row &r : m_snap.rows)
        if (r.proc.pid == pid)
            row = &r;
    if (!row)
        return {};
    const QString procKey = QStringLiteral("pid:%1:%2").arg(pid).arg(row->proc.start);
    QString key = procKey;
    for (const Group &g : m_snap.groups) {
        if (!g.pids.contains(pid))
            continue;
        if (g.pids.size() > 1)
            m_opt.expanded.insert(g.key);
        else
            key = g.key;
    }
    m_opt.apps = true;
    m_opt.search.clear();
    if (row->proc.uid != m_snap.me)
        m_opt.showSystem = true;
    emit optionsChanged();
    rebuild();
    return rowOf(key) >= 0 ? key : QString();
}

int TaskModel::rowOf(const QString &key) const
{
    for (qsizetype i = 0; i < m_items.size(); ++i)
        if (m_items.at(i).key == key)
            return int(i);
    return -1;
}

QVariantMap TaskModel::info(const QString &key) const
{
    const int row = rowOf(key);
    if (row < 0 || m_items.at(row).type == Item::Section)
        return {};
    const Item &it = m_items.at(row);
    QVariantList pids;
    for (int p : it.pids)
        pids.append(p);
    QVariantMap out = m_scdr->priorityOf(it.pid, it.program);
    out.insert({{"key", it.key}, {"type", it.type == Item::Group ? "group" : "process"},
                {"name", it.name}, {"pid", it.pid}, {"pids", pids}, {"mine", it.mine},
                {"program", it.program}, {"user", it.user}, {"detail", it.detail},
                {"count", it.count}, {"risk", riskOf(it.program)}});
    return out;
}

} // namespace uqtasks
