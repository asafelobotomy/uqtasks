import QtQuick
import QtQuick.Controls
import Uqtasks

// A menu or drop-down entry that marks a choice as uQ does (UqPick): the row under the pointer
// or the keyboard is seen through, the one in effect (`current`) is solid.
MenuItem {
    id: item
    property bool current: false

    implicitHeight: 30
    leftPadding: 12
    rightPadding: 12
    indicator: null
    arrow: null
    background: UqPick {
        selected: item.current
        hovered: item.highlighted
        usable: item.enabled
    }
    contentItem: Label {
        text: item.text
        color: item.current ? Theme.selectText : Theme.text
        opacity: item.enabled ? 1 : 0.45
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
