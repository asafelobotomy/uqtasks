import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqtasks
import "perf.js" as Perf

// The Performance view: every device down the side with a small graph, and the one picked in
// full on the right (PerfDetail). Up and Down move through the list.
FocusScope {
    id: view
    property string selectedId: "cpu"
    readonly property var devices: App.performance.devices
    readonly property bool scheduler: App.scdr.available
    readonly property var current: {
        for (let i = 0; i < devices.length; i++)
            if (devices[i].id === selectedId)
                return devices[i];
        return devices.length > 0 ? devices[0] : null;
    }
    readonly property int currentIndex: current ? devices.findIndex(d => d.id === current.id) : -1
    signal revealRequested(int pid)
    // Keep the chosen tile in sight however it was chosen (keys, a click, `uqtasks show`).
    function keepInSight() {
        if (currentIndex >= 0 && visible)
            rail.positionViewAtIndex(currentIndex, ListView.Contain);
    }
    onCurrentIndexChanged: Qt.callLater(keepInSight)
    onVisibleChanged: Qt.callLater(keepInSight)

    function select(id) {
        selectedId = id;
        rail.forceActiveFocus();
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        ListView {
            id: rail
            Layout.preferredWidth: 270
            Layout.fillHeight: true
            // A count, not the list: the list is new every reading, and a new model would
            // rebuild the tiles and scroll back to the top.
            model: view.devices.length
            spacing: 4
            clip: true
            focus: true
            boundsBehavior: Flickable.StopAtBounds
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Devices")
            ScrollBar.vertical: UqScrollBar {}
            delegate: PerfTile {
                required property int index
                d: view.devices[index] || ({})
                width: rail.width - Math.max(6, rail.ScrollBar.vertical.room)
                current: view.current !== null && d.id === view.current.id
                scheduler: view.scheduler
                onClicked: view.select(d.id)
            }
            function moveBy(n) {
                const list = view.devices;
                let i = list.findIndex(d => view.current && d.id === view.current.id);
                i = Math.max(0, Math.min(list.length - 1, i + n));
                if (list[i])
                    view.selectedId = list[i].id;
            }
            Keys.onUpPressed: moveBy(-1)
            Keys.onDownPressed: moveBy(1)
        }

        PerfDetail {
            Layout.fillWidth: true
            Layout.fillHeight: true
            device: view.current
            scheduler: view.scheduler
            onRevealRequested: pid => view.revealRequested(pid)
        }
    }
}
