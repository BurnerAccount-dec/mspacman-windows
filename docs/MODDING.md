# Changing the game: mazes, stages and scripts

Mazes, stages and scripts are text files in a folder `mods` next to the program. Nothing has to be built. To see how it works, copy the folder [`examples/mods`](../examples/mods) next to the program and start a new game. It is a mad version of the game that uses every function described here, so its files can be looked up for examples:

- Ten realities follow one another. The maze breathes, spins, is mirrored, goes down the drain or is there nine times over, and flows from one into the next.
- The keys do not always mean what they say, time runs faster and slower, and nobody looks like themselves.
- The dots go for walks, monsters change places with her, and each fruit does something else.
- The maze has opinions, and says them.

**The picture moves, bends and changes its colours all the time.** If that makes you dizzy, or you are sensitive to moving patterns, set `PICTURE` to 0 near the top of `example.lua`. The rest goes on without it.

```
Ms. Pac-Man.exe
mods\
  mazes\garden.json     your mazes
  mazes\night.json
  stages.json           which stage has which maze, fruit and difficulty
  example.lua           scripts
```

Each part works without the others:

- Only mazes: they are played one after another, in the order of their names, with the usual fruits and difficulty.
- `stages.json`: the stages are the ones in it.
- Scripts: every `.lua` file directly in `mods` is run.

Good to know:

- The folder is read again for every new game. Change a file, start a new game, and the change is there. (Only when the folder is new does the program have to be started again.)
- A mistake is told in a box, with the row or the line it is in, and the game goes on without that file. The box's text and what scripts print is also in `mods\log.txt`.
- With mods the window's title says so, all stages can be chosen on the start page, and the game has its own save files, scores and achievements (`mods.sav`, `mods_scores.sav`, `mods_achievements.sav`). The usual ones are left alone. An unfinished game is not kept.
- Take the folder away, or rename it, and the game is as it always was.

## The game's own mazes as a start

```
"Ms. Pac-Man.exe" "Ms. Pac-Man.apk" --write-mazes
```

This writes the game's own mazes and stages from your `.apk` into `mods\originals`. They are not used from there: copy one into `mods\mazes`, or `stages_original.json` to `mods\stages.json`, and change it. They belong to the game, so please do not pass them on.

## Mazes

A maze is a JSON file with its colours and 31 rows of 28 characters:

| Character | Means |
| --- | --- |
| `X` | The border and what is outside of it. It gets a double line |
| `#` | A wall inside |
| `.` | A dot, for 10 points |
| `o` | A power pellet |
| `O` | A fat dot: 20 points, but it slows her down for longer |
| `*` | A fast dot: 30 points, and she is faster for a moment |
| space | A road without a dot |
| `_` | A road without a dot where the monsters are slow, as in the original's tunnels |
| `,` | The same with a dot |
| `P` | Where Ms. Pac-Man starts: between this cell and the one at its right |
| `=` and `-` | The monsters' nest and its door |

The outlines and corners of the walls are worked out by the game.

These have to be right, or the maze is refused with a message:

- The nest is there once, exactly like this, anywhere with a road all around it:

  ```
  ===--===
  ========
  ========
  ========
  ========
  ```
- Walls are at least two cells thick. One that is joined to the border is two cells wide where it meets it.
- There is one `P`, with a road at its right, and a way from it to every dot.
- **Tunnels:** a road that reaches the edge is a tunnel, and comes in again at the opposite edge, so the same row (or column) has to be open there too. There can be any number of them, at the sides and at the top and bottom. The fruits come and go through the tunnels; in a maze without one there are none.

`"monsters"` is how many there are, 0 to 4. The colours are written as `"#rrggbb"`, and each can be left out:

| Colour | Of |
| --- | --- |
| `wall`, `line`, `door` | The walls, their outlines, the nest's door |
| `flash` | The outlines while a cleared maze blinks |
| `dot`, `power_dot`, `fat_dot`, `fast_dot` | The dots |

## Stages

`stages.json` has the format of the game's own files for this:

```json
{
  "START_NUMBER_OF_LIVES": 3,
  "NUMBER_OF_STAGES": 10,
  "MAZE_PER_STAGE_LOOP_FROM_ID": 1,
  "MAZE_PER_STAGE": [
    { "NAME": "garden.json", "FRUIT_NAME": "ID1_CHERRIES", "FRUIT_SCORE": 100, "DIFFICULTY_FROM_STAGE_0_TO_20": 0 },
    { "NAME": "night.json", "FRUIT_NAME": "ID3_PEACH", "FRUIT_SCORE": 500, "DIFFICULTY_FROM_STAGE_0_TO_20": 5, "COFFEEBREAK_TYPE": 1 }
  ]
}
```

`MAZE_PER_STAGE` has the stages in their order. After its last one it goes round again from the entry `MAZE_PER_STAGE_LOOP_FROM_ID`, counted from 0, until `NUMBER_OF_STAGES` are played and the game is won. (-1 is a game without an end.)

For each stage:

| Setting | Means |
| --- | --- |
| `NAME` | A file in `mods\mazes`, or one of the game's own, as `generic/mazes/mspacman_nbnr_01.xml` |
| `FRUIT_NAME`, `FRUIT_SCORE` | `ID1_CHERRIES`, `ID2_STRAWBERRY`, `ID3_PEACH`, `ID4_APPLE`, `ID6_PRETZEL`, `ID7_PEAR`, `ID8_BANANA`, or `RANDOM_FRUIT` with a list `GLOBAL_FRUIT_ARRAY_RANDOM` |
| `FRUIT_SHOW_AFTER_X_EATEN_PELLETS` | When it comes, such as `[{"VALUE": 70}, {"VALUE": 170}]` |
| `DIFFICULTY_FROM_STAGE_0_TO_20` | How fast everyone is and how long a power pellet works |
| `REMAINING_PELLETS_FIRST_DIFF_FLAG`, `REMAINING_PELLETS_SECOND_DIFF_FLAG` | With so many dots left Blinky is faster, and faster still |
| `REST_MODE` | `"TRUE"` or `"FALSE"`: whether the monsters go to rest at times |
| `COFFEEBREAK_TYPE` | The scene after the stage, 1 to 3 |

For the whole game: `START_NUMBER_OF_LIVES`, `BONUS_LIFE_MIN_SCORE`, `ADD_EXTRA_LIFE_ON_EVERY_MULTIPLE`, `GAME_SPEED_DIFFICULTY` (`"EASY"`, `"NORMAL"` or `"ORIGINAL"`), `PELLET_SMALL_SCORE`, `PELLET_POWER_SCORE`, `PELLET_FAT_SCORE`, `PELLET_FAST_SCORE`, and `GHOST_EATEN_SCORE_FIRST`, `_SECOND`, `_THIRD` and `_FOURTH`. `stages_original.json` (see above) shows them all in use.

## Scripts

Scripts are written in [Lua 5.4](https://www.lua.org/manual/5.4/). A script is run once for each new game, so its variables start afresh. After that the game calls the functions it has, by these names:

| Function | Called |
| --- | --- |
| `on_stage(stage)` | At the start of a stage |
| `on_stage_cleared(stage)` | When its last dot is eaten |
| `on_dot(x, y, kind, points)` | For every dot. `kind` is `"dot"`, `"power"`, `"fat"` or `"fast"`. Return a number to give other points |
| `on_monster(name, state, before)` | When a monster's state changes |
| `on_monster_caught(name, points)` | When she catches one. Return a number to give other points |
| `on_fruit(name, points)` | When a fruit appears |
| `on_fruit_eaten(name, points)` | When she eats it. Return a number to give other points |
| `on_fruit_left(name, points)` | When it got away, or she was caught |
| `on_life_lost(lives)` | With the lives that are left |
| `on_game_over(score)` | When the results come |
| `on_tick(milliseconds)` | In every frame while a stage is played, with the time since the last one |

The monsters are `"blinky"`, `"pinky"`, `"inky"` and `"clyde"`. Their states:

| State | Means |
| --- | --- |
| `"nest"` | Waits in the nest |
| `"leaving"` | On its way out through the door |
| `"chasing"` | After her |
| `"resting"` | On its way to a place of its own for a while |
| `"frightened"` | Blue |
| `"eyes"` | Caught, on its way back |

Places are a column from 1 to 28 and a row from 1 to 31, as in a maze's file: the first character of the first row is 1, 1.

| Function | Does |
| --- | --- |
| `game.score()`, `game.add_score(points)` | The score. Enough points give an extra life, as always |
| `game.lives()`, `game.set_lives(lives)` | The lives, with the one that is played |
| `game.stage()`, `game.dots_left()` | The stage, from 1, and how many dots are left |
| `game.get_cell(x, y)` | `"wall"`, `"road"`, `"dot"`, `"power"`, `"fat"` or `"fast"` |
| `game.set_cell(x, y, kind)` | Puts a dot on a road, or takes it away with `"road"`. Walls stay; it returns false for them. A new dot has to be eaten too before the stage is cleared, so put it where she can get to |
| `game.player()` | A table with `x`, `y` and `direction` (`"left"`, `"right"`, `"up"`, `"down"`) |
| `game.monster(name)` | The same with its `state`; nil when this maze does not have it |
| `game.turn_monster(name)` | Makes it turn round |
| `game.release_monster(name)` | Lets it out of the nest; false when it was not waiting there |
| `game.frighten(seconds)` | Turns the monsters blue; without a number, for as long as in this stage |
| `game.calm()` | Ends that |
| `game.show_fruit(name, points)` | Brings a fruit: `"cherries"`, `"strawberry"`, `"peach"`, `"apple"`, `"pretzel"`, `"pear"` or `"banana"`. Without a name it is the stage's. False when there is one already, or no tunnel |
| `game.fruit()` | A table with `x`, `y`, `direction`, `name` and `points`; nil for none |
| `game.hide_fruit()` | Takes it away |
| `game.play_sound(name)` | `"extra_life"`, `"fruit"`, `"fruit_bounce"`, `"monster"`, `"bonus"` or `"dot"` |
| `game.move_player(x, y)` | Puts her into another cell. False when there is a wall, or she is caught |
| `game.move_monster(name, x, y)` | The same for a monster; also false when it is in the nest or only eyes |
| `game.set_speed(speed)` | How fast the game goes, 0.25 to 3; 1 is usual. The time in `on_tick` goes with it |
| `game.set_controls(kind)` | `"normal"`, `"turned"` (each key means the next direction clockwise) or `"reversed"` |
| `game.set_disguise(who, as)` | Shows `"player"` or a monster as another of them, as `"eyes"` or as a fruit. It is still who it was; blue monsters look blue. Without `as` the disguise is over |
| `game.show_text(text, seconds)` | Shows a text of up to 200 characters over the maze, for 2 seconds if nothing else is said |
| `game.set_view(view)` | Changes how the maze is seen; see below |
| `print(...)` | Writes a line into `mods\log.txt` |

In a tunnel a character is outside of the maze for a moment, and its `x` or `y` can be past the first or last one then.

`game.set_view` takes a table. What is not in it is as usual again, so `game.set_view({})` ends all of it:

| Name | Means |
| --- | --- |
| `angle` | Turns the maze, in degrees |
| `zoom` | Its size, 0.1 to 4; 1 is usual |
| `stretch_x`, `stretch_y` | The same for one direction, -2 to 2. Below 0 it is mirrored |
| `wave` | Waves in it, 0 to 1 |
| `twist` | Turns its middle further than its edge, in degrees, -360 to 360 |
| `copies` | So many beside and below one another, 1 to 4, every other one mirrored |
| `colors` | How much of a rainbow is over it, 0 to 1 |
| `echo` | How much of the last picture stays, 0 to 0.95 |
| `phase` | Where the waves and the rainbow are; 1 is once round. Let it grow slowly and they move |

Only the picture changes: the game goes on in the same maze as always. All of these effects end with the game, or when a script has a mistake. Please change colours and sizes smoothly. Quick flashing can be dangerous for some people.

For example, every fruit gives a life, and the last monster to leave the nest is let out at once:

```lua
function on_fruit_eaten(name, points)
    game.set_lives(game.lives() + 1)
end

function on_stage(stage)
    released = false
end

function on_tick(milliseconds)
    if not released then
        released = game.release_monster("clyde")
    end
end
```

Scripts have Lua's `string`, `table`, `math`, `utf8` and `coroutine`. They cannot open files, start programs or load other code. A script that runs without an end, or uses more than 64 MB, is stopped. When several scripts give other points for the same thing, each is asked in the order of their names, with the points of the one before it.
