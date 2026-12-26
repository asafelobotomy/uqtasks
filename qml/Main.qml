import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Uqtasks
import "logic.js" as Logic

ApplicationWindow {
    id: win
    width: 1040
    height: 720
    minimumWidth: 640
    minimumHeight: 420
    visible: true
    title: qsTr("uQ Tasks")
    color: Theme.bg

    // apps, processes or performance; Apps and Processes are the list's two views.
    property string page: App.settings.view === "performance" ? "performance" : (App.tasks.appsView ? "apps" : "processes")
    readonly property bool perf: page === "performance"
    function choose(p) {
        if (p !== "performance")
            App.tasks.appsView = p === "apps";
        page = p;
        if (p === "performance")
            perfView.forceActiveFocus();
        else
            list.view.forceActiveFocus();
    }
    // `uqtasks show`: a process to select in the list, or scdr's scheduler.
    function showWhat(what) {
        if (what === "scheduler") {
            choose("performance");
            perfView.select("pressure");
            return;
        }
        const pid = parseInt(what);
        if (!(pid > 0))
            return;
        top.searchField.text = "";
        choose("apps");
        const key = App.tasks.reveal(pid);
        if (key !== "")
            list.select(key);
        else
            toast.show(qsTr("Process %1 isn't running").arg(pid));
    }

    readonly property var selected: list.selectedKey !== "" && App.tasks.shown >= 0 ? App.tasks.info(list.selectedKey) : ({})
    readonly property bool hasSelection: selected.pid !== undefined

    palette.window: Theme.surface
    palette.windowText: Theme.text
    palette.base: Theme.bg
    palette.alternateBase: Theme.surface
    palette.text: Theme.text
    palette.button: Theme.surfaceAlt
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentText
    palette.light: Theme.overlay
    palette.mid: Theme.border
    palette.dark: Theme.border
    palette.link: Theme.accent
    palette.toolTipBase: Theme.overlay
    palette.toolTipText: Theme.text
    palette.placeholderText: Theme.textMuted
    font.family: Theme.fontUi
    font.pointSize: Theme.bodySize

    // Look at the machine only while the window can be seen.
    Binding { target: App; property: "active"; value: win.visible && win.visibility !== Window.Minimized }

    Connections {
        target: App
        function onRaiseRequested() {
            if (win.visibility === Window.Minimized)
                win.showNormal();
            win.raise();
            win.requestActivate();
        }
        function onEnded(ok, message) { toast.show(message); }
        function onShowRequested(what) { win.showWhat(what); }
    }
    Connections {
        target: App.scdr
        function onPauseFailed(error) {
            if (error !== "cancelled")
                toast.show(qsTr("scdr didn't change: %1").arg(error));
        }
        function onPriorityDone(program, error) {
            if (error === "")
                toast.show(qsTr("Priority for %1 saved").arg(program));
            else if (error !== "cancelled")
                toast.show(qsTr("Couldn't set the priority: %1").arg(error));
        }
    }

    // Ending: ask first unless the settings say not to.
    function endSelected(force) {
        const info = App.tasks.info(list.selectedKey);
        if (info.pid === undefined)
            return;
        if (App.settings.confirm_end === false && info.mine && !info.risk)
            App.endTask(info.pids, force, info.name);
        else
            confirmEnd.ask(info, force);
    }
    function priorityFor(key) {
        const info = App.tasks.info(key);
        if (info.pid !== undefined)
            priority.ask(info);
    }

    Shortcut {
        sequences: [StandardKey.Find]
        onActivated: {
            if (win.perf)
                win.choose("apps");
            top.searchField.forceActiveFocus();
            top.searchField.selectAll();
        }
    }
    Shortcut { sequences: ["Ctrl+,"]; onActivated: settings.open() }
    Shortcut { sequences: ["F1"]; onActivated: keysHelp.open() }
    Shortcut { sequences: [StandardKey.Refresh]; onActivated: App.refresh() }
    Shortcut { sequences: [StandardKey.Quit]; onActivated: Qt.quit() }
    Shortcut { sequences: ["Ctrl+1"]; onActivated: win.choose("apps") }
    Shortcut { sequences: ["Ctrl+2"]; onActivated: win.choose("processes") }
    Shortcut { sequences: ["Ctrl+3"]; onActivated: win.choose("performance") }
    // The list takes the keys from the start, so Up, Down and Delete work without a click.
    Component.onCompleted: {
        const what = App.takeStartShow();
        if (what !== "")
            showWhat(what);
        else
            choose(page);
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TopBar {
            id: top
            Layout.fillWidth: true
            page: win.page
            onSettingsClicked: settings.open()
            onPageChosen: p => win.choose(p)
            searchField.Keys.onDownPressed: { list.view.forceActiveFocus(); list.move(1); }
        }

        MeterRow {
            visible: !win.perf
            Layout.fillWidth: true
            Layout.margins: 12
            Layout.bottomMargin: 4
        }

        PerfView {
            id: perfView
            visible: win.perf
            Layout.fillWidth: true
            Layout.fillHeight: true
            onRevealRequested: pid => win.showWhat(String(pid))
        }

        TaskList {
            id: list
            visible: !win.perf
            Layout.fillWidth: true
            Layout.fillHeight: true
            onMenuRequested: (key, x, y) => rowMenu.popup()
            onEndRequested: force => win.endSelected(force)
        }

        ActionBar {
            visible: !win.perf
            Layout.fillWidth: true
            info: win.selected
            onEnd: force => win.endSelected(force)
            onPriority: win.priorityFor(list.selectedKey)
        }
    }

    Menu {
        id: rowMenu
        UqMenuItem { text: qsTr("End task"); enabled: win.hasSelection; onTriggered: win.endSelected(false) }
        UqMenuItem { text: qsTr("Force end"); enabled: win.hasSelection; onTriggered: win.endSelected(true) }
        MenuSeparator {}
        UqMenuItem {
            text: qsTr("Priority…")
            enabled: win.hasSelection && App.scdr.available
            onTriggered: win.priorityFor(list.selectedKey)
        }
        UqMenuItem {
            text: qsTr("Show or hide its processes")
            enabled: win.selected.type === "group" && win.selected.count > 1
            onTriggered: App.tasks.toggle(list.selectedKey)
        }
        MenuSeparator {}
        UqMenuItem { text: qsTr("Copy process ID"); enabled: win.hasSelection; onTriggered: App.copyText(String(win.selected.pid)) }
        UqMenuItem { text: qsTr("Copy command line"); enabled: !!win.selected.detail; onTriggered: App.copyText(win.selected.detail) }
    }

    ConfirmEnd { id: confirmEnd }
    PriorityDialog { id: priority }
    SettingsDialog { id: settings; onShowKeys: keysHelp.open() }
    KeysHelp { id: keysHelp }
    Toast { id: toast }
}
