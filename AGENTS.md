# Agent notes for uQ Tasks

| Path | What |
|---|---|
| `src/procfs, system, gpuuse` | readers: `/proc/<pid>`, `/proc/stat`, meminfo, hwmon, AMD sysfs, nvidia-smi, DRM fdinfo |
| `src/apps, windows` | desktop entries, Hyprland's `j/clients`, and grouping processes into apps |
| `src/sampler, listing` | one sample (CPU deltas per pid) and the list's rows from it: sections, groups, search, sort |
| `src/scdrrules, endtask, config, cli` | scdr rule edits, signals and pkexec, settings, the CLI |
| (all of the above) | `uqtasks_core`: no window. The CLI and `tests/core` use only this |
| `src/worker, meters, taskmodel, scdr, app` | the window's side: sampling thread, meters, the list model, scdr over D-Bus, the `App` singleton |
| `src/instance` | one window: a second launch raises the first over a local socket |
| `qml/` | the window; pure helpers in `qml/logic.js` (Node-tested) |
| `uq/pages/uqtasks` | the uQ Settings page (uq_api 2); every command is a `uqtasks` subcommand |

Rules: grouping must agree with uQ's launcher (`app-uq-<id>-<rand>.scope`, see `appFromUnit`) and
the readings with uq's `crates/uqctl/src/bridge/sysmon.rs`. The priority rule written is the plain
`{profile, name}` rule uQ Settings' Scheduling page writes; never touch other rules. Ending a
process that isn't yours goes through pkexec only. moc misses classes in test files that hold
multi-line raw strings with JSON: use ordinary escaped strings there. Every text the uQ page shows
goes through `UqLabel`. Keep files under 400 lines of code.

Verify: `cmake --build build && ctest --test-dir build && node --test 'tests/**/*.test.mjs' &&
qmltestrunner -import tests/uq/stub -input tests/uq && sh tests/gui/smoke.sh build`.

Release: bump `VERSION` (and the metainfo release) in a PR; merging it tags vX.Y.Z and runs
release.yml, whose `aur` artifact holds the AUR files. The AUR push is manual.
