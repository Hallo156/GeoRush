"""The editor's change lane: ops all or nothing, conflicts, undo/redo, the canonical form, HTTP.

    python -m unittest discover -s editor/tests -v
Every test works on a copy of data/ in a temporary folder; the repository's files stay untouched.
"""
import contextlib
import io
import json
import os
import shutil
import sys
import tempfile
import threading
import unittest
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
EDITOR = os.path.dirname(HERE)
ROOT = os.path.dirname(EDITOR)
sys.path.insert(0, EDITOR)
import georush_data as gd  # noqa: E402
import server  # noqa: E402


class StoreCase(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="levelwerk_")
        self.data = os.path.join(self.tmp, "data")
        shutil.copytree(os.path.join(ROOT, "data"), self.data, ignore=shutil.ignore_patterns("music", "font", "img"))
        self.store = server.Store(self.data, os.path.join(self.tmp, "history"))

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def read(self, rel):
        with open(os.path.join(self.data, rel), "r", encoding="utf-8") as f:
            return f.read()

    def apply(self, ops, reason="test"):
        return self.store.apply(ops, self.store.current_hash(), reason)


class CanonicalForm(StoreCase):
    def test_every_shipped_file_is_canonical(self):
        # A load-then-save round trip changes no byte, so the editor's writes diff only what changed.
        for rel, text in self.store.texts().items():
            self.assertEqual(gd.dumps(json.loads(text)), text, rel)


class Ops(StoreCase):
    def test_set_cells_changes_one_file_and_only_those_cells(self):
        before = json.loads(self.read("levels/Start.json"))
        res = self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[3, 4, 40], [5, 6, 4]]}])
        self.assertEqual(res["changed"], ["levels/Start.json"])
        after = json.loads(self.read("levels/Start.json"))
        self.assertEqual(after["screens"][0]["grid"][4][3], 40)
        self.assertEqual(after["screens"][0]["grid"][6][5], 4)
        diff = sum(1 for y in range(24) for x in range(24)
                   if after["screens"][0]["grid"][y][x] != before["screens"][0]["grid"][y][x])
        self.assertLessEqual(diff, 2)
        self.assertEqual(gd.dumps(after), self.read("levels/Start.json"))

    def test_a_batch_lands_whole_or_not_at_all(self):
        start = self.store.texts()
        with self.assertRaises(server.OpError) as e:
            self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, 0]]},
                        {"op": "set_cells", "level": "Start", "screen": 0, "cells": [[99, 1, 40]]}])
        self.assertIn("op 2", str(e.exception))
        self.assertEqual(self.store.texts(), start)

    def test_an_old_base_hash_is_a_conflict(self):
        old = self.store.current_hash()
        self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, 0]]}])
        with self.assertRaises(server.Conflict):
            self.store.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[2, 2, 0]]}], old, "late")

    def test_renaming_a_level_follows_it_in_the_campaign(self):
        self.apply([{"op": "rename", "kind": "level", "from": "Key", "to": "TheKey"}])
        self.assertFalse(os.path.exists(os.path.join(self.data, "levels", "Key.json")))
        self.assertEqual(json.loads(self.read("levels/TheKey.json"))["name"], "TheKey")
        camp = json.loads(self.read("campaign.json"))
        self.assertIn("TheKey", camp["modes"]["normal"])
        self.assertNotIn("Key", camp["modes"]["normal"])

    def test_a_level_the_campaign_uses_cannot_simply_go(self):
        with self.assertRaises(server.OpError) as e:
            self.apply([{"op": "delete", "kind": "level", "name": "Key"}])
        self.assertIn("Key", str(e.exception))
        # ...but together with its removal from the campaign it can.
        camp = json.loads(self.read("campaign.json"))
        normal = [n for n in camp["modes"]["normal"] if n != "Key"]
        self.apply([{"op": "set_campaign", "mode": "normal", "levels": normal},
                    {"op": "delete", "kind": "level", "name": "Key"}])
        self.assertFalse(os.path.exists(os.path.join(self.data, "levels", "Key.json")))

    def test_screens_add_move_remove(self):
        self.apply([{"op": "add_screen", "level": "Start", "x": 1, "y": 0}])
        lv = json.loads(self.read("levels/Start.json"))
        self.assertEqual(len(lv["screens"]), 2)
        with self.assertRaises(server.OpError):
            self.apply([{"op": "move_screen", "level": "Start", "screen": 1, "x": 0, "y": 0}])  # on top of screen 0
        self.apply([{"op": "move_screen", "level": "Start", "screen": 1, "x": -1, "y": 0},
                    {"op": "remove_screen", "level": "Start", "screen": 0}])
        lv = json.loads(self.read("levels/Start.json"))
        self.assertEqual([(s["x"], s["y"]) for s in lv["screens"]], [(-1, 0)])
        with self.assertRaises(server.OpError):
            self.apply([{"op": "remove_screen", "level": "Start", "screen": 0}])

    def test_put_writes_a_new_enemy_and_keeps_its_name_and_format(self):
        eye = json.loads(self.read("enemies/Eye.json"))
        eye["name"] = "ignored"
        eye.pop("format")
        self.apply([{"op": "put", "kind": "enemy", "name": "Eye2", "doc": eye}])
        new = json.loads(self.read("enemies/Eye2.json"))
        self.assertEqual(new["name"], "Eye2")
        self.assertEqual(new["format"], "georush-enemy/1")

    def test_put_writes_the_story_canonically_and_undo_takes_it_back(self):
        before = self.read("story.json")
        story = json.loads(before)
        story.pop("format")
        story["entries"].append({"id": "extra", "when": "death", "lines": [{"mood": "ask", "text": "Again?"}]})
        self.apply([{"op": "put", "kind": "story", "doc": story}], "Story: extra")
        text = self.read("story.json")
        self.assertEqual(gd.dumps(json.loads(text)), text)
        self.assertEqual(json.loads(text)["format"], "georush-story/1")
        self.assertEqual(json.loads(text)["entries"][-1]["id"], "extra")
        self.store.undo(self.store.current_hash())
        self.assertEqual(self.read("story.json"), before)

    def test_bad_names_and_shapes_are_refused(self):
        for op in ({"op": "rename", "kind": "level", "from": "Key", "to": "../evil"},
                   {"op": "put", "kind": "level", "name": "X", "doc": {"screens": [{"x": 0, "y": 0, "grid": [[0]]}]}},
                   {"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, True]]},
                   {"op": "nope"}):
            with self.assertRaises(server.OpError, msg=op):
                self.apply([op])

    def test_an_empty_change_writes_no_step(self):
        cell = json.loads(self.read("levels/Start.json"))["screens"][0]["grid"][0][0]
        res = self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[0, 0, cell]]}])
        self.assertEqual(res["changed"], [])
        self.assertIsNone(self.store.state()["history"]["undo"])


class History(StoreCase):
    def test_undo_and_redo_restore_every_byte_and_name_the_step(self):
        start = self.store.texts()
        self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, 0]]}], "Stift in Start")
        self.apply([{"op": "rename", "kind": "level", "from": "Key", "to": "TheKey"}], "Key umbenannt")
        changed = self.store.texts()
        self.assertEqual(self.store.state()["history"]["undo"], "Key umbenannt")
        self.store.undo(self.store.current_hash())
        self.assertEqual(self.store.state()["history"]["redo"], "Key umbenannt")
        self.store.undo(self.store.current_hash())
        self.assertEqual(self.store.texts(), start)
        self.store.redo(self.store.current_hash())
        self.store.redo(self.store.current_hash())
        self.assertEqual(self.store.texts(), changed)
        with self.assertRaises(server.OpError):
            self.store.redo(self.store.current_hash())

    def test_a_new_step_drops_the_redo(self):
        self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, 0]]}], "eins")
        self.store.undo(self.store.current_hash())
        self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[2, 2, 0]]}], "zwei")
        h = self.store.state()["history"]
        self.assertEqual(h["undo"], "zwei")
        self.assertIsNone(h["redo"])

    def test_undo_refuses_a_file_changed_outside(self):
        self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, 0]]}], "Stift")
        lv = json.loads(self.read("levels/Start.json"))
        lv["screens"][0]["grid"][2][2] = 41
        gd.save(os.path.join(self.data, "levels", "Start.json"), lv)
        with self.assertRaises(server.Conflict):
            self.store.undo(self.store.current_hash())

    def test_the_history_outlives_the_server(self):
        was = json.loads(self.read("levels/Start.json"))["screens"][0]["grid"][1][1]
        self.apply([{"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, was + 1]]}], "Stift")
        again = server.Store(self.data, self.store.history)
        self.assertEqual(again.state()["history"]["undo"], "Stift")
        again.undo(again.current_hash())
        self.assertEqual(json.loads(self.read("levels/Start.json"))["screens"][0]["grid"][1][1], was)


class Http(StoreCase):
    def setUp(self):
        super().setUp()
        self.restarts = []
        self.srv, self.store, self.game = server.make_server(self.data, os.path.join(self.tmp, "history"), port=0,
                                                             local_dir=os.path.join(self.tmp, "local"),
                                                             restart=lambda: self.restarts.append(1))
        self.thread = threading.Thread(target=self.srv.serve_forever, daemon=True)
        self.thread.start()
        self.base = f"http://127.0.0.1:{self.srv.server_address[1]}"

    def tearDown(self):
        self.srv.shutdown()
        self.srv.server_close()
        super().tearDown()

    def call(self, path, body=None, headers=None):
        req = urllib.request.Request(self.base + path, data=None if body is None else json.dumps(body).encode(),
                                     headers={"Content-Type": "application/json", **(headers or {})})
        try:
            with urllib.request.urlopen(req, timeout=10) as r:
                return r.status, json.loads(r.read())
        except urllib.error.HTTPError as e:
            return e.code, json.loads(e.read())

    def test_state_ops_conflict_and_undo_over_http(self):
        code, state = self.call("/api/state")
        self.assertEqual(code, 200)
        self.assertIn("Start", state["content"]["levels"])
        self.assertIn("normal", state["content"]["campaign"]["modes"])
        op = {"op": "set_cells", "level": "Start", "screen": 0, "cells": [[1, 1, 0]]}
        code, res = self.call("/api/ops", {"base_hash": state["hash"], "reason": "Stift", "ops": [op]})
        self.assertEqual(code, 200)
        self.assertEqual(res["changed"], ["levels/Start.json"])
        code, res2 = self.call("/api/ops", {"base_hash": state["hash"], "reason": "spät", "ops": [op]})
        self.assertEqual(code, 409)
        self.assertEqual(res2["hash"], res["hash"])
        code, res3 = self.call("/api/undo", {"base_hash": res["hash"]})
        self.assertEqual(code, 200)
        self.assertEqual(res3["hash"], state["hash"])

    def test_foreign_pages_and_plain_forms_are_refused(self):
        code, _ = self.call("/api/ops", {"ops": []}, {"Origin": "http://evil.example"})
        self.assertEqual(code, 403)
        req = urllib.request.Request(self.base + "/api/ops", data=b"ops=1",
                                     headers={"Content-Type": "application/x-www-form-urlencoded"})
        with self.assertRaises(urllib.error.HTTPError) as e:
            urllib.request.urlopen(req, timeout=10)
        self.assertEqual(e.exception.code, 415)

    def test_status_names_the_editor_and_its_process(self):
        code, st = self.call("/api/status")
        self.assertEqual(code, 200)
        self.assertEqual(st["app"], "levelwerk")
        self.assertEqual(st["pid"], os.getpid())
        self.assertFalse(st["code_changed"])

    def test_a_second_start_with_singleton_only_opens_the_page(self):
        # Levelwerk.bat starts with --singleton: a Levelwerk already on the port is reused, nothing new serves.
        port = self.srv.server_address[1]
        self.assertEqual(server.running(f"http://127.0.0.1:{port}/")["app"], "levelwerk")
        done = []
        t = threading.Thread(target=lambda: done.append(server.main(["--singleton", "--port", str(port), "--no-browser",
                                                                     "--data", self.data, "--history", os.path.join(self.tmp, "h2")])),
                             daemon=True)
        with contextlib.redirect_stdout(io.StringIO()):   # its "already runs" line is not a test result
            t.start()
            t.join(10)
        self.assertEqual(done, [0], "the second start should end at once")

    def test_the_layout_of_an_area_is_kept_per_machine(self):
        code, got = self.call("/api/ui/layout")
        self.assertEqual((code, got), (200, {"layouts": {}}))
        lay = {"version": 1, "root": {"group": "g1", "tabs": ["lv-list"], "active": "lv-list"}, "floats": [], "closed": {}}
        code, _ = self.call("/api/ui/layout", {"area": "levels", "layout": lay})
        self.assertEqual(code, 200)
        code, got = self.call("/api/ui/layout")
        self.assertEqual(got["layouts"]["levels"], lay)
        with open(os.path.join(self.tmp, "local", "settings.json"), encoding="utf-8") as f:
            self.assertEqual(json.load(f)["layouts"]["levels"], lay)
        for bad in ({"area": "../x", "layout": lay}, {"area": "levels", "layout": [1]},
                    {"area": "levels", "layout": {"pad": "x" * 70000}}):
            code, _ = self.call("/api/ui/layout", bad)
            self.assertEqual(code, 400, str(bad)[:40])
        code, _ = self.call("/api/ui/layout", {"area": "levels", "layout": None})  # null: back to the start layout
        self.assertEqual(code, 200)
        self.assertNotIn("levels", self.call("/api/ui/layout")[1]["layouts"])

    def test_restart_answers_and_then_restarts(self):
        code, res = self.call("/api/restart", {})
        self.assertEqual(code, 200)
        self.assertTrue(res["restarting"])
        for _ in range(50):
            if self.restarts:
                break
            threading.Event().wait(0.05)
        self.assertEqual(self.restarts, [1])

    def test_a_restart_runs_the_same_command_in_the_same_folder(self):
        # Relative paths (--data build/editor-probe/data) mean the folder the server was started in, not editor/.
        argv = ["server.py", "--data", "build/probe/data", "--singleton", "--port", "8791"]
        args, cwd = server.respawn_command(argv)
        self.assertEqual(cwd, os.getcwd())
        self.assertEqual(args, [sys.executable, os.path.abspath(server.__file__),
                                "--data", "build/probe/data", "--port", "8791", "--no-browser"])
        args, _ = server.respawn_command(["server.py", "--no-browser"])
        self.assertEqual(args.count("--no-browser"), 1)

    def test_a_probe_keeps_its_layouts_apart(self):
        # A probe instance (a copy of the data) passes --local, so it never writes the machine's own settings.
        self.assertEqual(server.parse_args(["--local", "build/probe/local"]).local, "build/probe/local")
        self.assertIsNone(server.parse_args([]).local)

    def test_nothing_on_a_free_port_is_not_a_running_editor(self):
        import socket
        with socket.socket() as s:
            s.bind(("127.0.0.1", 0))
            free = s.getsockname()[1]
        self.assertIsNone(server.running(f"http://127.0.0.1:{free}/"))

    def test_the_page_and_nothing_outside_it_is_served(self):
        with urllib.request.urlopen(self.base + "/", timeout=10) as r:
            self.assertIn(b"Levelwerk", r.read())
        for bad in ("/web/../server.py", "/..%2Fserver.py", "/api/music/..%2F..%2Fcampaign.json"):
            try:
                with urllib.request.urlopen(self.base + bad, timeout=10) as r:
                    self.fail(f"{bad} answered {r.status}")
            except urllib.error.HTTPError as e:
                self.assertEqual(e.code, 404, bad)


if __name__ == "__main__":
    unittest.main()
