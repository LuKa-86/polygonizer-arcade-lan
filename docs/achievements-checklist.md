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
- **The demo after a game** is not the demo at power-on: the race's words may still be set (Alpine Racer 2, Aqua Jet). Test one coin, one game, then a long demo.
- **The demo** may race whole laps by itself (Ace Driver): events count only after the select screens.

The Super System 22 races share `engine/eng_achieve.h` (state, position, speed); the addresses are in each game's `*_game.c`.
The racing games on the Ridge Racer engine share `raverace/include/rr_achieve.h`; each game's addresses are beside its `achieve` function.

## Engines

| Engine | Games | Hook |
|---|---|---|
| Ridge Racer engine (`raverace/src`) | Ridge Racer, Ridge Racer 2, Rave Racer, Ace Driver, Victory Lap, Cyber Commando | **Done** |
| System 22 / Super System 22 (`engine/ss22_*`) | Air Combat 22, Alpine Racer 1/2, Alpine Surfer, Aqua Jet, Armadillo Racing, Cyber Cycles, Dirt Dash, Time Crisis, Tokyo Wars | **Done** |
| Prop Cycle (`src/`) | Prop Cycle | **Done** |
| System 21 | Air Combat, Cyber Sled, Driver's Eyes, Solvalou, Starblade, Winning Run (all three) | **Done** |
| System 23 / Gorgon (`s23/`) | 500 GP, Angler King, Crisis Zone, Downhill Bikers, Final Furlong 1/2, Gunmen Wars, Motocross Go!, Panic Park, Race On!, Rapid River, Time Crisis II | **Done** |

## Games

| Game | Engine | Status | Next step |
|---|---|---|---|
| Ridge Racer | RR | **Done, tested**: start, checkpoint, finish, 150/200 km/h, win, win on Novice / Intermediate / Advanced, beat the T.T. factory record 4'26"765 | Put the list on the List Builder |
| Ridge Racer 2 | RR | **Done, tested**: as Ridge Racer (same rules, same factory T.T. record). Wins on Novice and Intermediate driven by hand; the state word `0x10000808` also passes through 8, WINNING RUN, on a win only (Ridge Racer: 6) | Put the list on the List Builder |
| Rave Racer | RR | **Done, tested**: start, finish, 200 km/h, win, a win on Short / City / Long / Mountain, a Time Trial won. The finish and win seen in a recorded drive on City; the other courses by changing the course number at its finish | Put the list on the List Builder |
| Ace Driver | RR | **Done, tested**: start, finish, 250 km/h, win, a win in Beginner / Expert | Put the list on the List Builder |
| Ace Driver: Victory Lap | RR | **Done, tested**: start, finish, 250 km/h, win, a win on each course and in each class | Put the list on the List Builder |
| Cyber Commando | RR | **Done, tested**: start, one and three enemies destroyed (`0x10001690`); the demo unlocks nothing | Put the list on the List Builder |
| Cyber Cycles | SS22 | **Done, tested**: start, finish, 200 km/h, win (`0xE10986` the place, 0 = first; a rival that drops out is not counted as passed, `0xE11EE4`); the demo unlocks nothing | Put the list on the List Builder |
| Dirt Dash | SS22 | **Done, tested**: start (`0xE0AC00`), finish (`0xE0895A`), 200 km/h, win (`0xE0A910`; seen by holding the rivals back); the demo and a race that runs out of time give no finish | Put the list on the List Builder |
| Armadillo Racing | SS22 | **Done, tested**: start, finish, win (seen by ending the race early in 1st place) | Put the list on the List Builder |
| Alpine Racer | SS22 | **Done, tested**: start, finish, win (by changing the position, `0xE076DC`); the demo unlocks nothing | Put the list on the List Builder |
| Alpine Racer 2 | SS22 | **Done, tested**: start, finish, win (seen by holding the rivals back, `0xE16576` + 0x284 each); the demo after a game unlocks nothing | Put the list on the List Builder |
| Alpine Surfer | SS22 | **Done, tested**: start, finish. No rivals, so no win | Put the list on the List Builder |
| Aqua Jet | SS22 | **Done, tested**: start, finish, win (seen by changing the position); only in a player's game (`0xE00224` = 3): the demo after a game leaves the race's own words set | Put the list on the List Builder |
| Air Combat 22 | SS22 | **Done, tested**: start, a plane shot down (`0xE00EE5`, `0xE0EBAB`); the demo, which shoots planes down too, unlocks nothing | Put the list on the List Builder |
| Time Crisis | SS22 | **Done, tested**: start, section, areas 1 and 2 | Put the list on the List Builder |
| Tokyo Wars | SS22 | **Done, tested**: start, five and ten enemy tanks, win ("WHITE FORCE WINS", by lowering an enemy tank's tally, `0xE07034` + 0x80 each) | Put the list on the List Builder |
| Prop Cycle | Prop Cycle | **Done, tested**: start, each of the three stages, the final stage, a perfect stage; the demo unlocks nothing | Put the list on the List Builder |
| Winning Run | S21 | **Done, tested**: qualify (the practice lap), finish, win (`0x10022E` the step, `0x600008` the place); 180 km/h not seen yet; the demo unlocks nothing | Put the list on the List Builder |
| Winning Run Suzuka Grand Prix | S21 | **Done, tested**: qualify, 250 km/h, finish (no rivals placed on screen when alone, so finishing is its win); the demo unlocks nothing | Put the list on the List Builder |
| Winning Run '91 | S21 | **Done, tested**: start, speed, finish (`0x101300` the step: 8 racing, 9 result, 0x1F out of time); the demo unlocks nothing | Put the list on the List Builder |
| Driver's Eyes | S21 | **Done, tested**: start, 200 and 300 km/h, finish, win (`0x101300` the step, `0x900416` the place); the demo unlocks nothing | Put the list on the List Builder |
| Air Combat | S21 | **Done, tested**: start, one and three targets, a mission, the Captain and Ace levels (`0x9002B0` the step, `0x100432` the targets, `0x100430` the level); the demo unlocks nothing | Put the list on the List Builder |
| Cyber Sled | S21 | **Done, tested**: start, a round, the training course, three rounds, all six rounds (`0x100900` the step, `0x901D20` the rounds won); the demo unlocks nothing | Put the list on the List Builder |
| Solvalou | S21 | **Done, tested**: start and the scores seen; 100,000 points and the one-credit 75,000 not seen yet | Put the list on the List Builder |
| Starblade | S21 | **Done, tested**: start, hyperspace, the asteroids, 25,000 and 50,000 points, the first mission's end; 100,000 not seen yet | Put the list on the List Builder |
| 500 GP | S23 | **Done, tested**: start, finish, win (`0x14842E` the step, `0x1483A0` the place); out of time gives neither; the demo unlocks nothing | Put the list on the List Builder |
| Motocross Go! | S23 | **Done, tested**: start, finish, win (`0x1198DE` the step, `0x119530` the place); out of time gives neither; the demo unlocks nothing | Put the list on the List Builder |
| Downhill Bikers | S23 | **Done, tested**: start, checkpoint, finish (a recorded ride given more time, 4th: no win), win (the finish flag set while first) | Put the list on the List Builder |
| Race On! | S23 | **Done, tested**: start, lap, finish, top three, win | Put the list on the List Builder |
| Rapid River | S23 | **Done, tested**: start, first gate, three gates, the goal (`0x3294DC`); the demo unlocks nothing | Put the list on the List Builder |
| Final Furlong | S23 | **Done, tested**: start, finish, first three, win (by changing the position); the demo unlocks nothing | Put the list on the List Builder |
| Final Furlong 2 | S23 | **Done, tested**: start, finish; the win written the same way as Final Furlong's | Put the list on the List Builder |
| Angler King | S23 | **Done, tested**: a cast, a fish hooked, landed, four metres (`0x391DA4`); only in a player's game (`0x18A206`), the demo fishes too | Put the list on the List Builder |
| Crisis Zone | S23 | Start, a section, 10,000 / 25,000 / 50,000 points written (`0x3BAB62` a player's game, `0x3BAB46` the section) | Test in its own folder |
| Gunmen Wars | S23 | **Done, tested**: start, 50 diamonds, finish, win | Put the list on the List Builder |
| Panic Park | S23 | **Done, tested**: start, a stage cleared, the last stage cleared (`0x26D9AA` counts them); three and all five not seen; the demo unlocks nothing | Put the list on the List Builder |
| Time Crisis II | S23 | **Done, tested**: start, the first area, 3,000 points; the demo unlocks nothing | Stage 1 cleared: needs a recorded game |

## Testing a game's achievements without the launcher

`RL_ACH_TEST=<list.json> RL_ACH_TEST_LOG=ach.log <game> --frames N --coin 600,620 --gas 900` writes every unlock and the "Now
playing" line to `ach.log`. Remove `"versions"` from a copy of the list when the build's version is older than the list's.
