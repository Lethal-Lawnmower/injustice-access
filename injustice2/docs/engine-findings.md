# Injustice 2: engine findings

Build: Steam app 627270, build id 21995972, `Binaries/Retail/Injustice2.exe`, 74,712,064 bytes, SHA-256
`bcc57c211ce246317f63ba5db40471ed66839b62d829ea8caa947fbd392df79a`, 64-bit, preferred base
0x140000000. Addresses below are offsets from the base (RVA). Everything is static analysis of
2026-12-12; nothing has been seen in the running game yet.

## Engine and files

- Unreal Engine 3 (package version 732, licensee 157), Scaleform GFx 4, Direct3D 11, DirectInput 8,
  XInput 9.1.0. Normal sections, readable code, class names (RTTI) present; no packer found.
- The program imports `DINPUT8.dll` only for `DirectInput8Create`, like Injustice 1.
- `Asset/*.xxx`: Oodle blocks. `tools/unpack.cpp` unpacks them with the game's own
  `oo2core_4_win64.dll` (run with Wine, game not needed). `tools/packages.py` reads them.
- Movies: 79 `SwfMovie` names, GFX version 15/17, ActionScript 3. The fight display and the main menu are in
  `UI_I_PERMANENTUI_ScriptAssets.xxx`, most others in their own `ui_*.xxx`.
- Scripts: 333 loose `MKScript/*.mko` with readable function names.
- `Coalesced.*` are encrypted, as in Injustice 1, and not needed.

## UI element class (`UIElement`, constructor 0x11E81B0(this, parent, name))

| Offset | Meaning |
|---|---|
| +0x08 | index into the serial table |
| +0x20, +0x28 | full path in the movie, `_root.a.b` (char*), length with the final zero |
| +0x30 | `GFx::Value*` of the clip: +0x10 interface, +0x18 type (&0x8F: 0xA = display object), +0x20 data |
| +0x38 | 1 = the call is queued for another thread |
| +0x50, +0x58, +0x5C | parent pointer, parent index, parent serial |
| +0x60 (`UIScreen` only) | `GFx::Movie*` |
| +0x68 (`UIScreen` only) | `FGFxMovie*`; its +0x08 is the movie name (char*), +0x10 the length, +0x48 `GFx::Movie*` |

A parent is valid while index < 6000 and `serials[index] == serial`; the table is at 0x43EC270.
`UIScreen` constructor 0x11E8380, destructor 0x11EA340. 0x1214530 walks to the root.
So every element leads to its movie name; the first game needed a hook on the loader for that.

## Functions that change the display

| RVA | Meaning | Injustice 1 |
|---|---|---|
| 0x1214CF0 | `GotoAndPlay(element, label)`, 680 callers | PlayLabel |
| 0x1214DA0 | `GotoAndPlay(element, frame)` | PlayFrame |
| 0x1214E40 | `GotoAndStop(element, label)` | StopAtLabel |
| 0x1214EF0 | `GotoAndStop(element, frame)` | StopAtFrame |
| 0x12175C0 | `SetText(element, wide text)`; reached by 0x1216370 (292 callers) | SetText |
| 0x12164E0 | `SetHtmlText(element, wide text)` | SetHtmlText |
| 0x1216550, 0x12165E0 | same with null allowed: null clears directly, bypassing 0x12164E0 | - |
| 0x1215030 | `Invoke(element, name)` | CallByName |
| 0x1215150 | `InvokeArgs(element, name, format, va_list)`; 0x1215130 is the variadic form | InvokeArgs |
| 0x12169E0 | `SetVisible(element, on)` | none |
| 0x1031C80 | `LoadMovie(engine, name, ...)` returns `FGFxMovie*`; appends `.gfx` | LoadMovie |
| 0x100B440 | `FGFxMovie` destructor | DestroyLoader |

Found through the class names of the queued versions (`ScaleformSetTextAsyncWork` and others, 0x32A7E00 to
0x32A8108). No other code calls the label and frame functions of the display interface. Three small
functions set text on a value without an element (0x700380, 0xDAB7C0, 0x120B870); nothing refers to them.
`tools/binary.py` does these lookups (functions, class names, references, disassembly).
