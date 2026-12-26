import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqtasks

// The list of keyboard shortcuts (F1, or Keyboard shortcuts in the settings). The window's
// Shortcuts in Main.qml are checked against it by tests/gui/keys.test.mjs.
Dialog {
    id: dlg
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: Math.min(560, Overlay.overlay ? Overlay.overlay.width - 40 : 560)
    height: Math.min(640, Overlay.overlay ? Overlay.overlay.height - 40 : 640)
    padding: 0
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: RowLayout {
        Label {
            textFormat: Text.PlainText
            Layout.fillWidth: true
            Layout.margins: 18
            text: qsTr("Keyboard shortcuts")
            font.pointSize: Theme.bodySize + 3
            font.weight: Font.DemiBold
            color: Theme.text
        }
        IconButton { Layout.rightMargin: 10; iconName: "close"; tip: qsTr("Close"); size: 32; onClicked: dlg.close() }
    }
    onOpened: view.forceActiveFocus()

    /// Each group: a title and rows of [keys, what they do]. Keys are separated by two spaces.
    readonly property var groups: [
        { title: qsTr("Views"), rows: [
            ["Ctrl+1  Ctrl+2  Ctrl+3", qsTr("Apps, Processes and Performance")],
            ["Ctrl+F", qsTr("Find a task")],
            ["F5", qsTr("Read everything again now")]] },
        { title: qsTr("In the list"), rows: [
            ["Up  Down", qsTr("Previous and next task")],
            ["Right  Left", qsTr("Open and close a group")],
            ["Delete", qsTr("End the task")],
            ["Shift+Delete", qsTr("End it by force")],
            ["Menu", qsTr("The task's menu")]] },
        { title: qsTr("Window"), rows: [
            ["Ctrl+,", qsTr("Settings")],
            ["F1", qsTr("This list")],
            ["Ctrl+Q", qsTr("Quit")]] }
    ]

    contentItem: UqScrollView {
        id: view
        clip: true
        contentWidth: availableWidth
        Keys.onUpPressed: ScrollBar.vertical.decrease()
        Keys.onDownPressed: ScrollBar.vertical.increase()
        ColumnLayout {
            width: parent.width
            spacing: 2
            Repeater {
                model: dlg.groups
                delegate: ColumnLayout {
                    id: group
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.leftMargin: 18
                    Layout.rightMargin: 18
                    spacing: 2
                    Label {
                        textFormat: Text.PlainText
                        Layout.topMargin: 12
                        Layout.bottomMargin: 4
                        text: group.modelData.title
                        color: Theme.accent
                        font.weight: Font.DemiBold
                    }
                    Repeater {
                        model: group.modelData.rows
                        delegate: RowLayout {
                            id: line
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 6
                            Accessible.role: Accessible.StaticText
                            Accessible.name: line.modelData[1] + ": " + line.modelData[0].replace(/  /g, ", ")
                            Label {
                                textFormat: Text.PlainText
                                Layout.fillWidth: true
                                text: line.modelData[1]
                                color: Theme.text
                                elide: Text.ElideRight
                            }
                            Repeater {
                                model: line.modelData[0].split("  ")
                                delegate: Rectangle {
                                    id: chip
                                    required property string modelData
                                    implicitWidth: key.implicitWidth + 14
                                    implicitHeight: key.implicitHeight + 6
                                    radius: 5
                                    color: Theme.surfaceAlt
                                    border.color: Theme.border
                                    Label {
                                        textFormat: Text.PlainText
                                        id: key
                                        anchors.centerIn: parent
                                        text: chip.modelData
                                        color: Theme.text
                                        font.family: Theme.fontMono
                                        font.pointSize: Theme.bodySize - 1
                                    }
                                }
                            }
                        }
                    }
                }
            }
            Item { implicitHeight: 14 }
        }
    }
}
