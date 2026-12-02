import QtQuick
import Uqtasks
import "logic.js" as Logic
import "perf.js" as Perf

// A device's graph: each series as a line over the last minute or so, the first one filled,
// on a faint grid, scaled to `top` (100 for percentages). `compact` drops the grid for the
// side list's small graphs and the processor's per-core ones.
Canvas {
    id: graph
    property var series: []
    property real scaleTop: 100
    property bool compact: false
    property int samples: 60
    readonly property var colors: [Theme.accent, Theme.success, Theme.warning]

    onSeriesChanged: requestPaint()
    onScaleTopChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onColorsChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d");
        ctx.reset();
        const w = width, h = height;
        if (w < 4 || h < 4)
            return;
        if (!compact) {
            ctx.strokeStyle = Qt.alpha(Theme.border, 0.35);
            ctx.lineWidth = 1;
            for (let i = 1; i < 4; i++) {
                const y = Math.round(h * i / 4) + 0.5;
                ctx.beginPath();
                ctx.moveTo(0, y);
                ctx.lineTo(w, y);
                ctx.stroke();
            }
            for (let i = 1; i < 6; i++) {
                const x = Math.round(w * i / 6) + 0.5;
                ctx.beginPath();
                ctx.moveTo(x, 0);
                ctx.lineTo(x, h);
                ctx.stroke();
            }
        }
        const list = Perf.arr(series);
        const scale = scaleTop > 0 ? scaleTop : 100;
        const step = w / (samples - 1);
        for (let s = list.length - 1; s >= 0; s--) {
            const raw = Perf.arr(list[s] && list[s].values).slice(-samples);
            if (raw.length < 2)
                continue;
            const start = samples - raw.length;
            const yOf = v => h - Math.max(0, Math.min(1, (Logic.isNum(v) ? v : 0) / scale)) * (h - 2) - 1;
            const color = colors[s % colors.length];
            ctx.beginPath();
            for (let i = 0; i < raw.length; i++) {
                const x = (start + i) * step, y = yOf(raw[i]);
                if (i === 0)
                    ctx.moveTo(x, y);
                else
                    ctx.lineTo(x, y);
            }
            ctx.strokeStyle = color;
            ctx.lineWidth = compact ? 1.25 : 2;
            ctx.stroke();
            if (s === 0) {
                ctx.lineTo((samples - 1) * step, h);
                ctx.lineTo(start * step, h);
                ctx.closePath();
                ctx.fillStyle = Qt.alpha(color, compact ? 0.14 : 0.18);
                ctx.fill();
            }
        }
    }
}
