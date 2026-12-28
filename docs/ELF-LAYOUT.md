# ELF layout law for the internal linker (DESIGN-v2 §5.3, §4.7)

Derived from era `ld -static` dumps (DESIGN §5.3) and re-planted by
`tests/test_c_rewrite_linker.py`; `ld` bytes were never sealed, so this
law binds BC-4 self-consistency, not BC-1.

## Personality

- `ET_EXEC`, `EM_X86_64`, entry = resolved `_start` (required; missing
  `_start` is a loud rc 3).
- No `PT_DYNAMIC`, no `PT_GNU_STACK`, no `.dynamic`.
- Sections emitted, always in this order: `.text`, `.rodata`, `.data`,
  `.bss`, `.symtab`, `.strtab`, `.shstrtab`.
- `e_phoff` = 64, four `PT_LOAD` segments:
  1. R, offset 0, vaddr 0x400000, filesz = 64 + 4·56 (ehdr + phdrs).
  2. R E, `.text` at 0x401000.
  3. R, `.rodata` at 0x402000.
  4. R W, `.data` at 0x403000; filesz excludes `.bss`, memsz includes it.

## Merged-by-flag-class layout

Inputs are processed blob-first, then argv order. Each input section
merges into one of four classes by flags, not name:

| Input flags | Output class |
|---|---|
| `AX` (alloc+exec) | `.text` |
| `A` only | `.rodata` |
| `WA`, PROGBITS | `.data` |
| `WA`, NOBITS | `.bss` |

Within a class, placement order is (input order, in-object section
order). `.bss` shares the data page, placed after all `.data` sections.
Section alignment pads between inputs follow each section's
`sh_addralign` (merged class alignment = max over inputs). Named
input sections (e.g. `.init.text`) merge into their class and the name
is dropped — a measured divergence from era `ld`, invisible on every
sealed face (no final-path input carries section attributes).

## Symbol resolution (§4.7)

1. Referenced symbol defined in no input (blob included) → loud rc 3
   naming the symbol. Unreferenced undefined declarations do not error.
2. Same global STRONG definition in two inputs → loud rc 3 naming the
   symbol and the first definer.
3. Weak + strong (any order) → strong wins.
4. Weak + weak → first in input order wins, no diagnostic.

## Relocations

Subset: `R_X86_64_64` (1), `R_X86_64_PC32` (2), `R_X86_64_PLT32` (4),
`R_X86_64_32` (10), `R_X86_64_32S` (11) — measured numerically against
`as` 2.38 (`readelf -r`), not assumed. `S + A`, minus `P` for PC32/PLT32.
Any other type is a loud rc 3 naming the type.

## COMMON symbols

`SHN_COMMON` symbols are allocated into the data class in input order
(alignment = symbol value, size = symbol size).
