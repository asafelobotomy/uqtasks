import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

// "End Firefox?" before ending: what ending does, whose it is, and any risk (part of the
// session, sound or network). Return ends it, Esc keeps it running.
Dialog {
    id: dlg
    property var info: ({})
    property bool force: false

    function ask(i, f) {
        info = i;
        force = f;
        open();
    }

    anchors.centerIn: Overlay.overlay
    modal: true
    width: Math.min(480, Overlay.overlay ? Overlay.overlay.width - 40 : 480)
    padding: 20
    title: (force ? qsTr("Force %1 to end?") : qsTr("End %1?")).arg(Logic.subject(info))
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: Label {
        textFormat: Text.PlainText
        text: dlg.title
        padding: 20
        bottomPadding: 0
        font.pointSize: Theme.bodySize + 2
        font.weight: Font.DemiBold
        color: Theme.text
        wrapMode: Text.Wrap
    }
    onOpened: endButton.forceActiveFocus()

    contentItem: ColumnLayout {
        spacing: 16
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: dlg.info.risk ? Theme.text : Theme.textMuted
            textFormat: Text.PlainText
            text: Logic.endText(dlg.info, dlg.force)
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Item { Layout.fillWidth: true }
            PillButton {
                text: qsTr("Keep running")
                onClicked: dlg.close()
            }
            PillButton {
                id: endButton
                primary: true
                danger: true
                text: dlg.force ? qsTr("Force end") : qsTr("End task")
                onClicked: {
                    dlg.close();
                    App.endTask(dlg.info.pids, dlg.force, dlg.info.name);
                }
                Keys.onReturnPressed: clicked()
            }
        }
    }
}
