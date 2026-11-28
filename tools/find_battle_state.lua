-- find_battle_state.lua — Cheat Engine Lua
-- Deriva RVAs de bytes que mudam entre dois estados do jogo (menu vs batalha).
-- Uso no CE: carregar o script, Capture("menu"), entrar em batalha, Capture("battle"), Compare()

local CHUNK = 4096
local MAX_REGION = 32 * 1024 * 1024
local DIR = "dscs_probe"

local function ensure_dir(path)
  if not lfs.attributes(path) then lfs.mkdir(path) end
end

local function module_info()
  local modules = enumModules()
  local best = nil
  for _, m in ipairs(modules) do
    if best == nil or m.Size > best.Size then best = m end
  end
  if best == nil then error("nenhum modulo encontrado") end
  return best
end

local function region_size(base, declared)
  local size = math.min(declared, MAX_REGION)
  local cursor = base
  local limit = base + size
  while cursor < limit do
    local mbi = getMemoryInfo(cursor)
    if mbi == nil or mbi.State == 0x10000 then break end -- MEM_FREE
    cursor = mbi.BaseAddress + mbi.RegionSize
  end
  return math.min(cursor - base, size)
end

function Capture(label)
  if process == nil or not process.isValid() then error("processo nao anexado") end
  ensure_dir(DIR)
  local mod = module_info()
  local size = region_size(mod.Address, mod.Size)
  local out = io.open(DIR .. "/" .. label .. ".bin", "wb")
  if not out then error("nao foi possivel criar " .. label .. ".bin") end
  local done = 0
  while done < size do
    local count = math.min(CHUNK, size - done)
    local bytes = readBytes(mod.Address + done, count, true)
    if bytes == nil then
      out:write(string.rep("\0", count))
    else
      out:write(string.char(table.unpack(bytes, 1, count)))
    end
    done = done + count
  end
  out:close()
  print(string.format("capturado %s: %d bytes, base=0x%X", label, size, mod.Address))
end

function Compare(first, second)
  first = first or "menu"
  second = second or "battle"
  local a = io.open(DIR .. "/" .. first .. ".bin", "rb")
  local b = io.open(DIR .. "/" .. second .. ".bin", "rb")
  if not a or not b then error("capturas ausentes") end
  local da, db = a:read("*a"), b:read("*a")
  a:close()
  b:close()
  local out = io.open(DIR .. "/state_candidates.txt", "w")
  local hits = 0
  for i = 1, math.min(#da, #db) do
    local va, vb = da:byte(i), db:byte(i)
    if va ~= vb and (va == 0 or vb == 0) then
      out:write(string.format("rva=0x%X %s=%02X %s=%02X\n", i - 1, first, va, second, vb))
      hits = hits + 1
    end
  end
  out:close()
  print(string.format("%d candidatos em %s/state_candidates.txt", hits, DIR))
end

print("find_battle_state.lua pronto. Capture('menu') -> entrar em batalha -> Capture('battle') -> Compare()")
