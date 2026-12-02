# Changelog

## 0.1.0 — 2026-12-02

First release: uQ's task manager, replacing GNOME System Monitor, Plasma System Monitor and btop.

- Processes grouped by app (uQ's app scopes, Hyprland windows, services), with names and icons
  from desktop entries and window titles; background processes and the system after them.
- Processor, memory and graphics use per app and per process (graphics from DRM fdinfo), and
  machine meters with temperature, swap and video memory, each with a minute of history.
- scdr priorities shown with the reason, and set per app with the Scheduling page's rule.
- End task and Force end, with a confirm dialog that warns about session, sound and network
  parts; other users' processes through polkit.
- Apps and Processes views, search, sorting, keyboard control, one window per session.
- `uqtasks list` and `config` commands, and a Task manager page in uQ Settings.
- Problem codes UQTASKS-001 and UQTASKS-002 for uQ's Problems page.
