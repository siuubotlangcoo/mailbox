--[[
    ====================================================================
      CAT HUB  |  KAITUN ANIME PIXEL LEGENDS (STANDALONE EXECUTOR MAX)
    ====================================================================
      Platform    : Standard Roblox Executor (OUTSIDE W Service!)
                    Works on Wave, Zenith, AWP, Volcano, Solara,
                    Velocity, Delta, Codex, etc. (zero api.* calls!)
      Target Game : [UPD3] Anime Pixel Legends (PlaceId 127888232241302)
      Usage       : Paste into your executor and Execute!
                    Optional: customize getgenv().CatHubConfig below
                    before executing (Auto Trade, Raid Boss, Webhook).
    ====================================================================
]]

--// Optional User Config (edit before executing, or run as-is for full A-Z Kaitun!)
local GENV = (getgenv and getgenv()) or _G
local UserCfg = type(GENV.CatHubConfig) == "table" and GENV.CatHubConfig or {}
--[[
    Example custom config (put above loadstring if desired):
    getgenv().CatHubConfig = {
        FpsCap            = 5,                        -- 3 / 5 / 15 / 30 / 60
        UltraMapOpt       = true,                     -- Extreme CPU/RAM strip
        BlackOverlay      = true,                     -- Dark screen saver backdrop
        RollTier          = "normal",                 -- "normal" | "gold" | "diamond"
        ReserveGems       = 0,                        -- Gems kept unspent
        EndgameMode       = "raid",                   -- "raid" (3-Boss Solo Raid) | "infinite"
        RaidBoss          = "rotate",                 -- "rotate" | "raid_gun" | "rb_golem" | "rb_twin"
        ExtraCodes        = "",                       -- Optional extra codes: "CODE1,CODE2"
        DiscordWebhook    = "",                       -- Optional Discord webhook URL for Divine/Secret alerts
        AutoTrade         = false,                    -- Same-server Auto Trade (Divine-first priority!)
        TradeReceiver     = "",                       -- Receiver username(s), comma-separated (must be Lv 25+)
        TradeHeroRarities = { "Divine", "Secret" },   -- Hero rarities to trade
        TradePetRarities  = { "Divine", "Secret" },   -- Pet rarities to trade (add "Mythic" to keep/trade Mythic pets)
        TradeGearRarities = { "Divine", "Secret" },   -- Gear rarities kept unworn & traded ("Limited", "Mythic" optional)
        TradeExtraItems   = {},                       -- Optional: "BeastEgg","PetEgg","LootBags","MythicToken","ElemKey","Vouchers"
        MinHeroTrade      = 1,                        -- Min Heroes to trigger trade (Divine bypasses >1 immediately!)
        MinPetTrade       = 1,                        -- Min Pets to trigger trade (Divine bypasses >1 immediately!)
        MinGearTrade      = 1,                        -- Min Gear to trigger trade (Divine bypasses >1 immediately!)
        ReceiverAlsoFarm  = true,                     -- Keep farming on Receiver while waiting for trades
    }
]]

--// Re-execution cleanup guard
if type(GENV.CatHub_APL_Cleanup) == "function" then
    pcall(GENV.CatHub_APL_Cleanup)
end

--// Services
local Players           = game:GetService("Players")
local ReplicatedStorage = game:GetService("ReplicatedStorage")
local RunService        = game:GetService("RunService")
local HttpService       = game:GetService("HttpService")
local Stats             = game:GetService("Stats")
local Lighting          = game:GetService("Lighting")
local UserInputService  = game:GetService("UserInputService")
local CoreGui           = game:GetService("CoreGui")
local StarterGui        = game:GetService("StarterGui")
local SoundService      = game:GetService("SoundService")
local TextChatService   = nil
pcall(function() TextChatService = game:GetService("TextChatService") end)
local VirtualUser       = nil
pcall(function() VirtualUser = game:GetService("VirtualUser") end)

local LP = Players.LocalPlayer
while not LP do
    task.wait(0.1)
    LP = Players.LocalPlayer
end

--// Safe identity helper: ONLY used for Meta.TeamPower / Meta.FighterStats (lazy-require safe)
--// Uses a strict lock and ALWAYS restores identity 8 so GUI/CoreGui threads never lose Plugin capability!
local _getId = getthreadidentity
local _setId = setthreadidentity
local _idBusy = false

local function ensureHighIdentity()
    if type(_getId) == "function" and type(_setId) == "function" then
        if _getId() < 8 then
            pcall(_setId, 8)
        end
    end
end

local function asGameThread(fn, ...)
    if type(_getId) == "function" and type(_setId) == "function" then
        -- Wait briefly if another coroutine is in identity-2 critical section
        local waitStart = os.clock()
        while _idBusy and (os.clock() - waitStart < 0.25) do
            task.wait()
        end
        _idBusy = true
        local prev = _getId()
        _setId(2)
        local ok, r1, r2, r3, r4 = pcall(fn, ...)
        _setId(prev >= 8 and prev or 8)
        _idBusy = false
        return ok, r1, r2, r3, r4
    end
    return pcall(fn, ...)
end

--// Require game modules (verified on [UPD3] Anime Pixel Legends v858)
local SharedFolder  = ReplicatedStorage:WaitForChild("Shared", 30)
local ClientFolder  = ReplicatedStorage:WaitForChild("Client", 30)
local RemotesFolder = ReplicatedStorage:WaitForChild("Remotes", 30)

local function safeReq(parent, name)
    local inst = parent and parent:FindFirstChild(name)
    if not inst then return nil end
    local ok, mod = asGameThread(require, inst)
    return ok and mod or nil
end

local Defs       = safeReq(SharedFolder, "Defs")
local Meta       = safeReq(SharedFolder, "Meta")
local Balance    = safeReq(SharedFolder, "Balance")
local Enemies    = safeReq(SharedFolder, "Enemies")
local Pets       = safeReq(SharedFolder, "Pets")
local Story      = safeReq(SharedFolder, "Story")
local Equip      = safeReq(SharedFolder, "Equip")
local Crests     = safeReq(SharedFolder, "Crests")
local Ramen      = safeReq(SharedFolder, "Ramen")
local Tavern     = safeReq(SharedFolder, "Tavern")
local Bond       = safeReq(SharedFolder, "Bond")
local SkillTree  = safeReq(SharedFolder, "SkillTree")
local TokenShop  = safeReq(SharedFolder, "TokenShop")
local BossRush   = safeReq(SharedFolder, "BossRush")
local ElemRush   = safeReq(SharedFolder, "ElemRush")
local WorldBoss  = safeReq(SharedFolder, "WorldBoss")
local MailMod    = safeReq(SharedFolder, "Mail")

local GameUI      = safeReq(ClientFolder, "UI")
local SyncMod     = safeReq(ClientFolder, "Sync")
local FXMod       = safeReq(ClientFolder, "FX")
local FieldMod    = safeReq(ClientFolder, "Field")
local AudioMod    = safeReq(ClientFolder, "Audio")
local BattleAudio = safeReq(ClientFolder, "BattleAudio")
local BannerUI    = safeReq(ClientFolder, "BannerUI")
local PetView     = safeReq(ClientFolder, "PetView")
local ItemFX      = safeReq(ClientFolder, "ItemFX")
local MovesMod    = safeReq(ClientFolder, "Moves")
local StoryUI     = safeReq(ClientFolder, "StoryUI")

--// Remotes
local function getR(name) return RemotesFolder:FindFirstChild(name) end

local RF_Roll      = getR("Roll")
local RF_Tutorial  = getR("Tutorial")
local RF_Claim     = getR("Claim")
local RF_Code      = getR("Code")
local RF_Pet       = getR("Pet")
local RF_Story     = getR("Story")
local RF_Level     = getR("Level")
local RF_Evolve    = getR("Evolve")
local RF_Gear      = getR("Gear")
local RF_Crest     = getR("Crest")
local RF_Ramen     = getR("Ramen")
local RF_Tavern    = getR("Tavern")
local RF_Bond      = getR("Bond")
local RF_Skill     = getR("Skill")
local RF_TokenShop = getR("TokenShop")
local RF_Rush      = getR("Rush")
local RF_Elem      = getR("Elem")
local RF_Secret    = getR("Secret")
local RF_WorldBoss = getR("WorldBoss")
local RF_Guild     = getR("Guild")
local RF_Revive    = getR("Revive")
local RF_Gift      = getR("Gift")
local RF_Auction   = getR("Auction")
local RF_Raid      = getR("Raid")
local RF_Trade     = getR("Trade")

local RE_Setting   = getR("Setting")
local RE_SetTeam   = getR("SetTeam")
local RE_Battle    = getR("Battle")
local RE_Data      = getR("Data")
local RE_TradeEv   = getR("TradeEv")

local function invokeRF(rf, ...)
    if not rf then return nil end
    local ok, res = pcall(rf.InvokeServer, rf, ...)
    if ok and type(res) == "table" then return res end
    return nil
end

local function fireRE(re, ...)
    if not re then return end
    pcall(re.FireServer, re, ...)
end

--// Configuration (All Kaitun A-Z + Ultra Extreme Optimization defaults ON; merged with getgenv().CatHubConfig)
local Config = {
    Enabled           = true,
    FpsCap            = 5,          -- Default 5 FPS (can cycle 3 / 5 / 15 / 30 / 60)
    FpsChoices        = { 3, 5, 15, 30, 60 },
    RamCleanLimitMB   = 1024,       -- Auto clean RAM every 1 GB (1024 MB)
    LuaHeapLimitMB    = 256,        -- Secondary Lua GC threshold
    UltraMapOpt       = true,       -- Maximum Map/CPU/RAM strip (detaches RollBrawl 5,425 instances!)
    BlackOverlay      = true,       -- Solid obsidian screen saver backdrop
    AutoRoll          = true,
    RollTier          = "normal",   -- "normal" (3x Sec/Gem & 15x Div/Gem) | "gold" | "diamond"
    AutoOverflowTier  = false,
    ReserveGems       = 0,
    AutoHatch         = true,
    KeepOnlyOneLowPet = true,       -- Keep ONLY 1 best copy of Rare/Epic/Legendary/Mythic pets; keep ALL Secret/Divine!
    RushLv55          = true,       -- Priority Rush Account Lv 55 (1.5M+ Free Code Gems = ~18.5K Rolls for Divine/Secret!)
    AutoStory         = true,
    EndgameMode       = "raid",     -- "raid" (Solo Raid 3-Boss Rotation) | "infinite"
    RaidBoss          = "rotate",   -- "rotate" | "raid_gun" | "rb_golem" | "rb_twin"
    AutoBossRush      = true,
    AutoElemRush      = true,
    AutoWorldBoss     = true,
    AutoSecretBoss    = true,
    AutoGuild         = true,
    AutoUpgrades      = true,       -- Team, Gear (Equip+Upgrade+Reforge+Craft+Salvage), Crests, Dupes, Scrolls, Awaken, Ramen, Bond, Tavern, Skill, Shop
    AutoCodes         = true,
    ExtraCodes        = "",         -- Optional comma-separated extra promo codes
    AutoClaim         = true,       -- Claim All, Daily, Bonus, Offline, Group, Auction Mail, Free Vouchers
    AutoAntiAfk       = true,
    DiscordWebhook    = "",         -- Optional Discord webhook URL for Divine/Secret alerts
    -- Same-Server Auto Trade (Divine-First Priority across Hero / Pet / Gear!)
    AutoTrade         = false,
    TradeReceiver     = "",         -- Comma-separated receiver username(s)
    TradeHeroRarities = { "Divine", "Secret" },
    TradePetRarities  = { "Divine", "Secret" },
    TradeGearRarities = { "Divine", "Secret" },
    TradeExtraItems   = {},
    MinHeroTrade      = 1,
    MinPetTrade       = 1,
    MinGearTrade      = 1,
    ReceiverAlsoFarm  = true,
    CodeSources       = {
        { name = "Beebom", url = "https://beebom.com/anime-pixel-legends-codes/" },
        { name = "PGG",    url = "https://progameguides.com/roblox/anime-pixel-legends-codes/" },
    },
    CodeCustomFile    = "CatHub_APL_Codes.txt",
    CodeSyncInterval  = 900,        -- Auto-refresh live codes every 15 minutes
}
for k, v in pairs(UserCfg) do
    if Config[k] ~= nil then Config[k] = v end
end

local RAID_BOSS_LIST = { "raid_gun", "rb_golem", "rb_twin" }
local RAID_DIFF_REC  = { { diff = 3, rec = 135000, name = "ABYSS" }, { diff = 2, rec = 69000, name = "NIGHTMARE" }, { diff = 1, rec = 20000, name = "NORMAL" } }
local RUSH_BEAST_REC = { 41500, 44000, 47000, 50000, 54000, 59000, 65000, 72000, 79500, 87500 }
local SEC_STACK_MAP  = { soulking = "sc_soulking", herox = "sc_herox", lioness = "sc_lioness", moonfang = "sc_moonfang", despair = "sc_despair" }
local VOUCHER_KEYS   = { "vch_vip", "vch_speed", "vch_bag", "vch_petbag", "vch_autoskip", "vch_drops", "vch_instantcrest" }

--// Built-in fallback seed (auto-merged with live Beebom fetch)
local SEED_CODES = {
    { code = "60KCCU",  minLv = 15 },
    { code = "50KCCU",  minLv = 30 },
    { code = "100KCCU", minLv = 40 },
    { code = "150KCCU", minLv = 50 },
    { code = "200KCCU", minLv = 50 },
    { code = "310KCCU", minLv = 55 },
}

--// All 32 visual-only battle events dropped before sprite/VFX/tween creation
local DROP_VISUAL_EVENTS = {
    attack = true, special = true, hit = true, heal = true, mend = true,
    st = true, miss = true, proc = true, counter = true, ptext = true,
    gearab = true, domainpulse = true, gbossslam = true, wbspecial = true,
    nuke = true, teamup = true, drop = true, energy = true, oshield = true,
    transform = true, evolve = true, fuse = true, rewind = true,
    summon = true, fsummon = true, unsummon = true, revive = true,
    pet = true, beastmode = true, fury = true, rage = true,
}

--// Verified pure-visual/unused client loops safe to disable in UltraMapOpt
local VISUAL_LOOP_PATTERNS = {
    "Client%.WorldUI",
    "Client%.TutorialUI",
    "Client%.FX",
    "Client%.Audio",
    "Client%.UI:%d+%(DragWatch%)",
    "PlayerModule%.CameraModule",
    "PlayerModule%.ControlModule",
    "RbxCharacterSounds",
}

--// Runtime state
local State = {
    alive              = true,
    startTime          = os.clock(),
    startGems          = nil,
    totalGemsEarned    = 0,
    lastGems           = nil,
    mode               = "infinite",
    storySubMode       = "push",    -- "push" (new stages / 3-star eggs) | "repeat" (highest one-shot XP speedrun)
    statusText         = "Booting Cat Hub Kaitun MAX...",
    currentWave        = 1,
    cachedTeamPower    = 0,
    cachedTeamDps      = 1200,
    pendingTeamSwap    = false,
    stageStartAt       = 0,
    stageStartXp       = 0,
    stageStartLv       = 1,
    stagePerf          = {},        -- Empirical live xp/sec measurements per diff_stage
    -- Session counters
    sessionRolls       = 0,
    sessionHatches     = 0,
    sessionSecHero     = 0,
    sessionDivHero     = 0,
    sessionSecPet      = 0,
    sessionDivPet      = 0,
    sessionPetsSold    = 0,
    -- Inventory counters
    ownedSecHero       = 0,
    ownedDivHero       = 0,
    ownedSecPet        = 0,
    ownedDivPet        = 0,
    secHeroNames       = {},
    divHeroNames       = {},
    secPetNames        = {},
    divPetNames        = {},
    -- Optimizer / RAM telemetry
    ramTotalMB         = 0,
    luaHeapMB          = 0,
    ramCleanCount      = 0,
    lastRamDelta       = "",
    measuredFps        = 5,
    disabledLoopsCount = 0,
    disabledGameConns  = {},
    -- Dynamic code registry
    codeRegistry       = {},
    lastCodeCallAt     = 0,
    lastCodeSyncAt     = 0,
    codeSyncStatus     = "Syncing...",
    codesRedeemedCount = 0,
    -- Backoff & caches
    failedStages       = {},
    nonThreeStarStages = {},
    failedRaids        = {},
    currentRaidDiff    = 0,
    currentRaidBoss    = "raid_gun",
    raidRotateIdx      = 1,
    lastRollAt         = 0,
    nextRollDelay      = 0,
    lastBossRushFail   = 0,
    rushStep           = 0,
    rushFailStep       = 0,
    rushFailPower      = 0,
    lastWorldBossAt    = 0,
    lastElemRushAt     = 0,
    lastReforgeAt      = 0,
    lastTeamHash       = "",
    lastAutoKeepTier   = -1,
    -- Auto Trade state
    tradeBusy          = false,
    tradeSession       = nil,
    tradeSessionAt     = 0,
    tradeEndedReason   = nil,
    lastTradeAttemptAt = 0,
    minTradeLevelReq   = 0,
    -- Logs, conns, threads
    logs               = {},
    connections        = {},
    threads            = {},
    -- Originals for clean restore
    origSyncSkip       = nil,
    origSyncStall      = nil,
    origBattleAudio    = nil,
    origAudioPlay      = nil,
    origAudioMusic     = nil,
    origPetViewEvent   = nil,
    origItemFXEvent    = nil,
    origAfkDue         = nil,
    origMoves          = {},
    origFX             = {},
    uiRefs             = {},
    minimized          = false,
}

--// Utility helpers
local function fmtNum(n)
    n = math.floor(tonumber(n) or 0)
    if n >= 1e9 then return string.format("%.2fB", n / 1e9) end
    if n >= 1e6 then return string.format("%.2fM", n / 1e6) end
    if n >= 1e4 then return string.format("%.1fK", n / 1e3) end
    local s = tostring(n)
    local k
    repeat
        s, k = string.gsub(s, "^(-?%d+)(%d%d%d)", "%1,%2")
    until k == 0
    return s
end

local function fmtTime(sec)
    sec = math.max(0, math.floor(sec))
    local h = math.floor(sec / 3600)
    local m = math.floor((sec % 3600) / 60)
    local s = sec % 60
    if h > 0 then return string.format("%dh %02dm %02ds", h, m, s) end
    return string.format("%02dm %02ds", m, s)
end

local function setText(lbl, txt)
    if lbl and lbl.Text ~= txt then
        lbl.Text = txt
    end
end

local function pushLog(msg, color)
    local stamp = os.date("%H:%M:%S")
    table.insert(State.logs, 1, {
        text = string.format("[%s] %s", stamp, tostring(msg)),
        color = color or Color3.fromRGB(205, 214, 232),
    })
    while #State.logs > 6 do table.remove(State.logs) end
end

local function getData()
    if GameUI and type(GameUI.Data) == "function" then
        local ok, d = pcall(GameUI.Data)
        if ok and type(d) == "table" then return d end
    end
    return nil
end

local function serverNow(d)
    if BannerUI and type(BannerUI.Now) == "function" then
        local ok, t = pcall(BannerUI.Now)
        if ok and type(t) == "number" and t > 0 then return t end
    end
    if Defs and type(Defs.ServerTime) == "function" then
        local ok, t = pcall(Defs.ServerTime)
        if ok and type(t) == "number" and t > 0 then return t end
    end
    return (d and tonumber(d.now)) or os.time()
end

local function addConn(sig, fn)
    local c = sig:Connect(fn)
    table.insert(State.connections, c)
    return c
end

local function addThread(fn)
    local t = task.spawn(function()
        while State.alive do
            ensureHighIdentity()
            local ok, err = pcall(fn)
            if not ok then
                pushLog("ERR: " .. tostring(err):sub(1, 68), Color3.fromRGB(255, 110, 110))
                task.wait(2)
            end
        end
    end)
    table.insert(State.threads, t)
    return t
end

--// Hero & Pet Secret / Divine classification
local function isDivineHero(key)
    local c = Defs and Defs.Chars and Defs.Chars[key]
    return c ~= nil and c.divine == true
end

local function isSecretHero(key)
    local c = Defs and Defs.Chars and Defs.Chars[key]
    if not c or c.divine == true then return false end
    if type(Defs.IsSecret) == "function" then return Defs.IsSecret(key) == true end
    return c.born == true
end

local function heroName(key)
    local c = Defs and Defs.Chars and Defs.Chars[key]
    return (c and c.name) or tostring(key)
end

local function isDivinePet(key)
    local p = Pets and Pets.Defs and Pets.Defs[key]
    return p ~= nil and p.rarity == (Pets.DIVINE or 6)
end

local function isSecretPet(key)
    local p = Pets and Pets.Defs and Pets.Defs[key]
    return p ~= nil and p.rarity == (Pets.SECRET or 5)
end

local function petName(key)
    local p = Pets and Pets.Defs and Pets.Defs[key]
    return (p and p.name) or tostring(key)
end

local function refreshSecretDivineInventory(d)
    if type(d) ~= "table" then return end
    local secH, divH = 0, 0
    local secHList, divHList = {}, {}
    local owned = type(d.owned) == "table" and d.owned or {}
    local dupes = type(d.dupes) == "table" and d.dupes or {}

    if Defs and Defs.Chars then
        for key, def in pairs(Defs.Chars) do
            if not def.test then
                local isDiv = isDivineHero(key)
                local isSec = isSecretHero(key)
                if isDiv or isSec then
                    local cnt = (owned[key] ~= nil) and (1 + (tonumber(dupes[key]) or 0)) or 0
                    local stackCnt = 0
                    if Pets and type(Pets.SecretStack) == "function" then
                        local ok, sc = pcall(Pets.SecretStack, d, key)
                        if ok and type(sc) == "number" and sc > 0 then stackCnt = sc end
                    elseif Pets and Pets.SecretStacks and Pets.SecretStacks[key] then
                        stackCnt = tonumber(d[Pets.SecretStacks[key].field]) or 0
                    end
                    local total = cnt + stackCnt
                    if total > 0 then
                        local tag = string.format("%s x%d", def.name or key, total)
                        if stackCnt > 0 and cnt == 0 then
                            tag = tag .. " [Bag]"
                        elseif stackCnt > 0 then
                            tag = string.format("%s x%d (%d Bag)", def.name or key, total, stackCnt)
                        end
                        if isDiv then
                            divH += total
                            table.insert(divHList, tag)
                        else
                            secH += total
                            table.insert(secHList, tag)
                        end
                    end
                end
            end
        end
    end
    table.sort(secHList)
    table.sort(divHList)

    local secP, divP = 0, 0
    local secPMap, divPMap = {}, {}
    local petBag = type(d.petBag) == "table" and d.petBag or {}
    for _, item in pairs(petBag) do
        if type(item) == "table" and item.k then
            local k = item.k
            local shinyTag = (item.sh ~= nil) and " [Shiny]" or ""
            if isDivinePet(k) then
                divP += 1
                local nm = petName(k) .. shinyTag
                divPMap[nm] = (divPMap[nm] or 0) + 1
            elseif isSecretPet(k) then
                secP += 1
                local nm = petName(k) .. shinyTag
                secPMap[nm] = (secPMap[nm] or 0) + 1
            end
        end
    end

    local secPList, divPList = {}, {}
    for nm, c in pairs(secPMap) do table.insert(secPList, string.format("%s x%d", nm, c)) end
    for nm, c in pairs(divPMap) do table.insert(divPList, string.format("%s x%d", nm, c)) end
    table.sort(secPList)
    table.sort(divPList)

    State.ownedSecHero = secH
    State.ownedDivHero = divH
    State.ownedSecPet  = secP
    State.ownedDivPet  = divP
    State.secHeroNames = secHList
    State.divHeroNames = divHList
    State.secPetNames  = secPList
    State.divPetNames  = divPList
end

--====================================================================
--  SECTION 1: ULTRA-EXTREME MAP / CPU / RAM OPTIMIZER (5 FPS + 1GB)
--====================================================================
local function applyFpsCap()
    local cap = math.clamp(math.floor(tonumber(Config.FpsCap) or 5), 1, 240)
    if type(setfflag) == "function" then
        pcall(setfflag, "TaskSchedulerTargetFps", tostring(cap))
    elseif type(setfastflag) == "function" then
        pcall(setfastflag, "TaskSchedulerTargetFps", tostring(cap))
    end
    pcall(function()
        UserSettings():GetService("UserGameSettings").FramerateCap = cap
    end)
    if type(setfpscap) == "function" then
        pcall(setfpscap, cap)
    end
end

local function muteAllAudio()
    pcall(function()
        if AudioMod and type(AudioMod.SetLevels) == "function" then AudioMod.SetLevels(0, 0) end
        if AudioMod and type(AudioMod.Stop) == "function" then AudioMod.Stop() end
    end)
    pcall(function()
        local audioFolder = ReplicatedStorage:FindFirstChild("Audio")
        if audioFolder then
            for _, s in ipairs(audioFolder:GetDescendants()) do
                if s:IsA("Sound") then
                    s.Volume = 0
                    s:Stop()
                end
            end
        end
        for _, s in ipairs(SoundService:GetDescendants()) do
            if s:IsA("Sound") then
                s.Volume = 0
                s:Stop()
            end
        end
    end)
end

local function applyServerLowFxSettings(d)
    if not RE_Setting then return end
    local opts = (type(d) == "table" and type(d.opts) == "table") and d.opts or {}
    local desired = {
        fx         = 1,
        shake      = false,
        flash      = false,
        nums       = false,
        cutin      = false,
        hideSummon = true,
        skipSummon = true,
        music      = 0,
        sfx        = 0,
        duels      = false,
        trades     = false,
        sbAuto     = Config.AutoSecretBoss,
        sbIgnore   = false,
        rushAuto   = Config.AutoBossRush,
    }
    for k, v in pairs(desired) do
        if opts[k] ~= v then
            fireRE(RE_Setting, "opt", { k, v })
            opts[k] = v
        end
    end
    if FXMod and type(FXMod.SetOpts) == "function" then
        pcall(FXMod.SetOpts, opts)
    end
    if type(d) == "table" then
        local maxSpd = (Defs and type(Defs.MaxSpeed) == "function") and Defs.MaxSpeed(d) or 2
        if (d.speed or 1) ~= maxSpd then fireRE(RE_Setting, "speed", maxSpd) end
        if d.auto ~= true then fireRE(RE_Setting, "auto", true) end
    end
    fireRE(RE_Setting, "hold", false)
end

local function setVisualGameLoopsEnabled(enable)
    if type(getconnections) ~= "function" then return end
    if enable then
        for _, c in ipairs(State.disabledGameConns) do
            pcall(function() c:Enable() end)
        end
        table.clear(State.disabledGameConns)
        State.disabledLoopsCount = 0
        return
    end

    for _, sig in ipairs({ RunService.RenderStepped, RunService.Heartbeat, RunService.Stepped }) do
        local okList, list = pcall(getconnections, sig)
        if okList and type(list) == "table" then
            for _, c in ipairs(list) do
                if c.Enabled then
                    local src = ""
                    pcall(function()
                        if c.Function and debug.info then
                            local s, l, n = debug.info(c.Function, "sln")
                            src = tostring(s) .. ":" .. tostring(l) .. "(" .. tostring(n) .. ")"
                        end
                    end)
                    if src ~= "" then
                        for _, pat in ipairs(VISUAL_LOOP_PATTERNS) do
                            if string.find(src, pat) then
                                local okD = pcall(function() c:Disable() end)
                                if okD then
                                    table.insert(State.disabledGameConns, c)
                                end
                                break
                            end
                        end
                    end
                end
            end
        end
    end
    State.disabledLoopsCount = #State.disabledGameConns
end

local function setGameMapVisibility(optimize)
    -- 1. 3D viewport rendering OFF (100% 2D UI game -> zero 3D GPU/CPU cost)
    pcall(function() RunService:Set3dRenderingEnabled(not optimize) end)

    -- 2. Strip Lighting, Terrain, Camera, CoreGui & Chat rendering completely in Ultra mode
    if optimize then
        pcall(function()
            Lighting.GlobalShadows = false
            Lighting.FogEnd = 1e9
            Lighting.Brightness = 0
            Lighting.EnvironmentDiffuseScale = 0
            Lighting.EnvironmentSpecularScale = 0
            for _, eff in ipairs(Lighting:GetChildren()) do
                if eff:IsA("PostEffect") or eff:IsA("Atmosphere") or eff:IsA("Sky") or eff:IsA("Clouds") then
                    eff:Destroy()
                end
            end
        end)
        pcall(function()
            local terrain = workspace:FindFirstChildOfClass("Terrain")
            if terrain then
                terrain:Clear()
                terrain.WaterWaveSize = 0
                terrain.WaterWaveSpeed = 0
                terrain.WaterReflectance = 0
                terrain.WaterTransparency = 1
                terrain.Decoration = false
            end
        end)
        pcall(function()
            local cam = workspace.CurrentCamera
            if cam then cam.CameraType = Enum.CameraType.Scriptable end
        end)
        pcall(function()
            settings().Rendering.QualityLevel = Enum.QualityLevel.Level01
        end)
        pcall(function()
            StarterGui:SetCoreGuiEnabled(Enum.CoreGuiType.All, false)
        end)
        if TextChatService then
            pcall(function()
                local cw = TextChatService:FindFirstChild("ChatWindowConfiguration")
                if cw then cw.Enabled = false end
                local ci = TextChatService:FindFirstChild("ChatInputBarConfiguration")
                if ci then ci.Enabled = false end
            end)
        end
    else
        pcall(function() StarterGui:SetCoreGuiEnabled(Enum.CoreGuiType.Chat, true) end)
        if TextChatService then
            pcall(function()
                local cw = TextChatService:FindFirstChild("ChatWindowConfiguration")
                if cw then cw.Enabled = true end
                local ci = TextChatService:FindFirstChild("ChatInputBarConfiguration")
                if ci then ci.Enabled = true end
            end)
        end
    end

    -- 3. Detach ALL 5,425 RollBrawl GUI instances from Roblox UI compositor via ScreenGui.Enabled = false!
    local pgui = LP:FindFirstChild("PlayerGui")
    local rb = pgui and pgui:FindFirstChild("RollBrawl")
    if rb and rb:IsA("ScreenGui") then
        rb.Enabled = not (optimize and Config.BlackOverlay)
        for _, layerName in ipairs({ "Stage", "CutLayer", "World" }) do
            local f = rb:FindFirstChild(layerName)
            if f and f:IsA("GuiObject") then
                f.Visible = not optimize
            end
        end
        local backdrop = rb:FindFirstChild("Backdrop")
        if backdrop and backdrop:IsA("GuiObject") then
            backdrop.Visible = not (optimize and Config.BlackOverlay)
        end
        local hud = rb:FindFirstChild("HUD")
        if hud and hud:IsA("GuiObject") then
            hud.Visible = not (optimize and Config.BlackOverlay)
        end
    end

    -- 4. Disable Field sprite animator & pure-visual game loops
    if FieldMod then
        pcall(function()
            FieldMod.Lively = not optimize
            FieldMod.AnimFps = optimize and 1 or 12
        end)
    end
    setVisualGameLoopsEnabled(not optimize)
end

local function installEngineHooks()
    if SyncMod and not State.origSyncSkip then
        State.origSyncSkip  = SyncMod.Skip
        State.origSyncStall = SyncMod.STALL
        SyncMod.STALL = 25
        SyncMod.Skip = function(evt, payload, now)
            if Config.UltraMapOpt and (DROP_VISUAL_EVENTS[evt] or (SyncMod.ANIM and SyncMod.ANIM[evt])) then
                return true
            end
            return State.origSyncSkip(evt, payload, now)
        end
    end

    if MovesMod then
        for _, fnName in ipairs({ "Attack", "Special", "Transform" }) do
            if type(MovesMod[fnName]) == "function" and not State.origMoves[fnName] then
                State.origMoves[fnName] = MovesMod[fnName]
                MovesMod[fnName] = function(...)
                    if Config.UltraMapOpt then return end
                    return State.origMoves[fnName](...)
                end
            end
        end
    end

    if BattleAudio and not State.origBattleAudio then
        State.origBattleAudio = BattleAudio.Event
        BattleAudio.Event = function(...)
            if Config.UltraMapOpt then return end
            return State.origBattleAudio(...)
        end
    end

    if AudioMod and not State.origAudioPlay then
        State.origAudioPlay  = AudioMod.Play
        State.origAudioMusic = AudioMod.Music
        AudioMod.Play = function(...)
            if Config.UltraMapOpt then return end
            return State.origAudioPlay(...)
        end
        AudioMod.Music = function(...)
            if Config.UltraMapOpt then return end
            return State.origAudioMusic(...)
        end
    end

    if FXMod then
        for _, fnName in ipairs({ "Bits", "Blend", "Beam", "Ring", "Flash", "Shake", "Fly", "Text", "PxAnim", "Dim", "Tint" }) do
            if type(FXMod[fnName]) == "function" and not State.origFX[fnName] then
                State.origFX[fnName] = FXMod[fnName]
                FXMod[fnName] = function(...)
                    if Config.UltraMapOpt then return nil end
                    return State.origFX[fnName](...)
                end
            end
        end
    end

    if PetView and type(PetView.Event) == "function" and not State.origPetViewEvent then
        State.origPetViewEvent = PetView.Event
        PetView.Event = function(...)
            if Config.UltraMapOpt then return end
            return State.origPetViewEvent(...)
        end
    end

    if ItemFX and type(ItemFX.Event) == "function" and not State.origItemFXEvent then
        State.origItemFXEvent = ItemFX.Event
        ItemFX.Event = function(...)
            if Config.UltraMapOpt then return end
            return State.origItemFXEvent(...)
        end
    end

    -- Prevent game's built-in 18.5-min AFK Teleport rejoin from unloading Kaitun during 24/7 AFK runs
    if Defs and type(Defs.AfkDue) == "function" and not State.origAfkDue then
        State.origAfkDue = Defs.AfkDue
        Defs.AfkDue = function(...)
            if Config.AutoAntiAfk then return false end
            return State.origAfkDue(...)
        end
    end
end

local function restoreEngineHooks()
    if SyncMod and State.origSyncSkip then
        SyncMod.Skip  = State.origSyncSkip
        SyncMod.STALL = State.origSyncStall or 1.5
    end
    if MovesMod then
        for fnName, orig in pairs(State.origMoves) do MovesMod[fnName] = orig end
    end
    if BattleAudio and State.origBattleAudio then BattleAudio.Event = State.origBattleAudio end
    if AudioMod and State.origAudioPlay then
        AudioMod.Play  = State.origAudioPlay
        AudioMod.Music = State.origAudioMusic
    end
    if FXMod then
        for fnName, orig in pairs(State.origFX) do FXMod[fnName] = orig end
    end
    if PetView and State.origPetViewEvent then PetView.Event = State.origPetViewEvent end
    if ItemFX and State.origItemFXEvent then ItemFX.Event = State.origItemFXEvent end
    if Defs and State.origAfkDue then Defs.AfkDue = State.origAfkDue end
    setGameMapVisibility(false)
    if type(setfflag) == "function" then pcall(setfflag, "TaskSchedulerTargetFps", "60") end
    pcall(function() UserSettings():GetService("UserGameSettings").FramerateCap = 60 end)
    pcall(function() if type(setfpscap) == "function" then setfpscap(60) end end)
end

local function sampleMemory()
    local totalMB = 0
    pcall(function() totalMB = Stats:GetTotalMemoryUsageMb() end)
    local luaMB = (gcinfo and gcinfo() or collectgarbage("count")) / 1024
    State.ramTotalMB = totalMB
    State.luaHeapMB  = luaMB
    return totalMB, luaMB
end

local function cleanMemory(reason)
    ensureHighIdentity()
    local beforeTotal, beforeLua = sampleMemory()

    if FXMod and type(FXMod.Kill) == "function" then pcall(FXMod.Kill) end
    if Config.UltraMapOpt then
        if FieldMod and type(FieldMod.Sweep) == "function" then pcall(FieldMod.Sweep) end
        if FieldMod and type(FieldMod.Clear) == "function" then pcall(FieldMod.Clear) end
        if PetView and type(PetView.Clear) == "function" then pcall(PetView.Clear) end
    end

    local purged = 0
    pcall(function()
        local pgui = LP:FindFirstChild("PlayerGui")
        local rb = pgui and pgui:FindFirstChild("RollBrawl")
        if rb then
            local cut = rb:FindFirstChild("CutLayer")
            if cut then
                for _, ch in ipairs(cut:GetChildren()) do
                    pcall(ch.Destroy, ch)
                    purged += 1
                end
            end
            local stage = rb:FindFirstChild("Stage")
            if stage and Config.UltraMapOpt then
                for _, ch in ipairs(stage:GetChildren()) do
                    if ch.Name == "FX" or ch.Name == "Bits" or ch.Name == "Pop" or ch.Name == "Toast" then
                        pcall(ch.Destroy, ch)
                        purged += 1
                    end
                end
            end
            local hud = rb:FindFirstChild("HUD")
            if hud then
                for _, ch in ipairs(hud:GetChildren()) do
                    if ch.Name == "Toast" or ch.Name == "Banner" or ch.Name == "Float" then
                        pcall(ch.Destroy, ch)
                        purged += 1
                    end
                end
            end
        end
    end)

    local nowClock = os.clock()
    for k, v in pairs(State.failedStages) do
        if nowClock - v.at > 600 then State.failedStages[k] = nil end
    end
    for k, v in pairs(State.nonThreeStarStages) do
        if nowClock - v.at > 600 then State.nonThreeStarStages[k] = nil end
    end

    task.wait()
    task.wait()

    if Config.UltraMapOpt then
        pcall(function() RunService:Set3dRenderingEnabled(false) end)
    end
    applyFpsCap()
    muteAllAudio()

    local afterTotal, afterLua = sampleMemory()
    State.ramCleanCount += 1
    local deltaTotal = beforeTotal - afterTotal
    State.lastRamDelta = string.format("%+.1fMB (Purged %d)", -deltaTotal, purged)
    pushLog(
        string.format("RAM Clean #%d (%s): %.0f -> %.0f MB | Lua %.1f -> %.1f MB",
            State.ramCleanCount, tostring(reason or "Auto"), beforeTotal, afterTotal, beforeLua, afterLua),
        Color3.fromRGB(100, 235, 255)
    )
end

--====================================================================
--  SECTION 2: CONTINUOUS LIVE CODE SYNC (BEEBOM PRIMARY + AUTO LEVEL)
--====================================================================
local NOISE_WORDS = {
    THE = true, AND = true, FOR = true, WITH = true, NEW = true, CODE = true,
    CODES = true, ACTIVE = true, EXPIRED = true, ROBLOX = true, LEVEL = true,
    REDEEM = true, FREE = true, GEMS = true, ORE = true, CREST = true,
    TOKENS = true, REQUIRES = true, REWARD = true, WORKING = true, COPY = true,
}

local function registerCode(codeStr, minLv)
    if type(codeStr) ~= "string" then return false end
    local clean = string.upper((string.gsub(codeStr, "[^%w]", "")))
    if #clean < 3 or #clean > 20 or NOISE_WORDS[clean] then return false end

    local existing = State.codeRegistry[clean]
    if existing then
        if minLv and minLv > existing.minLv and existing.status == "pending" then
            existing.minLv = minLv
        end
        return false
    end
    State.codeRegistry[clean] = {
        code = clean,
        minLv = tonumber(minLv) or 1,
        status = "pending",
        lastTry = 0,
    }
    return true
end

local function loadCustomCodeFile()
    if type(isfile) ~= "function" or type(readfile) ~= "function" then return end
    if not isfile(Config.CodeCustomFile) then
        if type(writefile) == "function" then
            pcall(writefile, Config.CodeCustomFile,
                "# Cat Hub Anime Pixel Codes (Format: CODE or CODE:MIN_LEVEL)\n"
                .. "# Auto-synced live from Beebom every 15 min.\n"
                .. "60KCCU:15\n50KCCU:30\n100KCCU:40\n150KCCU:50\n200KCCU:50\n310KCCU:55\n")
        end
        return
    end
    local ok, content = pcall(readfile, Config.CodeCustomFile)
    if not ok or type(content) ~= "string" then return end
    for line in string.gmatch(content, "[^\r\n]+") do
        local trimmed = line:match("^%s*(.-)%s*$")
        if trimmed ~= "" and trimmed:sub(1, 1) ~= "#" then
            local c, lv = trimmed:match("^([%w]+)%s*[:=,%s]%s*(%d+)")
            if c then registerCode(c, tonumber(lv))
            else
                local onlyCode = trimmed:match("^([%w]+)$")
                if onlyCode then registerCode(onlyCode, 1) end
            end
        end
    end
end

local function parseCodesFromHtml(body, sourceName)
    local lowBody = string.lower(body)
    local expIdx = string.find(lowBody, "expired%s+anime%s+pixel")
        or string.find(lowBody, "expired%s+codes")
    local active = (expIdx and expIdx > 500) and string.sub(body, 1, expIdx) or body

    local totalFound, newlyAdded = 0, 0
    for li in string.gmatch(active, "<li[^>]*>(.-)</li>") do
        -- Beebom uses data-copy-text="CODE" inside copy-code-list buttons; generic fallback uses <strong>CODE</strong>
        local code = li:match('data%-copy%-text="([%w]+)"')
        if not code and (sourceName ~= "Beebom" or li:find("copy%-code%-list")) then
            code = li:match("<strong[^>]*>%s*([%w]+)%s*</strong>") or li:match("<b[^>]*>%s*([%w]+)%s*</b>")
        end
        if code and #code >= 4 and #code <= 20 then
            local lowLi = string.lower(li)
            local reqLv = tonumber(lowLi:match("requires?%s+level%s*(%d+)"))
                or tonumber(lowLi:match("level%s*(%d+)"))
                or tonumber(lowLi:match("lvl?%.?%s*(%d+)"))
                or 1
            totalFound += 1
            if registerCode(code, reqLv) then newlyAdded += 1 end
        end
    end
    return totalFound, newlyAdded
end

local function sendDiscordDrop(name, rarity, kind)
    local hook = tostring(Config.DiscordWebhook or "")
    if not hook:find("^https://discord") then return end
    local httpFn = request or http_request or (http and http.request) or (syn and syn.request)
    if type(httpFn) ~= "function" then return end
    local isDiv = (rarity == "Divine")
    task.spawn(function()
        pcall(httpFn, {
            Url = hook,
            Method = "POST",
            Headers = { ["Content-Type"] = "application/json" },
            Body = HttpService:JSONEncode({
                content = isDiv and "@here" or nil,
                embeds = { {
                    title = string.format("%s %s PULLED!", rarity:upper(), kind:upper()),
                    color = isDiv and 16765286 or 12616956,
                    description = string.format("**Account:** `%s`\n**Unit:** **%s** (%s %s)", LP.Name, tostring(name), rarity, kind),
                } },
            }),
        })
    end)
end

local function listHasVal(tbl, val)
    if type(tbl) ~= "table" then return false end
    for _, v in ipairs(tbl) do if v == val then return true end end
    return false
end

local function getReceiverList()
    local raw = tostring(Config.TradeReceiver or "")
    local out = {}
    for tok in raw:gmatch("[^,%s;]+") do
        if tok ~= "" then table.insert(out, tok) end
    end
    return out
end

local function isTradeReceiver()
    if not Config.AutoTrade then return false end
    local me = string.lower(LP.Name)
    for _, nm in ipairs(getReceiverList()) do
        if string.lower(nm) == me then return true end
    end
    return false
end

local function isTradeSender()
    return Config.AutoTrade == true and #getReceiverList() > 0 and not isTradeReceiver()
end

local function tradeGearRarityWanted(r)
    if r >= 8 then return listHasVal(Config.TradeGearRarities, "Divine") end
    if r == 7 then return listHasVal(Config.TradeGearRarities, "Secret") end
    if r == 6 then return listHasVal(Config.TradeGearRarities, "Limited") end
    if r == 5 then return listHasVal(Config.TradeGearRarities, "Mythic") end
    return false
end

local function syncCodesOnline()
    State.lastCodeSyncAt = os.clock()
    for _, item in ipairs(SEED_CODES) do registerCode(item.code, item.minLv) end
    -- Register comma-separated Config.ExtraCodes (supports CODE or CODE:LV)
    local extraRaw = tostring(Config.ExtraCodes or "")
    if extraRaw ~= "" then
        for tok in extraRaw:gmatch("[^,%s;]+") do
            local c, lv = tok:match("^([%w_%-]+):(%d+)$")
            if c then registerCode(c, tonumber(lv) or 1) else registerCode(tok, 1) end
        end
    end
    loadCustomCodeFile()

    local httpFn = request or http_request or (http and http.request) or (syn and syn.request)
    if type(httpFn) ~= "function" then
        State.codeSyncStatus = "Local Seed"
        return
    end

    for _, src in ipairs(Config.CodeSources) do
        local ok, res = pcall(httpFn, {
            Url = src.url,
            Method = "GET",
            Headers = {
                ["User-Agent"] = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/126.0.0.0 Safari/537.36",
                ["Accept"] = "text/html,application/xhtml+xml",
            },
        })
        if ok and type(res) == "table" and res.StatusCode == 200 and type(res.Body) == "string" then
            local found, added = parseCodesFromHtml(res.Body, src.name)
            if found > 0 then
                State.codeSyncStatus = string.format("%s Live (%d)", src.name, found)
                pushLog(string.format("Synced %d codes from %s (+%d new)", found, src.name, added), Color3.fromRGB(115, 245, 195))
                return
            end
        end
    end
    State.codeSyncStatus = "Local Fallback"
end

local function stepAutoCodes(d)
    if not Config.AutoCodes or not RF_Code or not d then return end
    if os.clock() - State.lastCodeCallAt < 3.2 then return end -- Server rate-limit safety

    local lv = tonumber(d.level) or 1
    local candidate = nil
    for _, entry in pairs(State.codeRegistry) do
        if entry.status == "pending" and lv >= entry.minLv and (os.clock() - entry.lastTry >= 15) then
            if not candidate or entry.minLv < candidate.minLv then
                candidate = entry
            end
        end
    end
    if not candidate then return end

    candidate.lastTry = os.clock()
    State.lastCodeCallAt = os.clock()

    local res = invokeRF(RF_Code, candidate.code)
    if not res then return end

    if res.ok then
        candidate.status = "redeemed"
        State.codesRedeemedCount += 1
        pushLog("REDEEMED CODE: " .. candidate.code .. "!", Color3.fromRGB(255, 220, 75))
        return
    end

    local msg = string.lower(tostring(res.msg or ""))
    local reqLv = tonumber(msg:match("level%s+(%d+)")) or tonumber(msg:match("lv%.?%s*(%d+)"))
    if reqLv then
        candidate.minLv = math.max(candidate.minLv, reqLv)
        candidate.status = "pending"
        pushLog(string.format("Code %s queued -> auto at Lv %d", candidate.code, candidate.minLv), Color3.fromRGB(170, 200, 255))
        return
    end

    if msg:find("slow down") or msg:find("try again") or msg:find("wait") then
        State.lastCodeCallAt = os.clock() + 3.0
        return
    end

    if msg:find("already") then
        candidate.status = "redeemed"
        State.codesRedeemedCount += 1
    else
        candidate.status = "dead"
    end
end

local function nextPendingCodeLabel(lv)
    local bestCode, bestLv = nil, math.huge
    for _, entry in pairs(State.codeRegistry) do
        if entry.status == "pending" and entry.minLv < bestLv then
            bestLv = entry.minLv
            bestCode = entry.code
        end
    end
    if bestCode then
        if lv >= bestLv then return "Ready: " .. bestCode end
        return string.format("Next: %s @Lv%d", bestCode, bestLv)
    end
    return "All Active Done"
end

--====================================================================
--  SECTION 3: GAME STATE & BATTLE EVENT LISTENERS
--====================================================================
local function detectModeFromPayload(p)
    if type(p) ~= "table" then return end
    if p.raid then State.mode = "raid"
    elseif p.duel then State.mode = "duel"
    elseif p.gboss then State.mode = "gboss"
    elseif p.arena then State.mode = "arena"
    elseif p.rush then State.mode = "rush"
    elseif p.story then State.mode = "story"
    elseif p.erush then State.mode = "erush"
    elseif p.dungeon then State.mode = "dungeon"
    elseif p.secret then State.mode = "secret"
    else State.mode = "infinite" end
    if tonumber(p.wave) then State.currentWave = tonumber(p.wave) end
end

local pickNextStoryStage -- forward declaration
local pickBestXpRepeatStage -- forward declaration
local autoEquipBestTeam -- forward declaration
local shouldLeaveStoryForBoss -- forward declaration

if RE_Battle then
    addConn(RE_Battle.OnClientEvent, function(evt, payload)
        if not State.alive then return end
        if evt == "state" then
            detectModeFromPayload(payload)
            if type(payload) == "table" and type(payload.story) == "table" and (payload.story.wave == 1 or State.stageStartAt == 0) then
                local dNow = getData()
                State.stageStartAt = os.clock()
                State.stageStartXp = (dNow and tonumber(dNow.xp)) or 0
                State.stageStartLv = (dNow and tonumber(dNow.level)) or 1
            end
        elseif evt == "wave" and type(payload) == "table" then
            if tonumber(payload.wave) then State.currentWave = tonumber(payload.wave) end
        elseif evt == "secret" and Config.Enabled and Config.AutoSecretBoss then
            task.spawn(function()
                task.wait(0.25)
                local res = invokeRF(RF_Secret, "fight")
                if res and res.ok then
                    State.mode = "secret"
                    pushLog("Secret Boss -> Auto Fighting!", Color3.fromRGB(70, 255, 175))
                end
            end)
        elseif evt == "secretend" then
            State.mode = "infinite"
        elseif evt == "storyend" and type(payload) == "table" then
            if payload.win == false then
                local diff = (Story and Story.DiffId) and Story.DiffId(payload.diff) or (payload.diff or 1)
                State.failedStages[tostring(diff) .. "_" .. tostring(payload.stage)] = {
                    at = os.clock(),
                    power = State.cachedTeamPower,
                }
                task.delay(0.35, function()
                    local d = getData()
                    -- If RushLv55 is active (< Lv 55), drop straight into safe XP Repeat stage instead of slow Wave 1 Infinite!
                    if Config.Enabled and Config.AutoStory and Config.RushLv55 and d and (tonumber(d.level) or 1) < 55 then
                        local rs, rd = pickBestXpRepeatStage(d)
                        if rs then
                            State.storySubMode = "repeat"
                            fireRE(RE_Setting, "storyAuto", "repeat")
                            local rRes = invokeRF(RF_Story, "start", rs, rd)
                            if rRes and rRes.ok then
                                State.mode = "story"
                                pushLog(string.format("Rush Lv55 -> Repeat Stage %d (D%d)", rs, rd), Color3.fromRGB(130, 235, 255))
                                return
                            end
                        end
                    end
                    invokeRF(RF_Story, "leave")
                    State.mode = "infinite"
                end)
            else
                local curDiff = (Story and Story.DiffId) and Story.DiffId(payload.diff) or (payload.diff or 1)
                if State.stageStartAt > 0 and payload.stage then
                    local elapsed = os.clock() - State.stageStartAt
                    if elapsed >= 5 and elapsed <= 120 then
                        local dNow = getData()
                        if dNow then
                            local xpG = (tonumber(dNow.xp) or 0) - State.stageStartXp
                            local lv1 = tonumber(dNow.level) or State.stageStartLv
                            if lv1 > State.stageStartLv and Meta and type(Meta.XpToNext) == "function" then
                                for l = State.stageStartLv, lv1 - 1 do
                                    xpG += (select(2, pcall(Meta.XpToNext, l)) or 0)
                                end
                            end
                            if xpG > 0 then
                                local sKey = tostring(curDiff) .. "_" .. tostring(payload.stage)
                                local xpPerSec = xpG / (elapsed + 0.8)
                                local prev = State.stagePerf[sKey]
                                State.stagePerf[sKey] = {
                                    xpPerSec = prev and (prev.xpPerSec * 0.4 + xpPerSec * 0.6) or xpPerSec,
                                    power = State.cachedTeamPower,
                                    at = os.clock(),
                                }
                            end
                        end
                    end
                    State.stageStartAt = 0
                end
                if curDiff == 1 and tonumber(payload.stars) and tonumber(payload.stars) < 3 and payload.stage then
                    State.nonThreeStarStages[tostring(curDiff) .. "_" .. tostring(payload.stage)] = {
                        at = os.clock(),
                        power = State.cachedTeamPower,
                    }
                end
                if (payload.eggs or 0) > 0 then
                    pushLog("Story 3-Star Map Bonus: +" .. tostring(payload.eggs) .. " PET EGG!", Color3.fromRGB(255, 215, 70))
                end
                if Config.Enabled and Config.AutoStory and Story then
                    task.delay(0.25, function()
                        local d = getData()
                        if not d then return end
                        -- Apply any pending stronger team swap cleanly between stages!
                        if State.pendingTeamSwap then
                            State.pendingTeamSwap = false
                            autoEquipBestTeam(d, false, true)
                        end

                        -- If Boss Rush (Beast Egg) or World Boss is ready, hop out cleanly so Thread 2 claims it!
                        if State.storySubMode == "repeat" and shouldLeaveStoryForBoss(d) then
                            invokeRF(RF_Story, "leave")
                            State.mode = "infinite"
                            pushLog("Leaving Story Repeat -> Boss Rush / World Boss Ready!", Color3.fromRGB(255, 175, 70))
                            return
                        end

                        local ns, nd = pickNextStoryStage(d)

                        if State.storySubMode == "repeat" then
                            -- If we grew strong enough to push a new stage (or hit Lv 55!), switch out of repeat!
                            if ns then
                                State.storySubMode = "push"
                                fireRE(RE_Setting, "storyAuto", true)
                                invokeRF(RF_Story, "start", ns, nd)
                                pushLog(string.format("Story Push -> Stage %d (D%d)", ns, nd), Color3.fromRGB(140, 235, 160))
                            elseif not Config.RushLv55 or (tonumber(d.level) or 1) >= 55 then
                                invokeRF(RF_Story, "leave")
                                State.mode = "infinite"
                                pushLog("Lv 55 Reached -> Switching to Endgame Infinite!", Color3.fromRGB(255, 215, 70))
                            else
                                -- Instant restart (skips 5s Story.AutoDelay -> +20-30% XP/hr & Gems/hr + auto-steps up to higher stage!)
                                local rs, rd = pickBestXpRepeatStage(d)
                                if rs then
                                    invokeRF(RF_Story, "start", rs, rd)
                                end
                            end
                            return
                        end

                        -- Push mode: ALWAYS call start(ns, nd) immediately to skip 5s AutoDelay & never walk into an unbeatable wall!
                        if ns then
                            invokeRF(RF_Story, "start", ns, nd)
                        else
                            if Config.RushLv55 and (tonumber(d.level) or 1) < 55 then
                                local rs, rd = pickBestXpRepeatStage(d)
                                if rs then
                                    State.storySubMode = "repeat"
                                    fireRE(RE_Setting, "storyAuto", "repeat")
                                    invokeRF(RF_Story, "start", rs, rd)
                                    pushLog(string.format("Rush Lv55 -> Repeat Boss/XP Stage %d (D%d)", rs, rd), Color3.fromRGB(130, 235, 255))
                                    return
                                end
                            end
                            invokeRF(RF_Story, "leave")
                            State.mode = "infinite"
                        end
                    end)
                end
            end
        elseif evt == "raidend" and type(payload) == "table" then
            if payload.win == false then
                local bKey = State.currentRaidBoss or "raid_gun"
                local diff = State.currentRaidDiff or 1
                State.failedRaids[bKey .. "_" .. tostring(diff)] = { at = os.clock(), power = State.cachedTeamPower }
                pushLog(string.format("Raid %s (D%d) failed -> rotating/backing off 15m", bKey, diff), Color3.fromRGB(255, 130, 120))
            else
                State.raidRotateIdx = (State.raidRotateIdx % #RAID_BOSS_LIST) + 1
            end
            task.delay(0.35, function()
                fireRE(RE_Setting, "raidAuto", false)
                invokeRF(RF_Raid, "back")
                invokeRF(RF_Raid, "leave")
                State.mode = "infinite"
                State.currentRaidDiff = 0
            end)
        elseif evt == "rushwin" and type(payload) == "table" then
            -- Smart Boss Rush Auto-Bank: continue ONLY if team power clears next beast, else quit & bank 100% Gems!
            local step = tonumber(payload.step) or (State.rushStep + 1)
            State.rushStep = step
            local nextStep = step + 1
            local nextRec = RUSH_BEAST_REC[nextStep]
            local tp = State.cachedTeamPower
            local blocked = (State.rushFailStep > 0 and nextStep >= State.rushFailStep and tp < State.rushFailPower * 1.10)
            local canBeatNext = (nextRec ~= nil) and (not blocked) and (tp >= nextRec * 0.96)
            task.delay(0.30, function()
                if canBeatNext then
                    invokeRF(RF_Rush, "continue")
                else
                    invokeRF(RF_Rush, "quit")
                    pushLog(string.format("Boss Rush Auto-Banked 100%% Gems safely after beast #%d!", step), Color3.fromRGB(255, 210, 85))
                end
            end)
        elseif evt == "rushend" and type(payload) == "table" then
            if not payload.win and not payload.cleared then
                State.lastBossRushFail = os.clock()
                State.rushFailStep = math.max(1, (State.rushStep or 0) + 1)
                State.rushFailPower = State.cachedTeamPower
            else
                State.rushFailStep = 0
                pushLog("Boss Rush Cleared -> BEAST EGG Earned!", Color3.fromRGB(255, 145, 70))
            end
            State.rushStep = 0
            task.delay(0.4, function()
                invokeRF(RF_Rush, "leave")
                State.mode = "infinite"
            end)
        elseif evt == "erushend" then
            task.delay(0.4, function()
                invokeRF(RF_Elem, "leave")
                State.mode = "infinite"
            end)
        elseif evt == "gbossend" then
            task.delay(0.35, function()
                -- Chain all 3 daily Guild Boss fights back-to-back!
                local againRes = (Config.AutoGuild and not State.tradeBusy and RF_Guild) and invokeRF(RF_Guild, "bossagain") or nil
                if againRes and againRes.ok then return end
                invokeRF(RF_Guild, "bossquit")
                State.mode = "infinite"
            end)
        elseif evt == "rvoffer" and Config.Enabled then
            task.delay(0.25, function() invokeRF(RF_Revive, "giveup") end)
        elseif evt == "eggdrop" then
            pushLog("Wave Dropped a PET EGG!", Color3.fromRGB(95, 255, 175))
        end
    end)
end

if RE_Data then
    addConn(RE_Data.OnClientEvent, function(d)
        if not State.alive or type(d) ~= "table" then return end
        local g = tonumber(d.gems) or 0
        if State.startGems == nil then
            State.startGems = g
            State.lastGems = g
        else
            if g > (State.lastGems or g) then State.totalGemsEarned += (g - State.lastGems) end
            State.lastGems = g
        end
        if tonumber(d.wave) then State.currentWave = tonumber(d.wave) end
        refreshSecretDivineInventory(d)
    end)
end

--====================================================================
--  SECTION 4: KAITUN AUTO A-Z CORE ENGINE
--====================================================================
local function refreshTeamPower(d)
    if Meta and type(Meta.TeamPower) == "function" and d then
        local ok, tp = asGameThread(Meta.TeamPower, d)
        if ok and type(tp) == "number" then
            State.cachedTeamPower = tp
        end
    end
    if Meta and type(Meta.FighterStats) == "function" and d and type(d.team) == "table" then
        local dpsSum = 0
        for _, hk in ipairs(d.team) do
            local okF, fs = asGameThread(Meta.FighterStats, d, hk)
            if okF and type(fs) == "table" and tonumber(fs.atk) and tonumber(fs.interval) and fs.interval > 0 then
                local crit = tonumber(fs.crit) or 0.05
                local cMult = tonumber(fs.critMult) or 1.5
                dpsSum += (fs.atk * (1 + crit * (cMult - 1)) / fs.interval)
            end
        end
        if dpsSum > 0 then State.cachedTeamDps = dpsSum end
    end
    return State.cachedTeamPower
end

--// 4.1 Best 4-Hero Team Builder (Real Balance.Power DPS with Attack Interval + Gradual 1-at-a-Time Carry Swap)
local function computeHeroPotential(d, key, refLv)
    local def = Defs and Defs.Chars and Defs.Chars[key]
    if not def or def.test then return -1, "dps" end
    local stars = (type(d.owned) == "table" and tonumber(d.owned[key])) or 0
    local evo = (type(d.evo) == "table" and d.evo[key] == true)
    local okS, hp, atk = false, 0, 0
    if Defs and type(Defs.Stats) == "function" then
        okS, hp, atk = pcall(Defs.Stats, key, refLv, evo)
    end
    hp = (okS and tonumber(hp)) or ((def.hp or 500) * (1 + refLv * 0.08))
    atk = (okS and tonumber(atk)) or ((def.atk or 50) * (1 + refLv * 0.08))
    local gradeMult = 1 + math.clamp(math.floor(stars), 0, 5) * ((Balance and Balance.GradeStep) or 0.08)
    hp = hp * gradeMult
    atk = atk * gradeMult
    local interval = tonumber(def.spd or def.interval) or ((Balance and Balance.Interval) or 1.5)
    if interval <= 0.2 then interval = 1.5 end
    local realDps = atk / interval

    local rarityBoost = 1.0
    if isDivineHero(key) then rarityBoost = 2.25
    elseif isSecretHero(key) then rarityBoost = 1.80
    elseif (def.rarity or 1) >= 4 then rarityBoost = 1.40
    elseif (def.rarity or 1) == 3 then rarityBoost = 1.18
    elseif (def.rarity or 1) == 2 then rarityBoost = 1.02
    else rarityBoost = 0.90 end

    local role = def.role or def.class or "dps"
    -- Pure high-DPS frontline/ranged weighting for fastest Wave/Story clear speed
    local roleMult = (role == "dps" or role == "ranged" or role == "fighter") and 1.10 or (role == "tank" and 0.98 or 0.88)
    return (hp * 0.14 + realDps * 6.5) * rarityBoost * roleMult, role
end

autoEquipBestTeam = function(d, forceNow, allowInStory)
    if not d or type(d.owned) ~= "table" or not RE_SetTeam then return false end
    local canCommitNow = forceNow or State.mode == "infinite" or (allowInStory == true and State.mode == "story")
    if not canCommitNow and State.mode ~= "story" then return false end

    local awayMap = {}
    if Tavern and type(Tavern.AllSent) == "function" then
        local ok, sent = pcall(Tavern.AllSent, d)
        if ok and type(sent) == "table" then awayMap = sent end
    end

    local lvs = type(d.lv) == "table" and d.lv or {}
    local curTeam = type(d.team) == "table" and d.team or {}
    local maxSize = (Defs and Defs.TeamSize) or 4

    -- Compute reference level from current active team's top leveled heroes
    local lvSum, lvCount, curUnderleveled = 0, 0, 0
    for _, k in ipairs(curTeam) do
        local lv = tonumber(lvs[k]) or 1
        lvSum += lv
        lvCount += 1
    end
    local refLv = lvCount > 0 and math.max(15, math.floor(lvSum / lvCount)) or 15
    for _, k in ipairs(curTeam) do
        if (tonumber(lvs[k]) or 1) < math.floor(refLv * 0.6) then
            curUnderleveled += 1
        end
    end

    local pool = {}
    for key in pairs(d.owned) do
        if not awayMap[key] and Defs and Defs.Chars and Defs.Chars[key] and not Defs.Chars[key].test then
            local sc, role = computeHeroPotential(d, key, refLv)
            if sc > 0 then
                table.insert(pool, { key = key, score = sc, role = role, lv = tonumber(lvs[key]) or 1 })
            end
        end
    end
    if #pool == 0 then return false end

    table.sort(pool, function(a, b)
        if math.abs(a.score - b.score) < 1 then
            if a.lv ~= b.lv then return a.lv > b.lv end
            return a.key < b.key
        end
        return a.score > b.score
    end)

    -- Ideal top-4 team by normalized potential
    local ideal = {}
    for i = 1, math.min(maxSize, #pool) do ideal[i] = pool[i] end

    local chosen = {}
    if forceNow or #curTeam < maxSize or refLv <= 12 then
        chosen = ideal
    else
        -- Gradual 1-at-a-time swap for under-leveled upgrades so 3 strong heroes always carry with zero speed drop!
        local inCur = {}
        local curEntries = {}
        for _, k in ipairs(curTeam) do
            if d.owned[k] ~= nil and not awayMap[k] then
                inCur[k] = true
                local sc, role = computeHeroPotential(d, k, refLv)
                table.insert(curEntries, { key = k, score = sc, role = role, lv = tonumber(lvs[k]) or 1 })
            end
        end
        table.sort(curEntries, function(a, b) return a.score > b.score end)

        -- Find best bench upgrade that beats our weakest current team member by >= 10%
        local weakest = curEntries[#curEntries]
        local upgradeCand = nil
        for _, cand in ipairs(ideal) do
            if not inCur[cand.key] and weakest and cand.score >= weakest.score * 1.10 then
                local isLowLv = cand.lv < math.floor(refLv * 0.6)
                if not isLowLv or curUnderleveled == 0 then
                    upgradeCand = cand
                    break
                end
            end
        end

        if upgradeCand then
            for i = 1, #curEntries - 1 do table.insert(chosen, curEntries[i]) end
            table.insert(chosen, upgradeCand)
        else
            chosen = curEntries
        end
    end

    local function frontWeight(role)
        if role == "tank" then return 3
        elseif role == "fighter" then return 2
        elseif role == "dps" then return 1
        else return 0 end
    end
    table.sort(chosen, function(a, b)
        local fa, fb = frontWeight(a.role), frontWeight(b.role)
        if fa ~= fb then return fa > fb end
        return a.score > b.score
    end)

    local newTeam = {}
    for i, entry in ipairs(chosen) do newTeam[i] = entry.key end

    local curHash = table.concat(curTeam, ",")
    local newHash = table.concat(newTeam, ",")
    if newHash == curHash or newHash == "" then
        State.lastTeamHash = curHash
        State.pendingTeamSwap = false
        return false
    end

    -- If currently mid-Story stage, queue the swap so it executes cleanly right at storyend!
    if not canCommitNow then
        State.pendingTeamSwap = true
        return false
    end

    fireRE(RE_SetTeam, newTeam)
    d.team = table.clone(newTeam)
    State.lastTeamHash = newHash
    State.pendingTeamSwap = false
    pushLog("Auto Team Upgraded (" .. table.concat(newTeam, ", ") .. ")", Color3.fromRGB(130, 230, 150))
    return true
end

--// 4.2 Tutorial A-Z
local tutorialBusy = false
local function handleTutorial(d)
    if tutorialBusy or not d then return end
    local tut = tonumber(d.tut) or 0
    if tut >= 2 then return end
    tutorialBusy = true

    local ok, err = pcall(function()
        State.statusText = "Completing Tutorial..."
        if tut == 0 then
            local res = invokeRF(RF_Tutorial, "pull")
            if res and res.ok then
                pushLog("Tutorial Free x10 Summon Done!", Color3.fromRGB(255, 215, 75))
                if type(res.results) == "table" then
                    State.sessionRolls += #res.results
                    for _, pull in ipairs(res.results) do
                        if isDivineHero(pull.key) then
                            State.sessionDivHero += 1
                            pushLog("DIVINE HERO PULLED: " .. heroName(pull.key), Color3.fromRGB(255, 210, 70))
                        elseif isSecretHero(pull.key) then
                            State.sessionSecHero += 1
                            pushLog("SECRET HERO PULLED: " .. heroName(pull.key), Color3.fromRGB(70, 255, 170))
                        end
                    end
                end
                task.wait(0.8)
            else
                task.wait(1.5)
                return
            end
        end

        local d2 = getData() or d
        autoEquipBestTeam(d2, true)
        task.wait(0.4)

        local doneRes = invokeRF(RF_Tutorial, "done")
        if doneRes and doneRes.ok then
            pushLog("Tutorial Completed! +" .. tostring(doneRes.gems or 500) .. " Gems", Color3.fromRGB(100, 255, 140))
            if type(d2) == "table" then d2.tut = 2 end
        end

        pcall(function()
            local TutUI = safeReq(ClientFolder, "TutorialUI")
            if TutUI and type(TutUI.Skip) == "function" then TutUI.Skip() end
        end)
    end)
    if not ok then
        pushLog("Tutorial err: " .. tostring(err):sub(1, 60), Color3.fromRGB(255, 110, 110))
    end
    tutorialBusy = false
end

--// 4.3 Claim All Free Gifts, Quests, Fighter Index Milestones, Daily Missions, Daily, Offline, Group, Mail & Vouchers
local function runClaims(d)
    if not Config.AutoClaim then return end
    d = getData() or d
    if RF_Claim then
        -- 1. Fighter Index Collection Rewards & ALL 61 Milestones (Claim("all") does NOT claim Index Milestones!)
        if d and Meta and type(Meta.MilestoneProgress) == "function" then
            local msClaimedMap = type(d.ms) == "table" and d.ms or {}
            local seenMs = {}
            local totalMsClaimed, totalMsGems, totalMsEggs = 0, 0, 0
            local lists = { Meta.IndexRewards, Meta.Milestones }
            for _, list in ipairs(lists) do
                if type(list) == "table" then
                    for _, m in ipairs(list) do
                        if type(m) == "table" and m.id and not seenMs[m.id] and not msClaimedMap[m.id] then
                            seenMs[m.id] = true
                            local okP, prog = pcall(Meta.MilestoneProgress, d, m)
                            if okP and type(prog) == "number" and prog >= (tonumber(m.goal) or math.huge) then
                                local mr = invokeRF(RF_Claim, "milestone", m.id)
                                if mr and mr.ok then
                                    msClaimedMap[m.id] = true
                                    totalMsClaimed += 1
                                    totalMsGems += (tonumber(m.gems) or 0)
                                    totalMsEggs += (tonumber(m.eggs) or 0)
                                end
                                task.wait(0.10)
                            end
                        end
                    end
                end
            end
            if totalMsClaimed > 0 then
                pushLog(string.format("Claimed %d Index/Milestone(s)! +%s Gems +%d Eggs",
                    totalMsClaimed, fmtNum(totalMsGems), totalMsEggs), Color3.fromRGB(255, 220, 75))
            end
        end

        -- 2. Claim All Quests + individual Daily Missions + Daily / Bonus / Offline / Group
        local rAll = invokeRF(RF_Claim, "all")
        local rCnt = (rAll and rAll.ok and type(rAll.reward) == "table") and (tonumber(rAll.reward.count) or 0) or 0
        if rCnt > 0 or (rAll and rAll.ok and ((rAll.gems or 0) > 0 or (rAll.eggs or 0) > 0)) then
            pushLog(string.format("Claimed %d Quest / Milestone Reward(s)!", math.max(1, rCnt)), Color3.fromRGB(120, 240, 160))
        end
        if Meta and type(Meta.Missions) == "table" then
            for _, m in ipairs(Meta.Missions) do
                if type(m) == "table" and m.id then
                    invokeRF(RF_Claim, "mission", m.id)
                    task.wait(0.06)
                end
            end
        end
        task.wait(0.10)
        invokeRF(RF_Claim, "daily")
        task.wait(0.10)
        invokeRF(RF_Claim, "bonus")
        task.wait(0.10)
        invokeRF(RF_Claim, "offline")
        task.wait(0.10)
        invokeRF(RF_Claim, "group")
    end

    -- Auto claim Auction / Gift Mail items
    if d and RF_Auction and MailMod and type(MailMod.List) == "function" then
        local okM, mailList = pcall(MailMod.List, d)
        if okM and type(mailList) == "table" then
            for _, m in ipairs(mailList) do
                if type(m) == "table" and m.id then
                    local cr = invokeRF(RF_Auction, "claim", m.id)
                    if cr and cr.ok then
                        pushLog("Claimed Mail Gift!", Color3.fromRGB(255, 215, 90))
                    end
                    task.wait(0.15)
                end
            end
        end
    end

    -- Auto redeem any Free GamePass Vouchers in bag (if not already owned)
    if d and RF_Gift and Pets and Pets.VoucherStacks and Defs and type(Defs.HasPass) == "function" then
        for _, vch in ipairs(Pets.VoucherStacks) do
            if (tonumber(d[vch.field]) or 0) > 0 and not Defs.HasPass(d, vch.pass) then
                local gr = invokeRF(RF_Gift, "redeem", vch.key)
                if gr and gr.ok then
                    pushLog("Redeemed Free Voucher: " .. tostring(vch.name), Color3.fromRGB(255, 215, 70))
                end
            end
        end
    end
end

--// 4.4 Super-Fast Secret & Divine Hero Roll Engine
local function pickRollTier(d)
    local gems = tonumber(d.gems) or 0
    if Config.AutoOverflowTier then
        if gems >= 1500000 then return "diamond"
        elseif gems >= 500000 then return "gold" end
    end
    return Config.RollTier or "normal"
end

local function stepHeroRoll(d)
    if not Config.AutoRoll or not RF_Roll or not d then return end
    if (tonumber(d.tut) or 0) < 2 then return end
    if os.clock() - State.lastRollAt < State.nextRollDelay then return end

    local now = serverNow(d)
    local freeLeft = 1
    if Defs and type(Defs.FreeLeft) == "function" then
        local okF, fl = pcall(Defs.FreeLeft, d, now)
        if okF and type(fl) == "number" then freeLeft = fl end
    else
        freeLeft = ((tonumber(d.freeAt) or 0) + ((Defs and Defs.FreeEvery) or 86400)) - now
    end

    local featured = nil
    if BannerUI and type(BannerUI.FeaturedNow) == "function" then
        local ok, f = pcall(BannerUI.FeaturedNow)
        if ok then featured = f end
    end

    if freeLeft <= 0 then
        State.lastRollAt = os.clock()
        State.nextRollDelay = 1.35
        local freeRes = invokeRF(RF_Roll, 10, nil, "free", featured, nil)
        if freeRes and freeRes.ok and type(freeRes.results) == "table" then
            State.sessionRolls += #freeRes.results
            pushLog("Claimed FREE Daily x10 Summon!", Color3.fromRGB(100, 255, 170))
            for _, pull in ipairs(freeRes.results) do
                if isDivineHero(pull.key) then
                    State.sessionDivHero += 1
                    pushLog("!!! DIVINE HERO: " .. heroName(pull.key) .. " !!!", Color3.fromRGB(255, 215, 65))
                    sendDiscordDrop(heroName(pull.key), "Divine", "Hero")
                elseif isSecretHero(pull.key) then
                    State.sessionSecHero += 1
                    pushLog("!! SECRET HERO: " .. heroName(pull.key) .. " !!", Color3.fromRGB(70, 255, 175))
                    sendDiscordDrop(heroName(pull.key), "Secret", "Hero")
                end
            end
            refreshSecretDivineInventory(getData() or d)
        end
        return
    end

    local tierId = pickRollTier(d)
    local tierObj = (Defs and Defs.Tier) and Defs.Tier(tierId) or nil
    local unitCost = (tierObj and tierObj.cost) or (Defs and Defs.RollCost) or 100
    local availGems = (tonumber(d.gems) or 0) - (Config.ReserveGems or 0)

    local bigPulls = (Defs and Defs.BigPulls) or 50
    local count = 0
    if availGems >= unitCost * bigPulls then
        count = bigPulls
    elseif availGems >= unitCost * 10 then
        count = 10
    elseif availGems >= unitCost and tierId == "normal" and (tonumber(d.rolls) or 0) < 30 then
        count = 1
    else
        return
    end

    local tierArg = (tierId ~= "normal") and tierId or nil
    State.lastRollAt = os.clock()
    State.nextRollDelay = (count >= bigPulls) and 2.05 or 1.05

    local res = invokeRF(RF_Roll, count, nil, nil, featured, tierArg)
    if res and res.ok and type(res.results) == "table" then
        State.sessionRolls += #res.results
        local bestRar = 0
        for _, pull in ipairs(res.results) do
            local k = pull.key
            if isDivineHero(k) then
                State.sessionDivHero += 1
                pushLog("!!! DIVINE HERO: " .. heroName(k) .. " !!!", Color3.fromRGB(255, 215, 65))
                sendDiscordDrop(heroName(k), "Divine", "Hero")
            elseif isSecretHero(k) then
                State.sessionSecHero += 1
                pushLog("!! SECRET HERO: " .. heroName(k) .. " !!", Color3.fromRGB(70, 255, 175))
                sendDiscordDrop(heroName(k), "Secret", "Hero")
            else
                local def = Defs and Defs.Chars and Defs.Chars[k]
                if def and (def.rarity or 0) > bestRar then bestRar = def.rarity or 0 end
            end
        end
        if bestRar >= 4 then
            pushLog(string.format("Rolled x%d (%s) -> Hit Mythic!", count, tierId:upper()), Color3.fromRGB(255, 130, 175))
        end
        refreshSecretDivineInventory(getData() or d)
    elseif res and type(res.msg) == "string" and res.msg:lower():find("fast") then
        State.nextRollDelay = 2.35
    end
end

--// 4.5 Pets: Best Equip, Keep ONLY 1 Best Copy of Rare/Epic/Legendary/Mythic (Keep ALL Secret/Divine!), Silent Hatch
local function petScore(item)
    if type(item) ~= "table" or not item.k then return -1 end
    local def = Pets and Pets.Defs and Pets.Defs[item.k]
    if not def then return -1 end
    local r = tonumber(def.rarity) or 1
    local stars = tonumber(item.st) or 0
    local shiny = (item.sh ~= nil) and 1.15 or 1.0
    local qual = 0.5
    if Pets and type(Pets.Quality) == "function" then
        local ok, q = pcall(Pets.Quality, item.k, item.s)
        if ok and type(q) == "number" then qual = q end
    end
    local rWeight = ({ 10, 40, 160, 750, 5000, 25000 })[r] or (r * 100)
    return rWeight * (1 + stars * 0.12) * shiny * (0.85 + qual * 0.3)
end

local function managePets(d)
    if not d or not Pets or not RF_Pet then return end

    -- 1. Equip best pet FIRST (so stronger newly hatched copy replaces weaker equipped copy before selling)
    local bestId, bestSc = nil, -1
    local petBag = type(d.petBag) == "table" and d.petBag or {}
    for id, item in pairs(petBag) do
        local sc = petScore(item)
        if sc > bestSc then
            bestSc = sc
            bestId = id
        end
    end
    if bestId and bestId ~= d.petId then
        local curItem = petBag[d.petId]
        local curSc = curItem and petScore(curItem) or -1
        if bestSc > curSc + 0.001 then
            local eq = invokeRF(RF_Pet, "equip", bestId)
            if eq and eq.ok then
                d.petId = bestId
                pushLog("Equipped Best Pet: " .. petName(petBag[bestId].k), Color3.fromRGB(120, 235, 255))
            end
        end
    end

    -- 2. Keep ONLY 1 best copy per species for Rare..Mythic (protects Mythic pets if TradePetRarities includes Mythic!)
    --    Secret (5) & Divine (6) are NEVER sold. Uses fast bulk RF_Pet("sellmany", ids)!
    if Config.KeepOnlyOneLowPet then
        local keepMythicForTrade = isTradeSender() and listHasVal(Config.TradePetRarities, "Mythic")
        local maxSellRar = keepMythicForTrade and 3 or 4
        local bySpecies = {}
        for id, item in pairs(petBag) do
            local def = Pets.Defs and Pets.Defs[item.k]
            if def and (def.rarity or 1) <= maxSellRar then
                bySpecies[item.k] = bySpecies[item.k] or {}
                table.insert(bySpecies[item.k], { id = id, item = item, sc = petScore(item) })
            end
        end
        local sellIds = {}
        for _, copies in pairs(bySpecies) do
            if #copies > 1 then
                table.sort(copies, function(a, b)
                    if math.abs(a.sc - b.sc) < 0.001 then return a.id == d.petId end
                    return a.sc > b.sc
                end)
                local bestCopy = copies[1]
                for i = 2, #copies do
                    if copies[i].id == d.petId then
                        local eq = invokeRF(RF_Pet, "equip", bestCopy.id)
                        if eq and eq.ok then d.petId = bestCopy.id end
                        break
                    end
                end
                for i = 2, #copies do
                    local dup = copies[i]
                    if dup.id ~= d.petId and not dup.item.lk then
                        table.insert(sellIds, dup.id)
                        if #sellIds >= 40 then break end
                    end
                end
            end
            if #sellIds >= 40 then break end
        end
        if #sellIds > 0 then
            local sRes = invokeRF(RF_Pet, "sellmany", sellIds)
            if sRes and sRes.ok then
                for _, sid in ipairs(sellIds) do petBag[sid] = nil end
                State.sessionPetsSold += #sellIds
                pushLog(string.format("Bulk-Sold %d dup Pet(s) (Keep 1) +%s Gems", #sellIds, fmtNum(sRes.gems or 0)), Color3.fromRGB(130, 230, 255))
            end
        end
    end

    -- 3. Emergency bag room check (never touches Secret/Divine or equipped or locked)
    local room = (type(Pets.Room) == "function") and (select(2, pcall(Pets.Room, d)) or 50) or 50
    if room < 8 then
        invokeRF(RF_Pet, "extras")
    end

    -- 4. Silent Zero-Animation Auto Hatch Beast Eggs & Pet Eggs (holds if selected in TradeExtraItems)
    if not Config.AutoHatch then return end
    d = getData() or d
    room = (type(Pets.Room) == "function") and (select(2, pcall(Pets.Room, d)) or 0) or 0
    if room <= 0 then return end

    local holdBeast = isTradeSender() and listHasVal(Config.TradeExtraItems, "BeastEgg")
    local beastEggs = tonumber(d.beastEggs) or 0
    if not holdBeast and beastEggs > 0 then
        local qty = math.min(beastEggs, room, Pets.HatchMany or 10)
        if qty >= 1 then
            local hRes = invokeRF(RF_Pet, "beast", qty)
            if hRes and hRes.ok and type(hRes.results) == "table" then
                State.sessionHatches += #hRes.results
                for _, p in ipairs(hRes.results) do
                    if isDivinePet(p.key) then
                        State.sessionDivPet += 1
                        pushLog("!!! DIVINE PET: " .. petName(p.key) .. " !!!", Color3.fromRGB(255, 215, 65))
                        sendDiscordDrop(petName(p.key), "Divine", "Pet")
                    elseif isSecretPet(p.key) then
                        State.sessionSecPet += 1
                        pushLog("!! SECRET BEAST PET: " .. petName(p.key) .. " !!", Color3.fromRGB(70, 255, 175))
                        sendDiscordDrop(petName(p.key), "Secret", "Pet")
                    end
                end
                refreshSecretDivineInventory(getData() or d)
            end
            return
        end
    end

    local holdPetEgg = isTradeSender() and listHasVal(Config.TradeExtraItems, "PetEgg")
    local petEggs = tonumber(d.petEggs) or 0
    if not holdPetEgg and petEggs > 0 then
        local qty = math.min(petEggs, room, Pets.HatchMany or 10)
        if qty >= 1 then
            local hRes = invokeRF(RF_Pet, "hatch", qty)
            if hRes and hRes.ok and type(hRes.results) == "table" then
                State.sessionHatches += #hRes.results
                for _, p in ipairs(hRes.results) do
                    if isDivinePet(p.key) then
                        State.sessionDivPet += 1
                        pushLog("!!! DIVINE PET: " .. petName(p.key) .. " !!!", Color3.fromRGB(255, 215, 65))
                        sendDiscordDrop(petName(p.key), "Divine", "Pet")
                    elseif isSecretPet(p.key) then
                        State.sessionSecPet += 1
                        pushLog("!! SECRET PET: " .. petName(p.key) .. " !!", Color3.fromRGB(70, 255, 175))
                        sendDiscordDrop(petName(p.key), "Secret", "Pet")
                    end
                end
                refreshSecretDivineInventory(getData() or d)
            end
        end
    end
end

--// 4.6 Open Loot Bags (Secret & Divine Hero bag copies are ALWAYS kept tradeable — never consumed!)
local function openLootBags(d)
    if not d then return end
    if isTradeSender() and listHasVal(Config.TradeExtraItems, "LootBags") then return end
    if (tonumber(d.wbBags) or 0) > 0 and RF_WorldBoss then
        local res = invokeRF(RF_WorldBoss, "openbag")
        if res and res.ok then pushLog("Opened World Boss Loot Bag!", Color3.fromRGB(255, 145, 95)) end
    end
    if (tonumber(d.lootBags) or 0) > 0 and RF_Guild then
        local res = invokeRF(RF_Guild, "openbag")
        if res and res.ok then pushLog("Opened Guild Loot Bag!", Color3.fromRGB(190, 130, 255)) end
    end
end

--// 4.7 True Game-Stat Gear Scorer using real Equip.Value(g) -> exact Balance.Power delta (map-tier + stats + passives!)
local function scoreGearWithLevel(g, overrideLv)
    if type(g) ~= "table" or not g.t then return 0 end
    local targetG = g
    if overrideLv ~= nil and (g.l or 0) ~= overrideLv then
        targetG = table.clone(g)
        targetG.l = overrideLv
    end
    if Equip and type(Equip.Value) == "function" and Balance and type(Balance.Power) == "function" then
        local okV, val = pcall(Equip.Value, targetG)
        if okV and type(val) == "table" then
            local baseHp, baseAtk, baseInt = 4500, 450, 1.45
            local p0 = Balance.Power({ hp = baseHp, atk = baseAtk, crit = 0.05, critMult = 1.5, interval = baseInt, gain = 25, sp = 1, ls = 0, heal = 0, dr = 0, dodge = 0 })
            local spdBonus = math.min(0.6, tonumber(val.spd) or 0)
            local p1 = Balance.Power({
                hp = (baseHp + (tonumber(val.hp) or 0)) * (1 + (tonumber(val.hpPct) or 0)),
                atk = (baseAtk + (tonumber(val.atk) or 0)) * (1 + (tonumber(val.atkPct) or 0)),
                crit = math.min(0.6, 0.05 + (tonumber(val.crit) or 0)),
                critMult = math.min(3.0, 1.5 + (tonumber(val.critDmg) or 0)),
                interval = baseInt / (1 + spdBonus),
                gain = 25 * (1 + math.min(0.6, tonumber(val.en) or 0)),
                sp = 1 + (tonumber(val.sp) or 0),
                ls = math.min(0.15, tonumber(val.ls) or 0),
                heal = tonumber(val.heal) or 0,
                dr = tonumber(val.dr) or 0,
                dodge = tonumber(val.dodge) or 0,
            })
            local r = tonumber(g.r) or 1
            local def = Equip.Defs and Equip.Defs[g.t]
            local passiveBonus = 0
            if def and (def.pv or def.ability) then
                if r >= 7 then passiveBonus = 1800
                elseif r >= 6 then passiveBonus = 900
                elseif r >= 5 then passiveBonus = 400 end
            end
            return math.max(1, (p1 - p0) + passiveBonus)
        end
    end
    return (tonumber(g.r) or 1) * 100 * (1 + (tonumber(targetG.l) or 0) * 0.1)
end

local function scoreGear(g)
    return scoreGearWithLevel(g, nil)
end

local function gearNameKey(g)
    if Meta and type(Meta.GearName) == "function" then
        local okN, nm = pcall(Meta.GearName, g)
        if okN and nm then return tostring(nm) end
    end
    return tostring(g and g.t or "")
end

--// 4.8 Complete Auto Upgrades Engine A-Z
local function runUpgrades(d)
    if not Config.AutoUpgrades or not d then return end
    local team = type(d.team) == "table" and d.team or {}
    local owned = type(d.owned) == "table" and d.owned or {}

    -- A. Auto Dupes (Prioritize active team first, up to 15/cycle for fast code-dump upgrades!)
    if RF_Level and type(d.dupes) == "table" then
        local maxStars = (Defs and Defs.MaxStars) or 5
        local did = 0
        -- Active team heroes first
        for _, key in ipairs(team) do
            if (tonumber(d.dupes[key]) or 0) > 0 and owned[key] ~= nil and (tonumber(owned[key]) or 0) < maxStars then
                local r = invokeRF(RF_Level, "dupe", key)
                if r and r.ok then did += 1 end
                task.wait(0.05)
            end
        end
        for key, cnt in pairs(d.dupes) do
            if did >= 15 then break end
            if (tonumber(cnt) or 0) > 0 and owned[key] ~= nil and (tonumber(owned[key]) or 0) < maxStars then
                local r = invokeRF(RF_Level, "dupe", key)
                if r and r.ok then did += 1 end
                task.wait(0.05)
            end
        end
    end

    -- B. Auto Level Up Team with XP Scrolls (L -> M -> S, up to 3 batches = 30 scrolls/cycle to power-level new carries!)
    if RF_Level and type(d.scrolls) == "table" and #team > 0 then
        local baseCap = (Balance and Balance.MaxLevel) or 60
        local evoCap = (Balance and Balance.AwakenedMaxLevel) or (Meta and Meta.MaxLevel) or 80
        for _ = 1, 3 do
            local lvs = type(d.lv) == "table" and d.lv or {}
            local targetKey, targetLv = nil, math.huge
            for _, key in ipairs(team) do
                local lv = tonumber(lvs[key]) or 1
                local evo = type(d.evo) == "table" and d.evo[key] == true
                local heroCap = evo and evoCap or baseCap
                if lv < heroCap and lv < targetLv then
                    targetLv = lv
                    targetKey = key
                end
            end
            if not targetKey then break end
            local used = false
            for _, sId in ipairs({ "l", "m", "s" }) do
                local have = tonumber(d.scrolls[sId]) or 0
                if have > 0 then
                    local r = invokeRF(RF_Level, "scroll", targetKey, sId, math.min(have, 10))
                    if r and r.ok then
                        d = getData() or d
                        used = true
                    end
                    break
                end
            end
            if not used then break end
            task.wait(0.05)
        end
    end

    -- C. Auto Evolve / Awaken active team heroes
    if RF_Evolve and Defs and Defs.Awaken then
        local evo = type(d.evo) == "table" and d.evo or {}
        local lvs = type(d.lv) == "table" and d.lv or {}
        for _, key in ipairs(team) do
            if not evo[key] then
                local def = Defs.Chars and Defs.Chars[key]
                local req = def and Defs.Awaken[def.rarity]
                local lv = tonumber(lvs[key]) or 1
                if req and lv >= (req.level or 60) then
                    local canGem = not req.gems or (tonumber(d.gems) or 0) >= req.gems
                    if canGem then
                        local eRes = invokeRF(RF_Evolve, key)
                        if eRes and eRes.ok then
                            pushLog("Awakened Hero: " .. heroName(key) .. "!", Color3.fromRGB(255, 200, 85))
                        end
                    end
                end
            end
        end
    end

    -- D. Auto Best Gear (True Balance.Power Global Top-8 Assignment + Highest-Potential Ore Upgrade + Craft + Salvage)
    if RF_Gear and Equip and Meta and type(d.gear) == "table" then
        local maxLv = Meta.GearMaxLevel or 5
        local gearList = {}
        local reserveTradeGear = isTradeSender()
        for id, g in pairs(d.gear) do
            if type(g) == "table" and g.t then
                local gr = tonumber(g.r) or (Equip.Defs and Equip.Defs[g.t] and Equip.Defs[g.t].r) or 1
                if not (reserveTradeGear and tradeGearRarityWanted(gr)) then
                    local scNow = scoreGearWithLevel(g, nil)
                    local scMax = scoreGearWithLevel(g, maxLv)
                    local equipScore = scNow * 0.80 + scMax * 0.20
                    table.insert(gearList, {
                        id = id, g = g,
                        scNow = scNow, scMax = scMax, power = equipScore,
                        nameKey = gearNameKey(g),
                    })
                end
            end
        end

        local warnAt = (type(Meta.BagWarn) == "function") and (select(2, pcall(Meta.BagWarn, d)) or 88) or 88

        -- Auto Blacksmith Craft high-rarity gear from accumulated Story fragments (if bag has room)
        if #gearList < warnAt - 10 and type(d.frags) == "table" and Equip.Defs and type(Meta.CraftCostOf) == "function" then
            local bestCraftId, bestCraftTier = nil, 0
            for tplId, def in pairs(Equip.Defs) do
                if type(def) == "table" and (def.r or 1) >= 4 and def.map and (d.frags[def.map] or 0) > 0 then
                    local okC, cost = pcall(Meta.CraftCostOf, tplId)
                    local okMR, reached = pcall(Meta.MapReached, d, def.map)
                    if okC and type(cost) == "table" and okMR and reached and cost.frags and cost.map then
                        local haveF = select(2, pcall(Meta.Frags, d, cost.map)) or 0
                        local mapTier = (Equip.Maps and Equip.Maps[def.map] and Equip.Maps[def.map].tier) or 1
                        local rank = (def.r or 4) * 100 + mapTier
                        if rank > bestCraftTier and haveF >= cost.frags and (tonumber(d.ore) or 0) >= (cost.ore or 0) then
                            bestCraftId = tplId
                            bestCraftTier = rank
                        end
                    end
                end
            end
            if bestCraftId then
                local cRes = invokeRF(RF_Gear, "craft", bestCraftId)
                if cRes and cRes.ok then
                    pushLog("Crafted High-Tier Gear: " .. tostring(bestCraftId) .. "!", Color3.fromRGB(255, 195, 85))
                end
            end
        end

        local tp = State.cachedTeamPower
        local targetTier = tp >= 150000 and 2 or (tp >= 25000 and 1 or 0)
        if targetTier > State.lastAutoKeepTier then
            State.lastAutoKeepTier = targetTier
            if targetTier == 1 then
                invokeRF(RF_Gear, "autokeep", { common = "", epic = "SA", legendary = "SABCD", mythic = "SABCD" })
            elseif targetTier == 2 then
                invokeRF(RF_Gear, "autokeep", { common = "", epic = "", legendary = "SA", mythic = "SABC" })
            end
        end

        if #gearList > 0 and #team > 0 then
            table.sort(gearList, function(a, b)
                if a.power ~= b.power then return a.power > b.power end
                return a.scMax > b.scMax
            end)
            local eqTable = type(d.equip) == "table" and d.equip or {}
            local gearById = {}
            for _, item in ipairs(gearList) do gearById[item.id] = item end

            -- Step 1: Identify global Top-8 strongest gear pool (up to 12 candidates for SameNameSlot safety)
            local slotsPerHero = Meta.GearSlots or 2
            local totalNeeded = #team * slotsPerHero
            local topSet = {}
            for i = 1, math.min(totalNeeded, #gearList) do
                topSet[gearList[i].id] = true
            end

            -- Step 2: Keep any Top-8 gear ALREADY worn by an active hero right where it is (zero musical chairs & zero flicker!)
            local reserved = {}
            local desired = {}
            local usedNames = {}
            for _, hk in ipairs(team) do
                desired[hk] = {}
                usedNames[hk] = {}
                local slots = type(eqTable[hk]) == "table" and eqTable[hk] or {}
                for sl = 1, slotsPerHero do
                    local gid = slots[sl]
                    if type(gid) == "string" and gid ~= "" and topSet[gid] and not reserved[gid] then
                        local it = gearById[gid]
                        if it and not usedNames[hk][it.nameKey] then
                            reserved[gid] = true
                            usedNames[hk][it.nameKey] = true
                            table.insert(desired[hk], it)
                        end
                    end
                end
            end

            -- Step 3: Fill remaining desired slots across active heroes with highest-power unassigned pieces (respecting SameNameSlot)
            for _, hk in ipairs(team) do
                while #desired[hk] < slotsPerHero do
                    local picked = nil
                    for _, cand in ipairs(gearList) do
                        if not reserved[cand.id] and not usedNames[hk][cand.nameKey] then
                            picked = cand
                            break
                        end
                    end
                    if not picked then break end
                    reserved[picked.id] = true
                    usedNames[hk][picked.nameKey] = true
                    table.insert(desired[hk], picked)
                end
            end

            -- Step 4: Pair unequipped desired items cleanly into empty / non-desired slots (NEVER leaves a slot empty!)
            local swaps = 0
            for _, hk in ipairs(team) do
                local slots = type(eqTable[hk]) == "table" and eqTable[hk] or { "", "" }
                local wantMap = {}
                for _, it in ipairs(desired[hk]) do wantMap[it.id] = true end

                local toEquip = {}
                for _, it in ipairs(desired[hk]) do
                    local already = false
                    for sl = 1, slotsPerHero do
                        if slots[sl] == it.id then already = true break end
                    end
                    if not already then table.insert(toEquip, it) end
                end

                local freeSlots = {}
                -- Put empty slots FIRST so empty slots always get filled before replacing a worn piece
                for sl = 1, slotsPerHero do
                    local curId = slots[sl]
                    if curId == nil or curId == "" then
                        table.insert(freeSlots, sl)
                    end
                end
                for sl = 1, slotsPerHero do
                    local curId = slots[sl]
                    if type(curId) == "string" and curId ~= "" and not wantMap[curId] then
                        table.insert(freeSlots, sl)
                    end
                end

                for _, cand in ipairs(toEquip) do
                    if #freeSlots == 0 then break end
                    -- If one of the freeSlots holds a piece with the same GearName, MUST replace that slot to satisfy SameNameSlot!
                    local pickIdx = 1
                    for idx, sl in ipairs(freeSlots) do
                        local curId = slots[sl]
                        local curIt = (type(curId) == "string" and curId ~= "") and gearById[curId] or nil
                        if curIt and curIt.nameKey == cand.nameKey then
                            pickIdx = idx
                            break
                        end
                    end
                    local targetSlot = table.remove(freeSlots, pickIdx)
                    local eqRes = invokeRF(RF_Gear, "equip", hk, targetSlot, cand.id)
                    if eqRes and eqRes.ok then
                        -- Mirror server transfer: clear cand.id from whichever hero previously held it!
                        for _, oslots in pairs(eqTable) do
                            if type(oslots) == "table" then
                                for osl = 1, slotsPerHero do
                                    if oslots[osl] == cand.id then oslots[osl] = "" end
                                end
                            end
                        end
                        eqTable[hk] = eqTable[hk] or { "", "" }
                        eqTable[hk][targetSlot] = cand.id
                        slots = eqTable[hk]
                        swaps += 1
                    end
                    task.wait(0.05)
                end
            end
            if swaps > 0 then
                pushLog("Equipped " .. swaps .. " TRUE strongest Gear piece(s)!", Color3.fromRGB(130, 235, 255))
            end

            -- Upgrade equipped gear sorted by HIGHEST L5 POTENTIAL & ROI (never waste Ore on weak early-map pieces!)
            local ore = tonumber(d.ore) or 0
            if ore >= 30 then
                local upgCandidates = {}
                for _, hk in ipairs(team) do
                    local slots = type(eqTable[hk]) == "table" and eqTable[hk] or {}
                    for slot = 1, (Meta.GearSlots or 2) do
                        local gid = slots[slot]
                        local item = (gid and gid ~= "") and gearById[gid] or nil
                        if item and (item.g.r or 1) >= 3 and (item.g.l or 0) < maxLv then
                            local okC, cost = pcall(Meta.UpgradeCost, item.g)
                            if okC and type(cost) == "number" and cost > 0 then
                                local nextSc = scoreGearWithLevel(item.g, (item.g.l or 0) + 1)
                                local roi = ((nextSc - item.scNow) / cost) * (1 + item.scMax / 500)
                                table.insert(upgCandidates, { gid = gid, g = item.g, cost = cost, roi = roi, scMax = item.scMax })
                            end
                        end
                    end
                end
                table.sort(upgCandidates, function(a, b)
                    if a.roi ~= b.roi then return a.roi > b.roi end
                    return a.scMax > b.scMax
                end)
                local maxUpg = (ore >= 1000) and 8 or 4
                local upgraded = 0
                for _, u in ipairs(upgCandidates) do
                    if upgraded >= maxUpg then break end
                    if ore >= u.cost then
                        local uRes = invokeRF(RF_Gear, "upgrade", u.gid)
                        if uRes and uRes.ok then
                            ore -= u.cost
                            upgraded += 1
                            task.wait(0.05)
                        end
                    end
                end
                if upgraded > 0 then
                    pushLog("Upgraded " .. upgraded .. " best-ROI Gear piece(s)!", Color3.fromRGB(255, 200, 95))
                end
            end

            -- Auto-Reforge worn r >= 4 gear with spare ore (> 1,200 ore reserve) to A / S grade!
            if ore >= 1200 and (os.clock() - State.lastReforgeAt >= 20) then
                local gradeRank = { D = 1, C = 2, B = 3, A = 4, S = 5 }
                local targetGrade = (ore >= 4500) and "S" or "A"
                local targetRank = gradeRank[targetGrade]
                local bestGid, bestPrio = nil, -1
                for _, hk in ipairs(team) do
                    local slots = type(eqTable[hk]) == "table" and eqTable[hk] or {}
                    for slot = 1, (Meta.GearSlots or 2) do
                        local gid = slots[slot]
                        local item = (gid and gid ~= "") and gearById[gid] or nil
                        if item and (item.g.r or 1) >= 4 then
                            local curRank = gradeRank[tostring(item.g.gr or "D")] or 1
                            if curRank < targetRank and item.scMax > bestPrio then
                                bestPrio = item.scMax
                                bestGid = gid
                            end
                        end
                    end
                end
                if bestGid then
                    State.lastReforgeAt = os.clock()
                    invokeRF(RF_Gear, "autoreforge", { bestGid, targetGrade })
                end
            end

            -- Salvage lowest-potential unworn junk gear if near bag cap (NEVER touch top 16 potential, worn, locked, or r >= 5!)
            if #gearList >= warnAt then
                local byPotential = table.clone(gearList)
                table.sort(byPotential, function(a, b) return a.scMax > b.scMax end)
                local wornNow = {}
                for _, slots in pairs(eqTable) do
                    if type(slots) == "table" then
                        for _, gid in pairs(slots) do if gid ~= "" then wornNow[gid] = true end end
                    end
                end
                local junkIds = {}
                for i = #byPotential, 17, -1 do
                    local item = byPotential[i]
                    if not wornNow[item.id] and not item.g.lk and (item.g.r or 1) <= 4 then
                        table.insert(junkIds, item.id)
                        if #junkIds >= 20 then break end
                    end
                end
                if #junkIds > 0 then
                    invokeRF(RF_Gear, "salvagemany", junkIds)
                    pushLog("Auto-Salvaged " .. #junkIds .. " low-potential junk gear", Color3.fromRGB(185, 200, 225))
                end
            end
        end
    end

    -- E. Smart Auto Crests (NEVER downgrade! Rolls up to 5x/cycle when tokens are plentiful!)
    if RF_Crest and Crests and Crests.Defs and #team > 0 then
        if type(d.crestPending) == "table" then
            local pOld = d.crestPending.old and Crests.Defs[d.crestPending.old]
            local pNew = d.crestPending.crest and Crests.Defs[d.crestPending.crest]
            invokeRF(RF_Crest, ((pNew and pNew.r or 0) > (pOld and pOld.r or 0)) and "replace" or "keep")
        end

        local tokens = tonumber(d.crestTokens) or 0
        local rollCost = (Crests.RollCost or 1)
        if tokens >= rollCost then
            local crests = type(d.crests) == "table" and d.crests or {}
            local targetCap = (tokens >= 50) and 5 or 4
            local maxBatch = (tokens >= 10) and 5 or 1
            for _ = 1, maxBatch do
                if tokens < rollCost then break end
                local pickHk, pickR = nil, targetCap
                for _, hk in ipairs(team) do
                    local cid = crests[hk]
                    local cr = (type(cid) == "string" and Crests.Defs[cid] and Crests.Defs[cid].r) or 0
                    if cr < pickR then
                        pickR = cr
                        pickHk = hk
                    end
                end
                if not pickHk then break end
                local rollRes = invokeRF(RF_Crest, "roll", pickHk)
                tokens -= rollCost
                if rollRes and rollRes.ok and type(rollRes.res) == "table" then
                    local rr = rollRes.res
                    if rr.pending and rr.old and rr.crest then
                        local oldR = (Crests.Defs[rr.old] and Crests.Defs[rr.old].r) or 0
                        local newR = (Crests.Defs[rr.crest] and Crests.Defs[rr.crest].r) or 0
                        if newR > oldR then
                            invokeRF(RF_Crest, "replace")
                            crests[pickHk] = rr.crest
                            pushLog("Upgraded Crest on " .. heroName(pickHk) .. " (R" .. oldR .. "->R" .. newR .. ")", Color3.fromRGB(255, 210, 85))
                        else
                            invokeRF(RF_Crest, "keep")
                        end
                    elseif rr.crest and not rr.skipped then
                        crests[pickHk] = rr.crest
                    end
                else
                    break
                end
                task.wait(0.10)
            end
        end
    end

    -- F. Auto Ramen Cook & Eat (COSMIC PARFAIT +25% Gems & +15% ATK/+10% SPD > SHAVED ICE +8% SPD/10% EN when rushing Lv55 > DRAGON BUN > TAIYAKI +10% Gems)
    if RF_Ramen and Ramen then
        local rushing = Config.RushLv55 and (tonumber(d.level) or 1) < 55
        local mealPriority = rushing
            and { "parfait", "shavedice", "dragonbun", "taiyaki", "firecurry", "meatbone", "sushi", "dango", "onigiri", "ramen" }
            or  { "parfait", "taiyaki", "dragonbun", "shavedice", "firecurry", "sushi", "meatbone", "dango", "onigiri", "ramen" }
        local okM, curMeal, leftTime = pcall(Ramen.Meal, d)
        local curId = (okM and type(curMeal) == "table") and curMeal.id or nil
        local needFood = (curId == nil) or ((tonumber(leftTime) or 0) < 300)

        for _, mid in ipairs(mealPriority) do
            local okMc, maxC = pcall(Ramen.MaxCook, d, mid)
            if okMc and type(maxC) == "number" and maxC >= 1 then
                invokeRF(RF_Ramen, "cook", mid, math.min(maxC, 5))
                break
            end
        end

        for _, mid in ipairs(mealPriority) do
            local okF, have = pcall(Ramen.Food, d, mid)
            if okF and type(have) == "number" and have >= 1 then
                local isGemUpgrade = (mid == "parfait" and curId ~= "parfait")
                    or (mid == "taiyaki" and curId ~= "parfait" and curId ~= "taiyaki")
                if needFood or isGemUpgrade then
                    local eRes = invokeRF(RF_Ramen, "eat", mid, curId ~= nil and curId ~= mid)
                    if eRes and eRes.ok then
                        pushLog("Ate Ramen Buff: " .. mid:upper(), Color3.fromRGB(255, 200, 100))
                    end
                end
                break
            end
        end
    end

    -- G. Auto Tavern Expeditions (Guild only)
    if RF_Tavern and Tavern and type(d.guild) == "string" and d.guild ~= "" then
        local okR, runs = pcall(Tavern.Runs, d)
        if okR and type(runs) == "table" then
            local now = serverNow(d)
            for slotKey, run in pairs(runs) do
                if type(run) == "table" and (tonumber(run.at or run.endAt or run.doneAt) or math.huge) <= now then
                    local cRes = invokeRF(RF_Tavern, "collect", slotKey)
                    if cRes and cRes.ok then pushLog("Collected Tavern Quest!", Color3.fromRGB(255, 210, 90)) end
                end
            end
        end

        local okT, day, re, doneMap = pcall(Tavern.Today, d)
        local okSlots, slotCap = pcall(Tavern.SlotCount, d)
        local activeRuns = 0
        if okR and type(runs) == "table" then for _ in pairs(runs) do activeRuns += 1 end end
        if okT and okSlots and activeRuns < (slotCap or 3) then
            local okB, board = pcall(Tavern.Board, LP.UserId, day, re)
            if okB and type(board) == "table" then
                local inTeam = {}
                for _, hk in ipairs(team) do inTeam[hk] = true end
                local okA, away = pcall(Tavern.AllSent, d)
                away = (okA and type(away) == "table") and away or {}

                local idlePool = {}
                for hk in pairs(owned) do
                    if not inTeam[hk] and not away[hk] then table.insert(idlePool, hk) end
                end

                doneMap = type(doneMap) == "table" and doneMap or {}
                local allDone = true
                for idx, mission in ipairs(board) do
                    if not doneMap[tostring(idx)] then
                        allDone = false
                        local need = tonumber(mission.size) or 2
                        if #idlePool >= need then
                            local party = {}
                            for i = 1, need do party[i] = table.remove(idlePool, 1) end
                            local sRes = invokeRF(RF_Tavern, "send", idx, party)
                            if sRes and sRes.ok then
                                pushLog("Sent Tavern Quest #" .. idx, Color3.fromRGB(165, 215, 255))
                                break
                            end
                        end
                    end
                end
                if allDone and (tonumber(re) or 0) < (Tavern.FreeRerolls or 1) then
                    invokeRF(RF_Tavern, "reroll")
                end
            end
        end
    end

    -- H. Smart Tiered Bond Focus Rotation (Lv2 +5K Gems -> Lv3 +50 Crests -> Lv4 +15K Gems -> Lv6 +3 Eggs -> Lv8 +25K Gems -> Lv9 +5 Eggs)
    if RF_Bond and Bond and #team > 0 then
        local curFocus = d.bondOn
        local bondMilestones = { 2, 3, 4, 6, 8, 9, Bond.Max or 10 }
        local targetHk, targetLv = nil, nil
        for _, goalLv in ipairs(bondMilestones) do
            -- Prefer keeping current focus if it's already working on this same milestone tier!
            if curFocus and table.find(team, curFocus) then
                local okCur, curLv = pcall(Bond.LevelOf, d, curFocus)
                if okCur and (curLv or 0) < goalLv then
                    targetHk = curFocus
                    targetLv = curLv or 0
                    break
                end
            end
            for _, hk in ipairs(team) do
                local okLv, blv = pcall(Bond.LevelOf, d, hk)
                if okLv and (blv or 0) < goalLv then
                    targetHk = hk
                    targetLv = blv or 0
                    break
                end
            end
            if targetHk then break end
        end
        if targetHk and targetHk ~= curFocus then
            local bRes = invokeRF(RF_Bond, "focus", targetHk)
            if bRes and bRes.ok then
                d.bondOn = targetHk
                pushLog("Bond Focus -> " .. heroName(targetHk) .. " (Lv " .. tostring(targetLv or 0) .. " fast ROI)", Color3.fromRGB(255, 130, 210))
            end
        end
    end

    -- I. Auto Skill Tree (Lv 80+)
    if RF_Skill and SkillTree and #team > 0 then
        local lvs = type(d.lv) == "table" and d.lv or {}
        for _, hk in ipairs(team) do
            if (tonumber(lvs[hk]) or 1) >= (SkillTree.UnlockLevel or 80) then
                local sk = type(d.skill) == "table" and d.skill[hk] or nil
                if type(sk) == "table" then
                    local okP, pts = pcall(SkillTree.Progress, d, hk)
                    local nodes = type(sk.n) == "table" and sk.n or { 0, 0, 0 }
                    local spent = (nodes[1] or 0) + (nodes[2] or 0) + (nodes[3] or 0)
                    if okP and type(pts) == "number" and pts > spent then
                        local branch = ((nodes[1] or 0) < (SkillTree.PerBranch or 8)) and 1 or 2
                        invokeRF(RF_Skill, "spend", hk, branch)
                        break
                    end
                end
            end
        end
    end

    -- J. Auto Token Shop (Buy Pet Eggs)
    if RF_TokenShop and TokenShop and TokenShop.Shops then
        if (tonumber(d.guildTokens) or tonumber(d.gtok) or 0) >= 20 then
            invokeRF(RF_TokenShop, "buy", "guild", "egg")
        end
        if (tonumber(d.arenaTokens) or tonumber(d.atok) or 0) >= 40 then
            invokeRF(RF_TokenShop, "buy", "arena", "egg")
        end
    end

    -- K. Auto Guild Rewards
    if Config.AutoGuild and RF_Guild and type(d.guild) == "string" and d.guild ~= "" then
        invokeRF(RF_Guild, "claim")
        invokeRF(RF_Guild, "bossclaim")
    end
end

--// 4.9 Mode Orchestrator: Rush Lv55 (Story Push -> Boss-Weighted XP Repeat) + Endgame Infinite/Bosses
shouldLeaveStoryForBoss = function(d)
    if not d then return false end
    local tp = State.cachedTeamPower
    local now = serverNow(d)
    if Config.AutoBossRush and RF_Rush and BossRush and not BossRush.Locked and tp >= 25000 then
        local okRest, restLeft = pcall(BossRush.RestLeft, d.rushClearAt, now)
        if okRest and (tonumber(restLeft) or 1) <= 0 and (os.clock() - State.lastBossRushFail > 600) then
            return true
        end
    end
    if Config.AutoWorldBoss and RF_WorldBoss and WorldBoss and tp >= 30000 and (os.clock() - State.lastWorldBossAt > 300) then
        local okUp, isUp = pcall(WorldBoss.Up, now)
        if okUp and isUp then return true end
    end
    return false
end

pickNextStoryStage = function(d)
    if not Story or not d then return nil, nil end
    local tp = State.cachedTeamPower
    if tp <= 0 then tp = refreshTeamPower(d) end
    if tp <= 0 then return nil, nil end
    local totalStages = Story.Count or 65
    local nowClock = os.clock()

    -- PASS 1 (Highest Priority): Unbeaten NEW stages (stars == 0) for First-Clear Gems + Unlocking higher foeLv chapters!
    for diff = 1, #(Story.Diffs or { 1 }) do
        local okUnl, diffUnl = pcall(Story.DiffUnlocked, d, diff)
        if okUnl and diffUnl then
            local okPr, prog = pcall(Story.Prog, d, diff)
            if okPr and type(prog) == "table" then
                for stage = 1, totalStages do
                    local okSU, sUnl = pcall(Story.Unlocked, prog, stage)
                    local stars = tonumber(prog[stage]) or 0
                    if okSU and sUnl and stars == 0 then
                        local failKey = tostring(diff) .. "_" .. tostring(stage)
                        local failInfo = State.failedStages[failKey]
                        local backedOff = failInfo and (nowClock - failInfo.at < 300) and (tp < failInfo.power * 1.15)
                        if not backedOff then
                            local okRec, rec = pcall(Story.RecPower, stage, diff)
                            local recPower = (okRec and tonumber(rec)) or 999999999
                            local margin = (diff == 1) and 0.98 or 1.10
                            if tp >= recPower * margin then
                                return stage, diff
                            end
                        end
                    end
                end
            end
        end
    end

    -- PASS 2: Clean 3-Star Normal Map Pet Egg sweep ONLY at safe 0-death power (tp >= 1.45x recPower, zero 2-star loops!)
    local okPr1, prog1 = pcall(Story.Prog, d, 1)
    if okPr1 and type(prog1) == "table" then
        for stage = 1, totalStages do
            local stars = tonumber(prog1[stage]) or 0
            if stars > 0 and stars < 3 then
                local failKey = "1_" .. tostring(stage)
                local failInfo = State.failedStages[failKey]
                local non3Info = State.nonThreeStarStages[failKey]
                local backedOff = (failInfo and (nowClock - failInfo.at < 300) and (tp < failInfo.power * 1.15))
                    or (non3Info and (nowClock - non3Info.at < 600) and (tp < non3Info.power * 1.20))
                if not backedOff then
                    local okRec, rec = pcall(Story.RecPower, stage, 1)
                    local recPower = (okRec and tonumber(rec)) or 999999999
                    if tp >= recPower * 1.45 then
                        return stage, 1
                    end
                end
            end
        end
    end

    return nil, nil
end

-- Empirical + Physics Account-XP/sec stage optimizer (uses real Story.Wave + Balance.EnemyHp + measured 15.3s overhead + live State.stagePerf!)
pickBestXpRepeatStage = function(d)
    if not Story or not d then return nil, nil end
    local tp = State.cachedTeamPower
    if tp <= 0 then tp = refreshTeamPower(d) end
    if tp <= 0 then return nil, nil end
    local effDps = math.max(500, (State.cachedTeamDps or 1200) * 4.7)
    local totalStages = Story.Count or 65
    local perChap = Story.PerChapter or 5
    local wavesPerStage = Story.WavesPerStage or 3
    local nowClock = os.clock()
    local bestStage, bestDiff, bestScore = nil, nil, -1

    local function stageXpAndHp(stage, diff)
        local okLv, foeLv = pcall(Story.Level, stage, 1, diff)
        local lv = (okLv and tonumber(foeLv)) or 1
        local totXp, totHp = 0, 0
        if Meta and type(Meta.KillXp) == "function" and type(Story.Wave) == "function" then
            for w = 1, wavesPerStage do
                local okW, waveList = pcall(Story.Wave, stage, w, diff)
                if okW and type(waveList) == "table" then
                    for _, f in ipairs(waveList) do
                        local kind = (type(f) == "table" and f.kind) or "fodder"
                        if kind == "foe" then kind = "fodder" end
                        totXp += (select(2, pcall(Meta.KillXp, kind, lv)) or 4)
                        if Balance and type(Balance.EnemyHp) == "function" then
                            local rMul = (Enemies and Enemies.Roles and Enemies.Roles[kind] and Enemies.Roles[kind].hp) or 1.2
                            local dMul = (Enemies and Enemies.Defs and f.key and Enemies.Defs[f.key] and Enemies.Defs[f.key].hp) or 1.0
                            totHp += (select(2, pcall(Balance.EnemyHp, lv, rMul * dMul)) or 2000)
                        end
                    end
                end
            end
        end
        if totXp <= 0 then totXp = lv * 6 end
        if totHp <= 0 then totHp = lv * 2000 end
        return totXp, totHp
    end

    for diff = #(Story.Diffs or { 1 }), 1, -1 do
        local okUnl, diffUnl = pcall(Story.DiffUnlocked, d, diff)
        if okUnl and diffUnl then
            local okPr, prog = pcall(Story.Prog, d, diff)
            if okPr and type(prog) == "table" then
                for stage = totalStages, 1, -1 do
                    local stars = tonumber(prog[stage]) or 0
                    if stars >= 2 then
                        local failKey = tostring(diff) .. "_" .. tostring(stage)
                        local failInfo = State.failedStages[failKey]
                        local backedOff = failInfo and (nowClock - failInfo.at < 300) and (tp < failInfo.power * 1.15)
                        if not backedOff then
                            local okRec, rec = pcall(Story.RecPower, stage, diff)
                            local recPower = (okRec and tonumber(rec)) or 999999999
                            local isBoss = (stage % perChap == 0)
                            -- Boss stages need 1.35x power to clear safely without wipes; non-boss safe at 1.00-1.10x
                            local reqMult = isBoss and 1.35 or ((stars >= 3) and 1.00 or 1.10)
                            if tp >= recPower * reqMult then
                                local totXp, totHp = stageXpAndHp(stage, diff)
                                -- Empirically calibrated server formula: 15.3s fixed stage/wave overhead + 0.8s instant-restart + HP/effDps
                                local estSec = 16.1 + (totHp / effDps)
                                local xpPerSec = totXp / estSec
                                -- Blend in real live measured xpPerSec when available for similar power!
                                local perf = State.stagePerf[failKey]
                                if perf and (nowClock - perf.at < 600) and math.abs(tp - perf.power) <= tp * 0.20 then
                                    xpPerSec = perf.xpPerSec
                                end
                                -- Tiebreak gently toward Boss/higher-diff stages for extra Replay Gems (200->500) + Frags + Ore
                                local lootTie = (isBoss and 1.04 or 1.00) * (1 + (diff - 1) * 0.08)
                                local score = xpPerSec * lootTie
                                if score > bestScore then
                                    bestScore = score
                                    bestStage = stage
                                    bestDiff = diff
                                end
                            end
                        end
                    end
                end
            end
        end
    end
    return bestStage, bestDiff
end

local function pickSoloRaid(d)
    if not RF_Raid or not d then return nil end
    local tp = State.cachedTeamPower
    if tp < 20000 then return nil end
    local nowClock = os.clock()
    local bossOrder = {}
    local pref = tostring(Config.RaidBoss or "rotate")
    if pref == "rotate" then
        for i = 0, #RAID_BOSS_LIST - 1 do
            local idx = ((State.raidRotateIdx - 1 + i) % #RAID_BOSS_LIST) + 1
            table.insert(bossOrder, RAID_BOSS_LIST[idx])
        end
    else
        table.insert(bossOrder, pref)
        for _, b in ipairs(RAID_BOSS_LIST) do
            if b ~= pref then table.insert(bossOrder, b) end
        end
    end
    for _, bKey in ipairs(bossOrder) do
        for _, dd in ipairs(RAID_DIFF_REC) do
            if tp >= dd.rec * 1.02 then
                local fKey = bKey .. "_" .. tostring(dd.diff)
                local fail = State.failedRaids[fKey]
                local backedOff = fail and (nowClock - fail.at < 900) and (tp < fail.power * 1.12)
                if not backedOff then
                    return { bossKey = bKey, diff = dd.diff, name = dd.name }
                end
            end
        end
    end
    return nil
end

--// 4.10 Divine-First Same-Server Auto Trade (Hands-Free Receiver + Sender)
local function collectTradeables(d)
    local out = {
        ordered = {}, pets = {},
        heroCount = 0, petCount = 0, gearCount = 0, otherCount = 0,
        divHeroCount = 0, divPetCount = 0, divGearCount = 0, divCount = 0, total = 0,
    }
    if type(d) ~= "table" then return out end

    -- 1. Divine & Secret Hero bag stacks (Divine 130 > Secret 90)
    for heroKey, stackField in pairs(SEC_STACK_MAP) do
        local qty = tonumber(d[stackField]) or 0
        local isDiv = (heroKey == "soulking")
        local want = isDiv and listHasVal(Config.TradeHeroRarities, "Divine") or listHasVal(Config.TradeHeroRarities, "Secret")
        if qty > 0 and want then
            table.insert(out.ordered, { kind = "egg", key = stackField, qty = qty, prio = isDiv and 130 or 90, label = heroName(heroKey) })
            out.heroCount += qty
            if isDiv then out.divHeroCount += qty; out.divCount += qty end
            out.total += qty
        end
    end

    -- 2. Matching Pets (Divine 120 > Secret 80 > Mythic 55; skip locked!)
    local petBag = type(d.petBag) == "table" and d.petBag or {}
    for pid, item in pairs(petBag) do
        if type(item) == "table" and item.k and item.lk ~= true then
            local pdef = Pets and Pets.Defs and Pets.Defs[item.k]
            local pr = pdef and (tonumber(pdef.rarity) or 1) or 1
            local isDiv = (pr >= 6)
            local want = (pr >= 6 and listHasVal(Config.TradePetRarities, "Divine"))
                or (pr == 5 and listHasVal(Config.TradePetRarities, "Secret"))
                or (pr == 4 and listHasVal(Config.TradePetRarities, "Mythic"))
            if want then
                local prio = isDiv and 120 or (pr == 5 and 80 or 55)
                local entry = { kind = "pet", id = pid, equipped = (pid == d.petId), prio = prio, label = petName(item.k) }
                table.insert(out.pets, entry)
                table.insert(out.ordered, entry)
                out.petCount += 1
                if isDiv then out.divPetCount += 1; out.divCount += 1 end
                out.total += 1
            end
        end
    end

    -- 3. Unworn Matching Gear (Divine r=8 110 > Secret r=7 70 > Limited r=6 60 > Mythic r=5 50)
    if type(d.gear) == "table" then
        local worn = {}
        for _, slots in pairs(type(d.equip) == "table" and d.equip or {}) do
            if type(slots) == "table" then
                for _, gid in pairs(slots) do if gid ~= "" then worn[gid] = true end end
            end
        end
        local smithId = (type(d.smithPending) == "table") and d.smithPending.id or nil
        local candGear = {}
        for gid, g in pairs(d.gear) do
            if type(g) == "table" and not worn[gid] and not g.lk and gid ~= smithId then
                local gr = tonumber(g.r) or (Equip and Equip.Defs and g.t and Equip.Defs[g.t] and Equip.Defs[g.t].r) or 1
                if tradeGearRarityWanted(gr) then
                    local isDiv = (gr >= 8)
                    local prio = isDiv and 110 or (gr == 7 and 70 or (gr == 6 and 60 or 50))
                    table.insert(candGear, { kind = "gear", id = gid, isDiv = isDiv, prio = prio, label = tostring(g.t or gid) })
                end
            end
        end
        table.sort(candGear, function(a, b) return a.prio > b.prio end)
        for i = 1, math.min(#candGear, 12) do
            local g = candGear[i]
            table.insert(out.ordered, g)
            out.gearCount += 1
            if g.isDiv then out.divGearCount += 1; out.divCount += 1 end
            out.total += 1
        end
    end

    -- 4. Optional Extra Bag Items (lowest priority: 15..35, always AFTER Divine & Secret!)
    local function addExtra(key, qty, label, prio)
        if qty <= 0 then return end
        table.insert(out.ordered, { kind = "egg", key = key, qty = qty, prio = prio, label = label })
        out.otherCount += qty
        out.total += qty
    end
    if listHasVal(Config.TradeExtraItems, "BeastEgg") then addExtra("beast", tonumber(d.beastEggs) or 0, "Beast Egg", 35) end
    if listHasVal(Config.TradeExtraItems, "Vouchers") then
        for _, vk in ipairs(VOUCHER_KEYS) do addExtra(vk, tonumber(d[vk]) or 0, vk, 30) end
    end
    if listHasVal(Config.TradeExtraItems, "LootBags") then
        addExtra("wbbag", tonumber(d.wbBags) or 0, "World Boss Bag", 25)
        addExtra("lootbag", tonumber(d.lootBags) or 0, "Guild Loot Bag", 25)
    end
    if listHasVal(Config.TradeExtraItems, "MythicToken") then addExtra("mtoken", tonumber(d.mythicTokens) or 0, "Mythic Token", 20) end
    if listHasVal(Config.TradeExtraItems, "ElemKey") then addExtra("ekey", tonumber(d.elemKeys) or 0, "Elemental Key", 20) end
    if listHasVal(Config.TradeExtraItems, "PetEgg") then addExtra("egg", tonumber(d.petEggs) or 0, "Pet Egg", 15) end

    table.sort(out.ordered, function(a, b)
        if a.prio ~= b.prio then return a.prio > b.prio end
        return tostring(a.label) < tostring(b.label)
    end)
    return out
end

local function shouldEnterTrade(bundle)
    if type(bundle) ~= "table" or (bundle.total or 0) <= 0 then return false end
    local minH = math.max(0, math.floor(tonumber(Config.MinHeroTrade) or 1))
    local minP = math.max(0, math.floor(tonumber(Config.MinPetTrade) or 1))
    local minG = math.max(0, math.floor(tonumber(Config.MinGearTrade) or 1))
    if (minH > 0 and bundle.divHeroCount > 0) or (minP > 0 and bundle.divPetCount > 0) or (minG > 0 and bundle.divGearCount > 0) then
        return true
    end
    return (minH > 0 and bundle.heroCount >= minH)
        or (minP > 0 and bundle.petCount >= minP)
        or (minG > 0 and bundle.gearCount >= minG)
        or (bundle.otherCount > 0)
end

if RE_TradeEv then
    addConn(RE_TradeEv.OnClientEvent, function(evt, payload)
        if not State.alive then return end
        if evt == "request" and Config.AutoTrade and isTradeReceiver() then
            local fromId = type(payload) == "table" and tonumber(payload.fromId) or nil
            local fromName = type(payload) == "table" and tostring(payload.from or "?") or "?"
            if fromId then
                if State.tradeSession and (os.clock() - State.tradeSessionAt > 18) then
                    invokeRF(RF_Trade, "cancel")
                    State.tradeSession = nil
                    State.tradeSessionAt = 0
                end
                if not State.tradeSession then
                    task.delay(0.10, function()
                        if not State.tradeSession then
                            local aRes = invokeRF(RF_Trade, "yes", fromId)
                            if not (aRes and aRes.ok) then
                                if State.mode == "story" and RF_Story then
                                    invokeRF(RF_Story, "leave"); State.mode = "infinite"; task.wait(0.15)
                                elseif State.mode == "raid" and RF_Raid then
                                    fireRE(RE_Setting, "raidAuto", false)
                                    invokeRF(RF_Raid, "back"); invokeRF(RF_Raid, "leave"); State.mode = "infinite"; task.wait(0.15)
                                end
                                aRes = invokeRF(RF_Trade, "yes", fromId)
                            end
                            if aRes and aRes.ok then
                                pushLog("Trade Receiver accepted: " .. fromName, Color3.fromRGB(115, 245, 195))
                            end
                        end
                    end)
                end
            end
        elseif evt == "open" or evt == "update" then
            if type(payload) == "table" then
                State.tradeSession = payload
                State.tradeSessionAt = os.clock()
                State.tradeEndedReason = nil
                if Config.AutoTrade and isTradeReceiver() and payload.themReady == true and payload.youReady ~= true then
                    task.delay(0.12, function()
                        if State.tradeSession and State.tradeSession.themReady == true and State.tradeSession.youReady ~= true then
                            invokeRF(RF_Trade, "ready", true)
                        end
                    end)
                end
            end
        elseif evt == "done" then
            State.tradeSession = nil
            State.tradeSessionAt = 0
            State.tradeEndedReason = "done"
            pushLog("AUTO TRADE COMPLETE!", Color3.fromRGB(255, 215, 70))
        elseif evt == "closed" or evt == "failed" or evt == "declined" then
            State.tradeSession = nil
            State.tradeSessionAt = 0
            State.tradeEndedReason = tostring(evt)
        end
    end)
end

local function stepAutoTrade(d)
    if not Config.AutoTrade or not RF_Trade or not d then return end
    local recvs = getReceiverList()
    if #recvs == 0 then return end

    if isTradeReceiver() then
        if State.tradeSession and (os.clock() - State.tradeSessionAt > 18) then
            invokeRF(RF_Trade, "cancel")
            State.tradeSession = nil
            State.tradeSessionAt = 0
        end
        if type(d.opts) == "table" and d.opts.trades ~= true then
            fireRE(RE_Setting, "opt", { "trades", true })
            d.opts.trades = true
        end
        -- Receiver auto-clean spare <= Legendary gear if bag nears cap
        if RF_Gear and type(d.gear) == "table" then
            local cnt = 0
            for _ in pairs(d.gear) do cnt += 1 end
            if cnt >= 82 then
                local worn = {}
                for _, slots in pairs(type(d.equip) == "table" and d.equip or {}) do
                    if type(slots) == "table" then
                        for _, gid in pairs(slots) do if gid ~= "" then worn[gid] = true end end
                    end
                end
                local junk = {}
                for gid, g in pairs(d.gear) do
                    if type(g) == "table" and not worn[gid] and not g.lk and (tonumber(g.r) or 1) <= 4 then
                        table.insert(junk, gid)
                        if #junk >= 25 then break end
                    end
                end
                if #junk > 0 then invokeRF(RF_Gear, "salvagemany", junk) end
            end
        end
        if not Config.ReceiverAlsoFarm then State.statusText = "Trade Receiver Ready" end
        return
    end

    if State.tradeBusy or (tonumber(d.tut) or 0) < 2 or d.tradeOk == false then return end
    if State.minTradeLevelReq > 0 and (tonumber(d.level) or 1) < State.minTradeLevelReq then return end

    local bundle = collectTradeables(d)
    if not shouldEnterTrade(bundle) then return end

    -- Find matching Receiver present in our current server
    local targetPlr = nil
    for _, nm in ipairs(recvs) do
        local low = string.lower(nm)
        for _, p in ipairs(Players:GetPlayers()) do
            if string.lower(p.Name) == low then targetPlr = p; break end
        end
        if targetPlr then break end
    end
    if not targetPlr then return end

    local gap = (bundle.divCount > 0) and 3 or 6
    if os.clock() - State.lastTradeAttemptAt < gap then return end

    State.tradeBusy = true
    State.lastTradeAttemptAt = os.clock()
    State.statusText = string.format("Trading%s %d item(s) -> %s", bundle.divCount > 0 and " [DIVINE]" or "", bundle.total, targetPlr.Name)
    pcall(function()
        fireRE(RE_Setting, "opt", { "trades", true })
        if State.mode == "story" and RF_Story then
            invokeRF(RF_Story, "leave"); State.mode = "infinite"; task.wait(0.2)
        elseif State.mode == "raid" and RF_Raid then
            fireRE(RE_Setting, "raidAuto", false)
            invokeRF(RF_Raid, "back"); invokeRF(RF_Raid, "leave"); State.mode = "infinite"; task.wait(0.2)
        end
        for _, pet in ipairs(bundle.pets) do
            if pet.equipped and RF_Pet then invokeRF(RF_Pet, "unequip"); task.wait(0.15); break end
        end

        State.tradeSession = nil
        State.tradeSessionAt = 0
        State.tradeEndedReason = nil
        local askRes = invokeRF(RF_Trade, "ask", targetPlr.UserId)
        if not (askRes and askRes.ok) then
            local msg = string.lower(tostring(askRes and askRes.msg or ""))
            local reqLv = tonumber(msg:match("level%s+(%d+)")) or tonumber(msg:match("lv%.?%s*(%d+)"))
            if reqLv and reqLv > (tonumber(d.level) or 1) then State.minTradeLevelReq = reqLv end
            return
        end

        local tWait = os.clock()
        while not State.tradeSession and not State.tradeEndedReason and (os.clock() - tWait < 15) do task.wait(0.15) end
        if not State.tradeSession then
            if not State.tradeEndedReason then invokeRF(RF_Trade, "cancel") end
            return
        end

        -- Unified DIVINE-FIRST add order across ALL categories (Hero -> Pet -> Gear -> Secret -> Extras)!
        local added = 0
        for _, entry in ipairs(bundle.ordered) do
            local ar = nil
            if entry.kind == "egg" then ar = invokeRF(RF_Trade, "add", "egg", entry.key, entry.qty)
            elseif entry.kind == "pet" then ar = invokeRF(RF_Trade, "add", "pet", entry.id)
            elseif entry.kind == "gear" then ar = invokeRF(RF_Trade, "add", "gear", entry.id) end
            if ar and ar.ok then added += 1 end
            task.wait(0.06)
        end
        if added == 0 then
            invokeRF(RF_Trade, "cancel")
            State.tradeSession = nil
            State.lastTradeAttemptAt = os.clock() + 30
            return
        end
        task.wait(0.10)
        invokeRF(RF_Trade, "ready", true)
        pushLog(string.format("Trade locked (%d items -> %s)", added, targetPlr.Name), Color3.fromRGB(255, 215, 75))
        local tDone = os.clock()
        while State.tradeSession and (os.clock() - tDone < 20) do task.wait(0.25) end
        if State.tradeSession then invokeRF(RF_Trade, "cancel"); State.tradeSession = nil end
    end)
    State.tradeBusy = false
end

local function stepModeOrchestrator(d)
    if not Config.Enabled or not d then return end
    if (tonumber(d.tut) or 0) < 2 then return end

    if State.mode ~= "infinite" then
        if State.mode == "story" then
            State.statusText = (State.storySubMode == "repeat")
                and ("Rush Lv55: Story Repeat (Lv " .. tostring(d.level or 1) .. "/55)")
                or ("Story Push (Lv " .. tostring(d.level or 1) .. ")")
        else
            State.statusText = "Fighting: " .. State.mode:upper()
        end
        return
    end

    local tp = State.cachedTeamPower
    local now = serverNow(d)

    -- 1. Boss Rush (Beast Egg -> Ten-Tails Secret Pet!)
    if Config.AutoBossRush and RF_Rush and BossRush and not BossRush.Locked and tp >= 25000 then
        local okRest, restLeft = pcall(BossRush.RestLeft, d.rushClearAt, now)
        if okRest and (tonumber(restLeft) or 1) <= 0 and (os.clock() - State.lastBossRushFail > 600) then
            local rushId = (BossRush.Rushes and BossRush.Rushes[1] and BossRush.Rushes[1].id) or "bijuu"
            local rRes = invokeRF(RF_Rush, "start", rushId)
            if rRes and rRes.ok then
                State.mode = "rush"
                State.statusText = "Running Boss Rush (Beast Egg)"
                pushLog("Started Boss Rush (" .. rushId .. ")!", Color3.fromRGB(255, 165, 65))
                return
            end
        end
    end

    -- 2. World Boss (World Boss Loot Bags)
    if Config.AutoWorldBoss and RF_WorldBoss and WorldBoss and tp >= 30000 and (os.clock() - State.lastWorldBossAt > 300) then
        local okUp, isUp = pcall(WorldBoss.Up, now)
        if okUp and isUp then
            State.lastWorldBossAt = os.clock()
            local vRes = invokeRF(RF_WorldBoss, "view")
            if vRes and not vRes.dead then
                local fRes = invokeRF(RF_WorldBoss, "fight")
                if fRes and fRes.ok then
                    State.mode = "gboss"
                    State.statusText = "Fighting World Boss"
                    pushLog("Joined World Boss Fight!", Color3.fromRGB(255, 95, 120))
                    return
                end
            end
        end
    end

    -- 3. Elemental Rush
    if Config.AutoElemRush and RF_Elem and ElemRush and (tonumber(d.elemKeys) or 0) > 0 and tp >= (ElemRush.Rec or 350000) and (os.clock() - State.lastElemRushAt > 180) then
        State.lastElemRushAt = os.clock()
        local firstElem = ElemRush.List and ElemRush.List[1]
        local eKey = (type(firstElem) == "table" and (firstElem.key or firstElem.id)) or firstElem
        if eKey then
            local eRes = invokeRF(RF_Elem, "start", eKey)
            if eRes and eRes.ok then
                State.mode = "erush"
                State.statusText = "Running Elem Rush"
                pushLog("Started Elemental Rush!", Color3.fromRGB(115, 225, 255))
                return
            end
        end
    end

    -- 4. Story Push (New Stages + 3-Star Normal Chapters -> 13 FREE Pet Eggs + Big First-Clear Gems!)
    if Config.AutoStory and RF_Story then
        local nextStage, nextDiff = pickNextStoryStage(d)
        if nextStage then
            State.storySubMode = "push"
            fireRE(RE_Setting, "storyAuto", true)
            local sRes = invokeRF(RF_Story, "start", nextStage, nextDiff)
            if sRes and sRes.ok then
                State.mode = "story"
                State.statusText = string.format("Story Push S%d (D%d)", nextStage, nextDiff)
                pushLog(string.format("Auto Story -> Stage %d (D%d)", nextStage, nextDiff), Color3.fromRGB(140, 235, 160))
                return
            end
        end

        -- 5. Rush Lv 55 Speedrun: repeat highest safe Story stage (3x-6x faster Account XP -> unlock 1.5M Code Gems!)
        if Config.RushLv55 and (tonumber(d.level) or 1) < 55 then
            local repStage, repDiff = pickBestXpRepeatStage(d)
            if repStage then
                State.storySubMode = "repeat"
                fireRE(RE_Setting, "storyAuto", "repeat")
                local rRes = invokeRF(RF_Story, "start", repStage, repDiff)
                if rRes and rRes.ok then
                    State.mode = "story"
                    State.statusText = string.format("Rush Lv55 Repeat S%d (D%d)", repStage, repDiff)
                    pushLog(string.format("Rush Lv55 -> Repeat Stage %d (D%d)", repStage, repDiff), Color3.fromRGB(130, 235, 255))
                    return
                end
            end
        end
        -- 6. Post-Lv55 Endgame: 3-Boss Solo Raid Rotation (Gun Devil / Siege Golem / Twin Devils -> highest Gems/hr & Secret Gear!)
        if Config.EndgameMode == "raid" and (tonumber(d.level) or 1) >= 55 then
            local bestRaid = pickSoloRaid(d)
            if bestRaid then
                fireRE(RE_Setting, "raidAuto", true)
                local cRes = invokeRF(RF_Raid, "create", bestRaid.diff, bestRaid.bossKey)
                if cRes and cRes.ok then
                    local sRes = invokeRF(RF_Raid, "start")
                    if sRes and sRes.ok then
                        State.mode = "raid"
                        State.currentRaidDiff = bestRaid.diff
                        State.currentRaidBoss = bestRaid.bossKey
                        State.statusText = string.format("Solo Raid %s (%s)", bestRaid.bossKey, bestRaid.name)
                        pushLog(string.format("Started Solo Raid: %s [%s]", bestRaid.bossKey, bestRaid.name), Color3.fromRGB(255, 165, 90))
                        return
                    end
                end
            end
        end
    end

    State.statusText = string.format("Farming Infinite | Wave %d", State.currentWave)
end

--====================================================================
--  SECTION 5: CAT HUB KAITUN GUI (SECRET/DIVINE + OPTIMIZER + CODES)
--====================================================================
local function buildGui()
    ensureHighIdentity()
    local parent = (type(gethui) == "function" and gethui()) or CoreGui
    local old = parent:FindFirstChild("CatHub_AnimePixel_Kaitun")
    if old then old:Destroy() end

    local sg = Instance.new("ScreenGui")
    sg.Name = "CatHub_AnimePixel_Kaitun"
    sg.ResetOnSpawn = false
    sg.IgnoreGuiInset = true
    sg.DisplayOrder = 999
    sg.ZIndexBehavior = Enum.ZIndexBehavior.Sibling
    sg.Parent = parent

    local blackBg = Instance.new("Frame")
    blackBg.Name = "UltraSaverBackdrop"
    blackBg.Size = UDim2.fromScale(1, 1)
    blackBg.BackgroundColor3 = Color3.fromRGB(8, 10, 16)
    blackBg.BorderSizePixel = 0
    blackBg.Visible = Config.UltraMapOpt and Config.BlackOverlay
    blackBg.ZIndex = 1
    blackBg.Parent = sg

    local main = Instance.new("Frame")
    main.Name = "CatHubMain"
    main.Size = UDim2.fromOffset(580, 460)
    main.Position = UDim2.new(0.5, -290, 0.5, -230)
    main.BackgroundColor3 = Color3.fromRGB(13, 16, 25)
    main.BorderSizePixel = 0
    main.ZIndex = 10
    main.Parent = sg
    Instance.new("UICorner", main).CornerRadius = UDim.new(0, 12)
    local mainStroke = Instance.new("UIStroke", main)
    mainStroke.Color = Color3.fromRGB(152, 96, 255)
    mainStroke.Thickness = 1.6
    mainStroke.Transparency = 0.25

    local miniBtn = Instance.new("TextButton")
    miniBtn.Name = "CatHubMini"
    miniBtn.Size = UDim2.fromOffset(170, 34)
    miniBtn.Position = UDim2.new(0, 16, 0, 16)
    miniBtn.BackgroundColor3 = Color3.fromRGB(18, 22, 36)
    miniBtn.Text = "CAT HUB  |  KAITUN"
    miniBtn.Font = Enum.Font.GothamBold
    miniBtn.TextSize = 13
    miniBtn.TextColor3 = Color3.fromRGB(235, 225, 255)
    miniBtn.Visible = false
    miniBtn.ZIndex = 20
    miniBtn.Parent = sg
    Instance.new("UICorner", miniBtn).CornerRadius = UDim.new(0, 8)
    local miniStroke = Instance.new("UIStroke", miniBtn)
    miniStroke.Color = Color3.fromRGB(152, 96, 255)
    miniStroke.Thickness = 1.5

    local header = Instance.new("Frame")
    header.Size = UDim2.new(1, 0, 0, 42)
    header.BackgroundColor3 = Color3.fromRGB(19, 23, 38)
    header.BorderSizePixel = 0
    header.ZIndex = 11
    header.Parent = main
    Instance.new("UICorner", header).CornerRadius = UDim.new(0, 12)

    local headerFix = Instance.new("Frame")
    headerFix.Size = UDim2.new(1, 0, 0, 12)
    headerFix.Position = UDim2.new(0, 0, 1, -12)
    headerFix.BackgroundColor3 = Color3.fromRGB(19, 23, 38)
    headerFix.BorderSizePixel = 0
    headerFix.ZIndex = 11
    headerFix.Parent = header

    local titleLbl = Instance.new("TextLabel")
    titleLbl.Size = UDim2.new(1, -180, 0, 22)
    titleLbl.Position = UDim2.fromOffset(14, 4)
    titleLbl.BackgroundTransparency = 1
    titleLbl.Font = Enum.Font.GothamBlack
    titleLbl.TextSize = 15
    titleLbl.TextXAlignment = Enum.TextXAlignment.Left
    titleLbl.TextColor3 = Color3.fromRGB(255, 215, 95)
    titleLbl.Text = "CAT HUB  //  KAITUN ANIME PIXEL MAX"
    titleLbl.ZIndex = 12
    titleLbl.Parent = header

    local subLbl = Instance.new("TextLabel")
    subLbl.Size = UDim2.new(1, -180, 0, 15)
    subLbl.Position = UDim2.fromOffset(14, 24)
    subLbl.BackgroundTransparency = 1
    subLbl.Font = Enum.Font.GothamMedium
    subLbl.TextSize = 11
    subLbl.TextXAlignment = Enum.TextXAlignment.Left
    subLbl.TextColor3 = Color3.fromRGB(150, 164, 196)
    subLbl.Text = "Acc: " .. LP.Name .. "  |  Booting..."
    subLbl.ZIndex = 12
    subLbl.Parent = header

    local function mkHeaderBtn(text, xOff, w, bg)
        local b = Instance.new("TextButton")
        b.Size = UDim2.fromOffset(w, 24)
        b.Position = UDim2.new(1, xOff, 0, 9)
        b.BackgroundColor3 = bg
        b.Font = Enum.Font.GothamBold
        b.TextSize = 11
        b.TextColor3 = Color3.fromRGB(240, 244, 255)
        b.Text = text
        b.ZIndex = 13
        b.Parent = header
        Instance.new("UICorner", b).CornerRadius = UDim.new(0, 6)
        return b
    end

    local btnBlack = mkHeaderBtn("BG: ON", -124, 62, Color3.fromRGB(48, 36, 78))
    local btnMin   = mkHeaderBtn("HIDE", -56, 46, Color3.fromRGB(36, 42, 62))

    do
        local dragging, dragStart, startPos = false, nil, nil
        addConn(header.InputBegan, function(inp)
            if inp.UserInputType == Enum.UserInputType.MouseButton1 or inp.UserInputType == Enum.UserInputType.Touch then
                dragging = true
                dragStart = inp.Position
                startPos = main.Position
            end
        end)
        addConn(UserInputService.InputEnded, function(inp)
            if inp.UserInputType == Enum.UserInputType.MouseButton1 or inp.UserInputType == Enum.UserInputType.Touch then
                dragging = false
            end
        end)
        addConn(UserInputService.InputChanged, function(inp)
            if dragging and (inp.UserInputType == Enum.UserInputType.MouseMovement or inp.UserInputType == Enum.UserInputType.Touch) then
                local delta = inp.Position - dragStart
                main.Position = UDim2.new(startPos.X.Scale, startPos.X.Offset + delta.X, startPos.Y.Scale, startPos.Y.Offset + delta.Y)
            end
        end)
    end

    local function mkCard(x, y, w, h, strokeColor)
        local f = Instance.new("Frame")
        f.Position = UDim2.fromOffset(x, y)
        f.Size = UDim2.fromOffset(w, h)
        f.BackgroundColor3 = Color3.fromRGB(19, 23, 36)
        f.BorderSizePixel = 0
        f.ZIndex = 11
        f.Parent = main
        Instance.new("UICorner", f).CornerRadius = UDim.new(0, 8)
        local st = Instance.new("UIStroke", f)
        st.Color = strokeColor or Color3.fromRGB(45, 54, 82)
        st.Thickness = 1.2
        return f
    end

    local function mkLabel(parentF, x, y, w, h, text, size, color, font, align)
        local l = Instance.new("TextLabel")
        l.Position = UDim2.fromOffset(x, y)
        l.Size = UDim2.fromOffset(w, h)
        l.BackgroundTransparency = 1
        l.Text = text
        l.TextSize = size or 12
        l.TextColor3 = color or Color3.fromRGB(235, 240, 255)
        l.Font = font or Enum.Font.GothamSemibold
        l.TextXAlignment = align or Enum.TextXAlignment.Left
        l.TextYAlignment = Enum.TextYAlignment.Top
        l.TextWrapped = true
        l.ZIndex = 12
        l.Parent = parentF
        return l
    end

    -- CARDS 1 & 2: HEROES & PETS SECRET / DIVINE
    local heroCard = mkCard(12, 52, 274, 118, Color3.fromRGB(70, 235, 165))
    mkLabel(heroCard, 10, 7, 254, 16, "HEROES  |  SECRET & DIVINE", 12, Color3.fromRGB(175, 190, 225), Enum.Font.GothamBlack)
    local lblSecHero  = mkLabel(heroCard, 10, 26, 124, 24, "SECRET: 0 (+0)", 14, Color3.fromRGB(68, 255, 175), Enum.Font.GothamBlack)
    local lblDivHero  = mkLabel(heroCard, 138, 26, 126, 24, "DIVINE: 0 (+0)", 14, Color3.fromRGB(255, 212, 70), Enum.Font.GothamBlack)
    local lblHeroList = mkLabel(heroCard, 10, 52, 254, 60, "Chua co Secret / Divine Hero...", 11, Color3.fromRGB(190, 200, 222), Enum.Font.Gotham)

    local petCard = mkCard(294, 52, 274, 118, Color3.fromRGB(255, 205, 70))
    mkLabel(petCard, 10, 7, 254, 16, "PETS  |  SECRET & DIVINE", 12, Color3.fromRGB(175, 190, 225), Enum.Font.GothamBlack)
    local lblSecPet  = mkLabel(petCard, 10, 26, 124, 24, "SECRET: 0 (+0)", 14, Color3.fromRGB(68, 255, 175), Enum.Font.GothamBlack)
    local lblDivPet  = mkLabel(petCard, 138, 26, 126, 24, "DIVINE: 0 (+0)", 14, Color3.fromRGB(255, 212, 70), Enum.Font.GothamBlack)
    local lblPetList = mkLabel(petCard, 10, 52, 254, 60, "Chua co Secret / Divine Pet...", 11, Color3.fromRGB(190, 200, 222), Enum.Font.Gotham)

    -- CARD 3: LIVE FARM & BEEBOM CODES TELEMETRY
    local statCard = mkCard(12, 178, 556, 74, Color3.fromRGB(58, 72, 110))
    local lblStat1 = mkLabel(statCard, 10, 6, 536, 16, "Gems: 0 (+0/hr)  |  Wave: 1 (Best: 0)  |  Lv: 1  |  Power: 0", 12, Color3.fromRGB(115, 232, 255), Enum.Font.GothamBold)
    local lblStat2 = mkLabel(statCard, 10, 24, 536, 16, "Hero Rolls: 0 (+0)  |  Pet Hatches: 0 (+0)  |  Eggs: 0 Pet / 0 Beast", 11, Color3.fromRGB(220, 228, 245), Enum.Font.GothamSemibold)
    local lblStat3 = mkLabel(statCard, 10, 41, 536, 15, "Uptime: 00m 00s  |  Mode: INFINITE  |  Tier: NORMAL", 11, Color3.fromRGB(162, 174, 205), Enum.Font.Gotham)
    local lblStat4 = mkLabel(statCard, 10, 56, 536, 15, "Codes: 0 Done  |  Next: 60KCCU @Lv15  |  Source: Syncing...", 10, Color3.fromRGB(255, 210, 120), Enum.Font.GothamSemibold)

    -- CARD 4: FPS 5 / CPU / 1GB AUTO RAM MONITOR
    local perfCard = mkCard(12, 260, 556, 52, Color3.fromRGB(92, 135, 255))
    local lblPerf = mkLabel(perfCard, 10, 6, 430, 16, "FPS: 5 (Cap 5)  |  RAM: 0 / 1024 MB  |  Loops Off: 0  |  Cleans: 0", 11, Color3.fromRGB(130, 255, 195), Enum.Font.GothamBold)

    local ramBarBg = Instance.new("Frame")
    ramBarBg.Position = UDim2.fromOffset(10, 28)
    ramBarBg.Size = UDim2.fromOffset(426, 14)
    ramBarBg.BackgroundColor3 = Color3.fromRGB(28, 33, 50)
    ramBarBg.BorderSizePixel = 0
    ramBarBg.ZIndex = 12
    ramBarBg.Parent = perfCard
    Instance.new("UICorner", ramBarBg).CornerRadius = UDim.new(0, 5)

    local ramBarFill = Instance.new("Frame")
    ramBarFill.Size = UDim2.fromScale(0.2, 1)
    ramBarFill.BackgroundColor3 = Color3.fromRGB(70, 230, 160)
    ramBarFill.BorderSizePixel = 0
    ramBarFill.ZIndex = 13
    ramBarFill.Parent = ramBarBg
    Instance.new("UICorner", ramBarFill).CornerRadius = UDim.new(0, 5)

    local btnCleanRam = Instance.new("TextButton")
    btnCleanRam.Position = UDim2.fromOffset(446, 10)
    btnCleanRam.Size = UDim2.fromOffset(100, 32)
    btnCleanRam.BackgroundColor3 = Color3.fromRGB(42, 92, 165)
    btnCleanRam.Font = Enum.Font.GothamBold
    btnCleanRam.TextSize = 11
    btnCleanRam.TextColor3 = Color3.fromRGB(245, 250, 255)
    btnCleanRam.Text = "CLEAN RAM"
    btnCleanRam.ZIndex = 13
    btnCleanRam.Parent = perfCard
    Instance.new("UICorner", btnCleanRam).CornerRadius = UDim.new(0, 6)

    -- CARD 5: QUICK CONTROLS (10 Toggles)
    local ctrlCard = mkCard(12, 320, 556, 64, Color3.fromRGB(64, 52, 98))
    local function mkToggle(col, row, labelText, getVal, onClick)
        local b = Instance.new("TextButton")
        b.Size = UDim2.fromOffset(104, 24)
        b.Position = UDim2.fromOffset(8 + col * 109, 7 + row * 28)
        b.Font = Enum.Font.GothamBold
        b.TextSize = 10
        b.TextColor3 = Color3.fromRGB(245, 248, 255)
        b.ZIndex = 13
        b.Parent = ctrlCard
        Instance.new("UICorner", b).CornerRadius = UDim.new(0, 5)
        local function refreshBtn()
            local v = getVal()
            if type(v) == "boolean" then
                b.Text = labelText .. (v and ": ON" or ": OFF")
                b.BackgroundColor3 = v and Color3.fromRGB(36, 118, 82) or Color3.fromRGB(64, 38, 48)
            else
                b.Text = labelText .. ": " .. tostring(v)
                b.BackgroundColor3 = Color3.fromRGB(54, 52, 108)
            end
        end
        refreshBtn()
        addConn(b.Activated, function()
            onClick()
            refreshBtn()
        end)
        return b
    end

    mkToggle(0, 0, "KAITUN", function() return Config.Enabled end, function()
        Config.Enabled = not Config.Enabled
        pushLog("Kaitun " .. (Config.Enabled and "RESUMED" or "PAUSED"), Color3.fromRGB(255, 220, 90))
    end)
    mkToggle(1, 0, "FPS", function() return Config.FpsCap end, function()
        local idx = table.find(Config.FpsChoices, Config.FpsCap) or 2
        Config.FpsCap = Config.FpsChoices[(idx % #Config.FpsChoices) + 1]
        applyFpsCap()
        pushLog("FPS Cap -> " .. tostring(Config.FpsCap), Color3.fromRGB(120, 235, 255))
    end)
    mkToggle(2, 0, "MAP OPT", function() return Config.UltraMapOpt end, function()
        Config.UltraMapOpt = not Config.UltraMapOpt
        setGameMapVisibility(Config.UltraMapOpt)
        blackBg.Visible = Config.UltraMapOpt and Config.BlackOverlay
        pushLog("Ultra Map Optimizer: " .. (Config.UltraMapOpt and "ON" or "OFF"), Color3.fromRGB(130, 255, 195))
    end)
    mkToggle(3, 0, "TIER", function() return Config.RollTier:upper() end, function()
        local order = { "normal", "gold", "diamond" }
        local idx = table.find(order, Config.RollTier) or 1
        Config.RollTier = order[(idx % #order) + 1]
        pushLog("Roll Tier -> " .. Config.RollTier:upper(), Color3.fromRGB(255, 215, 85))
    end)
    mkToggle(4, 0, "KEEP 1", function() return Config.KeepOnlyOneLowPet end, function()
        Config.KeepOnlyOneLowPet = not Config.KeepOnlyOneLowPet
        pushLog("Keep 1 Rare-Mythic Pet: " .. (Config.KeepOnlyOneLowPet and "ON" or "OFF"), Color3.fromRGB(125, 235, 255))
    end)

    mkToggle(0, 1, "ROLL", function() return Config.AutoRoll end, function() Config.AutoRoll = not Config.AutoRoll end)
    mkToggle(1, 1, "HATCH", function() return Config.AutoHatch end, function() Config.AutoHatch = not Config.AutoHatch end)
    mkToggle(2, 1, "RUSH55", function() return Config.RushLv55 end, function()
        Config.RushLv55 = not Config.RushLv55
        pushLog("Rush Lv55 Mode: " .. (Config.RushLv55 and "ON" or "OFF"), Color3.fromRGB(130, 235, 255))
    end)
    mkToggle(3, 1, "UPGRADE", function() return Config.AutoUpgrades end, function() Config.AutoUpgrades = not Config.AutoUpgrades end)
    mkToggle(4, 1, "BOSSES", function() return Config.AutoBossRush end, function()
        local nv = not Config.AutoBossRush
        Config.AutoBossRush = nv
        Config.AutoWorldBoss = nv
        Config.AutoSecretBoss = nv
        Config.AutoElemRush = nv
    end)

    -- CARD 6: LIVE ACTIVITY LOG
    local logCard = mkCard(12, 392, 556, 58, Color3.fromRGB(42, 48, 70))
    local lblLog = mkLabel(logCard, 8, 6, 540, 48, "Cat Hub Kaitun MAX initialized...", 10, Color3.fromRGB(190, 200, 225), Enum.Font.Code)

    addConn(btnBlack.Activated, function()
        Config.BlackOverlay = not Config.BlackOverlay
        btnBlack.Text = Config.BlackOverlay and "BG: ON" or "BG: OFF"
        blackBg.Visible = Config.UltraMapOpt and Config.BlackOverlay
        setGameMapVisibility(Config.UltraMapOpt)
    end)
    addConn(btnMin.Activated, function()
        State.minimized = true
        main.Visible = false
        miniBtn.Visible = true
    end)
    addConn(miniBtn.Activated, function()
        State.minimized = false
        main.Visible = true
        miniBtn.Visible = false
    end)
    addConn(btnCleanRam.Activated, function()
        task.spawn(cleanMemory, "Manual")
    end)

    State.uiRefs = {
        sg = sg, blackBg = blackBg, main = main, subLbl = subLbl,
        lblSecHero = lblSecHero, lblDivHero = lblDivHero, lblHeroList = lblHeroList,
        lblSecPet = lblSecPet, lblDivPet = lblDivPet, lblPetList = lblPetList,
        lblStat1 = lblStat1, lblStat2 = lblStat2, lblStat3 = lblStat3, lblStat4 = lblStat4,
        lblPerf = lblPerf, ramBarFill = ramBarFill, lblLog = lblLog,
    }
end

--// GUI Updater: runs strictly at identity 8 (NEVER calls asGameThread -> zero capability errors!)
local function updateGui()
    ensureHighIdentity()
    pcall(function()
        local r = State.uiRefs
        if not r or not r.sg or not r.sg.Parent or State.minimized then return end
        local d = getData()
        if d then refreshSecretDivineInventory(d) end

        local uptime = os.clock() - State.startTime
        local gems = (d and tonumber(d.gems)) or 0
        local gemsPerHr = uptime > 15 and math.floor(State.totalGemsEarned / (uptime / 3600)) or 0
        local lv = (d and tonumber(d.level)) or 1
        local bestW = (d and tonumber(d.best)) or 0
        local tp = State.cachedTeamPower
        local totalRolls = (d and tonumber(d.rolls)) or 0
        local totalHatches = (d and tonumber(d.hatches)) or 0
        local petEggs = (d and tonumber(d.petEggs)) or 0
        local beastEggs = (d and tonumber(d.beastEggs)) or 0

        setText(r.subLbl, string.format("Acc: %s  |  %s", LP.Name, State.statusText))
        setText(r.lblSecHero, string.format("SECRET: %d (+%d)", State.ownedSecHero, State.sessionSecHero))
        setText(r.lblDivHero, string.format("DIVINE: %d (+%d)", State.ownedDivHero, State.sessionDivHero))

        local hLines = {}
        if #State.divHeroNames > 0 then table.insert(hLines, "[DIV] " .. table.concat(State.divHeroNames, ", ")) end
        if #State.secHeroNames > 0 then table.insert(hLines, "[SEC] " .. table.concat(State.secHeroNames, ", ")) end
        setText(r.lblHeroList, (#hLines > 0) and table.concat(hLines, "\n") or "Chua co Secret / Divine Hero — dang auto farm & roll...")

        setText(r.lblSecPet, string.format("SECRET: %d (+%d)", State.ownedSecPet, State.sessionSecPet))
        setText(r.lblDivPet, string.format("DIVINE: %d (+%d)", State.ownedDivPet, State.sessionDivPet))

        local pLines = {}
        if #State.divPetNames > 0 then table.insert(pLines, "[DIV] " .. table.concat(State.divPetNames, ", ")) end
        if #State.secPetNames > 0 then table.insert(pLines, "[SEC] " .. table.concat(State.secPetNames, ", ")) end
        setText(r.lblPetList, (#pLines > 0) and table.concat(pLines, "\n") or "Chua co Secret / Divine Pet — dang auto farm & hatch...")

        setText(r.lblStat1, string.format("Gems: %s (+%s/hr)  |  Wave: %d (Best: %d)  |  Lv: %d  |  Power: %s",
            fmtNum(gems), fmtNum(gemsPerHr), State.currentWave, bestW, lv, fmtNum(tp)))
        setText(r.lblStat2, string.format("Hero Rolls: %s (+%s)  |  Pet Hatches: %s (+%s)  |  Eggs: %dP / %dB  |  Sold: %d",
            fmtNum(totalRolls), fmtNum(State.sessionRolls), fmtNum(totalHatches), fmtNum(State.sessionHatches), petEggs, beastEggs, State.sessionPetsSold))
        setText(r.lblStat3, string.format("Uptime: %s  |  Mode: %s  |  Tier: %s  |  Last Clean: %s",
            fmtTime(uptime), State.mode:upper(), Config.RollTier:upper(), State.lastRamDelta ~= "" and State.lastRamDelta or "None yet"))
        setText(r.lblStat4, string.format("Codes: %d Done  |  %s  |  Source: %s",
            State.codesRedeemedCount, nextPendingCodeLabel(lv), State.codeSyncStatus))

        local memMB, luaMB = sampleMemory()
        local ratio = math.clamp(memMB / Config.RamCleanLimitMB, 0.02, 1)
        r.ramBarFill.Size = UDim2.fromScale(ratio, 1)
        if ratio >= 0.85 then
            r.ramBarFill.BackgroundColor3 = Color3.fromRGB(255, 90, 95)
        elseif ratio >= 0.65 then
            r.ramBarFill.BackgroundColor3 = Color3.fromRGB(255, 195, 70)
        else
            r.ramBarFill.BackgroundColor3 = Color3.fromRGB(70, 230, 160)
        end
        setText(r.lblPerf, string.format("FPS: %d (Cap %d)  |  RAM: %.0f / %d MB (Lua %.0fMB)  |  Loops Off: %d  |  Cleans: %d",
            State.measuredFps, Config.FpsCap, memMB, Config.RamCleanLimitMB, luaMB, State.disabledLoopsCount, State.ramCleanCount))

        local logStrs = {}
        for i = 1, math.min(3, #State.logs) do logStrs[i] = State.logs[i].text end
        setText(r.lblLog, table.concat(logStrs, "\n"))
    end)
end

--====================================================================
--  SECTION 6: ANTI-AFK, FPS SAMPLER & CLEANUP REGISTRATION
--====================================================================
addConn(LP.Idled, function()
    if not Config.AutoAntiAfk then return end
    if VirtualUser then
        pcall(function()
            VirtualUser:CaptureController()
            VirtualUser:ClickButton2(Vector2.new())
        end)
    end
end)

do
    local frames, lastSample = 0, os.clock()
    addConn(RunService.RenderStepped, function()
        frames += 1
        local now = os.clock()
        local dt = now - lastSample
        if dt >= 2.0 then
            State.measuredFps = math.floor((frames / dt) + 0.5)
            frames = 0
            lastSample = now
        end
    end)
end

GENV.CatHub_APL_Cleanup = function()
    State.alive = false
    ensureHighIdentity()
    for _, c in ipairs(State.connections) do pcall(c.Disconnect, c) end
    table.clear(State.connections)
    for _, th in ipairs(State.threads) do pcall(task.cancel, th) end
    table.clear(State.threads)
    restoreEngineHooks()
    if State.uiRefs and State.uiRefs.sg then
        pcall(State.uiRefs.sg.Destroy, State.uiRefs.sg)
    end
end

--====================================================================
--  SECTION 7: BOOT SEQUENCE & ULTRA-LOW-CPU SCHEDULERS
--====================================================================
pushLog("Cat Hub Kaitun MAX booted (FPS " .. tostring(Config.FpsCap) .. " | Keep 1 | Beebom Live)", Color3.fromRGB(165, 130, 255))
buildGui()
installEngineHooks()
applyFpsCap()
muteAllAudio()
setGameMapVisibility(Config.UltraMapOpt)

-- Live Beebom code fetch runs async on boot
task.spawn(syncCodesOnline)

local bootData = nil
for _ = 1, 30 do
    bootData = getData()
    if bootData then break end
    task.wait(0.25)
end

if bootData then
    State.startGems = tonumber(bootData.gems) or 0
    State.lastGems = State.startGems
    State.currentWave = tonumber(bootData.wave) or 1
    -- Sync live mode accurately on boot (handles reloads mid-Story!)
    if StoryUI and type(StoryUI.InStory) == "function" then
        local okS, inS = pcall(StoryUI.InStory)
        if okS and inS then
            State.mode = "story"
            State.storySubMode = (bootData.storyAuto == "repeat") and "repeat" or "push"
        end
    end
    refreshTeamPower(bootData)
    refreshSecretDivineInventory(bootData)
    applyServerLowFxSettings(bootData)
    handleTutorial(bootData)
    runClaims(getData() or bootData)
    autoEquipBestTeam(getData() or bootData, false)
    runUpgrades(getData() or bootData)
    refreshTeamPower(getData() or bootData)
end
updateGui()

-- Thread 1: Adaptive Fast Hero Roll + Silent Egg Hatch + Keep-1-Pet Filter + Loot Bags
-- Sleeps 0.45s when Gems/Eggs/Bags are ready (max 1,500 pulls/min on big code dumps!) and 1.8s when idle (lowest CPU!)
addThread(function()
    local d = getData()
    local hasWork = d and (
        (tonumber(d.gems) or 0) >= 1000
        or (tonumber(d.petEggs) or 0) > 0
        or (tonumber(d.beastEggs) or 0) > 0
        or (tonumber(d.wbBags) or 0) > 0
        or (tonumber(d.lootBags) or 0) > 0
        or (tonumber(d.tut) or 0) < 2
    )
    task.wait(hasWork and 0.45 or 1.8)
    if not Config.Enabled or State.tradeBusy or (Config.AutoTrade and isTradeReceiver() and not Config.ReceiverAlsoFarm) then return end
    d = getData()
    if not d then return end
    if (tonumber(d.tut) or 0) < 2 then
        handleTutorial(d)
        return
    end
    stepHeroRoll(d)
    managePets(getData() or d)
    openLootBags(getData() or d)
end)

-- Thread 2: Auto-Trade, Power Cache, Best Team, Upgrades, Level-Aware Codes, Claims & Modes (3.0s tick)
addThread(function()
    local tickNum = 0
    while State.alive do
        task.wait(Config.AutoTrade and 2.0 or 4.0)
        if not Config.Enabled then continue end
        tickNum += 1
        local d = getData()
        if not d then continue end

        stepAutoTrade(d)
        if State.tradeBusy or (Config.AutoTrade and isTradeReceiver() and not Config.ReceiverAlsoFarm) then
            continue
        end

        refreshTeamPower(d)
        autoEquipBestTeam(d, false)
        runUpgrades(d)
        stepAutoCodes(getData() or d)
        stepModeOrchestrator(getData() or d)

        if tickNum % 4 == 0 then
            runClaims(getData() or d)
        end
        if tickNum % 8 == 0 then
            applyServerLowFxSettings(getData() or d)
        end
        if os.clock() - State.lastCodeSyncAt >= Config.CodeSyncInterval then
            task.spawn(syncCodesOnline)
        end
    end
end)

-- Thread 3: GUI Refresh + Auto 1GB RAM Monitor + FPS/3D/RollBrawl Guard (2.5s tick — NEVER touches identity 2!)
addThread(function()
    local secCount = 0
    while State.alive do
        task.wait(2.5)
        secCount += 2.5
        ensureHighIdentity()
        applyFpsCap()
        if Config.UltraMapOpt then
            pcall(function() RunService:Set3dRenderingEnabled(false) end)
        end

        local totalMB, luaMB = sampleMemory()
        if totalMB >= Config.RamCleanLimitMB or luaMB >= Config.LuaHeapLimitMB then
            cleanMemory(totalMB >= Config.RamCleanLimitMB and "1GB Limit" or "Lua Heap")
        elseif secCount % 45 < 2.5 and Config.UltraMapOpt then
            if FXMod and type(FXMod.Kill) == "function" then pcall(FXMod.Kill) end
            if FieldMod and type(FieldMod.Sweep) == "function" then pcall(FieldMod.Sweep) end
        end

        if Config.AutoAntiAfk and secCount % 240 < 2.5 and VirtualUser then
            pcall(function()
                VirtualUser:CaptureController()
                VirtualUser:ClickButton2(Vector2.new())
            end)
        end

        updateGui()
    end
end)

print("[CatHub] Kaitun Anime Pixel A-Z MAX loaded! FPS=" .. tostring(Config.FpsCap) .. " | AutoRAM=" .. tostring(Config.RamCleanLimitMB) .. "MB | LoopsDisabled=" .. tostring(State.disabledLoopsCount))
