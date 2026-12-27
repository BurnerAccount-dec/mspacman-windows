# Changing the game: mazes, stages and scripts

Mazes, stages and scripts are text files in a folder `mods` next to the program. Nothing has to be built. There are two examples. To play one, copy what is in its folder into a folder `mods` next to the program and start a new game.

- [`examples/mods`](../examples/mods) is for playing. It has four stages; one is twice as wide as usual, and one twice as high. In these there is a small map (M shows and hides it), the bonus items come from the nest and give lives, and at the end an arrow leads to the last dots.
- [`examples/madness`](../examples/madness) is not meant to be won. It uses every function and every event described here, so its files can be looked up for examples. Two of its laws are in force at any time: one for how the game looks, one for how it works. The walls get holes, the dots go for walks, each monster believes something else about where you are, eyes follow you, and the maze says things.

**In the second one the picture moves, bends and changes its colours all the time.** If that makes you dizzy, or you are sensitive to moving patterns, set `PICTURE` to 0 near the top of `madness.lua`. The rest goes on without it. Do not put both examples into the same folder.

```
Ms. Pac-Man.exe
mods\
  mazes\garden.json     your mazes
  stages.json           which stage has which maze, fruit and difficulty
  example.lua           scripts
  lib\words.lua         parts of scripts, for game.include
  pictures\eye.png      your own pictures, for scripts
  sounds\wobble.wav     your own sounds, for scripts
  data\                 what scripts keep; the game makes this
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

A maze is a JSON file with its colours and its rows of characters. The game's own have 31 rows of 28 characters. Yours can be **three times as wide and three times as high**: from 28 to 84 characters, and from 31 to 93 rows, in any combination. All rows have to be equally long. As soon as a maze is larger than 28x31 the view scrolls: it follows her a little late, stops at once when an edge is in it, and leaves the edge slowly. About twice the usual size plays best; in larger mazes the ways get long. Monsters that are outside of the view, blue ones too, take the shortest way back into it before they do what they usually do.

A large maze has more dots than a usual one, so think of more lives, fruits that come more often (`FRUIT_SHOW_AFTER_X_EATEN_PELLETS`) and several power pellets on each part of it.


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
| `FRUIT_FROM_NEST` | `"TRUE"` for bonus items that come from the monsters' nest, see below |
| `DIFFICULTY_FROM_STAGE_0_TO_20` | How fast everyone is and how long a power pellet works |
| `REMAINING_PELLETS_FIRST_DIFF_FLAG`, `REMAINING_PELLETS_SECOND_DIFF_FLAG` | With so many dots left Blinky is faster, and faster still |
| `REST_MODE` | `"TRUE"` or `"FALSE"`: whether the monsters go to rest at times |
| `COFFEEBREAK_TYPE` | The scene after the stage, 1 to 3 |

For the whole game: `START_NUMBER_OF_LIVES`, `BONUS_LIFE_MIN_SCORE`, `ADD_EXTRA_LIFE_ON_EVERY_MULTIPLE`, `GAME_SPEED_DIFFICULTY` (`"EASY"`, `"NORMAL"` or `"ORIGINAL"`), `PELLET_SMALL_SCORE`, `PELLET_POWER_SCORE`, `PELLET_FAT_SCORE`, `PELLET_FAST_SCORE`, `PELLET_SMALL_MOVEMENT_DELAY`, `PELLET_POWER_MOVEMENT_DELAY`, `PELLET_FAT_MOVEMENT_DELAY` and `PELLET_FAST_MOVEMENT_DELAY` (for how many steps such a dot holds her up; -6 is six steps of being fast), `GLOBAL_FRUIT_FROM_NEST` for all stages, and `GHOST_EATEN_SCORE_FIRST`, `_SECOND`, `_THIRD` and `_FOURTH`. `stages_original.json` (see above) shows them all in use.

### Bonus items from the nest

With `"FRUIT_FROM_NEST": "TRUE"` the fruit does not come by a tunnel. It appears above the monsters' nest, walks to three places in the maze, and then to one of the power pellets. When it gets there, both are gone. So she has a reason to catch it first.

Every dot it passes over becomes a fat one: worth twice as much, but it holds her up for longer. How much is up to `PELLET_FAT_SCORE` (20 when it is left out) and `PELLET_FAT_MOVEMENT_DELAY` (2; the examples have 6). When a life is lost the dots are small again. When there is no power pellet left, it goes back to the nest.

## Scripts

Scripts are written in [Lua 5.4](https://www.lua.org/manual/5.4/). A script is run once for each new game, so its variables start afresh. After that the game calls the functions it has, by the names in the first table below, and it can call those of the table `game`.

Places are a column and a row from 1, as in a maze's file: the first character of the first row is 1, 1. In a tunnel a character is outside of the maze for a moment, and its `x` or `y` can be before the first or past the last one then. Directions are `"left"`, `"right"`, `"up"` and `"down"`. The monsters are `"blinky"`, `"pinky"`, `"inky"` and `"clyde"`.

### What scripts are told

| Function | Called |
| --- | --- |
| `on_stage(stage)` | At the start of a stage |
| `on_life(lives)` | When everyone is at their first places, for each life |
| `on_play()` | When they start to move |
| `on_tick(milliseconds, real_milliseconds)` | In every frame while a stage is played: the game's time since the last one, and the player's, which differ with `game.set_speed` |
| `on_dot(x, y, kind, points)` | For every dot. `kind` is `"dot"`, `"power"`, `"fat"` or `"fast"`. Return a number to give other points |
| `on_power()`, `on_power_end()` | When a power pellet starts to work, and when it ends |
| `on_monster(name, state, before)` | When a monster's state changes |
| `on_monster_way(name, x, y, direction, target_x, target_y)` | When a monster decides where it goes from this cell. Return a direction for it to take, or two numbers for another place it wants to go to. Only for monsters that are not blue |
| `on_monster_caught(name, points)` | When she catches one. Return a number to give other points |
| `on_fruit(name, points)` | When a fruit appears |
| `on_fruit_eaten(name, points)` | When she eats it. Return a number to give other points |
| `on_fruit_burst(name, x, y)` | When it took a power pellet with it (`FRUIT_FROM_NEST`) |
| `on_fruit_left(name, points)` | When it got away, or she was caught |
| `on_extra_life(lives)` | When she gets a life for her points |
| `on_life_lost(lives)` | With the lives that are left |
| `on_stage_cleared(stage)` | When the last dot is eaten |
| `on_game_over(score)` | When the results come |
| `on_game_won(score)` | After the last stage |
| `on_pause()`, `on_resume()` | When the game is paused, and when it goes on |
| `on_direction(direction)` | When a key or a swipe tells her where to go. Return another direction, or `false` for none |
| `on_key(key, pressed)` | For every key: `"a"` to `"z"`, `"0"` to `"9"`, `"space"`, `"enter"`, `"shift"`, `"ctrl"`, `"tab"`, `"backspace"`, `"insert"`, `"delete"`, `"home"`, `"end"`, `"page_up"`, `"page_down"`, `"left"`, `"right"`, `"up"`, `"down"`, `"escape"` and `"f1"` to `"f12"` (without `"f10"`). Return `true` to keep it from the game; that does not work for `"escape"` |
| `on_touch(x, y, kind)` | For the mouse or a finger, with the place in the maze. `kind` is `"down"`, `"move"` or `"up"`. Return `true` to keep it from the game |
| `on_message(from, ...)` | When another script says something, with that script's name |
| `on_draw()` | In every frame, to draw something over the maze |
| `on_draw_over()` | In every frame, to draw something over everything |

The states of a monster:

| State | Means |
| --- | --- |
| `"nest"` | Waits in the nest |
| `"leaving"` | On its way out through the door |
| `"chasing"` | After her |
| `"resting"` | On its way to a place of its own for a while |
| `"frightened"` | Blue |
| `"eyes"` | Caught, on its way back |

### The game

| Function | Does |
| --- | --- |
| `game.score()`, `game.add_score(points)` | The score. Enough points give an extra life, as always |
| `game.lives()`, `game.set_lives(lives)` | The lives, with the one that is played |
| `game.stage()`, `game.dots_left()` | The stage, from 1, and how many dots are left |
| `game.finish_stage(next)` | Clears the stage; `next` is the stage that comes after it, or nothing for the usual one. The same number starts this one again. False when nobody plays |
| `game.lose_life()`, `game.end_game()` | She is caught; and that was the last life. False when nobody plays |
| `game.pause()` | Pauses the game |
| `game.set_speed(speed)` | How fast the game goes, 0 to 5; 1 is usual. With 0 it stands still, but `on_tick` is still called with the player's time |
| `game.set_stage_maze(stage, name)` | Another maze for a stage in this game, from the next time it begins: a file in `mods\mazes`, or one of the game's own |
| `game.set_stage_fruit(stage, name, points)` | Its fruit |

### Everything the game counts

These read and change the values the game works with, by their names. Many are set anew when a life or a stage begins, so change them in `on_life` or `on_play`.

| Functions | For |
| --- | --- |
| `game.get(name)`, `game.set(name, value)` | The game |
| `game.get_player(name)`, `game.set_player(name, value)` | Her |
| `game.get_monster(monster, name)`, `game.set_monster(monster, name, value)` | A monster |
| `game.get_stage(stage, name)`, `game.set_stage(stage, name, value)` | A stage. Stages that share an entry of `stages.json` share these |
| `game.values(kind)` | A list of the names, for `"game"`, `"player"`, `"monster"` or `"stage"` |

A step is one move of the game, about 60 in a second. Speeds are in how many of 32 steps someone moves by an eighth of a cell.

| Of the game | Means |
| --- | --- |
| `score`, `lives`, `continues` | The points, the lives, and how often the game can go on after the last one |
| `dots`, `dots_eaten` | Of this stage. Only to read |
| `monsters`, `monsters_caught` | How many there are, 0 to 4, and how many were caught with this power pellet |
| `power`, `power_left`, `power_steps` | Whether a power pellet works (only to read), for how many more steps, and for how many the next one will |
| `phase`, `phase_time`, `phase_end_1` to `phase_end_7` | The monsters rest and chase by turns: how many changes are over, the time so far in sixteenths of a millisecond, and when each change comes in milliseconds |
| `wait_time`, `waited` | After so many milliseconds without a dot, a monster leaves the nest anyway |
| `few_dots`, `fewest_dots` | Whether Blinky is faster, and faster still |
| `fruit_points` | What the fruit is worth |
| `extra_lives`, `extra_life_score`, `more_extra_lives` | How many were given, for how many points, and whether again for each time as many |
| `dot_points`, `power_points`, `fat_points`, `fast_points`, `caught_points_1` to `caught_points_4` | What everything is worth |
| `dot_delay`, `power_delay`, `fat_delay`, `fast_delay` | For how many steps each holds her up; below -1, how many she is fast for |
| `arrows_fade` | Whether the arrows that show how to swipe are gone after 19 seconds, as they usually are |
| `monsters_return` | Whether monsters outside of the view of a large maze come back into it. What a script returns from `on_monster_way` goes first |
| `scroll_steps` | In how many steps the view goes on by a cell: 8 is usual, as a cell has 8 pixels; 0 is as smooth as the screen can |
| `scroll_time` | How late the view follows her in a large maze, in milliseconds: 320 is usual, 0 is at once |
| `step_time` | How long a step is: a smaller number is a faster game |
| `siren` | Which of the five sounds, from 0 |
| `ghost_run`, `fruit_run`, `stage_run` | What the achievements count. Only to read |

| Of her | Means |
| --- | --- |
| `speed`, `speed_power`, `speed_fast` | 0 to 32: usually, with a power pellet, after a fast dot |
| `delay` | How many steps she waits; below -1 how many she is fast for |
| `stopped`, `dead` | Whether she stands at a wall, or was caught. Only to read |

| Of a monster | Means |
| --- | --- |
| `speed`, `speed_slow`, `speed_fast`, `speed_frightened`, `speed_angry`, `speed_angrier` | 0 to 32: usually, on slow and fast roads, blue, and Blinky's with few dots left |
| `frightened` | Whether it is blue |
| `leaves_after`, `dots_counted` | How many dots she has to eat before it leaves the nest, and how many counted so far |

| Of a stage | Means |
| --- | --- |
| `difficulty` | 0 to 20 |
| `few_dots_at`, `fewest_dots_at` | With so many dots left Blinky is faster, and faster still |
| `pinky_after_death`, `inky_after_death`, `clyde_after_death` | How many dots until each leaves the nest after a life was lost |
| `monsters_rest` | Whether they rest at times |
| `fruit_from_nest` | As `FRUIT_FROM_NEST` in `stages.json` |
| `scene` | The one after the stage, 1 to 3; 0 for none |

### The maze

| Function | Does |
| --- | --- |
| `game.size()` | How many columns and rows it has: two numbers |
| `game.get_cell(x, y)` | `"wall"`, `"road"`, `"dot"`, `"power"`, `"fat"` or `"fast"` |
| `game.set_cell(x, y, kind)` | Puts a dot on a road, or takes it away with `"road"`. False for a wall. A new dot has to be eaten too before the stage is cleared, so put it where she can get to |
| `game.set_wall(x, y, wall)` | With `true` a road becomes a wall, with `false` a wall becomes a road. The shapes around it follow. False where it cannot change: at the edge, at the nest, where someone is, and where it is so already. The maze is as before when the stage begins again |
| `game.set_colors(colors)` | Any of the colours of a maze's file, such as `{ wall = "#102030" }`. Not for every frame: the whole picture is made anew |
| `game.set_road(x, y, kind)` | How fast monsters are there: `"usual"`, `"slow"` or `"fast"` |
| `game.set_no_entry(x, y, direction, closed)` | Monsters do not go into this cell in this direction, unless they are blue or eyes |
| `game.find_way(x, y, to_x, to_y)` | The first direction of the shortest way, through tunnels too, and its length; nil when there is none |

### The characters

| Function | Does |
| --- | --- |
| `game.player()` | A table with `x`, `y` and `direction` |
| `game.move_player(x, y)` | Puts her into another cell. False when there is a wall, or she is caught |
| `game.press(direction)` | Tells her where to go, as a key does |
| `game.monster(name)` | A table with `x`, `y`, `direction` and `state`; nil when this maze does not have it |
| `game.move_monster(name, x, y)` | Puts it into another cell. False when there is a wall, and when it is in the nest or only eyes |
| `game.turn_monster(name)` | Makes it turn round |
| `game.release_monster(name)` | Lets it out of the nest; false when it was not waiting there |
| `game.catch_monster(name)` | As if she had caught it, with its points. False when it is not in the maze |
| `game.set_rest(name, x, y)` | Where it goes while it rests, until this life is over |
| `game.frighten(seconds)` | Turns the monsters blue; without a number, for as long as in this stage |
| `game.calm()` | Ends that |
| `game.show_fruit(name, points)` | Brings a fruit: `"cherries"`, `"strawberry"`, `"peach"`, `"apple"`, `"pretzel"`, `"pear"` or `"banana"`. Without a name it is the stage's. False when there is one already, or no tunnel for it |
| `game.fruit()` | A table with `x`, `y`, `direction`, `name`, `points` and `picture` for `game.draw_picture`; nil for none |
| `game.hide_fruit()` | Takes it away |
| `game.send_fruit(x, y)` | Where it goes next, before it goes on as usual. False for a wall, or when there is none |
| `game.set_controls(kind)` | `"normal"`, `"turned"` (each key means the next direction clockwise) or `"reversed"` |
| `game.set_disguise(who, as)` | Shows `"player"` or a monster as another of them, as `"eyes"` or as a fruit. It is still who it was; blue monsters look blue. Without `as` the disguise is over |

### The view

| Function | Does |
| --- | --- |
| `game.camera()` | The first column and row that are seen of a large maze, which can be between two |
| `game.look_at(x, y)` | Looks there instead of at her, until `game.look_at()` or the next life |
| `game.set_visible(what, visible)` | Hides or shows `"player"`, a monster, `"dots"`, `"fruit"`, `"walls"`, `"score"`, `"lives"`, `"stages"` (the row of fruits) or `"arrows"` (those that show how to swipe). They are still there |
| `game.find_room(width, height)` | The largest free place beside or below the maze for something of this shape: its `x`, `y`, `width` and `height`, as `game.draw_box` takes them in `on_draw_over`; nil for none. It keeps clear of the buttons, texts and arrows, so ask in every frame and it fits when the window changes |
| `game.show_text(text, seconds)` | Shows a text of up to 200 characters over the maze, for 2 seconds if nothing else is said |
| `game.set_view(view)` | Bends the picture of the maze |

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

### Drawing

These work only in `on_draw` and `on_draw_over`. Places can be between two cells: 5, 5 is the middle of a cell, and 5.5, 5 the border to the next. What is drawn in `on_draw` scrolls and bends with the maze. In `on_draw_over` it does not, and places are those of the view: 1, 1 is at its top left, and rows below 31 are below the maze.

| Function | Draws |
| --- | --- |
| `game.draw_text(text, x, y, style)` | A text around this place |
| `game.draw_box(x, y, width, height, style)` | A box, with its upper left corner in the corner of the cell |
| `game.draw_picture(name, x, y, style)` | A picture around this place: one of the game's, or a .png file in `mods\pictures`, up to 2048x2048 |
| `game.pictures()` | A list of the names of the game's pictures |

`style` is a table, or nothing: `color` as `"#rrggbb"`, `opacity` from 0 to 1, `small = true` for a small text, `size` for a picture's width in cells, `angle` for a picture of your own, and `in_view` to choose whether it scrolls.

### Sounds

| Function | Does |
| --- | --- |
| `game.play_sound(name)` | Plays one of the game's sounds, or a file in `mods\sounds` |
| `game.stop_sound(name)` | Stops it; without a name, all of them |
| `game.is_playing(name)` | Whether it is heard |
| `game.set_sound(name, volume, again, pitch)` | How loud it is, 0 to 2, whether it goes round, and how high it is, 0.1 to 4: 0.5 is an octave lower and takes twice as long. The last two can be left out. For as long as the program runs |

The game's sounds: `start`, `die`, `eating`, `eating_fat` (the same, but lower, for fat dots), `siren1` to `siren5`, `monster`, `fruit`, `fruit_bounce`, `eyes`, `power`, `extra_life`, `eat_close`, `eat_open`, `bonus`, `dot`, and the music of the scenes, `they_meet`, `the_chase` and `junior`.

Your own have to be .ogg files with 44100 samples in a second, or .wav files with 16 bits, one channel, and 44100, 22050 or 11025 samples in a second. There can be 42 in a game.

### Keys, and what is kept

| Function | Does |
| --- | --- |
| `game.key_down(key)` | Whether a key is held, by the names of `on_key` |
| `game.save(name, value)` | Keeps a number, a text or true and false, also when the program is closed. Nil takes it away. Each script has a file of its own in `mods\data` |
| `game.load(name)` | What was kept, or nil |
| `game.send(...)` | Tells all other scripts something, in their `on_message`: up to 10 numbers, texts, true, false or nil |
| `game.include(name)` | Runs `mods\lib\name.lua` in this script, once, and returns what it returns |
| `print(...)` | Writes a line into `mods\log.txt` |

### An example

Every fruit gives a life, Clyde is let out at once, and Blinky wants to go where she will be in ten steps:

```lua
function on_fruit_eaten(name, points)
    game.set_lives(game.lives() + 1)
end

function on_play()
    game.release_monster("clyde")
end

function on_monster_way(name, x, y, direction, target_x, target_y)
    if name == "blinky" then
        local player = game.player()
        local steps = { left = { -10, 0 }, right = { 10, 0 }, up = { 0, -10 }, down = { 0, 10 } }
        return player.x + steps[player.direction][1], player.y + steps[player.direction][2]
    end
end
```

### What scripts cannot do

Scripts have Lua's `string`, `table`, `math`, `utf8` and `coroutine`. They cannot start programs, go online, or open files outside of their own folders in `mods`, so that a mod from someone else cannot do harm. There are always four monsters at most. A script that runs without an end, or uses more than 64 MB, is stopped. When several scripts give other points for the same thing, each is asked in the order of their names, with the points of the one before it.
