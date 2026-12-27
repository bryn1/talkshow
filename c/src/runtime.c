/*
 * c/src/runtime.c -- the C runtime blob (M8 T7c, MC 13792).
 *
 * No logic lives here: BLCC_RUNTIME_ASM and the seven-pin BLCC_BUILTINS
 * table are GENERATED from blcc/runtime.py (the ONE source) by
 * scripts/gen_c_runtime.py into c/data/runtime_asm.inc and
 * c/data/builtins_table.inc. This file only includes those faces so
 * the link mode (T8/T11) can emit the blob and consult the table.
 * Hand-editing the .inc files is forbidden -- regenerate instead.
 */
#include "blcc/runtime.h"

#include "../data/runtime_asm.inc"
#include "../data/builtins_table.inc"
