# FeX UI motion

This is the motion layer for FeX's menu and future categorized click GUI. It is
an incremental layer over `CUi`/`CUIRect`; it does not replace the immediate-mode
UI toolkit and it does not change gameplay or the network protocol.

## Current checkout map

| Area | Anchor | Status |
| --- | --- | --- |
| Spring tokens and presets | `src/game/client/ui_anim_tokens.h` | Implemented |
| Spring, animator registry and driver | `src/game/client/ui_anim.h`, `ui_anim.cpp` | Implemented |
| Shared draw helpers (check mark, pill/blob) | `src/game/client/ui_anim_draw.h`, `.cpp` | Implemented; buttons no longer draw a hard shadow |
| Menu shell and page slide | `src/game/client/components/menus.cpp` (`CMenus::Render`, `SetSettingsPage`, `SetMenuPage`, `SetShowStart`) | Implemented |
| FeX buttons, cards, nav, player card, toggles | `src/game/client/ui.cpp` (`CUi::RenderFeXButtonSurface`, `DoFeXButton`), `menus_start.cpp` | Implemented |
| Settings search and the animated category accordion | `src/game/client/components/menus_settings.cpp` | Implemented |
| FeX, Theme and Info pages with scroll regions | `src/game/client/components/menus_settings_fex.cpp` | Implemented |
| Glass opacity and frosted cap | `src/game/client/ui_theme.cpp` (`CUiTheme::Style`) | Implemented |
| Backgrounds and dim | `src/game/client/components/menu_background.cpp` | Implemented |
| Offline harness | `src/test/ui_anim_test.cpp` | Implemented |

The per-frame driver is `CAnimations::Get().Update(Client()->RenderFrameTime())`
in `CGameClient::OnUpdate`. Render code only sets targets; it never advances a
spring itself.

## Tokens and presets

All interaction durations and spring constants live in `ui_anim_tokens.h`.
Presets are exposed as `SMOOTH`, `SNAPPY`, `GEL`, `BOUNCY` and `CALM`; the header
also defines travel distances, settle thresholds and the 30-second registry
lifetime.

A spring integrates fixed 1/240 s substeps from an internal time accumulator.
This is why the settle curve is independent of the render rate: 30, 60, 120 and
144 Hz all advance the same physical substeps. Retargeting with
`SetTarget(target, true)` preserves both the current value and velocity, so a
hover can reverse mid-flight without a restart.

## Profiles and config

| Variable | Values | Behaviour |
| --- | --- | --- |
| `fex_ui_animations` | 0/1 | Master toggle for the kit |
| `fex_ui_motion` | 0 Off, 1 Reduced, 2 Full | Off snaps every state; Reduced keeps opacity-only motion; Full uses spring travel |
| `fex_ui_anim_speed` | 50–200% | Scales spring stiffness and damping |
| `fex_ui_anim_debug` | 0/1 | Small overlay with active/total animator count |
| `ui_button_style` | 0 Soft, 1 Glass, 2 Outline | Surface painted by every FeX button |

The UI theme settings under **Settings → FeX → Theme** expose theme, glass
strength, liquid/frosted/normal opacity, shine and the button style. The **FeX**
tab holds the main-menu background, dim, camera and motion profile; the
**Info** tab holds the version, feature list and links. Frosted glass strength is
capped at 50% in `CUiTheme::Style` regardless of the saved slider value.

Settings are organised as four category buttons (Player, DDNet, TClient, FeX)
in the rail. Each header has a chevron that turns from right to down while that
category's page buttons unfold underneath it; the list height, row offsets and
arrow share one spring per category. The rail search field filters every page by
localized name and a small English keyword list.

The main-menu cards and the edit menu use clipped spring reveals: the right rail
unfolds from the top, and opening or closing the editor crossfades the two
clipped regions. Buttons themselves draw no drop shadow; a lit edge and the
glass pass provide depth without an opaque box behind accent controls.

## Verification performed in this checkout

Build command (MSVC/Ninja, project-local `build/`): passed, linked `FeX.exe`.

Offline harness:

```text
[ui_anim] dt=1/30  settle=0.7250s peak=0.9990
[ui_anim] dt=1/60  settle=0.7250s peak=0.9990
[ui_anim] dt=1/120 settle=0.7250s peak=0.9990
[ui_anim] dt=1/144 settle=0.7250s peak=0.9990
[  PASSED  ] 5 tests.
```

The harness also asserts that retargeting preserves value and velocity, that a
settled spring stays settled, that Off snaps instantly, and that
`CAnimations::ActiveCount()` returns to zero after interactions settle.

## Not verified here

- No menu or in-game surface was rendered on a display or Xvfb in this checkout.
  The Windows host used for the build has no menu renderer available, so the
  visual result, hover reversal, popup reveal and glass appearance are
  **unverified**.
- Stock DDNet/TClient list boxes, scroll regions, popup helper widgets, tooltips,
  edit boxes, MOTD, chat, HUD, scoreboard and connecting screen do **not** yet use
  the kit. They inherit none of the new motion. This is the next integration
  pass, not a completed claim.
- No gameplay, demo playback, server connection or live in-game test was run.
  In-game surfaces named in the design brief are not implemented yet.

## Follow-up for the categorized click GUI

`s_aCategories` in `menus_settings.cpp` is the single grouping model for
settings. A future click GUI can reuse the same categories, the `CUiTheme`
surface module, the dropdown pattern and `CAnimator` entries keyed by stable
control ids without introducing a second animation clock.
