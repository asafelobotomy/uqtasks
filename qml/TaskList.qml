import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

// The list: column headers that sort it, then the rows. Keeps the selection by key and its
// place in the list while the rows update every few seconds.
Item {
    id: list
    property string selectedKey: ""
    readonly property bool showGpu: App.settings.gpu_per_process !== false
    readonly property var columns: ({ cpu: 86, memory: 112, gpu: 78, priority: 150 })
    property alias view: lv
    signal menuRequested(string key, real x, real y)
    signal endRequested(bool force)

    function select(key) {
        selectedKey = key;
        const r = App.tasks.rowOf(key);
        if (r >= 0)
            lv.positionViewAtIndex(r, ListView.Contain);
    }
    // Up or down to the next row that isn't a section title.
    function move(step) {
        let r = App.tasks.rowOf(selectedKey);
        for (let i = 0; i < lv.count; i++) {
            r = r < 0 ? (step > 0 ? 0 : lv.count - 1) : r + step;
            if (r < 0 || r >= lv.count)
                return;
            lv.positionViewAtIndex(r, ListView.Contain);
            const item = lv.itemAtIndex(r);
            if (item && item.type !== "section") {
                selectedKey = item.key;
                return;
            }
        }
    }

    Rectangle {
        id: header
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 36
        color: Theme.bg
        Rectangle {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 1
            color: Theme.border
            opacity: 0.5
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            spacing: 0
            Head { Layout.fillWidth: true; Layout.leftMargin: 62; key: "name"; text: qsTr("Name"); align: Text.AlignLeft }
            Head { Layout.preferredWidth: list.columns.cpu; key: "cpu"; text: qsTr("CPU") }
            Head { Layout.preferredWidth: list.columns.memory; key: "memory"; text: qsTr("Memory") }
            Head { visible: list.showGpu; Layout.preferredWidth: list.columns.gpu; key: "gpu"; text: qsTr("GPU") }
            Head { Layout.preferredWidth: list.columns.priority; key: ""; text: qsTr("Priority"); align: Text.AlignLeft; leftPad: 14 }
        }
    }

    ListView {
        id: lv
        anchors { left: parent.left; right: parent.right; top: header.bottom; bottom: parent.bottom }
        clip: true
        model: App.tasks
        boundsBehavior: Flickable.StopAtBounds
        reuseItems: true
        activeFocusOnTab: true
        // Reached with Tab: something is picked, so it shows where the keyboard is.
        onActiveFocusChanged: if (activeFocus && list.selectedKey === "") list.move(1)
        topMargin: 2
        bottomMargin: 8
        ScrollBar.vertical: UqScrollBar {}
        Accessible.role: Accessible.Table
        Accessible.name: App.tasks.appsView ? qsTr("Apps") : qsTr("Processes")

        // A rebuilt list (an app came or went) keeps the place it was scrolled to.
        property real keepY: 0
        Connections {
            target: App.tasks
            function onAboutToRebuild() { lv.keepY = lv.contentY; }
            function onRebuilt() { Qt.callLater(() => lv.contentY = Math.min(lv.keepY, Math.max(lv.originY, lv.contentHeight - lv.height + lv.originY))); }
        }

        delegate: TaskRow {
            width: lv.width
            selected: key === list.selectedKey
            showGpu: list.showGpu
            showUser: App.tasks.showSystem
            memTotal: App.meters.memTotal
            columns: list.columns
            onClicked: m => {
                list.selectedKey = key;
                lv.forceActiveFocus();
                if (m.button === Qt.RightButton)
                    list.menuRequested(key, m.x, m.y);
            }
            onDoubleClicked: if (expandable) App.tasks.toggle(key)
            onToggled: App.tasks.toggle(key)
        }

        Keys.onUpPressed: list.move(-1)
        Keys.onDownPressed: list.move(1)
        Keys.onDeletePressed: e => list.endRequested((e.modifiers & Qt.ShiftModifier) !== 0)
        Keys.onPressed: e => {
            if (e.key === Qt.Key_Right || e.key === Qt.Key_Left) {
                const r = App.tasks.rowOf(list.selectedKey);
                const it = r >= 0 ? lv.itemAtIndex(r) : null;
                if (it && it.expandable && it.expanded === (e.key === Qt.Key_Left))
                    App.tasks.toggle(list.selectedKey);
                e.accepted = true;
            } else if (e.key === Qt.Key_Menu) {
                list.menuRequested(list.selectedKey, 120, 0);
                e.accepted = true;
            }
        }

        Label {
            anchors.centerIn: parent
            visible: lv.count === 0
            width: parent.width - 48
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: Theme.textMuted
            textFormat: Text.PlainText
            text: App.tasks.search !== "" ? qsTr("Nothing running matches “%1”.").arg(App.tasks.search)
                                          : App.meters.ready ? qsTr("Nothing to show.") : qsTr("Looking…")
        }
    }

    component Head: AbstractButton {
        id: h
        property string key
        property int align: Text.AlignRight
        property int leftPad: 0
        readonly property bool on: key !== "" && App.tasks.sort === key
        implicitHeight: 36
        enabled: key !== ""
        hoverEnabled: true
        focusPolicy: Qt.TabFocus
        Keys.onReturnPressed: click()
        Keys.onEnterPressed: click()
        onClicked: {
            App.tasks.sort = Logic.nextSort(App.tasks.sort, key);
            App.setSetting("sort", App.tasks.sort);
        }
        contentItem: Label {
            textFormat: Text.PlainText
            text: h.text + (h.on && h.key !== "name" ? "  ↓" : h.on ? "  ↑" : "")
            leftPadding: h.leftPad
            rightPadding: h.align === Text.AlignRight ? 10 : 0
            horizontalAlignment: h.align
            verticalAlignment: Text.AlignVCenter
            color: h.on ? Theme.accent : (h.hovered ? Theme.text : Theme.textMuted)
            font.pointSize: Theme.smallSize
            font.weight: h.on ? Font.DemiBold : Font.Normal
        }
        background: Rectangle {
            radius: Theme.radiusInner
            color: "transparent"
            border.color: Theme.accent
            border.width: h.visualFocus ? 2 : 0
        }
    }
}
