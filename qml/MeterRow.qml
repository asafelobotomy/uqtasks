import QtQuick
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

// The machine at a glance: processor, memory and every graphics card there is a
// reading for, each with the last two minutes as a graph.
RowLayout {
    id: meters
    spacing: 10
    readonly property var m: App.meters

    MeterCard {
        Layout.fillWidth: true
        iconName: "cpu"
        label: qsTr("Processor")
        value: meters.m.ready ? Logic.percent(meters.m.cpu) : "–"
        detail: [meters.m.cores.length > 0 ? qsTr("%1 cores").arg(meters.m.cores.length) : "",
                 Logic.temp(meters.m.tempC), qsTr("%1 processes").arg(meters.m.processes)].filter(s => s !== "").join("  ·  ")
        level: meters.m.cpu
        history: meters.m.cpuHistory
    }
    MeterCard {
        Layout.fillWidth: true
        iconName: "memory"
        label: qsTr("Memory")
        readonly property real pct: Logic.share(meters.m.memUsed, meters.m.memTotal)
        value: meters.m.memTotal > 0 ? Logic.percent(pct) : "–"
        detail: meters.m.memTotal > 0 ? qsTr("%1 of %2").arg(Logic.bytes(meters.m.memUsed)).arg(Logic.bytes(meters.m.memTotal))
                    + (meters.m.swapUsed > 0 ? "  ·  " + qsTr("swap %1").arg(Logic.bytes(meters.m.swapUsed)) : "") : ""
        level: pct
        history: meters.m.memHistory
    }
    // A list Qt rebuilds every reading resets its delegates: count the cards, read them by index.
    Repeater {
        model: meters.m.gpus.length
        MeterCard {
            required property int index
            readonly property var gpu: meters.m.gpus[index] || ({})
            Layout.fillWidth: true
            iconName: "gpu"
            label: gpu.name || qsTr("Graphics card")
            value: gpu.asleep ? qsTr("Asleep") : Logic.percent(gpu.busy)
            // The temperature first: with two cards there may not be room for all of it.
            detail: [Logic.temp(gpu.tempC),
                     gpu.vramTotal > 0 ? qsTr("video memory %1 of %2").arg(Logic.bytes(gpu.vramUsed)).arg(Logic.bytes(gpu.vramTotal))
                         : gpu.vramUsed > 0 ? qsTr("video memory %1").arg(Logic.bytes(gpu.vramUsed)) : ""].filter(s => s !== "").join("  ·  ")
            level: gpu.busy || 0
            history: gpu.history || []
        }
    }
}
