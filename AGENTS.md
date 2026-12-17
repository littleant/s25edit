<!--
Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>

SPDX-License-Identifier: GPL-3.0-or-later
-->

# Guidance for AI agents ( & humans) working on this codebase

- **References over pointers for non-null params.** Use `T&` when a value must not be null; pointers only when null is valid. Applies to all newly added code.
- **No "same as s25client" justifications.** Every change must stand on its own merit — not because another codebase does it.
- **DRY aggressively.** If you copy-paste a third time, extract a helper.
- **Comments explain succinctly *why*, not *what*.** No AI-style comments referencing removed code, no restating the code.
- **Named constants, not magic numbers.** Use `constexpr` names or `enum [class]`
- **Use `Position`/`Extent`/`Rect`** (from s25client's `Point.h`/`Rect.h`) instead of raw `x,y,w,h` pairs — prevents x/y mix-up bugs.
- **Remove dead code when you touch it.** Don't leave commented-out duplicates "for reference".

## Codebase facts (expensive to rediscover)

- **Map geometry:** Odd rows are shifted half a triangle to the right relative to even rows. Mouse-to-vertex and mirroring math depends on this.
- **Map height must be even** to wrap around seamlessly because of the row shift.
- **Map terrain byte:** lower 6 bits = texture type, upper bits = flags; the harbor flag is set by the editor's harbour tool. Format details: WLD_reference.md.
- **Pictures** are addressed by their file and number (`makePicture`), so their numbers never change. The pictures of the landscape (`FILE_MAP`) are loaded again when the landscape changes; don't keep references to a `Picture` or `Texture` of them.
- `LandscapeObject` enumerators are the object types in the map files. `getLandscapeObjectPicture` returns their pictures (`MAPPIC_*`, `MIS2BOBS_*` etc.).


## Build & CI

- C++17, clang-format v10
- Builds as part of the [s25client](https://github.com/Return-To-The-Roots/s25client) super-project.
