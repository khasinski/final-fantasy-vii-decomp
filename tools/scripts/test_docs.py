import unittest
from collections import Counter

from check_docs import Repository, count_problems, problems


class Docs(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.repository = Repository()

    def messages(self, text, name="README.md"):
        return [message for _, message in problems(name, text, self.repository)]

    def test_what_exists(self):
        text = "`BattleInitMain` in `src/PREVIEWS/overlays/battle/battle.c`, `make verify-all`, [style](docs/STYLE.md#naming)"
        self.assertEqual(self.messages(text), [])

    def test_what_is_gone(self):
        # Put together here, because this file is one of the sources that the names are looked for in.
        gone = "Battle" + "InitNothing"
        self.assertEqual(self.messages(f"`{gone}`"), [f"no source has the name {gone}"])
        self.assertEqual(self.messages("`src/PREVIEWS/gone.c`"), ["there is no file src/PREVIEWS/gone.c"])
        self.assertEqual(self.messages("`make verify-nothing`"), ["there is no make verify-nothing"])
        self.assertEqual(self.messages("[a](docs/STYLE.md#gone)"), ["the link docs/STYLE.md#gone leads to no heading"])

    def test_line_numbers(self):
        self.assertEqual(self.messages("`battle.c:12`"), ["battle.c:12: name the function in place of the line"])

    def test_counts(self):
        table = "| Kind | Before | After |\n| Casts, `byte_cast` | 64 | 22 | 64 |"
        self.assertEqual(list(count_problems(table, Counter(byte_cast=22))), [])
        self.assertEqual(list(count_problems(table, Counter(byte_cast=18))), [(2, "byte_cast is 18, not 22")])


if __name__ == "__main__":
    unittest.main()
