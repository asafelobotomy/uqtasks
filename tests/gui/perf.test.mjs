// Tests for the Performance view's helpers (qml/perf.js) and scdr's Explain text (qml/logic.js).
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "../uq/load-logic.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const P = loadLogic(join(here, "..", "..", "qml", "perf.js"));
const L = loadLogic(join(here, "..", "..", "qml", "logic.js"));

test("rates, clocks and durations read as words", () => {
  assert.equal(P.rate(0), "0 B/s");
  assert.equal(P.rate(1536), "1.5 KiB/s");
  assert.equal(P.rate(-1), "–");
  assert.equal(P.clock(3420), "3.42 GHz");
  assert.equal(P.clock(800), "800 MHz");
  assert.equal(P.clock(undefined), "");
  assert.equal(P.duration(30), "less than a minute");
  assert.equal(P.duration(12 * 60), "12 min");
  assert.equal(P.duration(4 * 3600 + 12 * 60), "4 h 12 min");
  assert.equal(P.duration(86400 + 3 * 3600), "1 day 3 h");
});

test("a rate graph's top is a round number over the highest reading", () => {
  assert.equal(P.graphTop([{ values: [10, 20] }], "percent"), 100);
  assert.equal(P.graphTop([{ values: [0, 10] }], "rate"), 1e6);
  assert.equal(P.graphTop([{ values: [1.3e6] }, { values: [4e5] }], "rate"), 2e6);
  assert.equal(P.graphTop([{ values: [6e7] }], "rate"), 1e8);
  assert.equal(P.graphTop(undefined, "rate"), 1e6);
  // Lists Qt hands over that aren't real arrays still count.
  assert.equal(P.graphTop({ length: 1, 0: { values: { length: 1, 0: 3e6 } } }, "rate"), 5e6);
});

test("devices get titles, icons and a line for their tile", () => {
  assert.equal(P.title({ kind: "disk", name: "nvme0n1" }), "Disk nvme0n1");
  assert.equal(P.title({ kind: "net", name: "wlan0", wireless: true }), "Wi-Fi wlan0");
  assert.equal(P.title({ kind: "pressure" }, true), "Scheduler");
  assert.equal(P.title({ kind: "pressure" }, false), "Pressure");
  assert.equal(P.icon({ kind: "net", wireless: false }), "network");
  assert.equal(P.icon({ kind: "disk" }), "disk");
  assert.equal(P.line({ kind: "cpu", value: 23, mhz: 3400, tempC: 51.4 }), "23%  ·  3.40 GHz  ·  51 °C");
  assert.equal(P.line({ kind: "net", rx: 2048, tx: 0 }), "↓ 2.0 KiB/s  ↑ 0 B/s");
  assert.equal(P.subtitle({ kind: "disk", model: "Samsung 990", size: 1024 ** 4 }), "Samsung 990  ·  1.0 TiB");
});

test("details leave out readings there are none of", () => {
  const cpu = P.facts({ kind: "cpu", value: 12, cores: 8, processes: 300, threads: 2000, uptime: 3600 });
  assert.deepEqual(cpu.map((f) => f.label), ["Use", "Cores", "Processes", "Threads", "Up for"]);
  const mem = P.facts({ kind: "memory", used: 1024, available: 2048, total: 4096, swapTotal: 0 });
  assert.deepEqual(mem.map((f) => f.label), ["In use", "Available", "Total"]);
  assert.deepEqual(P.facts(null), []);
});

test("scdr's state and what it boosts, in words", () => {
  assert.deepEqual(P.schedulerFacts({}), []);
  const f = P.schedulerFacts({ paused: false, managed: 6, scheduler: ["scx_bpfland"], power_profile: "power-saver", pressure_active: true });
  assert.deepEqual(f.map((x) => x.value), ["Running", "scx_bpfland", "Power saver", "6", "On: apps you aren't using are held back"]);
  assert.equal(P.boostedLine({ pid: 5, name: "firefox", profile: "foreground", role: "foreground" }), "firefox  ·  Foreground, the app you're using");
  assert.equal(P.boostedLine({ pid: 5, profile: "audio-client" }), "process 5  ·  Audio client");
  assert.equal(P.span(60, 2), "2 minutes");
  assert.equal(P.span(60, 1), "60 seconds");
});

test("Explain reads as a few lines", () => {
  assert.equal(L.explainText({ error: "x" }), "");
  assert.equal(L.explainText({ reason: "rule #2", profile_chain: ["game", "default"], current: "nice -5", target: "nice -5", errors: ["no cgroup"] }),
    "Why: rule #2\nProfiles: Game → Default\nNow: nice -5\nProblem: no cgroup");
  assert.equal(L.explainText({ current: "nice 0", target: "nice -5" }), "Now: nice 0\nWanted: nice -5");
});
