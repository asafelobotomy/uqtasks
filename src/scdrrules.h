// scdr's side of priorities, as plain JSON work (the D-Bus calls are in the app's Scdr): what
// scdrd says each process gets (`Processes`), the profiles it knows (`Settings`), and the edit
// to its settings layer that gives one program a profile. The rule written is the same one uQ
// Settings' Scheduling page writes, `{profile, name}`, so either place can change or remove it.
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace uqtasks {

struct Priority {
    QString profile;
    QString role;   // "foreground", "audio", "game", "background", or "" when a rule applied
    QString why;
    QString app;    // the desktop app scdr saw (its app.slice unit), if any
};

/// `Processes`' answer: pid -> what scdr applies to it.
QHash<int, Priority> parseProcesses(const QByteArray &json);

/// The profiles named in `Settings`' answer (scdr's files and the settings layer), sorted.
QStringList profileNames(const QJsonObject &settings);

/// Whether `name` can be a rule name here: a program name, no wildcards (`*`, `?`), 64 at most.
bool validRuleName(const QString &name);

/// The profile the settings layer gives `name` with a plain `{profile, name}` rule, or "".
QString layerProfile(const QJsonObject &layer, const QString &name);

/// The layer with `name`'s plain rules replaced by one for `profile` (none when `profile` is
/// ""). Other rules, and rules with more conditions, are kept. Sets `error` and returns the
/// layer unchanged when the name or the layer can't be used.
QJsonObject withAppProfile(QJsonObject layer, const QString &name, const QString &profile,
                           const QStringList &known, QString *error);

/// A short reason for a profile, in words for the window: "Boosted: the app you're using".
QString describe(const Priority &p);

} // namespace uqtasks
