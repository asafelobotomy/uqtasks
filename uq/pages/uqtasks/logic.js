.pragma library
.import "uq-page.js" as UqPage
// Pure helpers for uQ Tasks' uQ Settings page: no Qt calls, so tests/uq/logic.test.mjs runs them
// with Node.

/// The choices the page offers, in the order it lists them: what `uqtasks config set` takes and
/// what the person reads.
var VIEW = ["apps", "processes", "performance"];
var VIEW_LABELS = ["Apps, with their processes under them", "Every process in one list", "Performance: graphs of each device"];
var INTERVAL = ["1", "2", "5"];
var INTERVAL_LABELS = ["1 second", "2 seconds", "5 seconds"];
var CPU_SCALE = ["machine", "core"];
var CPU_SCALE_LABELS = ["Share of the whole machine", "Share of one core"];

/// `uqtasks config show --json` -> {ok, values: {key: value}}, or {ok:false, error}.
function parseConfig(result) {
    if (!result || result.error)
        return { ok: false, error: (result && result.error) || "No answer from uQ Tasks" };
    const out = result.output;
    if (!UqPage.isObject(out) || !Array.isArray(out.settings))
        return { ok: false, error: "uQ Tasks gave an answer this page doesn't understand" };
    const values = {};
    for (const s of out.settings)
        if (UqPage.isObject(s) && typeof s.key === "string")
            values[s.key] = s.value;
    return { ok: true, values: values, settings: out.settings };
}

/// `uqtasks list --json` -> "6 apps and 24 background processes. Busiest now: Firefox (12%)."
function listSummary(result) {
    if (!result || result.error || !UqPage.isObject(result.output) || !Array.isArray(result.output.groups))
        return "";
    const groups = result.output.groups.filter(g => UqPage.isObject(g));
    const apps = groups.filter(g => g.kind === "app");
    const bg = groups.filter(g => g.kind === "background");
    let text = UqPage.plural(apps.length, "app", "apps") + " and "
        + UqPage.plural(bg.length, "background process", "background processes") + " running.";
    const top = groups[0];
    if (top && typeof top.cpu === "number" && top.cpu >= 1)
        text += " Busiest now: " + UqPage.clip(top.name, 60) + " (" + Math.round(top.cpu) + "% of the processor).";
    return text;
}

/// The argument `uqtasks config set` gets for a switch.
function boolArg(on) {
    return on ? "true" : "false";
}

/// The index of `value` in `list`, or 0 when it isn't there (the first choice is the default).
function indexOf(list, value) {
    return Math.max(0, list.indexOf(String(value)));
}

/// The first line of what a failed change said, for the row under it.
function failure(result) {
    if (!result)
        return "No answer from uQ Tasks";
    if (UqPage.isCancelled(result))
        return "";
    const e = String(result.error || "");
    const m = e.match(/uqtasks: (.*)/);
    return UqPage.clip((m ? m[1] : e).split("\n")[0]);
}

// The choices as the page names them, and the settings that have no row here.
var WORDS = { view: [VIEW, VIEW_LABELS], interval: [INTERVAL, INTERVAL_LABELS], cpu_scale: [CPU_SCALE, CPU_SCALE_LABELS] };
var ELSEWHERE = ["sort"];

/// The rows of the page that aren't at their default, {key: the default in words}, from the
/// settings `config show` lists: Settings marks them.
function changed(settings) {
    return UqPage.changedFrom((settings || []).filter(s => s && ELSEWHERE.indexOf(s.key) < 0), WORDS);
}

/// The default of `key` as `setKey` takes it.
function defaultArg(settings, key) {
    return UqPage.defaultArg(settings, key);
}
