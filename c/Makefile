# c/Makefile — DEV-HOST build of the blcc C engine (M8 T1, MC 13792).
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
TY_OBJS := $(BUILD)/types.o $(BUILD)/type_layout.o

# T5b wiring (lead ruling, MC 13792 phase 2 / card 13832): the
# EXPRESSION-PARSER source (§3 PARSER-SEMA row, expression half) joins
# the SAME seam — same flags, TEST binary only; c/build/blcc keeps the
# T1 skeleton face until the T8 driver.
EXPR_OBJS := $(BUILD)/expr_parser.o

# T5c wiring (lead ruling, MC 13792 phase 3 / card 13834): the
# DECLARATION-PARSER sources (§3 PARSER-SEMA row, declaration half) join
# the SAME seam — same flags, TEST binary only; c/build/blcc keeps the
# T1 skeleton face until the T8 driver.
# T5e (card 13837): the FOLD kernel (c/src/parse_fold.c — the era
# parse_fold.py + compat_law.py + parser_core offsetof/object_size
# resolvers + memfold.py) joins the SAME seam — same flags, TEST binary
# only.
DECL_OBJS := $(BUILD)/parser.o $(BUILD)/parser_decl.o \
             $(BUILD)/parser_stmt.o $(BUILD)/parse_fold.o   # T5d + T5e

all: $(BUILD)/blcc $(BUILD)/test_main

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/blcc: $(BUILD)/main.o
	$(CC) $(CFLAGS) $^ -o $@

# The test binary relinks main.c with its main renamed, so test_main.c
# can check the version/usage entry IN-PROCESS (the link seam is this
# -D, not a copy of the logic).
$(BUILD)/main_test.o: src/main.c | $(BUILD)
	$(CC) $(CFLAGS) $(INCLUDES) -Dmain=blcc_skel_main -c $< -o $@

$(BUILD)/test_main: $(BUILD)/main_test.o $(BUILD)/test_main.o $(FOUND_OBJS) \
                $(LEX_OBJS) $(PP_OBJS) $(TY_OBJS) $(EXPR_OBJS) $(DECL_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

# Named seam (the T5c differential harness invokes `make -C c test_main`).
test_main: $(BUILD)/test_main

test: all
	./$(BUILD)/test_main

clean:
	rm -rf $(BUILD)

.PHONY: all test test_main clean
