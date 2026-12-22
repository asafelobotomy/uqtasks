import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

// One of the meters at the top: an icon and name, the reading now, a line under it, and the
// last minute as a small filled graph behind. Coloured by how busy it is.
Rectangle {
    id: card
    property string iconName
    property string label
    property string value
    property string detail
    property real level: 0          // 0 to 100, for the colour
    property var history: []
    readonly property color tint: Theme.heatColor(Logic.heat(level))

    implicitHeight: 92
    radius: Theme.radius
    color: Theme.surface
    border.color: Qt.alpha(Theme.border, 0.6)
    border.width: Theme.borderWidth
    clip: true
    Accessible.role: Accessible.StaticText
    Accessible.name: label + " " + value + (detail ? ", " + detail : "")

    Canvas {
        id: graph
        anchors.fill: parent
        anchors.margins: 1
        opacity: 0.9
        property var points: Logic.padded(card.history, 60)
        onPointsChanged: requestPaint()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        property color tint: card.tint
        onTintChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            const n = points.length;
            if (n < 2)
                return;
            const top = height * 0.42, h = height - top;
            const step = width / (n - 1);
            ctx.beginPath();
            ctx.moveTo(0, height);
            for (let i = 0; i < n; i++)
                ctx.lineTo(i * step, top + h - points[i] / 100 * h);
            ctx.lineTo(width, height);
            ctx.closePath();
            ctx.fillStyle = Qt.alpha(tint, 0.16);
            ctx.fill();
            ctx.beginPath();
            for (let i = 0; i < n; i++) {
                const y = top + h - points[i] / 100 * h;
                if (i === 0)
                    ctx.moveTo(0, y);
                else
                    ctx.lineTo(i * step, y);
            }
            ctx.strokeStyle = Qt.alpha(tint, 0.8);
            ctx.lineWidth = 1.5;
            ctx.stroke();
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 2
        RowLayout {
            spacing: 6
            Impl.IconImage {
                source: card.iconName ? "qrc:/qt/qml/Uqtasks/icons/" + card.iconName + ".svg" : ""
                sourceSize: Qt.size(16, 16)
                color: Theme.textMuted
            }
            Label {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: card.label
                color: Theme.textMuted
                font.pointSize: Theme.smallSize
                elide: Text.ElideRight
            }
        }
        Label {
            textFormat: Text.PlainText
            text: card.value
            color: Theme.text
            font.pointSize: Theme.headingSize
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
        }
        Label {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: card.detail
            color: Theme.textMuted
            font.pointSize: Theme.smallSize
            elide: Text.ElideRight
        }
        Item { Layout.fillHeight: true }
    }
}
