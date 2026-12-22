// Tests for uQ Tasks' uQ Settings page (uq/pages/uqtasks/): logic.js and the manifest.
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "./load-logic.mjs";
import { parseToml } from "./toml-lite.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const pageDir = join(here, "..", "..", "uq", "pages", "uqtasks");
const L = loadLogic(join(pageDir, "logic.js"));
const manifest = parseToml(readFileSync(join(pageDir, "page.toml"), "utf8"));
const qml = readdirSync(pageDir).filter((f) => f.endsWith(".qml"))
  .map((f) => readFileSync(join(pageDir, f), "utf8")).join("\n");

test("manifest: uq_api 2, every command used, every arg pattern anchored", () => {
  assert.equal(manifest.uq_api, 2);
  assert.equal(manifest.id, "uqtasks");
  for (const c of manifest.command) {
    assert.ok(c.argv[0] === "/usr/bin/uqtasks", c.id);
    assert.ok(qml.includes(`"${c.id}"`), `${c.id} is used by the page`);
    for (const a of c.args || [])
      assert.match(a.pattern, /^\^.*\$$/, `${c.id}.${a.name}`);
  }
  for (const s of manifest.setting)
    assert.ok(qml.includes(`settingId: "${s.id}"`) || qml.includes(`key: "${s.id}"`), `setting ${s.id} has a row`);
});

test("manifest: the key pattern names every key the page sets", () => {
  const set = manifest.command.find((c) => c.id === "config-set");
  const key = new RegExp(set.args[0].pattern);
  for (const m of qml.matchAll(/key: "([a-z_]+)"/g))
    assert.ok(key.test(m[1]), m[1]);
});

test("manifest: the value pattern takes what the page sends and nothing else", () => {
  const set = manifest.command.find((c) => c.id === "config-set");
  const value = new RegExp(set.args[1].pattern);
  for (const ok of ["true", "false", ...L.VIEW, ...L.INTERVAL, ...L.CPU_SCALE])
    assert.ok(value.test(ok), ok);
  for (const bad of ["-rf", "3", "on;rm", "apps\n", "~/x"])
    assert.ok(!value.test(bad), bad);
});

test("parseConfig", () => {
  const ok = L.parseConfig({ code: 0, output: { settings: [{ key: "show_system", value: true }, { key: "view", value: "processes" }] } });
  assert.equal(ok.ok, true);
  assert.deepEqual(ok.values, { show_system: true, view: "processes" });
  assert.equal(L.parseConfig({ error: "timed out" }).error, "timed out");
  assert.equal(L.parseConfig({ code: 0, output: {} }).ok, false);
  assert.equal(L.parseConfig({ code: 0, output: null }).ok, false);
});

test("listSummary", () => {
  const groups = [{ kind: "app", name: "Firefox", cpu: 12.4 }, { kind: "background", name: "pipewire", cpu: 0.4 },
                  { kind: "app", name: "kitty", cpu: 0.1 }, "junk"];
  assert.equal(L.listSummary({ code: 0, output: { groups } }),
               "2 apps and 1 background process running. Busiest now: Firefox (12% of the processor).");
  assert.equal(L.listSummary({ code: 0, output: { groups: [{ kind: "app", name: "x", cpu: 0.2 }] } }),
               "1 app and 0 background processes running.");
  assert.equal(L.listSummary({ error: "x" }), "");
  assert.equal(L.listSummary({ code: 0, output: { groups: "no" } }), "");
});

test("choices, switches and failures", () => {
  assert.equal(L.indexOf(L.INTERVAL, 5), 2);
  assert.equal(L.indexOf(L.VIEW, undefined), 0);
  assert.equal(L.VIEW.length, L.VIEW_LABELS.length);
  assert.equal(L.INTERVAL.length, L.INTERVAL_LABELS.length);
  assert.equal(L.CPU_SCALE.length, L.CPU_SCALE_LABELS.length);
  assert.equal(L.boolArg(false), "false");
  assert.equal(L.failure({ code: 2, error: "exit 2: uqtasks: interval is one of 1, 2, 5" }), "interval is one of 1, 2, 5");
  assert.equal(L.failure({ error: "Cancelled", cancelled: true }), "");
  assert.equal(L.failure(null), "No answer from uQ Tasks");
});

test("changed names the default of each row that isn't at it", () => {
  const settings = [
    { key: "cpu_scale", value: "core", default: "machine" },
    { key: "sort", value: "x", default: "y" },
    { key: "other", value: true, default: true },
  ];
  assert.deepEqual({ ...L.changed(settings) }, { cpu_scale: "Share of the whole machine" });
  assert.deepEqual({ ...L.changed([]) }, {});
});
