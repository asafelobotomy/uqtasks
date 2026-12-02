// The list the window shows (listing.h's rows) as a Qt model, with scdr's priority for each
// row. Updated in place when the rows are the same ones, so the view keeps its place and the
// selection; rebuilt when apps come and go.
#pragma once

#include "listing.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

namespace uqtasks {

class Scdr;

class TaskModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("App.tasks")
    Q_PROPERTY(bool appsView READ appsView WRITE setAppsView NOTIFY optionsChanged)
    Q_PROPERTY(QString sort READ sort WRITE setSort NOTIFY optionsChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY optionsChanged)
    Q_PROPERTY(bool showSystem READ showSystem WRITE setShowSystem NOTIFY optionsChanged)
    Q_PROPERTY(int shown READ shown NOTIFY listed)

public:
    enum Roles {
        TypeRole = Qt::UserRole + 1, KeyRole, NameRole, DetailRole, IconRole, UserRole, ProgramRole,
        CpuRole, GpuRole, MemRole, VramRole, PidRole, CountRole, DepthRole, ThreadsRole,
        ExpandedRole, ExpandableRole, MineRole, StateRole, ProfileRole, PriorityWhyRole
    };

    explicit TaskModel(Scdr *scdr, QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setSnapshot(const Snapshot &snap);
    bool appsView() const { return m_opt.apps; }
    void setAppsView(bool on);
    QString sort() const { return m_opt.sort; }
    void setSort(const QString &s);
    QString search() const { return m_opt.search; }
    void setSearch(const QString &s);
    bool showSystem() const { return m_opt.showSystem; }
    void setShowSystem(bool on);
    int shown() const;

    Q_INVOKABLE void toggle(const QString &key);
    /// The row with this key, or -1.
    Q_INVOKABLE int rowOf(const QString &key) const;
    /// Makes process `pid` a row (Apps view, no search, its app opened, the system shown when it
    /// is another user's) and returns its key; "" when it isn't running.
    Q_INVOKABLE QString reveal(int pid);
    /// Everything the window needs to act on a row: {key, type, name, pid, pids, mine, program,
    /// user, detail, count, profile, why}; empty when the row is gone.
    Q_INVOKABLE QVariantMap info(const QString &key) const;

signals:
    void optionsChanged();
    void listed();
    /// Around a rebuild of the whole list, so the view can keep its place.
    void aboutToRebuild();
    void rebuilt();

private:
    void rebuild();
    Scdr *m_scdr;
    Snapshot m_snap;
    ListOptions m_opt;
    QList<Item> m_items;
};

} // namespace uqtasks
