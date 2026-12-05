# Changelog

All notable changes to FeX are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
FeX versions use a calendar year and a release counter, so `2026.1-beta` is the
first beta release of 2026.

## [2026.1-beta] - 2026-12-06

### Added

- A glass interface: liquid glass that bends the backdrop and separates its
  colours, and frosted glass that blurs and desaturates it. Each surface type
  has its own opacity, and labels can use liquid or frosted text.
- A dashboard main menu with a navigation rail, a player card that shows your
  real tee skin, quick access cards, news and a status line.
- Five menu backgrounds: the animated map scene plus Aurora, Dusk, Mint and an
  accent background, with dim and widget controls in the dashboard editor.
- Three button surfaces (soft, glass and outline), picked live in FeX settings.
- The FeX ClickGUI: one overlay for every FeX feature, opened with right shift.
  Categories and module cards unfold, the search field filters every module,
  and the red surface drifts while it is open. It only lists FeX features.
- Two ClickGUI cursors, the default arrow or a FeX dot with a ring, with their
  own colour and size.
- FeX Fast input, measured in game ticks: every extra tick removes a tick of
  visible delay, up to five. It has a smoothing slider, an automatic safety
  margin and an option to give other players the same lead.
- A FeX 1v1 mode: name both sides, choose the points needed to win, and a side
  scores when the other side stays frozen for the point delay. The score and the
  tracked players sit under the timer, and the panel opens from the ClickGUI.
- Quick actions on a radial wheel, a ten-slot hotbar or a searchable palette,
  built from saved console sequences with conditions, toggles, cooldowns, delays
  and paired key commands. A safety gate blocks rcon, quit, restart and exec.
- A Passwords page for saved server logins that sends the server's `/register`
  or `/login` command.
- Discord rich presence built from format strings, so your profile can show the
  version, server, map, name, clan, skin and player count.
- An in-game updater that reads FeX releases from GitHub and only offers an
  update when the newest release is newer than the running version.
- English and German, with a language switch in FeX settings.
- FeX settings split into FeX, Theme and Info pages, saved in their own file
  instead of the DDNet and TClient settings files.
- Shared eased menu animations with motion profiles, a speed setting and a debug
  overlay.

### Changed

- The settings page matches the dashboard: a rail with four categories that
  expand in place, a search field, and the active page on its own card.
- The escape menu leads with the server name, map, game type and live player
  count. Its frame hugs the tab bar on the Game page and opens to the full
  panel for Players, Server info, Browser, Ghost, Call vote and Settings.
- The server browser, LAN and favorites pages share one layout: a page title,
  the list, a status bar, and Filters, Info and Friends tabs.
- Buttons are one clean fill with an eased hover and press, and the main-menu
  rows animate their accent bar, icon and label.
- PLAY, Enter and P open the server browser directly, without a preview card.
- Hover, press, selection, page changes and the settings accordion follow one
  smooth curve without bounce or overshoot.
- Dashboard cards and the edit panel swing over instead of sliding, and the news
  card follows the same motion.

### Improved

- The ClickGUI has a themed search field, no stray glow behind the panel, and
  opens on Gameplay instead of an empty category.
- The ClickGUI scrollbar is a hairline track that is lit from a bright red top
  down to its white dot handle and stays unlit below it, so it reads as progress
  through the list. The handle eases into place instead of snapping.
- The ghost page uses the FeX card layout, with sortable columns, striped rows,
  an active marker and the refresh, directory and activate actions.
- Pill switches share one geometry, so the knob never overlaps its track, and
  switches that show a value are wide enough for their digits.
- Player skins, flags and colours resolve only for the players actually drawn.

### Fixed

- Menu animations ran too fast whenever the update and render rates differed.
- Hover and press animations restarted on every frame instead of following their
  curve.
- Buttons drew a white frame around a black box and split short controls with
  highlight bands.
- The player card drew an accent tile behind the skin and a stray outline.
- The menu background dim ignored the map background, and switching backgrounds
  could reuse a stale camera.
- Settings could open a category that no longer exists.
- The news card's Read button collapsed to a thin strip, and the edit panel's
  button-style row slid underneath Reset and Done.
- Buttons sampled the scene through their glass pass and left a dark band under
  them.
- The ClickGUI scrollbar ignored the mouse wheel and clicks. It now reads the
  wheel and the mouse directly, jumps to a click and follows the drag.
- The in-game menu drew its page card on top of the animated frame, so switching
  between Game, Players and Server info showed two frames at once. The animated
  frame is now the only one.
