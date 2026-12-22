# Recomp Achievements: checklist

Which games report achievements to RecompLauncher, and what each still needs. A game needs two things:

1. **The hook in its engine**: the achievements library (`third_party/rl_achievements`) called once a frame. Each engine family
   needs this once, and then every game on that engine can use it.
2. **Its own events**: where the game keeps its race, score or stage in memory, found by watching its RAM in scripted runs, and
   the list of achievements those events unlock (`packaging/achievements/<id>.json`).

How the memory is found: a scripted run (coin, controls held), RAM snapshots every second, then searches. What works for races:

- **The countdown** falls at the pace seen on screen (BCD seconds in the Ridge Racers, frames in the others). Held still with the `RR_POKE` test
  switch, a scripted car gets to the finish in its own time.
- **The position**: a short burst of speed (the car's own speed held high) passes a few cars; the byte that matches the screen is the position.
- **The finish**: the race's time stands still just as a lap is completed, with time left. A recorded drive (`--replay`) whose lap is made the last
  one (the lap counter poked) gives a real finish without driving the whole race.
- **The course and class**: one run for each choice, then the byte that differs.
- **The demo** may race whole laps by itself (Ace Driver): events count only after the select screens.

The Super System 22 races share `engine/eng_achieve.h` (state, position, speed); the addresses are in each game's `*_game.c`.
The racing games on the Ridge Racer engine share `raverace/include/rr_achieve.h`; each game's addresses are beside its `achieve` function.

## Engines

| Engine | Games | Hook |
|---|---|---|
| Ridge Racer engine (`raverace/src`) | Ridge Racer, Ridge Racer 2, Rave Racer, Ace Driver, Victory Lap, Cyber Commando | **Done** |
| System 22 / Super System 22 (`engine/ss22_*`) | Air Combat 22, Alpine Racer 1/2, Alpine Surfer, Aqua Jet, Armadillo Racing, Cyber Cycles, Dirt Dash, Time Crisis, Tokyo Wars | **Done** |
| Prop Cycle (`src/`) | Prop Cycle | Not yet |
| System 21 | Air Combat, Cyber Sled, Driver's Eyes, Solvalou, Starblade, Winning Run (all three) | Not yet |
| System 23 / Gorgon (`s23/`) | 500 GP, Angler King, Crisis Zone, Downhill Bikers, Final Furlong 1/2, Gunmen Wars, Motocross Go!, Panic Park, Race On!, Rapid River, Time Crisis II | Not yet |

## Games

| Game | Engine | Status | Next step |
|---|---|---|---|
| Ridge Racer | RR | **Done, tested**: start, checkpoint, finish, 150/200 km/h, win, win on Novice / Intermediate / Advanced, beat the T.T. factory record 4'26"765 | Put the list on the List Builder |
| Ridge Racer 2 | RR | **Done, tested**: as Ridge Racer (same rules, same factory T.T. record). Wins on Novice and Intermediate driven by hand; the state word `0x10000808` also passes through 8, WINNING RUN, on a win only (Ridge Racer: 6) | Put the list on the List Builder |
| Rave Racer | RR | **Done, tested**: start, finish, 200 km/h, win, a win on Short / City / Long / Mountain, a Time Trial won. The finish and win seen in a recorded drive on City; the other courses by changing the course number at its finish | Put the list on the List Builder |
| Ace Driver | RR | **Done, tested**: start, finish, 250 km/h, win, a win in Beginner / Expert | Put the list on the List Builder |
| Ace Driver: Victory Lap | RR | **Done, tested**: start, finish, 250 km/h, win, a win on each course and in each class | Put the list on the List Builder |
| Cyber Commando | RR | Not started | Not a race: stage clears, finishing the game |
| Cyber Cycles | SS22 | Start, finish and 200 km/h **done, tested**. No win yet | The position is not found (`0xE11EE0`, `0xE11EE2`, `0xE11E58` are not it): needs a recorded race with real overtakes |
| Dirt Dash | SS22 | Countdown (`0xE0A808`, `0xE02048`) and race time (`0xE0A852`) found | The finish and the position: needs a recorded race that reaches the finish |
| Armadillo Racing | SS22 | **Done, tested**: start, finish, win (seen by ending the race early in 1st place) | Put the list on the List Builder |
| Alpine Racer | SS22 | Countdown (`0xE0013C`) and time-up (`0xE00140`) found | The finish and the position: needs a recorded run that reaches the finish |
| Alpine Racer 2 | SS22 | Start and finish **done, tested**. The win is in, but not seen yet: the game works the place out again at the line | A run really won |
| Alpine Surfer | SS22 | **Done, tested**: start, finish. No rivals, so no win | Put the list on the List Builder |
| Aqua Jet | SS22 | **Done, tested**: start, finish, win (seen by changing the position) | Put the list on the List Builder |
| Air Combat 22 | SS22 | Not started | Its events (missions, not races) |
| Time Crisis | SS22 | Not started | Its events (stages, not races) |
| Tokyo Wars | SS22 | Not started | Its events (battles, not races) |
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
