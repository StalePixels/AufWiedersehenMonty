-- Logs what goes to the AY on the title, tick by tick.   MONTY_LOG  MONTY_TICKS
if STARTED then return end
STARTED = true
L = dofile(os.getenv("MONTY_LIB"))
local log, n, line = assert(io.open(os.getenv("MONTY_LOG"), "w")), 0, {}
local R = L.sym.tune_tick
T1 = L.mem:install_read_tap(R, R, "tick", function()
    if L.cpu.state["PC"].value ~= R or L.st("room") ~= 99 then return end
    if n > 0 then log:write(table.concat(line, " "), "\n") end
    line, n = {}, n + 1
    if n > L.env("TICKS") then log:close() L.stop() end
end)
local A = L.sym.ay                              -- void ay(uint8_t reg, uint8_t value)
T2 = L.mem:install_read_tap(A, A, "ay", function()
    if L.cpu.state["PC"].value ~= A then return end
    local sp = L.cpu.state["SP"].value
    line[#line + 1] = L.mem:read_u8(sp + 2) .. "=" .. L.mem:read_u8(sp + 3)
end)
L.each(function() end)
