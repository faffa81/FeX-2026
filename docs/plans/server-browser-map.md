# Server browser map preview

**Status: plan only.** Nothing in this document is implemented. The current server
browser is unchanged.

## Goal

Make the server browser feel like a place in the game rather than a table:

- the selected server's map fills the browser as a live scene;
- the server list becomes a sidebar over that scene;
- moving the selection eases the scene to the new map instead of swapping a thumbnail;
- pressing Play expands the preview toward the selected server's spawn point, shows
  the local tee there, and joins.

The existing internet/LAN/favourites/custom tabs, filters, columns, friend list and
connect behaviour stay. This is a new presentation layer around the same selection,
not a replacement for the server browser.

## Non-goals

- No new server-list backend and no change to DDNet's master/community protocol.
- No map preview inside a small card. The map is the page background.
- No preview in the in-game Escape-menu browser or demo playback. Only the offline
  main-menu browser shows maps.
- No true crossfade between two maps in the first version: there is no public
  render-target/FBO API in the graphics abstraction, and a second live map would
  double GPU memory. Use a short fade through the panel colour.
- No arbitrary URL from server data. Download endpoints come from the existing
  trusted configuration/community info only.

## Target interaction

### Layout

At a normal 16:9 window:

```
+---------------------------------------------------------------+
|  full-window map scene (camera fit to the selected map)       |
|  +---------------------------------------------------------+  |
|  | server sidebar (360-400 px, right or left, one card)    |  |
|  | tabs, compact list, selection info, filters, Play       |  |
|  +---------------------------------------------------------+  |
|  status strip (ping, players, map, community)                 |
+---------------------------------------------------------------+
```

- The map is drawn edge to edge, under a dark scrim so the sidebar and status text
  keep contrast. The scrim uses the active UI theme, so liquid/frosted glass still
  reads as glass here.
- The sidebar is a FeX card with a compact column set: flag, server name, players,
  ping. The current full column set needs roughly 410 px; a 360-400 px sidebar needs
  a compact mode. The full list remains available when the window is narrow, when
  the user disables previews, or through a "show full list" toggle.
- Tabs and the simple filter box stay above the list. Advanced filters move into a
  collapsible section, because the sidebar is the scarce dimension.
- The status strip at the bottom is the only place for long map/community names.

### Selection

- Selecting a row (mouse or keyboard) starts a debounced preview request (300-400 ms).
  Cursor movement through ten rows must not start ten downloads.
- The scene camera eases from the previous map's centre/zoom to the new map's fit
  view. Camera and scrim carry the transition; the map itself only has to be ready
  by the end of it.
- If the map changes, fade the old scene to the panel colour for ~120 ms, swap the
  owned map, then fade in for ~180 ms. If the user selects another row during the
  fade, cancel and restart.
- If the selected server already has the map loaded in the preview cache, skip the
  fade and only move the camera.
- If the map cannot be obtained or is rejected, keep the previous scene and show a
  small inline state in the sidebar: "Preview unavailable for this map". The browser
  still works; Play must not depend on the preview.

### Play and spawn expansion

- Play is one shared action used by the bottom button, Enter and double-click:
  `CMenus::JoinSelectedServer()`.
- If no preview is ready, connect immediately with the existing
  `Connect(g_Config.m_UiServerAddress)` path.
- If a preview is ready, run a ~400 ms expansion:
  1. the sidebar and status strip fade/slide out;
  2. the camera eases from the map fit to the spawn point at a close zoom;
  3. the local tee is drawn at the spawn, idle, facing into the map;
  4. the connection starts.
- If a disconnect confirmation would appear, skip the animation and connect at once.
  A confirmation must never be hidden behind a cosmetic transition.
- Input during the expansion cancels it and connects immediately.

## Current code seams

These are the integration points the plan is built on; no new subsystem is invented
where an existing one already fits.

### Browser

- `CMenus::RenderServerbrowser(CUIRect MainView)` —
  `src/game/client/components/menus_browser.cpp:1844`.
  - Changes the menu background position per tab at lines 1848-1869.
  - Lays out `ServerList`, `ToolBox` (205 px) and `StatusBox` (65 px) at 1902-1910.
  - Calls `RenderServerbrowserServerList`, `RenderServerbrowserStatusBox`,
    `RenderServerbrowserTabBar`, `RenderServerbrowserToolBox`.
- `CMenus::RenderServerbrowserServerList` — line 70.
  - One static `CListBox`; columns at 103-151.
  - `m_SelectedIndex = -1` at 276, assigned from `ListItem.m_Selected` at 307.
  - `DoEnd()` reports the new selection at 463; address is written to
    `g_Config.m_UiServerAddress` at 466-478.
- `CMenus::RenderServerbrowserStatusBox` — line 482; Play/Enter at 646-659 calls
  `Connect(g_Config.m_UiServerAddress)`.
- `CMenus::Connect` — 680; `CMenus::ConnectToServer` — 693.
- `CMenus::RenderServerbrowserInfo` — 1191; `SortedGet(m_SelectedIndex)` at 1193.
- `CMenus::SetMenuPage` — `menus.cpp:2565`; the place to stop a preview when the
  browser page is left.
- The in-game browser calls the same `RenderServerbrowser` from
  `menus_ingame.cpp:1242`, so `Client()->State() == STATE_OFFLINE` is a hard gate.

The preview should be driven **after** `RenderServerbrowserServerList` has updated
`m_SelectedIndex`, using a copied key (map name, CRC, size, address), never a stored
`CServerInfo *`. `SortedGet` pointers become invalid on refresh/sort.

### Map rendering

`CMenuBackground` is the working example of an independent map outside gameplay:

- `CMenuBackground::LoadMenuBackground` — `menu_background.cpp:177-303`.
  - Owns `m_pBackgroundMap` (`std::unique_ptr<IMap>`), `m_pBackgroundLayers`,
    `m_pBackgroundImages` from `CBackground` (`background.h:20-30`).
  - Load sequence: `m_pMap->Load(...)` (240-273), `m_pLayers->Init(m_pMap, true,
    true)` (279), `m_pImages->LoadBackground(m_pLayers, m_pMap)` (281),
    `CMapLayers::OnMapLoad()` (282).
- `CMapLayers` — `maplayers.h:12-23`. `m_pLayers`, `m_pImages`, `m_Type`,
  `m_OnlineOnly` are private and only `CBackground`/`CMenuBackground` are friends.
  A new preview class cannot reuse it without a third friend.
- `CMapLayers::OnRender` — `maplayers.cpp:47-67`; builds `CRenderLayerParams` from
  `GetCurCamera()` and calls `CMapRenderer::Render`.
- `CMapRenderer` — `src/game/map/map_renderer.h:17-19`; `Render` at
  `map_renderer.cpp:154-185` restores the previous screen mapping for
  `RENDERTYPE_FULL_DESIGN` (174-184). Still restore the UI mapping defensively.
- `CMapImages::LoadBackground` — `mapimages.h:57`; `CEnvelopeState` —
  `envelope_state.h:10-15`; both are needed by the renderer.

`CClient::LoadMap` (`src/engine/client/client.cpp:1258-1320`) must never be used for
a preview. It sets `STATE_LOADING`, stops demo recording, unloads the game map and
purges snapshots.

### Map acquisition

- `CServerInfo` (`src/engine/serverbrowser.h:26-127`) has `m_aMap` (128 bytes),
  `m_MapCrc`, `m_MapSize`, `m_aAddresses`/`m_NumAddresses`. It has **no SHA-256**.
- `CClient::LoadMapSearch` (`client.cpp:1346-1391`) already searches
  `maps/<name>.map`, `downloadedmaps/<name>_<sha>.map` and the legacy
  `downloadedmaps/<name>_<crc>.map`.
- During a normal join, a download only starts when the server supplied a SHA
  (`client.cpp:1770-1826`). The base URL is `cl_map_download_url` (default
  `https://maps.ddnet.org`) or the community's `map-download-url`.
- There is no browser-only download path today. This is new, isolated code.

## Proposed module: `CMapPreview`

A deep module owned by `CMenus` (or by `CGameClient` but explicitly driven by the
browser) with a small public surface:

```cpp
class CMapPreview
{
public:
    void Show(const SPreviewKey &Key);  // debounce, locate/download, load, start fade
    void Clear();                        // abort work, unload, stop showing
    void Update();                       // poll request, debounce, transitions
    void Render(const CUIRect &View);    // full-window map + scrim, restore UI mapping
    void BeginJoin(vec2 SpawnPos);       // sidebar out, camera to spawn, draw tee
    bool JoinTransitionDone() const;
    bool Ready() const;
};
```

Hidden inside: the request lifetime, filename sanitisation/cache key, CRC check,
`IMap`/`CLayers`/`CMapImages`/`CMapRenderer`, envelope state, camera fit, fade
state machine, scrim and tee. The browser never sees a map pointer or a graphics
resource. Tests can drive the state machine with an injected loader and a fake
clock; the real renderer stays behind the interface.

Suggested states:

```
IDLE -> DEBOUNCE -> (LOCAL | DOWNLOAD) -> VALIDATE -> LOAD -> FADE_IN -> SHOWN
                                                  \-> ERROR -> keep previous scene
SHOWN -> FADE_OUT -> (next map | IDLE)
SHOWN -> JOINING -> CONNECT
```

`BeginJoin` only sets the animation and returns; `CMenus` calls `Connect` when
`JoinTransitionDone()` or immediately on cancel/no-preview.

## Map loading and security

The map name, CRC and size in a server list are untrusted remote data. Treat the
map parser as unsafe input.

1. **Local first.** Reuse `LoadMapSearch` semantics (or extract its lookup into a
   pure helper) for `maps/` and `downloadedmaps/`. If a CRC-matching file exists,
   validate it by loading into the preview's own `IMap` and comparing
   `IMap::Crc()`, then skip the network.
2. **Debounce.** Only request after the row has been selected for 300-400 ms; abort
   when the selection changes or the page is left.
3. **HTTPS-only base + configured host.** Build the URL from `cl_map_download_url`
   or community info, never from a URL supplied by a server row. Reject non-HTTPS.
   Use `EscapeUrl` for the name and `str_valid_filename` for the cache name.
4. **Legacy CRC URL, explicitly a compatibility path.**
   `downloadedmaps/<name>_<08x crc>.map` is the filename later joins already look
   for. Requesting it from `maps.ddnet.org` should be verified against a real DDNet
   map before this phase ships; if the host does not serve it, fall back to a
   placeholder and make download opt-in.
5. **Limits.** Reject `m_MapSize <= 0` or above `ui_browser_map_max_mb` (default
   64 MiB), cap the HTTP response with `MaxResponseSize`, set a timeout, and reject
   absurd game-layer dimensions before creating renderer resources.
6. **Atomic cache.** Download to `<name>_<crc>.map.tmp`, validate the loaded CRC,
   then rename to the final name. A failed or aborted download removes the temp file.
   Never touch `CClient`'s `m_pMapdownloadTask` or its state.
7. **CRC is not a signature.** Browser info has no SHA, so a malicious map with a
   matching CRC is possible. Make background downloads a user setting, fail closed,
   and document the limitation in the setting's tooltip.
8. **Main thread only.** HTTP is asynchronous, but `IMap::Load`, `CLayers::Init`,
   `CMapImages::LoadBackground` and `CMapRenderer::Load` stay on the main/render
   thread and must complete within a frame budget. Exactly one preview map exists;
   unload it on page leave.

A future protocol addition could carry the map SHA in the browser info. Until then
this is the honest ceiling.

## Spawn extraction

Do not use `GameClient()->m_LocalCharacterPos` or `m_PredictedChar`: those are the
current online character, not the selected server's spawn.

Use the same sources as the server:

- Entity constants: `ENTITY_SPAWN=1`, `ENTITY_SPAWN_RED=2`, `ENTITY_SPAWN_BLUE=3`,
  `ENTITY_OFFSET=191` in `src/game/mapitems.h`.
- Server position rule: `(x * 32.0f + 16.0f, y * 32.0f + 16.0f)` in
  `gamecontroller.cpp:183-203`.
- Read the game layer (`CLayers::GameLayer()`), and if needed the front layer, as
  `CGameContext::CreateAllEntities` does at `gamecontext.cpp:4379-4382` and
  4413-4415.

Preview rules:

1. Prefer `ENTITY_SPAWN`;
2. else red/blue spawn;
3. else the first `TILE_START` tile centre;
4. else the map centre.

Guard null layers/data. Stop at the first valid spawn. Store the result with the
loaded preview; it is independent of the live game state.

Tee rendering reuses the existing block in `CMenuBackground::RenderSceneTee`
(`menu_background.cpp:418-455`): skin lookup, `CTeeRenderInfo::Apply/ApplyColors`,
`MapScreenToInterface`, `RenderTools()->RenderTee`, then restore the UI mapping.
Extract that into a small shared helper instead of copying it into `CMapPreview`.

## Rendering integration

- In `RenderServerbrowser`, when the preview is active, render the full map scene
  where the current full-page tabbar background is drawn (`menus_browser.cpp:1886`)
  and skip that flat fill. Do not clip the map: `CMapRenderer::Render` calls
  `Graphics()->ClipDisable()` (`map_renderer.cpp:171-172`) and layer groups reset the
  scissor per group, so a small clipped pane would need engine/FBO work.
- Draw the themed scrim and sidebar after the map, then the existing list inside the
  sidebar. The list box must not cover the map with its own opaque background.
- Keep a narrow-window fallback: below a width threshold, or when preview is off,
  draw the current full-width list exactly as today.
- `CMapPreview::Update()` runs once per frame from `RenderServerbrowser`, before the
  map is rendered, after the selection is known. `Clear()` runs from
  `CMenus::SetMenuPage` when leaving the browser, on state change, and on exit.
- Gate with `Client()->State() == STATE_OFFLINE`; never draw over the in-game or demo
  browser.
- Restore `Graphics()->MapScreenToSize(aspect * 600, 600)` after the scene, and
  restore the UI clip state.

## Configuration

Add next to the existing menu settings (`config_variables.h:805-807`):

| Variable | Default | Meaning |
|---|---:|---|
| `ui_browser_map_preview` | 1 | Draw the selected server's map behind the browser. |
| `ui_browser_map_download` | 0 | Allow fetching maps that are not cached yet. Opt-in because browser info has no SHA. |
| `ui_browser_map_transition_ms` | 350 | Camera/fade duration; 0 disables the animation. |
| `ui_browser_map_max_mb` | 64 | Hard cap for a preview map. |

Expose the first two and the transition speed on the FeX page next to the menu-scene
settings. Do not overload the `br_*` filter variables.

## Delivery phases

1. **Model and extraction.** `SPreviewKey`, cache/filename helpers, local-map lookup,
   spawn parsing, pure state machine. Unit tests for sanitisation, CRC name, spawn
   fallback order and selection debounce.
2. **Rendering.** `CMapPreview` owning `IMap`/`CLayers`/`CMapImages`/`CMapRenderer`,
   full-window render, camera fit, scrim, narrow-window fallback, cleanup on page
   leave. No network yet.
3. **Acquisition.** HTTPS CRC-only download, debounce/abort, size caps, temp+rename,
   loading/error states, opt-in setting, cache reuse on a later join.
4. **Interaction.** Fade-through-panel between maps, hovered/selected camera easing,
   shared `JoinSelectedServer`, spawn extraction + tee, expansion animation, cancel
   and confirmation paths.
5. **Hardening.** Adversarial map cases, malformed/oversized files, selection spam,
   page leave mid-download, in-game browser and demo playback, OpenGL/Vulkan and
   no-glass fallback.

## Acceptance checks

- Selecting a server with a cached map transitions to it without flicker and without
  changing the live game map or client state.
- Selecting a server without a cached map and downloads disabled shows a placeholder,
  not a broken renderer, and Play still joins.
- A 404, timeout, oversized response, wrong CRC and malformed map all fail closed and
  leave no temp file.
- Leaving the browser or entering the in-game browser stops and unloads the preview.
- Play expands to a plausible spawn and shows the local tee; a disconnect
  confirmation skips the animation.
- The browser remains usable at 800x600 and below; the compact list does not overlap.
- No preview download starts from cursor movement alone.
- `ui_browser_map_preview=0` restores today's browser pixel-for-pixel.

## Open questions

- Should the sidebar sit on the right (near the current toolbox) or on the left under
  the tabs? The plan assumes right; the final choice is a visual review.
- Is a CRC-only download from `maps.ddnet.org` acceptable for this fork, or should
  previews be local-only until the browser info carries a SHA?
- Does the community-info endpoint expose a per-community map URL that is stable
  enough to use as the second source? Verify before implementing phase 3.
- Should Play keep the preview map for a moment after connecting for a smoother
  hand-off, or tear it down immediately to free GPU memory? Default: tear down.
