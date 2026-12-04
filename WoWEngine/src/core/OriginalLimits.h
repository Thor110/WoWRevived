#pragma once
// (round 516, V034-PLAN.md 2.19) The original executable's fixed limits, measured in WoW.exe (resources/original,
// ENGINE_LIMITS.md "The .ojd files and the executable's counts"). Every editor's baseline level (the original's
// limits, docs/LENS.md) reads its bounds from here, so a bound found or corrected is changed in one place.
// Each is the most an id may be (the table holds ids 0 to it); the comment says where it was found.
#include <string>
#include <vector>

namespace wow::original
{
    // OBJ.ojd's unit table: 0x51A0F0, 1009 records of 0xB0 bytes, cleared by rep stosd of 0xAD6C dwords and walked to
    // 0x5456AC (0x437750); a record's id is read as an s16 and multiplied by 0xB0 with no check (0x437D79)
    constexpr int MaxUnitType = 1008;
    // AI.ojd's per-type table: 0x518B10, 8 bytes a type, cleared to 0x51A0D4 (0x441580): 696 types; written at
    // [id*8+0x518B10] with no check (0x44165A), so id 696 would land on the Martian multiplier at 0x51A0D0
    constexpr int MaxAiType = 695;
    // TEXT.ojd: WText allocates 0x29A8 bytes, 8 a line (0x4144D5): 1333 ids
    constexpr int MaxTextId = 1332;
    // SFX.ojd: SoundDef[0x1C2] of 0x70 bytes at 0x58FE88 (constructed at 0x466A50): 450 ids
    constexpr int MaxSoundId = 449;
    // the samples' cache: 0x1F4 of 0x34 bytes at 0x5898B0
    constexpr int MaxSamples = 500;
    // a sound's variation groups and the samples in each (SoundDef +0x04..+0x3F, counts at +0x40)
    constexpr int SoundGroups = 3, SamplesPerGroup = 5;
    // the war map's sectors: 0xC0 bytes each at 0x4EAE18, 0 (the sea) to 30
    constexpr int MaxSector = 30;
    // pods landed: a pod lands only while +0x4C < 8 (0x41A330)
    constexpr int Pods = 8;
    // a factory's queue (0x4604B0)
    constexpr int QueueEntries = 32;
    // battle units a war map object makes: the game's files make 1-5; a save may say up to 256, more than 5 crash it
    constexpr int BattleUnitsPerCounter = 5;
    // WSelectableObject ids: dword_4F8748[0x8000], handed out from the stack at 0x518748
    constexpr int ObjectIds = 0x8000;
    // the battle view's renderer: maxObj 0x1000 (0x484D00 -> 0x49F240 -> 0x40CF00), a draw-list pool of maxObj x 10
    // nodes (0x44ED50) that gives back null once empty (0x44EE00); x 50 more with [Debug] Edit functionality
    constexpr int BattleViewObjects = 0x1000, BattleDrawNodes = 0x1000 * 10;
    // the war map view's: maxObj 0x400 (0x41C24A)
    constexpr int WarMapViewObjects = 0x400;
    // the battle AI's threat and task slots (+0x47C, +0x470)
    constexpr int BattleAiThreats = 16, BattleAiTasks = 32;
    // spare route nodes ("insertNode: out of extra node space", 0x494220) and the mini-map's unit dots (0x4A1CD0)
    constexpr int RouteSpareNodes = 0x400, MiniMapDots = 0x400;

    // One fixed table, how many ids it holds and how many a game's files use
    struct TableFill
    {
        std::string table;      // "OBJ.ojd unit types"
        int maxId = 0;          // the most the original holds
        int used = 0;           // ids the files use
        int highest = -1;       // the highest id used (-1: none)
        bool Past() const { return highest > maxId; }
    };
    // the four tables a mod's .ojd files fill, from a game folder (OBJ, AI, SFX and TEXT.ojd; a missing file is left out)
    std::vector<TableFill> MeasureFiles(const std::string& gameFolder);
}
