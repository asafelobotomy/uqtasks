import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

// One row of the list: a section title (Apps, Background processes, …) or an app or process
// with its processor, memory and graphics use and scdr's priority. Cells tint warmer as they
// get busier.
Item {
    id: row
    required property int index
    required property string type
    required property string key
    required property string name
    required property string detail
    required property string iconName
    required property string user
    required property real cpu
    required property real gpu
    required property real memory
    required property int pid
    required property int count
    required property int depth
    required property bool expanded
    required property bool expandable
    required property bool mine
    required property string procState
    required property string profile
    required property string priorityWhy
    property bool selected: false
    property bool showGpu: true
    property bool showUser: false
    property real memTotal: 1
    property var columns
    signal clicked(var mouse)
    signal doubleClicked()
    signal toggled()

    readonly property bool isSection: type === "section"
    height: isSection ? Theme.sectionHeight : Theme.rowHeight
    Accessible.role: isSection ? Accessible.Heading : Accessible.Row
    Accessible.name: isSection ? name : name + ", processor " + Logic.percent(cpu) + ", memory " + Logic.bytes(memory)

    Label {
        visible: row.isSection
        anchors { left: parent.left; leftMargin: 16; bottom: parent.bottom; bottomMargin: 6 }
        textFormat: Text.PlainText
        text: row.name + "  " + row.count
        color: Theme.accent
        font.weight: Font.DemiBold
        font.pointSize: Theme.smallSize
    }

    UqPick {
        id: pick
        visible: !row.isSection
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        selected: row.selected
        hovered: mouse.containsMouse
    }

// uq-nav: Up/Down pick a row, Left/Right fold it, Delete ends it, Menu opens its menu (TaskList.qml Keys)
    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: !row.isSection
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: m => row.clicked(m)
        onDoubleClicked: row.doubleClicked()
    }

    RowLayout {
        visible: !row.isSection
        anchors.fill: parent
        anchors.leftMargin: 12 + row.depth * 28
        anchors.rightMargin: 12
        spacing: 0

        IconButton {
            Layout.preferredWidth: 26
            iconName: row.expanded ? "chevron-up" : "chevron-down"
            size: 26
            // One Tab stop for the list, not one per row: Left and Right fold the picked row.
            focusPolicy: Qt.NoFocus
            tint: Theme.textMuted
            opacity: row.expandable ? 1 : 0
            enabled: row.expandable
            tip: row.expanded ? qsTr("Hide its processes") : qsTr("Show its %1 processes").arg(row.count)
            onClicked: row.toggled()
        }
        Image {
            Layout.preferredWidth: 22
            Layout.preferredHeight: 22
            Layout.leftMargin: 4
            Layout.rightMargin: 10
            sourceSize: Qt.size(44, 44)
            source: "image://appicon/" + encodeURIComponent(row.type === "group" || row.depth === 0 ? row.iconName : "")
            smooth: true
            opacity: row.depth > 0 ? 0.55 : 1
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 80
            spacing: 0
            Label {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: row.name + (row.type === "group" && row.count > 1 && !row.expanded ? "  (" + row.count + ")" : "")
                color: pick.ink
                elide: Text.ElideRight
                font.weight: row.type === "group" ? Font.Medium : Font.Normal
            }
            Label {
                Layout.fillWidth: true
                visible: text !== ""
                textFormat: Text.PlainText
                text: {
                    const bits = [];
                    if (row.type === "process" || row.count === 1)
                        bits.push("PID " + row.pid);
                    if (row.showUser && row.user)
                        bits.push(row.user);
                    const s = Logic.stateWord(row.procState);
                    if (s)
                        bits.push(s);
                    if (row.detail && row.detail !== row.name)
                        bits.push(row.detail);
                    return bits.join("  ·  ");
                }
                color: pick.inkMuted
                font.pointSize: Theme.smallSize
                elide: Text.ElideRight
            }
        }
        Cell { width: row.columns.cpu; text: Logic.percent(row.cpu); level: row.cpu }
        Cell { width: row.columns.memory; text: Logic.bytes(row.memory); level: Logic.share(row.memory, row.memTotal) * 5 }
        Cell { visible: row.showGpu; width: row.columns.gpu; text: row.gpu > 0 ? Logic.percent(row.gpu) : "–"; level: row.gpu }
        Label {
            Layout.preferredWidth: row.columns.priority
            leftPadding: 14
            textFormat: Text.PlainText
            text: row.profile ? Logic.profileLabel(row.profile) : "–"
            color: row.profile ? pick.ink : pick.inkMuted
            elide: Text.ElideRight
            ToolTip.visible: pmouse.containsMouse && row.profile !== ""
            ToolTip.delay: 500
            ToolTip.text: row.priorityWhy
            MouseArea { id: pmouse; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }
        }
    }

    component Cell: Rectangle {
        id: cell
        property alias text: lbl.text
        property real level: 0
        Layout.preferredWidth: width
        Layout.fillHeight: true
        Layout.topMargin: 3
        Layout.bottomMargin: 3
        radius: Theme.radiusInner
        color: level >= 2 ? Qt.alpha(Theme.heatColor(Logic.heat(level)), 0.06 + Math.min(level, 100) / 100 * 0.22) : "transparent"
        Label {
            id: lbl
            anchors.fill: parent
            anchors.rightMargin: 10
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            color: pick.ink
            font.features: { "tnum": 1 }
        }
    }
}
