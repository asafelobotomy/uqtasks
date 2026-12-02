pragma Singleton
import QtQuick
import Uqtasks

// Every colour, radius, font size and speed the window uses: uQ's shared theme base
// (UqThemeBase.qml, vendored unchanged from uQ's native/uq-consts). On uQ it follows uQ's theme
// and Reduce motion live; elsewhere it is uQ's Graphite palette.
UqThemeBase {
    tokens: App.theme.tokens

    readonly property int rowHeight: Math.round(bodySize * 3.4)
    readonly property int sectionHeight: Math.round(bodySize * 3)
    // A reading's colour by how busy it is (logic.js heat): calm, busy, very busy.
    function heatColor(level) {
        return level >= 2 ? error : level === 1 ? warning : accent;
    }
    readonly property color hover: Qt.alpha(text, dark ? 0.05 : 0.06)
    readonly property color selected: Qt.alpha(accent, 0.18)
}
