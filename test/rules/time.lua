-- Runs the original in a 128K Spectrum in MAME and logs how long each pass of its main
-- loop takes, in frames and in T-states. time.sh starts it.
-- MONTY_TAP is the tape, MONTY_LOG the log, MONTY_ROOMS "first last", MONTY_KEYS the input byte.
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_ = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("MONTY_LOG"), "w"))
local f = assert(io.open(os.getenv("MONTY_TAP"), "rb"))
local tap = f:read("a") f:close()
local first, last = os.getenv("MONTY_ROOMS"):match("(%d+) (%d+)")
local music = tonumber(os.getenv("MONTY_MUSIC") or "0")
local PASSES = 40
local keys = tonumber(os.getenv("MONTY_KEYS") or "0")

local function put(a, at, n) for i = 0, n - 1 do mem:write_u8(a + i, tap:byte(at + i + 1)) end end
local function bytes(a, s) for v in s:gmatch("%x%x") do mem:write_u8(a, tonumber(v, 16)) a = a + 1 end end

local state, pass, room, t0, th = 0, 0, tonumber(first), 0, 0
local function now() return m.time:as_double() * 3546900 end

taps = {}
local frames = 0
taps[1] = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if state == 0 and frames == 100 then
        state = 1
        io_:write_u8(0x7ffd, 0x14) put(0xc000, 50493, 8000)
        io_:write_u8(0x7ffd, 0x16) put(0xc000, 58497, 12000)
        io_:write_u8(0x7ffd, 0x10)
        put(0x5b00, 8239, 9472) put(0x8000, 49465, 1024) put(0x8400, 17717, 31744)
        bytes(0xacec, string.format("3e%02x5fc9", keys))        -- the input
        bytes(0x9f8f, "3e0132008400000000")                     -- no menu
        mem:write_u8(0x9f90, music) bytes(0x9f91, "320084")
        bytes(0x9f94, "0000")
        mem:write_u8(0x83ff, 0)
        bytes(0xa02e, "cd40fd")                                 -- the change of room
        bytes(0xfd40, "3a7ffdb7ca" .. "bf88" .. "3d3222f2322ef2210000227ffdcd36a6c3bf88")
        bytes(0xfd48, "322ef2af327ffdcd36a6c3bf88")
        mem:write_u8(0xfd7f, 0)
        cpu.state["SP"].value = 0x5b7c
        cpu.state["IFF1"].value = 0 cpu.state["IFF2"].value = 0
        cpu.state["PC"].value = 0x8000
    end
end)
taps[2] = mem:install_read_tap(0xa02b, 0xa02b, "loop", function(a, d)
    if state ~= 1 or cpu.state["PC"].value ~= 0xa02b then return end
    pass = pass + 1
    local n = pass % PASSES
    if n == 1 then
        if room > tonumber(last) then out:close() state = 2 m:exit() return end
        mem:write_u8(0xfd7f, room + 1) room = room + 1
        mem:write_u8(0xf254, 0x85)
        mem:write_u8(0x8ff4, 0) mem:write_u8(0xf279, 1)
    end
end)
taps[3] = mem:install_read_tap(0xa1e8, 0xa1e8, "halt", function(a, d)
    if state ~= 1 or cpu.state["PC"].value ~= 0xa1e8 then return end
    th = now()
end)
taps[4] = mem:install_read_tap(0xa1ea, 0xa1ea, "go", function(a, d)
    if state ~= 1 or cpu.state["PC"].value ~= 0xa1ea then return end
    local t = now()
    if pass > 0 then out:write(string.format("%d %d %.0f %.3f %02x %02x\n", room - 1, pass % PASSES, th - t0, (t - t0) / 70908, mem:read_u8(0x8ff4), mem:read_u8(0xf22e))) end
    t0 = t
end)
