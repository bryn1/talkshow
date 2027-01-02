# c/Makefile — DEV-HOST build of the blcc C engine (M8 T1, MC 13792).
.DEFAULT_GOAL := all
# SEEDING-HOST ACT, stated: this Makefile is built on VM350 with gcc
# 11.4.0 (PLAN-v2 §SEEDING row S1) and nothing else. The FINAL self-host
# path (T12, noa) never invokes gcc, make, or this file — "No external
# tools at all" (owner ruling 2026-12-25) binds that path, not this one.
# T2 wiring (lead ruling, MC 13792 phase 2): the FOUNDATION module
# sources (§3 row) compile here with the same flags and link into the
# TEST binary only — c/build/blcc keeps the T1 skeleton face (main.o
# alone) until the T8 driver; the harness seam is described in
# c/src/test_main.c.
CC ?= gcc
CFLAGS := -std=gnu11 -O2 -Wall -Wextra
INCLUDES := -Iinclude
BUILD := build

# §3 FOUNDATION row sources (files not named never exist).
FOUND_OBJS := $(BUILD)/context.o $(BUILD)/arena.o $(BUILD)/diagnostic.o \
              $(BUILD)/source.o $(BUILD)/argv.o

# T3 wiring (lead ruling, MC 13792 phase 2): the LEXER-AST sources (§3
# row) join the SAME seam — same flags, TEST binary only; c/build/blcc
# keeps the T1 skeleton face until the T8 driver.
# HY1 (card 13840): the row's scanner split (lex_tables/lex_number/
# lex_literal, DESIGN §3) joins the SAME seam.
LEX_OBJS := $(BUILD)/lexer.o $(BUILD)/lex_tables.o $(BUILD)/lex_number.o \
            $(BUILD)/lex_literal.o $(BUILD)/ast.o

# T4 wiring (lead ruling, MC 13792 phase 2): the PREPROC sources (§3
# PREPROC row) join the SAME seam — same flags, TEST binary only;
# c/build/blcc keeps the T1 skeleton face until the T8 driver.
# HY1 (card 13840): the row's scheduled concern splits (pp_directives/
# pp_define/pp_dump, pp_macros/pp_args/pp_subst/pp_builtin,
# pp_tok/pp_emit, pp_eval_num — DESIGN §3) join the SAME seam.
PP_OBJS := $(BUILD)/pp_text.o $(BUILD)/pp_tok.o $(BUILD)/pp_emit.o \
           $(BUILD)/pp_eval.o $(BUILD)/pp_eval_num.o \
           $(BUILD)/pp_expand.o $(BUILD)/pp_macros.o $(BUILD)/pp_args.o \
           $(BUILD)/pp_subst.o $(BUILD)/pp_builtin.o \
           $(BUILD)/pp_predefines.o $(BUILD)/pp_include.o \
           $(BUILD)/preprocessor.o $(BUILD)/pp_directives.o \
           $(BUILD)/pp_define.o $(BUILD)/pp_dump.o

# T5a wiring (lead ruling, MC 13792 phase 2 / card 13831): the TYPE
# SYSTEM sources (§3 PARSER-SEMA row, type half) join the SAME seam —
# same flags, TEST binary only; c/build/blcc keeps the T1 skeleton face
# until the T8 driver.
# HY3 (card 13843): the row's scheduled split (type_map.c — registry +
# §2.13 cycle guard leave the layout walk, DESIGN §3) joins the SAME seam.
TY_OBJS := $(BUILD)/types.o $(BUILD)/type_layout.o $(BUILD)/type_map.o

# T5b wiring (lead ruling, MC 13792 phase 2 / card 13832): the
# EXPRESSION-PARSER source (§3 PARSER-SEMA row, expression half) joins
# the SAME seam — same flags, TEST binary only; c/build/blcc keeps the
# T1 skeleton face until the T8 driver.
# HY2 (card 13841): the row's scheduled concern split (expr_what/expr_lvalue/
# expr_callable/expr_unary/expr_postfix/expr_builtin/expr_generic/expr_ts/
# expr_arith_light/expr_type_light, DESIGN §3) joins the SAME seam.
EXPR_OBJS := $(BUILD)/expr_parser.o $(BUILD)/expr_what.o \
             $(BUILD)/expr_lvalue.o $(BUILD)/expr_callable.o \
             $(BUILD)/expr_unary.o $(BUILD)/expr_postfix.o \
             $(BUILD)/expr_builtin.o $(BUILD)/expr_generic.o \
             $(BUILD)/expr_ts.o $(BUILD)/expr_arith_light.o \
             $(BUILD)/expr_type_light.o

# T5c wiring (lead ruling, MC 13792 phase 3 / card 13834): the
# DECLARATION-PARSER sources (§3 PARSER-SEMA row, declaration half) join
# the SAME seam — same flags, TEST binary only; c/build/blcc keeps the
# T1 skeleton face until the T8 driver.
# T5e (card 13837): the FOLD kernel (c/src/parse_fold.c — the era
# parse_fold.py + compat_law.py + parser_core offsetof/object_size
# resolvers + memfold.py) joins the SAME seam — same flags, TEST binary
# only.
# HY2 (card 13841): the row's scheduled concern split joins the SAME seam:
# parser_msg/parser_tag/parser_fn/parser_layout (parser.c),
# parser_decl_tok/spec/attr/cast/type/tag/member/declarator/param/init/
# slots/norm/complete/typedef/wire (parser_decl.c), parser_stmt_util/type/
# width/body/tu/switch/control/dispatch (parser_stmt.c), parse_fold_num/
# compat/off1/off2/text/ops (parse_fold.c); the shared internal surface
# rides c/include/blcc/parser_int.h (DESIGN §3).
DECL_OBJS := $(BUILD)/parser.o $(BUILD)/parser_decl.o \
             $(BUILD)/parser_stmt.o $(BUILD)/parse_fold.o   # T5d + T5e
DECL_OBJS += $(BUILD)/parser_msg.o $(BUILD)/parser_tag.o \
             $(BUILD)/parser_fn.o $(BUILD)/parser_layout.o \
             $(BUILD)/parser_decl_tok.o $(BUILD)/parser_decl_spec.o \
             $(BUILD)/parser_decl_attr.o $(BUILD)/parser_decl_cast.o \
             $(BUILD)/parser_decl_type.o $(BUILD)/parser_decl_tag.o \
             $(BUILD)/parser_decl_member.o \
             $(BUILD)/parser_decl_declarator.o \
             $(BUILD)/parser_decl_param.o $(BUILD)/parser_decl_init.o \
             $(BUILD)/parser_decl_slots.o $(BUILD)/parser_decl_norm.o \
             $(BUILD)/parser_decl_complete.o \
             $(BUILD)/parser_decl_typedef.o $(BUILD)/parser_decl_wire.o \
             $(BUILD)/parser_stmt_util.o $(BUILD)/parser_stmt_type.o \
             $(BUILD)/parser_stmt_width.o $(BUILD)/parser_stmt_body.o \
             $(BUILD)/parser_stmt_tu.o $(BUILD)/parser_stmt_switch.o \
             $(BUILD)/parser_stmt_control.o $(BUILD)/parser_stmt_dispatch.o \
             $(BUILD)/parse_fold_num.o $(BUILD)/parse_fold_compat.o \
	$(BUILD)/parser_asm.o \
             $(BUILD)/parse_fold_off1.o $(BUILD)/parse_fold_off2.o \
             $(BUILD)/parse_fold_text.o $(BUILD)/parse_fold_ops.o

# T6a wiring (MC 13792 phase 2 / card 13844): the CODEGEN-TEXT sources
# (§3 CODEGEN-TEXT row — codegen.c the TU driver/prologue,
# codegen_stmt.c the statement face) join the SAME seam — same flags,
# TEST binary only; the `cg` harness face rides test_codegen.c.
CG_OBJS := $(BUILD)/codegen.o $(BUILD)/codegen_stmt.o \
    $(BUILD)/codegen_ty.o $(BUILD)/codegen_scan.o \
    $(BUILD)/codegen_prologue.o $(BUILD)/codegen_tu.o \
    $(BUILD)/codegen_alias.o \
    $(BUILD)/codegen_tail.o $(BUILD)/codegen_call.o $(BUILD)/codegen_call_ind.o $(BUILD)/codegen_call_builtin.o $(BUILD)/codegen_inl.o \
    $(BUILD)/codegen_case.o $(BUILD)/codegen_w20c.o \
    $(BUILD)/codegen_value.o $(BUILD)/expr_codegen.o $(BUILD)/expr_binary.o \
    $(BUILD)/expr_i128.o $(BUILD)/expr_stmtexpr_ty.o \
    $(BUILD)/expr_emit_tail.o $(BUILD)/expr_tail_access.o $(BUILD)/expr_bitfield.o $(BUILD)/expr_overflow.o $(BUILD)/expr_generic_emit.o $(BUILD)/codegen_fold.o $(BUILD)/codegen_fold_pure.o $(BUILD)/codegen_constloc.o $(BUILD)/codegen_constloc_goto.o \
    $(BUILD)/data.o $(BUILD)/data_const.o $(BUILD)/data_const_root.o $(BUILD)/data_bytes.o $(BUILD)/data_float.o $(BUILD)/data_bf.o \
    $(BUILD)/data_fill.o $(BUILD)/asm_subst.o $(BUILD)/asm_gen.o $(BUILD)/asm_tables.o $(BUILD)/asm_subst_scan.o $(BUILD)/asm_alloc.o

# T7c wiring (card 13867): the runtime blob (DESIGN §3 EXPRASM-RUNTIME)
# joins the SAME seam -- runtime.c only includes the generated faces.
RUNTIME_OBJS := $(BUILD)/runtime.o

# The .inc faces are GENERATED from blcc/runtime.py (ONE source) by
# scripts/gen_c_runtime.py; hand-editing them is forbidden. Regenerate
# when either upstream input moves (no header-dep tracking: clean
# rebuilds re-run this rule whenever the faces are absent).
data/runtime_asm.inc data/builtins_table.inc: ../scripts/gen_c_runtime.py ../blcc/runtime.py
	python3 ../scripts/gen_c_runtime.py

$(BUILD)/runtime.o: src/runtime.c data/runtime_asm.inc data/builtins_table.inc | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# HY3 wiring (card 13843): the harness mode-face split of test_main.c
# (test_foundation/test_lexer/test_pp/test_types/test_ser/test_expr/
# test_decl/test_stmt/test_fold, the shared face riding
# c/include/blcc/harness_int.h — DESIGN §3) joins the SAME seam.
HARNESS_OBJS := $(BUILD)/test_foundation.o $(BUILD)/test_lexer.o \
                $(BUILD)/test_pp.o $(BUILD)/test_types.o \
                $(BUILD)/test_ser.o $(BUILD)/test_expr.o \
                $(BUILD)/test_decl.o $(BUILD)/test_stmt.o \
                $(BUILD)/test_fold.o $(BUILD)/test_codegen.o

# T9 wiring: internal assembler (DESIGN §3 ASSEMBLER row).
ASM_OBJS := $(BUILD)/asm/as_text.o $(BUILD)/asm/as_expr.o $(BUILD)/asm/as_encode.o \
            $(BUILD)/asm/as_encode_helpers.o $(BUILD)/asm/as_encode_families.o \
            $(BUILD)/asm/as_encode_pass.o $(BUILD)/asm/as_encode_rare.o $(BUILD)/asm/as_obj.o

all: $(BUILD)/blcc $(BUILD)/test_main $(BUILD)/blcc-cc $(BUILD)/blcc-as

$(BUILD)/asm:
	mkdir -p $(BUILD)/asm

$(BUILD)/asm/%.o: src/asm/%.c | $(BUILD)/asm
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/blcc-as: $(BUILD)/asm_main.o $(ASM_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# T8 wiring (card 13868): the DRIVER binary — driver/depfile plus every
# stage object and the dev-host sh_* shim (sh_dev.c). main.o's skeleton
# face is retired; the version literal stays in main.c.
LINKER_OBJS := $(BUILD)/linker/link_input.o $(BUILD)/linker/link_layout.o \
               $(BUILD)/linker/link_reloc.o $(BUILD)/linker/link_write.o

$(BUILD)/linker:
	mkdir -p $(BUILD)/linker

$(BUILD)/linker/%.o: src/linker/%.c | $(BUILD)/linker
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

DRIVER_OBJS := $(BUILD)/main.o $(BUILD)/driver.o $(BUILD)/depfile.o \
               $(BUILD)/sh_dev.o $(FOUND_OBJS) $(LEX_OBJS) $(PP_OBJS) \
               $(TY_OBJS) $(EXPR_OBJS) $(DECL_OBJS) $(CG_OBJS) \
               $(RUNTIME_OBJS) $(LINKER_OBJS) $(ASM_OBJS)

$(BUILD)/blcc: $(DRIVER_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

# T8: the kbuild wrapper binary (cc_wrapper + the depfile -Wp gate).
$(BUILD)/blcc-cc: $(BUILD)/cc_wrapper.o $(BUILD)/depfile.o
	$(CC) $(CFLAGS) $^ -o $@

# The test binary relinks main.c with its main renamed, so test_main.c
# can check the version/usage entry IN-PROCESS (the link seam is this
# -D, not a copy of the logic).
$(BUILD)/main_test.o: src/main.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -Dmain=blcc_skel_main -c $< -o $@

$(BUILD)/test_main: $(BUILD)/main_test.o $(BUILD)/driver.o $(BUILD)/depfile.o $(BUILD)/test_main.o $(FOUND_OBJS) \
                $(LEX_OBJS) $(PP_OBJS) $(TY_OBJS) $(EXPR_OBJS) $(DECL_OBJS) \
                $(CG_OBJS) $(RUNTIME_OBJS) $(LINKER_OBJS) $(ASM_OBJS) $(HARNESS_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

# Named seam (the T5c differential harness invokes `make -C c test_main`).
test_main: $(BUILD)/test_main

test: all
	./$(BUILD)/test_main

clean:
	rm -rf $(BUILD)

.PHONY: all test test_main clean
