// Pure helpers for the window: numbers as text, the heat of a reading, the confirm dialog's
// words. No Qt calls, so Node tests them (tests/gui/logic.test.mjs).
.pragma library

function isNum(v) {
    return typeof v === "number" && isFinite(v);
}

// "12%" (one decimal under 10, so a quiet app reads "0.4%", not "0%"), "–" without a number.
function percent(v) {
    if (!isNum(v) || v < 0)
        return "–";
    if (v === 0)
        return "0%";
    return (v < 10 ? (Math.round(v * 10) / 10).toFixed(1) : String(Math.round(v))) + "%";
}

// "12.3 GiB" from bytes, as uQ's island shows them.
function bytes(n) {
    if (!isNum(n) || n < 0)
        return "–";
    var units = ["B", "KiB", "MiB", "GiB", "TiB"], i = 0;
    while (n >= 1024 && i < units.length - 1) {
        n /= 1024;
        i++;
    }
    return (i === 0 ? n.toFixed(0) : n.toFixed(1)) + " " + units[i];
}

// "54 °C", "" without a reading.
function temp(c) {
    return isNum(c) ? Math.round(c) + " °C" : "";
}

// How hot a reading is, for its colour: 0 calm, 1 busy, 2 very busy. `share` is 0 to 100.
function heat(share) {
    if (!isNum(share))
        return 0;
    return share >= 80 ? 2 : share >= 40 ? 1 : 0;
}

// The share of the whole a row's memory is, 0 to 100, for the cell's bar.
function share(part, whole) {
    if (!isNum(part) || !isNum(whole) || whole <= 0 || part <= 0)
        return 0;
    return Math.min(100, part / whole * 100);
}

// "Firefox and 12 more processes", "Firefox", "process 1234".
function subject(info) {
    if (!info || typeof info !== "object")
        return "";
    var name = typeof info.name === "string" && info.name !== "" ? info.name : "process " + info.pid;
    var n = Array.isArray(info.pids) ? info.pids.length : 1;
    return n > 1 ? name + " (" + n + " processes)" : name;
}

// The confirm dialog's text for ending `info`: what happens, and what's at stake.
function endText(info, force) {
    if (!info || typeof info !== "object")
        return "";
    var lines = [];
    lines.push(force
        ? "It stops at once. Anything not saved in it is lost."
        : "It's asked to close, as if you closed its windows. An app may ask to save first; one that hangs may need Force end.");
    if (info.mine === false)
        lines.push("It belongs to " + (info.user || "another user") + ", so an administrator's password is needed.");
    if (typeof info.risk === "string" && info.risk !== "")
        lines.push(info.risk);
    return lines.join("\n\n");
}

// A profile name as words: "package-manager" -> "Package manager".
function profileLabel(name) {
    if (typeof name !== "string" || name === "")
        return "";
    var s = name.replace(/[-_]+/g, " ");
    return s.charAt(0).toUpperCase() + s.slice(1);
}

// One letter of /proc's state as a word, "" for running and sleeping (the usual).
function stateWord(s) {
    var words = { D: "Waiting on disk", Z: "Ended, not collected", T: "Stopped", t: "Stopped (debugger)", X: "Ending" };
    return Object.prototype.hasOwnProperty.call(words, s) ? words[s] : "";
}

// The column sorted by, and the column header clicked: the new sort.
function nextSort(current, clicked) {
    var ok = ["name", "cpu", "memory", "gpu"];
    return ok.indexOf(clicked) >= 0 ? clicked : current;
}

// The last `n` readings of a history, padded with zeros at the front, for a graph of fixed width.
function padded(history, n) {
    var list = Array.isArray(history) ? history.slice(-n) : [];
    while (list.length < n)
        list.unshift(0);
    return list.map(function (v) { return isNum(v) ? Math.max(0, Math.min(100, v)) : 0; });
}

// What scdr's shipped profiles do, in a line each (its data/scdr.toml); "" for others.
function profileHelp(name) {
    var help = {
        "audio": "Highest: sound servers, so audio never crackles.",
        "compositor": "Very high: the desktop's drawing, so the screen stays smooth.",
        "game": "High: games, with short time slices.",
        "desktop": "Raised: panels, launchers and desktop helpers.",
        "audio-client": "Raised: apps playing sound.",
        "foreground": "Raised: the app you're using.",
        "background": "Lowered: gets less of the processor when it's busy.",
        "session-services": "Lowered: helpers of your session.",
        "system-services": "Lowered: the system's services.",
        "transfer": "Low: downloads and copies; disk last.",
        "package-manager": "Low: updates and installs, so the desktop stays quick.",
        "build": "Low: compilers and builds.",
        "indexer": "Lowest: only runs when nothing else wants the processor."
    };
    return Object.prototype.hasOwnProperty.call(help, name) ? help[name] : "";
}

// The profiles in the order to offer them: the shipped ones from highest to lowest, then any
// others by name.
function orderProfiles(names) {
    var order = ["audio", "compositor", "game", "desktop", "audio-client", "foreground", "background",
                 "session-services", "system-services", "transfer", "package-manager", "build", "indexer"];
    var list = Array.isArray(names) ? names.filter(function (n) { return typeof n === "string" && n !== ""; }) : [];
    return list.slice().sort(function (a, b) {
        var ia = order.indexOf(a), ib = order.indexOf(b);
        if (ia < 0 && ib < 0)
            return a < b ? -1 : a > b ? 1 : 0;
        return (ia < 0 ? 999 : ia) - (ib < 0 ? 999 : ib);
    });
}

// scdr's Explain report for a process, in a few lines: why, the profile chain, what it set
// (and what it would set, when that differs), and any problems. "" without a report.
function explainText(r) {
    if (!r || typeof r !== "object" || r.error)
        return "";
    var lines = [];
    if (typeof r.reason === "string" && r.reason !== "")
        lines.push("Why: " + r.reason);
    var chain = Array.isArray(r.profile_chain) ? r.profile_chain : [];
    if (chain.length > 1)
        lines.push("Profiles: " + chain.map(profileLabel).join(" → "));
    if (typeof r.current === "string" && r.current !== "")
        lines.push("Now: " + r.current);
    if (typeof r.target === "string" && r.target !== "" && r.target !== r.current)
        lines.push("Wanted: " + r.target);
    if (typeof r.unit === "string" && r.unit !== "")
        lines.push("Unit: " + r.unit);
    (Array.isArray(r.errors) ? r.errors : []).forEach(function (e) { lines.push("Problem: " + e); });
    return lines.join("\n");
}
