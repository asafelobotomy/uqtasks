# Changelog

## 0.2.16 — 2026-12-28

- **A laptop with two graphics cards shows both.** Before, the NVIDIA or AMD card hid the built-in Intel one, even while the built-in one drew the whole desktop. Each card now has its own meter and its own page on Performance, named after the card.
- **Apps on an NVIDIA card show their use.** The GPU column was empty for them with NVIDIA's own driver; it now has each program's share of the card and its video memory.
- **A graphics card that has switched itself off stays off.** It is shown as asleep, and uQ Tasks no longer wakes it to ask how busy it is.

## 0.2.15 — 2026-12-26

- **Intel and other graphics cards show their use.** Before, the Graphics card meter and the Performance page only appeared for AMD cards and NVIDIA's own driver. Cards that keep no total of their own (Intel, the open NVIDIA driver, small boards) are now added up from the programs using them, with the memory they hold. Only your own programs can be counted, and the page says so. Intel's newer driver (xe) is read too, per program and for the card.

## 0.2.14 — 2026-12-26

- **A list of keyboard shortcuts.** F1, or Keyboard shortcuts at the top of the settings, shows every key uQ Tasks has.

## 0.2.13 — 2026-12-23

- **The list, its headings and every button can be reached with the keyboard.** Tab stops at them and a ring shows where you are. Enter or Space on a heading sorts by it; in the list, Up and Down pick and Left and Right fold an app's processes.

## 0.2.12 — 2026-12-23

- **A program's name can't close uQ Tasks.** In the list of boosted programs, a name written like a web page made the window crash.

## 0.2.11 — 2026-12-22

- **Text from outside, such as a program's name, is shown as plain text.** Before, text written like a web page could make the app load a picture from the internet.

## 0.2.10 — 2026-12-22

- **Scroll bars are thin and stay where you can see them.** Every list shows a thin scroll bar while there is more than fits, in uQ's colours and with room of its own, so it never covers a row. Settings › Look and layouts › Windows in uQ sets how wide it is and whether it hides until you scroll (uQ 0.3.112 or newer).

## 0.2.9 — 2026-12-22

- Every problem this app can report has a way out in uQ's Settings › Problems: a button that fixes it, a page to open or a command to copy. A crash record can be read only by you.

## 0.2.8 — 2026-12-22

- **Changed settings stand out.** In the app's settings and on its page in uQ Settings, a setting that isn't at its default is tinted, and a button beside it says what the default is and puts it back. The highlighter button in uQ Settings turns the marks off everywhere.

## 0.2.7 — 2026-12-11

- **Settings page looks like uQ's own.** An icon on every row and Open uQ Tasks in the header.

## 0.2.6 — 2026-12-11

- Menus, buttons, switches and messages come from uQ's shared controls (uq-qml 1.0.0), so they look and behave as in the other uQ apps.
- Settings use uQ's shared code (uq-qtapp 1.0.0) to read and write the settings file; the keys are unchanged.

## 0.2.5 — 2026-12-07

- uQ's shared kits at 1.2.0. uq-theme 1.2.0 reads uQ's theme from the host's `~/.local/state/uq` when an app runs inside a Flatpak; uQ Tasks has no Flatpak build, so its colours follow uQ's theme exactly as before. uq-consts 1.2.0 only changes the version line of its QML files here. CI's shared uQ workflows are pinned at uQ 0.3.85.
- The AUR recipe kept in the repo names the current version again (it had been left at 0.1.0; the published package was always right).

## 0.2.4 — 2026-12-05

- **Telegram is grouped as one app again.** Its desktop id is `org.telegram.desktop`, which ends in `.desktop`, so uQ Tasks cut that off and filed its processes and its window under different apps. Ids are now kept as written when they already lack the file's `.desktop` (units, desktop file names), and a lookup tries the name as written before cutting `.desktop` off.

## 0.2.3 — 2026-12-05

- Errors, codes and ids have a Copy to clipboard icon beside them that copies exactly what they say (uQ's uq-copy kit).

## 0.2.2 — 2026-12-04

- **A choice looks the same as everywhere in uQ.** The selected task, the Performance entry shown, the page in the top bar and the chosen priority are a solid fill in the accent colour with a frame. The row under the pointer is the same fill and frame seen through, and so is the one the keyboard is on. The right-click menu and the drop-down lists in Settings follow it too (uQ's `UqPick`, from `uq-consts` 1.1.0).

## 0.2.1 — 2026-12-04

- **The mouse wheel only scrolls.** In Settings, turning the wheel with the pointer over a drop-down box or number box changed it. The wheel now scrolls the view and never changes a control (uQ's `uq-wheel` kit, pinned in `uq/native.toml`). An open drop-down list still scrolls. The page in uQ Settings gets the same fix with uQ 0.3.65.

## 0.2.0 — 2026-12-02

The first published release (0.1.0 was tagged but never released).

- **Performance view** (Ctrl+3): the processor, memory, each disk and network adapter, the
  graphics card, and pressure down the side, each with a small graph; the one picked in full
  with a large graph, a legend and its details. The processor can show each core in its own
  graph. Disks and adapters come from /proc/diskstats and /proc/net/dev, the clock from cpufreq.
- **scdr in the window**: the Scheduler entry shows the pressure scdr reacts to, its scheduler,
  power profile and busy-processor mode, what it boosts now (click one to find it in the list),
  and Pause or Resume. It follows scdr's State as it changes rather than asking again.
- The Priority dialog shows scdr's own explanation for the process (why, the profile chain, what
  it set). Saving uses scdr's SetAppProfile (scdr 0.6), and falls back to SetSettings on older scdr.
- `uqtasks show PID|scheduler` opens the window at a process or at the scheduler, handing over
  to an open window; scdr's Settings page and bar widget use it.
- The Processes view shows each process with its app's icon.
- The list has the keyboard from the start.
- Fixed: QML made a second, hidden App, so the machine was sampled twice and a second launch
  didn't bring the window forward.

## 0.1.0 — 2026-12-02 (not released)

First version: uQ's task manager, replacing GNOME System Monitor, Plasma System Monitor and btop.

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
