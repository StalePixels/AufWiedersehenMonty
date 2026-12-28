-- Where the time goes: the functions that run at many moments between two frames.
--   MONTY_FROM MONTY_TO  frames     MONTY_KEYS and MONTY_POKES as in look.lua
if STARTED then return end
STARTED = true
L = dofile(os.getenv("MONTY_LIB"))
L.script()
local list = {}
for line in io.lines(os.getenv("MONTY_MAP")) do
    local n, a, sec = line:match("^([%w_]+)%s+= %$(%x+) ; addr, %w+, [^,]*, [^,]*, ([%w_]+)")
    if n and not n:match("^l_") and not n:match("^i_") then list[#list + 1] = { tonumber(a, 16), n } end
end
table.sort(list, function(x, y) return x[1] < y[1] end)
local function name(pc)
    local bank = 0
    if pc >= 0xC000 then L.io:write_u8(0x243B, 0x56) bank = L.io:read_u8(0x253B) & 0xFE end
    local a, best = bank << 16 | pc, "?"
    for _, e in ipairs(list) do if e[1] <= a then best = e[2] else break end end
    return best
end
local count, all = {}, 0
while L.frame < L.env("FROM") do emu.wait(0.02) end
while L.frame < L.env("TO") do
    emu.wait(0.00037)
    local pc = L.cpu.state["PC"].value
    count[pc] = (count[pc] or 0) + 1
    all = all + 1
end
local by = {}
for pc, n in pairs(count) do local k = name(pc) by[k] = (by[k] or 0) + n end
local out = {}
for k, n in pairs(by) do out[#out + 1] = { n, k } end
table.sort(out, function(x, y) return x[1] > y[1] end)
for i = 1, math.min(22, #out) do print(string.format("%5.1f%%  %s", out[i][1] * 100 / all, out[i][2])) end
L.stop()
