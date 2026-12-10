// uQ Tasks' settings: one JSON file (~/.config/uqtasks/config.json) that the window, the CLI
// (`uqtasks config ...`) and uQ Settings' page all read and write. Only known keys with valid
// values are ever written; a bad or missing file means the defaults.
#pragma once

#include "uqsettings.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace uqtasks {

using Key = uqsettings::Key;

/// Every setting, in the order the page and `config show` list them.
const QList<Key> &keys();
const Key *findKey(const QString &name);

/// $UQTASKS_CONFIG, else $XDG_CONFIG_HOME/uqtasks/config.json, else ~/.config/uqtasks/config.json.
QString configPath();

class Config : public uqsettings::Settings {
public:
    explicit Config(QString path = configPath()) : Settings(keys(), std::move(path)) {}
};

} // namespace uqtasks
