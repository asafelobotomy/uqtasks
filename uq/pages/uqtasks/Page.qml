// uQ Tasks' page in uQ Settings (docs/settings-pages.md in the uQ repository), laid out like
// Settings' own pages (uq_api = 2). Every read and change is a `uqtasks` command declared in
// page.toml; all text goes through UqLabel. The pure parts live in logic.js.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.uq.settings
import "logic.js" as Logic

SettingsPage {
    id: page

    property var ctx
    property string highlight
    /// What the last reads said: null until the first answer.
    property var config: null
    /// The same with their defaults, as `config show` lists them.
    property var settings: []
    /// The rows that aren't at their default: Settings marks them and puts one back.
    readonly property var changedSettings: Logic.changed(page.settings)
    property string configError: ""
    property string running: ""
    /// The key whose change is running ("" when none), and what each change said, by key.
    property string workingKey: ""
    property var notes: ({})
    property bool dead: false
    property var watches: []
    readonly property bool ready: config !== null && workingKey === ""
    readonly property color errorColor: (ctx && ctx.theme.colors && ctx.theme.colors.error) || "red"
    readonly property color mutedColor: (ctx && ctx.theme.colors && ctx.theme.colors.text_muted) || "gray"

    pageId: "uqtasks"

    Component.onDestruction: dead = true

    onCtxChanged: {
        if (!ctx)
            return;
        page.watches.push(ctx.command.watch("config", r => {
            if (page.dead)
                return;
            const c = Logic.parseConfig(r);
            page.configError = c.ok ? "" : c.error;
            if (c.ok) {
                page.config = c.values;
                page.settings = c.settings;
            }
        }));
        readList();
    }

    function resetSetting(settingId) {
        page.setKey(settingId, Logic.defaultArg(page.settings, settingId));
    }

    function value(key) {
        return page.config ? page.config[key] : undefined;
    }

    function readList() {
        ctx.command.run("list", [], r => {
            if (!page.dead)
                page.running = Logic.listSummary(r);
        });
    }

    function note(key, text) {
        const n = Object.assign({}, page.notes);
        n[key] = text;
        page.notes = n;
    }

    /// One change; the watched read shows the new value when the file changes.
    function setKey(key, value) {
        if (!ctx || page.workingKey !== "")
            return;
        page.workingKey = key;
        note(key, "");
        ctx.command.run("config-set", [key, value], r => {
            if (page.dead)
                return;
            page.workingKey = "";
            if (r.error)
                note(key, Logic.failure(r));
        });
    }

    /// A switch row for one true/false setting.
    component Toggle: SwitchRow {
        required property string key
        settingId: key
        highlight: page.highlight
        value: page.value(key) === true
        enabled: page.ready
        onChosen: v => page.setKey(key, Logic.boolArg(v))
    }

    /// A drop-down row for one setting with a few values.
    component Pick: SettingRow {
        id: pick
        required property string key
        property var values: []
        property var names: []
        settingId: key
        highlight: page.highlight
        UqComboBox {
            model: pick.names
            enabled: page.ready
            currentIndex: Logic.indexOf(pick.values, page.value(pick.key))
            onActivated: i => page.setKey(pick.key, pick.values[i])
        }
    }

    /// What the last change in a card said, under its rows.
    component Notes: UqLabel {
        property var keys: []
        visible: text !== ""
        text: keys.map(k => page.notes[k] || "").filter(t => t !== "")[0] || ""
        color: page.errorColor
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }

    headerItems: [
        QQC2.Button {
            text: "Open uQ Tasks"
            onClicked: page.ctx.openApp("io.github.asafelobotomy.uqtasks.desktop")
        }
    ]

    banners: [
        ErrorCard {
            visible: page.configError !== ""
            title: "Couldn't read uQ Tasks' settings"
            detail: page.configError
        }
    ]

    SettingsTab {
        title: "Task manager"
        iconName: "io.github.asafelobotomy.uqtasks"

        SettingsCard {
            title: "uQ Tasks"
            iconName: "utilities-system-monitor"
            help: "See what's running, end an app that froze, and set an app's priority. It also opens from the system monitor island in the bar."

            SettingRow {
                settingId: "open"
                label: page.running !== "" ? page.running : "Looking at what's running…"
                iconName: "view-process-all"
                highlight: page.highlight
            }
        }

        SettingsCard {
            title: "The list"
            iconName: "view-list-details"

            Pick {
                key: "view"
                label: "Open on"
                iconName: "view-list-details"
                values: Logic.VIEW
                names: Logic.VIEW_LABELS
            }
            Toggle {
                key: "show_system"
                label: "Show other users' and the system's processes"
                iconName: "system-users"
                HelpTip { tip: "Ending one of them asks for an administrator's password." }
            }
            Toggle { key: "confirm_end"; label: "Ask before ending a task"; iconName: "dialog-question" }
            Notes { keys: ["view", "show_system", "confirm_end"] }
        }

        SettingsCard {
            title: "Readings"
            iconName: "speedometer"
            help: "uQ Tasks only reads while its window is open."

            Pick {
                key: "interval"
                label: "Update every"
                iconName: "view-refresh"
                values: Logic.INTERVAL
                names: Logic.INTERVAL_LABELS
            }
            Pick {
                key: "cpu_scale"
                label: "Processor use"
                iconName: "cpu"
                values: Logic.CPU_SCALE
                names: Logic.CPU_SCALE_LABELS
            }
            Toggle {
                key: "gpu_per_process"
                label: "Graphics card use per app"
                iconName: "video-display"
                HelpTip { tip: "AMD, Intel and the open drivers report it. NVIDIA's own driver doesn't, so its apps show none." }
            }
            Notes { keys: ["interval", "cpu_scale", "gpu_per_process"] }
        }
    }
}
