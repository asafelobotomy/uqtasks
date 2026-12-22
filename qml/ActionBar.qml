import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

// The bar under the list: what is selected, and what can be done to it (its priority, ending
// it). Delete ends the selected row too, Shift+Delete forces it.
Rectangle {
    id: bar
    property var info: ({})
    readonly property bool has: info.pid !== undefined
    signal end(bool force)
    signal priority()

    implicitHeight: 60
    color: Theme.surface
    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 1
        color: Theme.border
        opacity: 0.6
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 12
        spacing: 8

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0
            Label {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: bar.has ? Logic.subject(bar.info) : qsTr("Select an app or process")
                color: bar.has ? Theme.text : Theme.textMuted
                font.weight: bar.has ? Font.Medium : Font.Normal
                elide: Text.ElideRight
            }
            Label {
                Layout.fillWidth: true
                visible: bar.has
                textFormat: Text.PlainText
                text: {
                    if (!bar.has)
                        return "";
                    const bits = ["PID " + bar.info.pid];
                    if (bar.info.user)
                        bits.push(bar.info.user);
                    if (!App.scdr.available)
                        bits.push(qsTr("scdr isn't running"));
                    else if (bar.info.profile)
                        bits.push(Logic.profileLabel(bar.info.profile) + " (" + bar.info.why + ")");
                    else
                        bits.push(qsTr("normal priority"));
                    return bits.join("  ·  ");
                }
                color: Theme.textMuted
                font.pointSize: Theme.smallSize
                elide: Text.ElideRight
            }
        }
        PillButton {
            iconName: "priority"
            text: qsTr("Priority")
            enabled: bar.has && App.scdr.available && bar.info.canSet === true && !App.scdr.busy
            onClicked: bar.priority()
            ToolTip.visible: hovered && !App.scdr.available
            ToolTip.text: qsTr("Priorities come from scdr, which isn't running")
        }
        PillButton {
            iconName: "force"
            text: qsTr("Force end")
            enabled: bar.has
            onClicked: bar.end(true)
        }
        PillButton {
            iconName: "end"
            primary: true
            danger: true
            text: qsTr("End task")
            enabled: bar.has
            onClicked: bar.end(false)
        }
    }
}
