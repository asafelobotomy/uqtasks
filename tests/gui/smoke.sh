#!/bin/sh
# Starts uQ Tasks under Xvfb with a stand-in app (a copy of `sleep` with a window on a fake
# Hyprland socket and a desktop entry), checks it is listed as an app, that a second launch and
# `uqtasks show` hand over to the running window (one App, not two), opens the Performance view,
# then searches for the app, selects it and ends it with Delete and the confirm dialog. Exits
# non-zero on any QML warning or failed check.
# Needs: xorg-server-xvfb, xdotool, imagemagick, python.
#
#   sh tests/gui/smoke.sh BUILD_DIR [SHOTS_DIR]
set -eu
build=${1:?usage: smoke.sh BUILD_DIR [SHOTS_DIR]}
shots=${2:-}
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

export HOME="$work/home" XDG_CONFIG_HOME="$work/home/.config" XDG_STATE_HOME="$work/home/.local/state"
export XDG_RUNTIME_DIR="$work/rt" XDG_DATA_HOME="$work/home/.local/share" XDG_CACHE_HOME="$work/home/.cache"
export DISPLAY=:96 QT_QPA_PLATFORM=xcb QT_FORCE_STDERR_LOGGING=1 QT_QUICK_BACKEND=software LC_ALL=C.UTF-8
export HYPRLAND_INSTANCE_SIGNATURE=smoke_0 UQTASKS_SOCKET="$work/rt/uqtasks.sock"
mkdir -p "$XDG_DATA_HOME/applications" "$XDG_RUNTIME_DIR/hypr/smoke_0" "$work/bin"
chmod 700 "$XDG_RUNTIME_DIR"

fail() { echo "FAIL: $*"; echo "--- uqtasks' output"; cat "$work/log"* 2>/dev/null; exit 1; }
wait_for() { # seconds, description, command...
    t=$1; what=$2; shift 2
    i=0
    until "$@" >/dev/null 2>&1; do
        i=$((i + 1)); [ $i -lt $((t * 4)) ] || fail "$what"; sleep 0.25
    done
}
shot() { [ -z "$shots" ] || { mkdir -p "$shots"; import -window root "$shots/$1.png"; }; }

# The stand-in app: a program called smokeapp with one window, and its desktop entry.
cp "$(command -v sleep)" "$work/bin/smokeapp"
"$work/bin/smokeapp" 600 &
app=$!
printf '[Desktop Entry]\nType=Application\nName=Smoke Test App\nIcon=utilities-terminal\nExec=smokeapp\n' \
    > "$XDG_DATA_HOME/applications/smokeapp.desktop"
printf '[{"pid": %d, "class": "smokeapp", "title": "A window of the smoke test"}]' $app > "$work/clients.json"
python3 - "$XDG_RUNTIME_DIR/hypr/smoke_0/.socket.sock" "$work/clients.json" <<'PY' &
import socket, sys
s = socket.socket(socket.AF_UNIX); s.bind(sys.argv[1]); s.listen(4)
while True:
    c, _ = s.accept()
    if c.recv(4096).startswith(b"j/clients"):
        c.sendall(open(sys.argv[2], "rb").read())
    c.close()
PY
wait_for 5 "the fake Hyprland socket" test -S "$XDG_RUNTIME_DIR/hypr/smoke_0/.socket.sock"

# 1. The command line sees the app, named from its desktop entry, with its window.
"$build/uqtasks" list --json > "$work/list.json" 2>"$work/log0" || fail "uqtasks list"
grep -q '"name":"Smoke Test App"' "$work/list.json" || fail "the app isn't listed: $(cat "$work/list.json")"
grep -q '"windows":\["A window of the smoke test"\]' "$work/list.json" || fail "its window isn't listed"

Xvfb :96 -noreset -screen 0 1180x800x24 >/dev/null 2>&1 &
sleep 1

# 2. The window opens and lists it.
"$build/uqtasks" >"$work/log1" 2>&1 &
pid=$!
wait_for 15 "the window opens" xdotool search --name "uQ Tasks"
wait_for 5 "the socket for second launches" test -S "$UQTASKS_SOCKET"
sleep 3
shot apps

# 3. A second launch hands over to the running window and exits.
"$build/uqtasks" >"$work/log2" 2>&1 || fail "second launch failed"
kill -0 $pid || fail "the first window went away"

# 4. Search for the app and select it. Xvfb has no window manager, so give the window keyboard
# focus by hand.
xdotool search --onlyvisible --name "uQ Tasks" windowfocus --sync
sleep 0.3
xdotool key ctrl+f
sleep 0.3
xdotool type --delay 30 "smoke test"
sleep 1.5
xdotool key Down
sleep 0.5
shot search

# 5. `uqtasks show` hands over to the open window and returns at once: "scheduler" opens the
# Performance view at scdr, a PID the Apps view at that process (search cleared). Still one
# window, so one App (a second one would sample twice and miss these).
"$build/uqtasks" show nonsense >/dev/null 2>&1 && fail "uqtasks show took nonsense"
"$build/uqtasks" show scheduler >"$work/log3" 2>&1 || fail "uqtasks show scheduler failed"
sleep 1.5
shot performance
"$build/uqtasks" show $app >>"$work/log3" 2>&1 || fail "uqtasks show failed"
[ "$(pgrep -cxu "$(id -u)" uqtasks)" = 1 ] || fail "more than one uqtasks is running"
sleep 1

# 6. End the app it selected with Delete and confirm with Return.
xdotool key Delete
sleep 1
shot confirm
xdotool key Return
wait_for 5 "the app ends" sh -c "! kill -0 $app"
sleep 1

kill $pid
wait $pid 2>/dev/null || true
if grep -E "qrc:|ReferenceError|TypeError|Binding loop" "$work/log1"; then
    fail "QML warnings"
fi
echo "smoke: ok"
