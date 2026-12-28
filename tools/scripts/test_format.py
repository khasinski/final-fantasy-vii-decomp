import unittest

from format import ranges, sources
from lint import problems


class Format(unittest.TestCase):
    def test_function_fragments(self):
        names = ["src/common/battle/battle_ai.inc", "src/common/field/field_windows.inc",
                 "src/common/battle/camera_opening.inc", "src/retail/kawai.inc"]
        self.assertEqual([path.name for path in sources(names)], ["battle_ai.inc", "field_windows.inc"])

    def test_tables_and_macros_keep_their_layout(self):
        text = """s32 a;
s16 g_Table[] = {
    {1, 2}, // }
    {3, 4},
};
#define TWO(x) \\
    x, \\
    x
void F(void) {
    s32 b[] = {1, 2};
}"""
        self.assertEqual(ranges(text.split("\n")), [[1, 1], [9, 11]])

    def test_a_table_in_a_function(self):
        text = ["void F(void) {", "    s16 a[] = {1, 2};", "    s16 b[] = {", "        1, 2,", "        3, 4,", "    };", "}"]
        self.assertEqual(ranges(text), [[1, 2], [7, 7]])

    def test_a_table_of_an_unnamed_struct(self):
        self.assertEqual(ranges(["static struct {", "    s32 a;", "} s_A = {", "    1,", "};", "u8 g_B;"]), [[6, 6]])

    def test_an_old_function_head(self):
        text = ["static void F(x, y)", "s16 x;", "s16 y;", "{", "    x = y;", "}", "void G(void) {", "}"]
        self.assertEqual(ranges(text), [[5, 8]])

    def test_several_macros_on_a_line(self):
        self.assertEqual(ranges(["SECTION(3); SECTION(12);", "SECTION(4);", "Call(1);"]), [[2, 3]])

    def test_a_table_can_end_on_its_line(self):
        self.assertEqual(ranges(["u8 g_A[] = {1};", "u8 g_B;"]), [[2, 2]])


class Lint(unittest.TestCase):
    def lines(self, name, text):
        return [line for line, _ in problems(name, text)]

    def test_good_source(self):
        text = "typedef struct {\n    u8 a;\n} Pair;\n\n// unsigned int\nstatic s32* MINI_Highway(s32 a) {\n}\n"
        self.assertEqual(self.lines("src/a_b.c", text), [])

    def test_bad_names_and_types(self):
        text = "typedef struct {\n    unsigned short a;\n} pair;\n\nvoid add_one(void) {\n}\n"
        self.assertEqual(sorted(self.lines("src/a.c", text)), [2, 3, 5])
        self.assertEqual(self.lines("src/Bad.c", ""), [1])

    def test_header_needs_a_guard(self):
        self.assertEqual(self.lines("include/a.h", "u8 a;\n"), [1])
        self.assertEqual(self.lines("include/a.h", "#ifndef A_H\n#define A_H\n#endif\n"), [])
        self.assertEqual(self.lines("src/retail/magic/a.h", "u8 a;\n"), [])


if __name__ == "__main__":
    unittest.main()
