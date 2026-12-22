# Recomp Achievements: checklist

Which games report achievements to RecompLauncher, and what each still needs. A game needs two things:

1. **The hook in its engine**: the achievements library (`third_party/rl_achievements`) called once a frame. Each engine family
   needs this once, and then every game on that engine can use it.
2. **Its own events**: where the game keeps its race, score or stage in memory, found by watching its RAM in scripted runs, and
   the list of achievements those events unlock (`packaging/achievements/<id>.json`).

How the memory is found: a scripted run (coin, controls held), RAM snapshots every second, then searches. For racing games a
**speed boost** (the car's own speed held high with the `RR_POKE` test switch) makes a scripted car win, so the position and the
winner's sequence show up. It worked on Ridge Racer. On Ridge Racer 2 and Rave Racer the forced speed pins the car against a wall (their walls stop a car instead of sliding it along), so for those a real race recorded with session recording on (`record=on` in the game's link.cfg) is the way to see a win.

## Engines

| Engine | Games | Hook |
|---|---|---|
| Ridge Racer engine (`raverace/src`) | Ridge Racer, Ridge Racer 2, Rave Racer, Ace Driver, Victory Lap, Cyber Commando | **Done** |
| System 22 / Super System 22 (`engine/ss22_*`) | Air Combat 22, Alpine Racer 1/2, Alpine Surfer, Aqua Jet, Armadillo Racing, Cyber Cycles, Dirt Dash, Time Crisis, Tokyo Wars | Not yet |
| Prop Cycle (`src/`) | Prop Cycle | Not yet |
| System 21 | Air Combat, Cyber Sled, Driver's Eyes, Solvalou, Starblade, Winning Run (all three) | Not yet |
| System 23 / Gorgon (`s23/`) | 500 GP, Angler King, Crisis Zone, Downhill Bikers, Final Furlong 1/2, Gunmen Wars, Motocross Go!, Panic Park, Race On!, Rapid River, Time Crisis II | Not yet |

## Games

| Game | Engine | Status | Next step |
|---|---|---|---|
| Ridge Racer | RR | **Done, tested**: start, checkpoint, finish, 150/200 km/h, win, win on Novice / Intermediate / Advanced, beat the T.T. factory record 4'26"765 | Put the list on the List Builder |
| Ridge Racer 2 | RR | Half mapped: screen `0x10000807`, real speed `0x10008062` (speedometer `0x10009E9C`), countdown `0x10009FC5` (BCD), position probably `0x10009FBD` (13 at the back, not yet seen changing) | One recorded race where the player overtakes, or a way to slow the computer cars |
| Rave Racer | RR | Started: speedometer `0x1000A088`, real speed `0x1000C022` (24.6 x km/h, same code as Ridge Racer), course-select state `0x1000A332`. The boost climbs to 7th, then the forced speed pins the car on a wall | Position and finish (as Ridge Racer: lap clocks), then one recorded race where the player wins |
| Ace Driver | RR | Not started | As Rave Racer (its speedometer code is not Ridge Racer's) |
| Ace Driver: Victory Lap | RR | Not started | As Ace Driver |
| Cyber Commando | RR | Not started | Not a race: stage clears, finishing the game |
| Cyber Cycles | SS22 | Not started | Engine hook first |
| Dirt Dash | SS22 | Not started | Engine hook first |
| Armadillo Racing | SS22 | Not started | Engine hook first |
| Alpine Racer | SS22 | Not started | Engine hook first |
| Alpine Racer 2 | SS22 | Not started | Engine hook first |
| Alpine Surfer | SS22 | Not started | Engine hook first |
| Aqua Jet | SS22 | Not started | Engine hook first |
| Air Combat 22 | SS22 | Not started | Engine hook first (missions, not races) |
| Time Crisis | SS22 | Not started | Engine hook first (stages, not races) |
| Tokyo Wars | SS22 | Not started | Engine hook first (battles, not races) |
| Prop Cycle | Prop Cycle | Not started | Engine hook first |
| Winning Run | S21 | Not started | Engine hook first |
| Winning Run Suzuka Grand Prix | S21 | Not started | Engine hook first |
| Winning Run '91 | S21 | Not started | Engine hook first |
| Driver's Eyes | S21 | Not started | Engine hook first |
| Air Combat | S21 | Not started | Engine hook first (missions) |
| Cyber Sled | S21 | Not started | Engine hook first (battles) |
| Solvalou | S21 | Not started | Engine hook first (stages) |
| Starblade | S21 | Not started | Engine hook first (stages) |
| 500 GP | S23 | Not started | Engine hook first |
| Motocross Go! | S23 | Not started | Engine hook first |
| Downhill Bikers | S23 | Not started | Engine hook first |
| Race On! | S23 | Not started | Engine hook first |
| Rapid River | S23 | Not started | Engine hook first |
| Final Furlong | S23 | Not started | Engine hook first (horse races) |
| Final Furlong 2 | S23 | Not started | Engine hook first (horse races) |
| Angler King | S23 | Not started | Engine hook first (fishing) |
| Crisis Zone | S23 | Not started | Engine hook first (stages) |
| Gunmen Wars | S23 | Not started | Engine hook first (matches) |
| Panic Park | S23 | Not started | Engine hook first (mini-games) |
| Time Crisis II | S23 | Not started | Engine hook first (stages) |

## Testing a game's achievements without the launcher

`RL_ACH_TEST=<list.json> RL_ACH_TEST_LOG=ach.log <game> --frames N --coin 600,620 --gas 900` writes every unlock and the "Now
playing" line to `ach.log`. Remove `"versions"` from a copy of the list when the build's version is older than the list's.
