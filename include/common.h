#ifndef RAGE_PC_COMMON_H
#define RAGE_PC_COMMON_H

#include "version.h"
#include "include_asm.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

/*
 * Word view. The retail code reads the same storage at two widths or two
 * signednesses all over the tree, and gcc 2.6.3 will not let a plain cast do
 * it: a union member reference is what makes it reload the word.
 */
typedef union SplitWord {
    s32 value;
    struct {
        u16 low;
        u16 high;
    } half;
} SplitWord;

/*
 * What is left of the register pins (`register T x asm("$N")`) and empty
 * barriers (`asm("")`) in this tree is load-bearing: removing one changes .text.
 * Those outside the GTE code carry a MATCHING comment saying what goes wrong
 * without them. If a function can be written so that it needs none, write it
 * that way; the usual culprits were a variable declared with the wrong width and
 * one variable standing in for two.
 *
 * To compare, use the *instruction stream*, not whole .o files and not raw
 * objdump text: -g -gcoff embeds line numbers and <LMnnn> annotations, so any
 * edit that changes the line count reports a false difference.
 */

/*
 * Reads or writes a struct member without the compiler's "this lives inside a
 * struct" mark. That mark makes gcc 2.6.3 assume the access cannot alias a
 * plain global, which lets it move a neighbouring global store across the
 * access; the retail code keeps the two in source order. Going through an
 * integer round-trip defeats the fold back to a member reference, so the
 * access is just a load or store at a computed address, and the ordering is
 * restored without a memory clobber. Same address, same width, no barrier.
 */
#define RAW(x) (*(__typeof__(x) *)((s32)&(x)))

#endif
