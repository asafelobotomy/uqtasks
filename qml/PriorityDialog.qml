import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

// A program's priority, set through scdr: let scdr decide (no rule of yours), or one of its
// profiles. Saving writes the same `{profile, name}` rule uQ Settings' Scheduling page does,
// and polkit asks for the password.
Dialog {
    id: dlg
    property var info: ({})
    property string choice: ""
    property string explanation: ""

    function ask(i) {
        info = i;
        choice = i.rule || "";
        explanation = "";
        App.scdr.explain(i.pid);
        open();
    }

    // scdr's own account of this process, under the header.
    Connections {
        target: App.scdr
        function onExplained(pid, report) {
            if (pid === dlg.info.pid)
                dlg.explanation = Logic.explainText(report);
        }
    }

    anchors.centerIn: Overlay.overlay
    modal: true
    width: Math.min(520, Overlay.overlay ? Overlay.overlay.width - 40 : 520)
    height: Math.min(600, Overlay.overlay ? Overlay.overlay.height - 40 : 600)
    padding: 0
    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.border
    }
    header: ColumnLayout {
        spacing: 4
        Label {
            Layout.fillWidth: true
            Layout.margins: 20
            Layout.bottomMargin: 0
            textFormat: Text.PlainText
            text: qsTr("Priority for %1").arg(dlg.info.program || "")
            font.pointSize: Theme.bodySize + 2
            font.weight: Font.DemiBold
            color: Theme.text
            elide: Text.ElideRight
        }
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            textFormat: Text.PlainText
            text: (dlg.info.profile ? qsTr("Now: %1 (%2).").arg(Logic.profileLabel(dlg.info.profile)).arg(dlg.info.why)
                                    : qsTr("Now: normal, scdr changes nothing.")) + " "
                  + qsTr("A profile applies to every process called %1, from now on.").arg(dlg.info.program || "")
            color: Theme.textMuted
            wrapMode: Text.Wrap
        }
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            visible: dlg.explanation !== ""
            textFormat: Text.PlainText
            text: dlg.explanation
            color: Theme.textMuted
            font.pointSize: Theme.smallSize
            font.family: Theme.fontMono
            wrapMode: Text.Wrap
        }
    }

    contentItem: ListView {
        id: options
        clip: true
        topMargin: 10
        bottomMargin: 10
        boundsBehavior: Flickable.StopAtBounds
        model: [""].concat(Logic.orderProfiles(Array.from(App.scdr.profiles)))
        ScrollBar.vertical: UqScrollBar {}
        delegate: AbstractButton {
            id: opt
            required property string modelData
            readonly property bool on: dlg.choice === modelData
            width: options.width - options.ScrollBar.vertical.room
            height: col.implicitHeight + 16
            hoverEnabled: true
            focusPolicy: Qt.TabFocus
            Accessible.role: Accessible.RadioButton
            Accessible.checked: on
            Accessible.name: col.title
            onClicked: dlg.choice = modelData
            background: UqPick {
                id: pick
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                selected: opt.on
                hovered: opt.hovered
                focused: opt.visualFocus
            }
            contentItem: RowLayout {
                spacing: 12
                Rectangle {
                    Layout.leftMargin: 22
                    implicitWidth: 18
                    implicitHeight: 18
                    radius: 9
                    color: "transparent"
                    border.color: opt.on ? pick.ink : Theme.border
                    border.width: 2
                    Rectangle { anchors.centerIn: parent; width: 8; height: 8; radius: 4; color: pick.ink; visible: opt.on }
                }
                ColumnLayout {
                    id: col
                    readonly property string title: opt.modelData === "" ? qsTr("Let scdr decide") : Logic.profileLabel(opt.modelData)
                    Layout.fillWidth: true
                    Layout.rightMargin: 20
                    spacing: 0
                    Label { textFormat: Text.PlainText; text: col.title; color: pick.ink; font.weight: opt.on ? Font.DemiBold : Font.Normal }
                    Label {
                        Layout.fillWidth: true
                        visible: text !== ""
                        textFormat: Text.PlainText
                        text: opt.modelData === "" ? qsTr("No rule of yours: scdr's own rules and the app you're using decide.")
                                                   : Logic.profileHelp(opt.modelData)
                        color: pick.inkMuted
                        font.pointSize: Theme.smallSize
                        wrapMode: Text.Wrap
                    }
                }
            }
        }
    }

    footer: RowLayout {
        spacing: 8
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.bottomMargin: 16
            text: qsTr("Saving asks for your password.")
            color: Theme.textMuted
            font.pointSize: Theme.smallSize
        }
        PillButton {
            Layout.bottomMargin: 16
            text: qsTr("Cancel")
            onClicked: dlg.close()
        }
        PillButton {
            Layout.bottomMargin: 16
            Layout.rightMargin: 20
            primary: true
            text: qsTr("Save")
            enabled: dlg.choice !== (dlg.info.rule || "") && !App.scdr.busy
            onClicked: {
                App.scdr.setPriority(dlg.info.program, dlg.choice);
                dlg.close();
            }
        }
    }
}
