# T11-pre41 evidence — codegen ICE "binary untyped (T7a deferred)" class

Base: HEAD df2ab47 (branch m8-c). Single writer in
/home/claudecode/Blaha/.tmp/m8-build. No pushes. Commit identity:
git -c user.name="code (MC 13792)" -c user.email=code@agent-town.local.

## RED-first (baseline census on df2ab47)

`PYTHONPATH=tests python3 .tmp/census_diag.py`:
rc {0: 662, 2: 10}, sha-ok 42, sha mismatch 620.
The one binary-untyped stream:
drivers_tty_serial_8250_8250_port.c.i — ICE at
`port->fifosize - up->tx_loadsz` (clean line 46189).

## Diagnosis (instrumented, then reverted)

Temporary diagnostic in ex_binary: L=Select:fifosize typed,
R=Select:tx_loadsz untyped. Instrumented cg_member_ty showed the
base `up` resolving to tag=uart_port (n=61), not uart_8250_port
(n=29) — although the vardecl binds `struct uart_8250_port *up`
correctly (VDBG: innertag=uart_8250_port).

Root cause: the binary is an argument to the inline
`serial_port_out(struct uart_port *up, ...)`. During the splice's
argument emission (codegen_inl.c param loop), cg_loc_find("up")
found the caller-local bind pre-splice (i < inl_base) and fell
through to the alpha-rename table, returning the callee's renamed
param (uart_port*) instead of the caller's local. cg_member_ty
then looked tx_loadsz up in uart_port and got 0.

## Fix (3 files, 24 insertions)

Caller-scope resolution during splice argument emission:

- c/include/blcc/codegen.h: `inl_arg` + `inl_arg_n` state.
- c/src/codegen_inl.c: inl_arg=1 around cg_expr(arg); inl_arg_n
  captured at splice entry (before this splice's param entries
  are added); both saved/restored on splice exit.
- c/src/codegen_value.c: cg_loc_find rename fallthrough is
  bounded to j < inl_arg_n during arg emission — outer splices'
  renames stay visible, this splice's params do not.

No second mechanism: extends the existing T11-pre2 rename law.

## Census after (clean rebuild)

`PYTHONPATH=tests python3 .tmp/census_diag.py`:
rc {0: 663, 2: 9}, sha-ok 42, sha mismatch 621.
Binary-untyped class: 1 -> 0 (grep of census_diag.json: zero
hits). drivers_tty_serial_8250_8250_port.c.i now rc 0
(sha mismatch — pre-existing encoding drift elsewhere in the TU,
same as baseline sha-ok count). No other stream regressed:
the 9 remaining failures are the baseline set minus the fixed
stream.

## Planted-bad RED (git stash -> build -> run -> pop -> rebuild)

- Stashed at HEAD (-O0 build): target rc 2, original
  "ICE: codegen T6a: shape not ported: binary untyped
  (T7a deferred)". Restored: rc 0.
- Note (honest): at -O2 the HEAD build segfaults on this TU
  (pre-existing UB, seen before the fix was applied); -O0
  reproduces the ICE cleanly, and the fixed -O2 build passes.

## Negative control (fix in place)

`int x = (void)1 + 2;` -> rc 2, clean sema error:
"arithmetic on a non-numeric type is not in the subset (§4)".
Genuinely void operands still fail, not ICE.

## Verification

- `make -C c all` clean after fix and after restore.
- `./c/build/test_main` = TEST_MAIN-OK.
- `pytest tests/test_c_rewrite_*.py -q`: 12 failed / 160 passed
  with the fix. Stash-check at HEAD (clean rebuild): 12 failed /
  160 passed, `diff` of sorted FAILED lists = FAILED_SET_IDENTICAL
  — all 12 pre-existing at HEAD. Not claimed as 0.
- Hygiene: c/src/codegen_inl.c 423 lines (pre-existing
  one-law `reason:` header retained, <=600); c/src/codegen_value.c
  369; c/include/blcc/codegen.h 312.

VERIFY_EXIT=0
