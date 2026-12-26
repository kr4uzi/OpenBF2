"""Replies of the bulk stage: where a block applies, why one does not, and function bodies across conditions."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock

from recon import bulk, bulk_build, bulk_lines, bulk_marks, bulk_parts, bulk_rules, bulk_work


def reply(*blocks, name='a.cpp'):
    """The text of a reply with (search, replace) blocks for one file."""
    return ''.join(f'FILE: {name}\n<<<<<<< SEARCH\n{old}=======\n{new}>>>>>>> REPLACE\n\n' for old, new in blocks)


# Game/Objects/Game/Kit.cpp of the corpus, shortened. A reply cut its first block after
# `findTemplateChildsOfType(`, where the line goes on.
KIT = ('namespace world {\n\nnamespace {\n\n \n \n'
       'void findTemplateChildsOfType(std::vector<BundleTemplate::TemplateInfo*>& children,\n'
       '                             unsigned int classId)\n{\n}\n\n}\n\n'
       'float Kit::updateAbility()\n{\n    return m_currentAbility+m_rate;\n}\n\n}\n')
KIT_REPLY = reply(
    ('namespace world {\n\nnamespace {\n\n \n \nvoid findTemplateChildsOfType(\n',
     'namespace world {\n\nKit::Kit(const KitTemplate* objectTemplate)\n    : Item(objectTemplate)\n{\n}\n\n'
     'namespace {\n\n \n \nvoid findTemplateChildsOfType(\n'),
    ('    return m_currentAbility+m_rate;\n', '    return m_rate+m_currentAbility;\n'))
# Game/GameEvents/EndOfRoundEvent.cpp: the cut line is the start of a comment which goes on.
ROUND = ('    m_victoryType = victoryType;\n\n    if (!stream->hasError())\n        return true;\n'
         '    stream->clearError();\n    return false;\n} \n'
         '/* RECON_SIMILAR 33:28816 -> 33:61851 dice::hfe::MedalEvent::serialize(dice::hfe::io::BitStream*) '
         '[53/65] */\n'
         'bool EndOfRoundEvent::serialize(io::BitStream* stream)\n{\n    return true;\n}\n')
ROUND_REPLY = reply(
    ('    m_victoryType = victoryType;\n\n    if (!stream->hasError())\n        return true;\n'
     '    stream->clearError();\n    return false;\n} \n/* RECON_SIMILAR 33:28816\n',
     '    m_victoryType = victoryType;\n\n    if (stream->hasError())\n    {\n        stream->clearError();\n'
     '        return false;\n    }\n    return true;\n} \n/* RECON_SIMILAR 33:28816\n'))
# Physics/GeomUtil.cpp: a cut last line, and a line which occurs once as a whole and twice inside deeper lines.
GEOM = ('    ((float)(x)); ((float)(y)); ((float)(z));\n'
        '    const auto accumulate=[](float first,float second,float third) {\n'
        '        return third+second+first;\n'
        '    };\n'
        '    const float a00=accumulate(((dx)*(dx)),((dy)*(dy)),((dz)*(dz)));\n'
        '    if (determinant >= 0.001f)\n    {\n'
        '        b1 = otherProduct();\n'
        '        const DistanceScalar sNumerator = a01 * b1 - a11 * b0;\n'
        '    }\n'
        '    {\n        {\n                b1 = otherProduct();\n        }\n    }\n'
        '    {\n        {\n                b1 = otherProduct();\n        }\n    }\n')
GEOM_REPLY = reply(
    ('    const auto accumulate=[](float first,float second,float third) {\n'
     '        return third+second+first;\n    };\n    const float a00=accumulate(\n',
     '    const float a00=accumulate(\n'),
    ('        b1 = otherProduct();\n',
     '#if DEDICATED && !defined(_MSC_VER)\n        b1 = -((z * ez) + ((y * ey) + (ex * x)));\n#else\n'
     '        b1 = -dot(difference, direction1);\n#endif\n'),
    name='Physics/GeomUtil.cpp')


class Places(unittest.TestCase):
    """bulk.resolve: the exact-once rule, a cut last line and the start of a line, and nothing else."""

    def resolved(self, text, answer, name='a.cpp'):
        changes = bulk_work.parse(answer)
        rows = bulk.resolve(SimpleNamespace(text={name: text}.get), changes)[name]
        return changes[name], rows

    def assertStored(self, text, rows, expected):
        """The resolved blocks apply by the exact-once rule of the replay alone and give the expected file."""
        for row in rows:
            self.assertEqual(text.count(row['old']), 1)
            text = text.replace(row['old'], row['new'])
        self.assertEqual(text, expected)

    def test_a_cut_last_line_applies_and_the_rest_of_the_line_stays(self):
        blocks, rows = self.resolved(KIT, KIT_REPLY)
        self.assertEqual(rows[0], dict(old=blocks[0]['old'][:-1], new=blocks[0]['new'][:-1]))
        # The other block applies by the exact-once rule and stays as it is.
        self.assertIs(rows[1], blocks[1])
        constructor = 'Kit::Kit(const KitTemplate* objectTemplate)\n    : Item(objectTemplate)\n{\n}\n\n'
        expected = (KIT.replace('namespace world {\n\n', 'namespace world {\n\n'+constructor, 1)
                    .replace('m_currentAbility+m_rate', 'm_rate+m_currentAbility'))
        self.assertStored(KIT, rows, expected)
        self.assertIn('void findTemplateChildsOfType(std::vector<BundleTemplate::TemplateInfo*>& children,\n', expected)
        self.assertEqual(bulk.apply(KIT, rows), (expected, []))
        # The replay of stored edits keeps the exact-once rule alone.
        self.assertEqual(bulk.apply(KIT, blocks)[1], [blocks[0]])
        _, rows = self.resolved(ROUND, ROUND_REPLY)
        after, stale = bulk.apply(ROUND, rows)
        self.assertEqual(stale, [])
        self.assertIn('    }\n    return true;\n} \n/* RECON_SIMILAR 33:28816 -> 33:61851 dice::hfe::MedalEvent', after)

    def test_a_text_which_begins_a_line_once_applies_there(self):
        blocks, rows = self.resolved(GEOM, GEOM_REPLY, 'Physics/GeomUtil.cpp')
        self.assertEqual(GEOM.count(blocks[1]['old']), 3)
        self.assertEqual(rows[1], dict(old='    {\n'+blocks[1]['old'], new='    {\n'+blocks[1]['new']))
        expected = (GEOM.replace('    const auto accumulate=[](float first,float second,float third) {\n'
                                 '        return third+second+first;\n    };\n', '')
                    .replace('    {\n        b1 = otherProduct();\n', '    {\n'+blocks[1]['new']))
        self.assertStored(GEOM, rows, expected)
        self.assertEqual(expected.count('                b1 = otherProduct();\n'), 2)
        # At the start of the file the text grows by the lines after it.
        text = 'int a;\nint b;\nint c; // int a;\nint d;\n'
        _, rows = self.resolved(text, reply(('int a;\n', 'int e;\n')))
        self.assertEqual(rows, [dict(old='int a;\nint b;\n', new='int e;\nint b;\n')])
        self.assertStored(text, rows, 'int e;\nint b;\nint c; // int a;\nint d;\n')

    def test_the_rules_take_no_other_place(self):
        text = ('ActiveTrigger* get(int type)\n{\n    return manager() ? manager()->trigger(type) : 0;\n}\n'
                '    x = f(a,\n    x = f(b,\n    y(1);\n    z(2);   \n    w(3);\n\tv(4);\n')
        for old, new in (
                # A piece inside a line, with the same or another last line.
                ('manager()->trigger(\n', 'manager()->find(\n'),
                ('manager()->trigger(\n', 'other();\nmanager()->trigger(\n'),
                # A cut line which begins two lines, and one without code.
                ('    x = f(\n', 'g();\n    x = f(\n'), ('    y(1);\n\n', '    y(9);\n\n'),
                # White space: other indentation, blanks inside a line.
                ('    v(4);\n', 'u();\n    v(4);\n'), ('    z (2);\n', '    z(5);\n'),
                # Two lines begin with the text.
                ('    x = f(', 'g();\n    x = f('),
                # The replacement ends with another line than the cut text.
                ('    y(1);\n    z(\n', '    y(1);\n    q(\n'),
                # Without a line break no blanks before one are left out.
                ('    z(2);  w', '    z(5);')):
            row = dict(old=old, new=new)
            self.assertIs(bulk.resolve(SimpleNamespace(text={'a.cpp': text}.get), {'a.cpp': [row]})['a.cpp'][0], row)

    def test_blanks_before_a_line_break_do_not_keep_a_block_from_its_place(self):
        text = ('struct Event\n{\n    virtual ~Event() {}      \n    int id;\t\n};\n'
                'struct Other\n{\n    virtual ~Other() {}\n    int id;  \n};\n')
        # The reply left the blanks out, in one line and in two, also from a piece which begins inside its line.
        for old, new, expected in (
                ('    virtual ~Event() {}\n', '    virtual ~Event();\n',
                 text.replace('    virtual ~Event() {}      \n', '    virtual ~Event();\n')),
                ('    virtual ~Event() {}\n    int id;\n', '    virtual ~Event();\n    int id;\n',
                 text.replace('    virtual ~Event() {}      \n    int id;\t\n', '    virtual ~Event();\n    int id;\n')),
                ('~Event() {}\n', '~Event();\n', text.replace('~Event() {}      \n', '~Event();\n'))):
            rows = bulk.resolve(SimpleNamespace(text={'a.h': text}.get), {'a.h': [dict(old=old, new=new)]})['a.h']
            self.assertEqual(text.count(old), 0)
            self.assertStored(text, rows, expected)
        # A text which the file holds twice apart from such blanks has no place, nor has one of blanks alone.
        for old in ('    int id;\n};\n', '  \n'):
            row = dict(old=old, new='x\n')
            self.assertIs(bulk.resolve(SimpleNamespace(text={'a.h': text}.get), {'a.h': [row]})['a.h'][0], row)
        # The file holds no blanks where the reply wrote some: the other direction is the same rule.
        row = dict(old='    virtual ~Other() {}   \n', new='    virtual ~Other();\n')
        rows = bulk.resolve(SimpleNamespace(text={'a.h': text}.get), {'a.h': [row]})['a.h']
        self.assertStored(text, rows, text.replace('    virtual ~Other() {}\n', '    virtual ~Other();\n'))

    def test_blocks_apply_in_order_and_unknown_or_refused_files_stay(self):
        text = 'a();\nb();\n'
        first, second = dict(old='b();\n', new='b();\nxa();\n'), dict(old='a();\n', new='c();\n')
        # The first block makes the text of the second occur twice, once at the start of a line.
        rows = bulk.resolve(SimpleNamespace(text={'a.cpp': text}.get), {'a.cpp': [first, second]})['a.cpp']
        self.assertIs(rows[0], first)
        self.assertEqual(rows[1], dict(old='a();\nb();\n', new='c();\nb();\n'))
        self.assertEqual(bulk.apply(text, rows), ('c();\nb();\nxa();\n', []))
        changes = {'dice/hfe/MathUtils.cpp': [second], '../a.cpp': [second], 'a.txt': [second]}
        self.assertEqual(bulk.resolve(SimpleNamespace(text={}.get), changes), changes)
        # A file which the trial refuses keeps its blocks, also where the corpus holds it.
        landed = next(iter(bulk._LANDED))
        rows = bulk.resolve(SimpleNamespace(text={landed: text}.get), {landed: [first, second]})[landed]
        self.assertIs(rows[1], second)


class Verdicts(unittest.TestCase):
    """A block which does not apply says why, in the form which the retry without it reads."""

    def setUp(self):
        self.area = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.corpus = SimpleNamespace(text={'a.cpp': 'int f()\n{\n    return 1;\n}\n'}.get, printed={})

    def failed(self, changes):
        files, failed = bulk.overlay(self.corpus, changes, self.area)
        return failed

    def test_a_file_which_the_tree_does_not_hold_is_named(self):
        block = dict(old='void rotateXZ(const Vec3& v, Vec3& out, float angle)\n', new='void rotateXZ()\n')
        changes = {'dice/hfe/MathUtils.cpp': [block], 'a.cpp': [dict(old='    return 1;\n', new='    return 2;\n')]}
        failed = self.failed(changes)
        self.assertEqual(failed, ['dice/hfe/MathUtils.cpp: the sources of the tree have no file of this name'])
        detail = 'edit does not apply: '+'; '.join(failed)
        self.assertEqual(bulk_parts.fault(self.corpus, changes, detail, lambda name: []), [block])
        self.assertEqual(bulk_parts.without(changes, [block]), {'a.cpp': changes['a.cpp']})

    def test_a_count_is_that_of_the_text_which_the_block_meets(self):
        once = dict(old='    return 1;\n', new='    return 2;\n')
        self.assertEqual(self.failed({'a.cpp': [once, dict(once)]}),
                         ['a.cpp: this SEARCH text occurs 0 times after the blocks before it: return 1;'])
        self.assertEqual(self.failed({'a.cpp': [dict(old='}\n', new='}\n}\n'), dict(old='}\n', new='')]}),
                         ['a.cpp: this SEARCH text occurs 2 times after the blocks before it: }'])
        self.assertEqual(self.failed({'a.cpp': [dict(old='int g()\n', new='')]}),
                         ['a.cpp: this SEARCH text occurs 0 times: int g()'])

    def test_an_empty_search_text_creates_a_file_and_changes_none(self):
        self.assertEqual(self.failed({'a.cpp': [dict(old='', new='int g();\n')]}),
                         ['a.cpp: an empty SEARCH text only creates a file, and this file exists'])
        # The trial writes a new file. The rules for replies refuse one which no unit of the job reads.
        files, failed = bulk.overlay(self.corpus, {'A/New.h': [dict(old='', new='int added();\n')]}, self.area)
        self.assertEqual((failed, files['src/A/New.h'].read_text()), ([], '#line 1 "A/New.h"\nint added();\n'))


class Branches(unittest.TestCase):
    """Function bodies when the branches of a condition open braces of their own."""

    # Game/GameLogic/Player.cpp, shortened: each branch opens two blocks which close after #endif.
    PLAYER = ('void Player::handleFrameUpdate(float deltaTime)\n{\n    m_fov -= deltaTime;\n'
              '#if !DEDICATED\n    if (local)\n    {\n        if (camera && !shown)\n        {\n'
              '#else\n    if (local)\n    {\n        if (camera)\n        {\n'
              '#endif\n            zoom();\n        }\n    }\n}\n\n'
              '#if !DEDICATED\nvoid Player::setGasMaskHudItem(bool enabled)\n{\n    hud(enabled);\n}\n'
              '#else\nvoid Player::setGasMaskHudItem(bool  )\n{\n}\n#endif\n\n'
              'float Player::getCrossHairFadeValue() const\n{\n    return m_fade;\n}\n')

    def test_bodies_after_unbalanced_branches_are_listed(self):
        found = bulk_lines.functions(self.PLAYER)
        self.assertEqual([(first, last, header) for first, last, header in found],
                         [(0, 17, 'void Player::handleFrameUpdate(float deltaTime)'),
                          (20, 23, 'void Player::setGasMaskHudItem(bool enabled)'),
                          (25, 27, 'void Player::setGasMaskHudItem(bool  )'),
                          (30, 33, 'float Player::getCrossHairFadeValue() const')])
        # The readers find the brace of every body.
        rows = self.PLAYER.split('\n')
        self.assertEqual([rows[line-1] for _, line, _ in bulk_marks.bodies(self.PLAYER)], ['{']*4)
        self.assertEqual([row[0] for row in bulk_rules.bodies(self.PLAYER)], [first for first, _, _ in found])

    def test_a_body_which_each_branch_opens_is_listed_once(self):
        text = ('int a;\n#if A\nvoid f(int x) {\n#elif B\nvoid f(int x, int y) {\n#else\nvoid f() {\n'
                '#if C\n    {\n#else\n    {\n#endif\n    }\n#endif\n    g();\n}\nint h()\n{\n    return 1;\n}\n')
        found = bulk_lines.functions(text)
        self.assertEqual([(first, last) for first, last, _ in found], [(2, 15), (16, 19)])
        self.assertTrue(found[0][2].startswith('void f(int x) {') and found[0][2].endswith('void f()'))

    def test_a_directive_without_its_condition_changes_nothing(self):
        text = '#endif\n#else\nint f()\n{\n#if A\n}\n#endif\n}\n'
        self.assertEqual([(first, last) for first, last, _ in bulk_lines.functions(text)], [(2, 5)])

    def test_after_the_condition_the_branch_which_leaves_the_most_blocks_open_counts(self):
        # The second branch opens no block, the first one does, and a later condition closes it.
        text = ('void f()\n{\n#if A\n    if (x)\n    {\n#else\n#endif\n        g();\n#if A\n    }\n#endif\n'
                '    h();\n}\nint k()\n{\n    return 1;\n}\n')
        self.assertEqual([(first, last) for first, last, _ in bulk_lines.functions(text)], [(0, 12), (13, 16)])
        # Each branch of an #elif opens a block which closes after the condition.
        text = 'void f()\n{\n#if A\n    if (a) {\n#elif B\n    if (b) {\n#endif\n    }\n}\nint g()\n{\n    return 1;\n}\n'
        self.assertEqual([(first, last) for first, last, _ in bulk_lines.functions(text)], [(0, 8), (9, 12)])

    def test_the_body_reader_of_build_jobs_counts_each_branch(self):
        names = [name for name, _, _ in bulk_build._bodies(self.PLAYER)]
        self.assertEqual(names, ['Player::handleFrameUpdate', 'Player::setGasMaskHudItem',
                                 'Player::setGasMaskHudItem', 'Player::getCrossHairFadeValue'])


class Rounds(unittest.TestCase):
    """A round tries the blocks of a reply where their rules place them."""

    def test_a_reply_is_tried_and_proposed_in_the_form_which_applies_exactly_once(self):
        planner = SimpleNamespace(corpus=SimpleNamespace(text={'Game/Objects/Game/Kit.cpp': KIT}.get),
                                  snapshot=SimpleNamespace())
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        current = bulk_work.Round(SimpleNamespace(root=root), planner, dict(functions_exact=0, code_bytes_exact=0))
        self.enterContext(mock.patch.object(bulk_work, 'log'))
        tried = []

        def judge(planner, job, changes, area):
            tried.append(changes)
            return True, 'f 50.0% to 60.0%', {}
        self.enterContext(mock.patch.object(bulk_work, 'judge', judge))
        job = dict(kind='match', target='match:u', unit='u', functions=[], value=1.)
        current.evaluate(0, job, KIT_REPLY.replace('FILE: a.cpp', 'FILE: Game/Objects/Game/Kit.cpp'))
        blocks = bulk_work.parse(KIT_REPLY)['a.cpp']
        rows, = [p[1]['changes']['Game/Objects/Game/Kit.cpp'] for p in current.proposals]
        self.assertEqual(rows[0], dict(old=blocks[0]['old'][:-1], new=blocks[0]['new'][:-1]))
        self.assertEqual(rows[1], blocks[1])
        self.assertIs(tried[0]['Game/Objects/Game/Kit.cpp'], rows)


if __name__ == '__main__':
    unittest.main()
