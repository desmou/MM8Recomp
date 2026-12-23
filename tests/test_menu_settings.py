"""The game's own menu against the launcher and RecompLauncher: every setting in three places, under one name.

The shared launcher's docs/IN_GAME_MENU.md asks a game to check that "the menu's tabs, names and choices equal the
launcher's and recomplauncher.json's, and every string draws in the menu's font". The game program lists its menu
with --list-menu (satrecomp/port/menu.h): MM8_PROGRAM names a built one, and without it these checks are skipped.
This repository's CI builds one and runs them (.github/workflows/ci.yml); here, a developer's build does:

    MM8_PROGRAM=build/megaman8/megaman8.exe python -B -m unittest tests.test_menu_settings
"""
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "release"))
import package  # noqa: E402,F401  (the shared packager with this game's profile)
import recomp_profile  # noqa: E402

PROGRAM = os.environ.get("MM8_PROGRAM", "")

# The rows the menu has that are no setting of the three places. Reset all options is the standard's own (the last row
# of Gameplay). The others are where the menu does not follow the standard yet: docs/LAUNCHER.md, "Not there yet",
# says why. A row that is not here is a setting, and has to be the launcher's and RecompLauncher's too.
MENU_ALONE = [
    ("Gameplay", "Speed"),
    ("Gameplay", "Mute"),
    ("Gameplay", "Set reset point"),
    ("Gameplay", "Go to reset point"),
    ("Gameplay", "Reset all options"),
    ("Display", "CRT picture"),
]
# The command row, as the menu's library names it (the standard's words are Quick save, Quick load: Not there yet)
COMMANDS = ["Back", "Save state", "Load state", "Slot", "Reset game", "Quit game", "Resume"]


def listed():
    """The menu as the program lists it: (tabs, settings, rows of its own, command row, undrawn words)."""
    result = subprocess.run([PROGRAM, "--list-menu"], capture_output=True, text=True, encoding="utf-8", timeout=120)
    if result.returncode != 0:
        raise AssertionError(f"{PROGRAM} --list-menu stopped with {result.returncode}: {result.stderr.strip()[-400:]}")
    tabs, settings, alone, commands, undrawn = [], [], [], [], []
    for line in result.stdout.splitlines():
        kind, *parts = line.split("\t")
        if kind == "tab":
            tabs.append(parts[0])
        elif kind == "setting":
            tab, title, name, default, choices, when = parts
            settings.append({"tab": tab, "title": title, "name": name, "default": default, "next_start": when == "next start",
                             "choices": [tuple(choice.rsplit("=", 1)) for choice in choices.split("|")]})
        elif kind == "only":
            alone.append((parts[0], parts[1]))
        elif kind == "bar":
            commands.append(parts[0])
        elif kind == "font":
            undrawn.append(parts[0])
        else:
            raise AssertionError(f"--list-menu: a line this test does not know: {line!r}")
    return tabs, settings, alone, commands, undrawn


@unittest.skipUnless(PROGRAM, "MM8_PROGRAM names no built game program")
class MenuSettings(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tabs, cls.settings, cls.alone, cls.commands, cls.undrawn = listed()

    def test_the_tabs_are_the_standards_in_its_order(self):
        standard = list(recomp_profile.PAGES)
        self.assertEqual(self.tabs, [tab for tab in standard if tab in self.tabs])
        self.assertEqual(self.tabs[0], "Gameplay")

    def test_every_setting_is_the_launchers(self):
        """The same tab, name, choices in the same order, each kept as the same value, the same default and place."""
        launcher = sorted(recomp_profile.settings(), key=lambda s: (standard_place(s["page"]), s["slot"]))
        self.assertEqual(
            [(s["tab"], s["title"], "features." + s["name"], s["default"], s["choices"]) for s in self.settings],
            [(s["page"].capitalize(), s["label"], s["key"], s["default"], [(c["label"], c["value"]) for c in s["choices"]])
             for s in launcher])
        for setting in launcher:
            self.assertEqual((setting["store"], setting["file"]), ("file", "settings.ini"), setting["label"])

    def test_every_setting_is_recomplaunchers(self):
        """The same tab, name and choices in the same order, after the choice that leaves the setting as it is."""
        manifest = json.loads((ROOT / "recomplauncher.json").read_text(encoding="utf-8"))["settings"]
        for setting in manifest:
            self.assertIn(setting["choices"][0]["label"], ("In-game setting", "Automatic"), setting["label"])
            self.assertEqual(setting["choices"][0]["args"], [], setting["label"])
        by_tab = {tab: [s for s in manifest if s["group"] == tab] for tab in self.tabs}
        self.assertEqual(sum(len(found) for found in by_tab.values()), len(manifest), "a setting on a tab the menu lacks")
        self.assertEqual(
            [(s["tab"], s["title"], [label for label, _ in s["choices"]]) for s in self.settings],
            [(s["group"], s["label"], [c["label"] for c in s["choices"][1:]]) for tab in self.tabs for s in by_tab[tab]])

    def test_a_setting_for_the_next_start_says_so(self):
        """What the game takes only as it starts: the menu says "used when the game next starts" for these alone."""
        self.assertEqual(sorted(s["title"] for s in self.settings if s["next_start"]),
                         ["CRT output", "CRT screen", "Window size"])

    def test_the_menus_own_rows_are_the_known_ones(self):
        self.assertEqual(self.alone, MENU_ALONE)
        gameplay = [title for tab, title in self.alone if tab == "Gameplay"]
        self.assertEqual(gameplay[-1], "Reset all options")

    def test_the_command_row(self):
        self.assertEqual(self.commands, COMMANDS)

    def test_every_word_draws_in_the_menus_font(self):
        self.assertEqual(self.undrawn, [])


def standard_place(page):
    return [tab.lower() for tab in recomp_profile.PAGES].index(page)


if __name__ == "__main__":
    unittest.main()
