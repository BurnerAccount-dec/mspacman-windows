-- Help for large mazes: a small map, and an arrow to the last dots. docs/MODDING.md describes all that a script can do; the mod in
-- examples/madness uses everything there is.

local SMALLEST, LARGEST = 0.08, 0.25    -- the size of a cell on the map
local DOTS = {                  -- and how those of a maze look on it
    dot = { size = 0.5, color = "#d8d0b0" },
    fast = { size = 0.8, color = "#8ae6ff" },
    fat = { size = 1, color = "#c08a20" },
    power = { size = 2, color = "#ffffff" },
}
local COLORS = { blinky = "#ff2020", pinky = "#ffb8ff", inky = "#20ffff", clyde = "#ffb852" }
local show_map = true

function on_stage(stage)
    local columns, rows = game.size()
    if columns > 28 or rows > 31 then
        game.set_stage(stage, "few_dots_at", 20)        -- Blinky stays patient for longer
        game.show_text("M: MAP", 3)
    end
end

-- each fruit gives a life in a large maze
function on_fruit_eaten(name, points)
    local columns, rows = game.size()
    if (columns > 28 or rows > 31) and game.lives() < 9 then
        game.set_lives(game.lives() + 1)
        game.play_sound("extra_life")
    end
end

function on_key(key, pressed)
    if key == "m" and pressed then
        show_map = not show_map
        return true             -- the game does not get this key
    end
end

-- an arrow beside her to the nearest dot, when only a few are left
function on_draw()
    if game.dots_left() > 15 or game.dots_left() == 0 then
        return
    end
    local player = game.player()
    local columns, rows = game.size()
    local best, way
    for y = 1, rows do
        for x = 1, columns do
            local cell = game.get_cell(x, y)
            if cell ~= "wall" and cell ~= "road" and player.x >= 1 and player.x <= columns and player.y >= 1 and player.y <= rows then
                local direction, length = game.find_way(player.x, player.y, x, y)
                if direction and (not best or length < best) then
                    best, way = length, direction
                end
            end
        end
    end
    local steps = { left = { -1, 0 }, right = { 1, 0 }, up = { 0, -1 }, down = { 0, 1 } }
    if way then
        for i = 1, 3 do
            game.draw_box(player.x + steps[way][1] * (1 + i * 0.5) + 0.4, player.y + steps[way][2] * (1 + i * 0.5) + 0.4, 0.2, 0.2, { color = "#ffff66" })
        end
    end
end

-- blue while it can be eaten, and white now and then when that is nearly over
local function monster_color(name, monster)
    if monster.state == "frightened" then
        local left = game.get("power_left")
        return left < 230 and left // 25 % 2 == 0 and "#ffffff" or "#4058ff"
    end
    return COLORS[name]
end

-- the map, wherever there is room for it, however large the window is
function on_draw_over()
    local columns, rows = game.size()
    game.set_visible("arrows", true)
    if not show_map or (columns <= 28 and rows <= 31) then
        return
    end
    local left, top, width, height = game.find_room(columns, rows)
    if not left or width / columns < SMALLEST then
        game.set_visible("arrows", false)       -- no room for both
        left, top, width, height = game.find_room(columns, rows)
    end
    if not left then
        return
    end
    local scale = math.min(width / columns, LARGEST)
    left = left + (width - columns * scale) / 2
    top = top + (height - rows * scale) / 2
    local function mark(x, y, size, color)
        game.draw_box(left + (x - 0.5) * scale - size / 2, top + (y - 0.5) * scale - size / 2, size, size, { color = color })
    end
    game.draw_box(left - 0.1, top - 0.1, columns * scale + 0.2, rows * scale + 0.2, { color = "#5a5a8c" })
    game.draw_box(left, top, columns * scale, rows * scale, { color = "#10102a" })
    local camera_x, camera_y = game.camera()
    game.draw_box(left + (camera_x - 1) * scale, top + (camera_y - 1) * scale, 28 * scale, 31 * scale, { color = "#8080c0", opacity = 0.35 })
    for y = 1, rows do
        for x = 1, columns do
            local dot = DOTS[game.get_cell(x, y)]
            if dot then
                mark(x, y, dot.size * scale, dot.color)
            end
        end
    end
    local fruit = game.fruit()
    if fruit then
        mark(fruit.x, fruit.y, 2.8 * scale, "#50ff50")
    end
    for _, name in ipairs({ "blinky", "pinky", "inky", "clyde" }) do
        local monster = game.monster(name)
        if monster and monster.state == "eyes" then     -- two small ones
            mark(monster.x - 0.9, monster.y, 1.1 * scale, "#ffffff")
            mark(monster.x + 0.9, monster.y, 1.1 * scale, "#ffffff")
        elseif monster then
            mark(monster.x, monster.y, 2.5 * scale, monster_color(name, monster))
        end
    end
    mark(game.player().x, game.player().y, 2.8 * scale, "#ffff00")
end
