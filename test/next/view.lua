-- Goes to each room and saves what the machine shows there, with the state it comes from.
--   MONTY_ROOMS "FIRST LAST"   MONTY_OUT  a folder   MONTY_STATE  the size of the state
if STARTED then return end
STARTED = true
L = dofile(os.getenv("MONTY_LIB"))
local first, last = os.getenv("MONTY_ROOMS"):match("(%d+) (%d+)")
local room, n, wait, state = tonumber(first), -7
local R = L.sym.ready
local shares = manager.machine.memory.shares
local function raw(name, count)
    local t = {}
    for i = 0, count - 1 do t[i + 1] = string.char(L.get(name, i)) end
    return table.concat(t)
end
local function share(name, count)
    local s, t = shares[name], {}
    for i = 0, count - 1 do t[i + 1] = string.char(s:read_u8(i)) end
    return table.concat(t)
end
T1 = L.mem:install_write_tap(R, R, "ready", function(_, v)
    if v == 0 then if state and not wait then wait = 2 end return end
    if L.st("room") == 99 then return end
    n = n + 1
    L.st_put("lives", 0x86) L.st_put("mixed", 0)
    if n < 1 then return end
    if n % 7 == 1 then
        if room > tonumber(last) then L.stop() return end
        local a = L.door(room)
        L.st_put("at", a & 0xFF) L.mem:write_u8(L.sym.st + L.at.at + 1, a >> 8)
        L.put("st", 0, 0xEE) L.put("st", 1, 60) L.st_put("mode", 0) L.st_put("timer", 0)
    elseif n % 7 == 2 then
        L.put("st", 0, 0x78) L.put("st", 1, 0x38) L.st_put("mode", 0)
    elseif n % 7 == 5 then
        state = raw("st", L.env("STATE")) .. raw("cells", 576) .. raw("room_tile", 15) .. raw("room_colour", 15)
        room = room + 1
    end
end)
L.each(function(f)
    L.key("0", f > 1080 and f < 1140)
    if wait then
        wait = wait - 1
        if wait == 0 then
            L.io:write_u8(0x243B, 0x12)
            local bank = L.io:read_u8(0x253B)
            local o = assert(io.open(string.format("%s/%02d", os.getenv("MONTY_OUT"), room - 1), "wb"))
            o:write(state, L.ram(0x40000 + bank * 0x4000, 49152), share(":sprites:attr_ram", 1024), share(":sprites:pattern_ram", 16384))
            o:close()
            state, wait = nil, nil
        end
    end
end)
