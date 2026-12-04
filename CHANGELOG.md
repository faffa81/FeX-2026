# Changelog

All notable changes to FeX are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Versions use year-based versioning (`YEAR.RELEASE[.PATCH]`), starting at 2026.1.

## [Unreleased]

### Added

- FeX settings page with a live theme picker, glass strength and shine sliders, the
  menu scene switches and the FeX about/links section.
- Reusable `ui_theme` module behind the UI: liquid glass, frosted glass and normal
  panels resolve to one `SUiThemeStyle`, so the menus and a future click GUI can
  share the same surfaces.
- Animated map scene for the main menu: the selected menu map is rendered with the
  player's tee, eases between checkpoints, and moves the scene for the hovered quick
  play server with a camera move and a deterministic colour grade. `ui_menu_scene=0`
  restores the classic camera orbit.
- Quick play rows on the dashboard, filled from the internet server list, which
  connect on click and drive the menu scene preview on hover.
- `docs/plans/server-browser-map.md`: a plan for a DDNet-style server browser with
  a full-window map preview and a spawn expansion on Play.

### Changed

- TClient-specific UI labels, the settings rail tab and the config domain are
  back to "TClient"; FeX has its own settings page instead.
- Reworked the liquid glass shader: flowing fbm normals, edge lensing, chromatic
  dispersion, a moving specular sweep and a denser frosted blur. Hovered buttons
  now get their own small glass pass instead of a painted rectangle, and every
  button has a diagonal light band.
- Replaced `cl_glass_ui`, `cl_glass_mode` and `cl_glass_strength` with `ui_theme`
  (`0` liquid, `1` frosted, `2` normal), `ui_glass_strength` and `ui_shine`.
- The glass panel is themed and can fall back to a flat surface when the shader is
  unavailable; hovered buttons keep a visible hover fill in that case.

### Fixed

- The quick play server list is warmed up on the start page even when scene
  previews are disabled, and quick play guards against servers without an address.
- Leaving the start page while a quick play row is hovered now ends the scene
  preview instead of leaving the background stuck on the server preview.
- The classic menu camera orbit behind `ui_menu_scene=0` advances again. Page
  changes no longer restart its animation every frame, and the scene preview
  stays inside the menu map instead of showing the void past its edges.
- Quick play rows and dashboard buttons now share one surface painter, so rows
  keep a visible hover fill in the normal theme. The FeX page shortens its notes
  and warns when the glass shader is unavailable.
- Switching from the map scene back to the classic orbit no longer jumps across
  the rotation center, and opening the FeX page clears a quick play preview that
  was still active when the dashboard was left.
- Toggling `ui_menu_scene` in either direction now eases from the current camera
  instead of snapping between the scene and the classic orbit.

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
