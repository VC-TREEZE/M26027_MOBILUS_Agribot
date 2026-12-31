-- ============================================================================
--  Agribot : M26027 MOBILUS Agribot telemetry widget (EdgeTX, color LCD)
--  Radio   : RadioMaster TX16S MK3 (800x480) / scales to 480x272
--  Frame   : CRSF user type 0x7F, payload 60 byte, FORMAT 0x01
--
--  Install : SD /WIDGETS/Agribot/main.lua
--            Screen layout "Full screen" -> add widget "Agribot"
--            Long-press widget -> Full screen : tap = next page
--
--  Step 1 (this file) : GUI + decoder + DEMO data
--  Step 2            : commPoll() -> crossfireTelemetryPop() 0x7F
-- ============================================================================

local W_NAME = "Agribot"

-- ---------------------------------------------------------------- constants --
local floor, ceil, min, max = math.floor, math.ceil, math.min, math.max
local sin, cos, rad, abs, sqrt = math.sin, math.cos, math.rad, math.abs, math.sqrt
local CRSF_TYPE_AGRIBOT = 0x7F
local FORMAT_ID         = 0x01
local PAYLOAD_LEN       = 60

local SPEED_MAX  = 3.0      -- m/s : gauge full scale
local TORQUE_MAX = 15.0     -- A   : 100 % torque (wheel glow)
local SOC_WARN   = 30
local SOC_ALARM  = 15

local B_SYS, B_DRV, B_STR, B_TRQ, B_SPD, B_ANG, B_BAT = 2, 10, 18, 26, 34, 42, 50

local TXT_CTRL  = { [0] = "NONE", "RC", "CMD" }
local TXT_CMODE = { [0] = "BULK", "INDIVIDUAL" }
local TXT_DRVST = { [0] = "Not ready", "Locked", "Ready", "Driving", "Braking", "Rollback stop",
                    "Neutral", "Emergency", "Parked", "Need more torque" }
local TXT_DMODE = { [0] = "Speed mode", "Torque mode" }     -- DrvMot_Mode : 0 Speed, 1 Torque, 2 Error, 3 N/A
local TXT_GEAR  = { [0] = "P", "R", "N", "D" }
local TXT_STRM  = { [0] = "FRONT", "REAR", "CRAB", "COUNTER", "O-TURN", "X-PARK" }
-- VCU error level (err_code.h : 0 알림, 1 경고1, 2 경고2, 3 경고3, 4 긴급)
local TXT_ERRLV = { [0] = "Notice", "Warning 1", "Warning 2", "Warning 3", "Emergency" }
-- vehicle reaction per level (err_fail_safe.c reference design, edit when M26027 fixes it)
local TXT_ERRACT = { [0] = "Info only",
                     "Speed limited",
                     "Front steer only, slow",
                     "Rear steer only, slow",
                     "Vehicle stopping" }
-- optional text per error code : [1700] = "RL steer comm lost", ...
local TXT_ERRCODE = {}
local TXT_WHEEL = { "FL", "FR", "RL", "RR" }

-- steer-mode icon (deg, + = CCW) FL, FR, RL, RR
local ICON_ANG = {
  [0] = {  22,  22,   0,   0 },
  [1] = {   0,   0, -22, -22 },
  [2] = {  22,  22,  22,  22 },
  [3] = {  22,  22, -22, -22 },
  [4] = { -45,  45,  45, -45 },
  [5] = {  45, -45, -45,  45 },
}

-- ------------------------------------------------------------------ colors --
local C = {}
local LOGO_CYAN, LOGO_INK = 0, 0     -- TREEZE logo colors (set in create)
local BGSET = {}             -- surface colors : never greyed when stale
local function initColors()
  C.bg     = lcd.RGB(12, 16, 26)
  C.card   = lcd.RGB(24, 30, 46)
  C.card2  = lcd.RGB(36, 44, 66)
  C.track  = lcd.RGB(44, 52, 76)
  C.text   = lcd.RGB(238, 242, 250)
  C.muted  = lcd.RGB(128, 138, 160)
  C.grey   = lcd.RGB(84, 90, 104)
  C.cyan   = lcd.RGB(64, 196, 255)
  C.green  = lcd.RGB(72, 214, 140)
  C.amber  = lcd.RGB(255, 184, 64)
  C.yellow = lcd.RGB(240, 214, 70)
  C.red    = lcd.RGB(255, 84, 84)
  C.dred   = lcd.RGB(120, 24, 32)
  C.blue   = lcd.RGB(100, 140, 255)
  C.purple = lcd.RGB(176, 124, 255)
  C.chassis= lcd.RGB(52, 62, 90)
  C.chEdge = lcd.RGB(86, 100, 140)
  C.alu    = lcd.RGB(112, 122, 140)     -- aluminium frame (kept darker than tyres)
  C.wheelc = lcd.RGB(226, 230, 238)     -- tyre
  C.alu2   = lcd.RGB(150, 160, 178)     -- telescopic section
  C.aluDk  = lcd.RGB(92, 100, 116)
  C.lime   = lcd.RGB(140, 200, 64)      -- frame brackets (vehicle colour)
  C.batt   = lcd.RGB(58, 64, 76)
  C.orange = lcd.RGB(240, 140, 40)
  C.box    = lcd.RGB(196, 176, 140)
  C.tire   = lcd.RGB(150, 158, 176)
  C.ink    = lcd.RGB(10, 14, 22)
  C.white  = lcd.RGB(255, 255, 255)
  C.glow   = lcd.RGB(28, 84, 62)
  C.onfill = lcd.RGB(14, 52, 64)
  BGSET = { [C.bg] = true, [C.card] = true, [C.card2] = true, [C.track] = true,
            [C.chassis] = true, [C.chEdge] = true,
            [C.alu] = true, [C.alu2] = true, [C.aluDk] = true, [C.batt] = true, [C.ink] = true }
end

local stale = false
-- EdgeTX takes an lcd.RGB() colour directly in the flags (no setColor round trip)
local function col(c, keep)
  if stale and not keep and not BGSET[c] then return C.grey end
  return c
end

-- ------------------------------------------------------------------- scale --
local Z = { x = 0, y = 0, w = 800, h = 480, sx = 1, sy = 1, s = 1, big = true }
-- hot helpers read upvalues (zx, zy, ...) instead of table fields : call zsync() after changing Z
local zx, zy, zsx, zsy, zs, zs1 = 0, 0, 1, 1, 1, true
-- SZ[n] = S_(n) for literal sizes 0..450 : a table read instead of a call. One table per
-- scale, kept (the status-bar pages switch between two scales every frame).
local SZ, SZC = nil, {}
local function zsync()
  zx, zy, zsx, zsy, zs = Z.x, Z.y, Z.sx, Z.sy, Z.s; zs1 = (zs == 1)
  SZ = SZC[zs]
  if not SZ then
    SZ = {}
    for n = 0, 450 do local r = floor(n * zs + 0.5) SZ[n] = (r < 1) and 1 or r end
    SZC[zs] = SZ
  end
end
local function X(v) return zx + floor(v * zsx + 0.5) end
local function Y(v) return zy + floor(v * zsy + 0.5) end
local function S_(v)
  if zs1 and v >= 1 then return floor(v + 0.5) end      -- 800x480 main page : no scaling
  local r = floor(v * zs + 0.5) if r < 1 then return 1 end return r
end

local F = {}
-- EdgeTX colour radios : the font is ONE index in flag bits 8..11 (STD 0, BOLD 1, TINSIZE 2,
-- SMLSIZE 3, MIDSIZE 4, DBLSIZE 5, XXLSIZE 6). Sizes must never be added together : BOLD is its
-- own font (22 px bold), SMLSIZE + BOLD would become MIDSIZE. 800x480 heights : 12/18/22/33/44 px.
local TIN = TINSIZE or SMLSIZE
F.FHB = { [TIN] = 13, [SMLSIZE] = 18, [0] = 22, [BOLD] = 22, [MIDSIZE] = 33, [DBLSIZE] = 44 }
F.FHS = { [TIN] = 10, [SMLSIZE] = 13, [0] = 16, [BOLD] = 16, [MIDSIZE] = 24, [DBLSIZE] = 32 }
local FHT = F.FHB
local function initFonts()
  FHT = Z.big and F.FHB or F.FHS
  if Z.big then F.s, F.n, F.m, F.mb, F.l = TIN, SMLSIZE, 0, BOLD, MIDSIZE
  else          F.s, F.n, F.m, F.mb, F.l = TIN, TIN, SMLSIZE, SMLSIZE, 0 end
end
local function fh(f)   -- approx font height (for vertical centering)
  return FHT[f] or 17
end

-- --------------------------------------------------------------- primitives --
local FR, FC, FT, DT, DL = lcd.drawFilledRectangle, lcd.drawFilledCircle, lcd.drawFilledTriangle, lcd.drawText, lcd.drawLine
-- col() is inlined in the hot primitives : "if stale and not keep and not BGSET[c] then c = C.grey end"
local function text(x, y, s, flags, c, keep)
  c = c or C.text
  if stale and not keep and not BGSET[c] then c = C.grey end
  DT(x, y, s, (flags or 0) + c)
end
local function ctext(cx, cy, s, f, c, keep)  -- centered both ways
  c = c or C.text
  if stale and not keep and not BGSET[c] then c = C.grey end
  DT(cx, cy - floor((FHT[f] or 17) / 2), s, f + CENTER + c)
end
local function rect(x, y, w, h, c, keep)
  if w > 0 and h > 0 then
    if stale and not keep and not BGSET[c] then c = C.grey end
    FR(x, y, w, h, c)
  end
end
local function disc(x, y, r, c, keep)
  if r >= 1 then
    if stale and not keep and not BGSET[c] then c = C.grey end
    FC(x, y, r, c)
  end
end
local function line(x1, y1, x2, y2, c, keep) DL(x1, y1, x2, y2, SOLID, col(c, keep)) end
local function tri(x1, y1, x2, y2, x3, y3, c, keep)
  if stale and not keep and not BGSET[c] then c = C.grey end
  FT(x1, y1, x2, y2, x3, y3, c)
end

-- rounded rectangle : 2 rects + 4 corner discs
local function rrect(x, y, w, h, r, c, keep)
  if stale and not keep and not BGSET[c] then c = C.grey end
  local m = (w < h) and w or h
  if r + r >= m then r = floor((m - 1) / 2) end
  if r < 2 then if w > 0 and h > 0 then FR(x, y, w, h, c) end return end
  if r <= 3 then FR(x + r, y, w - r - r, h, c); FR(x, y + r, w, h - r - r, c) return end   -- small : chamfer
  local r2, x2, y2 = r + r, x + w - r - 1, y + h - r - 1
  FR(x + r, y, w - r2, h, c)
  FR(x, y + r, w, h - r2, c)
  FC(x + r, y + r, r, c); FC(x2, y + r, r, c); FC(x + r, y2, r, c); FC(x2, y2, r, c)
end
local function rbox(x, y, w, h, r, fill, edge, keep)   -- rounded with 2px border
  if edge then rrect(x, y, w, h, r, edge, keep); rrect(x + 2, y + 2, w - 4, h - 4, r - 2, fill, keep)
  else rrect(x, y, w, h, r, fill, keep) end
end

-- ring segment : angles deg, 0 = 12 o'clock, clockwise. ~12 deg per segment (< 0.7 px error at r 120), points reused.
local function arc(cx, cy, r1, r2, a0, a1, c, keep)
  if a1 <= a0 then return end
  local cc = col(c, keep)
  local n = ceil((a1 - a0) / 12)
  local st = rad((a1 - a0) / n)
  local t = rad(a0)
  local sn, cs = sin(t), cos(t)
  local xa, ya = floor(cx + r1 * sn + 0.5), floor(cy - r1 * cs + 0.5)
  local xb, yb = floor(cx + r2 * sn + 0.5), floor(cy - r2 * cs + 0.5)
  local rm, cw = (r1 + r2) / 2, floor((r2 - r1) / 2)
  if cw >= 1 then FC(floor(cx + rm * sn + 0.5), floor(cy - rm * cs + 0.5), cw, cc) end
  for _ = 1, n do
    t = t + st
    sn, cs = sin(t), cos(t)
    local xc, yc = floor(cx + r2 * sn + 0.5), floor(cy - r2 * cs + 0.5)
    local xd, yd = floor(cx + r1 * sn + 0.5), floor(cy - r1 * cs + 0.5)
    FT(xa, ya, xb, yb, xc, yc, cc); FT(xa, ya, xc, yc, xd, yd, cc)
    xa, ya, xb, yb = xd, yd, xc, yc
  end
  if cw >= 1 then FC(floor(cx + rm * sn + 0.5), floor(cy - rm * cs + 0.5), cw, cc) end
end

-- 270 deg ring gauge, gap centred at the bottom, drawn with discs + a pie fan instead of
-- two triangles per segment. rings = { { r1, r2, frac 0..1, colour }, ... } outermost first.
local function pie(cx, cy, r, a0, a1, cc)          -- filled sector, degrees (0 = 12 o'clock, CW)
  local n = ceil((a1 - a0) / 6)                      -- 6 deg : chord sag < 0.2 px at r 120
  local t = rad(a0)
  local st = (rad(a1) - t) / n
  local xa, ya = floor(cx + r * sin(t) + 0.5), floor(cy - r * cos(t) + 0.5)
  for _ = 1, n do
    t = t + st
    local xb, yb = floor(cx + r * sin(t) + 0.5), floor(cy - r * cos(t) + 0.5)
    FT(cx, cy, xa, ya, xb, yb, cc)
    xa, ya = xb, yb
  end
end
local function gauge(cx, cy, rings, track, bg, keep)
  local tc, bb = col(track, keep), col(bg, keep)
  for i = 1, #rings do
    local g = rings[i]
    -- fill the disc with whichever colour covers more, then pie the smaller part (<= 135 deg)
    local f = g[3]
    if f > 0.5 then
      FC(cx, cy, g[2], col(g[4], keep))
      if f < 0.997 then pie(cx, cy, g[2] + 1, 225 + 270 * f, 495, tc) end   -- +1 : cover the disc rim
    else
      FC(cx, cy, g[2], tc)
      if f > 0.003 then pie(cx, cy, g[2] + 1, 225, 225 + 270 * f, col(g[4], keep)) end
    end
    FC(cx, cy, g[1] - 1, bb)
  end
  local rm = rings[1][2] + 2
  local k = floor(rm * 0.7071 + 0.5)
  FT(cx, cy, cx + k, cy + k, cx - k, cy + k, bb)            -- bottom 90 deg gap
  FR(cx - k, cy + k, 2 * k + 1, rm - k + 2, bb)
  for i = 1, #rings do                                      -- round ends
    local g = rings[i]
    local rmid, cw = (g[1] + g[2]) / 2, floor((g[2] - g[1]) / 2)
    if cw >= 1 then
      local q = rmid * 0.7071
      local on = g[3] > 0.003
      FC(floor(cx - q + 0.5), floor(cy + q + 0.5), cw, on and col(g[4], keep) or tc)   -- start (225)
      FC(floor(cx + q + 0.5), floor(cy + q + 0.5), cw, (g[3] >= 0.997) and col(g[4], keep) or tc)   -- end (135)
      if on then
        local t = rad(225 + 270 * g[3])
        FC(floor(cx + rmid * sin(t) + 0.5), floor(cy - rmid * cos(t) + 0.5), cw, col(g[4], keep))
      end
    end
  end
end

-- capsule (rotated) : center, width, length, deg (+ = CCW). No closure per call : the
-- returned capP(a, b) maps capsule coordinates (a along, b across) of the last capsule.
local kcx, kcy, kux, kuy, kvx, kvy, kdeg = 0, 0, 0, -1, 1, 0, 0
local function capSet(cx, cy, deg)
  if deg ~= kdeg then
    local t = rad(deg); local sn, cs = sin(t), cos(t)
    kux, kuy, kvx, kvy, kdeg = -sn, -cs, cs, -sn, deg
  end
  kcx, kcy = cx, cy
end
local function capP(a, b) return floor(kcx + kux * a + kvx * b + 0.5), floor(kcy + kuy * a + kvy * b + 0.5) end
local function capsule(cx, cy, w, len, deg, c, keep)
  local cc = col(c, keep)
  capSet(cx, cy, deg or 0)
  local hl, hw = (len - w) / 2, w / 2
  local ax, ay, bx, by = kux * hl, kuy * hl, kvx * hw, kvy * hw
  local px, py = cx + 0.5, cy + 0.5
  local x1, y1 = floor(px + ax - bx), floor(py + ay - by)
  local x2, y2 = floor(px + ax + bx), floor(py + ay + by)
  local x3, y3 = floor(px - ax + bx), floor(py - ay + by)
  local x4, y4 = floor(px - ax - bx), floor(py - ay - by)
  FT(x1, y1, x2, y2, x3, y3, cc); FT(x1, y1, x3, y3, x4, y4, cc)
  local r = floor(hw)
  if r >= 1 then FC(floor(px + ax), floor(py + ay), r, cc); FC(floor(px - ax), floor(py - ay), r, cc) end
  return capP
end

-- small icon wheel (steering tiles) : geometry cached per angle, cleared on layout
local ICW = {}
local function iconWheel(cx, cy, deg, c, keep)
  local q = ICW[deg]
  if not q then
    capSet(0, 0, deg)
    local hl, hw = (SZ[14] - SZ[6]) / 2, SZ[6] / 2
    local x1, y1 = capP(hl, -hw); local x2, y2 = capP(hl, hw)
    local x3, y3 = capP(-hl, hw); local x4, y4 = capP(-hl, -hw)
    local fx, fy = capP(hl, 0); local bx, by = capP(-hl, 0)
    q = { x1, y1, x2, y2, x3, y3, x4, y4, fx, fy, bx, by, floor(hw) }
    ICW[deg] = q
  end
  local cc = col(c, keep)
  FT(cx + q[1], cy + q[2], cx + q[3], cy + q[4], cx + q[5], cy + q[6], cc)
  FT(cx + q[1], cy + q[2], cx + q[5], cy + q[6], cx + q[7], cy + q[8], cc)
end

local function blink(p) return (floor(getTime() / (p or 50)) % 2) == 0 end

-- ----------------------------------------------------------------- decoder --
-- signal = len bits from bit 'start' of the 8-byte little-endian block at 'base' (len <= 17)
local P2 = {} for i = 0, 24 do P2[i] = 2 ^ i end
local function bits(pl, base, start, len)
  local i, off = base + floor(start / 8), start % 8
  local v = pl[i] or 0
  if off + len > 8 then
    v = v + (pl[i + 1] or 0) * 256
    if off + len > 16 then v = v + (pl[i + 2] or 0) * 65536 end
  end
  if off > 0 then v = floor(v / P2[off]) end
  return v % P2[len]
end
local function phys(pl, base, start, len, f, o) return bits(pl, base, start, len) * f + o end

local function decode(pl)
  local d = {}
  d.format, d.seq = pl[0], pl[1]
  d.alive    = bits(pl, B_SYS, 0, 4);   d.ctrl     = bits(pl, B_SYS, 4, 4)
  d.link     = bits(pl, B_SYS, 8, 2);   d.cmdReq   = bits(pl, B_SYS, 10, 2)
  d.ctrlMode = bits(pl, B_SYS, 12, 2)
  d.emsVeh   = bits(pl, B_SYS, 16, 2);  d.emsRem   = bits(pl, B_SYS, 18, 2)
  d.emsCmd   = bits(pl, B_SYS, 20, 2)                -- bits 22-23 blank (EMS_VCU removed)
  d.errLv    = bits(pl, B_SYS, 24, 3);  d.errCode  = bits(pl, B_SYS, 27, 13)
  d.drvSt    = bits(pl, B_DRV, 0, 4);   d.drvMode  = bits(pl, B_DRV, 4, 2)
  d.gear     = bits(pl, B_DRV, 6, 2)
  d.thr      = phys(pl, B_DRV, 8, 16, 0.1, 0)
  d.brk      = phys(pl, B_DRV, 24, 16, 0.1, 0)
  d.speed    = phys(pl, B_DRV, 40, 16, 0.001, -32)
  d.strMode  = bits(pl, B_STR, 0, 4);   d.strSt    = bits(pl, B_STR, 4, 4)
  d.strVelEn = bits(pl, B_STR, 8, 2)
  -- steering : VCU sends the vehicle convention (+ = left / CCW, right turn negative, ISO 8855, 261231),
  -- the same sign the remote shows, so values are used as they are ; drawing uses + = left (CCW)
  d.strIn    = phys(pl, B_STR, 16, 16, 0.01, -320)
  d.strDeg   = phys(pl, B_STR, 32, 16, 0.01, -320)
  d.strMax   = phys(pl, B_STR, 48, 16, 0.01, 0)       -- mode maximum, absolute (0 / 0xFFFF = not sent)
  d.trq, d.spd, d.ang = {}, {}, {}
  for i = 1, 4 do
    local s = (i - 1) * 16
    d.trq[i] = phys(pl, B_TRQ, s, 16, 0.01, -320)
    d.spd[i] = phys(pl, B_SPD, s, 16, 0.001, -32)
    d.ang[i] = phys(pl, B_ANG, s, 16, 0.01, -320)
  end
  d.soc = phys(pl, B_BAT, 0, 16, 0.1, 0)
  d.hvV = phys(pl, B_BAT, 16, 16, 0.01, 0)
  d.hvA = phys(pl, B_BAT, 32, 16, 0.1, -3200)
  return d
end

-- -------------------------------------------------------------- formatting --
local function okSpeed(v) return v and v >= -30 and v <= 30 end
local function okDeg(v)   return v and v >= -180 and v <= 180 end
local function okPct(v)   return v and v >= -100.5 and v <= 100.5 end
local function okAmp(v)   return v and v >= -300 and v <= 300 end
local function srcVal(n)
  if not getValue then return 0 end
  local v = getValue(n)
  return (type(v) == "number") and v or 0
end
local function spdVal(v, kmh)
  if not okSpeed(v) then return "--" end
  return kmh and string.format("%.1f", v * 3.6) or string.format("%.2f", v)
end
local function fDeg(v) if not okDeg(v) then return "--" end if v > -0.05 and v < 0.05 then return "0.0" end return string.format("%.1f", v) end
local function lookup(t, v) return t[v] or ((v == 14) and "Error" or "N/A") end

-- ------------------------------------------------------------------ state --
local S = { d = nil, pl = nil, rxCount = 0, lastRx = 0, lastSeq = nil, seqLost = 0,
            seqTotal = 0, aliveVal = nil, aliveT = 0, fmtBad = false, rawLen = 0, rawCmd = 0, page = 1 }
S.errSeen = {}                -- [code] = last seen tick
S.ERR_HOLD = 500           -- 5 s : keep a code listed after last reception
-- list rebuilt at most every 200 ms into one reused table (several callers per frame)
local K = { AE_LIST = {}, AE_T = -1000, EMS_SRC = {}, WPOS = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } }, SIDES = { -1, 1 } }
K.aeDesc = function(a, b) return a > b end
local function activeErrors()
  local now = getTime()
  if now - K.AE_T < 20 and now >= K.AE_T then return K.AE_LIST end
  K.AE_T = now
  for i = #K.AE_LIST, 1, -1 do K.AE_LIST[i] = nil end
  for code, t in pairs(S.errSeen) do
    if now - t > S.ERR_HOLD then S.errSeen[code] = nil else K.AE_LIST[#K.AE_LIST + 1] = code end
  end
  table.sort(K.AE_LIST, K.aeDesc)
  return K.AE_LIST
end
local function errText(code)
  local t = TXT_ERRCODE[code]
  return t and string.format("E%04d %s", code, t) or string.format("E%04d", code)
end

local PAGES = 5                -- 1 MAIN, 2 DETAIL, 3 DIAG, 4 SETTINGS, 5 REMOTE GUIDE
local PG_MAIN, PG_DETAIL, PG_DIAG, PG_SET, PG_GUIDE = 1, 2, 3, 4, 5
local PRESS, PRESS_N = {}, 0    -- press-and-hold zones (guide page)
S.pressId = nil
S.lastTouch = 0

-- ---------------------------------------------------------- user settings --
--  display-only preferences (no vehicle command). saved on SD card.
local U = { kmh = 0, wheel = 0, sign = 1, autoRet = 1 }   -- wheel : 0 speed, 1 torque
U.SET_FILE = "/WIDGETS/Agribot/settings.txt"

local function loadSettings(opt)
  U.kmh  = (opt.KmH == 1) and 1 or 0
  U.sign = (opt.SteerSign == -1) and -1 or 1
  pcall(function()
    local f = io.open(U.SET_FILE, "r")
    if not f then return end
    local txt = io.read(f, 128) or ""
    io.close(f)
    for k, v in string.gmatch(txt, "(%a+)=(%-?%d+)") do
      v = tonumber(v)
      if k == "kmh" then U.kmh = (v == 1) and 1 or 0
      elseif k == "wheel" then U.wheel = (v == 1) and 1 or 0
      elseif k == "sign" then U.sign = (v == -1) and -1 or 1
      elseif k == "autoRet" then U.autoRet = (v == 1) and 1 or 0 end
    end
  end)
end

local function saveSettings()
  pcall(function()
    local f = io.open(U.SET_FILE, "w")
    if not f then return end
    io.write(f, string.format("kmh=%d wheel=%d sign=%d autoRet=%d\n", U.kmh, U.wheel, U.sign, U.autoRet))
    io.close(f)
  end)
end

-- ------------------------------------------------------------ touch zones --
--  zones are registered while drawing, hit-tested on the next tap
local HITS, HITS_N = {}, 0
local function hit(x, y, w, h, fn)               -- zone tables are reused frame to frame
  HITS_N = HITS_N + 1
  local e = HITS[HITS_N]
  if e then e[1], e[2], e[3], e[4], e[5] = x, y, w, h, fn else HITS[HITS_N] = { x, y, w, h, fn } end
end
local TOAST = { txt = nil, t = 0 }
local function toast(s) TOAST.txt, TOAST.t = s, getTime() + 160 end
local FLASH = nil
local function gotoPage(p) S.page = (p - 1) % PAGES + 1; S.lastTouch = getTime() end

local function onPayload(pl, rawLen, rawCmd)
  local now = getTime()
  S.rxCount, S.lastRx = S.rxCount + 1, now
  S.rawLen, S.rawCmd, S.pl = rawLen or PAYLOAD_LEN, rawCmd or CRSF_TYPE_AGRIBOT, pl
  if pl[0] ~= FORMAT_ID then S.fmtBad = true return end
  S.fmtBad = false
  local d = decode(pl)
  if S.lastSeq then
    local step = (d.seq - S.lastSeq) % 256
    if step >= 1 then S.seqTotal = S.seqTotal + step; S.seqLost = S.seqLost + step - 1 end
  end
  S.lastSeq = d.seq
  if d.alive ~= S.aliveVal then S.aliveVal, S.aliveT = d.alive, now end
  S.d = d
  -- active error codes : VCU sends one code at a time, rotating every 2 s
  if d.errCode ~= 0 and d.errCode ~= 8191 and d.errLv <= 4 then
    S.errSeen[d.errCode] = now
  end
end

-- ------------------------------------------------------------------- DEMO --
local DEMO_FRAME = {
  0x01, 0x2A, 0x15, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xD3, 0xFA, 0x00, 0x00,
  0x00, 0xD2, 0x81, 0x00, 0x00, 0x00, 0xE8, 0x80, 0xF4, 0x7E, 0x00, 0x00, 0x2C, 0x7E,
  0x2C, 0x7E, 0x2C, 0x7E, 0x2C, 0x7E, 0xCE, 0x81, 0xD8, 0x81, 0xC9, 0x81, 0xD3, 0x81,
  0x26, 0x7F, 0xCC, 0x7E, 0x00, 0x7D, 0x00, 0x7D, 0x52, 0x03, 0x00, 0x14, 0x7B, 0x7D,
  0xEC, 0x04, 0xFF, 0xFF,
}
local demo = { t0 = nil, next = 0, seq = 0x2A, alive = 5 }
local function put16(pl, ofs, raw)
  raw = max(0, min(65535, floor(raw + 0.5)))
  pl[ofs] = raw % 256; pl[ofs + 1] = floor(raw / 256)
end
local function putBits(pl, base, start, len, v)
  local idx = base + floor(start / 8)
  pl[idx] = bit32.replace(pl[idx], v, start % 8, len)
end

-- demo scenario (87 s) : follows the control-flow design (261201) scenes
--  boot -> lock -> release -> drive -> brake -> lock -> mode change -> O-turn
--  -> rollback -> torque lack -> neutral -> warning 2 -> park (X) -> no owner
--  -> EMS -> no data
local DEMO_SCENES = {
  {  0,  5, "init"   }, {  5,  9, "lock"    }, {  9, 11, "ready"  }, { 11, 19, "drive"  },
  { 19, 22, "brake"  }, { 22, 25, "locked"  }, { 25, 28, "align"  }, { 28, 33, "oturn"  },
  { 33, 36, "rollbk" }, { 36, 40, "trqlack" }, { 40, 44, "neutral"}, { 44, 49, "warn2"  },
  { 49, 52, "parking"}, { 52, 56, "parked"  }, { 56, 59, "noowner"}, { 59, 63, "ems"    },
  { 63, 67, "sysem"  }, { 67, 71, "badwheel"}, { 71, 75, "reverse" }, { 75, 78, "pcwait"  },
  { 78, 83, "pcctrl" },
}
local DEMO_LEN = 87

local function demoPoll()
  local now = getTime()
  if not demo.t0 then demo.t0 = now end
  if now < demo.next then return end
  demo.next = now + 20
  local t = ((now - demo.t0) / 100) % DEMO_LEN
  local sc, u = nil, 0
  for _, e in ipairs(DEMO_SCENES) do
    if t >= e[1] and t < e[2] then sc = e[3]; u = (t - e[1]) / (e[2] - e[1]) end
  end
  if not sc then return end                                  -- no data at the end

  local pl = {}
  for i = 0, PAYLOAD_LEN - 1 do pl[i] = DEMO_FRAME[i + 1] end
  demo.seq, demo.alive = (demo.seq + 1) % 256, (demo.alive + 1) % 16
  pl[1] = demo.seq
  putBits(pl, B_SYS, 0, 4, demo.alive)

  local function speed(v)
    put16(pl, B_DRV + 5, (v + 32) / 0.001)
    for i = 1, 4 do put16(pl, B_SPD + (i - 1) * 2, (v + 32) / 0.001) end
  end
  local function trq(a) for i = 1, 4 do put16(pl, B_TRQ + (i - 1) * 2, (a + 320) / 0.01) end end
  local function thr(p) put16(pl, B_DRV + 1, p / 0.1) end
  local function brk(p) put16(pl, B_DRV + 3, p / 0.1) end
  local function gear(g) putBits(pl, B_DRV, 6, 2, g) end
  local function drv(st) putBits(pl, B_DRV, 0, 4, st) end
  local function dmode(m) putBits(pl, B_DRV, 4, 2, m) end
  local function steer(mode, st, inp, frac)
    putBits(pl, B_STR, 0, 4, mode); putBits(pl, B_STR, 4, 4, st)
    put16(pl, B_STR + 2, (inp + 320) / 0.01)
    local pat = ICON_ANG[mode]
    for i = 1, 4 do
      local deg = (mode >= 4) and pat[i] * (frac or 1) or (pat[i] / 22) * inp * 0.25   -- VCU sign + = left (CCW)
      put16(pl, B_ANG + (i - 1) * 2, (deg + 320) / 0.01)
    end
    local mx = (mode == 2) and 90 or ((mode >= 4) and 45 or 30)
    local rep = (mode >= 4) and 45 * (frac or 1) or inp * 0.01 * mx      -- fixed modes : |wheel| average
    put16(pl, B_STR + 4, (rep + 320) / 0.01)
    put16(pl, B_STR + 6, mx / 0.01)
  end
  local function err(lv, code)
    putBits(pl, B_SYS, 24, 3, lv)
    pl[B_SYS + 3] = bit32.replace(pl[B_SYS + 3], code % 32, 3, 5)
    pl[B_SYS + 4] = floor(code / 32)
  end

  -- defaults : remote owner, D, speed mode, front steering straight, stopped
  gear(3); dmode(0); thr(0); brk(0); speed(0); trq(0); steer(0, 0, 0)

  if sc == "init" then drv(0); gear(0)
  elseif sc == "lock" then drv(1)
  elseif sc == "ready" then drv(2); thr(20)
  elseif sc == "drive" then
    drv(3); thr(40); speed(0.4 + 1.2 * u); trq(6)
    steer(0, 0, 60 * sin(u * 6))
  elseif sc == "brake" then drv(4); brk(60); speed(1.6 * (1 - u)); trq(-5)
  elseif sc == "locked" then drv(1); brk(40)
  elseif sc == "align" then drv(1); steer(2, 1, 40)        -- crab selected, wheels moving
  elseif sc == "oturn" then drv(3); thr(30); steer(4, 0, (u < 0.5) and 70 or -70); trq(5); speed(0.0)
  elseif sc == "rollbk" then drv(5); thr(35); speed(-0.08); trq(7)
  elseif sc == "trqlack" then drv(9); dmode(1); thr(35); trq(7)
  elseif sc == "neutral" then drv(6); gear(2); speed(0.15)
  elseif sc == "warn2" then
    drv(3); thr(25); speed(0.6); trq(4); steer(0, 0, -40)
    err(2, (floor(t / 2) % 2 == 0) and 1700 or 1800)
  elseif sc == "parking" then drv(8); gear(0); steer(5, 1, 0, u)
  elseif sc == "parked" then drv(8); gear(0); steer(5, 0, 0, 1)
  elseif sc == "noowner" then drv(1); putBits(pl, B_SYS, 4, 4, 0)
  elseif sc == "pcwait" then
    drv(3); thr(20); speed(0.4); putBits(pl, B_SYS, 10, 2, 1)       -- PC requesting
  elseif sc == "pcctrl" then
    drv(3); thr(30); speed(0.8); trq(4); putBits(pl, B_SYS, 4, 4, 2)  -- PC drives
    steer(0, 0, 30 * sin(u * 6))
  elseif sc == "reverse" then
    drv(3); gear(1); thr(25); speed(-0.4); trq(-4)
  elseif sc == "sysem" then
    drv(4); brk(80); speed(0.6 * (1 - u)); err(4, 1900)
  elseif sc == "badwheel" then
    drv(3); thr(20); speed(0.5); trq(3)
    put16(pl, B_ANG + 6, 0); put16(pl, B_SPD + 6, 0)        -- RR : no data (raw 0)
  elseif sc == "ems" then
    drv(7); brk(100); speed(0.5 * (1 - u))
    putBits(pl, B_SYS, 18, 2, 1)
  end
  onPayload(pl, PAYLOAD_LEN, CRSF_TYPE_AGRIBOT)
end

-- ------------------------------------------------------------------- COMM --
-- CRSF telemetry from the ELRS module : every queued frame is taken (frames are queued,
-- reading until nil keeps SEQ counting right). data[1] = first byte after TYPE.
S.COMM_MAX_POP = 16                       -- frames per call (VCU sends 5 Hz, queue stays short)
local function commPoll(wgt)
  if not crossfireTelemetryPop then return end
  local ofs = wgt.options.PayOfs or 0
  for _ = 1, S.COMM_MAX_POP do
    local cmd, data = crossfireTelemetryPop()
    if cmd == nil then break end
    if cmd == CRSF_TYPE_AGRIBOT and type(data) == "table" then
      local n = #data
      local pl = {}
      for i = 0, PAYLOAD_LEN - 1 do pl[i] = data[1 + ofs + i] or 0 end
      if n < ofs + PAYLOAD_LEN then              -- short frame : count it, show it, do not decode
        S.rxCount, S.lastRx = S.rxCount + 1, getTime()
        S.rawLen, S.rawCmd, S.pl, S.fmtBad = n, cmd, pl, true
      else
        onPayload(pl, n, cmd)
      end
    else
      S.otherCnt, S.otherCmd = (S.otherCnt or 0) + 1, cmd   -- other CRSF frames (diag only)
    end
  end
end
local wgtDemo = nil
local function poll(wgt)
  local demoNow = (wgt.options.Demo == 1)
  if demoNow ~= wgtDemo then                   -- source switched : start link statistics fresh
    S.d, S.pl, S.rxCount, S.lastRx, S.lastSeq, S.seqLost, S.seqTotal = nil, nil, 0, 0, nil, 0, 0
    S.aliveVal, S.fmtBad, S.rawLen, S.rawCmd, S.otherCnt, S.otherCmd = nil, false, 0, 0, 0, nil
    S.errSeen = {}
  end
  wgtDemo = demoNow
  if wgtDemo then demoPoll() else commPoll(wgt) end
end

-- ============================================================== MAIN PAGE ==
-- gear colours tuned for the dark background : P red, R orange, N light grey, D green
local GEAR_C = nil
local function gearColor(g)
  if not GEAR_C then
    GEAR_C = { [0] = lcd.RGB(236, 86, 86),      -- P
                     lcd.RGB(255, 150, 54),     -- R
                     lcd.RGB(214, 220, 230),    -- N
                     lcd.RGB(76, 206, 120) }    -- D
  end
  return GEAR_C[g] or C.text
end

local emsSources, sysEmergency           -- defined with the alarm border
-- vehicle scene from Drive_State / Steer_State / owner (control-flow design 261201)
--  returns title, hint, colour
local function errActive(d) return d.errCode ~= 0 and d.errCode ~= 8191 and d.errLv <= 4 end
local function driveScene(d)
  local st, title, hint, c = d.drvSt, lookup(TXT_DRVST, d.drvSt), "", C.text
  if st == 0 then title, hint, c = "Initializing", "Motors starting up", C.muted
  elseif st == 1 then
    title, c = "Locked", C.cyan
    if d.brk > 0.5 then hint = "Release brake, then throttle"
    elseif d.gear == 2 then hint = "Release brake for neutral"
    elseif d.gear == 1 or d.gear == 3 then hint = "Throttle to go"
    else hint = "Select D or R" end
  elseif st == 2 then title, hint, c = "Releasing lock", "Waiting for all 4 wheels", C.cyan
  elseif st == 3 then
    title, c = "Driving", C.green
    hint = (d.drvMode == 0) and "Speed control" or ((d.drvMode == 1) and "Torque control" or "")
    if errActive(d) and d.errLv >= 1 and d.errLv <= 3 then hint = "Speed limited" end
  elseif st == 4 then title, hint, c = "Braking", "Stops, then locks", C.red
  elseif st == 5 then
    title, c = "Rollback stop", C.amber
    hint = (d.gear == 1) and "Slid forward, stopped" or "Slid backward, stopped"
  elseif st == 6 then title, hint, c = "Neutral", "Free rolling", C.yellow
  elseif st == 7 then title, hint, c = "Emergency", "All motors stopping", C.red
  elseif st == 8 then
    if d.strMode == 5 and d.strSt == 0 then title, hint, c = "Parked", "Safe to power off", C.text
    else title, hint, c = "Parking", "Aligning X stance", C.text end
  elseif st == 9 then
    title, c = "Torque lack", C.amber
    hint = (d.drvMode == 1) and "More throttle than last time" or "Release throttle, then retry"
  end
  -- overrides
  if st ~= 7 and st ~= 8 and d.strSt == 1 then hint = "Held while wheels align" end
  if st ~= 7 and d.ctrl == 0 then title, hint, c = "No owner", "Vehicle held", C.amber
  elseif d.ctrl == 2 and (st == 1 or st == 2 or st == 3 or st == 4 or st == 6) then hint = "CMD control" end
  return title, hint, c
end

local GR = { {}, {}, {} }                 -- reused ring table (no garbage per frame)
local GL = { {} }
-- speed gauge + throttle / brake rings + gear selector
local function drawDriveCard(wgt, d)
  local x0, y0, w, h = X(16), Y(60), SZ[256], SZ[404]
  rrect(x0, y0, w, h, SZ[18], C.card)

  local cx, cy = x0 + floor(w / 2), y0 + SZ[140]
  local R = SZ[104]
  local A0, SW = 225, 270                 -- start angle, sweep
  -- outer : throttle (green)
  -- outer : throttle (green) / main : speed / inner : brake (red)
  local v = okSpeed(d.speed) and d.speed or 0
  local frac = min(1, abs(v) / SPEED_MAX)
  GR[1][1], GR[1][2], GR[1][3], GR[1][4] = R + SZ[8], R + SZ[14], (d.thr > 0.5) and min(d.thr, 100) / 100 or 0, C.green
  GR[2][1], GR[2][2], GR[2][3], GR[2][4] = R - SZ[14], R, (frac > 0.005) and frac or 0, (v < 0) and C.amber or C.cyan
  GR[3][1], GR[3][2], GR[3][3], GR[3][4] = R - SZ[24], R - SZ[19], (d.brk > 0.5) and min(d.brk, 100) / 100 or 0, C.red
  gauge(cx, cy, GR, C.track, C.card)

  local kmh = U.kmh == 1
  hit(cx - R - SZ[14], cy - R - SZ[14], 2 * R + SZ[28], 2 * R + SZ[28], function()
    U.kmh = 1 - U.kmh; saveSettings()
    toast("Speed unit : " .. ((U.kmh == 1) and "km/h" or "m/s"))
  end)
  ctext(cx, cy - SZ[6], spdVal(d.speed, kmh), F.l, C.text)
  ctext(cx, cy + SZ[26], kmh and "km/h" or "m/s", F.s, C.muted)
  ctext(cx, cy + SZ[48], spdVal(d.speed, not kmh) .. (kmh and " m/s" or " km/h"), F.s, C.muted)
  if Z.big and errActive(d) and d.errLv >= 1 and d.errLv <= 3 then   -- small screen : pill only
    ctext(cx, cy + SZ[76], "SPEED LIMITED", F.s, C.amber)
  end
  -- legend
  local ly = cy + R + SZ[2]
  local lt, lb = Z.big and "THR " or "", Z.big and "BRK " or ""
  disc(cx - SZ[64], ly, SZ[4], C.green); text(cx - SZ[56], ly - floor(fh(F.s) / 2), string.format("%s%d%%", lt, floor(d.thr + 0.5)), F.s, C.muted)
  disc(cx + SZ[12], ly, SZ[4], C.red);   text(cx + SZ[20], ly - floor(fh(F.s) / 2), string.format("%s%d%%", lb, floor(d.brk + 0.5)), F.s, C.muted)

  -- gear selector P R N D
  local gy = y0 + SZ[300]
  local gx0 = x0 + SZ[38]
  for g = 0, 3 do
    local gx = gx0 + g * SZ[60]
    if g == d.gear then
      disc(gx, gy, SZ[25], gearColor(g))
      ctext(gx, gy, TXT_GEAR[g], F.mb, C.ink)
    else
      disc(gx, gy, SZ[21], C.card2)
      ctext(gx, gy, TXT_GEAR[g], F.n, C.muted)
    end
  end

  hit(x0, gy - SZ[28], w, SZ[56], function() toast("Gear is changed by the switch only") end)

  -- drive state pill : state + what it means / what to do
  local title, hint, sc = driveScene(d)
  local py, ph = y0 + h - SZ[64], SZ[54]
  rrect(x0 + SZ[14], py, w - SZ[28], ph, SZ[18], C.card2)
  disc(x0 + SZ[34], py + SZ[17], SZ[6], sc)
  text(x0 + SZ[48], py + SZ[17] - floor(fh(F.n) / 2), title, F.n, sc)
  text(x0 + w - SZ[26], py + SZ[17] - floor(fh(F.s) / 2), (d.ctrl == 0 or d.ctrlMode == 1) and "--" or ((d.drvMode == 0) and "SPD" or ((d.drvMode == 1) and "TRQ" or "--")), F.s + RIGHT, C.muted)
  if hint ~= "" then
    local hc = C.muted
    if hint == "Safe to power off" then hc = C.green
    elseif hint == "Held while wheels align" or hint == "Speed limited" then hc = C.amber
    elseif hint == "CMD control" then hc = C.purple end
    text(x0 + SZ[30], py + SZ[34], hint, F.s, hc)
  end
end

-- top-down robot
local function drawRobot(wgt, d)
  -- top view of the straddle (gantry) robot : frame + 4 legs, wheels drawn
  -- outboard of the frame so they stay readable
  local x0, y0, w, h = X(284), Y(60), SZ[232], SZ[404]
  rrect(x0, y0, w, h, SZ[18], C.card)
  local cx, cy = x0 + floor(w / 2), y0 + floor(h / 2) + SZ[6]
  local fx, dy = SZ[48], SZ[110]                -- frame half width / leg half length
  local wxo = SZ[84]                            -- wheel centre (outboard)
  local bt = SZ[10]                             -- beam thickness

  -- zero turn : rotation arcs beside the frame
  --   shown steering sign (vehicle convention) : + left (CCW), - right (CW), same as the input bar
  if d.strMode == 4 then
    local r = SZ[100]
    local dir = (d.strIn > 3) and 1 or ((d.strIn < -3) and -1 or 0)
    local ac = (dir ~= 0) and C.cyan or C.track
    arc(cx, cy, r - SZ[2], r + SZ[2], 60, 120, ac)
    arc(cx, cy, r - SZ[2], r + SZ[2], 240, 300, ac)
    if dir ~= 0 then
      local function head(a, s)                    -- arrow head at angle a, moving by sign s
        local function P(rr, aa) local q = rad(aa) return floor(cx + rr * sin(q) + 0.5), floor(cy - rr * cos(q) + 0.5) end
        local tx, ty = P(r, a + s * 12)
        local ax, ay = P(r - SZ[8], a); local bx, by = P(r + SZ[8], a)
        tri(tx, ty, ax, ay, bx, by, ac)
      end
      if dir < 0 then head(120, 1); head(300, 1)       -- right turn (-) : clockwise
      else head(60, -1); head(240, -1) end               -- left turn (+) : counter-clockwise
    end
  end

  -- frame : side rails + cross beams with telescopic centre (width adjust)
  rect(cx - fx - floor(bt / 2), cy - dy, bt, 2 * dy, C.alu)
  rect(cx + fx - floor(bt / 2), cy - dy, bt, 2 * dy, C.alu)
  for _, by in ipairs({ cy - dy, cy + dy }) do
    rect(cx - fx, by - floor(bt / 2), 2 * fx, bt, C.alu)
    rrect(cx - SZ[24], by - floor(bt / 2) - SZ[2], SZ[48], bt + SZ[4], SZ[3], C.alu2)
  end
  -- front mark / driving direction (green ahead when moving forward, amber behind in reverse)
  local mv = (not stale and okSpeed(d.speed)) and d.speed or 0
  if mv > 0.05 then
    tri(cx, cy - dy - SZ[36], cx - SZ[12], cy - dy - SZ[20], cx + SZ[12], cy - dy - SZ[20], C.green)
  else
    tri(cx, cy - dy - SZ[28], cx - SZ[8], cy - dy - SZ[18], cx + SZ[8], cy - dy - SZ[18], C.lime)
  end
  if mv < -0.05 then
    tri(cx, cy + dy + SZ[36], cx - SZ[12], cy + dy + SZ[20], cx + SZ[12], cy + dy + SZ[20], C.amber)
  end
  -- vehicle (HV) battery : the battery box itself shows the charge
  local bw, bh = SZ[64], SZ[34]
  local bx, by = cx - floor(bw / 2) - SZ[2], cy + dy - floor(bt / 2) - bh - SZ[8]
  local hvOk = d.hvV >= 1                                   -- 0 V = no battery data yet
  local soc = max(0, min(100, d.soc))
  local bcol = (not hvOk) and C.grey or ((soc < SOC_ALARM) and C.red or ((soc < SOC_WARN) and C.amber or C.green))
  rrect(bx + bw, by + SZ[11], SZ[4], bh - SZ[22], SZ[1], C.batt)            -- terminal
  rrect(bx, by, bw, bh, SZ[6], C.batt)                                       -- shell
  rrect(bx + SZ[2], by + SZ[2], bw - SZ[4], bh - SZ[4], SZ[5], C.bg)
  if hvOk then
    local fw = floor((bw - SZ[8]) * soc / 100)
    if fw > 0 then rrect(bx + SZ[4], by + SZ[4], fw, bh - SZ[8], SZ[3], bcol) end
  end
  -- percentage : large, white with a dark shadow so it reads on any fill colour
  local label = hvOk and string.format("%d%%", floor(soc + 0.5)) or "--"
  local tx, ty = bx + floor(bw / 2), by + floor(bh / 2)
  ctext(tx + 1, ty + 1, label, F.n, C.ink)
  ctext(tx, ty, label, F.n, hvOk and C.text or C.muted)
  hit(bx, by, bw + SZ[4], bh, function()
    toast(hvOk and string.format("Vehicle battery %d%%  %.1f V  %.1f A", floor(soc + 0.5), d.hvV, d.hvA) or "Vehicle battery : no data")
  end)

  -- brake : rear brake lights (always drawn, lit while braking)
  local braking = (not stale) and (d.brk > 0.5 or d.drvSt == 4)
  for _, sx in ipairs(K.SIDES) do
    local lx0 = cx + sx * (fx - SZ[6]) - ((sx < 0) and 0 or SZ[24])
    rrect(lx0, cy + dy + SZ[8], SZ[24], SZ[9], SZ[4], braking and C.red or C.dred)
  end

  -- rollback : arrow in the tunnel showing the slip direction
  if d.drvSt == 5 and not stale and blink() then
    local s = (d.gear == 1) and -1 or 1                      -- D : slid backward (down)
    rect(cx - SZ[4], cy - SZ[30], SZ[8], SZ[60], C.amber)
    tri(cx, cy + s * SZ[48], cx - SZ[16], cy + s * SZ[26], cx + SZ[16], cy + s * SZ[26], C.amber)
  end
  local locked = (d.drvSt == 1 or d.drvSt == 8 or d.drvSt == 9)
  -- error level 2 / 3 : only one axle steers (fail-safe)
  local only = nil
  if errActive(d) and d.errLv == 2 then only = 0 elseif errActive(d) and d.errLv == 3 then only = 1 end
  -- tread scroll while moving (40 px per metre)
  local tread = 0
  if abs(mv) > 0.05 then tread = floor((getTime() / 100) * mv * SZ[40]) % SZ[12] end

  local sign = U.sign
  local pos = K.WPOS
  for i = 1, 4 do
    local lx, ly = cx + pos[i][1] * fx, cy + pos[i][2] * dy   -- leg on the frame
    local wx, wy = cx + pos[i][1] * wxo, ly                  -- wheel (outboard)
    local deg = d.ang[i]
    local valid = okDeg(deg)
    local tq = okAmp(d.trq[i]) and min(1, abs(d.trq[i]) / TORQUE_MAX) or 0

    -- leg bracket : frame corner -> wheel
    local ax0 = min(lx, wx)
    rect(ax0, ly - SZ[4], abs(wx - lx), SZ[8], C.lime)
    disc(lx, ly, SZ[9], C.alu); disc(lx, ly, SZ[4], C.red)

    -- wheel : torque glow, dark gap ring, bright tyre
    if tq > 0.05 and not stale then disc(wx, wy, S_(16 + 12 * tq), C.glow) end
    local ang = valid and deg * sign or 0
    local axle = (i <= 2) and 0 or 1
    local fixed = (only ~= nil and axle ~= only)                  -- this axle does not steer now
    local bad = (not stale) and (not valid or not okSpeed(d.spd[i]))   -- wheel data missing / invalid
    if braking and not bad then
      capsule(wx, wy, SZ[28], SZ[62], ang, C.red)                    -- brake : red rim on every wheel
    end
    local glow = (tq > 0.05 and not stale)
    if glow or braking or bad then                                  -- dark gap ring only matters over glow / rim
      capsule(wx, wy, SZ[24], SZ[58], ang, bad and C.red or C.card)
    end
    local P = capsule(wx, wy, SZ[20], SZ[54], ang, (bad or fixed) and C.grey or C.wheelc)
    local tc = C.aluDk                                              -- background family : never greyed
    local acx, acy = kvx * SZ[6], kvy * SZ[6]                       -- across the tyre
    for k = 0, 2 do                                                 -- tread lines (scroll when moving)
      local o = -SZ[18] + ((k * SZ[12] - tread) % SZ[36])
      local mx, my = wx + kux * o + 0.5, wy + kuy * o + 0.5
      DL(floor(mx - acx), floor(my - acy), floor(mx + acx), floor(my + acy), SOLID, tc)
    end
    disc(floor(wx + kux * SZ[21] + 0.5), floor(wy + kuy * SZ[21] + 0.5), SZ[3], C.cyan)   -- wheel front
    if bad then
      ctext(wx, wy, "!", F.n, C.red)
    elseif locked then                                              -- padlock on the hub
      disc(wx, wy - SZ[3], SZ[5], C.batt); disc(wx, wy - SZ[3], SZ[2], (bad or fixed) and C.grey or C.wheelc)  -- shackle
      rrect(wx - SZ[6], wy - SZ[3], SZ[12], SZ[10], SZ[2], C.batt)
      disc(wx, wy + SZ[2], SZ[1], C.wheelc)
    else
      disc(wx, wy, SZ[4], C.aluDk)                                  -- hub
    end

    -- angle bubble
    local bxp = (pos[i][1] < 0) and (x0 + SZ[8]) or (x0 + w - SZ[8] - SZ[62])
    -- wheel bubble : name + angle / speed / torque current, all at once
    local byp = (pos[i][2] < 0) and (y0 + SZ[8]) or (y0 + h - SZ[64])
    rrect(bxp, byp, SZ[62], SZ[56], SZ[10], C.card2)
    text(bxp + SZ[31], byp + SZ[3], TXT_WHEEL[i] .. " " .. fDeg(deg), F.s + CENTER, C.cyan)
    text(bxp + SZ[31], byp + SZ[20], spdVal(d.spd[i], U.kmh == 1) .. ((U.kmh == 1) and " km/h" or " m/s"), F.s + CENTER, C.text)
    text(bxp + SZ[31], byp + SZ[37], okAmp(d.trq[i]) and string.format("%.1f A", d.trq[i]) or "--", F.s + CENTER, C.amber)
  end

  if stale then return end
  local function badge(by, t1, t2, fill, fg)
    local bw, bh = SZ[150], t2 and SZ[46] or SZ[28]
    rrect(cx - floor(bw / 2), by - floor(bh / 2), bw, bh, SZ[10], fill)
    if t2 then
      ctext(cx, by - SZ[9], t1, F.s, fg); ctext(cx, by + SZ[11], t2, F.s, fg)
    else
      ctext(cx, by, t1, F.s, fg)
    end
  end
  local src = emsSources(d)
  if #src > 0 then
    badge(cy, "EMERGENCY STOP", table.concat(src, " / "), blink() and C.red or C.dred, C.white)
  elseif sysEmergency(d) then
    badge(cy, "SYSTEM EMERGENCY", string.format("E%04d", d.errCode), blink() and C.red or C.dred, C.white)
  end
  -- speed limit sign (warning 1~3)
  if errActive(d) and d.errLv >= 1 and d.errLv <= 3 then
    local sy = cy - SZ[62]
    disc(cx, sy, SZ[24], C.red); disc(cx, sy, SZ[19], C.white)
    ctext(cx, sy, "LIMIT", F.s, C.ink)
  end
  if only ~= nil then
    local t1 = (only == 0) and "FRONT STEER ONLY" or "REAR STEER ONLY"
    if not Z.big then t1 = (only == 0) and "FRONT ONLY" or "REAR ONLY" end
    badge(cy + SZ[62], t1, nil, C.amber, C.ink)
  end
end

-- steering : mode tiles + state
local function drawSteerCard(wgt, d)
  local x0, y0, w, h = X(528), Y(60), SZ[256], SZ[404]
  rrect(x0, y0, w, h, SZ[18], C.card)
  text(x0 + SZ[18], y0 + SZ[12], "STEERING", F.s, C.muted)
  hit(x0, y0, w, h, function() toast("Steering mode is changed by the switch only") end)
  -- error level 2 / 3 : fail-safe limits steering to one axle
  local only = nil
  if errActive(d) and d.errLv == 2 then only = 0 elseif errActive(d) and d.errLv == 3 then only = 1 end
  if only then text(x0 + w - SZ[18], y0 + SZ[12], (only == 0) and "FRONT ONLY" or "REAR ONLY", F.s + RIGHT, C.amber) end

  local tw, th, gap = SZ[70], SZ[76], SZ[9]
  local gx, gy = x0 + SZ[18], y0 + SZ[38]
  local s2, s7, s8, s9, s10, s11, s12, s13, s16, s17, s22, s30 =
    SZ[2], SZ[7], SZ[8], SZ[9], SZ[10], SZ[11], SZ[12], SZ[13], SZ[16], SZ[17], SZ[22], SZ[30]
  for m = 0, 5 do
    local cxi, ryi = m % 3, floor(m / 3)
    local tx, ty = gx + cxi * (tw + gap), gy + ryi * (th + gap)
    local sel = (m == d.strMode)
    if sel then rbox(tx, ty, tw, th, s12, C.card2, C.cyan) else rrect(tx, ty, tw, th, s12, C.bg) end
    local icx, icy = tx + floor(tw / 2), ty + s30
    local pat = ICON_ANG[m]
    local off = (only ~= nil and m ~= only)          -- not usable at this error level
    local ic = off and C.track or (sel and C.text or C.grey)
    local fc = (sel and not off) and C.lime or C.track
    rect(icx - s8, icy - s12, s16, s2, fc); rect(icx - s8, icy + s10, s16, s2, fc)
    rect(icx - s9, icy - s11, s2, s22, fc); rect(icx + s7, icy - s11, s2, s22, fc)
    iconWheel(icx - s17, icy - s11, pat[1], ic); iconWheel(icx + s17, icy - s11, pat[2], ic)
    iconWheel(icx - s17, icy + s11, pat[3], ic); iconWheel(icx + s17, icy + s11, pat[4], ic)
    ctext(icx, ty + th - s13, TXT_STRM[m], F.s, off and C.track or (sel and C.cyan or C.muted))
  end

  -- state pill
  local py = gy + 2 * (th + gap) + SZ[4]
  local moving = (d.strSt == 1 or d.strSt == 2)
  local sc = (d.strSt == 0) and C.green or (moving and C.amber or C.red)
  local stTxt = (d.strSt == 0) and "Aligned" or ((d.strSt == 1) and "Aligning..." or ((d.strSt == 2) and "Stop to change mode" or "Steer error"))
  rrect(x0 + SZ[18], py, w - SZ[36], SZ[40], SZ[20], C.card2)
  if not moving or blink() then disc(x0 + SZ[40], py + SZ[20], SZ[6], sc) end
  text(x0 + SZ[56], py + SZ[20] - floor(fh(F.n) / 2), stTxt, F.n, sc)
  if d.strVelEn == 1 then text(x0 + w - SZ[30], py + SZ[20] - floor(fh(F.s) / 2), "FAST", F.s + RIGHT, C.amber) end

  -- steering : white = what the remote sends (RC, live stick)
  --            cyan  = angle the VCU is running now : Steer_Deg / Steer_Max_Deg (VCU sends the maximum)
  --   vehicle convention : + = left (bar grows left), right turn = -
  --   zero turn / self parking : Steer_Deg is the |wheel| average -> alignment progress, bar from the left
  local by = py + SZ[50]
  local bw = w - SZ[36]
  local bx = x0 + SZ[18]
  local mid = bx + floor(bw / 2)
  local rc = -srcVal("ail") / 10.24                         -- stick right = + on the radio -> - shown
  if rc > 100 then rc = 100 elseif rc < -100 then rc = -100 end
  local fixed = (d.strMode == 4 or d.strMode == 5)
  local mx = d.strMax
  local ang = nil
  if mx and mx > 0.5 and mx < 180 and okDeg(d.strDeg) then
    ang = d.strDeg * 100 / mx
    if fixed then ang = abs(ang) end
    if ang > 100 then ang = 100 elseif ang < -100 then ang = -100 end
  end
  -- RC : thin white bar above
  rrect(bx, by, bw, SZ[4], SZ[2], C.track, true)
  local rl = floor(bw / 2 * abs(rc) / 100)
  if rl > 0 then if rc > 0 then rect(mid - rl, by, rl, SZ[4], C.text, true) else rect(mid, by, rl, SZ[4], C.text, true) end end
  -- angle : thick cyan bar below
  local ay = by + SZ[8]
  rrect(bx, ay, bw, SZ[10], SZ[5], C.track)
  if ang then
    if fixed then
      local len = floor(bw * ang / 100)
      if len > 0 then rrect(bx, ay, len, SZ[10], SZ[5], C.cyan) end
    else
      local len = floor(bw / 2 * abs(ang) / 100)
      if len > 0 then
        if ang > 0 then rrect(mid - len, ay, len, SZ[10], SZ[5], C.cyan) else rrect(mid, ay, len, SZ[10], SZ[5], C.cyan) end
      end
    end
  end
  if not fixed then rect(mid - 1, by - SZ[3], SZ[2], SZ[24], C.text) end
  -- row 1 : RC % (left, white) | angle % (right, cyan)
  local ty = ay + SZ[14]
  local rci = (rc >= 0) and floor(rc + 0.5) or -floor(-rc + 0.5)
  text(bx, ty, (rci == 0) and "RC 0%" or string.format("RC %+d%%", rci), F.s, C.text, true)
  local ai = ang and ((ang >= 0) and floor(ang + 0.5) or -floor(-ang + 0.5)) or nil
  text(bx + bw, ty, (fixed and "ALIGN " or "ANGLE ") .. (ai and (fixed and string.format("%d%%", ai) or ((ai == 0) and "0%" or string.format("%+d%%", ai))) or "--"),
       F.s + RIGHT, C.cyan)
  -- row 2 : representative angle now / mode maximum
  local ty2 = ty + SZ[18]
  local mxOk = mx and mx > 0.5 and mx < 180
  text(bx, ty2, "Angle now / max", F.s, C.muted)
  local nowTxt = fixed and fDeg(okDeg(d.strDeg) and abs(d.strDeg) or nil) or fDeg(d.strDeg)
  text(bx + bw, ty2, nowTxt .. " / " .. (mxOk and string.format("%.1f", mx) or "--") .. " deg", F.s + RIGHT, C.text)
end

-- error toast (inside status strip area, right of tags)
local function errColor(lv)
  if lv == 4 then return C.red elseif lv >= 2 then return C.amber elseif lv == 1 then return C.yellow or C.amber end
  return C.cyan
end

-- EMS / error level 4 : blinking red border only. The status strip (owner, link,
-- battery) stays visible; what happened is shown on the vehicle picture.
function emsSources(d)
  local src = K.EMS_SRC
  src[1], src[2], src[3] = nil, nil, nil
  if d.emsVeh == 1 then src[#src + 1] = "VEHICLE" end
  if d.emsRem == 1 then src[#src + 1] = "REMOTE" end
  if d.emsCmd == 1 then src[#src + 1] = "CMD" end
  return src
end
function sysEmergency(d) return errActive(d) and d.errLv == 4 end

local function drawAlarmBorder(d)
  if stale then return end
  if #emsSources(d) == 0 and not sysEmergency(d) then return end
  local rc = blink() and C.red or C.dred
  local t = SZ[6]
  rect(Z.x, Z.y, Z.w, t, rc, true); rect(Z.x, Z.y + Z.h - t, Z.w, t, rc, true)
  rect(Z.x, Z.y, t, Z.h, rc, true); rect(Z.x + Z.w - t, Z.y, t, Z.h, rc, true)
end

local function drawNoSignal()
  local w, h = SZ[340], SZ[170]
  local x, y = Z.x + floor((Z.w - w) / 2), Z.y + floor((Z.h - h) / 2)
  rbox(x, y, w, h, SZ[24], C.bg, C.red, true)
  local cx = x + floor(w / 2)
  for i = 1, 4 do
    local bh = S_(8 + i * 8)
    rect(cx - SZ[30] + (i - 1) * SZ[16], y + SZ[60] - bh, SZ[10], bh, (i == 1) and C.red or C.track, true)
  end
  ctext(cx, y + SZ[88], "NO SIGNAL", F.l, C.red, true)
  local s = (S.rxCount == 0) and "Waiting for vehicle telemetry" or string.format("Last data %.1f s ago", (getTime() - S.lastRx) / 100)
  ctext(cx, y + SZ[132], s, F.s, C.muted, true)
end

local function glyphCar(ix, iy, k, c, bg, keep)
  -- generic car seen from above, nose up : four wheels, body, windscreen, rear window
  for _, wy in ipairs({ iy - 3 * k, iy + 3 * k }) do
    for _, sx in ipairs(K.SIDES) do
      rrect(ix + sx * 3 * k - k, wy - floor(1.5 * k), 2 * k, 3 * k, floor(k / 2), c, keep)
    end
  end
  rrect(ix - 3 * k + 1, iy - 5 * k, 6 * k - 2, 10 * k, 2 * k, bg, keep)           -- gap around the body
  rrect(ix - 3 * k + 2, iy - 5 * k + 1, 6 * k - 4, 10 * k - 2, 2 * k - 1, c, keep) -- body
  rrect(ix - 2 * k + 1, iy - 2 * k - floor(1.5 * k), 4 * k - 2, floor(1.5 * k), floor(k / 2), bg, keep) -- windscreen
  rect(ix - 2 * k + 2, iy + 3 * k, 4 * k - 4, k, bg, keep)                              -- rear window
end
local function glyphRemote(ix, iy, k, c, bg, keep)
  rrect(ix - 4 * k, iy - 2 * k, 8 * k, 5 * k, k, c, keep)
  rect(ix - k, iy - 4 * k, 2 * k, k + 1, c, keep)
  rect(ix, iy - 4 * k, 1, 2 * k, c, keep)
  disc(ix - 2 * k, iy + 0, k, bg, keep); disc(ix + 2 * k, iy + 0, k, bg, keep)
end
-- view switch groups : vehicle side = MAIN / DETAIL, remote side = GUIDE,
-- DIAG (link to the vehicle) and SETTINGS = information pages, neither side lit
local function viewGroup(p)
  if p == PG_GUIDE then return 2 elseif p == PG_MAIN or p == PG_DETAIL then return 1 end
  return 0
end

-- touch-down navigation zones (view switch, dot bar) : { x, y, w, h, page (-1 = next) }
local NAVZ = { {}, {}, {} }
local function navZone(i, x, y, w, h, pg) local z = NAVZ[i]; z[1], z[2], z[3], z[4], z[5] = x, y, w, h, pg end
local function navHit(tx, ty)
  for i = 1, #NAVZ do
    local z = NAVZ[i]
    if z[5] and tx >= z[1] and tx < z[1] + z[3] and ty >= z[2] and ty < z[2] + z[4] then return z end
  end
end
local function drawPageDots()
  do
    -- status bar segment : [ vehicle | remote ]   lit side = group of the current page
    local cy, k = Y(26), max(2, SZ[2])
    local w, h = SZ[84], SZ[30]
    local x0 = Z.x + Z.w - SZ[156] - SZ[24] - w
    local y0 = cy - floor(h / 2)
    local hw = floor(w / 2)
    local grp = viewGroup(S.page)
    -- outer frame always visible, the active half gets a cyan outline + tinted fill,
    -- the inactive half stays flat (no outline)
    local r = floor(h / 2)
    rbox(x0, y0, w, h, r, C.card, C.track, true)
    local ON_FILL = C.onfill
    if grp == 1 then rbox(x0 + 2, y0 + 2, hw - 2, h - 4, r - 2, ON_FILL, C.cyan, true)
    elseif grp == 2 then rbox(x0 + hw, y0 + 2, hw - 2, h - 4, r - 2, ON_FILL, C.cyan, true)
    else rect(x0 + hw, y0 + SZ[7], 1, h - SZ[14], C.track, true) end         -- no side active : divider only
    glyphCar(x0 + floor(w / 4), cy, k, (grp == 1) and C.cyan or C.muted, (grp == 1) and C.onfill or C.card, true)
    glyphRemote(x0 + floor(3 * w / 4), cy, k, (grp == 2) and C.cyan or C.muted, (grp == 2) and C.onfill or C.card, true)
    -- left half : vehicle main page, right half : remote guide
    -- navigation reacts on touch-DOWN (no wait for the tap) and has a wide finger area :
    -- left half + 30 px to the left, right half + 20 px to the right, full status bar height
    navZone(1, x0 - SZ[30], Z.y, hw + SZ[30], SZ[60], PG_MAIN)
    navZone(2, x0 + hw, Z.y, hw + SZ[20], SZ[60], PG_GUIDE)
  end
  if not S.full then
    -- EdgeTX gives no touch outside full screen : say so where the page dots are
    local w, h = SZ[330], SZ[18]
    local x, y = Z.x + floor((Z.w - w) / 2), Y(462)
    rrect(x, y, w, h, SZ[9], C.amber, true)
    ctext(x + floor(w / 2), y + floor(h / 2), "TOUCH OFF  -  hold the screen > Full screen", F.s, C.ink, true)
    return
  end
  local n = PAGES
  local x0 = Z.x + floor(Z.w / 2) - floor((n - 1) * SZ[16] / 2)
  for i = 1, n do
    local c = (i == S.page) and C.cyan or C.track
    disc(x0 + (i - 1) * SZ[16], Y(472), SZ[3], c, true)
  end
  -- touch the dot bar = next page (touch-down, taller area)
  navZone(3, Z.x + floor(Z.w / 2) - SZ[90], Y(452), SZ[180], Z.y + Z.h - Y(452), -1)
end

-- tap feedback + toast message
local function drawFeedback()
  local now = getTime()
  if FLASH and now < FLASH[5] then
    local x, y, w, h = FLASH[1], FLASH[2], FLASH[3], FLASH[4]
    rect(x, y, w, 2, LOGO_CYAN, true); rect(x, y + h - 2, w, 2, LOGO_CYAN, true)
    rect(x, y, 2, h, LOGO_CYAN, true); rect(x + w - 2, y, 2, h, LOGO_CYAN, true)
  end
  if TOAST.txt and now < TOAST.t then
    local w, h = SZ[420], SZ[40]
    local x, y = Z.x + floor((Z.w - w) / 2), Y(410)
    rbox(x, y, w, h, SZ[20], C.ink, C.muted, true)
    ctext(x + floor(w / 2), y + floor(h / 2), TOAST.txt, F.n, C.text, true)
  end
end

-- ============================================================ STATUS BAR ==
--  phone style : left = status message + colour dot + who drives
--                right = radio link bars + remote (handset) battery
local RADIO_VMIN, RADIO_VMAX = 6.6, 8.4      -- TX16S MK3 2S supply range

local function statusMessage(d, noData)
  if noData then return "No signal", C.red, true end
  local src = emsSources(d)
  if #src > 0 then
    local t = src[1] .. ((#src > 1) and (" / " .. src[2]) or "") .. ((#src > 2) and string.format(" +%d", #src - 2) or "")
    return "EMERGENCY STOP  " .. t, C.red, true
  end
  if S.fmtBad then return "Telemetry format mismatch", C.amber, false end
  local list = activeErrors()
  if errActive(d) then
    local more = (#list > 1) and string.format("  +%d", #list - 1) or ""
    return string.format("%s  E%04d%s", lookup(TXT_ERRLV, d.errLv), d.errCode, more), errColor(d.errLv), d.errLv == 4
  end
  if S.aliveVal and (getTime() - S.aliveT) * 10 > 1000 then return "VCU not responding", C.amber, true end
  if d.link ~= 1 then return "Vehicle reports link problem", C.amber, false end
  return "Normal", C.green, false
end

local function radioBars(d, noData)
  if noData then return 0 end
  local lq = getValue and getValue("RQly") or 0         -- ELRS uplink quality (%)
  if wgtDemo then lq = 96 end
  if (lq or 0) <= 0 then                               -- no sensor : use our own frame loss
    local loss = (S.seqTotal > 0) and (S.seqLost * 100 / S.seqTotal) or 0
    lq = 100 - loss
  end
  if d.link ~= 1 then return 1 end
  if lq >= 80 then return 4 elseif lq >= 60 then return 3 elseif lq >= 30 then return 2 end
  return 1
end

local function remoteVolt()
  if wgtDemo then return 7.9 end
  local v = getValue and getValue("tx-voltage") or 0
  if type(v) ~= "number" or v < 1 then return nil end
  return v
end

local function drawStatusBar(wgt, d, noData)
  local cy = Y(26)
  local was = stale; stale = false                 -- bar is always drawn in colour

  -- far left : control owner badge (fixed size, text only, always filled)
  --   start-up : -- (no data) -> NONE (grey) -> RC (green, same family as "Connected")
  local OW = K.OWNER_BADGE
  if not OW then
    OW = { nodata = { label = "--", fill = C.card2, fg = C.muted }, [1] = { label = "RC", fill = gearColor(3), fg = C.ink },
           [2] = { label = "CMD", fill = C.purple, fg = C.ink }, [0] = { label = "NONE", fill = C.grey, fg = C.text },
           err = { label = "ERR", fill = C.red, fg = C.ink } }
    K.OWNER_BADGE = OW
  end
  local ow = noData and OW.nodata or (OW[d.ctrl] or OW.err)
  local bw, bh = SZ[80], SZ[32]
  local bx, by = X(14), cy - floor(bh / 2)
  rrect(bx, by, bw, bh, SZ[10], ow.fill)
  ctext(bx + floor(bw / 2), cy, ow.label, F.n, ow.fg)
  -- command controller is requesting control while RC drives : purple dot on the badge
  if not noData and d.cmdReq == 1 and d.ctrl ~= 2 and blink(100) then
    disc(bx + bw - SZ[4], by + SZ[4], SZ[6], C.purple)
  end
  hit(bx, by, bw, bh, function()
    local t = { [0] = "No owner : vehicle held", "RC : remote controller drives", "CMD : command controller drives" }
    local m = t[d.ctrl] or "Owner unknown"
    if d.cmdReq == 1 and d.ctrl ~= 2 then m = m .. " (CMD waiting)" end
    toast(m)
  end)

  -- next : status message + colour dot
  local msg, mc, urgent = statusMessage(d, noData)
  local mx = bx + bw + SZ[18]
  if not urgent or blink() then disc(mx, cy, SZ[6], mc) end
  text(mx + SZ[14], cy - floor(fh(F.n) / 2), msg, F.n, mc)

  -- tap the status = list of active errors
  hit(bx + bw + SZ[4], Z.y, X(526) - (bx + bw + SZ[4]), SZ[52], function()
    local l, t = activeErrors(), {}
    for i = 1, min(#l, 5) do t[#t + 1] = string.format("E%04d", l[i]) end
    toast((#l == 0) and "No active errors" or ("Active : " .. table.concat(t, ", ")))
  end)

  -- right : radio link bars
  local bars = radioBars(d, noData)
  local rx = Z.x + Z.w - SZ[156]
  for i = 1, 4 do
    local bh = S_(4 + i * 4)
    rect(rx + (i - 1) * SZ[7], cy + SZ[8] - bh, SZ[5], bh, (i <= bars) and ((bars <= 1) and C.red or C.text) or C.track)
  end

  -- right : remote (handset) battery
  local v = remoteVolt()
  local pct = v and max(0, min(100, (v - RADIO_VMIN) * 100 / (RADIO_VMAX - RADIO_VMIN))) or nil
  local bc = (not pct) and C.grey or ((pct < 15) and C.red or ((pct < 30) and C.amber or C.text))
  local bx, bw, bh = Z.x + Z.w - SZ[116], SZ[40], SZ[20]
  local by = cy - floor(bh / 2)
  rrect(bx, by, bw, bh, SZ[5], bc)
  rrect(bx + 2, by + 2, bw - 4, bh - 4, SZ[4], C.bg)
  rect(bx + bw, by + SZ[6], SZ[3], bh - SZ[12], bc)
  if pct then
    local fw = floor((bw - 8) * pct / 100)
    if fw > 0 then rrect(bx + 4, by + 4, fw, bh - 8, SZ[2], bc) end
  end
  text(Z.x + Z.w - SZ[20], cy - floor(fh(F.s) / 2), pct and string.format("%d%%", floor(pct + 0.5)) or "--", F.s + RIGHT, bc)
  hit(rx, Z.y, Z.x + Z.w - rx, SZ[52], function()
    toast(v and string.format("Remote battery %.2f V", v) or "Remote battery : no sensor")
  end)
  stale = was
end

local EMPTY = nil
-- Display smoothing : telemetry comes in steps (5 Hz or slower), the main page eases each
-- moving value toward the last received one (time constant 120 ms) so bars, rings and wheels
-- glide instead of jumping. Invalid targets ("--") are taken at once. Detail page stays raw.
local SM = { src = nil, v = {}, cur = {}, arr = {}, t = 0, TAU = 12,       -- TAU : ticks (10 ms)
             KEYS = { "speed", "thr", "brk", "strIn", "strDeg" }, ARRS = { "ang", "spd", "trq" } }
SM.ok = function(key, x)
  if key == "speed" or key == "spd" then return okSpeed(x) end
  if key == "strDeg" or key == "ang" then return okDeg(x) end
  if key == "trq" then return okAmp(x) end
  return okPct(x)
end
local function smoothView(d)
  if not d then return EMPTY end
  local v = SM.v
  if SM.src ~= d then                                  -- new frame : take every plain field
    for key, x in pairs(d) do if type(x) ~= "table" then v[key] = x end end
    SM.src = d
  end
  local now = getTime()
  local dt = now - SM.t; SM.t = now
  local k = (dt <= 0) and 0 or ((dt > 50) and 1 or (1 - math.exp(-dt / SM.TAU)))   -- same tick : hold, long gap : jump
  local cur = SM.cur
  for i = 1, #SM.KEYS do
    local key = SM.KEYS[i]
    local tgt, c = d[key], cur[key]
    if c == nil or not SM.ok(key, tgt) or not SM.ok(key, c) then c = tgt
    else c = c + (tgt - c) * k; if abs(tgt - c) < 0.01 then c = tgt end end
    cur[key] = c; v[key] = c
  end
  for j = 1, #SM.ARRS do
    local key = SM.ARRS[j]
    local src, a = d[key], SM.arr[key]
    if not a then a = {}; SM.arr[key] = a end
    for i = 1, 4 do
      local tgt, c = src[i], a[i]
      if c == nil or not SM.ok(key, tgt) or not SM.ok(key, c) then c = tgt
      else c = c + (tgt - c) * k; if abs(tgt - c) < 0.01 then c = tgt end end
      a[i] = c
    end
    v[key] = a
  end
  return v
end

local function pageMain(wgt)
  local d = smoothView(S.d)
  drawStatusBar(wgt, d, stale)
  drawDriveCard(wgt, d)
  drawRobot(wgt, d)
  drawSteerCard(wgt, d)
  drawAlarmBorder(d)
end

-- ============================================================ DETAIL PAGE ==
-- card + rows drawn as they come (no row tables built every frame)
local CRD = { x = 0, y = 0, w = 0, i = 0 }
K.CMDREQ = { [0] = "none", "waiting" }
K.STRST = { [0] = "aligned", "moving", "mode wait" }
local function card(x, y, w, h, title)
  rrect(x, y, w, h, SZ[16], C.card)
  text(x + SZ[16], y + SZ[10], title, F.s, C.cyan)
  CRD.x, CRD.y, CRD.w, CRD.i = x, y, w, 0
end
local function crow(label, value, c)
  local yy = CRD.y + SZ[32] + CRD.i * (Z.big and SZ[23] or SZ[14])
  CRD.i = CRD.i + 1
  text(CRD.x + SZ[16], yy, label, F.s, C.muted)
  text(CRD.x + CRD.w - SZ[16], yy, value, F.s + RIGHT, c or C.text)
end

local function pageDetail(wgt)
  local d = S.d or EMPTY
  local function ems(v) return (v == 1) and "STOP" or ((v == 0) and "ok" or "n/a"), (v == 1) and C.red or C.muted end
  local e1, c1 = ems(d.emsVeh); local e2, c2 = ems(d.emsRem); local e3, c3 = ems(d.emsCmd)
  card(X(16), Y(14), SZ[248], SZ[224], "SYSTEM")
  crow("Owner", lookup(TXT_CTRL, d.ctrl))
  crow("Link", (d.link == 1) and "OK" or "Lost")
  crow("Cmd request", K.CMDREQ[d.cmdReq] or "n/a")
  crow("Control", lookup(TXT_CMODE, d.ctrlMode))
  crow("EMS vehicle", e1, c1)
  crow("EMS remote", e2, c2)
  crow("EMS cmd", e3, c3)
  crow("Alive", d.alive and tostring(d.alive) or "--")
  card(X(276), Y(14), SZ[248], SZ[224], "DRIVE")
  crow("State", lookup(TXT_DRVST, d.drvSt))
  crow("Mode", (d.ctrl == 0) and "--" or lookup(TXT_DMODE, d.drvMode))
  crow("Gear", TXT_GEAR[d.gear] or "?")
  crow("Speed", spdVal(d.speed, false) .. " m/s")
  crow("Throttle", string.format("%.1f %%", d.thr))
  crow("Brake", string.format("%.1f %%", d.brk))
  crow("Error level", (d.errCode == 0) and "none" or lookup(TXT_ERRLV, d.errLv), (d.errCode ~= 0) and errColor(d.errLv) or nil)
  crow("Reaction", (d.errCode == 0) and "-" or (TXT_ERRACT[d.errLv] or "-"))
  card(X(536), Y(14), SZ[248], SZ[224], "STEER & POWER")
  crow("Mode", TXT_STRM[d.strMode] or "n/a")
  crow("State", K.STRST[d.strSt] or "n/a")
  crow("Rate limit", (d.strVelEn == 1) and "released" or "default")
  crow("Input", okPct(d.strIn) and string.format("%.1f %%", d.strIn) or "--")
  crow("Angle", fDeg(d.strDeg) .. " deg")
  crow("HV", string.format("%.1f%%  %.1fV", d.soc, d.hvV))
  crow("HV current", string.format("%.1f A", d.hvA))
  -- wheels
  local wy = Y(250)
  for i = 1, 4 do
    local wx = X(16 + (i - 1) * 194)
    rrect(wx, wy, SZ[184], SZ[196], SZ[16], C.card)
    text(wx + SZ[16], wy + SZ[10], TXT_WHEEL[i], F.mb, C.cyan)
    local P = capsule(wx + SZ[150], wy + SZ[40], SZ[14], SZ[36], okDeg(d.ang[i]) and d.ang[i] * U.sign or 0, C.tire)
    local rows = { { "Angle", fDeg(d.ang[i]) .. " deg" }, { "Speed", spdVal(d.spd[i], false) .. " m/s" },
                   { "Torque", okAmp(d.trq[i]) and string.format("%.2f A", d.trq[i]) or "--" } }
    for k, r in ipairs(rows) do
      local yy = wy + SZ[76] + (k - 1) * SZ[36]
      text(wx + SZ[16], yy, r[1], F.s, C.muted)
      text(wx + SZ[168], yy, r[2], F.n + RIGHT, C.text)
    end
  end
end

-- ============================================================== DIAG PAGE ==
local function pageDiag(wgt)
  local now = getTime()
  local loss = (S.seqTotal > 0) and (S.seqLost * 100 / S.seqTotal) or 0
  local hex = "-"
  if S.pl then
    local t = {}
    for i = 0, 7 do t[#t + 1] = string.format("%02X", S.pl[i] or 0) end
    hex = table.concat(t, " ")
  end
  local aliveAge = S.aliveVal and (now - S.aliveT) * 10 or 0
  card(X(16), Y(14), SZ[376], SZ[440], "LINK")
  crow("Source", (wgt.options.Demo == 1) and "DEMO data" or "CRSF 0x7F")
  crow("Frames", tostring(S.rxCount))
  crow("Last frame", S.rxCount > 0 and string.format("%d ms", (now - S.lastRx) * 10) or "-")
  crow("SEQ lost", string.format("%d / %d", S.seqLost, S.seqTotal))
  crow("Loss rate", string.format("%.1f %%", loss), (loss > 20) and C.amber or C.text)
  crow("Alive", S.aliveVal and string.format("%d  (%d ms)", S.aliveVal, aliveAge) or "-", (aliveAge > 1000) and C.amber or C.text)
  crow("No-data limit", string.format("%d ms", wgt.options.NoDataMs or 1000))
  crow("Other frames", (S.otherCnt and S.otherCnt > 0) and string.format("%d  (last 0x%02X)", S.otherCnt, S.otherCmd or 0) or "0")
  crow("Active errors", (function()
        local l, t = activeErrors(), {}
        for i = 1, min(#l, 3) do t[#t + 1] = string.format("E%04d", l[i]) end
        if #l == 0 then return "none" end
        return table.concat(t, " ") .. ((#l > 3) and string.format(" +%d", #l - 3) or "")
      end)())
  card(X(408), Y(14), SZ[376], SZ[440], "FRAME")
  crow("Command", string.format("0x%02X", S.rawCmd or 0))
  crow("#data", tostring(S.rawLen))
  crow("FORMAT", S.pl and string.format("0x%02X", S.pl[0] or 0) or "-", S.fmtBad and C.red or C.text)
  crow("Payload ofs", tostring(wgt.options.PayOfs or 0))
  crow("Bytes 0..7", hex)
  crow("Screen", string.format("%d x %d", Z.w, Z.h))
  crow("Frame rate", string.format("%d fps", K.fps or 0), ((K.fps or 0) < 8) and C.amber or C.text)
  crow("Lua load", getUsage and string.format("%d %%", getUsage()) or "n/a")
  crow("Frames/s rx", string.format("%.1f", K.rxRate or 0))
  -- loss meter
  local cx, cy = X(208), Y(370)
  GL[1][1], GL[1][2], GL[1][3], GL[1][4] = SZ[46], SZ[56], (loss > 0.2) and min(loss, 100) / 100 or 0, (loss > 20) and C.amber or C.green
  gauge(cx, cy, GL, C.track, C.card, true)
  ctext(cx, cy, string.format("%d%%", floor(loss + 0.5)), F.m, C.text, true)
  ctext(cx, cy + SZ[40], "loss", F.s, C.muted, true)

  -- reset statistics (display counters only)
  local bx, by, bw, bh = X(560), Y(370), SZ[200], SZ[44]
  rbox(bx, by, bw, bh, SZ[10], C.card2, C.muted, true)
  ctext(bx + floor(bw / 2), by + floor(bh / 2), "RESET COUNTERS", F.s, C.text, true)
  hit(bx, by, bw, bh, function()
    S.rxCount, S.seqLost, S.seqTotal, S.lastSeq = 0, 0, 0, nil
    toast("Link statistics reset")
  end)
end

-- ========================================================= SETTINGS PAGE ==
--  segmented selector : tap a segment to choose
local function segment(x, y, w, h, labels, sel, pick)
  rrect(x, y, w, h, SZ[10], C.bg, true)
  local n = #labels
  local sw = floor(w / n)
  for i = 1, n do
    local sx = x + (i - 1) * sw
    if i == sel then rrect(sx + SZ[3], y + SZ[3], sw - SZ[6], h - SZ[6], SZ[8], LOGO_CYAN, true) end
    ctext(sx + floor(sw / 2), y + floor(h / 2), labels[i], F.n, (i == sel) and C.ink or C.muted, true)
    hit(sx, y, sw, h, function() pick(i) end)
  end
end

local function pageSettings(wgt)
  text(X(24), Y(18), "DISPLAY SETTINGS", F.mb, C.text, true)
  text(X(24), Y(52), "Screen only. These do not send any command to the vehicle.", F.s, C.muted, true)

  local rows = {
    { "Speed unit", { "m/s", "km/h" }, U.kmh + 1,
      function(i) U.kmh = i - 1 end },
    { "Wheel drawing", { "Normal", "Mirrored" }, (U.sign == 1) and 1 or 2,
      function(i) U.sign = (i == 1) and 1 or -1 end },
    { "Back to main", { "Off", "After 30 s" }, U.autoRet + 1,
      function(i) U.autoRet = i - 1 end },
  }
  local y0, rh = Y(88), SZ[80]
  for i, r in ipairs(rows) do
    local y = y0 + (i - 1) * rh
    rrect(X(16), y, Z.w - 2 * (X(16) - Z.x), rh - SZ[10], SZ[14], C.card, true)
    text(X(36), y + floor((rh - SZ[10]) / 2) - floor(fh(F.n) / 2), r[1], F.n, C.text, true)
    local fn = r[4]
    segment(X(420), y + SZ[12], SZ[344], rh - SZ[34], r[2], r[3], function(k)
      fn(k); saveSettings(); toast(r[1] .. " : " .. r[2][k])
    end)
  end
end


-- ========================================================== REMOTE GUIDE ==
--  remote key map (PAR_RMT_CRSF_PROC.c). Hold a function label = details, release = hide.
--  positions : (1) up = pushed away, (2) middle, (3) down = pulled toward you
local GUIDE = {
  -- left column : top view (SE, SF) / front view (SA, SB, left stick)
  { id = "SE", side = 0, y = 140,  name = "Control owner",  src = "se", kind = 3,
    pos = { "OFF : release control", "ON : speed control", "ON : torque control" }, short = { "OFF", "SPD", "TRQ" },
    note = "Throttle must be 0 when taking control" },
  { id = "SF", side = 0, y = 102, name = "Emergency stop", src = "sf", kind = 2,
    pos = { "EMS off", "EMS ON : all motors stop" }, short = { "OFF", "EMS" },
    note = "Release : EMS off + throttle 0 + gear N" },
  { id = "SA", side = 0, y = 236, name = "Gear",           src = "sa", kind = 3,
    pos = { "D : forward", "N : neutral", "R : reverse" }, short = { "D", "N", "R" },
    note = "Gear changes only when stopped" },
  { id = "SB", side = 0, y = 274, name = "Parking",        src = "sb", kind = 3,
    pos = { "P : position lock", "Release : normal driving", "Stop + self parking (X)" }, short = { "P", "--", "X" },
    note = "Up / Down = gear P (stops first if moving)" },
  { id = "S1", side = 0, y = 312, name = "Max speed",      src = "s1", kind = 0,
    pos = { "Right (CW) : 5 m/s", "Turn to set, stays where left", "Left (CCW) : 1 m/s" },
    note = "Upper limit for speed control" },
  { id = "L|", side = 0, y = 364, name = "Accel / Brake", src = "ele", kind = 0,
    pos = { "Up : throttle 0 ~ 100 %", "Centre : neutral (springs back)", "Down : brake 0 ~ 100 %" },
    note = "Small dead band around centre" },
  -- right column : top view (SG, SH) / front view (SC, SD, right stick)
  { id = "SG", side = 1, y = 140,  name = "Not assigned",   src = "sg", kind = 3,
    pos = { "-", "-", "-" }, short = { "-", "-", "-" }, note = "Reserved" , off = true },
  { id = "SH", side = 1, y = 102, name = "Buzzer",         src = "sh", kind = 1,
    pos = { "Released", "Pressed : buzzer sounds" }, short = { "--", "BEEP" },
    note = "EMS buzzer has priority" },
  { id = "SC", side = 1, y = 236, name = "2W steer",  src = "sc", kind = 3,
    pos = { "FRONT : front wheels steer", "REAR : rear wheels steer", "Off : use SD (4-wheel)" }, short = { "FRONT", "REAR", "SD" },
    note = "Priority : self parking > SC > SD" },
  { id = "SD", side = 1, y = 274, name = "4W steer",  src = "sd", kind = 3,
    pos = { "CRAB : all wheels same way", "COUNTER : front / rear opposite", "O-TURN : zero turn" }, short = { "CRAB", "4WS", "O-TURN" },
    note = "Steering mode changes only when stopped" },
  { id = "R-", side = 1, y = 364, name = "Steering",       src = "ail", kind = 0,
    pos = { "Left : +100 %", "Centre : straight (springs back)", "Right : -100 %" },
    note = "Zero turn : sets direction, speed = throttle" },
}

-- switch position 1 / 2 / 3 (2-pos : 1 / 2, momentary : 1 released / 2 pressed)
local function swPos(g)
  local v = srcVal(g.src)
  if g.kind == 3 then return (v < -512) and 1 or ((v > 512) and 3 or 2) end
  return (v > 0) and 2 or 1
end
local function guideNow(g)
  if g.off then return "" end
  if g.kind == 0 then
    local v = srcVal(g.src) / 10.24
    if g.src == "ele" then
      if v > 2 then return string.format("+%d%%", floor(v + 0.5)) end     -- accel
      if v < -2 then return string.format("-%d%%", floor(-v + 0.5)) end    -- brake
      return "0"
    elseif g.src == "s1" then                                            -- VCU : 1 ~ 5 m/s
      if v < -100 then v = -100 elseif v > 100 then v = 100 end
      return string.format("%.1f m/s", 1 + 4 * (v + 100) / 200)
    end
    if g.src == "ail" then v = -v end                                   -- shown as vehicle : right = -
    return string.format("%+d%%", floor(v + 0.5))
  end
  return g.short[swPos(g)] or ""
end

-- small toggle switch : lever up / mid / down
local function toggle(x, y, pos, n, c)
  rrect(x - SZ[6], y - SZ[13], SZ[12], SZ[26], SZ[5], C.bg)
  local ly = y
  if n == 3 then ly = y + ({ -SZ[8], 0, SZ[8] })[pos] else ly = y + ((pos == 1) and -SZ[8] or SZ[8]) end
  disc(x, ly, SZ[5], c)
end

local function pageGuide(wgt)
  text(X(24), Y(12), "REMOTE GUIDE", F.mb, C.text, true)
  text(X(776), Y(20), "Hold a function to see details", F.s + RIGHT, C.muted, true)

  -- drawing positions of each control
  local at = {}
  -- two separate panels : TOP VIEW / FRONT VIEW
  rrect(X(232), Y(52), X(568) - X(232), Y(176) - Y(52), SZ[14], C.card, true)
  text(X(246), Y(58), "TOP VIEW", F.s, C.muted, true)
  rrect(X(232), Y(184), X(568) - X(232), Y(452) - Y(184), SZ[14], C.card, true)
  text(X(246), Y(190), "FRONT VIEW", F.s, C.muted, true)

  -- radio colours (simplified illustration after the real TX16S MK3 layout, no logo)
  local RB  = lcd.RGB(40, 44, 54)      -- body
  local RE  = lcd.RGB(64, 70, 84)      -- body edge / raised parts
  local RD  = lcd.RGB(24, 27, 34)      -- recess
  local MET = lcd.RGB(176, 182, 194)   -- metal (levers, gimbal plate)
  local MDK = lcd.RGB(96, 102, 116)

  -- toggle switch : nut + lever. pos 1 = pushed away (up in picture), last = pulled toward you
  local function lever(x, y, pos, n, sel, off)
    local lc = off and C.grey or (sel and LOGO_CYAN or MET)
    disc(x, y, SZ[9], sel and LOGO_CYAN or RE, true)
    disc(x, y, SZ[6], RD, true)
    local dir = 0
    if n == 3 then dir = (pos == 1) and -1 or ((pos == 3) and 1 or 0) else dir = (pos == 1) and -1 or 1 end
    if dir == 0 then
      disc(x, y, SZ[5], lc, true)                                   -- lever straight out
    else
      rrect(x - SZ[3], (dir < 0) and (y - SZ[20]) or y, SZ[6], SZ[20], SZ[3], lc, true)
      disc(x, y + dir * SZ[20], SZ[4], lc, true)
    end
  end

  -- ---------------- top view : radio seen from above, face side at the bottom
  local ty = Y(118)
  rrect(X(334), ty - SZ[30], X(466) - X(334), SZ[12], SZ[5], RE, true)          -- handle / antenna bar (rear)
  rrect(X(258), ty - SZ[18], X(542) - X(258), SZ[40], SZ[14], RB, true)         -- body
  rrect(X(258), ty - SZ[28], SZ[80], SZ[60], SZ[18], RB, true)                  -- left shoulder
  rrect(X(542) - SZ[80], ty - SZ[28], SZ[80], SZ[60], SZ[18], RB, true)         -- right shoulder
  rect(X(258), ty + SZ[20], X(542) - X(258), SZ[2], RE, true)                   -- face edge
  text(X(400), ty + SZ[26], "face side", F.s + CENTER, C.muted, true)
  at.SF, at.SE = { X(290), ty - SZ[12] }, { X(290), ty + SZ[14] }
  at.SH, at.SG = { X(510), ty - SZ[12] }, { X(510), ty + SZ[14] }

  -- ---------------- front view : top edge down to the sticks (screen cut away)
  local fy0, fy1 = Y(222), Y(448)
  rrect(X(340), Y(206), X(460) - X(340), SZ[12], SZ[5], RE, true)               -- handle / antenna bar
  rect(X(394), Y(212), SZ[12], fy0 - Y(212) + SZ[4], RE, true)
  rrect(X(254), fy0, X(546) - X(254), fy1 - fy0, SZ[30], RB, true)              -- body
  rect(X(254), fy1 - SZ[30], X(546) - X(254), SZ[30], RB, true)                  -- straight cut at the bottom
  at.SA, at.SB, at.SC, at.SD = { X(284), Y(246) }, { X(322), Y(254) }, { X(478), Y(254) }, { X(516), Y(246) }
  -- S1 dial = max speed (live pointer, -135 .. +135 deg), S2 dial not used
  do
    local kx, ky = X(372), Y(248)
    local sel = (S.pressId == "S1")
    disc(kx, ky, SZ[11], sel and LOGO_CYAN or MET, true); disc(kx, ky, SZ[8], RD, true)
    local v = srcVal("s1") / 1024
    if v < -1 then v = -1 elseif v > 1 then v = 1 end
    local t = rad(135 * v)
    line(kx, ky, floor(kx + SZ[7] * sin(t) + 0.5), floor(ky - SZ[7] * cos(t) + 0.5), sel and LOGO_CYAN or C.text, true)
    disc(floor(kx + SZ[7] * sin(t) + 0.5), floor(ky - SZ[7] * cos(t) + 0.5), SZ[2], sel and LOGO_CYAN or C.text, true)
    text(kx, ky + SZ[13], "S1", F.s + CENTER, sel and LOGO_CYAN or C.muted, true)
    at.S1 = at.S1 or {}; at.S1[1], at.S1[2] = kx, ky
    local k2 = X(428)
    disc(k2, ky, SZ[9], RE, true); disc(k2, ky, SZ[6], RD, true)
    rect(k2 - 1, ky - SZ[6], SZ[2], SZ[4], MET, true)
    text(k2, ky + SZ[13], "S2", F.s + CENTER, C.grey, true)
  end
  -- gimbals : round recess + square plate + stick
  local lgx, rgx, gy = X(320), X(480), Y(360)
  at["L|"], at["R-"] = { lgx, gy }, { rgx + SZ[12], gy }
  for _, gx in ipairs({ lgx, rgx }) do
    disc(gx, gy, SZ[60], RE, true); disc(gx, gy, SZ[56], RD, true)
    rrect(gx - SZ[34], gy - SZ[26], SZ[68], SZ[52], SZ[6], MDK, true)
    rrect(gx - SZ[31], gy - SZ[23], SZ[62], SZ[46], SZ[5], MET, true)
    rrect(gx - SZ[20], gy - SZ[5], SZ[40], SZ[10], SZ[4], MDK, true)           -- slot
  end
  -- power button between the gimbals
  rrect(X(400) - SZ[26], Y(318) - SZ[15], SZ[52], SZ[30], SZ[15], RE, true)
  rrect(X(400) - SZ[22], Y(318) - SZ[11], SZ[44], SZ[22], SZ[11], RD, true)
  do                                                       -- power symbol : ring with a gap + bar
    local px, py = X(400), Y(318)
    disc(px, py, SZ[7], C.muted, true); disc(px, py, SZ[5], RD, true)
    tri(px, py, px - SZ[4], py - SZ[8], px + SZ[4], py - SZ[8], RD, true)
    rect(px - 1, py - SZ[9], 2, SZ[7], C.muted, true)
  end
  -- sticks (live) : left vertical springs back, right horizontal springs back
  -- (right vertical has no function any more : max speed moved to S1, the cap still follows the stick)
  local lv = srcVal("ele") / 1024; local rv = srcVal("thr") / 1024; local rh = srcVal("ail") / 1024
  local sel_l = (S.pressId == "L|"); local sel_r = (S.pressId == "R-")
  local function stick(x, y, sel)
    disc(x, y, SZ[12], sel and LOGO_CYAN or MDK, true); disc(x, y, SZ[9], sel and LOGO_CYAN or lcd.RGB(220, 224, 232), true)
    disc(x, y, SZ[3], MDK, true)
  end
  stick(lgx, gy - floor(lv * SZ[16]), sel_l)
  stick(rgx + floor(rh * SZ[24]), gy - floor(rv * SZ[16]), sel_r)
  -- motion hints
  local function arrow(x1, y1, x2, y2, c)
    line(x1, y1, x2, y2, c, true)
    local dx, dy = x2 - x1, y2 - y1
    local L = sqrt(dx * dx + dy * dy); if L < 1 then return end
    local ux, uy = dx / L, dy / L
    local hx, hy = x2 - ux * SZ[7], y2 - uy * SZ[7]
    tri(x2, y2, floor(hx - uy * SZ[5]), floor(hy + ux * SZ[5]), floor(hx + uy * SZ[5]), floor(hy - ux * SZ[5]), c, true)
  end
  local ac = C.muted
  arrow(lgx, gy - SZ[32], lgx, gy - SZ[52], sel_l and LOGO_CYAN or ac); arrow(lgx, gy + SZ[32], lgx, gy + SZ[52], sel_l and LOGO_CYAN or ac)
  arrow(rgx + SZ[38], gy, rgx + SZ[56], gy, (S.pressId == "R-") and LOGO_CYAN or ac); arrow(rgx - SZ[38], gy, rgx - SZ[56], gy, (S.pressId == "R-") and LOGO_CYAN or ac)

  -- switches (live position from the radio)
  for _, g in ipairs(GUIDE) do
    if g.kind ~= 0 then
      local p = at[g.id]
      local sel = (S.pressId == g.id)
      lever(p[1], p[2], swPos(g), (g.kind == 3) and 3 or 2, sel, g.off)
      local topv = (g.id == "SE" or g.id == "SF" or g.id == "SG" or g.id == "SH")
      local lc = sel and LOGO_CYAN or C.muted
      if topv then
        local right = (g.id == "SE" or g.id == "SF")
        text(p[1] + (right and SZ[14] or -SZ[14]), p[2] - floor(fh(F.s) / 2), g.id, F.s + (right and 0 or RIGHT), lc, true)
      else
        local below = (g.id == "SB" or g.id == "SC")
        text(p[1], p[2] + SZ[24], g.id, F.s + CENTER, lc, true)
      end
    end
  end

  -- labels + leader lines
  local lw, lh = SZ[206], SZ[34]
  for _, g in ipairs(GUIDE) do
    local lx = (g.side == 0) and X(12) or (X(788) - lw)
    local ly = Y(g.y) - floor(lh / 2)
    local sel = (S.pressId == g.id)
    local p = at[g.id]
    local ex = (g.side == 0) and (lx + lw) or lx
    line(ex, Y(g.y), p[1], p[2], sel and LOGO_CYAN or C.track, true)
    rbox(lx, ly, lw, lh, SZ[10], sel and C.card2 or C.card, sel and LOGO_CYAN or nil, true)
    local code = (g.id == "L|") and "L" or ((g.id == "R-") and "R" or g.id)
    local cbx = lx + SZ[6]
    rrect(cbx, ly + SZ[5], SZ[30], lh - SZ[10], SZ[3], g.off and C.track or LOGO_CYAN, true)
    ctext(cbx + SZ[15], ly + floor(lh / 2), code, F.s, C.ink, true)
    local nx = cbx + SZ[38]
    text(nx, ly + floor(lh / 2) - floor(fh(F.s) / 2), g.name, F.s, g.off and C.grey or C.text, true)
    local now = guideNow(g)
    if now ~= "" then text(lx + lw - SZ[8], ly + floor(lh / 2) - floor(fh(F.s) / 2), now, F.s + RIGHT, LOGO_CYAN, true) end
    PRESS_N = PRESS_N + 1
    local pe = PRESS[PRESS_N]
    if pe then pe[1], pe[2], pe[3], pe[4], pe[5] = lx, ly, lw, lh, g.id else PRESS[PRESS_N] = { lx, ly, lw, lh, g.id } end
  end

  -- detail tag while a label is held
  if S.pressId then
    local g = nil
    for _, e in ipairs(GUIDE) do if e.id == S.pressId then g = e end end
    if g then
      local w, h = SZ[330], SZ[150]
      local x, y = X(400) - floor(w / 2), Y(318) - floor(h / 2)
      rbox(x, y, w, h, SZ[14], C.ink, LOGO_CYAN, true)
      local code = (g.kind == 0) and ((g.id == "L|") and "Left stick" or ((g.id == "S1") and "S1 dial" or "Right stick")) or g.id
      text(x + SZ[16], y + SZ[10], code .. "  " .. g.name, F.n, LOGO_CYAN, true)
      local cur = (g.kind ~= 0 and not g.off) and swPos(g) or 0
      local marks = (g.kind == 3) and { "Up", "Mid", "Down" } or ((g.kind == 0) and { "", "", "" } or { "Up", "Down" })
      if g.kind == 1 then marks = { "", "" } end
      for i, t in ipairs(g.pos) do
        local yy = y + SZ[38] + (i - 1) * SZ[22]
        local c = (i == cur) and C.text or C.muted
        if i == cur then disc(x + SZ[20], yy + floor(fh(F.s) / 2), SZ[3], LOGO_CYAN, true) end
        if marks[i] ~= "" then text(x + SZ[30], yy, marks[i], F.s, C.muted, true) end
        text(x + SZ[30] + ((marks[i] ~= "") and SZ[56] or 0), yy, t, F.s, c, true)
      end
      text(x + SZ[16], y + h - SZ[26], g.note, F.s, C.amber, true)
    end
  end
end

-- ================================================================= WIDGET ==
local function layout(wgt)
  local z = wgt.zone
  Z.x, Z.y, Z.w, Z.h = z.x, z.y, z.w, z.h
  Z.sx, Z.sy = z.w / 800, z.h / 480
  Z.s = min(Z.sx, Z.sy)
  Z.big = z.w >= 700
  if Z.s ~= ICW.s then ICW = { s = Z.s } end      -- icon cache only depends on the scale
  zsync()
  initFonts()
end

local function create(zone, options)
  initColors()
  local zero = {}
  for i = 0, PAYLOAD_LEN - 1 do zero[i] = 0 end
  zero[0] = FORMAT_ID
  EMPTY = decode(zero)
  LOGO_CYAN = lcd.RGB(6, 217, 221)          -- TREEZE logo cyan
  LOGO_INK  = lcd.RGB(240, 242, 246)        -- logo letters on dark background
  local wgt = { zone = zone, options = options }
  loadSettings(options)
  layout(wgt)
  return wgt
end

local function update(wgt, options)
  local kmhChanged  = (wgt.options.KmH ~= options.KmH)
  local signChanged = (wgt.options.SteerSign ~= options.SteerSign)
  wgt.options = options
  if kmhChanged then U.kmh = (options.KmH == 1) and 1 or 0 end
  if signChanged then U.sign = (options.SteerSign == -1) and -1 or 1 end
  if kmhChanged or signChanged then saveSettings() end
  S.lastSeq, S.seqLost, S.seqTotal = nil, 0, 0
end

local function background(wgt) poll(wgt) end

-- ============================================================ BOOT SPLASH ==
--  TREEZE logo boot animation -> "TOUCH TO START" -> tap -> main GUI
--  Dismiss : touch tap / any key (widget in Full screen or App mode)
--            or pull SH (momentary) : works even when the widget gets no events
local SPL = { on = true, t0 = nil, shPrev = nil, full = false, readyT = nil }
SPL.READY = 1.5                       -- s : system check -> continue prompt
SPL.AUTO  = 3                         -- s : not full screen (no touch) -> start by itself after this

-- logo geometry from TREEZE logo : letter box 100 x 90, stroke 12, pitch 117
-- the logo is built once into a flat list of rects / triangles, later frames only replay it
local LOGO_OPS, LOGO_KEY, LOGO_N = nil, nil, 0
local function buildLogo(ox, oy, k, nShow, barFrac, ink, cy, ops, only)
  local n = #ops
  local function rect(x, y, w, h, c) n = n + 1; ops[n] = { 0, x, y, w, h, c } end
  local function tri(x1, y1, x2, y2, x3, y3, c) n = n + 1; ops[n] = { 1, x1, y1, x2, y2, x3, y3, c } end
  local function R(x, y, w, h, c) rect(ox + floor(x * k + 0.5), oy + floor(y * k + 0.5),
                                        max(1, floor(w * k + 0.5)), max(1, floor(h * k + 0.5)), c, true) end
  local function Q(x1, y1, x2, y2, x3, y3, x4, y4, c)     -- quad (parallelogram)
    local function p(x, y) return ox + floor(x * k + 0.5), oy + floor(y * k + 0.5) end
    local ax, ay = p(x1, y1); local bx, by = p(x2, y2); local cx_, cy_ = p(x3, y3); local dx, dy = p(x4, y4)
    tri(ax, ay, bx, by, cx_, cy_, c, true); tri(ax, ay, cx_, cy_, dx, dy, c, true)
  end
  local function A(cx, cyy, r1, r2, a0, a1, c)               -- quarter ring
    local px, py = ox + floor(cx * k + 0.5), oy + floor(cyy * k + 0.5)
    local n = 6
    for i = 0, n - 1 do
      local ta, tb = rad(a0 + (a1 - a0) * i / n), rad(a0 + (a1 - a0) * (i + 1) / n)
      local function P(r, t) return px + floor(r * k * sin(t) + 0.5), py - floor(r * k * cos(t) + 0.5) end
      local x1, y1 = P(r1, ta); local x2, y2 = P(r2, ta); local x3, y3 = P(r2, tb); local x4, y4 = P(r1, tb)
      tri(x1, y1, x2, y2, x3, y3, c, true); tri(x1, y1, x3, y3, x4, y4, c, true)
    end
  end
  local function E(x, idx)
    R(x, 12, 12, 66, ink)                          -- stem
    R(x + 12, 0, 88, 12, ink); R(x + 12, 78, 88, 12, ink)
    A(x + 12, 12, 0, 12, 270, 360, ink)            -- rounded outer corners
    A(x + 12, 78, 0, 12, 180, 270, ink)
    local bw = 57 * barFrac
    if bw >= 1 then R(x + 30, 39, bw, 12, cy) end  -- cyan bar (detached)
  end
  local letters = {
    function(x) R(x, 0, 100, 12, ink); R(x + 44, 12, 12, 78, ink) end,                       -- T
    function(x)                                                                              -- R
      R(x, 0, 12, 90, ink); R(x + 12, 0, 66, 12, ink)
      A(x + 78, 22, 10, 22, 0, 90, ink); R(x + 88, 22, 12, 6, ink); A(x + 78, 28, 10, 22, 90, 180, ink)
      R(x + 40, 38, 38, 12, ink)
      Q(x + 40, 50, x + 54, 50, x + 100, 90, x + 86, 90, ink)
    end,
    function(x) E(x) end,                                                                    -- E
    function(x) E(x) end,                                                                    -- E
    function(x)                                                                              -- Z
      R(x, 0, 100, 12, ink); R(x, 78, 100, 12, ink)
      Q(x + 78, 12, x + 100, 12, x + 22, 78, x, 78, ink)
    end,
    function(x) E(x) end,                                                                    -- E
  }
  letters[only]((only - 1) * 117)
  return ops
end
local function drawLogo(ox, oy, k, nShow, barFrac, ink, cy)
  local key = ox * 100000 + oy * 10 + k
  if LOGO_KEY ~= key then LOGO_OPS, LOGO_KEY, LOGO_N = {}, key, 0 end
  if LOGO_N < min(nShow, 6) then                 -- one letter per frame (spreads the build cost)
    LOGO_N = LOGO_N + 1
    buildLogo(ox, oy, k, nShow, barFrac, ink, cy, LOGO_OPS, LOGO_N)
  end
  local ops = LOGO_OPS
  for i = 1, #ops do
    local o = ops[i]
    if o[1] == 0 then FR(o[2], o[3], o[4], o[5], o[6]) else FT(o[2], o[3], o[4], o[5], o[6], o[7], o[8]) end
  end
end

local function splashDraw(wgt)
  local now = getTime()
  if not SPL.t0 then SPL.t0 = now end
  local t = (now - SPL.t0) / 100
  local cx = Z.x + floor(Z.w / 2)

  rect(Z.x, Z.y, Z.w, Z.h, C.bg, true)

  -- logo (static) : 685 x 90 units
  local k = 0.62 * Z.s
  local lw = floor(685 * k)
  local lx, ly = cx - floor(lw / 2), Y(150)
  drawLogo(lx, ly, k, 6, 1, LOGO_INK, LOGO_CYAN)

  -- product line
  local py = ly + floor(90 * k) + SZ[30]
  rect(cx - floor(lw / 2), py, lw, 1, C.track, true)
  ctext(cx, py + SZ[24], "AUTONOMOUS AGRICULTURAL ROBOT  |  M26027", F.s, C.muted, true)

  -- system check : one thin line, then status rows
  local sy = Y(318)
  local bw = SZ[240]
  if t < SPL.READY then
    local pf = max(0, min(1, t / SPL.READY))
    rect(cx - floor(bw / 2), sy, bw, SZ[2], C.track, true)
    rect(cx - floor(bw / 2), sy, floor(bw * pf), SZ[2], C.muted, true)
    ctext(cx, sy + SZ[22], "System check", F.s, C.muted, true)
  else
    -- continue button (outlined, static)
    local w, h = SZ[380], SZ[56]
    local x, y = cx - floor(w / 2), sy - SZ[18]
    -- plain text : the whole screen is the touch area (no button look)
    if SPL.full then
      ctext(cx, y + floor(h / 2), "Please touch the screen", F.m, C.text, true)
      ctext(cx, y + h + SZ[16], "or pull the SH switch", F.s, C.muted, true)
    else
      -- not full screen : EdgeTX gives the widget no touch here -> SH or start by itself
      local left = SPL.AUTO - ((getTime() - (SPL.readyT or getTime())) / 100)
      ctext(cx, y + floor(h / 2), "Pull the SH switch to start", F.m, C.text, true)
      ctext(cx, y + h + SZ[16], string.format("Starting in %d s   -   for touch : hold the widget > Full screen", max(1, ceil(left))), F.s, C.muted, true)
    end
  end

  -- footer : status line
  local linked = S.rxCount > 0 and (getTime() - S.lastRx) * 10 <= (wgt.options.NoDataMs or 1000)
  local d = S.d
  local fy = Z.y + Z.h - SZ[34]
  rect(Z.x + SZ[24], fy - SZ[12], Z.w - SZ[48], 1, C.card2, true)
  text(Z.x + SZ[24], fy, "Vehicle  " .. (linked and "connected" or "waiting"), F.s, linked and C.green or C.muted, true)
  if linked and d and (d.emsVeh == 1 or d.emsRem == 1 or d.emsCmd == 1) then
    ctext(cx, fy + floor(fh(F.s) / 2), "Emergency stop active", F.s, C.red, true)
  end
  text(Z.x + Z.w - SZ[24], fy, "TREEZE ENGINEERING   v2.2", F.s + RIGHT, C.grey, true)
end

-- returns true while splash consumes the screen
local function splashUpdate(event)
  if not SPL.on then return false end
  local ready = SPL.t0 and ((getTime() - SPL.t0) / 100 >= SPL.READY)
  -- SH momentary : act on release -> pull edge only
  local sh = getValue and getValue("sh") or 0
  local pulled = (sh or 0) > 0
  SPL.full = (event ~= nil)                  -- EdgeTX : event is nil outside full screen mode
  if ready then
    SPL.readyT = SPL.readyT or getTime()
    local key = event and event ~= 0
    if key or (pulled and SPL.shPrev == false) then SPL.on = false end
    if not SPL.full and (getTime() - SPL.readyT) / 100 >= SPL.AUTO then SPL.on = false end
  end
  SPL.shPrev = pulled
  return SPL.on
end

local function handleEvent(event, ts)
  if not event or event == 0 then return end
  S.lastTouch = getTime()
  -- press and hold (guide page) : first touch shows, release hides
  if EVT_TOUCH_FIRST and event == EVT_TOUCH_FIRST then
    S.pressId = nil
    S.swipeDone = false                     -- new finger : a new swipe may flip the page
    S.navDone = false
    if ts and ts.x and ts.y then
      local z = navHit(ts.x, ts.y)
      if z then                             -- page change right away on touch-down
        FLASH = { z[1], z[2], z[3], z[4], getTime() + 15 }
        gotoPage((z[5] == -1) and (S.page + 1) or z[5])
        S.navDone = true
        return
      end
    end
    if ts and ts.x and ts.y then
      for i = PRESS_N, 1, -1 do
        local h = PRESS[i]
        if ts.x >= h[1] and ts.x < h[1] + h[3] and ts.y >= h[2] and ts.y < h[2] + h[4] then S.pressId = h[5] break end
      end
    end
    return
  end
  if (EVT_TOUCH_BREAK and event == EVT_TOUCH_BREAK) then S.pressId = nil return end
  if S.pressId and EVT_TOUCH_TAP and event == EVT_TOUCH_TAP then S.pressId = nil return end
  if S.navDone and EVT_TOUCH_TAP and event == EVT_TOUCH_TAP then S.navDone = false return end   -- already handled on touch-down
  if S.navDone and EVT_TOUCH_SLIDE and event == EVT_TOUCH_SLIDE then return end
  -- swipe left / right : page
  -- one page per gesture : SLIDE repeats while the finger moves and can carry the swipe
  -- flag more than once, which skipped pages
  if EVT_TOUCH_SLIDE and event == EVT_TOUCH_SLIDE then
    local now = getTime()
    if S.swipeDone and now - (S.swipeT or 0) < 60 then return end
    if ts and ts.swipeLeft then gotoPage(S.page + 1); S.swipeDone, S.swipeT = true, now
    elseif ts and ts.swipeRight then gotoPage(S.page - 1); S.swipeDone, S.swipeT = true, now end
    return
  end
  -- tap : zone under the finger (last drawn = on top)
  if EVT_TOUCH_TAP and event == EVT_TOUCH_TAP then
    if ts and ts.x and ts.y then
      local z = navHit(ts.x, ts.y)            -- firmware without touch-down events
      if z then FLASH = { z[1], z[2], z[3], z[4], getTime() + 15 }; gotoPage((z[5] == -1) and (S.page + 1) or z[5]) return end
      for i = HITS_N, 1, -1 do
        local h = HITS[i]
        if ts.x >= h[1] and ts.x < h[1] + h[3] and ts.y >= h[2] and ts.y < h[2] + h[4] then
          FLASH = { h[1], h[2], h[3], h[4], getTime() + 15 }
          h[5]()
          return
        end
      end
    else
      gotoPage(S.page + 1)              -- no coordinates : old behaviour
    end
    return
  end
  -- keys (PAGE / scroll)
  if (EVT_VIRTUAL_NEXT_PAGE and event == EVT_VIRTUAL_NEXT_PAGE) or (EVT_VIRTUAL_NEXT and event == EVT_VIRTUAL_NEXT) then
    gotoPage(S.page + 1)
  elseif (EVT_VIRTUAL_PREV_PAGE and event == EVT_VIRTUAL_PREV_PAGE) or (EVT_VIRTUAL_PREV and event == EVT_VIRTUAL_PREV) then
    gotoPage(S.page - 1)
  end
end

local function refreshBody(wgt, event, touchState)
  -- frame rate / telemetry rate, counted per second (diag page)
  local nowT = getTime()
  K.fc = (K.fc or 0) + 1
  if not K.ft or nowT - K.ft >= 100 then
    if K.ft then
      local dt = (nowT - K.ft) / 100
      K.fps = floor(K.fc / dt + 0.5)
      K.rxRate = (S.rxCount - (K.rx0 or S.rxCount)) / dt
    end
    K.ft, K.fc, K.rx0 = nowT, 0, S.rxCount
  end
  layout(wgt)
  S.full = (event ~= nil)                    -- EdgeTX : event is nil outside full screen mode
  poll(wgt)

  if SPL.on and Z.w >= 300 and Z.h >= 150 then
    if splashUpdate(event) then splashDraw(wgt) return end
    event = nil                              -- the dismissing tap must not flip the page
    S.lastTouch = getTime()
  end
  handleEvent(event, touchState)
  HITS_N = 0                                 -- zones are rebuilt by this frame's drawing
  PRESS_N = 0
  if S.page ~= PG_GUIDE then S.pressId = nil end

  -- auto return to main page
  if U.autoRet == 1 and S.page ~= PG_MAIN and (getTime() - S.lastTouch) > 3000 then S.page = PG_MAIN end

  local noData = (S.rxCount == 0) or ((getTime() - S.lastRx) * 10 > (wgt.options.NoDataMs or 1000))
  stale = noData and S.page <= PG_DETAIL
  rect(Z.x, Z.y, Z.w, Z.h, C.bg, true)

  if Z.w < 300 or Z.h < 150 then           -- small zone : compact
    local d = S.d or EMPTY
    stale = false
    text(Z.x + 6, Z.y + 4, (TXT_GEAR[d.gear] or "?") .. "  " .. spdVal(d.speed, false) .. " m/s", MIDSIZE, noData and C.grey or C.text)
    text(Z.x + 6, Z.y + 32, noData and "NO SIGNAL" or lookup(TXT_DRVST, d.drvSt), SMLSIZE, noData and C.red or C.muted)
    return
  end

  if S.page == PG_MAIN then pageMain(wgt)
  else
    -- every page shows the same status bar; pages 2~5 are laid out below it
    drawStatusBar(wgt, S.d or EMPTY, noData)
    local oy, oh, osy, os = Z.y, Z.h, Z.sy, Z.s
    local top = SZ[52]
    Z.y, Z.h = Z.y + top, Z.h - top
    Z.sy = Z.h / 480; Z.s = min(Z.sx, Z.sy); zsync()
    if S.page == PG_DETAIL then pageDetail(wgt)
    elseif S.page == PG_DIAG then pageDiag(wgt)
    elseif S.page == PG_SET then pageSettings(wgt)
    else pageGuide(wgt) end
    Z.y, Z.h, Z.sy, Z.s = oy, oh, osy, os; zsync()
  end
  stale = false
  if noData and S.page <= PG_DETAIL then drawNoSignal()
  elseif S.fmtBad and S.page <= PG_DETAIL then
    local w, h = SZ[340], SZ[90]
    local x, y = Z.x + floor((Z.w - w) / 2), Z.y + floor((Z.h - h) / 2)
    rbox(x, y, w, h, SZ[20], C.bg, C.amber, true)
    ctext(x + floor(w / 2), y + floor(h / 2), "FORMAT MISMATCH", F.m, C.amber, true)
  end
  drawPageDots()
  drawFeedback()
end

-- any run-time error is shown on the screen (page + message) instead of a blank widget
local function refresh(wgt, event, touchState)
  local ok, err = pcall(refreshBody, wgt, event, touchState)
  if ok then return end
  if AGRI_RAISE then error(err, 0) end       -- desktop test harness only (nil on the radio)
  S.lastErr = tostring(err)
  local z = wgt.zone
  FR(z.x, z.y, z.w, z.h, C.bg)
  DT(z.x + 12, z.y + 10, "Agribot widget error  (page " .. tostring(S.page) .. ")", (SMLSIZE or 0) + C.red)
  DT(z.x + 12, z.y + 34, string.sub(S.lastErr, 1, 70), (SMLSIZE or 0) + C.text)
  if #S.lastErr > 70 then DT(z.x + 12, z.y + 56, string.sub(S.lastErr, 71, 140), (SMLSIZE or 0) + C.text) end
end

local options = {
  { "Demo",      BOOL,  1 },
  { "SteerSign", VALUE, 1, -1, 1 },
  { "KmH",       BOOL,  0 },
  { "NoDataMs",  VALUE, 1000, 200, 5000 },
  { "PayOfs",    VALUE, 0, 0, 8 },
}

return { name = W_NAME, options = options, create = create, update = update,
         background = background, refresh = refresh }
