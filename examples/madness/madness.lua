-- Madness. Nobody is meant to win this. It uses every function that a script can have or call; docs/MODDING.md describes them all.
--
-- The picture spins, bends and changes its colours all the time. If that makes you dizzy, or you are sensitive to moving
-- patterns, set PICTURE to 0: everything else goes on without it.

local PICTURE = 1               -- 0 to 1: how much the picture is bent
local REALITY_TIME = 7000       -- milliseconds
local MOST_HOLES = 14           -- in the walls, at the same time

local words = game.include("words")
local pick = words.pick

local MONSTERS = { "blinky", "pinky", "inky", "clyde" }
local FRUITS = { "cherries", "strawberry", "peach", "apple", "pretzel", "pear", "banana" }
local DIRECTIONS = { "left", "right", "up", "down" }
local STEPS = { left = { -1, 0 }, right = { 1, 0 }, up = { 0, -1 }, down = { 0, 1 } }
local COLUMNS, ROWS = 28, 31

local clock = 0                 -- the game's milliseconds
local real_clock = 0            -- the player's
local pictures, laws            -- the two realities that go on: how it looks, and how it works
local pictures_end, laws_end = 0, 0
local eaten, caught = 0, 0
local mercy = true
local alarms = {}               -- when the things that come again and again are next
local holes = {}                -- in the walls: x, y and until when
local crumbs = {}               -- words that fall
local ghosts = {}               -- monsters that are not there
local brains = {}               -- what each monster believes
local trail = {}                -- where she was
local power_names               -- the game's pictures
local frozen = 0                -- real milliseconds that the time still stands

local function swing(seconds)
    return math.sin(clock / 1000 / seconds * 2 * math.pi)
end

local function is_near(a, b, distance)
    return math.abs(a.x - b.x) + math.abs(a.y - b.y) <= distance
end

local function is_inside(place)
    return place.x >= 1 and place.x <= COLUMNS and place.y >= 1 and place.y <= ROWS
end

local function random_place()
    return math.random(2, COLUMNS - 1), math.random(2, ROWS - 1)
end

local function give_life()
    if game.lives() < 9 then
        game.set_lives(game.lives() + 1)
        game.play_sound("extra_life")
    end
end

local function color(shift)     -- of a rainbow that goes round in 20 seconds
    local parts = {}
    for i = 0, 2 do
        parts[i + 1] = math.floor(150 + 105 * math.cos((clock / 20000 + shift + i / 3) * 2 * math.pi))
    end
    return string.format("#%02x%02x%02x", parts[1], parts[2], parts[3])
end

------------------------------------------------------------------ how it looks

local LOOKS = {
    { title = "THE FLOOR IS BREATHING", view = function() return { wave = 0.9, zoom = 0.95 + 0.15 * swing(4), colors = 0.5 } end },
    { title = "LEFT IS ONLY A RUMOUR", view = function() return { stretch_x = -1, twist = 90 * swing(5) } end },
    { title = "YOU HAVE ALREADY BEEN HERE", view = function() return { echo = 0.93, angle = 40 * swing(7), colors = 0.6 } end },
    { title = "THERE WERE ALWAYS NINE OF YOU", view = function() return { copies = 3, zoom = 1.2, angle = 25 * swing(6), wave = 0.3 } end },
    { title = "THE DRAIN IS OPEN", view = function() return { twist = 360 * swing(8), colors = 1, echo = 0.7 } end },
    { title = "DOWN HAS RESIGNED", view = function() return { angle = 180 + 20 * swing(3), wave = 0.4 } end },
    { title = "THE MAZE IS A CARD", view = function() return { stretch_x = math.cos(clock / 1500), colors = 0.7 } end },
    { title = "PLEASE STAND CLOSER", view = function() return { zoom = 2.2 + 0.6 * swing(6), angle = clock / 60, echo = 0.4 } end },
    { title = "SIXTEEN IS ENOUGH", view = function() return { copies = 4, angle = clock / 80, zoom = 1.3, colors = 0.8 } end },
    { title = "PLEASE STAY CALM", view = function()
        return { angle = 90 * swing(9), zoom = 1 + 0.4 * swing(5), wave = 1, twist = 220 * swing(7), colors = 1, echo = 0.85, copies = 2,
                 stretch_y = 0.8 + 0.4 * swing(4) }
    end },
}

local USUAL = { angle = 0, zoom = 1, wave = 0, twist = 0, colors = 0, echo = 0, stretch_x = 1, stretch_y = 1 }
local shown = {}
for name, value in pairs(USUAL) do
    shown[name] = value
end

-- the picture flows from one reality into the next
local function bend(milliseconds)
    local wanted = pictures.view()
    local share = math.min(1, milliseconds / 700)
    for name, usual in pairs(USUAL) do
        local target = usual + ((wanted[name] or usual) - usual) * PICTURE
        shown[name] = shown[name] + (target - shown[name]) * share
    end
    shown.phase = clock / 11000
    shown.copies = PICTURE > 0.5 and wanted.copies or 1
    game.set_view(shown)
end

local function next_look()
    local last = pictures
    repeat
        pictures = pick(LOOKS)
    until pictures ~= last
    pictures_end = clock + REALITY_TIME
    game.show_text(pictures.title, 3)
    game.send("reality", pictures.title)
    if PICTURE > 0 then
        game.set_colors({ wall = color(0.1), line = color(0.6), dot = color(0.3), power_dot = "#ffffff" })
    end
end

------------------------------------------------------------------ how it works

local function all_look_like(picture)
    for _, name in ipairs(MONSTERS) do
        game.set_disguise(name, picture)
    end
end

local LAWS = {
    { title = "KEYS ARE SUGGESTIONS", start = function() game.set_controls("reversed") end },
    { title = "RIGHT IS THE NEW UP", start = function() game.set_controls("turned") end },
    { title = "TIME IS A PRETZEL", speed = function() return 1.3 + 1.2 * swing(3) end },
    { title = "EVERYONE IS HER", start = function() all_look_like("player") end },
    { title = "LUNCH IS HUNTING YOU", start = function()
        for _, name in ipairs(MONSTERS) do
            game.set_disguise(name, pick(FRUITS))
        end
        game.set_disguise("player", "eyes")
    end },
    { title = "YOU ARE THE MONSTER NOW", start = function()
        game.set_disguise("player", "blinky")
        all_look_like("player")
        game.frighten(6)
    end },
    { title = "THE WALLS WENT HOME", start = function() game.set_visible("walls", false) end },
    { title = "SOMEBODY ATE THE NUMBERS", start = function()
        game.set_visible("score", false)
        game.set_visible(pick(MONSTERS), false)     -- one of them cannot be seen
    end },
    { title = "HURRY SLOWLY", start = function()
        game.set_player("speed", 14)
        for _, name in ipairs(MONSTERS) do
            game.set_monster(name, "speed", 9)
        end
    end },
    { title = "HURRY", start = function()
        game.set_player("speed", 31)
        for _, name in ipairs(MONSTERS) do
            game.set_monster(name, "speed", 30)
        end
    end },
    { title = "THE CAMERA IS TIRED", start = function() end, camera = true },
}

local normal_speeds = {}

local function next_law()
    local last = laws
    repeat
        laws = pick(LAWS)
    until laws ~= last
    laws_end = clock + REALITY_TIME * 0.8
    game.set_controls("normal")
    game.set_speed(1)
    game.set_disguise("player")
    all_look_like(nil)
    for _, part in ipairs({ "walls", "score", "player", "blinky", "pinky", "inky", "clyde" }) do
        game.set_visible(part, true)
    end
    game.set_player("speed", normal_speeds.player)
    for _, name in ipairs(MONSTERS) do
        game.set_monster(name, "speed", normal_speeds[name])
        brains[name] = math.random(5)
    end
    game.look_at()
    if laws.start then
        laws.start()
    end
    game.set_sound("wobble.wav", 0.5 + math.random() * 0.5, false, 0.5 + math.random())
    game.play_sound("wobble.wav")
    print("look: " .. pictures.title .. ", law: " .. laws.title)
end

------------------------------------------------------------------ space

-- the dots go for walks. Each stays one dot, so the stage can still be cleared, in theory.
local function walk_dots()
    for _ = 1, 40 do
        local x, y = random_place()
        local kind = game.get_cell(x, y)
        local step = STEPS[pick(DIRECTIONS)]
        local to_x, to_y = x + step[1], y + step[2]
        if kind ~= "wall" and kind ~= "road" and to_x > 1 and to_x < COLUMNS and to_y > 1 and to_y < ROWS and game.get_cell(to_x, to_y) == "road" then
            game.set_cell(to_x, to_y, kind)
            game.set_cell(x, y, "road")
        end
    end
end

-- the walls get holes, which close again after a while
local function chew_walls()
    for i = #holes, 1, -1 do
        local hole = holes[i]
        if clock > hole.till and (game.get_cell(hole.x, hole.y) == "wall" or game.set_wall(hole.x, hole.y, true)) then
            table.remove(holes, i)
        end
    end
    for _ = 1, 12 do
        local x, y = random_place()
        if #holes < MOST_HOLES and game.get_cell(x, y) == "wall" and game.set_wall(x, y, false) then
            holes[#holes + 1] = { x = x, y = y, till = clock + math.random(3000, 9000) }
            return
        end
    end
end

local function repair_walls()
    for _, hole in ipairs(holes) do
        game.set_wall(hole.x, hole.y, true)
    end
    holes = {}
end

-- she and a monster change places
local function swap()
    local name = pick(MONSTERS)
    local monster = game.monster(name)          -- nil when the maze has fewer
    local player = game.player()
    if monster and is_inside(monster) and is_inside(player) and not is_near(monster, player, 4) and game.move_monster(name, player.x, player.y) then
        if not game.move_player(monster.x, monster.y) then
            game.move_monster(name, monster.x, monster.y)
        end
        game.show_text("EXCUSE ME", 1.5)
        game.play_sound("monster")
    end
end

local function scatter()
    local player = game.player()
    for _, name in ipairs(MONSTERS) do
        local x, y = random_place()
        if not is_near({ x = x, y = y }, player, 8) and game.move_monster(name, x, y) then
            game.turn_monster(name)
        end
    end
end

-- roads that are slow, fast or closed for the monsters, for no reason
local function change_roads()
    for _ = 1, 6 do
        local x, y = random_place()
        game.set_road(x, y, pick({ "usual", "slow", "fast" }))
        game.set_no_entry(x, y, pick(DIRECTIONS), math.random(2) == 1)
    end
end

-- for a moment nothing moves but the picture
local function freeze()
    frozen = 1200
    game.show_text("HOLD STILL, IT CAN SEE YOU", 1.2)
end

------------------------------------------------------------------ what each monster believes

function on_monster_way(name, x, y, direction, target_x, target_y)
    local brain = brains[name]
    local player = game.player()
    if brain == 1 then                          -- she is where she was a while ago
        local place = trail[1]
        if place then
            return place.x, place.y
        end
    elseif brain == 2 then                      -- it knows the way
        if is_inside(player) and is_inside({ x = x, y = y }) then
            local way = game.find_way(x, y, player.x, player.y)
            return way
        end
    elseif brain == 3 then                      -- she is on the other side of the maze
        return COLUMNS + 1 - player.x, ROWS + 1 - player.y
    elseif brain == 4 and math.random(3) == 1 then      -- anything can be a direction
        return pick(DIRECTIONS)
    end
end

function on_monster(name, state, before)
    if state == "nest" and before == "eyes" then
        game.release_monster(name)
    end
end

function on_monster_caught(name, points)
    caught = caught + 1
    if caught == 3 then
        game.calm()
        game.show_text(name:upper() .. " WAS THE NICE ONE", 2)
    elseif caught == 4 then
        give_life()
    end
    return points + math.random(9) * 1111
end

------------------------------------------------------------------ stages and lives

function on_stage(stage)
    COLUMNS, ROWS = game.size()
    holes, crumbs, ghosts, trail, alarms = {}, {}, {}, {}, {}
    caught = 0
    normal_speeds.player = game.get_player("speed")
    for _, name in ipairs(MONSTERS) do
        normal_speeds[name] = game.get_monster(name, "speed")
        game.set_monster(name, "leaves_after", 0)
    end
    for i = 1, 5 do
        ghosts[i] = { x = math.random(COLUMNS), y = math.random(ROWS), look = pick({ "BLINKY_", "PINKY_", "INKY_", "CLYDE_" }) }
    end
    power_names = power_names or game.pictures()
    local best = game.load("best") or 0
    print("stage " .. stage .. ": " .. game.dots_left() .. " dots, " .. game.get("lives") .. " lives, best " .. best .. ", " .. #power_names .. " pictures, " ..
          #game.values("game") .. " values, difficulty " .. game.get_stage(stage, "difficulty"))
    game.set_stage(stage, "difficulty", 20)
    if stage == 1 then
        game.set("continues", 0)                -- there is no way back
        game.set_stage_maze(2, pick({ "night.json", "tall.json" }))
        game.set_stage_fruit(2, pick(FRUITS), 7777)
    end
end

function on_life(lives)
    trail = {}
    pictures_end, laws_end = 0, 0
end

function on_play()
    for _, name in ipairs(MONSTERS) do
        game.release_monster(name)
        game.set_rest(name, random_place())
    end
end

function on_stage_cleared(stage)
    game.add_score(1234 * stage)
    game.set_controls("normal")
    game.set_speed(1)
    game.show_text("THAT WAS NOT SUPPOSED TO HAPPEN", 3)
end

function on_life_lost(lives)
    if lives == 1 and mercy then
        mercy = false
        give_life()
        game.show_text("THAT DID NOT HAPPEN", 3)
    else
        game.show_text("IT WAS LIKE THAT WHEN WE GOT HERE", 3)
    end
end

function on_extra_life(lives)
    game.show_text("YOU ARE NOW " .. lives .. " PEOPLE", 2)
end

function on_game_over(score)
    if score > (game.load("best") or 0) then            -- kept in mods\data, also when the program is closed
        game.save("best", score)
    end
    print("the maze is satisfied. " .. score .. " points")
end

function on_game_won(score)
    print("this cannot be. " .. score .. " points")
end

function on_pause()
    print("it does not stop because you stop")
end

function on_resume()
    game.show_text("WE CONTINUED WITHOUT YOU", 2)
    scatter()
end

------------------------------------------------------------------ dots, power and fruits

-- a dot is worth as many points as the law's name is long
function on_dot(x, y, kind, points)
    eaten = eaten + 1
    if kind == "power" then
        caught = 0
        game.frighten(6)
    end
    if eaten % 31 == 0 then
        swap()
    end
    if eaten % 7 == 0 then
        crumbs[#crumbs + 1] = { x = x, y = y, text = words.crumb(), age = 0 }
    end
    return laws and #laws.title * (kind == "dot" and 1 or 5) or points
end

function on_power()
    game.stop_sound("power")
    game.play_sound(pick({ "junior", "the_chase", "they_meet" }))
end

function on_power_end()
    for _, name in ipairs({ "junior", "the_chase", "they_meet" }) do
        if game.is_playing(name) then
            game.stop_sound(name)
        end
    end
end

local powers = {
    cherries = function() game.frighten(4) end,
    strawberry = scatter,
    peach = swap,
    apple = give_life,
    pretzel = freeze,
    pear = chew_walls,
    banana = function() game.catch_monster(pick(MONSTERS)) end,
}

function on_fruit(name, points)
    game.show_text("DO NOT TRUST THE " .. name:upper(), 2)
end

function on_fruit_eaten(name, points)
    if powers[name] then
        powers[name]()
    end
    return points * game.stage()
end

function on_fruit_burst(name, x, y)             -- with a power pellet
    crumbs[#crumbs + 1] = { x = x, y = y, text = "BANG", age = 0 }
    game.set_cell(x, y, "fat")
    game.frighten(1)
end

function on_fruit_left(name, points)
    game.add_score(-#name)
end

-- the fruit wants to be where she was a while ago
local function lure()
    local place = trail[1]
    if game.fruit() and place and is_inside(place) then      -- not in a tunnel
        game.send_fruit(place.x, place.y)       -- false when there is a wall
    end
end

-- a monster that comes across the fruit takes it
local function steal()
    local fruit = game.fruit()                  -- nil when there is none
    for _, name in ipairs(MONSTERS) do
        local monster = game.monster(name)
        if fruit and monster and monster.state == "chasing" and is_near(monster, fruit, 1) then
            game.hide_fruit()
            game.show_text(name:upper() .. " HAS THE " .. fruit.name:upper() .. " NOW", 2)
            return
        end
    end
end

------------------------------------------------------------------ keys, touches and voices

-- now and then she has an idea of her own
function on_direction(direction)
    if math.random(12) == 1 then
        game.show_text("NO", 0.7)
        return pick(DIRECTIONS)
    end
end

-- the letters fall into the maze. Three keys do what they should not.
function on_key(key, pressed)
    if not pressed then
        return
    end
    if #key == 1 then
        local player = game.player()
        crumbs[#crumbs + 1] = { x = player.x, y = player.y - 1, text = key:upper(), age = 0 }
    end
    if key == "p" then
        game.pause()
    elseif key == "k" then
        game.lose_life()
    elseif key == "n" then
        game.finish_stage()
    elseif key == "q" and game.key_down("shift") then
        game.end_game()
    end
end

function on_touch(x, y, kind)
    if kind == "down" then
        crumbs[#crumbs + 1] = { x = x, y = y, text = "OUCH", age = 0 }
    end
end

function on_message(from, what, value)
    game.show_text(what:upper() .. " NUMBER " .. value, 2)
end

------------------------------------------------------------------ what is drawn over it

function on_draw()
    -- eyes that follow her
    local player = game.player()
    for i = 1, 3 do
        local x = COLUMNS * (0.5 + 0.42 * math.sin(clock / 5000 + i * 2.1))
        local y = ROWS * (0.5 + 0.42 * math.cos(clock / 7000 + i * 1.7))
        game.draw_picture("eye.png", x, y, { size = 3 + swing(3 + i), angle = math.deg(math.atan(player.y - y, player.x - x)), opacity = 0.75 })
    end
    -- monsters that are not there
    for i, ghost in ipairs(ghosts) do
        game.draw_picture(ghost.look .. (i % 2 == 0 and "LEFT_1" or "RIGHT_1"), ghost.x, ghost.y, { opacity = 0.8 })
    end
    -- where she was
    for i, place in ipairs(trail) do
        game.draw_box(place.x + 0.3, place.y + 0.3, 0.4, 0.4, { color = color(i / 12), opacity = i / #trail * 0.6 })
    end
    for _, crumb in ipairs(crumbs) do
        game.draw_text(crumb.text, crumb.x + math.sin(crumb.age / 300), crumb.y + crumb.age / 250, { color = color(crumb.age / 4000), small = #crumb.text > 1 })
    end
end

-- numbers that mean nothing, where the real ones should be
function on_draw_over()
    game.draw_text(tostring(game.score() * 7 % 1000) .. " / " .. pick({ "7", "SOUP", "NO" }), 14.5, 33, { small = true, color = color(0.5) })
    -- an eye wherever there is room for one
    local x, y, width, height = game.find_room(1, 1)
    if x then
        game.draw_picture("eye.png", x + width / 2 - 0.5, y + height / 2 - 0.5, { size = math.min(width, 5), angle = 20 * swing(2) })
    end
end

------------------------------------------------------------------ time

-- runs something again and again, every so many milliseconds
local function every(milliseconds, what)
    alarms[what] = alarms[what] or clock + milliseconds
    if clock >= alarms[what] then
        alarms[what] = clock + milliseconds
        what()
    end
end

local function bring_fruit()
    game.show_fruit(pick(FRUITS), math.random(99) * 111)
end

local function say_something()
    game.show_text(words.sentence(), 2.5)
end

local function remember_place()
    trail[#trail + 1] = game.player()
    if #trail > 12 then
        table.remove(trail, 1)
    end
end

local function slip()               -- she goes where she does not want to
    game.press(pick(DIRECTIONS))
end

function on_tick(milliseconds, real_milliseconds)
    clock = clock + milliseconds
    real_clock = real_clock + real_milliseconds
    if frozen > 0 then
        frozen = frozen - real_milliseconds
        game.set_speed(frozen > 0 and 0 or 1)
        return
    end
    if clock >= pictures_end then
        next_look()
    end
    if clock >= laws_end then
        next_law()
    end
    bend(milliseconds)
    if laws.speed then
        game.set_speed(laws.speed())
    end
    if laws.camera then             -- only in a large maze
        local x, y = game.camera()
        local player = game.player()
        game.look_at(player.x + 10 * swing(3), player.y + 10 * swing(4))
    end
    for i = #crumbs, 1, -1 do
        crumbs[i].age = crumbs[i].age + milliseconds
        if crumbs[i].age > 4000 then
            table.remove(crumbs, i)
        end
    end
    for i, ghost in ipairs(ghosts) do
        ghost.x = (ghost.x + milliseconds / 180 * (i % 2 == 0 and -1 or 1)) % (COLUMNS + 2)
    end
    every(150, remember_place)
    every(250, walk_dots)
    every(350, chew_walls)
    every(4500, say_something)
    every(5000, bring_fruit)
    every(6000, change_roads)
    every(9000, slip)
    every(15000, scatter)
    every(23000, freeze)
    every(11000, lure)
    steal()
    if game.dots_left() < 10 then
        repair_walls()              -- the last ones are not to be walled in
    end
end
