# FeX UI motion

This is the motion layer for FeX's menu and future categorized click GUI. It is
an incremental layer over `CUi`/`CUIRect`; it does not replace the immediate-mode
UI toolkit and it does not change gameplay or the network protocol.

## Current checkout map

| Area | Anchor | Status |
| --- | --- | --- |
| Easing tokens and presets | `src/game/client/ui_anim_tokens.h` | Implemented |
| Eased value, animator registry and driver | `src/game/client/ui_anim.h`, `ui_anim.cpp` | Implemented |
| Shared draw helpers (check mark, pill/blob) | `src/game/client/ui_anim_draw.h`, `.cpp` | Implemented; buttons no longer draw a hard shadow |
| Menu shell and settings page card transition | `src/game/client/components/menus.cpp` (`CMenus::Render`, `SetSettingsPage`, `SetMenuPage`, `SetShowStart`), `menus_settings.cpp` (`CMenus::RenderSettings`) | Implemented; only the page card eases in, the shell stays put |
| FeX buttons, cards, nav, player card, toggles | `src/game/client/ui.cpp` (`CUi::RenderFeXButtonSurface`, `DoFeXButton`), `menus_start.cpp` | Implemented |
| Settings search and the animated category accordion | `src/game/client/components/menus_settings.cpp` | Implemented |
| FeX, Theme and Info pages with scroll regions | `src/game/client/components/menus_settings_fex.cpp` | Implemented |
| Glass opacity and frosted cap | `src/game/client/ui_theme.cpp` (`CUiTheme::Style`) | Implemented |
| Backgrounds and dim | `src/game/client/components/menu_background.cpp` | Implemented |
| Offline harness | `src/test/ui_anim_test.cpp` | Implemented |

The per-frame driver is `CAnimations::Get().Update(Client()->RenderFrameTime())`
at the top of `CGameClient::OnRender`, so a curve advances exactly once per
rendered frame with the interval that actually elapsed. It must not run from
`OnUpdate`: that runs at the update rate, and feeding it the render interval
makes every tween finish early whenever the two rates differ. Render code only
sets targets; it never advances a curve itself.

## Tokens and presets

All interaction durations and easing presets live in `ui_anim_tokens.h`.
Presets are exposed as `SMOOTH`, `SNAPPY`, `GEL`, `BOUNCY` and `CALM`; the header
also defines travel distances, settle thresholds and the 30-second registry
lifetime.

Each preset is a duration, not a stiffness. A value moves from its current point
to its target with `t * t * (3 - 2t)` smoothstep over that duration: slow at both
ends, fastest in the middle, never past the target. Time is advanced from frame
time, so 30, 60, 120 and 144 Hz sample the same curve. Retargeting starts a new
curve from the value currently on screen, so a reversed hover continues without
a jump or a change of direction at the old target.

## Profiles and config

| Variable | Values | Behaviour |
| --- | --- | --- |
| `fex_ui_animations` | 0/1 | Master toggle for the kit |
| `fex_ui_motion` | 0 Off, 1 Reduced, 2 Full | Off snaps every state; Reduced keeps opacity-only motion; Full uses eased travel |
| `fex_ui_anim_speed` | 50–200% | Scales how fast animation time is consumed |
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
arrow share one eased value per category. The arrows are drawn after the rail
rows, with a dark underlay, so no button or unfolding page covers them. The rail
search field filters every page by localized name and a small English keyword
list.

The main-menu cards and the edit menu hand over with a light swing. One `CSwing`
value (`CAnimations::CardsSwing`) carries the turn: the leaving panel rotates up
and out to the left, the arriving one rises from the right, and both use the
same eased curve so they stay exactly apart; the news card offsets itself by the
room the editor takes, so it follows the swing rather than jumping when the rail
is measured again. A small accent arc, its dot running from twelve o'clock
counter clockwise to six, marks the handover. Reduced motion snaps the turn. Buttons are solid and draw no glass pass or drop shadow, so a
dark menu-map sample cannot leave a black band under them; cards keep the glass
pass and controls use a lit edge and inset fill.

## Verification performed in this checkout

Build command (MSVC/Ninja, project-local `build/`): passed, linked `FeX.exe`.

Offline harness:

```text
[ui_anim] dt=1/30  settle=0.2667s peak=1.0000
[ui_anim] dt=1/60  settle=0.2500s peak=1.0000
[ui_anim] dt=1/120 settle=0.2417s peak=1.0000
[ui_anim] dt=1/144 settle=0.2431s peak=1.0000
[  PASSED  ] 6 tests.
```

The harness also asserts that the curve is monotonic without overshoot, that the
midpoint of a smoothstep is halfway, that retargeting keeps the current value,
that a settled value stays settled, that Off snaps instantly, and that
`CAnimations::ActiveCount()` returns to zero after interactions settle.

The Windows host rendered and captured the start menu with this build. The dark
band under the top-right buttons was gone after removing the button glass pass,
and the animation debug overlay sat in the top centre instead of behind them.

## Not verified here

- The settings page itself was not opened in that capture session: the temporary
  settings-preview window started minimised, and switching the user's desktop
  windows was out of scope. The final chevron position and the accordion's live
  feel are therefore **unverified** on screen.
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
