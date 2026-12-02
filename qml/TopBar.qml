import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import Uqtasks

// The top of the window: Apps, Processes or Performance, the search field (not in
// Performance), and the settings.
Rectangle {
    id: bar
    property alias searchField: search
    property string page: "apps"
    signal settingsClicked()
    signal pageChosen(string page)

    implicitHeight: 52
    color: Theme.surface

    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1
        color: Theme.border
        opacity: 0.6
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 8
        spacing: 10

        // Apps | Processes | Performance: one control in three parts, the chosen one filled.
        Rectangle {
            id: seg
            implicitWidth: segRow.implicitWidth + 6
            implicitHeight: 34
            radius: height / 2
            color: Theme.bg
            border.color: Qt.alpha(Theme.border, 0.6)
            Row {
                id: segRow
                anchors.centerIn: parent
                spacing: 2
                Repeater {
                    model: [{ page: "apps", text: qsTr("Apps"), icon: "apps" }, { page: "processes", text: qsTr("Processes"), icon: "list" },
                            { page: "performance", text: qsTr("Performance"), icon: "performance" }]
                    delegate: AbstractButton {
                        id: segBtn
                        required property var modelData
                        readonly property bool on: bar.page === modelData.page
                        height: 28
                        width: segLabel.implicitWidth + 44
                        hoverEnabled: true
                        focusPolicy: Qt.TabFocus
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: modelData.text
                        Accessible.checked: on
                        onClicked: bar.pageChosen(modelData.page)
                        background: Rectangle {
                            radius: height / 2
                            color: segBtn.on ? Theme.accent : (segBtn.hovered ? Theme.hover : "transparent")
                            border.color: segBtn.visualFocus ? Theme.text : "transparent"
                            Behavior on color { ColorAnimation { duration: Theme.motionFast } }
                        }
                        contentItem: Row {
                            spacing: 6
                            leftPadding: 12
                            Impl.IconImage {
                                anchors.verticalCenter: parent.verticalCenter
                                source: "qrc:/qt/qml/Uqtasks/icons/" + segBtn.modelData.icon + ".svg"
                                sourceSize: Qt.size(16, 16)
                                color: segBtn.on ? Theme.accentText : Theme.textMuted
                            }
                            Label {
                                id: segLabel
                                anchors.verticalCenter: parent.verticalCenter
                                text: segBtn.modelData.text
                                color: segBtn.on ? Theme.accentText : Theme.text
                                font.weight: segBtn.on ? Font.DemiBold : Font.Normal
                            }
                        }
                    }
                }
            }
        }

        Item { Layout.fillWidth: true }

        TextField {
            id: search
            visible: bar.page !== "performance"
            Layout.preferredWidth: Math.min(320, bar.width * 0.4)
            Layout.preferredHeight: 34
            placeholderText: qsTr("Search apps and processes")
            leftPadding: 34
            rightPadding: text ? 30 : 10
            color: Theme.text
            Accessible.name: qsTr("Search")
            onTextChanged: searchDelay.restart()
            Keys.onEscapePressed: text = ""
            background: Rectangle {
                radius: height / 2
                color: Theme.bg
                border.color: search.activeFocus ? Theme.accent : Qt.alpha(Theme.border, 0.6)
            }
            Impl.IconImage {
                anchors { left: parent.left; leftMargin: 11; verticalCenter: parent.verticalCenter }
                source: "qrc:/qt/qml/Uqtasks/icons/search.svg"
                sourceSize: Qt.size(16, 16)
                color: Theme.textMuted
            }
            IconButton {
                anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
                visible: search.text !== ""
                iconName: "close"
                size: 26
                tip: qsTr("Clear")
                onClicked: search.text = ""
            }
            Timer {
                id: searchDelay
                interval: 150
                onTriggered: App.tasks.search = search.text
            }
        }

        IconButton {
            iconName: "settings"
            tip: qsTr("Settings (Ctrl+,)")
            size: 36
            onClicked: bar.settingsClicked()
        }
    }
}
