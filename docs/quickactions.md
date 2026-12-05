# Quick Actions

Quick Actions are named sequences of local console lines. Every step runs through the
normal client console, so quoted arguments, semicolons, `bind`, `exec` of local configs and
cvar writes behave exactly as if you typed them.

## Authoring

Actions live in the TClient settings file and are written as console statements:

```
quickaction_begin "Freeze tools"
quickaction_color 00C8FF
quickaction_icon freeze
quickaction_when ingame team
quickaction_min_players 2
quickaction_toggle frozen
quickaction_confirm ordinary
quickaction_feedback echo
quickaction_cooldown 250
quickaction_step "bind f5 freeze"
quickaction_step "say /save"
quickaction_step_hold "+bg_draw"
quickaction_step "tc_bg_draw_color $FF0000"
quickaction_step_delay 50
quickaction_step_if frozen "say /unsave"
quickaction_end
```

A one-liner keeps bindwheel parity:

```
quickaction "Say gg" "say gg"
```

`quickaction_import_bindwheel` turns every `add_bindwheel` entry into a one-line action with
the same label and command. Existing bindwheel entries and keys are untouched.

## Values

`$name`, `$clan`, `$team` (red/blue/game/spectators) and `$map` are resolved when the step
runs. Use `\$` for a literal dollar sign.

## Conditions, toggles, cooldowns

`quickaction_when` accepts `ingame`, `team`, `spec_team`, `spectate` and `always`.
`quickaction_min_players` requires that many players. `quickaction_toggle` flips a named
state each run (persisted when `fex_qa_state_persist` is on) and `quickaction_step_if` only
runs while that state is on. `quickaction_cooldown` sets the per-action cooldown.

## Safety

`fex_qa_safe_mode` (default on) blocks `rcon`, `quit`, `exit`, `restart` and `exec`.
`fex_qa_confirm` additionally refuses actions marked `destructive` unless the launcher has
confirmed them.

## Scheduling

`quickaction_step_delay` delays the following steps in milliseconds, measured on the client
clock. Pending steps are cancelled on disconnect or map change. `quickaction_step_hold` on a
`+command` remembers the line and `quickaction_release` runs the matching `-command`.

## Commands

| Command | Effect |
| --- | --- |
| `quickaction_list` | list actions and their conditions |
| `quickaction_run <label>` | run an action |
| `quickaction_simulate <label>` | print the resolved lines without running them |
| `quickaction_export <label>` | print a paste-ready block |
| `quickaction_import_bindwheel` | import bindwheel entries |
| `quickaction_remove_all` | delete all actions |
| `quickaction_release` | release held `+` commands |

## Launchers

- Wheel: open with `fex_qa_wheel_key`, 8 slices per page, left/right switch pages, 1-8 run.
- Hotbar: toggle with `fex_qa_hotbar_key`; 1-0 run the first ten actions.
- Palette: open with `fex_qa_palette_key`, type to filter labels and steps, up/down and
  Enter, Escape closes.
- Editor: the Quick Actions page under FeX settings lists the actions with Run, Dry run
  and Remove.

None of the launchers fire while chat, the console or the settings menu has focus.
Destructive actions need a second activation within two seconds when
`fex_qa_confirm` is on.
