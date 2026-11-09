-- MAME runner for tools/mame/run.py, plays an input script frame by frame on the Japanese Mega
-- Drive (megadrij), and writes a line a frame to the trace file, the frame, and a 64-bit FNV-1a
-- hash of the 68k's work RAM ($FF0000-$FFFFFF) read at the start of the vertical blank, so a
-- native run can be compared with MAME's frame by frame (tools/mame/compare.py).
-- Pokes and holds (as tools/oracle/run.py's --poke and --hold) are written into work RAM before
-- the frame. Options come from the environment, AS_SCRIPT (the parsed script, "frame:p1|p2"
-- lines of pad words), AS_FRAMES, AS_TRACE, AS_POKE, AS_HOLD, AS_SHOTS (a directory) and
-- AS_EVERY (a screenshot every N frames).
local frames = tonumber(os.getenv("AS_FRAMES") or "600")
local trace = io.open(os.getenv("AS_TRACE") or "mame.trace", "w")
local shots, every = os.getenv("AS_SHOTS"), tonumber(os.getenv("AS_EVERY") or "0")

local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local screen = manager.machine.screens[":megadriv"] or manager.machine.screens:at(1)

-- the pads, MAME's input fields for the Mega Drive control pad
local ioport = manager.machine.ioport
local fields = {}
for tag, port in pairs(ioport.ports) do
  for fname, field in pairs(port.fields) do
    fields[tag .. "/" .. fname] = field
  end
end
local names = { UP = "Up", DOWN = "Down", LEFT = "Left", RIGHT = "Right",
                A = "A", B = "B", C = "C", START = "Start" }
local function pad_fields(player)
  local out = {}
  for bit, nm in pairs(names) do
    for key, f in pairs(fields) do
      local pn = (f.player + 1)
      if pn == player and (f.name == nm or f.name == ("P" .. player .. " " .. nm) or f.name:match("%s" .. nm .. "$") or f.name:match("Button " .. nm)) then
        out[bit] = f
      end
    end
  end
  return out
end
local pads = { pad_fields(1), pad_fields(2) }
local bits = { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, B = 16, C = 32, A = 64, START = 128 }

-- the script, "frame:w1|w2" lines (pad words as tools/oracle/script.py's PAD_BITS)
local entries = {}
for line in (os.getenv("AS_SCRIPT") or ""):gmatch("[^\n]+") do
  local f, w1, w2 = line:match("(%d+):(%d+)|(%d+)")
  if f then entries[#entries + 1] = { tonumber(f), tonumber(w1), tonumber(w2) } end
end
local ei, held = 1, { 0, 0 }
local function set_pads(frame)
  while ei <= #entries and entries[ei][1] <= frame do
    held = { entries[ei][2], entries[ei][3] }
    ei = ei + 1
  end
  for p = 1, 2 do
    for name, bit in pairs(bits) do
      local f = pads[p][name]
      if f then f:set_value((held[p] & bit) ~= 0 and 1 or 0) end
    end
  end
end

local function parse_pokes(spec)   -- "FRAME:ADDR=VAL,ADDR=VAL;FRAME:..." -> { [frame] = {{addr, val}, ...} }
  local out = {}
  for part in (spec or ""):gmatch("[^;]+") do
    local fr, kvs = part:match("(%d+):(.*)")
    if fr then
      out[tonumber(fr)] = out[tonumber(fr)] or {}
      for a, v in kvs:gmatch("(%x+)=(%x+)") do
        table.insert(out[tonumber(fr)], { tonumber(a, 16), tonumber(v, 16) })
      end
    end
  end
  return out
end
local pokes, hold = parse_pokes(os.getenv("AS_POKE")), {}
for a, v in (os.getenv("AS_HOLD") or ""):gmatch("(%x+)=(%x+)") do hold[#hold + 1] = { tonumber(a, 16), tonumber(v, 16) } end

local function hash_ram()
  local h = 0xcbf29ce484222325
  for a = 0xFF0000, 0xFFFFFF, 4 do
    local v = mem:read_u32(a)
    for s = 24, 0, -8 do
      h = (h ~ ((v >> s) & 0xFF)) * 0x100000001b3
    end
  end
  return h
end

local frame = 0
local ramdir, ramlast = os.getenv("AS_RAMDIR"), tonumber(os.getenv("AS_RAMLAST") or "0")
local function on_frame()
  -- called at the start of each frame (the vertical blank)
  trace:write(string.format("%d %016x\n", frame, hash_ram()))
  if ramdir and frame <= ramlast then                     -- work RAM a frame (AS_RAMDIR/FRAME.ram), for a diff against another run's
    local f = io.open(string.format("%s/%06d.ram", ramdir, frame), "wb")
    local parts = {}
    for a = 0xFF0000, 0xFFFFFF, 4 do
      local v = mem:read_u32(a)
      parts[#parts + 1] = string.char((v >> 24) & 0xFF, (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF)
    end
    f:write(table.concat(parts))
    f:close()
  end
  if shots and every > 0 and frame % every == 0 then
    screen:snapshot(string.format("%s/f%05d.png", shots, frame))
  end
  frame = frame + 1
  if frame >= frames then
    trace:close()
    local dump = os.getenv("AS_RAMDUMP")
    if dump then
      local f = io.open(dump, "wb")
      for a = 0xFF0000, 0xFFFFFF do f:write(string.char(mem:read_u8(a))) end
      f:close()
    end
    manager.machine:exit()
    return
  end
  for _, kv in ipairs(pokes[frame] or {}) do mem:write_u16(0xFF0000 | kv[1], kv[2]) end
  for _, kv in ipairs(hold) do mem:write_u16(0xFF0000 | kv[1], kv[2]) end
  set_pads(frame)
end
emu.register_frame_done(on_frame)
