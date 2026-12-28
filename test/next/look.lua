-- Takes pictures of the program, to look at.
--   MONTY_AT      frames of the pictures, "1200 1500"
--   MONTY_KEYS and MONTY_POKES  see lib.lua
if STARTED then return end
STARTED = true
L = dofile(os.getenv("MONTY_LIB"))
local at = {}
for v in (os.getenv("MONTY_AT") or ""):gmatch("%d+") do at[tonumber(v)] = true end
--   MONTY_TOUR    "FRAME:ROOM:X:Y ...", goes to a room and puts Monty there. X 0 leaves him as he comes in
local tour = {}
for f, r, x, y in (os.getenv("MONTY_TOUR") or ""):gmatch("(%d+):(%d+):(%d+):(%d+)") do tour[#tour + 1] = { tonumber(f), tonumber(r), tonumber(x), tonumber(y) } end
local ready, want, place = L.sym.ready
T1 = L.mem:install_write_tap(ready, ready, "ready", function(_, v)
    if v ~= 1 then return end
    if place and place[3] == 0 then place = nil
    elseif place then
        L.put("st", 0, place[3]) L.put("st", 1, place[4]) L.st_put("mode", 0) L.st_put("timer", 0)
        L.st_put("from_x", place[3]) L.st_put("from_y", place[4]) L.st_put("lives", 0x86) place = nil
    elseif want then
        local a = L.door(want[2])
        L.st_put("at", a & 0xFF) L.mem:write_u8(L.sym.st + L.at.at + 1, a >> 8)
        L.put("st", 0, 0xEE) L.put("st", 1, 60) L.st_put("mode", 0) L.st_put("crumbling", 0)
        want, place = nil, want
    end
end)
L.each(function(f)
    for _, t in ipairs(tour) do if f == t[1] then want = t end end
    L.events(f)
    if at[f] then
        L.snap()
        print(string.format("look %d: pc %04x ticks %d ready %d late %d room %d mode %d x %d y %d", f, L.cpu.state["PC"].value,
            L.get("ticks"), L.get("ready"), L.get("late"), L.st("room"), L.st("mode"), L.get("st", 0), L.get("st", 1)))
    end
end)
