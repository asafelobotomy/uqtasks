import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic
import "perf.js" as Perf

// One device in full: its name and model, a large graph of the last minute or so with a legend,
// the processor's cores each in a small graph, its details, and for pressure, scdr's state with
// Pause and what scdr is boosting now.
Rectangle {
    id: detail
    property var device: null
    property bool scheduler: false
    property bool eachCore: false
    readonly property var d: device || ({})
    readonly property var state: App.scdr.state
    signal revealRequested(int pid)

    radius: Theme.radius
    color: Theme.surface
    border.color: Qt.alpha(Theme.border, 0.6)
    border.width: Theme.borderWidth

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.margins: 16
        contentHeight: col.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: UqScrollBar {}

        ColumnLayout {
            id: col
            width: flick.width - flick.ScrollBar.vertical.room
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Impl.IconImage {
                    source: "qrc:/qt/qml/Uqtasks/icons/" + Perf.icon(detail.d) + ".svg"
                    sourceSize: Qt.size(22, 22)
                    color: Theme.text
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Label {
                        textFormat: Text.PlainText
                        text: Perf.title(detail.d, detail.scheduler)
                        color: Theme.text
                        font.pointSize: Theme.headingSize
                        font.weight: Font.DemiBold
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text !== ""
                        textFormat: Text.PlainText
                        text: Perf.subtitle(detail.d)
                        color: Theme.textMuted
                        elide: Text.ElideRight
                    }
                }
                PillButton {
                    visible: detail.d.kind === "cpu" && App.performance.coreHistory.length > 1
                    text: detail.eachCore ? qsTr("One graph") : qsTr("Each core")
                    onClicked: detail.eachCore = !detail.eachCore
                }
                PillButton {
                    visible: detail.d.kind === "pressure" && detail.state.paused !== undefined
                    iconName: detail.state.paused ? "play" : "pause"
                    text: detail.state.paused ? qsTr("Resume scdr") : qsTr("Pause scdr")
                    onClicked: App.scdr.setPaused(!detail.state.paused)
                }
            }

            // Legend: each series' colour, name and reading now.
            RowLayout {
                Layout.fillWidth: true
                spacing: 16
                Repeater {
                    model: detail.d.series || []
                    RowLayout {
                        required property var modelData
                        required property int index
                        spacing: 6
                        Rectangle {
                            width: 10; height: 10; radius: 5
                            color: [Theme.accent, Theme.success, Theme.warning][index % 3]
                        }
                        Label {
                            readonly property var last: modelData.values.length ? modelData.values[modelData.values.length - 1] : undefined
                            textFormat: Text.PlainText
                            text: modelData.name + "  " + (detail.d.unit === "rate" ? Perf.rate(last) : Logic.percent(last))
                            color: Theme.text
                            font.features: { "tnum": 1 }
                        }
                    }
                }
                Item { Layout.fillWidth: true }
                Label {
                    textFormat: Text.PlainText
                    text: detail.d.unit === "rate" ? Perf.rate(Perf.graphTop(detail.d.series, "rate")) : "100%"
                    color: Theme.textMuted
                    font.pointSize: Theme.smallSize
                }
            }

            Rectangle {
                visible: !(detail.eachCore && detail.d.kind === "cpu")
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(180, Math.min(320, detail.height * 0.42))
                radius: Theme.radiusInner
                color: Theme.bg
                border.color: Qt.alpha(Theme.border, 0.5)
                clip: true
                PerfGraph {
                    anchors.fill: parent
                    anchors.margins: 1
                    series: detail.d.series || []
                    scaleTop: Perf.graphTop(detail.d.series, detail.d.unit)
                }
            }
            GridLayout {
                id: cores
                visible: detail.eachCore && detail.d.kind === "cpu"
                Layout.fillWidth: true
                columns: Math.max(2, Math.min(8, Math.floor(width / 120)))
                columnSpacing: 6
                rowSpacing: 6
                Repeater {
                    model: cores.visible ? App.performance.coreHistory : []
                    Rectangle {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        Layout.preferredHeight: 64
                        radius: Theme.radiusInner
                        color: Theme.bg
                        border.color: Qt.alpha(Theme.border, 0.5)
                        clip: true
                        PerfGraph {
                            anchors.fill: parent
                            anchors.margins: 1
                            compact: true
                            series: [{ name: "", values: modelData }]
                        }
                        Label {
                            anchors { left: parent.left; top: parent.top; margins: 5 }
                            textFormat: Text.PlainText
                            text: index + "  " + Logic.percent(modelData.length ? modelData[modelData.length - 1] : undefined)
                            color: Theme.textMuted
                            font.pointSize: Theme.smallSize
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Label {
                    textFormat: Text.PlainText
                    text: qsTr("Last %1").arg(Perf.span(60, App.settings.interval))
                    color: Theme.textMuted
                    font.pointSize: Theme.smallSize
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: qsTr("Now")
                    color: Theme.textMuted
                    font.pointSize: Theme.smallSize
                }
            }

            Facts {
                Layout.fillWidth: true
                facts: Perf.facts(detail.d)
            }

            // scdr, with the pressure it reacts to.
            ColumnLayout {
                visible: detail.d.kind === "pressure"
                Layout.fillWidth: true
                spacing: 8
                Label {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: detail.scheduler ? qsTr("scdr")
                                           : qsTr("scdr isn't running. With it, apps get priorities from what you're doing, and this shows what it boosts.")
                    color: detail.scheduler ? Theme.text : Theme.textMuted
                    font.weight: detail.scheduler ? Font.DemiBold : Font.Normal
                    wrapMode: Text.Wrap
                }
                Facts {
                    Layout.fillWidth: true
                    facts: Perf.schedulerFacts(detail.state)
                }
                Label {
                    visible: (detail.state.boosted || []).length > 0
                    text: qsTr("Boosted now")
                    color: Theme.textMuted
                }
                Repeater {
                    model: (detail.state.boosted || []).slice(0, 12)
                    ItemDelegate {
                        required property var modelData
                        Layout.fillWidth: true
                        height: 34
                        // "<" + U+2060: this control would take text that looks like HTML as HTML. (An <img> even crashes it.)
                        text: Perf.boostedLine(modelData).replace(/</g, "<\u2060")
                        onClicked: detail.revealRequested(modelData.pid)
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Show PID %1 in the list").arg(modelData.pid)
                        background: UqPick {
                            radius: Theme.radiusInner
                            hovered: parent.hovered
                            focused: parent.visualFocus
                        }
                    }
                }
            }
        }
    }

    component Facts: GridLayout {
        property var facts: []
        columns: Math.max(1, Math.min(3, Math.floor(width / 220)))
        columnSpacing: 24
        rowSpacing: 10
        Repeater {
            model: parent.facts
            ColumnLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: 0
                Label {
                    textFormat: Text.PlainText
                    text: modelData.label
                    color: Theme.textMuted
                    font.pointSize: Theme.smallSize
                }
                Label {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: modelData.value
                    color: Theme.text
                    font.features: { "tnum": 1 }
                    elide: Text.ElideRight
                }
            }
        }
    }
}
