-- How long the work of a pass takes, from the moment the interrupt has a picture to the next
-- one that is ready. A pass has 40 ms.
--   MONTY_FROM MONTY_TO  frames to measure    MONTY_ROOMS "FIRST LAST"  goes to each room
--   MONTY_HZ 60  a display of 60 Hz
if STARTED then return end
STARTED = true
L = dofile(os.getenv("MONTY_LIB"))
local from, to = L.env("FROM"), L.env("TO")
local first, last = (os.getenv("MONTY_ROOMS") or ""):match("(%d+) (%d+)")
local begin, on, took, most, where, room, wait = nil, false, {}, 0, "", tonumber(first), 0
local S = L.field
local R = L.sym.ready
math.randomseed(1)
T1 = L.mem:install_write_tap(R, R, "ready", function(_, v)
    local t = emu.time()
    if v == 0 then begin = t
    elseif begin and on then
        local ms = (t - begin) * 1000
        if L.st("visit") == VISIT then           -- not the pass that comes into a room
            took[#took + 1] = ms
            if ms > most then most = ms where = string.format("room %d mode %d flight %d", L.st("room"), L.st("mode"), L.st("flight")) end
        else
            ROOM = math.max(ROOM or 0, ms)
            VISIT = L.st("visit")
        end
    end
end)
-- With MONTY_ROOMS it stays 24 passes in each room, and runs and jumps there.
local n = 0
T2 = L.mem:install_write_tap(R, R, "rooms", function(_, v)
    if v ~= 1 or not room or not on or L.st("room") == 99 then return end
    n = n + 1
    L.st_put("lives", 0x86)
    if n % 24 == 1 then
        if room > tonumber(last) then to = L.frame + 1 return end
        local a = L.door(room)
        L.st_put("at", a & 0xFF) L.mem:write_u8(L.sym.st + L.at.at + 1, a >> 8)
        L.put("st", 0, 0xEE) L.put("st", 1, 60) L.st_put("mode", 0) L.st_put("timer", 0)
        room = room + 1
    elseif n % 24 == 2 then
        L.put("st", 0, math.random(3, 27) * 8) L.put("st", 1, 40) L.st_put("mode", 0)
    end
    if n % 8 == 0 then
        for _, k in ipairs({ "q", "w", "p", "l", "space" }) do L.key(k, math.random() < .4) end
    end
end)
L.each(function(f)
    L.events(f)
    if L.env("HZ") == 60 and f == 235 then
        L.io:write_u8(0x243B, 5) L.io:write_u8(0x253B, L.io:read_u8(0x253B) | 4)
    end
    if f == from then on = true L.put("late", 0, 0) TICKS = L.get("ticks") end
    if not room then
        if f == to then on = false end
    end
    if f == to then
        table.sort(took)
        local over = 0
        for _, v in ipairs(took) do if v > 36 then over = over + 1 end end
        local slow = {}
        for i = math.max(1, #took - over + 1), #took do slow[#slow + 1] = string.format("%.0f", took[i]) end
        print("  slow passes: " .. table.concat(slow, " "))
        print(string.format("time: %d passes, median %.1f ms, most %.1f ms (%s), %d over 36 ms, late frames %d, longest change of room %.0f ms",
            #took, took[#took // 2 + 1] or 0, most, where, over, L.get("late"), ROOM or 0))
        L.stop()
    end
end)
