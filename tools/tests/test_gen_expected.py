import unittest
import io
import shutil
import subprocess
import tempfile
from pathlib import Path

import yaml
from elftools.elf.elffile import ELFFile

from tools.scripts.gen_expected import (
    alias_renames,
    apply_alias_renames,
    c_subsegment_addresses,
    halves,
    inline_constant_pairs,
    invented_constants,
    merged_symbol_file,
    parse_map_placement,
    restore_text_symbol_boundaries,
    restore_word_relocations,
    retail_data_source,
    retype_data_in_text,
    section_symbols,
    splat_config,
    strip_differ_aliases,
    symbol_file,
    unambiguous,
)

MAP = """
 .text          0x80013f48      0x654 build/PAL/src/main/PAL/main/pad/init_pad.c.o
 .rodata        0x80011404       0x14 build/PAL/src/main/PAL/main/menu/title_screen.c.o
 .debug_line    0x00000000      0x117 build/PAL/src/main/PAL/main/pad/init_pad.c.o
LOAD build/PAL/src/main/PAL/main/pad/init_pad.c.o
"""


class RetailDataSourceTest(unittest.TestCase):
    def assemble(self, source):
        assembler = (shutil.which('mipsel-none-elf-as')
                     or shutil.which('mipsel-linux-gnu-as'))
        if assembler is None:
            self.skipTest('MIPS assembler required')
        with tempfile.TemporaryDirectory() as temp:
            obj = Path(temp) / 'test.o'
            subprocess.run([assembler, '-EL', '-no-pad-sections', '-o', str(obj), '-'],
                           input=source, text=True, capture_output=True, check=True)
            return ELFFile(io.BytesIO(obj.read_bytes()))

    def test_base_payload_and_relocation_addends_cannot_contaminate_target(self):
        retail = bytes(0x800) + bytes.fromhex('7856341224000280')
        placement = {'.data': (0x80010000, 8)}
        targets = []
        for poison, addend in [('0xDEADBEEF', '0x88'), ('0xBADCAFE', '0x99')]:
            base = self.assemble('.data\n.global Data\n.type Data,@object\n'
                                 'Data:\n.word %s\n.word Target + %s\n.size Data,8\n'
                                 % (poison, addend))
            source = retail_data_source(base, placement, retail,
                                        {'Target': 0x80020000})
            target = self.assemble(source)
            targets.append(target.get_section_by_name('.data').data())
            reloc = target.get_section_by_name('.rel.data').get_relocation(0)
            self.assertEqual(reloc['r_offset'], 4)
            self.assertEqual(reloc['r_info_type'], 2)
        self.assertEqual(targets, [bytes.fromhex('7856341224000000')] * 2)

    def test_bss_is_layout_only_and_code_is_rejected(self):
        base = self.assemble('.bss\n.global Buffer\nBuffer:\n.space 128\n')
        source = retail_data_source(base, {'.bss': (0x80100000, 128)}, b'', {})
        target = self.assemble(source)
        self.assertEqual(target.get_section_by_name('.bss')['sh_size'], 128)
        code = self.assemble('.text\nnop\n')
        with self.assertRaisesRegex(ValueError, 'executable .text'):
            retail_data_source(code, {'.text': (0x80010000, 4)}, bytes(0x804), {})


class ParseMapPlacementTest(unittest.TestCase):
    def test_collects_address_and_size_per_section(self):
        placement = parse_map_placement(MAP)
        self.assertEqual(
            placement["build/PAL/src/main/PAL/main/pad/init_pad.c.o"][".text"],
            (0x80013F48, 0x654),
        )
        self.assertEqual(
            placement["build/PAL/src/main/PAL/main/menu/title_screen.c.o"][".rodata"],
            (0x80011404, 0x14),
        )

    def test_keeps_debug_sections_apart_from_the_image(self):
        # They are in the map but never placed in the image, so they must not
        # be mistaken for a section a symbol can be biased against.
        placement = parse_map_placement(MAP)
        init_pad = placement["build/PAL/src/main/PAL/main/pad/init_pad.c.o"]
        self.assertEqual(init_pad[".debug_line"], (0, 0x117))

    def test_ignores_lines_that_are_not_a_placement(self):
        self.assertNotIn("LOAD", "".join(parse_map_placement(MAP)))


class UnambiguousTest(unittest.TestCase):
    def test_drops_a_name_used_at_two_addresses(self):
        symbols = [
            ("helper", 0x100, "STT_FUNC", 4, ".text"),
            ("helper", 0x200, "STT_FUNC", 4, ".text"),
            ("only", 0x300, "STT_FUNC", 4, ".text"),
        ]
        self.assertEqual([s[0] for s in unambiguous(symbols)], ["only"])

    def test_keeps_a_name_repeated_at_one_address(self):
        symbols = [
            ("alias", 0x100, "STT_FUNC", 4, ".text"),
            ("alias", 0x100, "STT_FUNC", 4, ".text"),
        ]
        self.assertEqual(len(unambiguous(symbols)), 2)


class SymbolFileTest(unittest.TestCase):
    def test_everything_in_text_is_disassembled_as_code(self):
        # gcc leaves a hand-written block untyped. Passing that through would
        # have splat read it as data and dump it as .word, which pairs against
        # nothing, because the base has instructions there.
        written = symbol_file([
            ("GameInitPad", 0x80013F48, "STT_FUNC", 0x38, ".text"),
            ("BiosExit", 0x80063D9C, "STT_NOTYPE", 0, ".text"),
        ])
        self.assertIn("GameInitPad = 0x80013F48; // type:func size:0x38", written)
        self.assertIn("BiosExit = 0x80063D9C; // type:func", written)

    def test_data_outside_text_is_left_as_data(self):
        written = symbol_file([("g_AtanTable", 0x8007B664, "STT_OBJECT", 0x804, ".data")])
        self.assertIn("g_AtanTable = 0x8007B664; // size:0x804", written)
        self.assertNotIn("type:func", written)

    def test_sorts_by_address(self):
        written = symbol_file([
            ("second", 0x200, "STT_FUNC", 4, ".text"),
            ("first", 0x100, "STT_FUNC", 4, ".text"),
        ])
        self.assertLess(written.index("first"), written.index("second"))

    def test_can_assign_generated_symbols_to_the_executable_segment(self):
        written = symbol_file(
            [("Fn", 0x100, "STT_FUNC", 4, ".text")], segment="main")
        self.assertIn("type:func size:0x4 segment:main", written)

    def test_configured_symbols_only_fill_unoccupied_names_and_addresses(self):
        symbols = [("CurrentName", 0x100, "STT_FUNC", 4, ".text")]
        configured = """\
OldName = 0x00000100; // type:func
CurrentName = 0x00000200; // type:func
MissingBoundary = 0x00000300; // type:func
"""
        written = merged_symbol_file(symbols, [configured])
        self.assertIn("CurrentName = 0x00000100;", written)
        self.assertIn("MissingBoundary = 0x00000300; // type:func", written)
        self.assertNotIn("OldName", written)
        self.assertNotIn("0x00000200", written)

    def test_configured_function_type_upgrades_the_current_name(self):
        symbols = [("CurrentName", 0x100, "STT_NOTYPE", 0, ".text")]
        written = merged_symbol_file(
            symbols, ["OldName = 0x00000100; // type:func\n"])
        self.assertIn("CurrentName = 0x00000100; // type:func", written)
        self.assertNotIn("OldName", written)


class CSubsegmentAddressesTest(unittest.TestCase):
    def test_converts_rom_offsets_to_vram(self):
        config = {
            "segments": [{
                "type": "code", "start": 0x800, "vram": 0x80010000,
                "subsegments": [[0x900, "c", "first"], [0xA00, "rodata", "data"]],
            }]
        }
        self.assertEqual(c_subsegment_addresses(config), {0x80010100})


class SplatConfigTest(unittest.TestCase):
    def test_uses_only_the_already_merged_symbol_file(self):
        base = """
options:
  asm_path: asm/PAL/main
  symbol_addrs_path:
    - configs/PAL/sym.main.txt
segments: []
"""
        config = yaml.safe_load(splat_config(
            base, "expected/PAL", "expected/PAL/sym.from_build.txt"))
        self.assertEqual(config["options"]["symbol_addrs_path"],
                         ["expected/PAL/sym.from_build.txt"])

class StripDifferAliasesTest(unittest.TestCase):
    def test_removes_the_alias_line_and_nothing_else(self):
        text = "nonmatching Lzc, 0x18\nglabel Lzc\n    jr $ra\n"
        self.assertEqual(strip_differ_aliases(text), "glabel Lzc\n    jr $ra\n")

    def test_leaves_an_instruction_mentioning_the_word_alone(self):
        text = "    addiu $a0, $zero, 0x2 /* nonmatching */\n"
        self.assertEqual(strip_differ_aliases(text), text)


class RestoreTextSymbolBoundariesTest(unittest.TestCase):
    TEXT = (".include \"macro.inc\"\n"
            "glabel First\n"
            "    /* 100 80000100 00000000 */ nop\n"
            "endlabel First\n"
            "    /* 104 80000104 00000000 */ nop\n"
            "    /* 108 80000108 00000000 */ nop\n")

    def test_restores_a_missing_compiled_function(self):
        symbols = [("Second", 0x80000104, "STT_FUNC", 4, ".text")]
        out = restore_text_symbol_boundaries(self.TEXT, symbols)
        self.assertIn("glabel Second\n    /* 104", out)
        self.assertIn("endlabel Second\n    /* 108", out)

    def test_restores_handwritten_symbol_without_changing_its_type(self):
        symbols = [("BiosStub", 0x80000104, "STT_NOTYPE", 4, ".text")]
        out = restore_text_symbol_boundaries(self.TEXT, symbols)
        self.assertIn(".global BiosStub\nBiosStub:\n    /* 104", out)
        self.assertNotIn("glabel BiosStub", out)

    def test_last_function_ends_before_the_next_section(self):
        symbols = [("Second", 0x80000104, "STT_FUNC", 0x100, ".text")]
        text = self.TEXT + '.section .rodata, "a"\ndlabel Message\n'
        out = restore_text_symbol_boundaries(text, symbols)
        self.assertLess(out.index("endlabel Second"), out.index(".section .rodata"))
        self.assertEqual(out.count("endlabel Second"), 1)

    def test_does_not_duplicate_an_existing_label(self):
        symbols = [("First", 0x80000100, "STT_FUNC", 4, ".text")]
        out = restore_text_symbol_boundaries(self.TEXT, symbols)
        self.assertEqual(out.count("glabel First"), 1)

    def test_does_not_create_a_range_for_a_zero_sized_function_alias(self):
        symbols = [("PrivateEntry", 0x80000104, "STT_FUNC", 0, ".text")]
        out = restore_text_symbol_boundaries(self.TEXT, symbols)
        self.assertNotIn("PrivateEntry", out)

    def test_literal_instruction_relocation_uses_retail_addend(self):
        text = '    /* 545B8 80063DB8 00000000 */ .word 0x25083DB4\n'
        out = restore_word_relocations(text, {0x80063DB8: (6, 'Buffer')},
                                       {'Buffer': 0x80063DB0})
        self.assertIn('.reloc ., R_MIPS_LO16, Buffer', out)
        self.assertIn('.word 0x25080004', out)

    def test_mnemonic_relocations_remain_owned_by_disassembler(self):
        text = '    /* 545B8 80063DB8 00000000 */ addiu $t0,$t0,%lo(Buffer)\n'
        self.assertEqual(restore_word_relocations(
            text, {0x80063DB8: (6, 'Buffer')}, {'Buffer': 0x80063DB0}), text)

    def test_literal_hi_lo_pair_reconstructs_signed_low_carry(self):
        text = ('/* 100 80000100 00000000 */ .word 0x3C088007\n'
                '/* 104 80000104 00000000 */ .word 0x25089004\n')
        out = restore_word_relocations(text,
            {0x80000100: (5, 'Buffer'), 0x80000104: (6, 'Buffer')},
            {'Buffer': 0x80059000})
        self.assertIn('.word 0x3C080001', out)
        self.assertIn('.word 0x25080004', out)


class RetypeDataInTextTest(unittest.TestCase):
    def test_untyped_block_loses_its_function_type_and_size(self):
        text = "glabel g_TextPad80069C94\n    nop\nendlabel g_TextPad80069C94\n"
        out = retype_data_in_text(text, {"g_TextPad80069C94": "STT_NOTYPE"})
        self.assertIn(".global g_TextPad80069C94\ng_TextPad80069C94:", out)
        self.assertNotIn("glabel", out)
        self.assertNotIn("endlabel", out)

    def test_object_block_becomes_a_data_label(self):
        text = "glabel g_Table\n    nop\nendlabel g_Table\n"
        out = retype_data_in_text(text, {"g_Table": "STT_OBJECT"})
        self.assertIn("dlabel g_Table", out)
        self.assertIn("enddlabel g_Table", out)

    def test_a_real_function_is_untouched(self):
        text = "glabel Lzc\n    jr $ra\nendlabel Lzc\n"
        self.assertEqual(retype_data_in_text(text, {"other": "STT_NOTYPE"}), text)


class AliasRenameTest(unittest.TestCase):
    MANUAL = (
        "/* comment */\n"
        "ChangeClearRCnt = ChangeClearRCntStub;\n"
        "func_80028874 = func_80028120_mode_2 + 0x154;\n"
        "g_ScratchRenderMode = 0x1F800084;\n"
    )

    def test_reads_only_plain_assignments(self):
        # An assignment with an offset names a different address, so following
        # it would rewrite a call to point somewhere it never pointed. An
        # address literal is not an alias at all.
        self.assertEqual(alias_renames(self.MANUAL),
                         {"ChangeClearRCntStub": "ChangeClearRCnt"})

    def test_an_address_literal_is_never_rewritten(self):
        # The disassembly spells scratchpad accesses as literals, and the
        # symbol only exists once the linker script is read.
        renames = alias_renames(self.MANUAL)
        line = "    lui $at, (0x1F800084 >> 16)\n"
        self.assertEqual(apply_alias_renames(line, renames), line)

    def test_renames_inside_an_address_annotated_instruction(self):
        # Every line the disassembler writes carries a /* offset word */ prefix.
        text = "    /* 31BD0 800413D0 0C000000 */  jal ChangeClearRCntStub\n"
        out = apply_alias_renames(text, {"ChangeClearRCntStub": "ChangeClearRCnt"})
        self.assertIn("jal ChangeClearRCnt\n", out)

    def test_renames_the_call_but_not_the_definition(self):
        text = ("glabel ChangeClearRCntStub\n"
                "    jal ChangeClearRCntStub\n")
        out = apply_alias_renames(text, {"ChangeClearRCntStub": "ChangeClearRCnt"})
        self.assertIn("glabel ChangeClearRCntStub", out)
        self.assertIn("jal ChangeClearRCnt\n", out)

    def test_does_not_rename_a_longer_name_that_starts_the_same(self):
        out = apply_alias_renames("    jal ChangeClearRCntStubEx\n",
                                  {"ChangeClearRCntStub": "ChangeClearRCnt"})
        self.assertEqual(out, "    jal ChangeClearRCntStubEx\n")


class InventedConstantTest(unittest.TestCase):
    AUTO = ("D_7FFFFF = 0x7FFFFF;\n"
            "D_80000004 = 0x80000004;\n"
            "g_MsgInsertController = 0x80010000;\n")

    def test_only_addresses_below_the_image_are_constants(self):
        # 0x80000004 is a real kernel address; 0x7FFFFF is 0x800000 - 1, which
        # the compiler built with lui/addiu and the disassembler mistook for a
        # pointer.
        self.assertEqual(invented_constants(self.AUTO, 0x80000000), {"D_7FFFFF": 0x7FFFFF})

    def test_splits_a_constant_the_way_the_assembler_does(self):
        # The low half is signed, so the high half is carried by one.
        self.assertEqual(halves(0x7FFFFF), (0x80, -1))
        self.assertEqual(halves(0x12340000), (0x1234, 0))
        self.assertEqual(halves(0x00001234), (0, 0x1234))

    def test_rewrites_the_pair_as_literals(self):
        text = ("    lui        $s0, %hi(D_7FFFFF)\n"
                "    addiu      $s0, $s0, %lo(D_7FFFFF)\n")
        out = inline_constant_pairs(text, {"D_7FFFFF": 0x7FFFFF})
        self.assertIn("lui        $s0, 0x80\n", out)
        self.assertIn("addiu      $s0, $s0, -1\n", out)

    def test_leaves_a_real_symbol_alone(self):
        text = "    lui $at, %hi(D_8009E694)\n"
        self.assertEqual(inline_constant_pairs(text, {"D_7FFFFF": 0x7FFFFF}), text)


class SectionSymbolTest(unittest.TestCase):
    TEXT = ("/* comment */\n"
            "main_BSS_END = 0x801F2A10;\n"
            "not_an_assignment\n")

    def test_reads_the_markers_the_linker_computes(self):
        # They are in no object, so collect_symbols cannot see them, and
        # without them the disassembler invents D_801F2A10 for the end of bss.
        self.assertEqual(section_symbols(self.TEXT),
                         [("main_BSS_END", 0x801F2A10, "STT_NOTYPE", 0, None)])

    def test_they_are_not_typed_as_code(self):
        # A section marker names a boundary, not something to disassemble.
        name, _, kind, _, section = section_symbols(self.TEXT)[0]
        self.assertEqual(kind, "STT_NOTYPE")
        self.assertIsNone(section)


if __name__ == "__main__":
    unittest.main()
