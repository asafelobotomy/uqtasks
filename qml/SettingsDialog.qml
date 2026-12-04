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
        IconButton { Layout.rightMargin: 10; iconName: "close"; tip: qsTr("Close"); size: 32; onClicked: dlg.close() }
    }

    function set(key, value) {
        note.text = App.setSetting(key, value);
    }

    contentItem: ScrollView {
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
            Label {
                id: note
                Layout.fillWidth: true
                Layout.margins: 18
                visible: text !== ""
                color: Theme.error
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                Layout.margins: 18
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
        property string label
        Layout.fillWidth: true
        Layout.leftMargin: 18
        Layout.rightMargin: 18
        Layout.minimumHeight: 38
        spacing: 12
        Label { Layout.fillWidth: true; text: parent.label; color: Theme.text; wrapMode: Text.Wrap }
    }
    component Switch2: Row2 {
        id: sw
        property string key
        ThemedSwitch {
            checked: App.settings[sw.key] === true
            onToggled: dlg.set(sw.key, checked ? "true" : "false")
            Accessible.name: sw.label
        }
    }
    component Choice: Row2 {
        id: ch
        property string key
        property var values: []
        property var names: []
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
