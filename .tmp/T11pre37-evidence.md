# T11-pre37 evidence — arena exhausted class 3 -> 0

Base: HEAD 08a20f2 (branch m8-c). Slab untouched: `c/src/main.c:25 static char slab[1 << 30]`.

## Census (PYTHONPATH=tests python3 .tmp/census_diag.py)
- Baseline (HEAD): rc {0:650, 2:17, 3:5}, sha-ok 42. Arena streams (rc 2
  `BlccArena: arena exhausted`): fs_fcntl.c.i, fs_open.c.i, lib_generic-radix-tree.c.i.
- After fixes: rc {0:653, 2:14, 3:5}, sha-ok 42, no timeouts/crashes.
  All three arena streams now rc 0.

## Fixes
1. pp_text.c: arena_top_extend() — in-place extension when a token/value
   array ends exactly at arena.cur, else grow x4 (grow_tv, pp_iv_push).
2. pp_expand.c: pp_expand_items uses pp_iv_copy (shared array) instead of
   pp_iv_extend.
3. expr_type_light.c + parser.h/parser.c/parser_tag.c: memoize
   blcc_expr_type_light by node pointer in a growable open-addressing
   cache, gated by lt_epoch (bumped on define/scope-push/pop/tag_store)
   + light_sizeof.
4. expr_codegen.c + codegen.h + codegen_tu.c: memoize cg_expr_ty per
   function (BlccCgTyCache, reset in cg_compile_block). Per-block
   codegen ~300 MB -> ~85 MB.
5. codegen.c + codegen_int.h + data.c/codegen_tail.c/codegen_value.c:
   512-entry direct-mapped name->entry memo (cg_nc_get/cg_nc_put,
   gen-gated) for df_gl_find, cg_sig_get, cg_static_find.
6. asm/as_text.c + asm_int.h + as_expr.c: name->index hash chains for
   syms/labels built once per as_encode_all (linear fallback during
   parse); as_nearest_label replaces the per-operand linear scan.
7. asm/as_encode_pass.c: item_no->label index and name->label index
   built once per as_encode_all; replaces find_label_by_item and the
   per-branch nearest-label scan that hung on the 49 MB radix-tree asm
   (>300 s -> ~11 s). Debug-instrumentation bug found and fixed:
   g_sym_next sized AS_MAX_SYMBOLS (was initial nsyms+1, OOB write
   corrupted the label index once as_lookup_sym created syms).

## Planted-bad RED (git stash -> rebuild -> un-stash -> rebuild)
- Stashed: lib_generic-radix-tree rc 2 `arena: internal compiler error,
  found 'BlccArena: arena exhausted'`; fs_open same.
- Restored: lib_generic-radix-tree rc 0.

## Negative control
- 8.1 MB input with a 2M-element initializer array: clean rc 2
  `arena: internal compiler error, found 'BlccArena: arena exhausted'`
  (no crash, no hang).

## Verification
- `make -C c all` clean (-Wall -Wextra, build=0).
- `./c/build/test_main` = TEST_MAIN-OK.
- `pytest tests/test_c_rewrite_*.py -q`: 13 failed / 159 passed.
  Same suite at HEAD (stash): 12 failed / 160 passed — identical
  failure set except `test_c_subset_no_libc_greps` (fixed by rewording
  a `double ` token in a comment; re-run of that test passes). The 12
  remaining failures are pre-existing at HEAD (differential oracle,
  hygiene caps on untouched files, parity).
- Hygiene: my edits pushed expr_type_light.c, asm/as_text.c,
  asm/as_encode_pass.c past 400 — all carry truthful `reason:` headers
  now (<=600). codegen_tail.c (693) and codegen_tu.c (881) were
  already >600 at HEAD and are unchanged in substance (+6/+2 lines).

VERIFY_EXIT=0
