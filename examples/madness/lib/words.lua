-- What the maze says. A file in lib is used with game.include("words").

local words = {}

local THINGS = { "THE MAZE", "YOUR SHADOW", "TUESDAY", "THE LAST DOT", "A SMALL MOON", "THE LEFT WALL", "NOBODY", "THE NUMBER 7", "HER BOW", "THE SOUP",
                 "THE CEILING", "A POLITE CHAIR", "YOUR OTHER HAND", "THE PAUSE BUTTON", "ALL OF SWEDEN" }
local DEEDS = { "HAS EATEN", "REMEMBERS", "IS MADE OF", "OWES MONEY TO", "IS SECRETLY", "APOLOGISES TO", "WAS ALWAYS", "DREAMS OF", "WALKS THROUGH",
                "IS MARRIED TO", "CANNOT SPELL", "WILL REPLACE", "IS LOUDER THAN" }
local CRUMBS = { "WHY", "DOT", "NO", "SOUP", "LEFT", "7", "HELP", "MORE", "AGAIN", "YES?", "BLUE", "UP" }

function words.pick(list)
    return list[math.random(#list)]
end

function words.sentence()
    return words.pick(THINGS) .. " " .. words.pick(DEEDS) .. " " .. words.pick(THINGS)
end

function words.crumb()
    return words.pick(CRUMBS)
end

return words
