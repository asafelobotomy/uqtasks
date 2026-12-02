// The `uqtasks` subcommands that need no window: settings (for uQ Settings' page) and a
// one-off list of what runs, for scripts and for checking the readers.
#pragma once

#include <QStringList>
#include <QTextStream>

namespace uqtasks {

/// Whether the arguments are a subcommand (not a request to open the window).
bool isCliCommand(const QStringList &args);
/// Runs it; the exit code.
int runCli(const QStringList &args, QTextStream &out, QTextStream &err);

} // namespace uqtasks
