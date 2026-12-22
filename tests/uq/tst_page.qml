// uQ Tasks' uQ Settings page against the stub org.uq.settings module and a fake ctx:
//   QT_QPA_PLATFORM=offscreen qmltestrunner -import tests/uq/stub -input tests/uq/tst_page.qml
import QtQuick
import QtTest

Item {
    id: root
    width: 900
    height: 900

    readonly property url pageUrl: Qt.resolvedUrl("../../uq/pages/uqtasks/Page.qml")

    property var answers: ({
                config: { code: 0, output: { settings: [
                            { key: "interval", value: "5" }, { key: "view", value: "apps" },
                            { key: "show_system", value: false }, { key: "cpu_scale", value: "core" },
                            { key: "gpu_per_process", value: true }, { key: "confirm_end", value: true },
                            { key: "sort", value: "cpu" }] } },
                list: { code: 0, output: { groups: [{ kind: "app", name: "Firefox", cpu: 12 },
                                                    { kind: "background", name: "pipewire", cpu: 0.2 }] } },
                "config-set": { code: 0, output: "ok" }
            })

    FakeContext {
        id: fake
        commands: root.answers
    }

    Loader {
        id: loader
        anchors.fill: parent
    }

    function find(item, pred) {
        if (pred(item))
            return item;
        for (let i = 0; i < item.children.length; ++i) {
            const hit = find(item.children[i], pred);
            if (hit)
                return hit;
        }
        if (item.contentItem && item.contentItem !== item) {
            const hit = find(item.contentItem, pred);
            if (hit)
                return hit;
        }
        return null;
    }
    function label(text) { return find(loader.item, i => i.text === text && i.hasOwnProperty("wrapMode")); }
    function row(id) { return find(loader.item, i => i.settingId === id); }
    function button(text) { return find(loader.item, i => i.text === text && i.hasOwnProperty("checkable")); }
    function combo(id) { return find(row(id), i => i.hasOwnProperty("currentIndex") && i.hasOwnProperty("displayText")); }
    function setCall() { return fake.calls.find(c => c[0] === "run" && c[1] === "config-set"); }

    TestCase {
        name: "UqtasksPage"
        when: windowShown

        function init() {
            fake.commands = root.answers;
            fake.calls = [];
            loader.source = "";
            loader.source = root.pageUrl;
            verify(loader.status === Loader.Ready, "the page loads");
            loader.item.ctx = fake.ctx;
        }

        function test_marks_what_was_changed_and_puts_it_back() {
            fake.commands = Object.assign({}, root.answers, { config: { code: 0, output: { settings: [
                            { key: "cpu_scale", value: "core", default: "machine" }] } } });
            fake.calls = [];
            loader.source = "";
            loader.source = root.pageUrl;
            loader.item.ctx = fake.ctx;
            tryVerify(() => loader.item.changedSettings["cpu_scale"] === "Share of the whole machine");
            loader.item.resetSetting("cpu_scale");
            tryVerify(() => fake.calls.some(c => c[1] === "config-set"));
            compare(fake.calls.find(c => c[1] === "config-set")[2], ["cpu_scale", "machine"]);
        }

        function test_reads_and_shows() {
            compare(fake.calls[0], ["watch", "config"]);
            tryCompare(row("open"), "label", "1 app and 1 background process running. Busiest now: Firefox (12% of the processor).");
            tryCompare(row("show_system"), "value", false);
            tryCompare(row("gpu_per_process"), "value", true);
            tryCompare(combo("interval"), "currentIndex", 2);
            compare(combo("cpu_scale").currentIndex, 1);
            compare(combo("view").currentIndex, 0);
        }

        function test_a_switch_sets_the_key() {
            tryCompare(row("show_system"), "value", false);
            row("show_system").chosen(true);
            tryVerify(() => setCall() !== undefined);
            compare(setCall()[2], ["show_system", "true"]);
        }

        function test_a_choice_sets_the_key() {
            tryCompare(combo("view"), "enabled", true);
            combo("view").activated(1);
            tryVerify(() => setCall() !== undefined);
            compare(setCall()[2], ["view", "processes"]);
        }

        function test_open_app() {
            tryVerify(() => button("Open uQ Tasks") !== null);
            button("Open uQ Tasks").clicked();
            tryVerify(() => fake.calls.some(c => c[0] === "openApp" && c[1] === "io.github.asafelobotomy.uqtasks.desktop"));
        }

        function test_failed_change_shows_why() {
            fake.commands = Object.assign({}, fake.commands, { "config-set": { code: 2, error: "exit 2: uqtasks: no such setting" } });
            tryCompare(row("confirm_end"), "value", true);
            row("confirm_end").chosen(false);
            tryVerify(() => label("no such setting") !== null);
        }

        function test_failed_read_shows_error() {
            fake.commands = Object.assign({}, fake.commands, { config: { error: "timed out" } });
            loader.source = "";
            loader.source = root.pageUrl;
            loader.item.ctx = fake.ctx;
            tryCompare(loader.item, "configError", "timed out");
        }
    }
}
