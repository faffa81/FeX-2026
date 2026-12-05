# Changelog

All notable changes to FeX are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Versions use year-based versioning (`YEAR.RELEASE[.PATCH]`), starting at 2026.1.

## [Unreleased]

### Added

- The 1v1 panel opens from the 1v1 module in the ClickGUI; F7 is no longer
  bound. The panel is compact and uses the ClickGUI's red gradient.
- A FeX 1v1 mode keeps a duel score with one or two names on each side: your own
  name and an optional teammate, the enemy and an optional mate. The match is
  started from the ClickGUI or the 1v1 panel, and freeze scoring gives a side
  the point only after the other side stayed frozen in a team for the configurable
  point delay (2 seconds by default), so a spawn freeze does not score. The score
  sits under the timer with the number of tracked players, and the names can be
  typed or picked from the players on the server.
- FeX settings have a language switch for English and German, and the FeX
  pages, the ClickGUI, the dashboard and the TClient feature pages are
  translated into German. Other languages still show the English text on
  these pages for now.
- Saved server logins live in a new Passwords page under FeX settings: each entry stores a name and
  password, suggests a password, and sends the server's /register or /login
  chat command (with or without the name).
- Quick actions open from a radial wheel, a ten-slot hotbar or a searchable palette,
  and a Quick Actions page under FeX settings lists them with Run, Dry run and Remove. Risky actions ask
  for a second press before they run.
- TClient Quick Actions run named sequences of local console lines: any number
  of steps in order, quoted arguments, `$name`/`$clan`/`$team`/`$map` values,
  conditions, persistent toggles, cooldowns, delayed steps and paired
  `+`/`-` commands. Actions are authored with the `quickaction_*` console
  statements (also what the settings file stores), `quickaction_simulate`
  prints the resolved lines without running them, and
  `quickaction_import_bindwheel` turns existing bindwheel entries into
  one-liners. A safety gate blocks `rcon`, `quit`, `exit`, `restart` and
  `exec` while `fex_qa_safe_mode` is on.
- Discord rich presence shows the FeX logo, the client version, the map, your
  name and clan, the tee you play with and how full the server is. The text is
  built from format strings (`fex_rpc_details`, `fex_rpc_state`,
  `fex_rpc_large_text`) with `%map%`, `%players%`, `%name%`, `%skin%` and
  friends, so you decide what your profile shows; `fex_rpc_large_image` picks
  the picture.
- The in-game updater reads releases from GitHub. It compares the newest
  release tag with the version you run and only then offers an update, which it
  downloads from that release, so a new release reaches players without a new
  build having to be installed by hand.
- Settings use a four-button category accordion: Player, DDNet, TClient and FeX
  each carry a chevron that turns from right to down while that category's page
  buttons unfold beneath it. The rail still has a search field that matches
  every settings page by name and keyword.
- FeX settings now have separate **FeX**, **Theme** and **Info** tabs. All three
  pages scroll, and the Info tab links the GitHub repository, the changelog,
  Discord and the DDNet website.
- `ui_button_style` with soft, glass and outline button surfaces, selectable
  live in Settings → FeX → Theme with a preview.
- Five main-menu backgrounds: the animated menu map plus Aurora, Dusk, Mint and
  an accent-tinted background. The dashboard editor controls the background,
  dim and widgets; the accent background has its own colour picker in Settings
  → FeX.
- Per-surface glass opacity for liquid, frosted and normal glass. Frosted glass
  strength is always capped at 50% while the saved slider can stay higher, so
  switching themes back and forth keeps the theme's own cap.
- Reusable eased animation kit in `ui_anim.cpp`, `ui_anim_tokens.h` and
  `ui_anim_draw.cpp`: timed smoothstep curves that are frame-rate independent,
  a stable animator registry, fixed motion profiles, shared draw helpers and an
  offline GoogleTest harness for settle time, interruption and idle cost.
- `fex_ui_animations`, `fex_ui_motion`, `fex_ui_anim_debug` and
  `fex_ui_anim_speed` configuration, plus a small active-animation debug overlay.
- The real FeX app icon and version in the top-left corner. The player card
  renders the actual skin, with its eyes following the cursor, and Join Discord
  opens the FeX invite.
- The dashboard cards fade out and back in while they drop, instead of being
  cropped away by a shrinking clip.
- The edit panel fades in and out on the same curve as the cards, so opening and
  closing it reads as one motion instead of a panel that pops in and vanishes at
  the end of its slide.
- The editor now slides in from the right and the dashboard cards drop in from
  above instead   of unfolding; the PLAY card no longer gets pushed out of the rail by the
  editor's height.
- The PLAY label is white like every other card label, instead of the dark
  contrast colour the theme derived for bright accents.
- The dashboard cards and the edit menu turn over like a light swing: the
  leaving panel rotates up and out to the left while the one taking its place
  rises from the right, the news card follows the swing instead of jumping, and
  a small accent arc turns counter clockwise above the handover. One new
  `CSwing` curve drives all of it.
- The FeX ClickGUI: one overlay for every FeX feature, opened and closed with
  right shift or from Settings → FeX. HUD, Gameplay and Visuals categories
  expand and collapse, module cards unfold their settings with an animated
  height instead of snapping open, a search field filters every module, and the
  red gradient surface drifts while it is open. It can use liquid glass,
  frosted glass or a solid surface, scales with the window instead of nearly
  filling it, and keeps its cursor visible and moving while it is open. Only
  FeX's own features are listed, so it never repeats stock DDNet or TClient
  settings, and closing the panel fades it out instead of cutting it away.
- A menu in the ClickGUI header opens the FeX settings, Discord, GitHub and the
  changelog; its dropdown grows and fades in and out. The FeX settings page
  carries the same entries as one row of buttons, so both GUIs reach the same
  destinations.
- Two ClickGUI cursors: the default arrow or a FeX dot with a ring, with its own
  colour and size, picked in Settings → FeX → Theme.
- FeX Fast input: input prediction measured in ticks instead of milliseconds.
  1.00 tick is the normal lead and every extra tick removes another tick of
  visible delay, up to five ticks, with a smoothing slider, an automatic safety
  margin and an option to apply the same lead to other players. The lead you set
  is the lead you see, turning it on applies it at once instead of easing up from
  zero, and it turns the TClient fast input off, so the two predictions never run
  against each other. The toggle and the lead have their own section in
  Settings → FeX, next to the menus, so the ClickGUI is optional.
- Liquid and frosted glass text. Labels can be drawn with a glossy liquid fill
  or a frosted halo from the text renderer itself, so the treatment follows the
  glyphs instead of a plate behind them.
- FeX settings have their own file, `FeX/configs/settings_fex.cfg`, instead of
  sharing the DDNet and TClient settings files.
- The ClickGUI surface and its animated gradient are configured in Settings →
  FeX → Theme.

### Changed

- In the escape menu the FeX frame now hugs the tab bar on the Game page and
  expands to the full panel on the Players, Server info, Browser, Ghost, Call
  vote and Settings pages, easing open and closed. Hovering those tabs animates
  them like the offline browser tabs, and the Call vote page no longer shows a
  strip of the old tab bar.
- The server browser, LAN and favorites pages were rebuilt on one FeX layout: a
  page title above the list, the list and its status bar in separate cards, and
  labeled Filters, Info and Friends tabs. Server rows, sorted column headers and
  the other long lists use the FeX accent instead of the bright white highlight.
- The escape menu was rebuilt to match: it leads with the server name, map,
  game type and live player count above the actions, and every action uses the
  same pill buttons as the dashboard. The players, server info, vote and ghost
  pages use the same card surface.
- Hover motion uses the full ease-in-out curve (0.24 s) instead of the short
  press preset, and the classic menu buttons ease between their resting and hot
  colours instead of switching on the first frame under the pointer.
- Menu motion now uses timed smoothstep interpolation instead of springs. Hover,
  press, selection, page transitions, the settings accordion and the card/edit
  menu reveals follow one smooth graph with flat ends and no bounce or
  overshoot; reversing a hover starts a new curve from the current value.
- Settings category arrows are larger, have a dark underlay for contrast and are
  drawn after the rail rows so no button surface can cover them.
- PLAY, Enter and P now open the server browser directly. The separate browse
  card and the quick-play row list are gone, so there is one obvious path from
  the dashboard to the server list instead of a preview that could fail.
- The main menu no longer mirrors a selected server map. It renders the menu map
  with the player's tee, or one of the new generated backgrounds, and cannot show
  a stale "preview failed" state.
- Buttons are denser and more tactile: one clean fill with a single hairline on
  its top edge, plus eased hover and press. Labels are clipped instead of
  overflowing, and the main-menu rows animate their accent bar, icon and label
  on hover and selection.
- Dashboard cards use their own glass pass, so the liquid and frosted themes
  refract the scene under each card instead of only under the menu shell.
- Settings pages are grouped by category; the rail lists all four categories at
  once, and the active one expands its pages in place.
- Page transitions ease only the settings page card, in from the side of the
  page list that was just used. The menu shell, rail and search field no longer
  shift, so switching categories has no jump.
- The in-game updater reads releases from the FeX-2026 repository.

### Improved

- The ClickGUI has a visible red scrollbar, a search field that matches the red
  glass surface, and no stray rounded glow behind the panel. It opens on
  Gameplay instead of an empty category.
- The ghost page was rebuilt on the FeX card layout: a headline with the map and
  ghost counts, sortable columns, striped rows with an active marker and FeX
  buttons for activate, save, delete and activate all.
- Pill switches share one geometry in the main-menu editor, the FeX settings
  pages and the ClickGUI: the knob keeps an equal gap to the track on every side
  at both ends of its travel, so it can no longer overlap the track.
- Checkboxes that show a value instead of a check mark (0/1, FSAA samples) are
  now pills wide enough for their digits, so the number no longer runs into the
  label.
- Player rendering resolves skins, flags and colors only for players that are
  actually drawn instead of every one of the 64 client slots on every frame.

### Fixed

- Menu tweens no longer finish early. The motion driver was advanced from
  `CGameClient::OnUpdate`, once per update, but with the render frame time, so
  any difference between update and render rate made every animation run
  proportionally too fast and vanish after a frame or two.
- The player card no longer draws the accent tile behind the skin, and the
  square 1 px outline around the card is gone.
- Hover and press tweens restarting on every frame is fixed: render code retargets
  the same value each frame, and each retarget reset the elapsed time, so a
  hover moved one small step and then crawled the remaining distance instead of
  following its ease-in-out curve.
- Buttons no longer draw a white frame around a black box. The edge rectangle and
  the inset dark fill that produced it, and the white top highlight and black
  bottom shade bands that split short controls in half, are gone; each button is
  a single rounded fill.
- The menu background dim now applies to the classic menu map as well as the
  generated backgrounds, and switching between backgrounds no longer reuses a
  stale camera focus.
- Settings categories clamp an unknown or old config value to a real category
  and keep the active page in sync. `ui_settings_page` accepts the new FeX
  theme and info pages instead of clamping them away on load.
- The news card's Read button no longer collapses to a 10 px tall strip, and
  primary button labels are centered as an icon-and-text group.
- The edit menu's button-style row no longer slides underneath Reset and Done:
  the footer is reserved first and the rows are compacted to fit it.
- Buttons no longer draw the glass pass. The framebuffer sample behind a
  translucent pill picked up the dark menu map and left a black band under the
  Edit menu, PLAY and Read buttons; cards keep their glass and controls use a
  lit edge and inset fill instead.
- The animation debug overlay sits in the empty top centre instead of behind the
  Edit menu and console buttons, where its dark plate looked like a black box.
- The animation driver stops requesting frames once its values settle and snaps
  immediately when animations are off or reduced.
- Pill switches no longer overlap their track or their label. The knob is inset
  on every side, and a state that shows a number instead of a check mark gets a
  box wide enough for its digits.

### Notes

- The easing maths is verified offline at 30, 60, 120 and 144 Hz. The Windows
  build host can render the menu, but the settings page was not opened during
  the last visual pass, so the chevron and settings interactions still need a
  final in-client check.

## [2026.1-beta] - 2026-12-04

### Added

- Liquid glass and frosted glass in the UI. A new glass render pass copies the
  framebuffer that was drawn so far into a texture and draws it back through the
  `glass` shader, so the menu sits on a real glass surface instead of a flat
  rectangle.
- `data/shader/glass.vert` and `data/shader/glass.frag`. Liquid glass bends the
  backdrop towards the panel edges, separates the color channels like thick
  glass does, slowly flows and adds a caustic highlight on the lit edge. Frosted
  glass blurs the backdrop with a gaussian weighted disc kernel, desaturates it
  and adds grain.
- `cl_glass_ui` to toggle the glass surface, `cl_glass_mode` to pick
  `0` = liquid or `1` = frosted glass, and `cl_glass_strength` for the amount of
  refraction and blur.

### Changed

- This release is a beta, the version is `2026.1-beta`.
- The main menu is a dashboard now: a navigation rail with the player card,
  quick access and server browser cards, a news strip and a status line instead
  of the old stack of large vertical buttons.
- The settings page uses the same dashboard shell: a category rail with the
  page title, icons and a Back button on the left, the active page on its own
  card next to it and the restart hint on the rail once a setting needs one.

### Fixed

- Built and packaged clients include `data/shader/glass.frag` and `glass.vert`,
  so the glass surface works outside of the source tree instead of being
  silently disabled.

### Notes

- The glass pass needs the modern OpenGL 3.3 renderer. It is skipped without an
  error on Vulkan, OpenGL ES, multisampled framebuffers and older OpenGL
  versions, the menus then look exactly like before.

## [2026.1] - 2026-12-04

### Added

- FeX identity: the client is now FeX, forked from Tater Client 10.9.0
  (DDNet 20.1 base).
- `VERSION` file plus `cmake/FeXVersion.cmake` as the single source of truth for
  the FeX version.
- New FeX application icon for Windows (`FeX.ico`), macOS (`FeX.icns`) and Linux.
- `AGENTS.md` (agent and contributor rules) and `ROADMAP.md` (planned features).

### Changed

- The client executable is now `FeX.exe` instead of `DDNet.exe`.
- The client reports itself as `FeX 2026.1` instead of `TClient 10.9.0`, including
  the window title, desktop notifications and Vulkan application name.
- The web build's page title, favicon and script name follow FeX.
- The settings tab is now FeX, and the TClient config file button reads `FeX Settings`.
- Windows version information now carries the FeX version.
- CPack packages are named `FeX-2026.1-<platform>` and bundle `FeX.exe`.
- The Linux desktop entry now launches FeX.

### Fixed

- The Tater Client update check is disabled. FeX has no update feed, and the
  upstream service must never replace `FeX.exe` with a Tater Client build.

### Removed

- The unused upstream DDNet client icon resources.

### Notes

- The DDNet protocol version (20.1) is unchanged for server compatibility.
