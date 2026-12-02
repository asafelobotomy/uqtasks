// The open windows, from Hyprland's request socket (`j/clients`), so processes group under the
// app whose window they belong to. Without Hyprland (or off uQ) there are none, and grouping
// falls back to the app units alone.
#pragma once

#include "apps.h"

namespace uqtasks {

/// $XDG_RUNTIME_DIR/hypr/$HYPRLAND_INSTANCE_SIGNATURE/.socket.sock, or "" off Hyprland.
QString hyprSocket();
/// Asks Hyprland for its clients (blocking, at most `timeoutMs`); none on any failure.
QList<Window> readWindows(int timeoutMs = 500);

} // namespace uqtasks
