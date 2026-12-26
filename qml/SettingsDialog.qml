import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqtasks

// uQ Tasks' settings in the app (Ctrl+,): the same ones as uQ Settings' Task manager page,
// saved to ~/.config/uqtasks/config.json.
Dialog {
    id: dlg
    anchors.centerIn: Overlay.overlay
    modal: true
    width: Math.min(540, Overlay.overlay ? Overlay.overlay.width - 40 : 540)
    height: Math.min(560, Overlay.overlay ? Overlay.overlay.height - 40 : 560)
    padding: 0
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: RowLayout {
        Label {
            Layout.fillWidth: true
            Layout.margins: 18
            text: qsTr("Settings")
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
            color: Theme.text
        }
        PillButton {
            text: qsTr("Keyboard shortcuts")
            onClicked: { dlg.close(); dlg.showKeys(); }
        }
        IconButton { Layout.rightMargin: 10; iconName: "close"; tip: qsTr("Close"); size: 32; onClicked: dlg.close() }
    }
    signal showKeys()

    function set(key, value) {
        note.text = App.setSetting(key, value);
    }

    contentItem: UqScrollView {
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            width: parent.width
            spacing: 4
            Heading { text: qsTr("List") }
            Choice { label: qsTr("Open on"); key: "view"; values: ["apps", "processes", "performance"]; names: [qsTr("Apps"), qsTr("Processes"), qsTr("Performance")] }
            Switch2 { label: qsTr("Show other users' and the system's processes"); key: "show_system" }
            Switch2 { label: qsTr("Ask before ending a task"); key: "confirm_end" }
            Heading { text: qsTr("Readings") }
            Choice { label: qsTr("Update every"); key: "interval"; values: ["1", "2", "5"]; names: [qsTr("1 second"), qsTr("2 seconds"), qsTr("5 seconds")] }
            Choice { label: qsTr("Processor use"); key: "cpu_scale"; values: ["machine", "core"]; names: [qsTr("Of the whole machine"), qsTr("Of one core")] }
            Switch2 { label: qsTr("Graphics card use per app"); key: "gpu_per_process" }
            UqErrorLine {
                id: note
                Layout.fillWidth: true
                Layout.margins: 18
                visible: text !== ""
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                Layout.margins: 18
                textFormat: Text.PlainText
                text: qsTr("uQ Tasks %1. Priorities come from scdr: %2.").arg(App.version)
                      .arg(App.scdr.available ? qsTr("running") : qsTr("not running"))
                color: Theme.textMuted
                font.pointSize: Theme.smallSize
                wrapMode: Text.Wrap
            }
        }
    }

    component Heading: Label {
        Layout.topMargin: 14
        Layout.leftMargin: 18
        color: Theme.accent
        font.weight: Font.DemiBold
    }
    component Row2: RowLayout {
        id: row
        property string label
        /// The setting the row holds; "" for a row that isn't one.
        property string key: ""
        /// A default in words, as the row's control shows it.
        function words(value) {
            return value === true ? qsTr("On") : value === false ? qsTr("Off") : String(value ?? "");
        }
        Layout.fillWidth: true
        Layout.leftMargin: 18
        Layout.rightMargin: 18
        Layout.minimumHeight: 38
        spacing: 12
        Label { Layout.fillWidth: true; textFormat: Text.PlainText; text: row.label; color: Theme.text; wrapMode: Text.Wrap }
        UqChangedMark {
            on: Theme.tokens.highlightChanged !== false
            changed: row.key !== "" && String(App.settings[row.key]) !== String(App.defaults[row.key])
            defaultText: row.words(App.defaults[row.key])
            settingName: row.label
            accent: Theme.accent
            radius: Theme.radius
            onPutBack: dlg.set(row.key, String(App.defaults[row.key]))
        }
    }
    component Switch2: Row2 {
        id: sw
        ThemedSwitch {
            checked: App.settings[sw.key] === true
            onToggled: dlg.set(sw.key, checked ? "true" : "false")
            Accessible.name: sw.label
        }
    }
    component Choice: Row2 {
        id: ch
        property var values: []
        property var names: []
        function words(value) {
            return ch.names[ch.values.indexOf(String(value))] ?? String(value);
        }
        ComboBox {
            Layout.preferredWidth: 190
            id: combo
            model: ch.names
            delegate: UqMenuItem {
                required property var modelData
                required property int index
                width: ListView.view ? ListView.view.width : implicitWidth
                text: modelData
                current: combo.currentIndex === index
                highlighted: combo.highlightedIndex === index
            }
            currentIndex: Math.max(0, ch.values.indexOf(String(App.settings[ch.key])))
            onActivated: i => dlg.set(ch.key, ch.values[i])
            Accessible.name: ch.label
        }
    }
}
