// Tests for the window's pure helpers (qml/logic.js).
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "../uq/load-logic.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const L = loadLogic(join(here, "..", "..", "qml", "logic.js"));

test("percent keeps a decimal under 10, so quiet apps don't read 0%", () => {
  assert.equal(L.percent(0), "0%");
  assert.equal(L.percent(0.43), "0.4%");
  assert.equal(L.percent(9.96), "10.0%");
  assert.equal(L.percent(12.6), "13%");
  assert.equal(L.percent(-1), "–");
  assert.equal(L.percent(NaN), "–");
  assert.equal(L.percent("5"), "–");
});

test("bytes and temperatures as uQ's island shows them", () => {
  assert.equal(L.bytes(512), "512 B");
  assert.equal(L.bytes(1536), "1.5 KiB");
  assert.equal(L.bytes(2.5 * 1024 ** 3), "2.5 GiB");
  assert.equal(L.bytes(undefined), "–");
  assert.equal(L.temp(54.4), "54 °C");
  assert.equal(L.temp(null), "");
});

test("heat and share", () => {
  assert.equal(L.heat(10), 0);
  assert.equal(L.heat(40), 1);
  assert.equal(L.heat(95), 2);
  assert.equal(L.heat(undefined), 0);
  assert.equal(L.share(1, 4), 25);
  assert.equal(L.share(5, 4), 100);
  assert.equal(L.share(1, 0), 0);
});

test("the confirm dialog's words", () => {
  const mine = { name: "Firefox", pid: 10, pids: [10, 11, 12], mine: true, risk: "" };
  assert.equal(L.subject(mine), "Firefox (3 processes)");
  assert.equal(L.subject({ name: "", pid: 7, pids: [7] }), "process 7");
  assert.match(L.endText(mine, false), /asked to close/);
  assert.doesNotMatch(L.endText(mine, false), /password/);
  assert.match(L.endText(mine, true), /stops at once/);
  const root = { name: "NetworkManager", pid: 5, pids: [5], mine: false, user: "root", risk: "The network disconnects." };
  const text = L.endText(root, false);
  assert.match(text, /belongs to root/);
  assert.match(text, /network disconnects/);
  assert.equal(L.endText(null, false), "");
});

test("profiles: labels, help and order", () => {
  assert.equal(L.profileLabel("package-manager"), "Package manager");
  assert.equal(L.profileLabel(""), "");
  assert.match(L.profileHelp("indexer"), /^Lowest/);
  assert.equal(L.profileHelp("mine"), "");
  assert.deepEqual(L.orderProfiles(["indexer", "zeta", "audio", "alpha", "", 3, "foreground"]),
                   ["audio", "foreground", "indexer", "alpha", "zeta"]);
  assert.deepEqual(L.orderProfiles(undefined), []);
});

test("states, sorting and graph points", () => {
  assert.equal(L.stateWord("D"), "Waiting on disk");
  assert.equal(L.stateWord("S"), "");
  assert.equal(L.stateWord("constructor"), "");
  assert.equal(L.nextSort("cpu", "memory"), "memory");
  assert.equal(L.nextSort("cpu", ""), "cpu");
  assert.deepEqual(L.padded([50, 150, -3, "x"], 6), [0, 0, 50, 100, 0, 0]);
  assert.equal(L.padded(new Array(80).fill(1), 60).length, 60);
});
