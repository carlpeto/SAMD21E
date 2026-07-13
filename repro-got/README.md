# Embedded Swift emits GOT-relative relocations for a static bare-metal target

## Summary

For the freestanding target `armv6m-none-none-eabi` (Cortex-M0+, `thumbv6m`),
Embedded Swift emits its module with **`PIC Level 2`** and references imported C
functions (and `__stack_chk_guard`) through the **GOT** (`R_ARM_GOT_PREL`),
even though there is no dynamic loader. The Clang importer, for the *same*
triple, defaults to **no-PIC** and uses direct/absolute relocations.

On bare metal nothing initializes the `.got`, so the GOT-resident pointers are
uninitialized RAM at boot. An indirect call through such a pointer (`blx rN`)
jumps to garbage → **HardFault**. Whether a given call site uses a direct `bl`
(`R_ARM_THM_CALL`) or the GOT (`R_ARM_GOT_PREL`) depends on optimizer/inlining
decisions, so the fault appears/disappears when unrelated code nearby changes —
a Heisenbug.

## Toolchain

- `swiftc` from `org.swift.64202605271a`
  (`swift-DEVELOPMENT-SNAPSHOT-2026-05-27-a`), `Apple Swift 6.5-dev`.
- Also reproduces with the 6.3.2 release toolchain.

## Reproduce

```sh
swiftc -target armv6m-none-none-eabi \
  -enable-experimental-feature Embedded -wmo -parse-as-library -Osize \
  -import-bridging-header mmio.h -c repro.swift -o repro.o

readelf -r repro.o | grep R_ARM_GOT_PREL
```

Observed (bug):

```
00000050  R_ARM_GOT_PREL   reg_write
000000b8  R_ARM_GOT_PREL   __stack_chk_guard
...
```

IR module flag confirms the cause:

```sh
swiftc <same flags> -emit-ir repro.swift | grep 'PIC Level'
# !{i32 8, !"PIC Level", i32 2}
```

`reg_write` is declared `local_unnamed_addr` but **not `dso_local`**, so under
PIC level 2 the reference is forced through the GOT.

## Workaround (makes GOT vanish)

```sh
swiftc <same flags> -Xcc -fno-pic -c repro.swift -o repro.o
readelf -r repro.o | grep -c GOT      # -> 0
```

With `-Xcc -fno-pic` the `PIC Level` module flag is gone and every reference is
a direct `R_ARM_THM_CALL` / `R_ARM_ABS32`. No `.got` section is produced.

## Files

- `mmio.h`    — bridging header declaring two external C functions.
- `repro.swift` — 9 lines calling them; produces `R_ARM_GOT_PREL`.
