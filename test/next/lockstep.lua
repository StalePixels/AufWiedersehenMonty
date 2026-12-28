-- Plays with random keys, goes to random rooms, and logs for each pass the random numbers,
-- the key of a flight and the state after it. lockstep.py reads the log.
--   MONTY_LOG  MONTY_PASSES  MONTY_SEED
if STARTED then return end
STARTED = true
L = dofile(os.getenv("MONTY_LIB"))
local log = assert(io.open(os.getenv("MONTY_LOG"), "wb"))
math.randomseed(L.env("SEED"))
local ready, r, fly, n, held, playing = L.sym.ready, {}, false, 0, 0, false
local names = { "q", "w", "p", "l", "space" }
local function raw(name, count)
    local t = {}
    for i = 0, count - 1 do t[i + 1] = string.char(L.get(name, i)) end
    return table.concat(t)
end
local SIZE = L.env("STATE")
T1 = L.mem:install_read_tap(L.sym.refresh + 5, L.sym.refresh + 5, "r", function()
    if L.cpu.state["PC"].value == L.sym.refresh + 5 then r[#r + 1] = string.char(L.cpu.state["HL"].value & 0xFF) end
end)
T2 = L.mem:install_write_tap(ready, ready, "ready", function(_, v)
    if v ~= 1 or not playing then return end
    if L.st("room") == 99 then return end
    n = n + 1
    if L.st("flight") + L.st("flight", 1) == 0 and n % 30 == 0 then     -- through a door to another room
        local to = L.env("SEED") * 37 + n // 30 * 29
        local a = 0xA843 + (to % 208)
        L.st_put("at", a & 0xFF) L.mem:write_u8(L.sym.st + L.at.at + 1, a >> 8)
        L.put("st", 0, 0xEE) L.put("st", 1, math.random(4, 50) * 2)
        L.st_put("mode", 0) L.st_put("lives", 0x86)
        L.st_put("slot", ({ 0, 3, 5, 10 })[math.random(4)])
        if n % 180 == 0 then L.st_put("done", ({ 0x40, 0x81, 0xC2, 0xC3 })[math.random(4)]) end
    end
    if L.st("flight", 1) > 0 then L.mem:write_u8(L.sym.st + L.at.flight + 1, 0) end    -- a short one
    log:write(string.char(#r & 255, fly and 1 or 0), table.concat(r):sub(1, 255), string.rep("\0", 255 - math.min(255, #r)),
        raw("st", SIZE), raw("cells", 576), raw("taken", 236), raw("room_tile", 15))
    r = {}
    held = held - 1
    if held < 0 then
        held = math.random(1, 25)
        for _, k in ipairs(names) do L.key(k, math.random() < (k == "p" and .2 or k == "l" and .15 or .4)) end
        fly = math.random() < .5
        FLY = fly
    end
    if n >= L.env("PASSES") then log:close() playing = false L.stop() end
end)
L.each(function(f)
    if L.frame > 1050 and not playing then L.key("0", L.frame % 20 < 10) if L.frame > 1050 and L.st("room") == 0x48 then playing = true L.key("0", false) end end
    local s = SYM or (function() for t, p in pairs(manager.machine.ioport.ports) do for k, v in pairs(p.fields) do if k:lower():match("symbol") then SYM = v end end end return SYM end)()
    if s then s:set_value(fly and 1 or 0) end
end)
