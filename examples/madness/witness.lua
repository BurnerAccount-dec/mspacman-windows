-- A second script, which only watches the first and talks back. Scripts send each other messages.

local seen = 0

function on_message(from, what, value)
    seen = seen + 1
    print(from .. " says " .. tostring(what) .. " " .. tostring(value))
    if what == "reality" and seen % 3 == 0 then
        game.send("doubt", seen)
    end
end
