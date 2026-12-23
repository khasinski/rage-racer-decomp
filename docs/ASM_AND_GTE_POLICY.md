# Assembly and progress reporting

The project reproduces the retail executable byte for byte. This is a matching
claim, not a claim that every routine has been rewritten in C or that the
original source language is known.

The report accounts for every object placed by the linker. There is no option
to omit an unscorable object. The game/PsyQ categories partition ownership;
the source-form categories independently partition implementation form. Do not
add the two sets of categories together.

`complete` means a C translation unit with no included assembly block or raw
opcode array. Nonzero initializers placed directly in `.text` count as retained
assembly; zero padding does not. C may
use inline instructions, GTE/COP2 header intrinsics, register constraints and
empty compiler barriers. Direct inline ASM is exposed in its own source-form
category, including register bindings and barriers that emit no instructions.
These categories describe source syntax, not the original author's language.

`HANDWRITTEN_ASM` wraps a reconstructed `.s` file. Both assembly-only wrappers
and mixed units are classified as included assembly and have `complete=false`.
They still participate in all matching totals. Their entire code size belongs
to that category; it is not a count of how many bytes within the unit are ASM.
The wrapper exists to preserve compilation and instruction ordering. Changing
the extension to `.c` does not constitute decompilation.

Extracted initialized data and BSS have `complete=false`: preserving data or
describing reserved memory is not C decompilation. Reference data is read from
the retail EXE. Symbol boundaries and relocation locations come from the base
objects, while reference values and relocation addends are reconstructed from
retail bytes. BSS contains no bytes in the EXE; its score checks layout only.

Reference code is disassembled from retail. Symbol names, types and missing
boundaries are supplied from configured symbols and the verified build to pair
objects in objdiff. An additional report audit checks every linked unit and
rejects overlapping ranges, ranges outside their sections, and unreported
nonzero text bytes. Unreported zero padding is counted explicitly. Thus
function counts mean *reported symbol ranges*, not an
independent discovery of original functions. SHA-1 checks the entire linked
image independently of that partition. Section-size checks include data and
BSS and ensure that every linked object has a corresponding target.

objdiff v3.8 groups report symbols by their containing section (see its
[section classification](https://github.com/encounter/objdiff/blob/v3.8.0/objdiff-core/src/obj/read.rs)).
Our `.text` includes a 16-byte stack-top table, a 4-byte MDEC buffer-size word,
and 36 bytes of decoder state storage. `configs/embedded_data.json` records
their source symbols, offsets and extents. Startup loads the table; MDEC
loads/stores the other two objects. The source assembly declares each as an
ELF object with an explicit size; BIOS code entries have separate boundaries.

`classify_embedded_data.py` validates those declarations against both object
files and moves their counts from code to data. It rejects any partial overlap
with a function and compares data bytes directly with the retail EXE. It also
accounts for the zero-filled state storage even if objdiff treated it as
padding. No bytes or units are dropped, and no match percentage is forced.
`report.raw.json` preserves unmodified objdiff output and
`report.embedded-data.json` records every reclassified range. `report.json`
contains the logical code/data totals used by decomp.dev. Its section extents
remain the physical ELF layout, including embedded data; they must not be
summed as though `.text` contained instructions only. Fuzzy section scores are
retained from objdiff; exact code/data and completion percentages are computed
from the corrected counts.

Handwritten origin is an inference requiring per-routine evidence, such as a
private register ABI, shared internal entry points or instruction patterns
that the known compiler does not emit. GTE/COP2 operations also need assembly
intrinsics regardless of the original source language. Neither the presence
of inline ASM nor failure to find matching C proves handwritten origin.

Historical notes saying that assembly is "excluded from progress" refer to
old metrics. Under the current convention it is excluded from completed C
units, but never from the executable matching denominator.

## Remaining matching scaffolding

`tools/scripts/code_debt.py` counts constructs that exist only to steer GCC
2.6.3, and `make audit-code` fails if any count rises above
`tools/code_debt_baseline.json`. Most register pins and empty barriers turned
out to stand in for the wrong C: a variable of the wrong width, one variable
doing the work of two, a missing `& 0xFF`, or locals declared in another order
than their stack slots. Fixing that removed the constraint.

What is left is explained by a comment at the site:

- `race/race_option_menu.c` pins the banner and, for Japan, the marquee, which
  also needs two barriers.
- `save/update_memory_card_menu.c` pins one value to `$3`.
- `track/draw_terrain_cells.c` needs two barriers.
- `libgpu/image_transfer.c` (`ClearOTagR`), `libcd/dma_start.c`,
  `libcd/initialization_and_toc.c`, `libsnd/spu_vm_pitchbend.c`, and in
  `libgte` `rotation_matrix.c` and `geometry_math.c`, are SDK code in the same
  position.

These are gaps in what we know about the source, not evidence that the
original used inline assembly.

The baseline was raised once, deliberately. Pointer/integer unions used to do
the work of a cast without being counted as one. Replacing them with ordinary
pointers made the remaining casts visible, so `explicit_pointer_casts` and its
neighbours went up while the unions went away. `address_unions` now counts
that construct, so it cannot return unnoticed.
