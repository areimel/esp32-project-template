import { test } from "node:test";
import assert from "node:assert/strict";
import { splitLineup } from "../src/lib/lineup";

const entries = ["a", "b", "c", "d", "e"].map((id) => ({ id, label: id }));
const ids = (list: { id: string }[]) => list.map((e) => e.id);
const yes = () => true;

test("entries with a 3D device go live, the rest stay flat", () => {
  const { live, flat } = splitLineup(entries, (id) => id === "a" || id === "c", yes);
  assert.deepEqual(ids(live), ["a", "c"]);
  assert.deepEqual(ids(flat), ["b", "d", "e"]);
});

test("at most two live viewers; extras fall back to flat", () => {
  const { live, flat } = splitLineup(entries, yes, yes);
  assert.deepEqual(ids(live), ["a", "b"]);
  assert.deepEqual(ids(flat), ["c", "d", "e"]);
});

test("an opt-out flag and a missing render are honoured", () => {
  const withFlag = [{ id: "a", label: "a", flat: true }, ...entries.slice(1)];
  const { live, flat } = splitLineup(withFlag, yes, (id) => id !== "c");
  assert.deepEqual(ids(live), ["b", "d"]);
  assert.deepEqual(ids(flat), ["a", "e"]);
});

test("no 3D devices registered: everything is flat", () => {
  assert.deepEqual(ids(splitLineup(entries, () => false, yes).live), []);
});
