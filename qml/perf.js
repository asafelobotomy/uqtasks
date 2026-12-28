// Pure helpers for the Performance view: each device's title, icon, the line its tile shows, its
// details, and the graph's scale. No Qt calls, so Node tests them (tests/gui/perf.test.mjs).
.pragma library
.import "logic.js" as Logic

// A list from a JS array or a list Qt hands over (which isn't always a real Array).
function arr(x) {
    if (Array.isArray(x))
        return x;
    return x && typeof x === "object" && typeof x.length === "number" ? Array.prototype.slice.call(x) : [];
}

// "1.2 MiB/s", "0 B/s".
function rate(bps) {
    return Logic.isNum(bps) && bps >= 0 ? Logic.bytes(bps) + "/s" : "–";
}

// "3.42 GHz", "800 MHz", "" without a reading.
function clock(mhz) {
    if (!Logic.isNum(mhz) || mhz <= 0)
        return "";
    return mhz >= 1000 ? (mhz / 1000).toFixed(2) + " GHz" : Math.round(mhz) + " MHz";
}

// "3 days 4 h", "4 h 12 min", "12 min", "less than a minute".
function duration(secs) {
    if (!Logic.isNum(secs) || secs < 60)
        return "less than a minute";
    var d = Math.floor(secs / 86400), h = Math.floor(secs % 86400 / 3600), m = Math.floor(secs % 3600 / 60);
    if (d > 0)
        return d + (d === 1 ? " day " : " days ") + h + " h";
    return h > 0 ? h + " h " + m + " min" : m + " min";
}

// The graph's top: 100 for percentages; for rates, a round number above the highest reading
// (1, 2 or 5 times a power of ten), at least 1 MB/s's worth so a quiet line stays low.
function graphTop(series, unit) {
    if (unit !== "rate")
        return 100;
    var max = 0;
    arr(series).forEach(function (s) {
        arr(s && s.values).forEach(function (v) {
            if (Logic.isNum(v) && v > max)
                max = v;
        });
    });
    max = Math.max(max, 1e6);
    var p = Math.pow(10, Math.floor(Math.log10(max)));
    var steps = [1, 2, 5, 10];
    for (var i = 0; i < steps.length; i++)
        if (steps[i] * p >= max)
            return steps[i] * p;
    return 10 * p;
}

function title(d, schedulerRunning) {
    if (!d || typeof d !== "object")
        return "";
    switch (d.kind) {
    case "disk": return "Disk " + d.name;
    case "net": return (d.wireless ? "Wi-Fi" : "Ethernet") + " " + d.name;
    case "pressure": return schedulerRunning ? "Scheduler" : "Pressure";
    default: return d.name || "";
    }
}

function icon(d) {
    var icons = { cpu: "cpu", memory: "memory", disk: "disk", gpu: "gpu", pressure: "priority" };
    if (d && d.kind === "net")
        return d.wireless ? "wifi" : "network";
    return d && icons[d.kind] ? icons[d.kind] : "app";
}

// The tile's reading under its title.
function line(d) {
    if (!d || typeof d !== "object")
        return "";
    switch (d.kind) {
    case "cpu": return [Logic.percent(d.value), clock(d.mhz), Logic.temp(d.tempC)].filter(Boolean).join("  ·  ");
    case "memory": return Logic.bytes(d.used) + " of " + Logic.bytes(d.total) + " (" + Logic.percent(d.value) + ")";
    case "disk": return (d.rotational ? "Hard disk" : "SSD") + "  ·  " + Logic.percent(d.busy);
    case "net": return "↓ " + rate(d.rx) + "  ↑ " + rate(d.tx);
    case "gpu": return d.asleep ? "Asleep" : [Logic.percent(d.value), Logic.temp(d.tempC)].filter(Boolean).join("  ·  ");
    case "pressure": return "Waiting: " + Logic.percent(d.cpu) + " processor";
    default: return "";
    }
}

// The device's name line under the view's heading: the model where there is one.
function subtitle(d) {
    if (!d || typeof d !== "object")
        return "";
    if (d.kind === "disk")
        return [d.model, Logic.bytes(d.size)].filter(function (s) { return s && s !== "–"; }).join("  ·  ");
    if (d.kind === "pressure")
        return "How much of the time something waited, over the last 10 seconds";
    return d.model || "";
}

function fact(label, value) {
    return { label: label, value: value };
}

// The details under the graph, as {label, value}; readings it has none of are left out.
function facts(d) {
    if (!d || typeof d !== "object")
        return [];
    var f = [];
    switch (d.kind) {
    case "cpu":
        f = [fact("Use", Logic.percent(d.value)), fact("Speed", clock(d.mhz)), fact("Cores", d.cores > 0 ? String(d.cores) : ""),
             fact("Processes", String(d.processes)), fact("Threads", String(d.threads)), fact("Up for", duration(d.uptime)),
             fact("Temperature", Logic.temp(d.tempC))];
        break;
    case "memory":
        f = [fact("In use", Logic.bytes(d.used)), fact("Available", Logic.bytes(d.available)), fact("Total", Logic.bytes(d.total)),
             fact("Swap", d.swapTotal > 0 ? Logic.bytes(d.swapUsed) + " of " + Logic.bytes(d.swapTotal) : "")];
        break;
    case "disk":
        f = [fact("Active time", Logic.percent(d.busy)), fact("Read", rate(d.read)), fact("Write", rate(d.write)),
             fact("Capacity", Logic.bytes(d.size)), fact("Type", d.rotational ? "Hard disk" : "SSD"),
             fact("Read since start", Logic.bytes(d.readTotal)), fact("Written since start", Logic.bytes(d.writeTotal))];
        break;
    case "net":
        f = [fact("Download", rate(d.rx)), fact("Upload", rate(d.tx)), fact("Type", d.wireless ? "Wi-Fi" : "Ethernet"),
             fact("Adapter", d.name), fact("Received since start", Logic.bytes(d.rxTotal)), fact("Sent since start", Logic.bytes(d.txTotal))];
        break;
    case "gpu":
        f = [fact("Use", d.asleep ? "Asleep: nothing needs it" : Logic.percent(d.value)),
             fact("Video memory", d.vramTotal > 0 ? Logic.bytes(d.vramUsed) + " of " + Logic.bytes(d.vramTotal)
                                    : d.vramUsed > 0 ? Logic.bytes(d.vramUsed) : ""),
             fact("Temperature", Logic.temp(d.tempC)),
             // A card that keeps no total of its own: only this person's programs can be read.
             fact("Counted from", d.fromClients ? "Your programs" : "")];
        break;
    case "pressure":
        f = [fact("Waiting for the processor", Logic.percent(d.cpu)), fact("Waiting for memory", Logic.percent(d.memory)),
             fact("Waiting for the disk", Logic.percent(d.io))];
        break;
    }
    return f.filter(function (x) { return typeof x.value === "string" && x.value !== "" && x.value !== "–"; });
}

// scdr's State as details: its scheduler, power profile, what it manages, and whether the
// background role is holding apps back. [] without scdr.
function schedulerFacts(state) {
    if (!state || typeof state !== "object" || state.managed === undefined)
        return [];
    var f = [fact("State", state.paused ? "Paused: nothing is changed" : "Running"),
             fact("Scheduler", arr(state.scheduler).join(", ")),
             fact("Power profile", typeof state.power_profile === "string" ? Logic.profileLabel(state.power_profile) : ""),
             fact("Processes with a profile", String(state.managed)),
             fact("Busy-processor mode", state.pressure_active ? "On: apps you aren't using are held back" : "Off")];
    return f.filter(function (x) { return x.value !== ""; });
}

// The x axis's span in words for `samples` readings `interval` seconds apart.
function span(samples, interval) {
    var secs = (Logic.isNum(samples) ? samples : 60) * (Logic.isNum(interval) && interval > 0 ? interval : 2);
    return secs >= 120 ? Math.round(secs / 60) + " minutes" : secs + " seconds";
}

// A process scdr is boosting now, as a line: "firefox · Foreground, the app you're using".
function boostedLine(p) {
    if (!p || typeof p !== "object")
        return "";
    var why = { foreground: "the app you're using", audio: "playing or recording audio", game: "a game" };
    var role = typeof p.role === "string" && why[p.role] ? ", " + why[p.role] : "";
    return (p.name || "process " + p.pid) + "  ·  " + Logic.profileLabel(p.profile) + role;
}
