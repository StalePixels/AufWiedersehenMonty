-- The start-up. When the loading screen is complete, saves Layer 2 and the palette index of
-- each pixel; or, with no tape, waits and saves the text of the start-up.
--   MONTY_OUT  a file   MONTY_AT  the frame, 0 for the moment before the title
if STARTED then return end
STARTED = true
L = dofile(os.getenv("MONTY_LIB"))
local function save()
    L.io:write_u8(0x243B, 0x12)
    local bank = L.io:read_u8(0x253B)
    local f = assert(io.open(os.getenv("MONTY_OUT"), "wb"))
    f:write(L.ram(0x40000 + bank * 0x4000, 49152))
    f:close()
    L.snap()
    print("start: frame " .. L.frame)
    L.stop()
end
if L.env("AT") == 0 then
    -- load() of main.c begins when the start-up is over
    local a = L.sym.load_group
    T1 = L.mem:install_read_tap(a, a, "load", function()
        if L.cpu.state["PC"].value == a and L.frame > 300 and not DONE then DONE = true save() end
    end)
end
L.each(function(f) if f == L.env("AT") then save() end end)
