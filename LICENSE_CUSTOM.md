# FeX — License for the original FeX code

Copyright (c) 2026 faffa81

FeX is an independent, unofficial modification of [DDraceNetwork (DDNet)](https://github.com/ddnet/ddnet),
which is built on [Teeworlds](https://www.teeworlds.com/) and DDRace, and it starts from
[Tater Client (TClient)](https://github.com/TaterClient/TClient).

This file covers **only** the code, build files, documentation and translations that FeX itself
adds or changes. Everything that comes from upstream stays under its own license, which is
unchanged and always takes precedence. See [Upstream licenses](#upstream-licenses-unchanged)
below.

## The zlib/libpng license

All original FeX code and every FeX change is released under the zlib/libpng license, the same
license DDNet and Teeworlds use, so the two can be combined without a conflict:

```
Copyright (c) 2026 faffa81

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
  claim that you wrote the original software. If you use this software
  in a product, an acknowledgment in the product documentation would be
  appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
  misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

## What this license covers

New files created for FeX carry this line at the top of the file:

```
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
```

Files that carry the line are FeX code: either created for FeX, or an upstream file that FeX
changed. `src/game/client/ui_scrollregion.h` and `src/game/client/ui_scrollregion.cpp` are upstream
files that carry it only as a modification mark, so their copyright stays with their authors and
they are not listed below.

Every FeX-created file, at the time of writing:

| Area | Files |
| --- | --- |
| ClickGUI | `src/game/client/components/fex/clickgui/fex_clickgui.h`, `src/game/client/components/fex/clickgui/fex_clickgui.cpp`, `src/game/client/components/fex/clickgui/fex_modules.h`, `src/game/client/components/fex/clickgui/fex_modules.cpp` |
| 1v1 panel | `src/game/client/components/fex/duel.h`, `src/game/client/components/fex/duel.cpp` |
| Fast input | `src/game/client/components/fex/fastinput/fex_fastinput.h`, `src/game/client/components/fex/fastinput/fex_fastinput.cpp` |
| FeX settings page | `src/game/client/components/fex/settings/settings_fex.cpp` |
| Quick actions | `src/game/client/components/fex/quickactions.h`, `src/game/client/components/fex/quickactions.cpp`, `src/game/client/components/fex/quickactions_plan.h` |
| Saved logins | `src/game/client/components/fex/passwords.h`, `src/game/client/components/fex/passwords.cpp` |
| HUD editor | `src/game/client/components/fex/hud/hud_editor.h`, `src/game/client/components/fex/hud/hud_editor.cpp` |
| HUD surfaces | `src/game/client/components/fex/hud/hud_style.h`, `src/game/client/components/fex/hud/hud_style.cpp` |
| Hidden extras | `src/game/client/components/fex/easter_eggs.h`, `src/game/client/components/fex/easter_eggs.cpp` |
| FeX UI layer | `src/game/client/components/fex/ui/fex_ui.h`, `src/game/client/components/fex/ui/fex_ui.cpp` |
| Glass theme | `src/game/client/ui_theme.h`, `src/game/client/ui_theme.cpp` |
| Widgets | `src/game/client/ui_widgets.h`, `src/game/client/ui_widgets.cpp` |
| Motion kit | `src/game/client/ui_anim.h`, `src/game/client/ui_anim.cpp`, `src/game/client/ui_anim_draw.h`, `src/game/client/ui_anim_draw.cpp`, `src/game/client/ui_anim_tokens.h` |
| Toasts | `src/game/client/ui_toast.h`, `src/game/client/ui_toast.cpp` |
| Discord presence | `src/engine/client/discord_presence.cpp` |
| FeX config variables | `src/engine/shared/config_variables_fex.h` |
| Versioning | `cmake/FeXVersion.cmake` |
| Tests | `src/test/fex_fastinput_test.cpp`, `src/test/ui_anim_test.cpp`, `src/test/quickactions_test.cpp` |
| FeX translations | `data/fex/languages/german.txt` (CC-BY-SA 3.0, like the other language files) |

FeX also **modifies** existing upstream files (the menus, the shared UI, the scroll region, the
game client, the build files, and so on). A modified file keeps its original copyright header
exactly as it was; where it has one, the FeX change is marked by the secondary line
`// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)`
underneath it. Most DDNet files carry no per-file header at all, so for those this file and the
README are the notice that FeX is an altered version, as zlib/libpng condition 2 asks. The
upstream work in any such file stays under the upstream license.

Translations added under `data/fex/` are FeX content and follow the same license as the other
language files in `data/languages/`, CC-BY-SA 3.0.

## Upstream licenses (unchanged)

None of the following is relicensed by FeX. FeX does not remove, rewrite or weaken any upstream
copyright notice or license file.

| Component | License | Where it is stated |
| --- | --- | --- |
| Teeworlds (2007–2014 Magnus Auvinen), DDRace (2010–2011 Shereef Marzouk), DDNet (Dennis Felsing and contributors) | zlib/libpng | [`license.txt`](license.txt) |
| Tater Client (TClient), the fork FeX starts from | DDNet's zlib/libpng `license.txt`, unchanged | [`license.txt`](license.txt), [TClient](https://github.com/TaterClient/TClient) |
| Content under `data/` (maps, assets, skins, language files) | CC-BY-SA 3.0, except the asset, font, language and skin files, which state their own license (CC-BY, CC0, zlib and others) | [`license.txt`](license.txt), `data/*/license.txt` |
| Bundled fonts (DejaVu, Font Awesome, Glow Sans, Noto Emoji, Source Han Sans) | SIL Open Font License 1.1, Bitstream Vera and Arev notices | `license.txt` |
| Stripped third-party libraries under `src/engine/external/` (GLEW, json-parser, ChaiScript, regex, zlib, tinyexpr, …) | their own licenses, mostly BSD or zlib/libpng | each library's `LICENSE*` and `license.txt` |
| Prebuilt libraries in `ddnet-libs/` | their own licenses | `ddnet-libs/`, upstream DDNet |
| DDNet and community maps, skins and assets | per-file, listed in the `license.txt` next to them | `data/maps/license.txt`, `data/skins/license.txt`, `data/assets/entities/license.txt` |
| FeX logo and application icons | artwork by tela, SVG by solly; not covered by the code license | `other/icons/`, this file |

## Keeping this file with the software

zlib/libpng asks that the notice is not removed from a source distribution. Release archives built
with CPack bundle `license.txt`, `LICENSE_CUSTOM.md`, `README.md` and `data/` automatically (see
[`CMakeLists.txt`](CMakeLists.txt)), so a binary release carries every license it needs. If you
redistribute FeX yourself, keep those files next to the binaries.

## Questions

FeX is an unofficial modification and is not affiliated with or endorsed by the DDNet team. For
anything about the upstream code, its authors and their license are the ones to ask; see
<https://github.com/ddnet/ddnet>.
