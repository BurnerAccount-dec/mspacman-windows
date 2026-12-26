-- Madness. It uses every function that a script can have or call; docs/MODDING.md describes them all.
--
-- The picture spins, bends and changes its colours all the time. If that makes you dizzy, or you are sensitive to moving
-- patterns, set PICTURE to 0: everything else goes on without it.

local PICTURE = 1               -- 0 to 1: how much the picture is bent
local REALITY_TIME = 9000       -- milliseconds

local MONSTERS = { "blinky", "pinky", "inky", "clyde" }
local FRUITS = { "cherries", "strawberry", "peach", "apple", "pretzel", "pear", "banana" }

local clock = 0                 -- milliseconds since the game began
local reality, reality_ends     -- the one that goes on, and until when
local eaten = 0                 -- dots, in all stages
local caught = 0                -- monsters since the last power pellet
local mercy = true              -- one more life when the last one begins, once in a game
local rush = true               -- all monsters are let out at once
local alarms = {}               -- when the things that come again and again are next

local function pick(list)
    return list[math.random(#list)]
end

-- up and down between -1 and 1, once in so many seconds
local function swing(seconds)
    return math.sin(clock / 1000 / seconds * 2 * math.pi)
end

local function is_near(a, b, distance)
    return math.abs(a.x - b.x) + math.abs(a.y - b.y) <= distance
end

-- in a tunnel they are outside of the maze for a moment
local function is_inside(place)
    return place.x >= 1 and place.x <= 28 and place.y >= 1 and place.y <= 31
end

local function give_life()
    if game.lives() < 9 then
        game.set_lives(game.lives() + 1)
        game.play_sound("extra_life")
    end
end

------------------------------------------------------------------ what is said

local THINGS = { "THE MAZE", "YOUR SHADOW", "TUESDAY", "THE LAST DOT", "A SMALL MOON", "THE LEFT WALL", "NOBODY", "THE NUMBER 7", "HER BOW", "THE SOUP" }
local DEEDS = { "HAS EATEN", "REMEMBERS", "IS MADE OF", "OWES MONEY TO", "IS SECRETLY", "APOLOGISES TO", "WAS ALWAYS", "DREAMS OF", "WALKS THROUGH" }

local function say_something()
    game.show_text(pick(THINGS) .. " " .. pick(DEEDS) .. " " .. pick(THINGS), 2.5)
end

------------------------------------------------------------------ realities: one follows another

local function all_look_like(picture)
    for _, name in ipairs(MONSTERS) do
        game.set_disguise(name, picture)
    end
end

-- view is asked in every frame, start once
local REALITIES = {
    {
        title = "THE FLOOR IS BREATHING",
        view = function() return { wave = 0.7, zoom = 0.95 + 0.1 * swing(4), colors = 0.4 } end,
    },
    {
        title = "LEFT IS ONLY A RUMOUR",
        view = function() return { stretch_x = -1, twist = 40 * swing(5) } end,
    },
    {
        title = "YOU HAVE ALREADY BEEN HERE",
        view = function() return { echo = 0.9, angle = 25 * swing(7), colors = 0.6 } end,
    },
    {
        title = "THERE WERE ALWAYS NINE OF YOU",
        view = function() return { copies = 3, zoom = 1.1, angle = 10 * swing(6) } end,
        start = function() all_look_like("player") end,
    },
    {
        title = "THE DRAIN IS OPEN",
        view = function() return { twist = 330 * swing(8), colors = 1, echo = 0.6 } end,
    },
    {
        title = "DOWN HAS RESIGNED",
        view = function() return { angle = 180, wave = 0.2 } end,
        start = function() game.set_controls("reversed") end,
    },
    {
        title = "LUNCH IS HUNTING YOU",
        view = function() return { wave = 0.4, stretch_y = 0.8 + 0.2 * swing(3), colors = 0.8 } end,
        start = function()
            for _, name in ipairs(MONSTERS) do
                game.set_disguise(name, pick(FRUITS))
            end
        end,
    },
    {
        title = "YOU ARE THE MONSTER NOW",
        view = function() return { angle = 90, zoom = 0.85, echo = 0.5 } end,
        start = function()
            game.set_controls("turned")
            game.set_disguise("player", "blinky")
            all_look_like("player")
        end,
    },
    {
        title = "TIME IS A PRETZEL",
        view = function() return { angle = clock / 40, zoom = 0.75, colors = 0.5 } end,
        speed = function() return 1.1 + 0.7 * swing(4) end,
    },
    {
        title = "PLEASE STAY CALM",
        view = function()
            return { angle = 60 * swing(9), zoom = 1 + 0.2 * swing(5), wave = 0.8, twist = 150 * swing(7), colors = 1, echo = 0.8, copies = 2 }
        end,
        speed = function() return 1.3 + 0.3 * swing(3) end,
        start = function()
            game.set_disguise("player", "eyes")
            for _, name in ipairs(MONSTERS) do
                game.set_disguise(name, pick(MONSTERS))
            end
        end,
    },
}

local USUAL = { angle = 0, zoom = 1, wave = 0, twist = 0, colors = 0, echo = 0, stretch_x = 1, stretch_y = 1 }
local shown = {}
for name, value in pairs(USUAL) do
    shown[name] = value
end

local function next_reality()
    local last = reality
    repeat
        reality = pick(REALITIES)
    until reality ~= last
    reality_ends = clock + REALITY_TIME
    game.set_controls("normal")
    game.set_speed(1)
    game.set_disguise("player")
    all_look_like(nil)
    if reality.start then
        reality.start()
    end
    game.show_text(reality.title, 3)
    game.play_sound("bonus")
    print("reality: " .. reality.title)
end

-- the picture flows from one reality into the next
local function bend(milliseconds)
    local wanted = reality.view()
    local share = math.min(1, milliseconds / 700)
    for name, usual in pairs(USUAL) do
        local target = usual + ((wanted[name] or usual) - usual) * PICTURE
        shown[name] = shown[name] + (target - shown[name]) * share
    end
    shown.phase = clock / 12000
    shown.copies = PICTURE > 0.5 and wanted.copies or 1
    game.set_view(shown)
    if reality.speed then
        game.set_speed(reality.speed())
    end
end

------------------------------------------------------------------ space

-- the dots go for walks. Each stays one dot, so the stage can still be cleared.
local function walk_dots()
    for _ = 1, 40 do
        local x, y = math.random(2, 27), math.random(2, 30)
        local kind = game.get_cell(x, y)
        local step = pick({ { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
        local to_x, to_y = x + step[1], y + step[2]
        if kind ~= "wall" and kind ~= "road" and to_x >= 2 and to_x <= 27 and to_y >= 2 and to_y <= 30 and game.get_cell(to_x, to_y) == "road" then
            game.set_cell(to_x, to_y, kind)
            game.set_cell(x, y, "road")
        end
    end
end

-- she and a monster change places
local function swap()
    local name = pick(MONSTERS)
    local monster = game.monster(name)          -- nil when the maze has fewer
    local player = game.player()
    if monster and is_inside(monster) and is_inside(player) and not is_near(monster, player, 4)
        and game.move_monster(name, player.x, player.y) then
        if not game.move_player(monster.x, monster.y) then
            game.move_monster(name, monster.x, monster.y)
        end
        game.show_text("EXCUSE ME", 1.5)
        game.play_sound("monster")
    end
end

-- each monster is somewhere else, but not beside her
local function scatter()
    local player = game.player()
    for _, name in ipairs(MONSTERS) do
        local place = { x = math.random(2, 27), y = math.random(2, 30) }
        if not is_near(place, player, 8) and game.move_monster(name, place.x, place.y) then
            game.turn_monster(name)
        end
    end
end

------------------------------------------------------------------ stages and lives

function on_stage(stage)
    print("stage " .. stage .. ": " .. game.dots_left() .. " dots, " .. game.lives() .. " lives, " .. game.score() .. " points")
    caught = 0
    rush = true
end

function on_stage_cleared(stage)
    game.add_score(1234 * stage)
    game.set_controls("normal")
end

function on_life_lost(lives)
    rush = true
    if lives == 1 and mercy then
        mercy = false
        give_life()
        game.show_text("THAT DID NOT HAPPEN", 3)
    else
        game.show_text("IT WAS LIKE THAT WHEN WE GOT HERE", 3)
    end
end

function on_game_over(score)
    print("the maze is satisfied. " .. score .. " points")
end

------------------------------------------------------------------ dots, monsters and fruits

-- a dot is worth as many points as the reality's name is long
function on_dot(x, y, kind, points)
    eaten = eaten + 1
    if kind == "power" then
        caught = 0
        game.frighten(6)
    end
    if eaten % 37 == 0 then
        swap()
    end
    return reality and #reality.title * (kind == "dot" and 1 or 5) or points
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

local powers = {
    cherries = function() game.frighten(4) end,
    strawberry = scatter,
    peach = swap,
    apple = give_life,
    pretzel = next_reality,
    pear = walk_dots,
    banana = function() game.frighten(10) end,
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

function on_fruit_left(name, points)
    game.add_score(-#name)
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

function on_tick(milliseconds)
    clock = clock + milliseconds
    if not reality or clock >= reality_ends then
        next_reality()
    end
    bend(milliseconds)
    if rush then
        rush = false
        for _, name in ipairs(MONSTERS) do
            game.release_monster(name)
        end
    end
    every(300, walk_dots)
    every(5000, say_something)
    every(7000, bring_fruit)
    every(20000, scatter)
    steal()
end
