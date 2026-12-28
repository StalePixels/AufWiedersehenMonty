-- What the tests on the Next share. A test starts with
--   if STARTED then return end STARTED = true   L = dofile(os.getenv("MONTY_LIB"))
local L = { frame = 0 }
local m = manager.machine
L.cpu = m.devices[":maincpu"]
L.mem = L.cpu.spaces["program"]
L.io = L.cpu.spaces["io"]
L.sym = {}
for line in io.lines(os.getenv("MONTY_MAP")) do
    local n, a = line:match("^_([%w_]+)%s+= %$(%x+) ; addr")
    if n then L.sym[n] = tonumber(a, 16) & 0xFFFF end
end
function L.env(n) return tonumber(os.getenv("MONTY_" .. n) or "0") end
-- A variable in main memory.
function L.get(n, o) return L.mem:read_u8(L.sym[n] + (o or 0)) end
L.at = {}
for n, o in os.getenv("MONTY_OFFSETS"):gmatch("([%w_]+)=(%d+)") do L.at[n] = tonumber(o) end
-- A byte of the state of the game.
function L.st(n, o) return L.get("st", L.at[n] + (o or 0)) end
function L.st_put(n, v) L.mem:write_u8(L.sym.st + L.at[n], v) end
function L.put(n, o, v) L.mem:write_u8(L.sym[n] + o, v) end
function L.bytes(n, o, count)
    local t = {}
    for i = 0, count - 1 do t[#t + 1] = string.format("%02x", L.get(n, o + i)) end
    return table.concat(t)
end
local field = {}
for _, p in pairs(m.ioport.ports) do
    for n, f in pairs(p.fields) do
        local k = n:lower():match("^(%w+)")
        if k and p.tag:match("LINE") and not field[k] then field[k] = f end
    end
end
L.field = field
function L.key(k, down) if field[k] then field[k]:set_value(down and 1 or 0) else print("no key " .. k) end end
-- Calls f in every frame, and keeps the notifier alive.
function L.each(f)
    NOTE = emu.add_machine_frame_notifier(function() L.frame = L.frame + 1 f(L.frame) end)
end
-- MONTY_KEYS "FRAME:KEY:FRAMES ..." presses keys, MONTY_POKES "FRAME:NAME+OFFSET=VALUE ..."
-- writes a field of the state or a variable. All numbers are decimal.
function L.events(f)
    if not L.keys then
        L.keys, L.pokes = {}, {}
        for f, k, n in (os.getenv("MONTY_KEYS") or ""):gmatch("(%d+):(%w+):(%d+)") do L.keys[#L.keys + 1] = { tonumber(f), k, tonumber(n) } end
        for f, n, o, v in (os.getenv("MONTY_POKES") or ""):gmatch("(%d+):([%w_]+)%+(%d+)=(%d+)") do
            L.pokes[#L.pokes + 1] = { tonumber(f), n, tonumber(o), tonumber(v) }
        end
    end
    for _, k in ipairs(L.keys) do
        if f == k[1] then L.key(k[2], true) elseif f == k[1] + k[3] then L.key(k[2], false) end
    end
    L.fly()
    for _, p in ipairs(L.pokes) do
        if f == p[1] then if L.at[p[2]] then L.st_put(p[2], p[4]) else L.put(p[2], p[3], p[4]) end end
    end
end
-- The place in the map of rooms just before a room: at the right edge of it, the next room is that one.
function L.door(room)
    local s = L.ram(0x40000 + 48 * 0x2000 + 0xA843 - 0x5B00, 256)
    for i = 1, 255 do if s:byte(i + 1) == room then return 0xA843 + i - 1 end end
end
-- Bytes of the machine's RAM. Page p starts at 0x40000 + p * 0x2000.
local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
function L.ram(at, n) return ram:read_block(at, n) end
-- Puts Monty in a plane: room 0, on the desk, with a ticket and the key down. MONTY_FLY does it.
local fly
function L.fly()
    if L.env("FLY") == 0 or L.st("room") == 99 then return end
    local s = field.symbol
    if L.frame > 1240 and not fly then
        fly = 1
        local a = L.door(0)
        L.st_put("at", a & 0xFF) L.mem:write_u8(L.sym.st + L.at.at + 1, a >> 8)
        L.put("st", 0, 0xEE) L.put("st", 1, 60) L.st_put("mode", 0)
    elseif fly and L.st("room") == 0 and L.st("flight") + L.st("flight", 1) == 0 and fly < 30 then
        fly = fly + 1
        for i = 1, 4 do if L.get("st", 9 * i + 3) == 0xD0 then L.put("st", 0, L.get("st", 9 * i)) L.put("st", 1, L.get("st", 9 * i + 1)) end end
        L.st_put("mode", 0) L.st_put("slot", 0)
        L.key("symbol", true)
    end
end
function L.script() L.each(L.events) end
function L.snap(name) m.video:snapshot() end
function L.stop() m:exit() end
return L
