# uQ Tasks

uQ's task manager: what is running, grouped by app, with how much processor, memory and graphics
each app uses, its scdr priority, and End task. It takes the place of GNOME System Monitor,
Plasma System Monitor and btop on uQ, and opens from the system monitor island in uQ's bar.

![Apps in uQ Tasks](docs/screenshots/apps.png)

## What it does

- **Apps, not process lists.** Every process is grouped under the app it belongs to: the app uQ
  started it as (its systemd scope), the app whose window it or a parent owns (Hyprland's
  clients), or its service. Names and icons come from the apps' desktop entries, and the line
  under each app shows its window titles.
- **Background processes and the system** are listed after your apps. The system (other users'
  processes) is hidden until you ask for it.
- **Processor, memory and graphics** use per app and per process, refreshed every 1, 2 or 5
  seconds, tinted where they are high. Graphics use per process comes from the kernel's DRM
  statistics (AMD, Intel and the open drivers) and from `nvidia-smi` for NVIDIA's own driver.
- **Meters** for the whole machine: processor with its temperature, memory and swap, and graphics
  with video memory, each with a minute of history. They read the same sources as the island.
- **Priorities from scdr**: what scdr has given each app (Foreground, Game, Audio, Build...) and
  why. Priority... sets an app's profile, written as the same rule uQ Settings' Scheduling
  page writes.
- **End task** asks the app to close (SIGTERM), Force end stops it at once (SIGKILL). It asks
  first, and warns before ending a part of the session, the sound server or the network. Other
  users' processes are ended through polkit (`pkexec kill`).
- **Performance view** (Ctrl+3): every device down the side with a small graph (processor,
  memory, each disk and network adapter, each graphics card, and pressure), and the one you pick
  in full: a large graph of the last minute or two, each core on its own if you like, and its
  details (speed, capacity, read and write, download and upload, totals since start).
- **scdr together**: the Scheduler entry shows the pressure scdr reacts to, the scheduler it
  runs, the power profile, what it is boosting now (click one to find it), and Pause or Resume.
  The Priority dialog shows scdr's own reason for a process's priority, and saves through scdr
  0.6's `SetAppProfile` (older scdr gets a whole settings layer). scdr 0.6's Settings page and
  bar widget open uQ Tasks at a process or the scheduler with `uqtasks show`.
- **Processes view** (Ctrl+2): every process in one sortable list. Search (Ctrl+F) looks through
  names, window titles, command lines and PIDs.
- Keyboard: Up and Down select, Right and Left open and close an app, Delete ends, Shift+Delete
  force-ends, Menu opens the row's menu. Starting uQ Tasks again brings up the open window.

![The Performance view, the processor's cores](docs/screenshots/performance.png)

![scdr in the Performance view](docs/screenshots/scheduler-light.png)

## Command line

```
uqtasks                        the window (an open one is brought up)
uqtasks show PID|scheduler     open the window at a process, or at scdr's scheduler
uqtasks list [--all] [--json]  apps and their use, busiest first (--all adds the system)
uqtasks config show [--json]   every setting with its value and default
uqtasks config set KEY VALUE   change one setting
uqtasks config reset KEY       back to the default
```

Settings live in `~/.config/uqtasks/config.json`. On uQ, Settings › Apps › Task manager changes
them too.

## Build

Needs Qt 6.7+ (base, declarative, svg). scdr is optional: without it the Priority column is empty.

```
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
node --test 'tests/**/*.test.mjs'
sh tests/gui/smoke.sh build      # needs Xvfb, xdotool, imagemagick and python
```

## Install

From the AUR: `uqtasks`. Bindle installs it as part of uQ's apps.

## Licence

GPL-3.0-or-later.
