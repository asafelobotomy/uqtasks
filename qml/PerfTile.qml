import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqtasks
import "perf.js" as Perf

// One device in the Performance view's side list: its icon and name, its reading now, and a
// small graph of the last minute. Selected, it is the one the view shows.
ItemDelegate {
    id: tile
    property var d: ({})
    property bool current: false
    property bool scheduler: false

    height: 76
    hoverEnabled: true
    Accessible.role: Accessible.ListItem
    Accessible.name: Perf.title(d, scheduler) + ", " + Perf.line(d)
    background: UqPick {
        id: pick
        radius: Theme.radius
        selected: tile.current
        hovered: tile.hovered
        focused: tile.visualFocus
    }
    contentItem: RowLayout {
        spacing: 10
        Rectangle {
            Layout.preferredWidth: 72
            Layout.preferredHeight: 44
            radius: Theme.radiusInner
            color: Theme.bg
            border.color: Qt.alpha(Theme.border, 0.5)
            clip: true
            PerfGraph {
                anchors.fill: parent
                anchors.margins: 1
                compact: true
                series: tile.d.series
                scaleTop: Perf.graphTop(tile.d.series, tile.d.unit)
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1
            RowLayout {
                spacing: 6
                Impl.IconImage {
                    source: "qrc:/qt/qml/Uqtasks/icons/" + Perf.icon(tile.d) + ".svg"
                    sourceSize: Qt.size(14, 14)
                    color: pick.inkMuted
                }
                Label {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: Perf.title(tile.d, tile.scheduler)
                    color: pick.ink
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
            }
            Label {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: Perf.line(tile.d)
                color: pick.inkMuted
                font.pointSize: Theme.smallSize
                font.features: { "tnum": 1 }
                elide: Text.ElideRight
            }
        }
    }
}
