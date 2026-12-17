---
name: amiga-abi
description: Add, change or check a function of translator.library or a command of narrator.device on all three systems at once - 68k function table and LVO, OS4 interface and 68k vectors, MorphOS trap gates. Use for any change to the public API of a BackToSay library or device.
---

The public API must stay identical for every caller: native programs and
legacy 68k programs running under emulation on OS4 and MorphOS. A function
that exists on one system and not on another, or a missing 68k entry point,
only shows up on real hardware. Follow every step, for every system.

## 0. Before starting

- Is this function or command in `docs/compat-contract.md`? If it changes
  legacy behaviour, stop and add or cite the rule first (compat-rule skill).
- New functions go **after** the last existing one. Never reorder, remove or
  reuse a slot: old programs call by offset. Devitt's v43 functions keep
  their slots (see the contract).

## 1. Single source of truth

- Edit `src/<component>/common/<component>.sfd`: name, registers, comment,
  version it appears in.
- Regenerate the derived files with the build (protos, inlines, OS4 XML,
  MorphOS gate list). Never hand-edit generated files.
- Implement the function once in `src/<component>/common/`, in plain C with
  explicit parameters. The per-system code only adapts the calling
  convention.

## 2. AmigaOS 3.x (68k)

- Entry with register arguments as declared in the .sfd (library base in a6).
- Add the entry to the function table in the position given by the .sfd.
- Check: `make PLATFORM=os3`, then the vamos test calling the new LVO.

## 3. AmigaOS 4.1 (native PPC + 68k callers)

- Interface method generated from the XML; the method receives the interface
  pointer, then the parameters.
- 68k callers: add the 68k stub for the same LVO in the 68k vector table, so
  that emulated programs reach the native code. Check the SDK documentation
  of the library manager and of the stub generator for the exact form.
- Check: `make PLATFORM=os4`; test from a native program and from a 68k
  program on the X5000.

## 4. MorphOS (native PPC + 68k callers)

- The vector table entry for each LVO is a trap gate that takes the 68k
  registers from the emulation context and calls the common C function. Use
  the gate style of the SDK examples, consistent across the library.
- Native PPC callers use the same table.
- Check: `make PLATFORM=mos`; test from a native program and from a 68k
  program on the Mac mini.

## 5. Devices (narrator.device)

- New commands: add them to BeginIO dispatch on all three systems, with the
  same reply rules (quick I/O or not, when io_Error is set, AbortIO).
- Unknown commands reply exactly as the original does (contract section 3;
  check with the oracle test, do not assume).

## 6. Finish

- Update `docs/compat-contract.md` (new function or command) and the
  developer appendix.
- `make check` must pass.
- Ask compat-reviewer to review the diff on all three systems; fix every
  "blocking" item before closing the task.
