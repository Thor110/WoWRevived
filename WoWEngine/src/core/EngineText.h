// MODERN (docs/MODERN.md "The engine's own text"): the strings the engine adds to the game (the Modern Options
// menu, its rows and tool tips, the save menus' page rows). They are TEXT.ojd strings like the game's own, with ids
// past the game's last (1332): WoWLauncher appends the install's language's to its TEXT.ojd (src/install), and the
// engine reads them from there, falling back to the English here when a TEXT.ojd doesn't have them.
//
// The game itself has room for 1333 ids and no more (0x414410), so a TEXT.ojd with these in must not be given to
// the original game: it would write past its table. The files in resources/ (WoWRevived's) are left as they are;
// only the copy in the engine's install gets them.
//
// The texts here are UTF-8; in TEXT.ojd they are Latin-1, as all of its text is (every character used is in it).
// The tool tips have no line breaks: the menu wraps them.
#pragma once
#include <cstddef>
#include <string>
#include <string_view>

namespace wow::enginetext
{
    // (update 310) a text's first `token` (the game's and the engine's texts use %s) replaced by the value
    inline std::string FillText(std::string text, std::string_view value, std::string_view token = "%s")
    {
        if (const auto at = text.find(token); at != std::string::npos) text.replace(at, token.size(), value);
        return text;
    }

    enum Language { English, French, German, Italian, Spanish, Languages };

    enum Id
    {
        First = 1400,
        ModernOptions = 1400,
        UpgradedBuildings, StickyPopups, StatusStrip, SelectionKeys, MoreSaves, BattleZoom, EnhancedAssets,
        OriginalDisplay, Windowed, Stretch, SystemPointer, MusicPlayback, MenuFade, DiscordPresence,     // 1401-1414
        RecordInput, PlayRecording, HudScale, NextSaves, PreviousSaves,                                   // 1415-1419
        MenuScale,                                                                                        // 1420 (231)
        TipFirst = 1421,            // a row's tool tip is its id + 20
        TipOffset = 20,
        // the civil wars (docs/MODERN.md "The civil wars", update 236): the main menu's entries, and what the
        // Load menu shows after a civil war's name
        HumanCivilWar = 1450, MartianCivilWar, HumanCivilWarTag, MartianCivilWarTag,                     // 1450-1453
        // the debriefing's lines that name the other faction (0x4AB / 0x4AC), for a war within one
        EnemyEliminated, EnemyOccupying,                                                                  // 1454-1455
        // the Modern Gameplay menu (update 246): its rows and title; their tips are their ids + 20 (1476-1478)
        UnlimitedBuilding = 1456, BridgesFireBack, ModernGameplay,                                       // 1456-1458
        KeepBuildings = 1459,                                                                             // 1459 (266); its tip 1479
        // custom campaigns (update 246, docs/CUSTOM.md): the main menu's entry and its menu's heading, its rows
        CustomCampaigns = 1460, ResumeCustom, NoCustomCampaigns, NextCampaigns, PreviousCampaigns,      // 1460-1464
        SaveUnreadable,                                                                                   // 1465 (248)
        BridgesStayBroken,                                                                                // 1466 (249); its tip 1486
        // a civil war's sides (update 261): the menu's heading, then each side, whose tip (+20) says where it starts
        ChooseSide = 1467, HumanRebels, HumanLoyalists, MartianResistance, MartianImperialists,          // 1467-1471; tips 1488-1491
        // a custom campaign's briefing (update 264)
        BeginCampaign = 1472, NextPage, PreviousPage,                                                     // 1472-1474
        SkipBriefings = 1475,                                                                             // 1475 (266); its tip 1495
        CdMusicVolume = 1496,                                                                             // 1496 (268): Sound Control's slider
        AutoResolve = 1497,                                                                               // 1497 (270): Battle Options' bottom button
        DesignedBy = 1498,                                                                                // 1498 (272): a custom campaign's author, %s
        // (1499-1503: the multiplayer menu's captions until update 286, now the game's own, gametext below)
        // a network match (update 282): the host's and the joining player's menus, the questions and notes
        MpCampaign = 1504, MpNewCampaign, MpSpeed, MpSpeedOriginal, MpSpeedHost, MpSpeedEither, MpSpeedAgreed,
        MpPause, MpPauseOff, MpPauseEither, MpPauseAgreed, MpBriefings, MpShown, MpSkipped, MpConnection,
        MpDirect, MpRelay, MpPort, MpRelayServer, MpStartHosting, MpWaitingFor, MpJoinAt, MpRelayCode,
        MpConnectingRelay, MpAddressOrCode, MpJoin, MpConnecting, MpLanGames, MpHostOptions, MpSides, MpHumans,
        MpMartians, MpAccept, MpWrongSide, MpFrequency, MpEnded, MpWaitingPlayer, MpOutOfStep, MpAsks,
        MpAskPause, MpAskResume, MpAskSpeed, MpAskTimeOn, MpAskTimeOff, MpAskAdvance, MpAskReturn,
        MpAskResolve, MpDeclined, MpAgreed, MpLapsed, MpPauseMatch, MpResumeMatch, MpPaused, MpSay, MpNoSaves,
        MpLeave, MpAsked, MpCantHost, MpCantJoin, MpPlayerJoined, MpChatHint,   // 1504-1564
        MpResynced = 1565,                                                                                // 1565 (283)
        MpVisitBlocks = 1566, MpOtherVisiting, MpPausedToBuild,                                           // 1566-1568 (283)
        MpSide = 1569, MpCivilSides,                                                                      // 1569-1570 (284)
        MpAsksBox = 1571,                                                                                 // 1571 (285)
        MpVisitPausing = 1572, MpVisitNoPause,                                                            // 1572-1573 (291)
        MpSwitchedSide = 1574,                                                                            // 1574 (293)
        WarMapBuilding = 1575, NoFreeSite,                                                                // 1575-1576 (294); the first's tip 1595
        MpBusy = 1577,                                                                                    // 1577 (299)
        MpOwnBusy = 1578,                                                                                 // 1578 (300)
        MpBattleSettled = 1579, MpHeldByYou, MpHeldByThem, MpHeldByNoOne,                                 // 1579-1582 (306)
        // the skirmishes (docs/SKIRMISH.md, update 309): the menu's rows and values, and the result
        Skirmish = 1610, SkSide, SkRole, SkDefend, SkAttack, SkSector, SkTime, SkForces, SkSmall, SkMedium,  // 1610-1619
        SkLarge, SkBase, SkOutpost, SkBaseFull, SkFortress, SkYourWeapons, SkTheirWeapons, SkGeneration,     // 1620-1627
        SkPerObject, SkTypesOwn, SkSeed, SkNewSeed, SkStart, SkRandom, SkHumans, SkMartians,                 // 1628-1635
        SkHeld, SkFell, SkTook, SkRepelled, SkAgain, SkNewBattle, SkCouldNot, SkVictory, SkDefeat,           // 1636-1644
        SkWarMap, SkBalance, SkEven, SkAhead, SkBehind, SkFoothold, SkBattle, SkKind,                        // 1645-1652
        SkReplay = 1653, SkLastReplay,                                                                       // 1653-1654
        // the editor (update 310, docs/SKIRMISH.md "The editor")
        EdEditor = 1655, EdOn, EdOff, EdComputer, EdHotseat, EdComputerPlays, EdSaveEditor, EdChooseSave,    // 1655-1662
        EdNoSaves, EdSwitched, EdMultiplayer, EdCivil, EdCustom, EdNext, EdOpened,                          // 1663-1669
        SkWeapons = 1670,                                                                                    // 1670 (310)
        SkBeyondOriginal = 1671, SkPlayAnyway,                                                               // 1671-1672 (330)
        // the colour picker (update 332, PLAN I10)
        CoColours = 1673, CoHumans, CoMartians, CoCivilOther, CoOriginal, CoAbout,                           // 1673-1678
        CoAboutGame, CoRandom,                                                                               // 1679-1680 (336)
        CoAlike,                                                                                             // 1681 (341)
        AiMenu, AiOriginal, AiDepth, AiDepthOriginal, AiAbout,                                               // 1682-1686 (342)
        DefaultSettings,                                                                                     // 1687 (342)
        RcHeading, RcUnreadable, RcNewer, RcCheat, RcTicks, RcStart, RcOtherGame, RcNotBattle,               // 1688-1695 (344)
        DfMenu, DfSlider, DfEasiest, DfEasy, DfOriginal, DfHard, DfHardest, DfAbout,                         // 1696-1703 (345)
        EdNewSave, EdNewSaveName, EdNoNewSave,                                                               // 1704-1706 (347)
        GmCredits,                                                                                           // 1707 (347)
        KyScrollUp, KyScrollDown, KyScrollLeft, KyScrollRight, KyTop, KyBottom, KyCentreSector, KyUnitsView, KyConstructionsView, KyResources1, KyResources2, KyResources3, KyNextView, KyResearch, KyStopClock, KyMessages, KyMinimap, KyCentreSelection, KyPreviousUnit, KyNextUnit, KyHalt, KyZoomIn, KyZoomOut, KyZoomReset, KyMenu, KyWarHeading, KyBattleHeading, KyPress, KyToBattle, KyToWar, KyReset, KyFixed, KyMore,   // 1708-1740 (350, the Keys screen)
        EdNewHuman, EdNewMartian, EdStatusHumans, EdStatusMartians,                                         // 1741-1744 (351)
        EdEditSector, EdHeldBy, EdRemove, EdAddHuman, EdAddMartian, EdNoOne,                                 // 1745-1750 (351)
        EdAdd, EdAddHumanBuilding, EdAddHumanResource, EdAddMartianBuilding, EdAddMartianResource, EdGame,   // 1751-1756 (352)
        EdDate, EdDayOn, EdMonthOn, EdResearchHuman, EdResearchMartian, EdDone, EdNotDone, EdAllDone,         // 1757-1764 (352)
        EdMakeCampaign, EdMakerPreface, EdFromHumanStart, EdFromMartianStart, EdRandomHumans, EdRandomMartians,   // 1765-1770 (354)
        EdSaveAsCampaign, EdCampaignName, EdCampaignAuthor, EdSaveCampaignNow, EdCampaignSaved, EdNoCivilCampaign, EdCampaignNotSaved,   // 1771-1777 (354)
        SkMore, SkMoreWarMap, SkMoreHeading, SkAttackStrength, SkDefenders, SkAttackFrom, SkFromAnySector, SkMoreAbout, SkMoreAboutWarMap,   // 1778-1786 (355)
        MpSpeedConstant, MpConstantSpeed,                                                                    // 1787-1788 (round 361)
        BmLeaveArea,                                                                                         // 1789 (round 361)
        CoCampaignsOriginal, CoCampaignsMine,                                                                // 1790-1791 (round 362)
        CoPreset, CoPresetDusk, CoPresetDesert, CoPresetArctic, CoPresetRoyal, CoPresetForest, CoPresetEmber,   // 1792-1798 (round 362)
        CoSeeInBattle,                                                                                       // 1799 (round 363)
        CoModels, CoModelsNone,                                                                              // 1800-1801 (round 364)
        CoDump, CoDumped,                                                                                    // 1802-1803 (round 365)
        MoMenu, MoAbout, MoNone, MoOn, MoOff, MoNext,                                                         // 1804-1809 (round 366)
        MvKind, MvSectors, MvResume, MvName, MvAbout,                                                         // 1810-1814 (round 369)
        PrMenu, PrAbout, PrOriginal, PrDefaults, PrAllModern, PrDone,                                         // 1815-1820 (round 369)
        EeMenu, EeSeed, EeWidth, EeHeight, EeLand, EeIslands, EeRough, EePlay, EeDumpSeed, EeDumpMod,           // 1821-1830 (round 371)
        EeFile, EeWritten, EeNone, EeHelp, EeRow, EeMaking,                                                   // 1831-1836 (round 371)
        EeLands, EeLandsOriginal, EeLandsMade,                                                                // 1837-1839 (round 372)
        EePicked, EeMoved, EeUndone,                                                                          // 1840-1842 (round 374)
        EdMultiverse,                                                                                         // 1843 (round 374)
        EePack, EePacking, EePacked, EeBeyond,                                                                // 1844-1847 (round 376)
        EeFractal, EeFractalLand, EeFractalSea, EeFractalBorders, EeFiles,                                    // 1848-1852 (round 378)
        EeMapEditor, EeMapHelp, EeAdded, EeCut, EeSize, EeCustom,                                             // 1853-1858 (round 379)
        EeReset, EeNewSeed,                                                                                   // 1859-1860 (round 380)
        EeGrown, PrRestore, PrRestoreSure, PrRestoreWarn, PrRestored,                                         // 1861-1865 (round 382)
        EeJellyOn, EeJellyOff, EeLandPull, PrKeepMenu, PrKept, PrReset,                                       // 1866-1871 (round 383)
        EeOriginalEarth, EeOriginalAbout,                                                                     // 1872-1873 (round 384)
        KyBattleEditorHeading, KyWarEditorHeading, KyEdRaise, KyEdLower, KyEdFlatten, KyEdWater, KyEdPod,     // 1874-1880 (round 385)
        KyEdFractal, KyEdNextFractal, KyMapAdd, KyMapCut, KyMapLarger, KyMapSmaller, KyMapWider,              // 1881-1887 (round 385)
        KyMapNarrower, KyMapReset, KyMapNewSeed, KyMapSide, KyMapJelly, KyMapLandPull, KyMapUndo,             // 1888-1894 (round 385)
        EdGroupMore, EdGroupLess, EdGroupWithin, EdGroupPast,                                                 // 1895-1898 (round 387)
        MoMasterTurnOn, MoMasterTurnOff,                                                                      // 1899-1900 (round 387)
        EeBorderMoved, EeMerged, KyMapMerge,                                                                  // 1901-1903 (round 388)
        EeStateSpace,                                                                                         // 1904 (round 389)
        EeEdgeRough, KyMapEdge, EeEdgeFractal, EeEdgeNoFractal, KyMapEdgeFractal,                            // 1905-1909 (round 392)
        EdUndo, EdUndone, EdSureText, EdSureYes,                                                              // 1910-1913 (round 393)
        EeTranslate, EeTranslated,                                                                            // 1914-1915 (round 393)
        EeExplain, EeExplainHeading, EeExplainMore,                                                           // 1916-1918 (round 394)
        KyEdPlace, EdMoreTypes,                                                                               // 1919-1920 (round 395)
        ArSectorYours, ArSectorLost,                                                                          // 1921-1922 (round 398)
        PrClean, PrCleanSure, PrCleanWarn, PrCleaned,                                                         // 1923-1926 (round 398)
        DmLine1, DmLine2,                                                                                     // 1927-1928 (round 400)
        DmFact,                                                                                               // 1929 (round 401)
        SsHeading, SsShape, SsBars, SsAbout, SsKey,                                                           // 1930-1934 (round 402)
        SsChart, SsPie, SsLines, SsGain,                                                                      // 1935-1938 (round 403)
        EePaintSea, EePaintLand, KyMapPaint,                                                                  // 1939-1941 (round 404)
        EarthOriginal, EarthCounts,                                                                           // 1942-1943 (round 409)
        KyEdClone,                                                                                            // 1944 (round 409)
        KyEdSites,                                                                                            // 1945 (round 411)
        CoIcon, CoIconNone,                                                                                   // 1946-1947 (round 414)
        EdForOriginal, EdForOriginalDone, EdForOriginalNot,                                                   // 1948-1950 (round 429)
        CoVision, CoVisNormal, CoVisProtan, CoVisDeutan, CoVisTritan,                                         // 1951-1955 (round 431)
        MoHdGet,                                                                                              // 1956 (round 431)
        PdCount, PdInterval, PdCountTip, PdIntervalTip,                                                       // 1957-1960 (round 437)
        SkFaction, SkEnemy, SkRoleRow, SkOtherFaction, SkOwnFaction,                                          // 1961-1965 (round 450)
        DrBrush, DrFill, DrSmaller, DrLarger, DrUndo, DrRedo, DrWhole, DrMake, DrBack, DrReshape, DrSeedEarth,  // 1966-1976 (round 451)
        DrHelp, DrStatus, DrSea, DrSectorN, DrMade, DrTooFew, DrUnsaved, DrNewSector, DrDrawnNote, DrStray,    // 1977-1986
        DrHomeHumans, DrHomeMartians, DrNewSeed, DrEditors, DrHomeSetH, DrHomeSetM, DrNewSeedDone,           // 1987-1993 (round 453)
        EdsHeading, EdsDraw, EdsWarMap, EdsBattleMap, EdsAi, EdsOjd, EdsNotYet, EdsPickSector, EdsStarting,  // 1994-2002
        EdsHelp, EdsNoGame, EdsCtrl, DrHomesNow,                                                              // 2003-2006
        DrPlace, DrBorder, DrPlaced, DrFull, DrBorderSea, DrToolHelp,                                         // 2007-2012 (round 454)
        DrAdd, DrAdded, DrLandOnly, DrAddHelp, DrPlaceHelp, DrBorderHelp, DrShape,                            // 2013-2019
        DrSplit, DrMerge, DrRemove, DrEven, DrShake, DrLock, DrRenumber, DrWheel, DrWheelZoom, DrWheelAdd, DrWheelGrow, DrRandom, DrOn, DrOff, DrPoint, DrPointMouse, DrPointSelected, DrScripts, DrMore, DrLess,   // 2020-2039 (round 455)
        DrSplitDone, DrMerged, DrRemoved, DrEvened, DrShaken, DrLocked, DrUnlocked, DrRenumbered, DrLockedNo, DrSplitHelp, DrMergeHelp, DrRemoveHelp, DrLockHelp, DrWheelHelp, DrScriptRun, DrScriptBad, DrNoScripts, DrScriptsHeading,   // 2040-2057 (round 455)
        DrSize, DrSizeIn, DrSizeMap, DrSizeScreen, DrSmooth, DrRoughen, DrCoast, DrMirror, DrView, DrViewFlat, DrViewRelief, DrMirrored, DrSmoothHelp, DrRoughenHelp, DrCoastHelp, DrMakeFirst, DrBattleFor,   // 2058-2074 (round 456)
        EdPlacePod,                                                                                           // 2075 (round 461)
        KyBuildList, KyBigMap, KyEdPlaceMenu,                                                                 // 2076-2078 (round 463)
        PdSector, PdLoad, PdSectorTip, PdLoadTip, PdDrawn, PdLoadScout, PdLoadHandling, PdLoadDigging, PdSectorN,  // 2079-2087 (round 475)
        PdPick, PdRequests, PdRequestsTip, PdReqOff, PdReqBuild,                                             // 2088-2092 (round 476)
        PdReqResearch, PdResName, PdResearching, PdResearched, PdItemName,                                    // 2093-2097 (round 477)
        PdPageName, PdPageText, ResNoImage,                                                                  // 2098-2100 (round 477)
        SuAttackers, SuDefenders, SuAllDrawn, SuChosen, SuNumber, SuDrawn, SuNever, SuReset, SuShow,           // 2101-2109 (round 478)
        SuBuilders, SuAbout, SuCheckTip, SuNumberTip, SuBuildersTip,                                          // 2110-2114 (round 478)
        WmMoved, WmMoveNo, WmMovedKept,                                                                      // 2115-2117 (round 479)
        BeEdPaused, BeEdWaiting, KyEdPause,                                                                  // 2118-2120 (round 480)
        WmHolding, WmPlaced, KyWarBuildings,                                                                 // 2121-2123 (round 481)
        PlUndone, PlRedone, PlNoUndo, PlSetOff,                                                              // 2124-2127 (round 482)
        EdHomeHere, EdHomeIs, EdHomeMoved,                                                                   // 2128-2130 (round 483)
        DrMove, DrMoved, DrMoveHelp,                                                                          // 2131-2133 (round 484)
        UrHeading, UrHealth, UrSight, UrSpeed, UrBuild, UrResearch, UrMost, UrPutBack, UrSave, UrSaved,      // 2134-2143 (round 486)
        UrPick, UrHelp, KyEdUnitRecords,                                                                     // 2144-2146
        EdEverythingElse, EdSceneryHere, EdSceneryAll, EdTenOn, KyEdNodes,                                   // 2147-2151 (round 487)
        AtHeading, AtStrength, AtStrengthOf, AtPick, AtHelp, AtNextPage, AtTypes, AtPutBack, KyEdAiTables,     // 2152-2160 (round 488)
        TxHeading, TxGameIs, TxPick, TxHelp, TxName, TxResearchName, TxResearching, TxResearched, TxAll,       // 2161-2169 (round 489)
        KyEdTexts,                                                                                            // 2170
        AeHeading, AeSummary, AeCounts, AeHow, AeHow1, AeHow2, AeHow3, AeHow4,   // 2171-2226 (round 490, the AI editor)
        AeHow5, AeHow6, AeClass1, AeClass2, AeClass3, AeClass4, AeClass5, AeClass6,
        AeClass7, AeAbout1, AeAbout2, AeAbout3, AeAbout4, AeAbout5, AeAbout6, AeAbout7,
        AeTypes, AeSitesOf, AeLevelOriginal, AeLevelEngine, AeCheck, AeCheckOk, AeProblems, AeApply,
        AeApplied, AeSaveGame, AeSavedGame, AeUndo, AeReload, AeClass, AeStrength, AeStrengthIs,
        AeBytes, AeRemoveType, AeAddType, AeSector, AeAddSite, AeSiteType, AePoint, AeRemoveSite,
        AeSiteAbout, AePickType, AeOutOfRange, AeNext, AeBack, AeSideHumans, AeSideMartians, AeNoFile,
        EdsText, EdsObj, EdsSfx, OdHeadText, OdHeadObj, OdHeadSfx, OdAboutText, OdAboutObj,   // 2227-2269 (round 491, the TEXT, OBJ and SFX editors)
        OdAboutSfx, OdHow, OdHowAll, OdHowText, OdHowObj, OdHowSfx, OdTexts, OdUnits,
        OdGraphics, OdSectors, OdDayTimes, OdArrows, OdSettings, OdSounds, OdGoTo, OdRecords,
        OdAddRecord, OdPickOp, OdCopy, OdRemove, OdLine, OdBadValue, OdPlay, OdSpokenWith,
        OdSpeaks, OdUsedBy, OdAiEntry, OdNoAi, OdGoText, OdGoUnit, OdGoSound, OdSavedGame,
        OdNoFile, OdChanged, OdNextStart,
        OdCheckSave, OdGo, RpNoSave,                                                                          // 2270-2272
        DrMost, EePastOriginal,                                                                               // 2273-2274 (round 492)
        ExWarn, ExReplace, ExReplaceKept, ExPack, ExPods,                                                     // 2275-2279 (round 493)
        KyWarEditSector,                                                                                      // 2280 (round 494)
        DrViewWar,                                                                                            // 2281 (round 495)
        HudLayout, HudOriginal, HudMirrored, HudFlipped, HudBoth, HudLayoutTip,                               // 2282-2287 (round 502)
        MenuLayout, MenuLayoutTip,                                                                            // 2288-2289 (round 504)
        SbSaved, SbHeading, SbNone, SbLoaded, SbTip,                                                          // 2290-2294 (round 507)
        ScChains, ScHeading, ScRow, ScNone, ScNext, ScAdd, ScAdded, ScDone,                                   // 2295-2302 (round 508)
        NeNeutral, NeAsBalance, NeNone, NeAll, NeTip,                                                         // 2303-2307 (round 509)
        HmHumans, HmMartians, HmOriginal, HmTip,                                                              // 2308-2311 (round 511)
        SvOpen, SvHeading, SvEconomyTip, SvEfficiency, SvEfficiencyTip, SvReadOnly, SvNotNumber,              // 2312-2318 (round 522)
        TcForest, TcMeadow, TcSand, TcRock, TcSnow, TcMarsh, TcRedWeed, TcShallows, TcDeep,                  // 2319-2327 (round 527)
        EeTintColour, EeTintPainted, EeTintUnseen, KyMapTint,                                                 // 2328-2331 (round 527)
        TxColours, TxAbout, TxGroup, TxGrMenus, TxGrMessages, TxGrBriefing, TxGrResearch, TxOriginal,         // 2332-2339 (round 528)
        TxMenuHeading, TxMenuItems, TxMenuStatic, TxGlowFirst, TxGlowLast, TxMessageText, TxInfoPage,          // 2340-2346
        TxBoxDetail, TxBoxCommand, TxBrSector, TxBrHeading, TxBrDetail, TxReCurrent, TxReNormal, TxReNew,      // 2347-2354
        TxReHeading, TxReProposal, TxReDetail, TxReSpec, TxReEnh,                                             // 2355-2359
        RlHeading, RlAbout, RlLight, RlHeight, RlDither, RlShallows, RlOriginal,                              // 2360-2366
        EeLandsScenery,                                                                                       // 2367 (round 534)
        EeLandsTowns,                                                                                         // 2368 (round 539)
        EeLandsVillages,                                                                                      // 2369 (round 541)
        SkSidesRow, SkBaseEach, SkEachAgainst,                                                                // 2370-2372 (round 554)
        MpSkirmish, MpSetUpSkirmish, MpUseSkirmish, MpSkirmishLine, MpSkirmishOver, MpSkirmishTip,            // 2373-2378 (round 555)
        DsWatch3D, DsWatchNever, DsWatchDemos, DsWatchReplays, DsWatchBoth, DsReplayClock, DsOn, DsOff,       // 2379-2386 (round 555)
        DsHideHud, DsHideReplays, DsHideAll, DsWatchTip, DsClockTip, DsHideTip, CoThirdSide, CoFourthSide,     // 2387-2394
        CoMoreColours,                                                                                        // 2395
        SkBotsRow, SkBotsShared, SkBotsOwn, SkBotsTip, SkBotsEach,                                            // 2396-2400
        MenuFile, MenuFileOff, MenuFileWritten, MenuFileRead, MenuFileTip,                                    // 2401-2405
        SsRow, SsOrders, SsFull, SsTip,                                                                       // 2406-2409 (round 560)
        DmMenu, DmAbout, DmAfter, DmMinutes, DmSeen, DmHalf, DmEditors, DmNow, DmLine,                        // 2410-2418
        DmQuiet, DmSeconds, DmMusic, DmLandsRandom,                                                           // 2419-2422
        MpRow, MpBeside, MpMargin, MpTip,                                                                     // 2423-2426
        KyEdRoad, KyEdRailway, KyEdBridge,                                                                    // 2427-2429 (round 561)
        EdsRoadWidth, EdsRailWidth, EdsRoadCurves, EdsBrushes,                                                // 2430-2433 (round 561)
        OpRow, OpNone, OpHome, OpFront, OpTip,                                                                // 2434-2438 (round 562)
        HmDragRow, HmDragTip, HmSwap,                                                                         // 2439-2441 (round 563)
        HmIslandRow, HmIslandTip,                                                                             // 2442-2443 (round 563)
        CaMenu, CaTip, CaFliers, CaFlierLoad, CaBoats, CaBoatLoad, CaHelp,                                     // 2444-2450 (round 564)
        DrBreak, DrBreakDone, DrBreakHelp,                                                                    // 2451-2453 (round 566)
        MsRow, MsDealt, MsBySize, MsFar,                                                                      // 2454-2457 (round 567)
        SsButton, SsTable, SsCount, SsCountBase, SsCountOptions, SsCountPlay,                                 // 2458-2463 (round 568)
        MgRow, MgSame,                                                                                        // 2464-2465 (round 570)
        GiRow, GiCrowded, GiAlways, GiTip,                                                                    // 2466-2469 (round 571)
        DmKeys, DmPaused, DmTaken, DmFavoured, DmTakeRow, DmTakeTip,                                          // 2470-2475 (round 572)
        BtPaused, PkRow, PkTip,                                                                               // 2476-2478 (round 572)
        CuUnload, CuBattle, CuHold, CuHelp,                                                                   // 2479-2482 (round 573)
        CsRow, CsFliers, CsBoats, CsBoth, CsTip,                                                              // 2483-2487 (round 574)
        CaBalloons, CaBalloonLoad, CaTable,                                                                   // 2488-2490 (round 575)
        Last = 2490,
    };

    // (update 286, the owner) the network game's captions are the original's own, from TEXT.ojd, in every language
    namespace gametext
    {
        constexpr int NetworkCampaign = 0x3FF;      // "Network Campaign": the main menu's entry and its menu's heading
        constexpr int StartNetworkGame = 0x40D;     // "Start Network Game": hosting a match
        constexpr int JoinNetworkCampaign = 0x400;  // "Join Network Campaign"
        constexpr int LoadNetworkCampaign = 0x40E;  // "Load Network Campaign"
    }

    struct Entry { int id; const char* text[Languages]; };

    inline constexpr Entry Table[] = {
        { ModernOptions, { "Modern Options", "Options modernes", "Moderne Optionen", "Opzioni moderne", "Opciones modernas" } },
        { UpgradedBuildings, { "Upgraded buildings in battle", "Bâtiments améliorés", "Ausgebaute Gebäude", "Edifici potenziati", "Edificios mejorados" } },   // (round 415: the column's width in four languages)
        { StickyPopups, { "Popup menus stay open", "Menus contextuels fixes", "Kontextmenüs bleiben offen", "Menu a comparsa fissi", "Menús emergentes fijos" } },
        { StatusStrip, { "War map status strip", "Barre d'état de la carte", "Statusleiste der Karte", "Barra di stato della mappa", "Barra de estado del mapa" } },
        { SelectionKeys, { "Group keys and Shift select", "Touches de groupe et Maj", "Gruppentasten und Umschalt", "Tasti gruppo e Maiusc", "Teclas de grupo y Mayús" } },
        { MoreSaves, { "More save slots", "Plus d'emplacements", "Mehr Speicherplätze", "Più slot di salvataggio", "Más ranuras de guardado" } },
        { BattleZoom, { "Battle zoom (+, -, wheel, R)", "Zoom (+, -, molette, R)", "Zoom (+, -, Mausrad, R)", "Zoom (+, -, rotellina, R)", "Zoom (+, -, rueda, R)" } },
        { EnhancedAssets, { "Enhanced assets", "Graphismes améliorés", "Verbesserte Grafik", "Risorse migliorate", "Interfaz mejorada" } },
        { OriginalDisplay, { "Original display settings", "Affichage d'origine", "Originale Anzeigeoptionen", "Impostazioni video originali", "Ajustes de pantalla originales" } },
        { Windowed, { "Play in a window", "Jouer en fenêtre", "Im Fenster spielen", "Gioca in finestra", "Jugar en ventana" } },
        { Stretch, { "Stretch the picture", "Étirer l'image", "Bild strecken", "Allarga l'immagine", "Estirar la imagen" } },
        { SystemPointer, { "System mouse pointer", "Pointeur du système", "System-Mauszeiger", "Puntatore di sistema", "Puntero del sistema" } },
        { MusicPlayback, { "Music playback", "Lecture de musique", "Musikwiedergabe", "Riproduzione musicale", "Reproducción de música" } },
        { MenuFade, { "Fade between menus", "Fondu entre les menus", "Menüs überblenden", "Dissolvenza tra i menu", "Fundido entre menús" } },
        { DiscordPresence, { "Discord rich presence", "Présence Discord", "Discord-Status", "Stato su Discord", "Presencia en Discord" } },
        { RecordInput, { "Record input", "Enregistrer les actions", "Eingaben aufzeichnen", "Registra i comandi", "Grabar las acciones" } },
        { PlayRecording, { "Play a recording", "Lire un enregistrement", "Aufzeichnung abspielen", "Riproduci registrazione", "Reproducir grabación" } },
        { HudScale, { "HUD scale", "Taille de l'interface", "HUD-Größe", "Scala interfaccia", "Escala de la interfaz" } },
        { NextSaves, { "Next Saves", "Sauvegardes suivantes", "Nächste Spielstände", "Salvataggi successivi", "Partidas siguientes" } },
        { PreviousSaves, { "Previous Saves", "Sauvegardes précédentes", "Vorherige Spielstände", "Salvataggi precedenti", "Partidas anteriores" } },
        { MenuScale, { "Menu scale", "Taille des menus", "Menügröße", "Scala dei menu", "Escala de los menús" } },
        { HumanCivilWar, { "Human Civil War", "Guerre civile humaine", "Menschlicher Bürgerkrieg", "Guerra civile umana", "Guerra civil humana" } },
        { MartianCivilWar, { "Martian Civil War", "Guerre civile martienne", "Marsianischer Bürgerkrieg", "Guerra civile marziana", "Guerra civil marciana" } },
        { HumanCivilWarTag, { "(Human Civil War)", "(Guerre civile humaine)", "(Menschlicher Bürgerkrieg)", "(Guerra civile umana)", "(Guerra civil humana)" } },
        { MartianCivilWarTag, { "(Martian Civil War)", "(Guerre civile martienne)", "(Marsianischer Bürgerkrieg)", "(Guerra civile marziana)", "(Guerra civil marciana)" } },
        { EnemyEliminated, { "The enemy in this sector was eliminated.", "L'ennemi a été éliminé dans ce secteur.", "Der Feind in diesem Sektor wurde vernichtet.", "Il nemico in questo settore è stato eliminato.", "El enemigo de este sector ha sido eliminado." } },
        { EnemyOccupying, { "The enemy is occupying this sector.", "L'ennemi occupe ce secteur.", "Der Feind hält diesen Sektor besetzt.", "Il nemico occupa questo settore.", "El enemigo ocupa este sector." } },

        { UpgradedBuildings + TipOffset, {
            "Buildings upgraded on the war map fight as their new level in battle. The original game keeps them at the level they were built at.",
            "Les bâtiments améliorés sur la carte de guerre combattent à leur nouveau niveau. Le jeu d'origine les laisse au niveau de leur construction.",
            "Auf der Kriegskarte ausgebaute Gebäude kämpfen auf ihrer neuen Stufe. Das Originalspiel belässt sie auf der Stufe, auf der sie gebaut wurden.",
            "Gli edifici potenziati sulla mappa di guerra combattono al nuovo livello. Il gioco originale li lascia al livello a cui sono stati costruiti.",
            "Los edificios mejorados en el mapa de guerra luchan con su nuevo nivel. El juego original los deja en el nivel con el que se construyeron." } },
        { StickyPopups + TipOffset, {
            "The right button's menu stays open when the button is let go, and an item is chosen with a click. The original needs the button held.",
            "Le menu du bouton droit reste ouvert quand le bouton est relâché, et un élément se choisit d'un clic. Le jeu d'origine demande de garder le bouton enfoncé.",
            "Das Menü der rechten Maustaste bleibt offen, wenn die Taste losgelassen wird, und ein Eintrag wird per Klick gewählt. Im Original muss die Taste gehalten werden.",
            "Il menu del tasto destro resta aperto quando il tasto viene rilasciato e una voce si sceglie con un clic. Nell'originale il tasto va tenuto premuto.",
            "El menú del botón derecho sigue abierto al soltar el botón y una opción se elige con un clic. El original exige mantener el botón pulsado." } },
        { StatusStrip + TipOffset, {
            "Shows the name of the sector or button under the mouse along the bottom of the war map.",
            "Affiche en bas de la carte de guerre le nom du secteur ou du bouton sous la souris.",
            "Zeigt am unteren Rand der Kriegskarte den Namen des Sektors oder der Schaltfläche unter der Maus.",
            "Mostra in fondo alla mappa di guerra il nome del settore o del pulsante sotto il mouse.",
            "Muestra en la parte inferior del mapa de guerra el nombre del sector o del botón bajo el ratón." } },
        { SelectionKeys + TipOffset, {
            "In battle: Ctrl and a digit keeps the selection, the digit brings it back, pressed again it looks at it. Shift adds to the selection.",
            "Au combat : Ctrl et un chiffre mémorisent la sélection, le chiffre la rappelle, une seconde pression la montre. Maj ajoute à la sélection.",
            "Im Kampf: Strg und eine Ziffer merkt sich die Auswahl, die Ziffer holt sie zurück, nochmals gedrückt zeigt sie sie. Umschalt fügt zur Auswahl hinzu.",
            "In battaglia: Ctrl e una cifra memorizzano la selezione, la cifra la richiama, premuta di nuovo la mostra. Maiusc aggiunge alla selezione.",
            "En batalla: Ctrl y un número guardan la selección, el número la recupera y, pulsado otra vez, la muestra. Mayús añade a la selección." } },
        { MoreSaves + TipOffset, {
            "The Load and Save menus turn pages of five saves instead of stopping at five.",
            "Les menus de chargement et de sauvegarde tournent des pages de cinq sauvegardes au lieu de s'arrêter à cinq.",
            "Die Menüs zum Laden und Speichern blättern in Seiten zu je fünf Spielständen, statt bei fünf aufzuhören.",
            "I menu di caricamento e salvataggio sfogliano pagine di cinque salvataggi invece di fermarsi a cinque.",
            "Los menús de cargar y guardar pasan páginas de cinco partidas en lugar de detenerse en cinco." } },
        { BattleZoom + TipOffset, {
            "Zoom the battle map with + and - or the mouse wheel. R puts it back.",
            "Zoome sur la carte de combat avec + et - ou la molette. R rétablit la vue.",
            "Zoomt die Schlachtkarte mit + und - oder dem Mausrad. R stellt die Ansicht wieder her.",
            "Ingrandisce la mappa di battaglia con + e - o con la rotellina. R ripristina la vista.",
            "Amplía el mapa de batalla con + y - o con la rueda del ratón. R restablece la vista." } },
        { EnhancedAssets + TipOffset, {
            "This setting enables the enhanced user interface assets. ( This adds a little more colour depth to the interface. ) From the next start.",
            "Ce paramètre active les ressources d'interface utilisateur améliorées. (Cela ajoute un peu plus de profondeur de couleur à l'interface.) Au prochain démarrage.",
            "Diese Einstellung aktiviert die erweiterten Benutzeroberflächenelemente. (Dadurch wird die Farbtiefe der Benutzeroberfläche etwas erhöht.) Ab dem nächsten Start.",
            "Questa impostazione abilita gli elementi grafici avanzati dell'interfaccia utente. (Ciò aggiunge una maggiore profondità di colore all'interfaccia.) Dal prossimo avvio.",
            "Esta configuración habilita los recursos mejorados de la interfaz de usuario. ( Esto añade un poco más de profundidad de color a la interfaz. ) Desde el próximo inicio." } },
        { OriginalDisplay + TipOffset, {
            "Puts back the 8 bit and 16 bit colour choices and the lights switch in Display Settings. They do nothing useful on a modern system.",
            "Rétablit les choix de couleurs 8 bits et 16 bits et l'option des lumières dans les paramètres d'affichage. Ils ne servent à rien sur un système moderne.",
            "Stellt die Auswahl von 8-Bit- und 16-Bit-Farben und den Lichtschalter in den Anzeigeoptionen wieder her. Auf einem modernen System sind sie nutzlos.",
            "Ripristina le scelte di colore a 8 e 16 bit e l'opzione delle luci nelle impostazioni video. Su un sistema moderno non servono a nulla.",
            "Recupera las opciones de color de 8 y 16 bits y el interruptor de luces en los ajustes de pantalla. En un sistema moderno no sirven de nada." } },
        { Windowed + TipOffset, {
            "Play in a window instead of filling the screen. Alt and Enter also switches between the two.",
            "Joue dans une fenêtre au lieu de remplir l'écran. Alt et Entrée basculent aussi entre les deux.",
            "Spielt in einem Fenster statt im Vollbild. Alt und Eingabe wechselt ebenfalls zwischen beiden.",
            "Gioca in una finestra invece che a schermo intero. Anche Alt e Invio passano dall'una all'altro.",
            "Juega en una ventana en lugar de ocupar toda la pantalla. Alt e Intro también cambian entre ambas." } },
        { Stretch + TipOffset, {
            "Stretch the picture to fill the whole screen. Off, it keeps its shape, with bars at the sides.",
            "Étire l'image pour remplir tout l'écran. Désactivé, elle garde ses proportions, avec des bandes sur les côtés.",
            "Streckt das Bild auf den ganzen Bildschirm. Ausgeschaltet behält es seine Form, mit Balken an den Seiten.",
            "Allarga l'immagine fino a riempire lo schermo. Se disattivato, mantiene le proporzioni, con bande ai lati.",
            "Estira la imagen hasta llenar la pantalla. Desactivado, conserva su proporción, con bandas a los lados." } },
        { SystemPointer + TipOffset, {
            "Use the system's mouse pointer instead of the game's own.",
            "Utilise le pointeur de souris du système au lieu de celui du jeu.",
            "Verwendet den Mauszeiger des Systems statt des spieleigenen.",
            "Usa il puntatore del mouse di sistema invece di quello del gioco.",
            "Usa el puntero del ratón del sistema en lugar del propio del juego." } },
        { MusicPlayback + TipOffset, {
            "Enabling this will allow the music to continue playing when the window loses focus.",
            "L'activation de cette option permettra à la musique de continuer à jouer lorsque la fenêtre perd le focus.",
            "Wenn dies aktiviert ist, wird die Musik weitergespielt, wenn das Fenster den Fokus verliert.",
            "L'abilitazione di questa opzione consentirà alla musica di continuare a suonare quando la finestra perde il focus.",
            "Activar esto permitirá que la música siga sonando cuando la ventana pierda el foco." } },
        { MenuFade + TipOffset, {
            "The original game's short fade through a flat colour each time a menu changes.",
            "Le bref fondu du jeu d'origine par une couleur unie à chaque changement de menu.",
            "Die kurze Überblendung des Originalspiels über eine Farbfläche bei jedem Menüwechsel.",
            "La breve dissolvenza del gioco originale attraverso un colore uniforme a ogni cambio di menu.",
            "El breve fundido del juego original a través de un color liso cada vez que cambia el menú." } },
        { DiscordPresence + TipOffset, {
            "Shows on Discord what you are doing in the game. From the next start.",
            "Affiche sur Discord ce que vous faites dans le jeu. Au prochain démarrage.",
            "Zeigt auf Discord, was Sie gerade im Spiel tun. Ab dem nächsten Start.",
            "Mostra su Discord che cosa stai facendo nel gioco. Dal prossimo avvio.",
            "Muestra en Discord lo que haces en el juego. Desde el próximo inicio." } },
        { RecordInput + TipOffset, {
            "Records every key and mouse action from now into Playback.1 in the game folder, the original game's own demo recording. Untick to stop.",
            "Enregistre dès maintenant chaque touche et action de la souris dans Playback.1, dans le dossier du jeu : l'enregistrement de démo du jeu d'origine. Décochez pour arrêter.",
            "Zeichnet ab jetzt jede Taste und Mausaktion in Playback.1 im Spielordner auf, die Demoaufzeichnung des Originalspiels. Zum Beenden abwählen.",
            "Registra da ora ogni tasto e azione del mouse in Playback.1 nella cartella del gioco, la registrazione demo del gioco originale. Deseleziona per fermare.",
            "Graba desde ahora cada tecla y acción del ratón en Playback.1, en la carpeta del juego: la grabación de demostración del juego original. Desmarca para detenerla." } },
        { PlayRecording + TipOffset, {
            "Plays a recording back. Start it from the same place the recording was made. Escape stops it.",
            "Rejoue un enregistrement. Lancez-le de l'endroit où il a été fait. Échap l'arrête.",
            "Spielt eine Aufzeichnung ab. Starten Sie sie an derselben Stelle, an der sie aufgenommen wurde. Esc beendet sie.",
            "Riproduce una registrazione. Avviala dallo stesso punto in cui è stata fatta. Esc la ferma.",
            "Reproduce una grabación. Iníciala desde el mismo sitio en que se hizo. Esc la detiene." } },
        { HudScale + TipOffset, {
            "The size of the maps' panels: the minimap, the icons, the menus and the calendar.",
            "La taille des panneaux des cartes : la minicarte, les icônes, les menus et le calendrier.",
            "Die Größe der Kartenanzeigen: Minikarte, Symbole, Menüs und Kalender.",
            "La dimensione dei pannelli delle mappe: la minimappa, le icone, i menu e il calendario.",
            "El tamaño de los paneles de los mapas: el minimapa, los iconos, los menús y el calendario." } },
        { UnlimitedBuilding, { "Unlimited building", "Construction illimitée", "Unbegrenzter Bau", "Costruzione illimitata", "Construcción ilimitada" } },
        { BridgesFireBack, { "Full control on bridges", "Contrôle total sur les ponts", "Volle Kontrolle auf Brücken", "Controllo totale sui ponti", "Control total en los puentes" } },
        { CustomCampaigns, { "Custom Campaigns", "Campagnes personnalisées", "Eigene Feldzüge", "Campagne personalizzate", "Campañas personalizadas" } },
        { ResumeCustom, { "Resume Custom Campaign", "Reprendre une campagne personnalisée", "Eigenen Feldzug fortsetzen", "Riprendi campagna personalizzata", "Reanudar campaña personalizada" } },
        { NoCustomCampaigns, { "No custom campaigns", "Aucune campagne personnalisée", "Keine eigenen Feldzüge", "Nessuna campagna personalizzata", "No hay campañas personalizadas" } },
        { BeginCampaign, { "Begin Campaign", "Commencer la campagne", "Feldzug beginnen", "Inizia la campagna", "Comenzar la campaña" } },
        { NextPage, { "Next Page", "Page suivante", "Nächste Seite", "Pagina successiva", "Página siguiente" } },
        { PreviousPage, { "Previous Page", "Page précédente", "Vorherige Seite", "Pagina precedente", "Página anterior" } },
        { ChooseSide, { "Choose Side", "Choisir son camp", "Seite wählen", "Scegli la fazione", "Elegir bando" } },
        { HumanRebels, { "The Rebels", "Les Rebelles", "Die Rebellen", "I Ribelli", "Los Rebeldes" } },
        { HumanLoyalists, { "The Loyalists", "Les Loyalistes", "Die Loyalisten", "I Lealisti", "Los Leales" } },
        { MartianResistance, { "Martian Resistance", "Résistance martienne", "Marsianischer Widerstand", "Resistenza marziana", "Resistencia marciana" } },
        { MartianImperialists, { "Martian Imperialists", "Impérialistes martiens", "Marsianische Imperialisten", "Imperialisti marziani", "Imperialistas marcianos" } },
        { HumanRebels + TipOffset, {
            "Scotland's forces, from a new base in the Grampian Mountains, against London.",
            "Les forces de l'Écosse, depuis une nouvelle base dans les monts Grampians, contre Londres.",
            "Schottlands Truppen, von einer neuen Basis in den Grampian Mountains aus, gegen London.",
            "Le forze della Scozia, da una nuova base nei monti Grampiani, contro Londra.",
            "Las fuerzas de Escocia, desde una nueva base en los montes Grampianos, contra Londres." } },
        { HumanLoyalists + TipOffset, {
            "London's forces, holding the rest of Britain, against the rising in Scotland.",
            "Les forces de Londres, qui tiennent le reste de la Grande-Bretagne, contre le soulèvement en Écosse.",
            "Londons Truppen, die den Rest Britanniens halten, gegen den Aufstand in Schottland.",
            "Le forze di Londra, che tengono il resto della Gran Bretagna, contro la rivolta in Scozia.",
            "Las fuerzas de Londres, que dominan el resto de Gran Bretaña, contra el alzamiento en Escocia." } },
        { MartianResistance + TipOffset, {
            "The Martians who would spare the Earth, from London: their weed grows green.",
            "Les Martiens qui épargneraient la Terre, depuis Londres : leur herbe pousse verte.",
            "Die Marsianer, die die Erde verschonen wollen, von London aus: ihr Kraut wächst grün.",
            "I marziani che vorrebbero risparmiare la Terra, da Londra: la loro erba cresce verde.",
            "Los marcianos que quieren salvar la Tierra, desde Londres: su hierba crece verde." } },
        { MartianImperialists + TipOffset, {
            "The Martians who hold to the conquest, from their base in the Grampian Mountains: the red weed spreads.",
            "Les Martiens fidèles à la conquête, depuis leur base des monts Grampians : l'herbe rouge se répand.",
            "Die Marsianer, die an der Eroberung festhalten, von ihrer Basis in den Grampian Mountains aus: das rote Kraut breitet sich aus.",
            "I marziani fedeli alla conquista, dalla loro base nei monti Grampiani: l'erba rossa si diffonde.",
            "Los marcianos fieles a la conquista, desde su base en los montes Grampianos: la hierba roja se extiende." } },
        { KeepBuildings, { "Enemy bases outlast their HQ", "Les bases ennemies survivent à leur QG", "Feindliche Basen überdauern ihr HQ", "Le basi nemiche sopravvivono al loro QG", "Las bases enemigas sobreviven a su cuartel" } },
        { KeepBuildings + TipOffset, {
            "When the enemy's command building is destroyed, its other buildings and its units stay to be fought, instead of exploding.",
            "Quand le bâtiment de commandement ennemi est détruit, ses autres bâtiments et ses unités restent à combattre au lieu d'exploser.",
            "Wird das feindliche Kommandogebäude zerstört, bleiben seine anderen Gebäude und Einheiten stehen und müssen bekämpft werden, statt zu explodieren.",
            "Quando l'edificio di comando nemico è distrutto, gli altri edifici e le unità restano da combattere invece di esplodere.",
            "Cuando se destruye el edificio de mando enemigo, sus demás edificios y unidades siguen en pie para combatirlos, en vez de estallar." } },
        { MpCampaign, { "Campaign: %s", "Campagne : %s", "Feldzug: %s", "Campagna: %s", "Campaña: %s" } },
        { MpNewCampaign, { "New campaign", "Nouvelle campagne", "Neuer Feldzug", "Nuova campagna", "Nueva campaña" } },
        { MpSpeed, { "Speed: %s", "Vitesse : %s", "Tempo: %s", "Velocità: %s", "Velocidad: %s" } },
        { MpSpeedOriginal, { "as the original", "comme l'original", "wie im Original", "come l'originale", "como el original" } },
        { MpSpeedHost, { "the host's", "celle de l'hôte", "die des Gastgebers", "quella dell'host", "la del anfitrión" } },
        { MpSpeedEither, { "either player's", "celle de chaque joueur", "die beider Spieler", "quella di entrambi", "la de cualquier jugador" } },
        { MpSpeedAgreed, { "agreed", "d'un commun accord", "nach Absprache", "concordata", "de mutuo acuerdo" } },
        { MpSpeedConstant, { "constant (speed %s)", "constante (vitesse %s)", "konstant (Tempo %s)", "costante (velocità %s)", "constante (velocidad %s)" } },
        { CoPreset, { "Preset: %s", "Préréglage : %s", "Voreinstellung: %s", "Preimpostazione: %s", "Preajuste: %s" } },
        { CoPresetDusk, { "Dusk", "Crépuscule", "Dämmerung", "Crepuscolo", "Anochecer" } },
        { CoPresetDesert, { "Desert", "Désert", "Wüste", "Deserto", "Desierto" } },
        { CoPresetArctic, { "Arctic", "Arctique", "Arktis", "Artico", "Ártico" } },
        { CoPresetRoyal, { "Royal", "Royal", "Königlich", "Reale", "Real" } },
        { CoPresetForest, { "Forest", "Forêt", "Wald", "Foresta", "Bosque" } },
        { CoPresetEmber, { "Ember", "Braise", "Glut", "Brace", "Brasa" } },
        { CoModels, { "See them on their models", "Les voir sur leurs modèles", "An ihren Modellen ansehen", "Vederli sui modelli", "Verlos en sus modelos" } },
        { CoModelsNone, { "The models couldn't be drawn (WoWEngine.log says why).", "Les modèles n'ont pas pu être dessinés (WoWEngine.log dit pourquoi).", "Die Modelle konnten nicht gezeichnet werden (WoWEngine.log sagt, warum).", "Impossibile disegnare i modelli (WoWEngine.log spiega perché).", "No se pudieron dibujar los modelos (WoWEngine.log dice por qué)." } },
        { MoMenu, { "Mods", "Mods", "Mods", "Mod", "Mods" } },
        { MoAbout, { "Each folder in Mods (in the main folder) changes the game's files it has, laid out as the reskin dump. Turned on or off here, used from the next start; where two change one file, the higher one wins. README-MODS.txt says more.", "Chaque dossier de Mods (dans le dossier principal) remplace les fichiers du jeu qu'il contient, rangés comme l'extraction pour modification. Activé ou non ici, utilisé au prochain lancement ; si deux changent un même fichier, celui du haut l'emporte. README-MODS.txt en dit plus.", "Jeder Ordner in Mods (im Hauptordner) ersetzt die Spieldateien, die er enthält, geordnet wie der Export zum Umgestalten. Hier an- oder ausgeschaltet, ab dem nächsten Start benutzt; ändern zwei dieselbe Datei, gilt der obere. Mehr in README-MODS.txt.", "Ogni cartella in Mods (nella cartella principale) sostituisce i file del gioco che contiene, ordinati come l'esportazione per modifiche. Attivata o no qui, usata dal prossimo avvio; se due cambiano lo stesso file, vince quella più in alto. Altro in README-MODS.txt.", "Cada carpeta de Mods (en la carpeta principal) sustituye los archivos del juego que contiene, ordenados como la exportación para modificar. Activada o no aquí, usada desde el próximo inicio; si dos cambian el mismo archivo, gana la de más arriba. Más en README-MODS.txt." } },
        { MoNone, { "No mods yet: put a mod's folder in Mods, in the main folder.", "Aucun mod : placez le dossier d'un mod dans Mods, dans le dossier principal.", "Noch keine Mods: den Ordner eines Mods in Mods im Hauptordner legen.", "Nessun mod: metti la cartella di un mod in Mods, nella cartella principale.", "Aún no hay mods: pon la carpeta de un mod en Mods, en la carpeta principal." } },
        { MoOn, { "on", "activé", "an", "attivo", "activado" } },
        { MoOff, { "off", "désactivé", "aus", "disattivato", "desactivado" } },
        { MoNext, { "More mods", "Plus de mods", "Weitere Mods", "Altri mod", "Más mods" } },
        { MvKind, { "Experimental: Multiverse", "Expérimental : Multivers", "Experimentell: Multiversum", "Sperimentale: Multiverso", "Experimental: Multiverso" } },
        { EeMenu, { "Earth editor", "Éditeur de terre", "Welten-Editor", "Editor della terra", "Editor de tierras" } },
        { EeSeed, { "Seed: %s", "Graine : %s", "Startwert: %s", "Seme: %s", "Semilla: %s" } },
        { EeWidth, { "Width: %s", "Largeur : %s", "Breite: %s", "Larghezza: %s", "Anchura: %s" } },
        { EeHeight, { "Height: %s", "Hauteur : %s", "Höhe: %s", "Altezza: %s", "Altura: %s" } },
        { EeLand, { "Land: %s", "Terres : %s", "Land: %s", "Terra: %s", "Tierra: %s" } },
        { EeIslands, { "Islands: %s", "Iles : %s", "Inseln: %s", "Isole: %s", "Islas: %s" } },
        { EeRough, { "Roughness: %s", "Rugosité : %s", "Rauheit: %s", "Asperità: %s", "Aspereza: %s" } },
        { EePlay, { "Play this earth", "Jouer cette terre", "Diese Welt spielen", "Gioca questa terra", "Jugar esta tierra" } },
        { EeDumpSeed, { "Dump the seed", "Extraire la graine", "Startwert speichern", "Esporta il seme", "Guardar la semilla" } },
        { EeDumpMod, { "Dump as a mod", "Extraire en mod", "Als Mod speichern", "Esporta come mod", "Guardar como mod" } },
        { EeFile, { "Seed file: %s", "Fichier de graine : %s", "Startwert-Datei: %s", "File del seme: %s", "Archivo de semilla: %s" } },
        { EeWritten, { "Written: %s", "Écrit : %s", "Geschrieben: %s", "Scritto: %s", "Escrito: %s" } },
        { EdMultiverse, { "%s (Multiverse)", "%s (Multivers)", "%s (Multiversum)", "%s (Multiverso)", "%s (Multiverso)" } },
        { EePicked, { "%s: now click where its middle goes.", "%s : cliquez où va son centre.", "%s: jetzt dorthin klicken, wo seine Mitte hin soll.", "%s: ora clicca dove va il suo centro.", "%s: ahora haz clic donde va su centro." } },
        { EeMoved, { "Moved: the borders formed round it again. Backspace undoes.", "Déplacé : les frontières se refont autour. Retour arrière annule.", "Verschoben: die Grenzen bilden sich neu. Rücktaste macht es rückgängig.", "Spostato: i confini si riformano. Backspace annulla.", "Movido: las fronteras se rehacen. Retroceso deshace." } },
        { EeMapEditor, { "War map editor", "Éditeur de carte de guerre", "Kriegskarten-Editor", "Editor della mappa di guerra", "Editor del mapa de guerra" } },
        { EeMapHelp, { "Drag a sector to move it, the wheel to grow it; A adds, Delete cuts; + - size, [ ] shape; R resets, N new seed; H side, T look; Backspace undoes; Esc back.", "Glissez un secteur pour le déplacer, la molette pour l'agrandir ; A ajoute, Suppr retire ; + - taille, [ ] forme ; R remet, N graine ; H camp, T style ; Retour arrière annule ; Échap.", "Sektor ziehen zum Verschieben, Mausrad zum Wachsen; A fügt hinzu, Entf entfernt; + - Größe, [ ] Form; R zurück, N Startwert; H Seite, T Aussehen; Rücktaste rückgängig; Esc.", "Trascina un settore per spostarlo, la rotellina per ingrandirlo; A aggiunge, Canc toglie; + - dimensione, [ ] forma; R azzera, N seme; H fazione, T aspetto; Backspace annulla; Esc.", "Arrastre un sector para moverlo, la rueda para agrandarlo; A añade, Supr quita; + - tamaño, [ ] forma; R restablece, N semilla; H bando, T aspecto; Retroceso deshace; Esc." } },
        { EeStateSpace, { "About 10^%s earths and maps the original can play, 10^%s for WoW Engine.", "Environ 10^%s terres et cartes pour l'original, 10^%s pour WoW Engine.", "Etwa 10^%s Welten und Karten fürs Original, 10^%s für WoW Engine.", "Circa 10^%s terre e mappe per l'originale, 10^%s per WoW Engine.", "Unas 10^%s tierras y mapas para el original, 10^%s para WoW Engine." } },
        { EeBorderMoved, { "The border moved: one sector grew into the other.", "Frontière déplacée : un secteur a grandi sur l'autre.", "Grenze verschoben: ein Sektor wuchs in den anderen.", "Confine spostato: un settore è cresciuto nell'altro.", "Frontera movida: un sector creció sobre el otro." } },
        { EeEdgeRough, { "Border roughness: %s of 100", "Rugosité de la frontière : %s sur 100", "Rauheit der Grenze: %s von 100", "Asperità del confine: %s su 100", "Aspereza de la frontera: %s de 100" } },
        { EeEdgeFractal, { "The fractal along this border: %s", "La fractale le long de cette frontière : %s", "Das Fraktal entlang dieser Grenze: %s", "Il frattale lungo questo confine: %s", "El fractal a lo largo de esta frontera: %s" } },
        { EeEdgeNoFractal, { "Choose the earth's fractal first (the earth editor).", "Choisissez d'abord la fractale du monde (l'éditeur du monde).", "Zuerst das Fraktal der Erde wählen (der Erd-Editor).", "Scegli prima il frattale del mondo (l'editor del mondo).", "Elige primero el fractal del mundo (el editor del mundo)." } },
        { KyMapEdgeFractal, { "Fractal along a border (Shift: none)", "Fractale le long d'une frontière (Maj : aucune)", "Fraktal entlang einer Grenze (Umschalt: keins)", "Frattale lungo un confine (Maiusc: nessuno)", "Fractal en una frontera (Mayús: ninguno)" } },
        { KyMapEdge, { "Roughen a border (Shift: smooth)", "Frontière plus rugueuse (Maj : lisse)", "Grenze rauer (Umschalt: glatter)", "Confine più aspro (Maiusc: liscio)", "Frontera más áspera (Mayús: lisa)" } },
        { EeMerged, { "Merged into its neighbour.", "Fusionné avec son voisin.", "Mit dem Nachbarn vereint.", "Unito al vicino.", "Unido a su vecino." } },
        { KyMapMerge, { "Merge a sector", "Fusionner un secteur", "Sektor vereinen", "Unisci un settore", "Unir un sector" } },
        { MoMasterTurnOn, { "WoW Engine's options: turn them on", "Options de WoW Engine : les activer", "WoW Engine-Optionen einschalten", "Opzioni di WoW Engine: attivale", "Opciones de WoW Engine: activarlas" } },
        { MoMasterTurnOff, { "The original game only (new options hidden)", "Le jeu original seul (options masquées)", "Nur das Originalspiel (neue Optionen aus)", "Solo il gioco originale (opzioni nascoste)", "Solo el juego original (opciones ocultas)" } },   // (round 415: the menu's width)
        { EdGroupMore, { "One more to the group (%s now)", "Un de plus au groupe (%s)", "Einer mehr in der Gruppe (jetzt %s)", "Uno in più nel gruppo (ora %s)", "Uno más al grupo (ahora %s)" } },
        { EdGroupLess, { "One fewer (%s now)", "Un de moins (%s)", "Einer weniger (jetzt %s)", "Uno in meno (ora %s)", "Uno menos (ahora %s)" } },
        { EdGroupWithin, { "%s in the group: within the original game's %s", "%s dans le groupe : dans les %s du jeu original", "%s in der Gruppe: innerhalb der %s des Originalspiels", "%s nel gruppo: entro i %s del gioco originale", "%s en el grupo: dentro de los %s del juego original" } },
        { EdGroupPast, { "%s in the group: past the original game's %s, it would crash there (WoW Engine plays it)", "%s dans le groupe : au-delà des %s du jeu original, qui planterait (WoW Engine le joue)", "%s in der Gruppe: über den %s des Originalspiels, es würde abstürzen (WoW Engine spielt es)", "%s nel gruppo: oltre i %s del gioco originale, che andrebbe in crash (WoW Engine lo gioca)", "%s en el grupo: más allá de los %s del juego original, que fallaría (WoW Engine lo juega)" } },
        { KyBattleEditorHeading, { "The battle map editor's keys", "Touches de l'éditeur de bataille", "Tasten des Schlachtkarten-Editors", "Tasti dell'editor di battaglia", "Teclas del editor de batalla" } },
        { KyWarEditorHeading, { "The war map editor's keys", "Touches de l'éditeur de carte de guerre", "Tasten des Kriegskarten-Editors", "Tasti dell'editor della mappa di guerra", "Teclas del editor del mapa de guerra" } },
        { KyEdRaise, { "Raise the ground", "Élever le sol", "Boden anheben", "Alza il terreno", "Elevar el terreno" } },
        { KyEdLower, { "Lower the ground", "Abaisser le sol", "Boden absenken", "Abbassa il terreno", "Bajar el terreno" } },
        { KyEdFlatten, { "Flatten the ground", "Aplanir le sol", "Boden einebnen", "Spiana il terreno", "Aplanar el terreno" } },
        { KyEdWater, { "Water or land", "Eau ou terre", "Wasser oder Land", "Acqua o terra", "Agua o tierra" } },
        { KyEdPod, { "Land a pod", "Poser une capsule", "Kapsel landen", "Fai atterrare una capsula", "Aterrizar una cápsula" } },
        { KyEdFractal, { "Stamp the fractal", "Appliquer la fractale", "Fraktal stempeln", "Imprimi il frattale", "Estampar el fractal" } },
        { KyEdNextFractal, { "Next fractal", "Fractale suivante", "Nächstes Fraktal", "Frattale successivo", "Fractal siguiente" } },
        { KyMapAdd, { "Add a sector", "Ajouter un secteur", "Sektor hinzufügen", "Aggiungi un settore", "Añadir un sector" } },
        { KyMapCut, { "Cut a sector", "Retirer un secteur", "Sektor entfernen", "Togli un settore", "Quitar un sector" } },
        { KyMapLarger, { "Larger", "Plus grand", "Größer", "Più grande", "Más grande" } },
        { KyMapSmaller, { "Smaller", "Plus petit", "Kleiner", "Più piccolo", "Más pequeño" } },
        { KyMapWider, { "Wider", "Plus large", "Breiter", "Più largo", "Más ancho" } },
        { KyMapNarrower, { "Narrower", "Plus étroit", "Schmaler", "Più stretto", "Más estrecho" } },
        { KyMapReset, { "Reset the hand edits", "Annuler les retouches", "Handänderungen zurücksetzen", "Azzera le modifiche", "Restablecer las ediciones" } },
        { KyMapNewSeed, { "A new seed", "Nouvelle graine", "Neuer Startwert", "Nuovo seme", "Nueva semilla" } },
        { KyMapSide, { "The other side's look", "L'aspect de l'autre camp", "Ansicht der anderen Seite", "L'aspetto dell'altra fazione", "El aspecto del otro bando" } },
        { KyMapJelly, { "Jelly drag on or off", "Glissement souple oui ou non", "Weiches Ziehen an oder aus", "Trascinamento morbido sì o no", "Arrastre blando sí o no" } },
        { KyMapLandPull, { "The land's pull", "Attraction du relief", "Zug vom Gelände", "Attrazione del terreno", "Atracción del terreno" } },
        { KyMapUndo, { "Undo", "Annuler", "Rückgängig", "Annulla", "Deshacer" } },
        { EeOriginalEarth, { "the original's (30)", "l'original (30)", "das Original (30)", "l'originale (30)", "el original (30)" } },
        { EeOriginalAbout, { "The original game's British Isles: its 30 sectors, you against the computer. Step Sectors for a made earth.", "Les îles Britanniques du jeu original : ses 30 secteurs, vous contre l'ordinateur. Changez Secteurs pour une terre faite.", "Die Britischen Inseln des Originalspiels: 30 Sektoren, du gegen den Computer. Sektoren ändern für eine erzeugte Welt.", "Le isole britanniche del gioco originale: 30 settori, tu contro il computer. Cambia Settori per una terra creata.", "Las islas británicas del juego original: sus 30 sectores, usted contra el ordenador. Cambie Sectores para una tierra creada." } },
        { EeJellyOn, { "Jelly drag on: a dragged sector's neighbours follow it (J).", "Glissement souple activé : les voisins suivent le secteur (J).", "Weiches Ziehen an: die Nachbarn folgen dem Sektor (J).", "Trascinamento morbido attivo: i vicini seguono il settore (J).", "Arrastre blando activado: los vecinos siguen al sector (J)." } },
        { EeJellyOff, { "Jelly drag off: only the dragged sector moves (J).", "Glissement souple désactivé : seul le secteur bouge (J).", "Weiches Ziehen aus: nur der Sektor bewegt sich (J).", "Trascinamento morbido disattivo: si muove solo il settore (J).", "Arrastre blando desactivado: solo se mueve el sector (J)." } },
        { EeLandPull, { "Pull from the land: %s", "Attraction du relief : %s", "Zug vom Gelände: %s", "Attrazione dal terreno: %s", "Atracción del terreno: %s" } },
        { PrKeepMenu, { "Restore every setting: what's kept", "Tout restaurer : ce qui est gardé", "Alles zurücksetzen: was bleibt", "Ripristina tutto: cosa si tiene", "Restablecer todo: qué se conserva" } },
        { PrKept, { "%s: kept", "%s : gardé", "%s: bleibt", "%s: si tiene", "%s: se conserva" } },
        { PrReset, { "%s: reset", "%s : remis", "%s: zurückgesetzt", "%s: azzerato", "%s: restablecido" } },
        { PrRestore, { "Restore every setting", "Tout restaurer", "Alle Einstellungen zurücksetzen", "Ripristina tutte le impostazioni", "Restablecer todos los ajustes" } },
        { PrRestoreSure, { "Click again to restore every setting", "Cliquez encore pour tout restaurer", "Erneut klicken zum Zurücksetzen", "Clicca ancora per ripristinare tutto", "Vuelva a hacer clic para restablecerlo todo" } },
        { PrRestoreWarn, { "Every setting goes back to its default and WoWRevived.ini is made again. Kept: the screen, the language, the keys, the colours, the mods and the skirmish's choices ([Restore] Keep says which).", "Chaque réglage revient à sa valeur par défaut et WoWRevived.ini est refait. Gardés : l'écran, la langue, les touches, les couleurs, les mods et les choix d'escarmouche ([Restore] Keep).", "Jede Einstellung kehrt zum Standard zurück und WoWRevived.ini wird neu erstellt. Behalten: Bildschirm, Sprache, Tasten, Farben, Mods und Gefechtswahl ([Restore] Keep).", "Ogni impostazione torna al valore predefinito e WoWRevived.ini viene rifatto. Tenuti: schermo, lingua, tasti, colori, mod e scelte della schermaglia ([Restore] Keep).", "Cada ajuste vuelve a su valor por defecto y WoWRevived.ini se rehace. Se conservan: pantalla, idioma, teclas, colores, mods y elecciones de escaramuza ([Restore] Keep)." } },
        { PrRestored, { "Every setting restored; kept: %s. Some take effect at the next start.", "Tout est restauré ; gardés : %s. Certains réglages prennent effet au prochain lancement.", "Alles zurückgesetzt; behalten: %s. Manches gilt erst beim nächsten Start.", "Tutto ripristinato; tenuti: %s. Alcune impostazioni valgono dal prossimo avvio.", "Todo restablecido; se conservan: %s. Algunos ajustes valen desde el próximo inicio." } },
        { EeGrown, { "The sector's pull: %s (the wheel over a sector grows or shrinks it).", "Attraction du secteur : %s (la molette sur un secteur l'agrandit ou le réduit).", "Zug des Sektors: %s (das Mausrad über einem Sektor vergrößert oder verkleinert ihn).", "Attrazione del settore: %s (la rotellina su un settore lo ingrandisce o riduce).", "Atracción del sector: %s (la rueda sobre un sector lo agranda o reduce)." } },
        { EeReset, { "The hand edits reset (Backspace brings them back).", "Modifications manuelles remises à zéro (Retour arrière les rétablit).", "Handänderungen zurückgesetzt (Rücktaste holt sie zurück).", "Modifiche a mano azzerate (Backspace le riporta).", "Ediciones a mano restablecidas (Retroceso las recupera)." } },
        { EeNewSeed, { "A new seed (Backspace goes back to the last).", "Nouvelle graine (Retour arrière revient à la précédente).", "Neuer Startwert (Rücktaste geht zum letzten zurück).", "Nuovo seme (Backspace torna al precedente).", "Nueva semilla (Retroceso vuelve a la anterior)." } },
        { EeCustom, { "Custom: %s", "Personnalisé : %s", "Eigene: %s", "Personalizzata: %s", "Personalizado: %s" } },
        { EeSize, { "Size: %s", "Taille : %s", "Größe: %s", "Dimensione: %s", "Tamaño: %s" } },
        { EeAdded, { "A sector added.", "Secteur ajouté.", "Sektor hinzugefügt.", "Settore aggiunto.", "Sector añadido." } },
        { EeCut, { "A sector cut: its land goes to its neighbours.", "Secteur retiré : ses terres vont à ses voisins.", "Sektor entfernt: sein Land geht an die Nachbarn.", "Settore tolto: la sua terra va ai vicini.", "Sector quitado: su tierra pasa a sus vecinos." } },
        { EeFiles, { "Files: seeds, mods, the original game", "Fichiers : graines, mods, jeu original", "Dateien: Startwerte, Mods, Originalspiel", "File: semi, mod, gioco originale", "Archivos: semillas, mods, juego original" } },
        { EeFractal, { "Fractal: %s", "Fractale : %s", "Fraktal: %s", "Frattale: %s", "Fractal: %s" } },
        { EeFractalLand, { "It raises the land: %s", "Elle élève les terres : %s", "Es hebt das Land: %s", "Alza la terra: %s", "Eleva la tierra: %s" } },
        { EeFractalSea, { "It cuts the sea: %s", "Elle creuse la mer : %s", "Es schneidet das Meer: %s", "Scava il mare: %s", "Corta el mar: %s" } },
        { EeFractalBorders, { "It bends the borders: %s", "Elle courbe les frontières : %s", "Es biegt die Grenzen: %s", "Piega i confini: %s", "Dobla las fronteras: %s" } },
        { EePack, { "Pack for the original game", "Empaqueter pour le jeu original", "Für das Originalspiel packen", "Impacchetta per il gioco originale", "Empaquetar para el juego original" } },
        { EePacking, { "Packing the battle maps for the original game: sector %s of 30...", "Empaquetage des cartes de bataille pour le jeu original : secteur %s sur 30...", "Schlachtkarten für das Originalspiel werden gepackt: Sektor %s von 30...", "Impacchettamento delle mappe di battaglia per il gioco originale: settore %s di 30...", "Empaquetando los mapas de batalla para el juego original: sector %s de 30..." } },
        { EePacked, { "Packed in %s: its MAPS and DAT folders go over the original game's (keep a copy of the game's first). The battle maps only: the war map stays the original's.", "Empaqueté dans %s : ses dossiers MAPS et DAT remplacent ceux du jeu original (gardez d'abord une copie). Les cartes de bataille seulement : la carte de guerre reste celle de l'original.", "Gepackt in %s: seine Ordner MAPS und DAT kommen über die des Originalspiels (vorher eine Kopie behalten). Nur die Schlachtkarten: die Kriegskarte bleibt die des Originals.", "Impacchettato in %s: le sue cartelle MAPS e DAT vanno sopra quelle del gioco originale (prima tenetene una copia). Solo le mappe di battaglia: la mappa di guerra resta quella originale.", "Empaquetado en %s: sus carpetas MAPS y DAT van sobre las del juego original (guarde antes una copia). Solo los mapas de batalla: el mapa de guerra sigue siendo el original." } },
        { EeBeyond, { "Beyond the original: %s", "Au-delà de l'original : %s", "Über das Original hinaus: %s", "Oltre l'originale: %s", "Más allá del original: %s" } },
        { EeUndone, { "The last change undone.", "Dernier changement annulé.", "Letzte Änderung rückgängig.", "Ultima modifica annullata.", "Último cambio deshecho." } },
        { EeLands, { "Battle maps: %s", "Batailles : %s", "Schlachtkarten: %s", "Battaglie: %s", "Batallas: %s" } },
        { EeLandsOriginal, { "the original's", "de l'original", "die des Originals", "dell'originale", "del original" } },
        { EeLandsMade, { "made (experimental)", "faites (essai)", "erzeugt (Test)", "create (prova)", "creados (prueba)" } },
        { EeMaking, { "Making the earth...", "La terre se fait...", "Die Welt entsteht...", "La terra si fa...", "La tierra se hace..." } },
        { EeNone, { "none", "aucun", "keine", "nessuno", "ninguno" } },
        { EeHelp, { "Click a row, roll the wheel over it, or left and right; click a sector, then where its middle goes; double-click the earth to edit it.",
                    "Cliquez une ligne, roulez la molette, ou gauche et droite ; cliquez un secteur, puis où va son centre ; double-cliquez la terre pour l'éditer.",
                    "Zeile anklicken, Mausrad drehen oder links und rechts; Sektor anklicken, dann wohin seine Mitte kommt; Doppelklick auf die Welt zum Bearbeiten.",
                    "Clicca una riga, gira la rotellina, o sinistra e destra; clicca un settore, poi dove va il suo centro; doppio clic sulla terra per modificarla.",
                    "Haz clic en una fila, gira la rueda, o izquierda y derecha; haz clic en un sector y luego donde va su centro; doble clic en la tierra para editarla." } },
        { EeRow, { "Earth: %s sectors (the editor)", "Terre : %s secteurs (l'éditeur)", "Welt: %s Sektoren (der Editor)", "Terra: %s settori (l'editor)", "Tierra: %s sectores (el editor)" } },
        { PrMenu, { "Presets", "Préréglages", "Voreinstellungen", "Preimpostazioni", "Preajustes" } },
        { PrAbout, { "Everything WoW Engine adds is an option, off until you choose it. Here, every gameplay setting at once; the screen, the language, the keys and the sound stay as they are.",
                     "Tout ce qu'ajoute WoW Engine est une option, désactivée jusqu'à votre choix. Ici, tous les réglages de jeu à la fois ; l'écran, la langue, les touches et le son restent tels quels.",
                     "Alles, was WoW Engine hinzufügt, ist eine Option, aus, bis Sie sie wählen. Hier alle Spieleinstellungen auf einmal; Bildschirm, Sprache, Tasten und Ton bleiben, wie sie sind.",
                     "Tutto ciò che WoW Engine aggiunge è un'opzione, spenta finché non la scegli. Qui, tutte le impostazioni di gioco insieme; schermo, lingua, tasti e suono restano come sono.",
                     "Todo lo que añade WoW Engine es una opción, desactivada hasta que la elijas. Aquí, todos los ajustes de juego a la vez; la pantalla, el idioma, las teclas y el sonido no cambian." } },
        { PrOriginal, { "As the original game", "Comme le jeu original", "Wie das Originalspiel", "Come il gioco originale", "Como el juego original" } },
        { PrDefaults, { "WoW Engine's defaults", "Les réglages de WoW Engine", "Die Standards von WoW Engine", "Le predefinite di WoW Engine", "Los ajustes de WoW Engine" } },
        { PrAllModern, { "Every modern option on", "Toutes les options modernes", "Alle modernen Optionen an", "Tutte le opzioni moderne", "Todas las opciones modernas" } },
        { PrDone, { "Set: %s. Mods change from the next start.", "Appliqué : %s. Les mods changent au prochain démarrage.", "Gesetzt: %s. Mods ändern sich beim nächsten Start.", "Impostato: %s. I mod cambiano al prossimo avvio.", "Aplicado: %s. Los mods cambian en el próximo inicio." } },
        { MvSectors, { "Sectors: %s", "Secteurs : %s", "Sektoren: %s", "Settori: %s", "Sectores: %s" } },
        { MvResume, { "Resume a Multiverse game", "Reprendre une partie Multivers", "Multiversum-Spiel fortsetzen", "Riprendi una partita Multiverso", "Reanudar una partida Multiverso" } },
        { MvName, { "Multiverse", "Multivers", "Multiversum", "Multiverso", "Multiverso" } },
        { MvAbout, { "A whole earth made from the seed: its land, its sectors, their names and borders, the two homes. Its battles are fought on the original game's battle maps for now, each sector borrowing one.",
                     "Une terre entière faite à partir de la graine : ses terres, ses secteurs, leurs noms et frontières, les deux bases. Ses batailles se livrent pour l'instant sur les cartes du jeu original, chaque secteur en empruntant une.",
                     "Eine ganze Erde aus dem Startwert: ihr Land, ihre Sektoren, deren Namen und Grenzen, die beiden Heimatgebiete. Ihre Schlachten finden vorerst auf den Schlachtkarten des Originals statt, jeder Sektor leiht sich eine.",
                     "Un'intera terra creata dal seme: le sue terre, i settori, i loro nomi e confini, le due basi. Per ora le sue battaglie si combattono sulle mappe del gioco originale, ogni settore ne prende in prestito una.",
                     "Una tierra entera hecha a partir de la semilla: sus tierras, sus sectores, sus nombres y fronteras, los dos hogares. Por ahora sus batallas se libran en los mapas del juego original, cada sector toma uno prestado." } },
        { CoDump, { "Dump the game for reskinning", "Extraire le jeu pour le modifier", "Spiel zum Umgestalten exportieren", "Esporta il gioco per modificarlo", "Exportar el juego para modificarlo" } },
        { CoDumped, { "The game's content is in %s, laid out as the engine reads it back (README-RESKIN.txt there says what each folder is for).", "Le contenu du jeu est dans %s, rangé comme le moteur le relit (README-RESKIN.txt y explique chaque dossier).", "Der Inhalt des Spiels liegt in %s, so geordnet, wie die Engine ihn wieder einliest (README-RESKIN.txt dort erklärt jeden Ordner).", "Il contenuto del gioco è in %s, ordinato come il motore lo rilegge (README-RESKIN.txt lì spiega ogni cartella).", "El contenido del juego está en %s, ordenado como el motor lo vuelve a leer (README-RESKIN.txt allí explica cada carpeta)." } },
        { CoSeeInBattle, { "See them in a battle", "Les voir en bataille", "In einer Schlacht ansehen", "Vederli in battaglia", "Verlos en una batalla" } },
        { CoCampaignsOriginal, { "Campaigns: the original colours", "Campagnes : les couleurs d'origine", "Feldzüge: die Originalfarben", "Campagne: i colori originali", "Campañas: los colores originales" } },
        { CoCampaignsMine, { "Campaigns: these colours too", "Campagnes : ces couleurs aussi", "Feldzüge: auch diese Farben", "Campagne: anche questi colori", "Campañas: también estos colores" } },
        { BmLeaveArea, { "Leave area", "Quitter la zone", "Gebiet verlassen", "Lascia l'area", "Abandonar la zona" } },
        { MpConstantSpeed, { "Constant speed: %s", "Vitesse constante : %s", "Konstantes Tempo: %s", "Velocità costante: %s", "Velocidad constante: %s" } },
        { MpPause, { "Pause: %s", "Pause : %s", "Pause: %s", "Pausa: %s", "Pausa: %s" } },
        { MpPauseOff, { "off", "désactivée", "aus", "disattivata", "desactivada" } },
        { MpPauseEither, { "either player", "chaque joueur", "beide Spieler", "entrambi i giocatori", "cualquier jugador" } },
        { MpPauseAgreed, { "agreed", "d'un commun accord", "nach Absprache", "concordata", "de mutuo acuerdo" } },
        { MpBriefings, { "Briefings: %s", "Briefings : %s", "Einsatzbesprechungen: %s", "Briefing: %s", "Sesiones informativas: %s" } },
        { MpShown, { "shown", "affichés", "gezeigt", "mostrati", "mostradas" } },
        { MpSkipped, { "skipped", "passés", "übersprungen", "saltati", "omitidas" } },
        { MpConnection, { "Connection: %s", "Connexion : %s", "Verbindung: %s", "Connessione: %s", "Conexión: %s" } },
        { MpDirect, { "direct", "directe", "direkt", "diretta", "directa" } },
        { MpRelay, { "through a relay", "par un relais", "über einen Relay-Server", "tramite un relay", "a través de un relé" } },
        { MpPort, { "Port:", "Port :", "Port:", "Porta:", "Puerto:" } },
        { MpRelayServer, { "Relay server:", "Serveur relais :", "Relay-Server:", "Server relay:", "Servidor de relé:" } },
        { MpStartHosting, { "Host", "Héberger", "Eröffnen", "Ospita", "Crear" } },
        { MpWaitingFor, { "Waiting for Player", "En attente du joueur", "Warten auf Mitspieler", "In attesa del giocatore", "Esperando al jugador" } },
        { MpJoinAt, { "The other player joins at %s.", "L'autre joueur se connecte à %s.", "Der andere Spieler verbindet sich mit %s.", "L'altro giocatore si collega a %s.", "El otro jugador se conecta a %s." } },
        { MpRelayCode, { "The other player joins with the code %s.", "L'autre joueur se connecte avec le code %s.", "Der andere Spieler tritt mit dem Code %s bei.", "L'altro giocatore si unisce con il codice %s.", "El otro jugador se une con el código %s." } },
        { MpConnectingRelay, { "Connecting to the relay...", "Connexion au relais...", "Verbindung zum Relay-Server...", "Connessione al relay...", "Conectando con el relé..." } },
        { MpAddressOrCode, { "Address or game code:", "Adresse ou code de partie :", "Adresse oder Spielcode:", "Indirizzo o codice partita:", "Dirección o código de partida:" } },
        { MpJoin, { "Join", "Rejoindre", "Beitreten", "Unisciti", "Unirse" } },
        { MpConnecting, { "Connecting to %s...", "Connexion à %s...", "Verbindung mit %s...", "Connessione a %s...", "Conectando con %s..." } },
        { MpLanGames, { "Games on this network:", "Parties sur ce réseau :", "Spiele in diesem Netzwerk:", "Partite su questa rete:", "Partidas en esta red:" } },
        { MpHostOptions, { "The Host's Match", "La partie de l'hôte", "Das Spiel des Gastgebers", "La partita dell'host", "La partida del anfitrión" } },
        { MpSides, { "The host plays the %s; you play the %s.", "L'hôte joue les %s ; vous jouez les %s.", "Der Gastgeber spielt die %s, du spielst die %s.", "L'host gioca con gli %s; tu giochi con gli %s.", "El anfitrión juega con los %s; tú juegas con los %s." } },
        { MpHumans, { "Humans", "Humains", "Menschen", "Umani", "Humanos" } },
        { MpMartians, { "Martians", "Martiens", "Marsianer", "Marziani", "Marcianos" } },
        { MpAccept, { "Accept", "Accepter", "Annehmen", "Accetta", "Aceptar" } },
        { MpWrongSide, { "This match is for the %s. Start WoWEngine as the %s to join it.", "Cette partie est pour les %s. Lancez WoWEngine avec les %s pour la rejoindre.", "Dieses Spiel ist für die %s. Starte WoWEngine als %s, um beizutreten.", "Questa partita è per gli %s. Avvia WoWEngine con gli %s per unirti.", "Esta partida es para los %s. Inicia WoWEngine con los %s para unirte." } },
        { MpFrequency, { "The two games run at different speeds ([Main] Game Frequency %d here, %d for the host).", "Les deux jeux tournent à des vitesses différentes ([Main] Game Frequency %d ici, %d chez l'hôte).", "Die beiden Spiele laufen verschieden schnell ([Main] Game Frequency hier %d, beim Gastgeber %d).", "I due giochi girano a velocità diverse ([Main] Game Frequency %d qui, %d per l'host).", "Los dos juegos van a velocidades distintas ([Main] Game Frequency %d aquí, %d en el anfitrión)." } },
        { MpEnded, { "The Match Has Ended", "La partie est terminée", "Das Spiel ist beendet", "La partita è finita", "La partida ha terminado" } },
        { MpWaitingPlayer, { "Waiting for the other player...", "En attente de l'autre joueur...", "Warten auf den anderen Spieler...", "In attesa dell'altro giocatore...", "Esperando al otro jugador..." } },
        { MpOutOfStep, { "The two games are out of step (tick %u). The log has the details.", "Les deux jeux sont désynchronisés (tic %u). Le journal donne les détails.", "Die beiden Spiele laufen auseinander (Tick %u). Das Protokoll hat die Einzelheiten.", "I due giochi non sono più allineati (tick %u). Il registro ha i dettagli.", "Los dos juegos se han desincronizado (tic %u). El registro tiene los detalles." } },
        { MpAsks, { "The other player asks to %s.  Y: accept   N or Escape: decline", "L'autre joueur demande de %s.  Y : accepter   N ou Échap : refuser", "Der andere Spieler möchte %s.  Y: annehmen   N oder Esc: ablehnen", "L'altro giocatore chiede di %s.  Y: accetta   N o Esc: rifiuta", "El otro jugador pide %s.  Y: aceptar   N o Esc: rechazar" } },
        { MpAskPause, { "pause the game", "mettre le jeu en pause", "das Spiel anhalten", "mettere in pausa", "pausar el juego" } },
        { MpAskResume, { "resume the game", "reprendre le jeu", "das Spiel fortsetzen", "riprendere il gioco", "reanudar el juego" } },
        { MpAskSpeed, { "set the speed to %d", "régler la vitesse sur %d", "das Tempo auf %d stellen", "impostare la velocità a %d", "poner la velocidad en %d" } },
        { MpAskTimeOn, { "start the clock", "lancer l'horloge", "die Uhr laufen lassen", "far partire l'orologio", "poner en marcha el reloj" } },
        { MpAskTimeOff, { "stop the clock", "arrêter l'horloge", "die Uhr anhalten", "fermare l'orologio", "parar el reloj" } },
        { MpAskAdvance, { "advance an hour", "avancer d'une heure", "eine Stunde vorrücken", "avanzare di un'ora", "avanzar una hora" } },
        { MpAskReturn, { "return to the war map", "retourner à la carte de guerre", "zur Kriegskarte zurückkehren", "tornare alla mappa di guerra", "volver al mapa de guerra" } },
        { MpAskResolve, { "resolve the battle automatically", "résoudre la bataille automatiquement", "die Schlacht automatisch entscheiden", "risolvere la battaglia automaticamente", "resolver la batalla automáticamente" } },
        { MpDeclined, { "The other player declined.", "L'autre joueur a refusé.", "Der andere Spieler hat abgelehnt.", "L'altro giocatore ha rifiutato.", "El otro jugador lo ha rechazado." } },
        { MpAgreed, { "The other player agreed.", "L'autre joueur a accepté.", "Der andere Spieler hat zugestimmt.", "L'altro giocatore ha accettato.", "El otro jugador ha aceptado." } },
        { MpLapsed, { "No answer came.", "Aucune réponse.", "Keine Antwort.", "Nessuna risposta.", "No hubo respuesta." } },
        { MpPauseMatch, { "Pause Match", "Mettre la partie en pause", "Spiel anhalten", "Metti in pausa la partita", "Pausar la partida" } },
        { MpResumeMatch, { "Resume Match", "Reprendre la partie", "Spiel fortsetzen", "Riprendi la partita", "Reanudar la partida" } },
        { MpPaused, { "Paused. P (or Pause) asks to resume.", "En pause. P (ou Pause) demande la reprise.", "Angehalten. P (oder Pause) bittet ums Weiterspielen.", "In pausa. P (o Pausa) chiede di riprendere.", "En pausa. P (o Pausa) pide reanudar." } },
        { MpSay, { "Say: %s", "Dire : %s", "Sagen: %s", "Di': %s", "Decir: %s" } },
        { MpNoSaves, { "No multiplayer campaigns are saved.", "Aucune campagne multijoueur n'est sauvegardée.", "Es sind keine Mehrspieler-Feldzüge gespeichert.", "Nessuna campagna multigiocatore salvata.", "No hay campañas multijugador guardadas." } },
        { MpLeave, { "Leave Match", "Quitter la partie", "Spiel verlassen", "Abbandona la partita", "Abandonar la partida" } },
        { MpAsked, { "Asked the other player.", "Demandé à l'autre joueur.", "Den anderen Spieler gefragt.", "Chiesto all'altro giocatore.", "Se lo has pedido al otro jugador." } },
        { MpCantHost, { "Can't host the match: %s", "Impossible d'héberger la partie : %s", "Das Spiel kann nicht eröffnet werden: %s", "Impossibile ospitare la partita: %s", "No se puede crear la partida: %s" } },
        { MpCantJoin, { "Can't join the match: %s", "Impossible de rejoindre la partie : %s", "Dem Spiel kann nicht beigetreten werden: %s", "Impossibile unirsi alla partita: %s", "No se puede unir a la partida: %s" } },
        { MpPlayerJoined, { "The other player is looking at the match.", "L'autre joueur examine la partie.", "Der andere Spieler sieht sich das Spiel an.", "L'altro giocatore sta guardando la partita.", "El otro jugador está mirando la partida." } },
        { MpChatHint, { "Enter: say something to the other player", "Entrée : parler à l'autre joueur", "Eingabe: dem anderen Spieler etwas sagen", "Invio: scrivi all'altro giocatore", "Intro: decir algo al otro jugador" } },
        { MpResynced, { "The two games were out of step: both go on from the host's.", "Les deux jeux étaient désynchronisés : tous deux repartent de celui de l'hôte.", "Die beiden Spiele liefen auseinander: Beide machen mit dem des Gastgebers weiter.", "I due giochi non erano allineati: entrambi riprendono da quello dell'host.", "Los dos juegos se habían desincronizado: ambos siguen desde el del anfitrión." } },
        { MpVisitBlocks, { "Not while a player is on a battle map: the match goes on once both are back on the war map.", "Pas tant qu'un joueur est sur une carte de bataille : la partie reprend quand les deux sont revenus sur la carte de guerre.", "Nicht, solange ein Spieler auf einer Schlachtkarte ist: Das Spiel geht weiter, wenn beide wieder auf der Kriegskarte sind.", "Non mentre un giocatore è su una mappa di battaglia: la partita riprende quando entrambi sono tornati sulla mappa di guerra.", "No mientras un jugador esté en un mapa de batalla: la partida sigue cuando ambos vuelvan al mapa de guerra." } },
        { MpOtherVisiting, { "The other player is on a battle map.", "L'autre joueur est sur une carte de bataille.", "Der andere Spieler ist auf einer Schlachtkarte.", "L'altro giocatore è su una mappa di battaglia.", "El otro jugador está en un mapa de batalla." } },
        { MpPausedToBuild, { "Paused: View map in a sector's menu goes in to build. P (or Pause) asks to resume.", "En pause : Voir la carte, dans le menu d'un secteur, permet d'y construire. P (ou Pause) demande la reprise.", "Angehalten: Karte ansehen im Menü eines Sektors führt hinein, um zu bauen. P (oder Pause) bittet ums Weiterspielen.", "In pausa: Vedi mappa, nel menu di un settore, porta dentro per costruire. P (o Pausa) chiede di riprendere.", "En pausa: Ver mapa, en el menú de un sector, entra para construir. P (o Pausa) pide reanudar." } },
        { MpSide, { "Side: %s", "Camp : %s", "Seite: %s", "Schieramento: %s", "Bando: %s" } },
        { MpCivilSides, { "The host plays %s; you play %s.", "L'hôte joue %s ; vous jouez %s.", "Der Gastgeber spielt %s, du spielst %s.", "L'host gioca con %s; tu giochi con %s.", "El anfitrión juega con %s; tú juegas con %s." } },
        { MpSwitchedSide, { "Switched to the %s for this match (H on the main menu switches back).", "Passé aux %s pour cette partie (H au menu principal pour revenir).", "Zu den %s gewechselt für dieses Spiel (H im Hauptmenü wechselt zurück).", "Lato cambiato per questa partita: %s (H nel menu principale per tornare).", "Cambiado a los %s para esta partida (H en el menú principal vuelve)." } },
        { MpBusy, { "The other player's question is waiting for your answer: answer it, then ask.", "La question de l'autre joueur attend votre réponse : répondez-y, puis demandez.", "Die Frage des anderen Spielers wartet auf Ihre Antwort: beantworten Sie sie, dann fragen Sie.", "La domanda dell'altro giocatore attende la tua risposta: rispondi, poi chiedi.", "La pregunta del otro jugador espera tu respuesta: contéstala y luego pregunta." } },
        { MpOwnBusy, { "Your question is still waiting for the other player's answer.", "Votre question attend encore la réponse de l'autre joueur.", "Ihre Frage wartet noch auf die Antwort des anderen Spielers.", "La tua domanda attende ancora la risposta dell'altro giocatore.", "Tu pregunta aún espera la respuesta del otro jugador." } },
        { MpBattleSettled, { "The battle in %s was settled from the host's game: %s.", "La bataille de %s a été réglée d'après la partie de l'hôte : %s.", "Die Schlacht in %s wurde nach dem Spiel des Gastgebers entschieden: %s.", "La battaglia in %s è stata decisa dalla partita dell'host: %s.", "La batalla en %s se resolvió según la partida del anfitrión: %s." } },
        { MpHeldByYou, { "it's yours", "il est à vous", "er gehört Ihnen", "è tuo", "es tuyo" } },
        { MpHeldByThem, { "it's the other side's", "il est à l'autre camp", "er gehört der anderen Seite", "è dell'altra parte", "es del otro bando" } },
        { MpHeldByNoOne, { "no one holds it", "personne ne le tient", "niemand hält ihn", "nessuno lo tiene", "nadie lo controla" } },
        { Skirmish, { "Skirmish", "Escarmouche", "Gefecht", "Schermaglia", "Escaramuza" } },
        { SkSide, { "Your side: %s", "Votre camp : %s", "Ihre Seite: %s", "Il tuo schieramento: %s", "Tu bando: %s" } },
        { SkRole, { "You: %s", "Vous : %s", "Sie: %s", "Tu: %s", "Tú: %s" } },
        { SkDefend, { "defend the base", "défendez la base", "verteidigen die Basis", "difendi la base", "defiendes la base" } },
        { SkAttack, { "attack the base", "attaquez la base", "greifen die Basis an", "attacchi la base", "atacas la base" } },
        { SkSector, { "Sector: %s", "Secteur : %s", "Sektor: %s", "Settore: %s", "Sector: %s" } },
        { SkTime, { "Time: %s", "Heure : %s", "Uhrzeit: %s", "Ora: %s", "Hora: %s" } },
        { SkForces, { "Forces: %s", "Forces : %s", "Truppen: %s", "Forze: %s", "Fuerzas: %s" } },
        { SkSmall, { "small", "petites", "klein", "piccole", "pequeñas" } },
        { SkMedium, { "medium", "moyennes", "mittel", "medie", "medianas" } },
        { SkLarge, { "large", "grandes", "groß", "grandi", "grandes" } },
        { SkBase, { "Base: %s", "Base : %s", "Basis: %s", "Base: %s", "Base: %s" } },
        { SkOutpost, { "outpost", "avant-poste", "Außenposten", "avamposto", "puesto avanzado" } },
        { SkBaseFull, { "base", "base", "Basis", "base", "base" } },
        { SkFortress, { "fortress", "forteresse", "Festung", "fortezza", "fortaleza" } },
        { SkYourWeapons, { "Your weapons: %s", "Vos armes : %s", "Ihre Waffen: %s", "Le tue armi: %s", "Tus armas: %s" } },
        { SkTheirWeapons, { "Their weapons: %s", "Leurs armes : %s", "Deren Waffen: %s", "Le loro armi: %s", "Sus armas: %s" } },
        { SkGeneration, { "generation %s", "génération %s", "Generation %s", "generazione %s", "generación %s" } },
        { SkPerObject, { "Units per counter: %s", "Unités par pion : %s", "Einheiten pro Spielstein: %s", "Unità per segnalino: %s", "Unidades por ficha: %s" } },
        { SkTypesOwn, { "as the game has them", "comme dans le jeu", "wie im Spiel", "come nel gioco", "como en el juego" } },
        { SkSeed, { "Seed:", "Graine :", "Startwert:", "Seme:", "Semilla:" } },
        { SkNewSeed, { "New seed", "Nouvelle graine", "Neuer Startwert", "Nuovo seme", "Nueva semilla" } },
        { SkStart, { "Start", "Commencer", "Starten", "Inizia", "Empezar" } },
        { SkRandom, { "random", "au hasard", "zufällig", "a caso", "al azar" } },
        { SkHumans, { "Humans", "Humains", "Menschen", "Umani", "Humanos" } },
        { SkMartians, { "Martians", "Martiens", "Marsianer", "Marziani", "Marcianos" } },
        { SkHeld, { "You held %s.", "Vous avez tenu %s.", "Sie haben %s gehalten.", "Hai tenuto %s.", "Has resistido en %s." } },
        { SkFell, { "%s fell.", "%s est tombé.", "%s ist gefallen.", "%s è caduto.", "%s ha caído." } },
        { SkTook, { "You took %s.", "Vous avez pris %s.", "Sie haben %s eingenommen.", "Hai preso %s.", "Has tomado %s." } },
        { SkRepelled, { "Your attack on %s was repelled.", "Votre attaque sur %s a été repoussée.", "Ihr Angriff auf %s wurde zurückgeschlagen.", "Il tuo attacco a %s è stato respinto.", "Tu ataque a %s fue rechazado." } },
        { SkAgain, { "Again (the same seed)", "Rejouer (même graine)", "Nochmal (gleicher Startwert)", "Ancora (stesso seme)", "Otra vez (misma semilla)" } },
        { SkNewBattle, { "A new seed", "Une nouvelle graine", "Ein neuer Startwert", "Un nuovo seme", "Una semilla nueva" } },
        { SkBeyondOriginal, { "More than six units to a group goes beyond what the original game was played with: the battle may run slowly, and saves made from it may not load in the original. The original's own numbers are the advised ones.",
                              "Plus de six unités par groupe dépasse ce que le jeu original permettait : la bataille peut ralentir et ses sauvegardes peuvent ne pas se charger dans le jeu original. Les nombres d'origine sont conseillés.",
                              "Mehr als sechs Einheiten pro Gruppe gehen über das Originalspiel hinaus: Die Schlacht kann langsam laufen, und ihre Spielstände laden im Original vielleicht nicht. Empfohlen sind die Zahlen des Originals.",
                              "Più di sei unità per gruppo va oltre il gioco originale: la battaglia può rallentare e i salvataggi potrebbero non caricarsi nell'originale. Si consigliano i numeri originali.",
                              "Más de seis unidades por grupo supera lo que permitía el juego original: la batalla puede ir lenta y sus partidas guardadas pueden no cargar en el original. Se aconsejan las cifras originales." } },
        { CoColours, { "Colours", "Couleurs", "Farben", "Colori", "Colores" } },
        { CoHumans, { "Humans: turned %s", "Humains : tournés de %s", "Menschen: gedreht um %s", "Umani: ruotati di %s", "Humanos: girados %s" } },
        { CoMartians, { "Martians: turned %s", "Martiens : tournés de %s", "Marsianer: gedreht um %s", "Marziani: ruotati di %s", "Marcianos: girados %s" } },
        { CoCivilOther, { "Civil war rivals: turned %s", "Rivaux (guerre civile) : %s", "Bürgerkriegsgegner: %s", "Rivali (guerra civile): %s", "Rivales (guerra civil): %s" } },
        { CoOriginal, { "The original colours", "Les couleurs d'origine", "Die Originalfarben", "I colori originali", "Los colores originales" } },
        { CoAbout, { "Each side's units on the battle map, their colours turned round the colour wheel. Only the look: the rules stay as they are.",
                     "Les unités de chaque camp sur la carte de bataille, leurs couleurs tournées sur le cercle chromatique. Seulement l'apparence : les règles ne changent pas.",
                     "Die Einheiten jeder Seite auf der Schlachtkarte, ihre Farben auf dem Farbkreis gedreht. Nur das Aussehen: Die Regeln bleiben, wie sie sind.",
                     "Le unità di ogni parte sulla mappa di battaglia, i loro colori ruotati sulla ruota dei colori. Solo l'aspetto: le regole restano le stesse.",
                     "Las unidades de cada bando en el mapa de batalla, sus colores girados en la rueda de colores. Solo el aspecto: las reglas no cambian." } },
        { CoAboutGame, { "This game's colours: kept beside its saves (a custom campaign's start from its file). From the main menu, Colours sets your own for every game.",
                         "Les couleurs de cette partie : gardées avec ses sauvegardes (celles d'une campagne personnalisée viennent de son fichier). Depuis le menu principal, Couleurs règle les vôtres pour toutes les parties.",
                         "Die Farben dieses Spiels: bei seinen Spielständen gespeichert (die einer eigenen Kampagne kommen aus ihrer Datei). Im Hauptmenü stellt Farben Ihre eigenen für jedes Spiel ein.",
                         "I colori di questa partita: salvati con i suoi salvataggi (quelli di una campagna personalizzata vengono dal suo file). Dal menu principale, Colori imposta i tuoi per ogni partita.",
                         "Los colores de esta partida: guardados con sus partidas (los de una campaña personalizada vienen de su archivo). Desde el menú principal, Colores ajusta los tuyos para todas las partidas." } },
        { CoRandom, { "Random colours", "Couleurs au hasard", "Zufällige Farben", "Colori casuali", "Colores al azar" } },
        { KyScrollUp, { "Scroll up", "Défiler vers le haut", "Nach oben scrollen", "Scorri in alto", "Desplazar arriba" } },
        { KyScrollDown, { "Scroll down", "Défiler vers le bas", "Nach unten scrollen", "Scorri in basso", "Desplazar abajo" } },
        { KyScrollLeft, { "Scroll left", "Défiler à gauche", "Nach links scrollen", "Scorri a sinistra", "Desplazar a la izquierda" } },
        { KyScrollRight, { "Scroll right", "Défiler à droite", "Nach rechts scrollen", "Scorri a destra", "Desplazar a la derecha" } },
        { KyTop, { "To the top", "Tout en haut", "Ganz nach oben", "In cima", "Arriba del todo" } },
        { KyBottom, { "To the bottom", "Tout en bas", "Ganz nach unten", "In fondo", "Abajo del todo" } },
        { KyCentreSector, { "Centre on the sector", "Centrer sur le secteur", "Auf den Sektor zentrieren", "Centra sul settore", "Centrar en el sector" } },
        { KyUnitsView, { "Units view", "Vue des unités", "Einheitenansicht", "Vista unità", "Vista de unidades" } },
        { KyConstructionsView, { "Constructions view", "Vue des constructions", "Bautenansicht", "Vista costruzioni", "Vista de construcciones" } },
        { KyResources1, { "Resources view 1", "Vue des ressources 1", "Ressourcenansicht 1", "Vista risorse 1", "Vista de recursos 1" } },
        { KyResources2, { "Resources view 2", "Vue des ressources 2", "Ressourcenansicht 2", "Vista risorse 2", "Vista de recursos 2" } },
        { KyResources3, { "Resources view 3", "Vue des ressources 3", "Ressourcenansicht 3", "Vista risorse 3", "Vista de recursos 3" } },
        { KyNextView, { "Next view", "Vue suivante", "Nächste Ansicht", "Vista successiva", "Vista siguiente" } },
        { KyResearch, { "Research", "Recherche", "Forschung", "Ricerca", "Investigación" } },
        { KyStopClock, { "Stop the clock", "Arrêter l'horloge", "Uhr anhalten", "Ferma l'orologio", "Parar el reloj" } },
        { KyMessages, { "Messages", "Messages", "Nachrichten", "Messaggi", "Mensajes" } },
        { KyMinimap, { "Mini-map", "Mini-carte", "Minikarte", "Minimappa", "Minimapa" } },
        { KyCentreSelection, { "Centre on the selection", "Centrer sur la sélection", "Auf die Auswahl zentrieren", "Centra sulla selezione", "Centrar en la selección" } },
        { KyPreviousUnit, { "Previous unit", "Unité précédente", "Vorherige Einheit", "Unità precedente", "Unidad anterior" } },
        { KyNextUnit, { "Next unit", "Unité suivante", "Nächste Einheit", "Unità successiva", "Unidad siguiente" } },
        { KyHalt, { "Halt", "Halte", "Anhalten", "Alt", "Alto" } },
        { KyZoomIn, { "Zoom in", "Zoom avant", "Hineinzoomen", "Ingrandisci", "Acercar" } },
        { KyZoomOut, { "Zoom out", "Zoom arrière", "Herauszoomen", "Riduci", "Alejar" } },
        { KyZoomReset, { "Zoom reset", "Zoom normal", "Zoom zurücksetzen", "Zoom normale", "Zoom normal" } },
        { KyMenu, { "Keys", "Touches", "Tasten", "Tasti", "Teclas" } },
        { KyWarHeading, { "Keys: war map", "Touches : carte stratégique", "Tasten: Kriegskarte", "Tasti: mappa di guerra", "Teclas: mapa de guerra" } },
        { KyBattleHeading, { "Keys: battle map", "Touches : carte de bataille", "Tasten: Schlachtkarte", "Tasti: mappa di battaglia", "Teclas: mapa de batalla" } },
        { KyPress, { "press a key", "appuyez sur une touche", "eine Taste drücken", "premi un tasto", "pulsa una tecla" } },
        { KyToBattle, { "The battle map's keys", "Les touches de la carte de bataille", "Die Tasten der Schlachtkarte", "I tasti della mappa di battaglia", "Las teclas del mapa de batalla" } },
        { KyToWar, { "The war map's keys", "Les touches de la carte stratégique", "Die Tasten der Kriegskarte", "I tasti della mappa di guerra", "Las teclas del mapa de guerra" } },
        { KyReset, { "The game's own keys", "Les touches d'origine", "Die Originaltasten", "I tasti originali", "Las teclas originales" } },
        { EdAdd, { "Add", "Ajouter", "Hinzufügen", "Aggiungi", "Añadir" } },
        { EdAddHumanBuilding, { "Add a Human construction", "Ajouter une construction humaine", "Ein Bauwerk der Menschen hinzufügen", "Aggiungi una costruzione umana", "Añadir una construcción humana" } },
        { EdAddHumanResource, { "Add a Human resource", "Ajouter une ressource humaine", "Eine Ressource der Menschen hinzufügen", "Aggiungi una risorsa umana", "Añadir un recurso humano" } },
        { EdAddMartianBuilding, { "Add a Martian construction", "Ajouter une construction martienne", "Ein Bauwerk der Marsianer hinzufügen", "Aggiungi una costruzione marziana", "Añadir una construcción marciana" } },
        { EdAddMartianResource, { "Add a Martian resource", "Ajouter une ressource martienne", "Eine Ressource der Marsianer hinzufügen", "Aggiungi una risorsa marziana", "Añadir un recurso marciano" } },
        { EdGame, { "Edit the game", "Modifier la partie", "Spiel bearbeiten", "Modifica la partita", "Editar la partida" } },
        { EdDate, { "Date", "Date", "Datum", "Data", "Fecha" } },
        { EdDayOn, { "a day on", "un jour plus tard", "einen Tag weiter", "un giorno avanti", "un día más" } },
        { EdMonthOn, { "a month on", "un mois plus tard", "einen Monat weiter", "un mese avanti", "un mes más" } },
        { EdResearchHuman, { "Human research", "Recherche humaine", "Forschung der Menschen", "Ricerca umana", "Investigación humana" } },
        { EdResearchMartian, { "Martian research", "Recherche martienne", "Forschung der Marsianer", "Ricerca marziana", "Investigación marciana" } },
        { EdDone, { "done", "faite", "fertig", "completata", "hecha" } },
        { EdNotDone, { "not yet", "pas encore", "noch nicht", "non ancora", "aún no" } },
        { EdAllDone, { "Everything done", "Tout terminé", "Alles fertig", "Tutto completato", "Todo hecho" } },
        { EdMakeCampaign, { "Make a campaign", "Créer une campagne", "Einen Feldzug erstellen", "Crea una campagna", "Crear una campaña" } },
        { EdMakerPreface, { "A campaign starts from a save made here. Choose its start below, change it in the editor (right-click a sector to edit it), then choose Save as a campaign in the war map's menu (Escape): it is written to the Campaigns folder and offered under Custom Campaigns. README-CUSTOM-CAMPAIGNS.txt, beside the game, says what else a campaign can have: a briefing, movies, its own colours.", "Une campagne part d'une sauvegarde créée ici. Choisissez son départ ci-dessous, modifiez-la dans l'éditeur (clic droit sur un secteur pour le modifier), puis choisissez Enregistrer comme campagne dans le menu de la carte stratégique (Échap) : elle est écrite dans le dossier Campaigns et proposée dans Campagnes personnalisées. README-CUSTOM-CAMPAIGNS.txt, à côté du jeu, dit ce qu'une campagne peut avoir d'autre : un briefing, des vidéos, ses propres couleurs.", "Ein Feldzug beginnt mit einem hier erstellten Spielstand. Wählen Sie unten seinen Anfang, ändern Sie ihn im Editor (Rechtsklick auf einen Sektor, um ihn zu bearbeiten) und wählen Sie dann im Menü der Kriegskarte (Esc) Als Feldzug speichern: Er wird in den Ordner Campaigns geschrieben und unter Eigene Feldzüge angeboten. README-CUSTOM-CAMPAIGNS.txt neben dem Spiel sagt, was ein Feldzug noch haben kann: eine Einsatzbesprechung, Filme, eigene Farben.", "Una campagna parte da un salvataggio creato qui. Scegli sotto il suo inizio, modificalo nell'editor (clic destro su un settore per modificarlo), poi scegli Salva come campagna nel menu della mappa di guerra (Esc): viene scritta nella cartella Campaigns e offerta in Campagne personalizzate. README-CUSTOM-CAMPAIGNS.txt, accanto al gioco, dice cos'altro può avere una campagna: un briefing, filmati, i suoi colori.", "Una campaña parte de una partida creada aquí. Elige abajo su comienzo, cámbiala en el editor (clic derecho en un sector para editarlo) y luego elige Guardar como campaña en el menú del mapa de guerra (Esc): se escribe en la carpeta Campaigns y se ofrece en Campañas personalizadas. README-CUSTOM-CAMPAIGNS.txt, junto al juego, dice qué más puede tener una campaña: un informe, vídeos, sus propios colores." } },
        { EdFromHumanStart, { "From the Humans' start", "Depuis le départ des Humains", "Vom Anfang der Menschen", "Dall'inizio degli Umani", "Desde el comienzo de los Humanos" } },
        { EdFromMartianStart, { "From the Martians' start", "Depuis le départ des Martiens", "Vom Anfang der Marsianer", "Dall'inizio dei Marziani", "Desde el comienzo de los Marcianos" } },
        { EdRandomHumans, { "A random map, as the Humans", "Une carte aléatoire, côté Humains", "Eine Zufallskarte, als Menschen", "Una mappa casuale, come Umani", "Un mapa aleatorio, como Humanos" } },
        { EdRandomMartians, { "A random map, as the Martians", "Une carte aléatoire, côté Martiens", "Eine Zufallskarte, als Marsianer", "Una mappa casuale, come Marziani", "Un mapa aleatorio, como Marcianos" } },
        { EdSaveAsCampaign, { "Save as a campaign", "Enregistrer comme campagne", "Als Feldzug speichern", "Salva come campagna", "Guardar como campaña" } },
        { EdCampaignName, { "The campaign's name:", "Le nom de la campagne :", "Der Name des Feldzugs:", "Il nome della campagna:", "El nombre de la campaña:" } },
        { EdCampaignAuthor, { "Its author (optional):", "Son auteur (facultatif) :", "Sein Autor (freiwillig):", "Il suo autore (facoltativo):", "Su autor (opcional):" } },
        { EdSaveCampaignNow, { "Save it", "Enregistrer", "Speichern", "Salva", "Guardar" } },
        { EdCampaignSaved, { "Saved as a campaign: Campaigns\\%s", "Enregistrée comme campagne : Campaigns\\%s", "Als Feldzug gespeichert: Campaigns\\%s", "Salvata come campagna: Campaigns\\%s", "Guardada como campaña: Campaigns\\%s" } },
        { EdNoCivilCampaign, { "A civil war's save can't be made a campaign yet: its start would be split again as it began.", "La sauvegarde d'une guerre civile ne peut pas encore devenir une campagne : son départ serait de nouveau partagé au lancement.", "Der Spielstand eines Bürgerkriegs kann noch kein Feldzug werden: Sein Anfang würde beim Start erneut aufgeteilt.", "Il salvataggio di una guerra civile non può ancora diventare una campagna: il suo inizio verrebbe diviso di nuovo all'avvio.", "La partida de una guerra civil aún no puede ser una campaña: su comienzo se volvería a repartir al empezar." } },
        { EdCampaignNotSaved, { "The campaign couldn't be written (WoWEngine.log says why).", "La campagne n'a pas pu être écrite (WoWEngine.log dit pourquoi).", "Der Feldzug konnte nicht geschrieben werden (WoWEngine.log sagt, warum).", "Impossibile scrivere la campagna (WoWEngine.log spiega perché).", "No se pudo escribir la campaña (WoWEngine.log dice por qué)." } },
        { SkMore, { "More choices (attackers %s)", "Plus de choix (attaquants %s)", "Weitere Optionen (Angreifer %s)", "Altre scelte (attaccanti %s)", "Más opciones (atacantes %s)" } },
        { SkMoreWarMap, { "More choices", "Plus de choix", "Weitere Optionen", "Altre scelte", "Más opciones" } },
        { SkMoreHeading, { "Skirmish: more choices", "Escarmouche : plus de choix", "Gefecht: weitere Optionen", "Schermaglia: altre scelte", "Escaramuza: más opciones" } },
        { SkAttackStrength, { "Attackers' strength: %s", "Force des attaquants : %s", "Stärke der Angreifer: %s", "Forza degli attaccanti: %s", "Fuerza de los atacantes: %s" } },
        { SkDefenders, { "Defenders' units: %s", "Unités des défenseurs : %s", "Einheiten der Verteidiger: %s", "Unità dei difensori: %s", "Unidades de los defensores: %s" } },
        { SkAttackFrom, { "Attackers come from: %s", "Les attaquants viennent de : %s", "Die Angreifer kommen aus: %s", "Gli attaccanti arrivano da: %s", "Los atacantes vienen de: %s" } },
        { SkFromAnySector, { "a neighbour (choose a sector first)", "un voisin (choisissez d'abord un secteur)", "einem Nachbarn (zuerst einen Sektor wählen)", "un vicino (scegli prima un settore)", "un vecino (elige antes un sector)" } },
        { SkMoreAbout, { "The strengths are shares of the forces' size: 100% attackers and 60% defenders are the first skirmishes' (the defenders also have their base). Past the sector's room for counters, each counter stands for more units: up to 6, or 9 at 300% and 12 at 400% (slower, as past six to a counter is).", "Les forces sont des parts de la taille choisie : 100 % d'attaquants et 60 % de défenseurs sont celles des premières escarmouches (les défenseurs ont aussi leur base). Au-delà de la place du secteur pour les pions, chaque pion compte plus d'unités : jusqu'à 6, ou 9 à 300 % et 12 à 400 % (plus lent, comme au-delà de six par pion).", "Die Stärken sind Anteile an der Größe der Streitkräfte: 100 % Angreifer und 60 % Verteidiger sind die der ersten Gefechte (die Verteidiger haben auch ihre Basis). Hat der Sektor keinen Platz für weitere Spielsteine, steht jeder für mehr Einheiten: bis zu 6, oder 9 bei 300 % und 12 bei 400 % (langsamer, wie über sechs pro Spielstein).", "Le forze sono quote della dimensione scelta: 100% di attaccanti e 60% di difensori sono quelle delle prime schermaglie (i difensori hanno anche la loro base). Oltre lo spazio del settore per i segnalini, ogni segnalino vale più unità: fino a 6, o 9 al 300% e 12 al 400% (più lento, come oltre sei per segnalino).", "Las fuerzas son partes del tamaño elegido: 100 % de atacantes y 60 % de defensores son las de las primeras escaramuzas (los defensores tienen además su base). Más allá del espacio del sector para fichas, cada ficha vale más unidades: hasta 6, o 9 al 300 % y 12 al 400 % (más lento, como pasadas seis por ficha)." } },
        { SkMoreAboutWarMap, { "A random campaign's forces follow each sector's hold on it; the attackers' and defenders' strengths are a battle's.", "Les forces d'une campagne aléatoire suivent l'emprise sur chaque secteur ; la force des attaquants et des défenseurs ne vaut que pour une bataille.", "Die Streitkräfte eines Zufallsfeldzugs folgen dem Halt auf jedem Sektor; die Stärken von Angreifern und Verteidigern gelten für eine Schlacht.", "Le forze di una campagna casuale seguono il controllo di ogni settore; la forza di attaccanti e difensori vale per una battaglia.", "Las fuerzas de una campaña aleatoria siguen el dominio de cada sector; la fuerza de atacantes y defensores es de una batalla." } },
        { EdNoOne, { "no one", "personne", "niemand", "nessuno", "nadie" } },
        { EdEditSector, { "Edit sector", "Modifier le secteur", "Sektor bearbeiten", "Modifica settore", "Editar sector" } },
        { EdHeldBy, { "Held by", "Tenu par", "Gehalten von", "Tenuto da", "En manos de" } },
        { EdRemove, { "Remove", "Retirer", "Entfernen", "Rimuovi", "Quitar" } },
        { EdAddHuman, { "Add a Human unit", "Ajouter une unité humaine", "Eine Einheit der Menschen hinzufügen", "Aggiungi un'unità umana", "Añadir una unidad humana" } },
        { EdAddMartian, { "Add a Martian unit", "Ajouter une unité martienne", "Eine Einheit der Marsianer hinzufügen", "Aggiungi un'unità marziana", "Añadir una unidad marciana" } },
        { EdNewHuman, { "A new Human save", "Une nouvelle sauvegarde humaine", "Ein neuer Spielstand der Menschen", "Un nuovo salvataggio umano", "Una partida humana nueva" } },
        { EdNewMartian, { "A new Martian save", "Une nouvelle sauvegarde martienne", "Ein neuer Spielstand der Marsianer", "Un nuovo salvataggio marziano", "Una partida marciana nueva" } },
        { EdStatusHumans, { "Editor: ordering the Humans. H: other side; E: edit a sector.", "Éditeur : vous commandez les Humains. H : autre camp ; E : modifier un secteur.", "Editor: Sie befehligen die Menschen. H: andere Seite; E: Sektor bearbeiten.", "Editor: comandi gli Umani. H: altra parte; E: modifica un settore.", "Editor: diriges a los Humanos. H: otro bando; E: editar un sector." } },
        { EdStatusMartians, { "Editor: ordering the Martians. H: other side; E: edit a sector.", "Éditeur : vous commandez les Martiens. H : autre camp ; E : modifier un secteur.", "Editor: Sie befehligen die Marsianer. H: andere Seite; E: Sektor bearbeiten.", "Editor: comandi i Marziani. H: altra parte; E: modifica un settore.", "Editor: diriges a los Marcianos. H: otro bando; E: editar un sector." } },
        { KyMore, { "More keys", "Plus de touches", "Weitere Tasten", "Altri tasti", "Más teclas" } },
        { KyFixed, { "Also: 0 to 9 the clock's speed on the war map; on the battle map Ctrl and a digit keep a selection and the digit brings it back, F8 walks about (when on); Escape opens a map's menu. On this screen, a row pressed waits for its key; Escape keeps the one it had. In the editor's battle map: Delete takes the selected units off, Insert moves the selected vehicles to the mouse.", "Aussi : 0 à 9 règlent la vitesse de l'horloge sur la carte stratégique ; sur la carte de bataille, Ctrl et un chiffre gardent une sélection et le chiffre la rappelle, F8 pour se promener (si activé) ; Échap ouvre le menu d'une carte. Sur cet écran, une ligne choisie attend sa touche ; Échap garde l'ancienne. Sur la carte de bataille de l'éditeur : Suppr retire les unités choisies, Inser déplace les véhicules choisis sous la souris.", "Außerdem: 0 bis 9 stellen auf der Kriegskarte die Uhrgeschwindigkeit ein; auf der Schlachtkarte speichern Strg und eine Ziffer eine Auswahl, die Ziffer ruft sie zurück, F8 zum Umhergehen (wenn an); Esc öffnet das Menü einer Karte. Auf diesem Bildschirm wartet eine gewählte Zeile auf ihre Taste; Esc behält die alte. Auf der Schlachtkarte des Editors: Entf nimmt die gewählten Einheiten weg, Einfg setzt die gewählten Fahrzeuge an die Maus.", "Inoltre: da 0 a 9 la velocità dell'orologio sulla mappa di guerra; sulla mappa di battaglia Ctrl e una cifra salvano una selezione e la cifra la richiama, F8 per passeggiare (se attivo); Esc apre il menu di una mappa. In questa schermata, una riga scelta attende il suo tasto; Esc mantiene quello vecchio. Sulla mappa di battaglia dell'editor: Canc toglie le unità scelte, Ins sposta i veicoli scelti al mouse.", "Además: de 0 a 9 la velocidad del reloj en el mapa de guerra; en el mapa de batalla Ctrl y un dígito guardan una selección y el dígito la recupera, F8 para pasear (si está activo); Esc abre el menú de un mapa. En esta pantalla, una fila elegida espera su tecla; Esc mantiene la anterior. En el mapa de batalla del editor: Supr quita las unidades elegidas, Insert lleva los vehículos elegidos al ratón." } },
        { GmCredits, { "Credits", "Crédits", "Mitwirkende", "Riconoscimenti", "Créditos" } },
        { EdNewSave, { "A new save from the start", "Une nouvelle sauvegarde depuis le début", "Ein neuer Spielstand vom Anfang", "Un nuovo salvataggio dall'inizio", "Una partida nueva desde el principio" } },
        { EdNewSaveName, { "Editor", "Éditeur", "Editor", "Editor", "Editor" } },
        { EdNoNewSave, { "A new save couldn't be made: every slot is taken, or the game's start file can't be read or written.", "Impossible de créer une nouvelle sauvegarde : tous les emplacements sont pris, ou le fichier de départ du jeu ne peut pas être lu ou écrit.", "Ein neuer Spielstand konnte nicht erstellt werden: Alle Plätze sind belegt, oder die Startdatei des Spiels kann nicht gelesen oder geschrieben werden.", "Impossibile creare un nuovo salvataggio: tutti gli slot sono occupati, oppure il file iniziale del gioco non può essere letto o scritto.", "No se pudo crear una partida nueva: todas las ranuras están ocupadas, o el archivo inicial del juego no se puede leer ni escribir." } },
        { DfMenu, { "Difficulty", "Difficulté", "Schwierigkeit", "Difficoltà", "Dificultad" } },
        { DfSlider, { "Difficulty: %s", "Difficulté : %s", "Schwierigkeit: %s", "Difficoltà: %s", "Dificultad: %s" } },
        { DfEasiest, { "the easiest", "la plus facile", "am leichtesten", "la più facile", "la más fácil" } },
        { DfEasy, { "easier", "plus facile", "leichter", "più facile", "más fácil" } },
        { DfOriginal, { "the original's", "celle d'origine", "die originale", "quella originale", "la original" } },
        { DfHard, { "harder", "plus difficile", "schwerer", "più difficile", "más difícil" } },
        { DfHardest, { "the hardest", "la plus difficile", "am schwersten", "la più difficile", "la más difícil" } },
        { DfAbout, { "One difficulty for every single-player game, skirmishes too. The original's is the middle; easier or harder changes how tough the computer's units are and how fast it builds and researches. Part of the rules: a network match plays the original's.",
                     "Une seule difficulté pour toutes les parties à un joueur, escarmouches comprises. Celle d'origine est au milieu ; plus facile ou plus difficile change la résistance des unités de l'ordinateur et la vitesse à laquelle il construit et recherche. Fait partie des règles : une partie en réseau joue celle d'origine.",
                     "Eine Schwierigkeit für alle Einzelspielerspiele, auch Gefechte. Die originale ist die Mitte; leichter oder schwerer ändert, wie widerstandsfähig die Einheiten des Computers sind und wie schnell er baut und forscht. Teil der Regeln: Ein Netzwerkspiel spielt die originale.",
                     "Una sola difficoltà per tutte le partite in singolo, schermaglie comprese. Quella originale è al centro; più facile o più difficile cambia la resistenza delle unità del computer e la velocità con cui costruisce e ricerca. Fa parte delle regole: una partita in rete usa quella originale.",
                     "Una sola dificultad para todas las partidas de un jugador, escaramuzas incluidas. La original está en el centro; más fácil o más difícil cambia la resistencia de las unidades del ordenador y lo rápido que construye e investiga. Forma parte de las reglas: una partida en red usa la original." } },
        { RcHeading, { "This record can't be played", "Cet enregistrement ne peut pas être lu", "Diese Aufzeichnung kann nicht abgespielt werden", "Questa registrazione non può essere riprodotta", "Esta grabación no se puede reproducir" } },
        { RcUnreadable, { "The file can't be read as a record: it may be damaged or incomplete.", "Le fichier ne peut pas être lu comme un enregistrement : il est peut-être endommagé ou incomplet.", "Die Datei kann nicht als Aufzeichnung gelesen werden: Sie ist vielleicht beschädigt oder unvollständig.", "Il file non può essere letto come registrazione: forse è danneggiato o incompleto.", "El archivo no se puede leer como grabación: quizá esté dañado o incompleto." } },
        { RcNewer, { "It was made by a newer version of WoWEngine. Update WoWEngine to play it.", "Il a été créé par une version plus récente de WoWEngine. Mettez WoWEngine à jour pour le lire.", "Sie wurde mit einer neueren Version von WoWEngine erstellt. Aktualisieren Sie WoWEngine, um sie abzuspielen.", "È stata creata da una versione più recente di WoWEngine. Aggiorna WoWEngine per riprodurla.", "Se hizo con una versión más reciente de WoWEngine. Actualiza WoWEngine para reproducirla." } },
        { RcCheat, { "It was played with a cheat this version doesn't know.", "Elle a été jouée avec un code de triche que cette version ne connaît pas.", "Sie wurde mit einem Cheat gespielt, den diese Version nicht kennt.", "È stata giocata con un trucco che questa versione non conosce.", "Se jugó con un truco que esta versión no conoce." } },
        { RcTicks, { "It was played at a different number of updates a second than this version runs.", "Elle a été jouée à un nombre de mises à jour par seconde différent de celui de cette version.", "Sie wurde mit einer anderen Anzahl von Aktualisierungen pro Sekunde gespielt, als diese Version verwendet.", "È stata giocata con un numero di aggiornamenti al secondo diverso da quello di questa versione.", "Se jugó con un número de actualizaciones por segundo distinto del de esta versión." } },
        { RcStart, { "It starts from a game this version can't build.", "Elle commence à partir d'une partie que cette version ne peut pas créer.", "Sie beginnt mit einem Spiel, das diese Version nicht erstellen kann.", "Inizia da una partita che questa versione non può creare.", "Empieza desde una partida que esta versión no puede crear." } },
        { RcOtherGame, { "It is another game's record, not The War of the Worlds'.", "C'est l'enregistrement d'un autre jeu, pas de The War of the Worlds.", "Es ist die Aufzeichnung eines anderen Spiels, nicht von The War of the Worlds.", "È la registrazione di un altro gioco, non di The War of the Worlds.", "Es la grabación de otro juego, no de The War of the Worlds." } },
        { RcNotBattle, { "It isn't a battle's record: a random campaign is kept as its save instead.", "Ce n'est pas l'enregistrement d'une bataille : une campagne aléatoire est gardée comme sauvegarde.", "Es ist keine Aufzeichnung einer Schlacht: Ein Zufallsfeldzug wird stattdessen als Spielstand gespeichert.", "Non è la registrazione di una battaglia: una campagna casuale è conservata come salvataggio.", "No es la grabación de una batalla: una campaña aleatoria se guarda como partida." } },
        { DefaultSettings, { "The default settings", "Les réglages par défaut", "Die Standardeinstellungen", "Le impostazioni predefinite", "Los ajustes predeterminados" } },
        { AiMenu, { "Computer player", "Joueur ordinateur", "Computerspieler", "Giocatore computer", "Jugador del ordenador" } },
        { AiOriginal, { "  The original's computer player", "  Le joueur ordinateur d'origine", "  Der originale Computerspieler", "  Il giocatore computer originale", "  El jugador del ordenador original" } },
        { AiDepth, { "Depth: %s", "Profondeur : %s", "Tiefe: %s", "Profondità: %s", "Profundidad: %s" } },
        { AiDepthOriginal, { "the original's", "celui d'origine", "der originale", "quello originale", "el original" } },
        { AiAbout, { "The battle's computer player. The original's is the bottom of the scale; WoWEngine's own come after it, choosing their targets and planning more the deeper they go. Part of the rules: a network match plays the original's.",
                     "Le joueur ordinateur des batailles. Celui d'origine est le bas de l'échelle ; ceux de WoWEngine viennent après, choisissant leurs cibles et planifiant davantage à mesure qu'ils sont profonds. Fait partie des règles : une partie en réseau joue celui d'origine.",
                     "Der Computerspieler der Schlachten. Der originale ist das untere Ende der Skala; die von WoWEngine folgen, wählen ihre Ziele und planen mehr, je tiefer sie gehen. Teil der Regeln: Ein Netzwerkspiel spielt den originalen.",
                     "Il giocatore computer delle battaglie. Quello originale è il fondo della scala; quelli di WoWEngine vengono dopo, scegliendo i bersagli e pianificando di più quanto più sono profondi. Fa parte delle regole: una partita in rete usa quello originale.",
                     "El jugador del ordenador de las batallas. El original es el fondo de la escala; los de WoWEngine vienen después, eligiendo sus objetivos y planeando más cuanto más profundos. Forma parte de las reglas: una partida en red usa el original." } },
        { CoAlike, { "Every side alike", "Tous les camps pareils", "Alle Seiten gleich", "Tutte le parti uguali", "Todos los bandos iguales" } },
        { SkPlayAnyway, { "Play it anyway", "Jouer quand même", "Trotzdem spielen", "Gioca comunque", "Jugar de todos modos" } },
        { SkCouldNot, { "This skirmish couldn't be made from the game's start file.", "Cette escarmouche n'a pas pu être créée à partir du fichier de départ du jeu.", "Dieses Gefecht konnte aus der Startdatei des Spiels nicht erstellt werden.", "Questa schermaglia non è stata creata dal file iniziale del gioco.", "Esta escaramuza no se pudo crear con el archivo inicial del juego." } },
        { SkVictory, { "Victory", "Victoire", "Sieg", "Vittoria", "Victoria" } },
        { SkDefeat, { "Defeat", "Défaite", "Niederlage", "Sconfitta", "Derrota" } },
        { SkWarMap, { "Random campaign", "Campagne au hasard", "Zufällige Kampagne", "Campagna casuale", "Campaña al azar" } },
        { SkBalance, { "Britain: %s", "La Grande-Bretagne : %s", "Großbritannien: %s", "Gran Bretagna: %s", "Gran Bretaña: %s" } },
        { SkEven, { "evenly held", "partagée également", "gleich verteilt", "divisa equamente", "repartida por igual" } },
        { SkAhead, { "you're ahead", "vous menez", "Sie führen", "sei in vantaggio", "vas por delante" } },
        { SkBehind, { "you're behind", "vous êtes en retard", "Sie liegen zurück", "sei in svantaggio", "vas por detrás" } },
        { SkFoothold, { "a foothold", "une tête de pont", "ein Brückenkopf", "una testa di ponte", "una cabeza de puente" } },
        { SkBattle, { "One battle", "Une bataille", "Eine Schlacht", "Una battaglia", "Una batalla" } },
        { SkReplay, { "Watch it again (the replay)", "Revoir (le replay)", "Nochmal ansehen (Wiederholung)", "Rivedi (il replay)", "Volver a verlo (repetición)" } },
        { SkLastReplay, { "Watch the last skirmish again", "Revoir la dernière escarmouche", "Das letzte Gefecht nochmal ansehen", "Rivedi l'ultima schermaglia", "Volver a ver la última escaramuza" } },
        { SkWeapons, { "Weapons: yours %s, theirs %s", "Armes : les vôtres %s, les leurs %s", "Waffen: Ihre %s, deren %s", "Armi: le tue %s, le loro %s", "Armas: las tuyas %s, las suyas %s" } },
        { SkKind, { "Skirmish: %s", "Escarmouche : %s", "Gefecht: %s", "Schermaglia: %s", "Escaramuza: %s" } },
        { EdEditor, { "Editor: %s", "Éditeur : %s", "Editor: %s", "Editor: %s", "Editor: %s" } },
        { EdOn, { "on (both sides are yours; H switches)", "activé (les deux camps sont à vous ; H change)", "an (beide Seiten gehören Ihnen; H wechselt)", "attivo (entrambi gli schieramenti sono tuoi; H cambia)", "activado (ambos bandos son tuyos; H cambia)" } },
        { EdOff, { "off", "désactivé", "aus", "disattivato", "desactivado" } },
        { EdComputer, { "The other side: %s", "L'autre camp : %s", "Die andere Seite: %s", "L'altro schieramento: %s", "El otro bando: %s" } },
        { EdHotseat, { "yours too (no computer)", "à vous aussi (sans ordinateur)", "auch Ihre (ohne Computer)", "anche tuo (senza computer)", "también tuyo (sin ordenador)" } },
        { EdComputerPlays, { "the computer plays it", "l'ordinateur le joue", "der Computer spielt sie", "lo gioca il computer", "lo juega el ordenador" } },
        { EdSaveEditor, { "Save editor", "Éditeur de sauvegardes", "Spielstand-Editor", "Editor dei salvataggi", "Editor de partidas" } },
        { EdChooseSave, { "Open a save in the editor", "Ouvrir une sauvegarde dans l'éditeur", "Einen Spielstand im Editor öffnen", "Apri un salvataggio nell'editor", "Abrir una partida en el editor" } },
        { EdNoSaves, { "No saves to open.", "Aucune sauvegarde à ouvrir.", "Keine Spielstände zum Öffnen.", "Nessun salvataggio da aprire.", "No hay partidas que abrir." } },
        { EdSwitched, { "Editor: now ordering the %s.", "Éditeur : vous commandez maintenant les %s.", "Editor: Sie befehligen jetzt die %s.", "Editor: ora comandi i %s.", "Editor: ahora mandas a los %s." } },
        { EdMultiplayer, { "%s (multiplayer)", "%s (multijoueur)", "%s (Mehrspieler)", "%s (multigiocatore)", "%s (multijugador)" } },
        { EdCivil, { "%s (civil war)", "%s (guerre civile)", "%s (Bürgerkrieg)", "%s (guerra civile)", "%s (guerra civil)" } },
        { EdCustom, { "%s (custom)", "%s (personnalisée)", "%s (eigene)", "%s (personalizzata)", "%s (personalizada)" } },
        { EdNext, { "More saves", "Autres sauvegardes", "Weitere Spielstände", "Altri salvataggi", "Más partidas" } },
        { EdUndo, { "Undo the last edit (%s to undo)", "Annuler la dernière modification (%s à annuler)", "Letzte Änderung zurücknehmen (%s offen)", "Annulla l'ultima modifica (%s da annullare)", "Deshacer el último cambio (%s por deshacer)" } },
        { EdUndone, { "The last edit undone.", "Dernière modification annulée.", "Letzte Änderung zurückgenommen.", "Ultima modifica annullata.", "Último cambio deshecho." } },
        { EdSureText, { "The editor lets you order both sides and change this game: its sectors, units, date and research. Each change is written to this game's save; while the game stays open, every change can be undone from this menu.", "L'éditeur vous laisse commander les deux camps et changer cette partie : secteurs, unités, date et recherches. Chaque changement est écrit dans la sauvegarde ; tant que la partie reste ouverte, chacun peut être annulé depuis ce menu.", "Mit dem Editor befehligen Sie beide Seiten und ändern dieses Spiel: Sektoren, Einheiten, Datum und Forschung. Jede Änderung wird in den Spielstand geschrieben; solange das Spiel offen bleibt, lässt sich jede in diesem Menü zurücknehmen.", "L'editor ti fa comandare entrambi gli schieramenti e cambiare questa partita: settori, unità, data e ricerche. Ogni modifica è scritta nel salvataggio; finché la partita resta aperta, ognuna si può annullare da questo menu.", "El editor te deja mandar a ambos bandos y cambiar esta partida: sectores, unidades, fecha e investigación. Cada cambio se escribe en la partida guardada; mientras la partida siga abierta, cada uno puede deshacerse desde este menú." } },
        { EdSureYes, { "Turn the editor on", "Activer l'éditeur", "Editor einschalten", "Attiva l'editor", "Activar el editor" } },
        { EeExplain, { "This seed, explained", "Cette graine, expliquée", "Dieser Startwert, erklärt", "Questo seme, spiegato", "Esta semilla, explicada" } },
        { EeExplainHeading, { "The seed, key by key (%s)", "La graine, clé par clé (%s)", "Der Startwert, Schlüssel für Schlüssel (%s)", "Il seme, chiave per chiave (%s)", "La semilla, clave a clave (%s)" } },
        { DmLine1, { "Demo battle, seed %s: the computer on both sides", "Bataille de démonstration, graine %s : l'ordinateur des deux côtés", "Vorführschlacht, Startwert %s: der Computer auf beiden Seiten", "Battaglia dimostrativa, seme %s: il computer da entrambe le parti", "Batalla de demostración, semilla %s: el ordenador en ambos bandos" } },
        { DmLine2, { "One of 239,811,840 battles a seed; 10^%s earths and maps in all. Any key: the menu.", "Une de 239 811 840 batailles par graine ; 10^%s terres et cartes en tout. Une touche : le menu.", "Eine von 239.811.840 Schlachten je Startwert; 10^%s Erden und Karten. Eine Taste: das Menü.", "Una di 239.811.840 battaglie per seme; 10^%s terre e mappe in tutto. Un tasto: il menu.", "Una de 239.811.840 batallas por semilla; 10^%s tierras y mapas. Una tecla: el menú." } },
        { EePaintSea, { "Sea painted (Backspace undoes).", "Mer peinte (Retour arrière annule).", "Meer gemalt (Rücktaste macht rückgängig).", "Mare dipinto (Backspace annulla).", "Mar pintado (Retroceso deshace)." } },
        { KyEdClone, { "Clone brush (Shift: pick up)", "Pinceau de clonage (Maj : prélever)", "Klonpinsel (Umschalt: aufnehmen)",
                       "Pennello clone (Maiusc: preleva)", "Pincel de clonar (Mayús: tomar)" } },
        { CoIcon, { "Your icon: %s", "Votre icône : %s", "Ihr Symbol: %s", "La tua icona: %s", "Tu icono: %s" } },
        { CoIconNone, { "none", "aucune", "keines", "nessuna", "ninguno" } },
        // (round 429, the owner: saves scaled between the two executables, from the game on every system)
        { EdForOriginal, { "Save a copy for the original game", "Copie pour le jeu original", "Kopie für das Originalspiel", "Copia per il gioco originale", "Copia para el juego original" } },
        { EdForOriginalDone, { "For the original game: For the original\\%s (put it beside Human.000)", "Pour le jeu original : For the original\\%s (à mettre près de Human.000)", "Für das Originalspiel: For the original\\%s (neben Human.000 legen)", "Per il gioco originale: For the original\\%s (da mettere accanto a Human.000)", "Para el juego original: For the original\\%s (ponlo junto a Human.000)" } },
        // (round 431, TASKLIST AX2) [Modern] "Colour vision" on the Colours page
        { CoVision, { "Colour vision: %s", "Vision des couleurs : %s", "Farbsehen: %s", "Visione dei colori: %s", "Visión del color: %s" } },
        // (round 431) the Mods page's row fetching WoWRevived's HD movies through the launcher
        { MoHdGet, { "Download the HD movies (%s, about 600 MB)", "Télécharger les films HD (%s, environ 600 Mo)", "HD-Filme herunterladen (%s, ca. 600 MB)", "Scarica i filmati HD (%s, circa 600 MB)", "Descargar los vídeos HD (%s, unos 600 MB)" } },
        // (round 437, the owner: "the pods in campaign and all the mods and multiplayer or modern options ... behind a
        // toggle") [Tweak] "Pods" and "Pod Interval (hours)" on the Modern Gameplay menu, each a step through its values
        // (round 451) the war map editor's drawing: a plain paint program over the sector map
        { DrBrush, { "Brush", "Pinceau", "Pinsel", "Pennello", "Pincel" } },
        { DrFill, { "Fill", "Remplir", "Füllen", "Riempi", "Rellenar" } },
        { DrSmaller, { "Brush -", "Pinceau -", "Pinsel -", "Pennello -", "Pincel -" } },
        { DrLarger, { "Brush +", "Pinceau +", "Pinsel +", "Pennello +", "Pincel +" } },
        { DrUndo, { "Undo", "Annuler", "Rückgängig", "Annulla", "Deshacer" } },
        { DrRedo, { "Redo", "Rétablir", "Wiederholen", "Ripeti", "Rehacer" } },
        { DrWhole, { "Whole map", "Carte entière", "Ganze Karte", "Mappa intera", "Mapa entero" } },
        { DrMake, { "Make this earth", "Créer cette terre", "Diese Erde machen", "Crea questa terra", "Crear esta tierra" } },
        { DrBack, { "Back", "Retour", "Zurück", "Indietro", "Volver" } },
        { DrReshape, { "Reshape by points", "Remodeler par points", "Mit Punkten formen", "Rimodella per punti", "Remodelar por puntos" } },
        { DrSeedEarth, { "Seed's earth", "Terre de la graine", "Erde des Startwerts", "Terra del seme", "Tierra de la semilla" } },
        { DrHelp, { "Left button: paint. Right click: take a colour. Right drag: move. Wheel: zoom. [ ]: brush size. N: a new sector. V: view, T: look. Ctrl+Z, Ctrl+Y: undo, redo. Enter: make the earth. Esc: back.",
                    "Gauche : peindre. Clic droit : prendre une couleur. Glisser à droite : déplacer. Molette : zoom. [ ] : taille. N : nouveau secteur. V : vue, T : style. Ctrl+Z, Ctrl+Y : annuler, rétablir. Entrée : créer. Échap : retour.",
                    "Links: malen. Rechtsklick: Farbe nehmen. Rechts ziehen: verschieben. Mausrad: Zoom. [ ]: Pinselgröße. N: neuer Sektor. V: Ansicht, T: Stil. Strg+Z, Strg+Y: rückgängig, wiederholen. Eingabe: Erde machen. Esc: zurück.",
                    "Sinistro: dipingi. Clic destro: prendi un colore. Trascina col destro: sposta. Rotellina: zoom. [ ]: pennello. N: nuovo settore. V: vista, T: stile. Ctrl+Z, Ctrl+Y: annulla, ripeti. Invio: crea. Esc: indietro.",
                    "Izquierdo: pintar. Clic derecho: tomar un color. Arrastrar con el derecho: mover. Rueda: zoom. [ ]: pincel. N: nuevo sector. V: vista, T: estilo. Ctrl+Z, Ctrl+Y: deshacer, rehacer. Intro: crear. Esc: volver." } },
        { DrStatus, { "Painting: %s   Brush: %s   Under the mouse: %s   Sectors: %s", "Couleur : %s   Pinceau : %s   Sous la souris : %s   Secteurs : %s", "Farbe: %s   Pinsel: %s   Unter der Maus: %s   Sektoren: %s", "Colore: %s   Pennello: %s   Sotto il mouse: %s   Settori: %s", "Color: %s   Pincel: %s   Bajo el ratón: %s   Sectores: %s" } },
        { DrSea, { "sea", "mer", "Meer", "mare", "mar" } },
        { DrSectorN, { "sector %s", "secteur %s", "Sektor %s", "settore %s", "sector %s" } },
        { DrMade, { "Made from your drawing: %s sectors. Play this earth, or draw it again.", "Créée d'après votre dessin : %s secteurs. Jouez cette terre ou redessinez-la.", "Aus Ihrer Zeichnung gemacht: %s Sektoren. Diese Erde spielen oder neu zeichnen.", "Creata dal tuo disegno: %s settori. Gioca questa terra o ridisegnala.", "Creada con su dibujo: %s sectores. Juegue esta tierra o vuelva a dibujarla." } },
        { DrTooFew, { "Draw at least two sectors first.", "Dessinez d'abord au moins deux secteurs.", "Zeichnen Sie zuerst mindestens zwei Sektoren.", "Disegna prima almeno due settori.", "Dibuje primero al menos dos sectores." } },
        { DrUnsaved, { "Not made yet: Esc again leaves without it, Enter makes it.", "Pas encore créée : Échap encore pour partir sans, Entrée pour créer.", "Noch nicht gemacht: Esc nochmals verlässt ohne, Eingabe macht sie.", "Non ancora creata: Esc di nuovo esce senza, Invio la crea.", "Aún no creada: Esc otra vez sale sin ella, Intro la crea." } },
        { DrStray, { "%s sectors are in pieces: a piece touching another sector joins it.", "%s secteurs sont en morceaux : un morceau touchant un autre secteur s'y joint.", "%s Sektoren sind geteilt: ein Teil, der einen anderen Sektor berührt, geht an ihn.", "%s settori sono a pezzi: un pezzo che tocca un altro settore vi si unisce.", "%s sectores están en trozos: un trozo que toca otro sector se une a él." } },
        // (round 453, the owner: "the HQ or home base can be anywhere ... per sector, as well as undo"; "the warmap editor
        // also needs to be able to generate seeds")
        { DrHomeHumans, { "Human home", "Base humaine", "Heimat Menschen", "Base umana", "Base humana" } },
        { DrHomeMartians, { "Martian home", "Base martienne", "Heimat Marsianer", "Base marziana", "Base marciana" } },
        { DrNewSeed, { "New seed", "Nouvelle graine", "Neuer Startwert", "Nuovo seme", "Nueva semilla" } },
        { DrEditors, { "Editors", "Éditeurs", "Editoren", "Editor", "Editores" } },
        { DrHomeSetH, { "The Humans' home: sector %s. Ctrl+Z puts it back.", "Base des Humains : secteur %s. Ctrl+Z annule.", "Heimat der Menschen: Sektor %s. Strg+Z macht es rückgängig.", "Base degli Umani: settore %s. Ctrl+Z annulla.", "Base de los humanos: sector %s. Ctrl+Z lo deshace." } },
        { DrHomeSetM, { "The Martians' home: sector %s. Ctrl+Z puts it back.", "Base des Martiens : secteur %s. Ctrl+Z annule.", "Heimat der Marsianer: Sektor %s. Strg+Z macht es rückgängig.", "Base dei Marziani: settore %s. Ctrl+Z annulla.", "Base de los marcianos: sector %s. Ctrl+Z lo deshace." } },
        { DrNewSeedDone, { "A new seed's earth: %s. Ctrl+Z goes back to the one before.", "La terre d'une nouvelle graine : %s. Ctrl+Z revient à la précédente.", "Die Erde eines neuen Startwerts: %s. Strg+Z geht zur vorigen zurück.", "La terra di un nuovo seme: %s. Ctrl+Z torna alla precedente.", "La tierra de una nueva semilla: %s. Ctrl+Z vuelve a la anterior." } },
        // (round 453, the owner: "WarMap Editor, Save Editor, Level Editor, they all need binding together ... perhaps
        // F1 / F2 / F3 like the economies in the warmap") the editors, each a key from any of the others
        { EdsHeading, { "Editors", "Éditeurs", "Editoren", "Editor", "Editores" } },
        { EdsDraw, { "War map drawing", "Dessin de la carte", "Kriegskarte zeichnen", "Disegno della mappa", "Dibujo del mapa" } },
        { EdsWarMap, { "War map editor (in the game)", "Éditeur de carte (en jeu)", "Kriegskarten-Editor (im Spiel)", "Editor della mappa (in gioco)", "Editor del mapa (en juego)" } },
        { EdsBattleMap, { "Battle map editor", "Éditeur de champ de bataille", "Schlachtfeld-Editor", "Editor del campo di battaglia", "Editor del campo de batalla" } },
        { EdsAi, { "AI editor", "Éditeur d'IA", "KI-Editor", "Editor dell'IA", "Editor de IA" } },
        { EdsOjd, { "OJD editor", "Éditeur OJD", "OJD-Editor", "Editor OJD", "Editor OJD" } },
        { EdsNotYet, { "%s: not in the engine yet (WoW Viewer has it, on Windows).", "%s : pas encore dans le moteur (WoW Viewer l'a, sous Windows).", "%s: noch nicht in der Engine (WoW Viewer hat ihn, unter Windows).", "%s: non ancora nel motore (WoW Viewer lo ha, su Windows).", "%s: aún no está en el motor (WoW Viewer lo tiene, en Windows)." } },
        { EdsPickSector, { "Select a sector on the war map, then Ctrl+F4.", "Choisissez un secteur sur la carte, puis Ctrl+F4.", "Wählen Sie einen Sektor auf der Karte, dann Strg+F4.", "Scegli un settore sulla mappa, poi Ctrl+F4.", "Elija un sector en el mapa y luego Ctrl+F4." } },
        { EdsStarting, { "The earth editor's earth starts as a new campaign, opened in the editor: choose its slot.", "La terre de l'éditeur commence en nouvelle campagne, ouverte dans l'éditeur : choisissez son emplacement.", "Die Erde des Editors beginnt als neuer Feldzug im Editor: Wählen Sie den Platz.", "La terra dell'editor inizia come nuova campagna, aperta nell'editor: scegli lo slot.", "La tierra del editor empieza como nueva campaña, abierta en el editor: elija su ranura." } },
        { EdsHelp, { "From any editor, Ctrl+F1 to Ctrl+F10 goes straight to another; a game being edited stays open.", "Depuis tout éditeur, Ctrl+F1 à Ctrl+F10 mène à un autre ; une partie éditée reste ouverte.", "Aus jedem Editor führt Strg+F1 bis Strg+F10 direkt zu einem anderen; ein bearbeitetes Spiel bleibt offen.", "Da ogni editor, Ctrl+F1 a Ctrl+F10 porta a un altro; una partita in modifica resta aperta.", "Desde cualquier editor, Ctrl+F1 a Ctrl+F10 lleva a otro; una partida editada sigue abierta." } },
        { EdsNoGame, { "A game opened in the editor: from the save editor, or this earth with Ctrl+F3.", "Une partie ouverte dans l'éditeur : depuis l'éditeur de sauvegardes, ou cette terre avec Ctrl+F3.", "Ein im Editor geöffnetes Spiel: aus dem Spielstand-Editor oder diese Erde mit Strg+F3.", "Una partita aperta nell'editor: dall'editor dei salvataggi, o questa terra con Ctrl+F3.", "Una partida abierta en el editor: desde el editor de partidas, o esta tierra con Ctrl+F3." } },
        // (round 454, the owner: "we could just draw a new sector rather than an existing sector by default, the sector
        // could draw small or place a whole new sector just plugging it in and shifting the others around"; "a brush
        // ... which connects seams and tries to draw them fuzzy ... pull the sector border around and redraw it")
        { DrPlace, { "Place sector", "Placer un secteur", "Sektor setzen", "Piazza settore", "Colocar sector" } },
        { DrBorder, { "Border brush", "Pinceau de frontière", "Grenzpinsel", "Pennello confine", "Pincel de frontera" } },
        { DrPlaced, { "Sector %s placed, its neighbours moved aside. Ctrl+Z takes it out.", "Secteur %s placé, ses voisins écartés. Ctrl+Z le retire.", "Sektor %s gesetzt, die Nachbarn verschoben. Strg+Z nimmt ihn heraus.", "Settore %s piazzato, i vicini spostati. Ctrl+Z lo toglie.", "Sector %s colocado, sus vecinos apartados. Ctrl+Z lo quita." } },
        { DrFull, { "All 30 sectors are drawn, the original's most. Again goes past it, up to 50: an earth only WoW Engine plays.", "Les 30 secteurs sont dessinés, le maximum de l'original. Recommencez pour le dépasser, jusqu'à 50 : une Terre que seul WoW Engine joue.", "Alle 30 Sektoren sind gezeichnet, das Maximum des Originals. Noch einmal geht darüber hinaus, bis 50: eine Erde, die nur WoW Engine spielt.", "Tutti i 30 settori sono disegnati, il massimo dell'originale. Di nuovo lo supera, fino a 50: una Terra che solo WoW Engine gioca.", "Los 30 sectores están dibujados, el máximo del original. Otra vez lo supera, hasta 50: una Tierra que solo WoW Engine juega." } },
        { ExWarn, { "For the original game: %s. Choose it again to go ahead.", "Pour le jeu original : %s. Choisissez-le encore pour continuer.", "Für das Originalspiel: %s. Noch einmal wählen, um fortzufahren.", "Per il gioco originale: %s. Sceglilo di nuovo per procedere.", "Para el juego original: %s. Elígelo otra vez para seguir." } },
        { ExReplace, { "it replaces %s in the game's folder (the one there now kept as %s)", "il remplace %s dans le dossier du jeu (l'actuel gardé en %s)", "es ersetzt %s im Spielordner (das jetzige bleibt als %s)", "sostituisce %s nella cartella del gioco (quello attuale tenuto come %s)", "reemplaza %s en la carpeta del juego (el actual se guarda como %s)" } },
        { ExReplaceKept, { "it replaces %s in the game's folder (%s already keeps the game's first)", "il remplace %s dans le dossier du jeu (%s garde déjà le premier du jeu)", "es ersetzt %s im Spielordner (%s behält schon das erste des Spiels)", "sostituisce %s nella cartella del gioco (%s tiene già il primo del gioco)", "reemplaza %s en la carpeta del juego (%s ya guarda el primero del juego)" } },
        { ExPack, { "the war map stays the original's 30 sectors (they're in WoW.exe), and bridges and scenery in the new water are taken out. It's written to a folder of its own: the game's files change only if you copy it over them", "la carte de guerre reste les 30 secteurs de l'original (ils sont dans WoW.exe), et les ponts et le décor dans la nouvelle eau sont retirés. C'est écrit dans un dossier à part : les fichiers du jeu ne changent que si vous les copiez dessus", "die Kriegskarte bleibt die 30 Sektoren des Originals (sie sind in WoW.exe), und Brücken und Landschaft im neuen Wasser werden entfernt. Es wird in einen eigenen Ordner geschrieben: die Spieldateien ändern sich nur, wenn Sie es darüber kopieren", "la mappa di guerra resta i 30 settori dell'originale (sono in WoW.exe), e ponti e scenario nella nuova acqua sono tolti. Viene scritto in una cartella a parte: i file del gioco cambiano solo se lo copiate sopra", "el mapa de guerra sigue siendo los 30 sectores del original (están en WoW.exe), y los puentes y el decorado en el agua nueva se quitan. Se escribe en una carpeta propia: los archivos del juego solo cambian si lo copias encima" } },
        { KyWarEditSector, { "Editor: edit the selected sector", "Éditeur : modifier le secteur choisi", "Editor: gewählten Sektor bearbeiten", "Editor: modifica il settore scelto", "Editor: editar el sector elegido" } },
        { ExPods, { "the pods still to come set to %s", "les capsules encore à venir mises à %s", "die noch kommenden Kapseln auf %s gesetzt", "le capsule ancora in arrivo impostate a %s", "las cápsulas por llegar puestas en %s" } },
        { DrMost, { "All 50 sectors are drawn, the most WoW Engine holds.", "Les 50 secteurs sont dessinés, le maximum de WoW Engine.", "Alle 50 Sektoren sind gezeichnet, das Maximum von WoW Engine.", "Tutti i 50 settori sono disegnati, il massimo di WoW Engine.", "Los 50 sectores están dibujados, el máximo de WoW Engine." } },
        { EePastOriginal, { "30 sectors, the original's most. Add again to go past it (up to 50): an earth only WoW Engine plays.", "30 secteurs, le maximum de l'original. Ajoutez encore pour le dépasser (jusqu'à 50) : une Terre que seul WoW Engine joue.", "30 Sektoren, das Maximum des Originals. Noch einmal hinzufügen geht darüber hinaus (bis 50): eine Erde, die nur WoW Engine spielt.", "30 settori, il massimo dell'originale. Aggiungi di nuovo per superarlo (fino a 50): una Terra che solo WoW Engine gioca.", "30 sectores, el máximo del original. Añade otra vez para superarlo (hasta 50): una Tierra que solo WoW Engine juega." } },
        { DrBorderSea, { "Start the border brush inside a sector: it pulls that sector's border where you drag.", "Commencez le pinceau dans un secteur : il tire sa frontière là où vous glissez.", "Den Grenzpinsel in einem Sektor ansetzen: er zieht dessen Grenze, wohin Sie ziehen.", "Inizia il pennello in un settore: tira il suo confine dove trascini.", "Empiece el pincel dentro de un sector: tira de su frontera hacia donde arrastre." } },
        { DrToolHelp, { "Brush: a new sector each stroke, until you pick a colour. Shift+click: a straight line from the last point.", "Pinceau : un nouveau secteur à chaque trait, sauf si vous choisissez une couleur. Maj+clic : une ligne droite depuis le dernier point.", "Pinsel: jeder Strich ein neuer Sektor, bis Sie eine Farbe wählen. Umschalt+Klick: eine gerade Linie vom letzten Punkt.", "Pennello: un nuovo settore a ogni tratto, finché non scegli un colore. Maiusc+clic: una linea retta dall'ultimo punto.", "Pincel: un sector nuevo en cada trazo, hasta que elija un color. Mayús+clic: una línea recta desde el último punto." } },
        // (round 454, the owner: "generate a whole new sector similar size to the others and bounce the others around their
        // existing volume, it might make a fun little thing to watch ... like jelly, still attached, but one piece
        // maintaining volume"; "and try to maintain shape too, but that can be a tool slider 0 - 1") the default tool
        { DrAdd, { "Add sector", "Ajouter un secteur", "Sektor hinzufügen", "Aggiungi settore", "Añadir sector" } },
        { DrAdded, { "Sector %s added, the others settled round it. Ctrl+Z takes it out.", "Secteur %s ajouté, les autres se sont réarrangés. Ctrl+Z le retire.", "Sektor %s hinzugefügt, die anderen haben sich verteilt. Strg+Z nimmt ihn heraus.", "Settore %s aggiunto, gli altri si sono assestati. Ctrl+Z lo toglie.", "Sector %s añadido, los demás se asentaron. Ctrl+Z lo quita." } },
        { DrLandOnly, { "Click on land to add a sector there.", "Cliquez sur la terre pour y ajouter un secteur.", "Klicken Sie auf Land, um dort einen Sektor hinzuzufügen.", "Fai clic sulla terra per aggiungervi un settore.", "Haga clic en tierra para añadir allí un sector." } },
        { DrAddHelp, { "Add sector: a click drops in a new sector; the others wobble round it, each keeping its size.", "Ajouter : un clic dépose un secteur ; les autres ondulent autour, chacun gardant sa taille.", "Hinzufügen: ein Klick setzt einen Sektor; die anderen wackeln herum und behalten ihre Größe.", "Aggiungi: un clic inserisce un settore; gli altri ondeggiano intorno, ognuno con la sua misura.", "Añadir: un clic suelta un sector; los demás se mueven alrededor, cada uno con su tamaño." } },
        { DrPlaceHelp, { "Place sector: a click plugs a new sector in, pushing what's round it aside.", "Placer : un clic insère un secteur et écarte ce qui l'entoure.", "Setzen: ein Klick fügt einen Sektor ein und schiebt die Umgebung beiseite.", "Piazza: un clic inserisce un settore spingendo via ciò che lo circonda.", "Colocar: un clic inserta un sector y aparta lo que lo rodea." } },
        { DrBorderHelp, { "Border brush: drag from inside a sector to pull its border along.", "Frontière : glissez depuis un secteur pour tirer sa frontière.", "Grenzpinsel: aus einem Sektor ziehen, um seine Grenze mitzuziehen.", "Confine: trascina da un settore per tirarne il confine.", "Frontera: arrastre desde un sector para tirar de su frontera." } },
        { DrShape, { "Keep shape %s", "Forme %s", "Form %s", "Forma %s", "Forma %s" } },
        { DrSize, { "Brush %s", "Pinceau %s", "Pinsel %s", "Pennello %s", "Pincel %s" } },
        { DrSizeIn, { "Size: %s", "Taille : %s", "Größe: %s", "Misura: %s", "Tamaño: %s" } },
        { DrSizeMap, { "map", "carte", "Karte", "mappa", "mapa" } },
        { DrSizeScreen, { "screen", "écran", "Bild", "schermo", "pantalla" } },
        { DrSmooth, { "Smooth", "Lisser", "Glätten", "Smussa", "Suavizar" } },
        { DrRoughen, { "Roughen", "Rendre rugueux", "Aufrauen", "Irruvidisci", "Rugoso" } },
        { DrCoast, { "Coast", "Côte", "Küste", "Costa", "Costa" } },
        { DrMirror, { "Mirror", "Miroir", "Spiegeln", "Specchia", "Espejo" } },
        { DrView, { "View: %s", "Vue : %s", "Ansicht: %s", "Vista: %s", "Vista: %s" } },
        { DrViewFlat, { "flat", "à plat", "flach", "piatta", "plana" } },
        { DrViewRelief, { "relief", "relief", "Relief", "rilievo", "relieve" } },
        { DrViewWar, { "war map", "carte de guerre", "Kriegskarte", "mappa di guerra", "mapa de guerra" } },
        { HudLayout, { "HUD layout", "Disposition de l'interface", "HUD-Anordnung", "Disposizione interfaccia", "Disposición de la interfaz" } },
        { HudOriginal, { "original", "d'origine", "original", "originale", "original" } },
        { HudMirrored, { "mirrored", "en miroir", "gespiegelt", "specchiata", "reflejada" } },
        { HudFlipped, { "flipped", "retournée", "umgedreht", "capovolta", "volteada" } },
        { HudBoth, { "mirrored and flipped", "miroir et retournée", "gespiegelt und umgedreht", "specchiata e capovolta", "reflejada y volteada" } },
        { MenuLayout, { "Menu layout", "Disposition des menus", "Menü-Anordnung", "Disposizione dei menu", "Disposición de los menús" } },
        { MenuLayoutTip, { "Where the menus' rows sit: mirrored swaps the two columns, flipped puts the heading at the foot and the last row at the top (Up and Down follow). The plates and text are drawn as they are. Taken as each menu opens.", "Où sont les lignes des menus : en miroir, les deux colonnes s'échangent ; retournée, le titre passe en bas et la dernière ligne en haut (Haut et Bas suivent). Les plaques et le texte restent tels quels. Pris à l'ouverture de chaque menu.", "Wo die Menüzeilen sitzen: gespiegelt tauschen die beiden Spalten, umgedreht steht die Überschrift unten und die letzte Zeile oben (Auf und Ab folgen). Tafeln und Text bleiben, wie sie sind. Gilt ab dem nächsten geöffneten Menü.", "Dove stanno le righe dei menu: specchiata scambia le due colonne, capovolta mette il titolo in fondo e l'ultima riga in alto (Su e Giù seguono). Targhe e testo restano come sono. Vale da ogni menu aperto.", "Dónde están las filas de los menús: reflejada intercambia las dos columnas, volteada pone el título abajo y la última fila arriba (Arriba y Abajo siguen). Las placas y el texto quedan como están. Se aplica al abrir cada menú." } },
        { SbSaved, { "Saved seeds (%s)", "Graines gardées (%s)", "Gespeicherte Startwerte (%s)", "Semi salvati (%s)", "Semillas guardadas (%s)" } },
        { SbHeading, { "Saved seeds", "Graines gardées", "Gespeicherte Startwerte", "Semi salvati", "Semillas guardadas" } },
        { SbNone, { "No seed saved yet: play a skirmish, save a Multiverse game or dump a seed in the earth editor's Files.", "Aucune graine gardée : jouez une escarmouche, sauvegardez une partie Multivers ou exportez une graine depuis les Fichiers de l'éditeur de terre.", "Noch kein Startwert gespeichert: spiele ein Gefecht, speichere ein Multiversum-Spiel oder gib einen Startwert in den Dateien des Erdeditors aus.", "Nessun seme salvato: gioca una schermaglia, salva una partita Multiverso o esporta un seme dai File dell'editor della terra.", "Ninguna semilla guardada: juega una escaramuza, guarda una partida Multiverso o exporta una semilla desde los Archivos del editor de la tierra." } },
        { SbTip, { "Type or paste a seed (Ctrl+C, Ctrl+V); Ctrl+L: the saved seeds, any seed the game has kept.", "Tapez ou collez une graine (Ctrl+C, Ctrl+V) ; Ctrl+L : les graines gardées, toute graine que le jeu a conservée.", "Startwert tippen oder einfügen (Strg+C, Strg+V); Strg+L: die gespeicherten Startwerte, jeder, den das Spiel behalten hat.", "Scrivi o incolla un seme (Ctrl+C, Ctrl+V); Ctrl+L: i semi salvati, ogni seme che il gioco ha tenuto.", "Escribe o pega una semilla (Ctrl+C, Ctrl+V); Ctrl+L: las semillas guardadas, cualquiera que el juego haya guardado." } },
        { ScChains, { "Seed chains (%s)", "Chaînes de graines (%s)", "Startwert-Ketten (%s)", "Catene di semi (%s)", "Cadenas de semillas (%s)" } },
        { ScHeading, { "Seed chains", "Chaînes de graines", "Startwert-Ketten", "Catene di semi", "Cadenas de semillas" } },
        { ScRow, { "%s: %s games", "%s : %s parties", "%s: %s Spiele", "%s: %s partite", "%s: %s partidas" } },
        { ScNone, { "No chains yet. On a skirmish's result, Add to my chain keeps its seed in SaveGame\\Chains\\My chain.txt; any text file there (or in a mod's Multiverse\\Chains), a seed line a line, is a chain played one game after another.", "Aucune chaîne. Sur le résultat d'une escarmouche, Ajouter à ma chaîne garde sa graine dans SaveGame\\Chains\\My chain.txt ; tout fichier texte là (ou dans Multiverse\\Chains d'un mod), une ligne de graine par ligne, est une chaîne jouée partie après partie.", "Noch keine Ketten. Im Ergebnis eines Gefechts legt Zu meiner Kette seinen Startwert in SaveGame\\Chains\\My chain.txt ab; jede Textdatei dort (oder in Multiverse\\Chains eines Mods), eine Startwertzeile pro Zeile, ist eine Kette, Spiel für Spiel gespielt.", "Nessuna catena. Nel risultato di una schermaglia, Aggiungi alla mia catena tiene il suo seme in SaveGame\\Chains\\My chain.txt; ogni file di testo lì (o nel Multiverse\\Chains di una mod), una riga di seme per riga, è una catena giocata una partita dopo l'altra.", "Aún no hay cadenas. En el resultado de una escaramuza, Añadir a mi cadena guarda su semilla en SaveGame\\Chains\\My chain.txt; cualquier archivo de texto allí (o en Multiverse\\Chains de un mod), una línea de semilla por línea, es una cadena jugada partida tras partida." } },
        { ScNext, { "Next in the chain (%s)", "Suivante de la chaîne (%s)", "Nächstes der Kette (%s)", "Prossima della catena (%s)", "Siguiente de la cadena (%s)" } },
        { ScAdd, { "Add to my chain", "Ajouter à ma chaîne", "Zu meiner Kette", "Aggiungi alla mia catena", "Añadir a mi cadena" } },
        { ScAdded, { "Added to %s", "Ajoutée à %s", "Zu %s hinzugefügt", "Aggiunta a %s", "Añadida a %s" } },
        { NeNeutral, { "Neutral sectors: %s", "Secteurs neutres : %s", "Neutrale Sektoren: %s", "Settori neutrali: %s", "Sectores neutrales: %s" } },
        { NeAsBalance, { "as the balance gives", "selon l'équilibre", "nach dem Gleichgewicht", "secondo l'equilibrio", "según el equilibrio" } },
        { NeNone, { "none", "aucun", "keine", "nessuno", "ninguno" } },
        { NeAll, { "all but the homes", "tous sauf les bases", "alle außer den Heimaten", "tutti tranne le basi", "todos menos las bases" } },
        { NeTip, { "The sectors no one holds at the start, as the original's campaign has. The ones nearest the front go first; the two homes are always held.", "Les secteurs que personne ne tient au départ, comme dans la campagne d'origine. Ceux près du front d'abord ; les deux bases sont toujours tenues.", "Die Sektoren, die zu Beginn niemand hält, wie im Feldzug des Originals. Die der Front am nächsten zuerst; die beiden Heimaten sind immer besetzt.", "I settori che nessuno tiene all'inizio, come nella campagna originale. Prima quelli vicini al fronte; le due basi sono sempre tenute.", "Los sectores que nadie tiene al empezar, como en la campaña original. Primero los más cercanos al frente; las dos bases siempre están ocupadas." } },
        { HmHumans, { "Humans' home: %s", "Base humaine : %s", "Heimat der Menschen: %s", "Base umana: %s", "Base humana: %s" } },
        { HmMartians, { "Martians' home: %s", "Base martienne : %s", "Heimat der Marsianer: %s", "Base marziana: %s", "Base marciana: %s" } },
        { HmOriginal, { "%s (the original's)", "%s (celle de l'original)", "%s (die des Originals)", "%s (quella originale)", "%s (la del original)" } },
        { HmTip, { "Where the side's capital stands: the original's map as it is, the capital's HQ and its base laid on the new sector's own sites, each moved only as far as its ground needs.", "Où se trouve la capitale du camp : la carte d'origine telle quelle, le QG de la capitale et sa base posés sur les emplacements du nouveau secteur, chacun déplacé juste assez pour son terrain.", "Wo die Hauptstadt der Seite steht: die Karte des Originals wie sie ist, das Hauptquartier und seine Basis auf die Plätze des neuen Sektors gesetzt, jedes nur so weit verschoben, wie sein Boden verlangt.", "Dove sta la capitale dello schieramento: la mappa originale com'è, il QG della capitale e la sua base posati sui siti del nuovo settore, ognuno spostato solo quanto serve al terreno.", "Dónde está la capital del bando: el mapa original tal cual, el cuartel general y su base colocados en los sitios del nuevo sector, cada uno movido solo lo que su terreno pide." } },
        { TcForest, { "forest", "forêt", "Wald", "foresta", "bosque" } },
        { TcMeadow, { "meadow", "prairie", "Wiese", "prato", "pradera" } },
        { TcSand, { "sand", "sable", "Sand", "sabbia", "arena" } },
        { TcRock, { "rock", "roche", "Fels", "roccia", "roca" } },
        { TcSnow, { "snow", "neige", "Schnee", "neve", "nieve" } },
        { TcMarsh, { "marsh", "marais", "Sumpf", "palude", "pantano" } },
        { TcRedWeed, { "red weed", "herbe rouge", "rotes Kraut", "erba rossa", "hierba roja" } },
        { TcShallows, { "shallows", "hauts-fonds", "Untiefen", "bassi fondali", "bajíos" } },
        { TcDeep, { "deep water", "eaux profondes", "tiefes Wasser", "acque profonde", "aguas profundas" } },
        { EeTintColour, { "Colour brush: %s (T paints, Shift+T the next).", "Pinceau de couleur : %s (T peint, Maj+T la suivante).", "Farbpinsel: %s (T malt, Umschalt+T die nächste).", "Pennello colore: %s (T dipinge, Maiusc+T il prossimo).", "Pincel de color: %s (T pinta, Mayús+T el siguiente)." } },
        { EeTintPainted, { "Painted %s (Backspace undoes).", "%s peint (Retour arrière annule).", "%s gemalt (Rücktaste macht rückgängig).", "%s dipinto (Backspace annulla).", "%s pintado (Retroceso deshace)." } },
        { EeTintUnseen, { "Seen with Layered war map 2.", "Visible avec Carte de guerre en couches 2.", "Sichtbar mit Kriegskarte in Schichten 2.", "Visibile con Mappa di guerra a strati 2.", "Visible con Mapa de guerra en capas 2." } },
        { KyMapTint, { "Paint a colour (Shift: the next colour)", "Peindre une couleur (Maj : la suivante)", "Eine Farbe malen (Umschalt: die nächste)", "Dipingi un colore (Maiusc: il prossimo)", "Pintar un color (Mayús: el siguiente)" } },
        { TxColours, { "Text colours", "Couleurs du texte", "Textfarben", "Colori del testo", "Colores del texto" } },
        { TxAbout, { "Each row is drawn in its own colour as you move it. The menus take the new colours at once, other screens the next time they open.", "Chaque ligne est dessinée dans sa propre couleur quand vous la déplacez. Les menus prennent les nouvelles couleurs aussitôt, les autres écrans à leur prochaine ouverture.", "Jede Zeile wird beim Verschieben in ihrer eigenen Farbe gezeichnet. Die Menüs übernehmen die neuen Farben sofort, andere Bildschirme beim nächsten Öffnen.", "Ogni riga è disegnata nel suo colore mentre la sposti. I menu prendono i nuovi colori subito, le altre schermate alla prossima apertura.", "Cada fila se dibuja en su propio color al moverla. Los menús toman los colores nuevos al momento, las demás pantallas la próxima vez que se abran." } },
        { TxGroup, { "Showing: %s", "Affichage : %s", "Zeigt: %s", "Mostra: %s", "Mostrando: %s" } },
        { TxGrMenus, { "menus", "menus", "Menüs", "menu", "menús" } },
        { TxGrMessages, { "messages", "messages", "Meldungen", "messaggi", "mensajes" } },
        { TxGrBriefing, { "briefing", "briefing", "Einsatzbesprechung", "briefing", "informe" } },
        { TxGrResearch, { "research", "recherche", "Forschung", "ricerca", "investigación" } },
        { MpSkirmish, { "Skirmish: %s", "Escarmouche : %s", "Gefecht: %s", "Schermaglia: %s", "Escaramuza: %s" } },
        { MpSetUpSkirmish, { "Set up the skirmish", "Régler l'escarmouche", "Gefecht einstellen", "Imposta la schermaglia", "Preparar la escaramuza" } },
        { MpUseSkirmish, { "Use for the match", "Utiliser pour la partie", "Für das Spiel nehmen", "Usa per la partita", "Usar para la partida" } },
        { MpSkirmishLine, { "The skirmish: %s", "L'escarmouche : %s", "Das Gefecht: %s", "La schermaglia: %s", "La escaramuza: %s" } },
        { MpSkirmishOver, { "The skirmish is over.", "L'escarmouche est terminée.", "Das Gefecht ist vorbei.", "La schermaglia è finita.", "La escaramuza ha terminado." } },
        { MpSkirmishTip, { "The Skirmish menu's settings, made on this machine and sent to the other player: a battle (its sides, bases, teams and bots) or a random campaign.",
                           "Les réglages du menu Escarmouche, préparés sur cette machine et envoyés à l'autre joueur : une bataille (camps, bases, équipes et ordinateurs) ou une campagne aléatoire.",
                           "Die Einstellungen des Gefecht-Menüs, auf diesem Rechner gemacht und dem anderen Spieler geschickt: eine Schlacht (Seiten, Basen, Teams und Computer) oder ein Zufallsfeldzug.",
                           "Le impostazioni del menu Schermaglia, preparate su questa macchina e inviate all'altro giocatore: una battaglia (schieramenti, basi, squadre e computer) o una campagna casuale.",
                           "Los ajustes del menú Escaramuza, preparados en esta máquina y enviados al otro jugador: una batalla (bandos, bases, equipos y ordenadores) o una campaña aleatoria." } },
        { SkSidesRow, { "Sides: %s", "Camps : %s", "Seiten: %s", "Schieramenti: %s", "Bandos: %s" } },
        { DsWatch3D, { "Watch in 3D: %s", "Regarder en 3D : %s", "In 3D zusehen: %s", "Guarda in 3D: %s", "Ver en 3D: %s" } },
        { DsWatchNever, { "never", "jamais", "nie", "mai", "nunca" } },
        { DsWatchDemos, { "the demo battles", "les batailles de démo", "die Demo-Schlachten", "le battaglie dimostrative", "las batallas de demostración" } },
        { DsWatchReplays, { "the replays", "les rediffusions", "die Wiederholungen", "i replay", "las repeticiones" } },
        { DsWatchBoth, { "demos and replays", "démos et rediffusions", "Demos und Wiederholungen", "demo e replay", "demos y repeticiones" } },
        { DsReplayClock, { "Replay clock: %s", "Horloge des rediffusions : %s", "Uhr der Wiederholungen: %s", "Orologio dei replay: %s", "Reloj de las repeticiones: %s" } },
        { DsOn, { "on", "oui", "an", "sì", "sí" } },
        { DsOff, { "off", "non", "aus", "no", "no" } },
        { DsHideHud, { "Hide the HUD: %s", "Cacher l'interface : %s", "HUD ausblenden: %s", "Nascondi l'HUD: %s", "Ocultar el HUD: %s" } },
        { DsHideReplays, { "replays and demos", "rediffusions et démos", "Wiederholungen und Demos", "replay e demo", "repeticiones y demos" } },
        { DsHideAll, { "every battle", "toutes les batailles", "jede Schlacht", "ogni battaglia", "todas las batallas" } },
        { DsWatchTip, { "The demo battles and the replays shown in the 3D view, the camera following the fighting. Escape or F8 goes back to the battle's own view.",
                        "Les batailles de démo et les rediffusions montrées en 3D, la caméra suivant les combats. Échap ou F8 revient à la vue de la bataille.",
                        "Die Demo-Schlachten und Wiederholungen in der 3D-Ansicht, die Kamera folgt den Kämpfen. Escape oder F8 kehrt zur eigenen Ansicht zurück.",
                        "Le battaglie dimostrative e i replay nella vista 3D, la telecamera segue i combattimenti. Esc o F8 torna alla vista della battaglia.",
                        "Las batallas de demostración y las repeticiones en la vista 3D, la cámara sigue los combates. Escape o F8 vuelve a la vista de la batalla." } },
        { DsClockTip, { "A replay played at the war map clock's speeds: its calendar and speed slider, the digits 1-9 and 0; a click elsewhere goes back to normal speed.",
                        "Une rediffusion jouée aux vitesses de l'horloge de la carte : son calendrier et son curseur, les chiffres 1-9 et 0 ; un clic ailleurs revient à la vitesse normale.",
                        "Eine Wiederholung mit den Geschwindigkeiten der Kartenuhr: Kalender und Regler, die Ziffern 1-9 und 0; ein Klick anderswo kehrt zur normalen Geschwindigkeit zurück.",
                        "Un replay alle velocità dell'orologio della mappa: calendario e cursore, le cifre 1-9 e 0; un clic altrove torna alla velocità normale.",
                        "Una repetición a las velocidades del reloj del mapa: su calendario y su control, las cifras 1-9 y 0; un clic en otro sitio vuelve a la velocidad normal." } },
        { DsHideTip, { "The battle's HUD (the group icons, the minimap, the replay clock) hidden. F9 hides or shows it in any battle either way.",
                       "L'interface de la bataille (icônes de groupe, mini-carte, horloge) cachée. F9 la cache ou la montre dans toute bataille.",
                       "Das HUD der Schlacht (Gruppensymbole, Minikarte, Uhr) ausgeblendet. F9 blendet es in jeder Schlacht aus oder ein.",
                       "L'HUD della battaglia (icone dei gruppi, minimappa, orologio) nascosto. F9 lo nasconde o lo mostra in ogni battaglia.",
                       "El HUD de la batalla (iconos de grupo, minimapa, reloj) oculto. F9 lo oculta o lo muestra en cualquier batalla." } },
        { CoThirdSide, { "Third side: turned %s", "Troisième camp : tourné de %s", "Dritte Seite: gedreht um %s", "Terzo schieramento: ruotato di %s", "Tercer bando: girado %s" } },
        { CoMoreColours, { "More colours: other sides, text, made earths", "Plus de couleurs : autres camps, texte, terres créées", "Mehr Farben: weitere Seiten, Text, erschaffene Welten", "Altri colori: altri schieramenti, testo, terre create", "Más colores: otros bandos, texto, tierras creadas" } },
        { SkBotsRow, { "Computer sides: %s", "Camps de l'ordinateur : %s", "Computerseiten: %s", "Schieramenti del computer: %s", "Bandos del ordenador: %s" } },
        { SkBotsShared, { "one player for all", "un seul joueur pour tous", "ein Spieler für alle", "un giocatore per tutti", "un jugador para todos" } },
        { SkBotsOwn, { "each its own player", "chacun son propre joueur", "jede ihr eigener Spieler", "ognuno il proprio giocatore", "cada uno su propio jugador" } },
        { SkBotsTip, { "With more than two sides: one computer player for every computer side (as before), or each its own, going out for the other teams' bases as well as what it sees (bots=own in the seed line; a network match's bots too).", "Avec plus de deux camps : un seul joueur de l'ordinateur pour tous ses camps (comme avant), ou chacun le sien, qui part prendre les bases des autres équipes en plus de ce qu'il voit (bots=own dans la ligne de graine ; les bots d'une partie en réseau aussi).", "Bei mehr als zwei Seiten: ein Computerspieler für alle Computerseiten (wie bisher) oder jede ihr eigener, der die Basen der anderen Teams angreift und dazu, was er sieht (bots=own in der Saatzeile; auch die Bots eines Netzwerkspiels).", "Con più di due schieramenti: un solo giocatore del computer per tutti (come prima), o ognuno il proprio, che va a prendere le basi delle altre squadre oltre a ciò che vede (bots=own nella riga del seme; anche i bot di una partita in rete).", "Con más de dos bandos: un jugador del ordenador para todos sus bandos (como antes), o cada uno el suyo, que sale a tomar las bases de los otros equipos además de lo que ve (bots=own en la línea de semilla; también los bots de una partida en red)." } },
        { SkBotsEach, { "%s, each bot its own", "%s, chaque bot le sien", "%s, jeder Bot sein eigener", "%s, ogni bot il proprio", "%s, cada bot el suyo" } },
        { MenuFile, { "Menus file", "Fichier des menus", "Menüdatei", "File dei menu", "Archivo de menús" } },
        { MenuFileOff, { "Off", "Non", "Aus", "No", "No" } },
        { MenuFileWritten, { "Read and written", "Lu et écrit", "Gelesen und geschrieben", "Letto e scritto", "Leído y escrito" } },
        { MenuFileRead, { "Read only", "Lu seulement", "Nur gelesen", "Solo letto", "Solo leído" } },
        { MenuFileTip, { "WoWEngine.ini in the game folder (or a mod's own) lays out every menu: comment out a row's line to hide it, move lines to reorder, add rows with add = lines (README section 15)", "WoWEngine.ini dans le dossier du jeu (ou celui d'un mod) dispose chaque menu : commentez la ligne d'une entrée pour la cacher, déplacez les lignes pour les réordonner, ajoutez des entrées avec add =", "WoWEngine.ini im Spielordner (oder der eines Mods) legt jedes Menü fest: eine Zeile auskommentieren blendet den Eintrag aus, Zeilen verschieben ordnet um, add = fügt Einträge hinzu", "WoWEngine.ini nella cartella del gioco (o quello di una mod) dispone ogni menu: commenta la riga di una voce per nasconderla, sposta le righe per riordinarle, aggiungi voci con add =", "WoWEngine.ini en la carpeta del juego (o el de un mod) dispone cada menú: comenta la línea de una entrada para ocultarla, mueve líneas para reordenarlas, añade entradas con add =" } },
        { SsRow, { "Side swap (H): %s", "Changement de camp (H) : %s", "Seitenwechsel (H): %s", "Cambio di schieramento (H): %s", "Cambio de bando (H): %s" } },
        { SsOrders, { "only whose side you order", "seulement le camp que vous commandez", "nur wessen Seite Sie befehligen", "solo lo schieramento che comandi", "solo el bando que mandas" } },
        { SsFull, { "full: the computer takes the side left", "complet : l'ordinateur prend le camp quitté", "ganz: der Computer übernimmt die verlassene Seite", "completo: il computer prende lo schieramento lasciato", "completo: el ordenador toma el bando dejado" } },
        { SsTip, { "H in a single-player game switches your side, on the war map and in battle. Only whose side you order: the computer goes on playing its own; full: it takes the side you left, its war map sites that faction's, in a battle under way too, and gives it back when you press H again", "H dans une partie solo change votre camp, sur la carte de guerre et en bataille. Seulement le camp commandé : l'ordinateur continue le sien ; complet : il prend le camp quitté, et le rend quand vous appuyez de nouveau sur H", "H in einem Einzelspielerspiel wechselt Ihre Seite, auf der Kriegskarte und in der Schlacht. Nur wessen Seite: der Computer spielt seine weiter; ganz: er übernimmt die verlassene Seite und gibt sie beim nächsten H zurück", "H in una partita in singolo cambia il tuo schieramento, sulla mappa di guerra e in battaglia. Solo quello comandato: il computer continua il suo; completo: prende quello lasciato e lo restituisce al prossimo H", "H en una partida individual cambia tu bando, en el mapa de guerra y en batalla. Solo el que mandas: el ordenador sigue con el suyo; completo: toma el bando dejado y lo devuelve al pulsar H otra vez" } },
        { DmMenu, { "Demo battles", "Batailles de démonstration", "Vorführschlachten", "Battaglie dimostrative", "Batallas de demostración" } },
        { DmAbout, { "With nothing pressed on the main menu, a battle skirmish plays from a fresh seed, the computer on both sides; any key or click goes back. Its choices are [Modern] \"Demo battle ...\" in WoWRevived.ini as well.", "Sans rien toucher au menu principal, une escarmouche joue à partir d'une nouvelle graine, l'ordinateur des deux côtés ; une touche ou un clic revient. Ses choix sont aussi [Modern] \"Demo battle ...\" dans WoWRevived.ini.", "Wird im Hauptmenü nichts gedrückt, spielt ein Gefecht aus einem neuen Startwert, der Computer auf beiden Seiten; eine Taste oder ein Klick kehrt zurück. Die Optionen stehen auch als [Modern] \"Demo battle ...\" in WoWRevived.ini.", "Senza premere nulla nel menu principale, una schermaglia si gioca da un nuovo seme, il computer da entrambe le parti; un tasto o un clic torna indietro. Le scelte sono anche [Modern] \"Demo battle ...\" in WoWRevived.ini.", "Sin pulsar nada en el menú principal, una escaramuza se juega desde una semilla nueva, el ordenador en ambos bandos; una tecla o un clic vuelve. Sus opciones están también como [Modern] \"Demo battle ...\" en WoWRevived.ini." } },
        { DmAfter, { "Plays after: %s", "Joue après : %s", "Spielt nach: %s", "Parte dopo: %s", "Empieza tras: %s" } },
        { DmMinutes, { "%s minutes", "%s minutes", "%s Minuten", "%s minuti", "%s minutos" } },
        { DmSeen, { "Seen from: %s", "Vue depuis : %s", "Gesehen von: %s", "Vista da: %s", "Vista desde: %s" } },
        { DmHalf, { "half each, in turn", "moitié chacun, à tour de rôle", "je zur Hälfte, abwechselnd", "metà ciascuno, a turno", "mitad cada uno, por turnos" } },
        { DmEditors, { "Also on the editors' menus: %s", "Aussi aux menus des éditeurs : %s", "Auch in den Editormenüs: %s", "Anche nei menu degli editor: %s", "También en los menús de los editores: %s" } },
        { DmNow, { "Watch one now", "En regarder une maintenant", "Jetzt eine ansehen", "Guardane una ora", "Ver una ahora" } },
        { DmLine, { "Its seed line's keys: %s", "Clés de sa ligne de graine : %s", "Schlüssel der Startwertzeile: %s", "Chiavi della riga del seme: %s", "Claves de su línea de semilla: %s" } },
        { DmQuiet, { "A quiet battle moves on after: %s", "Une bataille calme passe après : %s", "Eine ruhige Schlacht wechselt nach: %s", "Una battaglia calma passa dopo: %s", "Una batalla tranquila pasa tras: %s" } },
        { DmSeconds, { "%s seconds", "%s secondes", "%s Sekunden", "%s secondi", "%s segundos" } },
        { DmMusic, { "Music: %s", "Musique : %s", "Musik: %s", "Musica: %s", "Música: %s" } },
        { DmLandsRandom, { "random, made or the original's", "au hasard, faites ou de l'original", "zufällig, erzeugt oder die des Originals", "a caso, create o dell'originale", "al azar, creados o del original" } },
        { MpRow, { "Skirmish map: %s", "Carte d'escarmouche : %s", "Gefechtskarte: %s", "Mappa della schermaglia: %s", "Mapa de escaramuza: %s" } },
        { MpBeside, { "beside the menu", "à côté du menu", "neben dem Menü", "accanto al menu", "junto al menú" } },
        { MpMargin, { "in the menu's margin", "dans la marge du menu", "am Rand des Menüs", "nel margine del menu", "en el margen del menú" } },
        { MpTip, { "The Skirmish menus show the earth the game will play on, each sector in its side's colour at the start: beside the menu, as the earth editor's (a double click on a war map's earth opens its drawing), or small in the margin", "Les menus d'escarmouche montrent la terre de la partie, chaque secteur à la couleur de son camp : à côté du menu, comme l'éditeur de terre (un double clic ouvre son dessin), ou petite dans la marge", "Die Gefechtsmenüs zeigen die Erde des Spiels, jeder Sektor in der Farbe seiner Seite: neben dem Menü wie im Erdeditor (Doppelklick öffnet die Zeichnung) oder klein am Rand", "I menu della schermaglia mostrano la terra della partita, ogni settore nel colore del suo schieramento: accanto al menu, come l'editor della terra (un doppio clic apre il disegno), o piccola nel margine", "Los menús de escaramuza muestran la tierra de la partida, cada sector del color de su bando: junto al menú, como el editor de tierra (un doble clic abre su dibujo), o pequeña en el margen" } },
        { KyEdRoad, { "Road brush (Shift: pick up a stretch; Ctrl: curved or straight)", "Pinceau de route (Maj : prélever un tronçon ; Ctrl : courbe ou droite)", "Straßenpinsel (Umschalt: Stück aufnehmen; Strg: gebogen oder gerade)", "Pennello strada (Maiusc: preleva un tratto; Ctrl: curva o dritta)", "Pincel de carretera (Mayús: tomar un tramo; Ctrl: curva o recta)" } },
        { KyEdRailway, { "Railway brush (Shift: pick up a stretch; Ctrl: curved or straight)", "Pinceau de voie ferrée (Maj : prélever un tronçon ; Ctrl : courbe ou droite)", "Gleispinsel (Umschalt: Stück aufnehmen; Strg: gebogen oder gerade)", "Pennello ferrovia (Maiusc: preleva un tratto; Ctrl: curva o dritta)", "Pincel de vía férrea (Mayús: tomar un tramo; Ctrl: curva o recta)" } },
        { KyEdBridge, { "Bridge, one end then the other (Shift: the next kind)", "Pont, un bout puis l'autre (Maj : le type suivant)", "Brücke, ein Ende, dann das andere (Umschalt: nächste Art)", "Ponte, un capo poi l'altro (Maiusc: il tipo seguente)", "Puente, un extremo y luego el otro (Mayús: el tipo siguiente)" } },
        { EdsRoadWidth, { "Road brush width - %d", "Largeur du pinceau de route - %d", "Breite des Straßenpinsels - %d", "Larghezza pennello strada - %d", "Ancho del pincel de carretera - %d" } },
        { EdsRailWidth, { "Railway brush width - %d", "Largeur du pinceau de voie ferrée - %d", "Breite des Gleispinsels - %d", "Larghezza pennello ferrovia - %d", "Ancho del pincel de vía - %d" } },
        { EdsRoadCurves, { "Road and railway brushes curve", "Pinceaux route et voie ferrée en courbe", "Straßen- und Gleispinsel gebogen", "Pennelli strada e ferrovia curvi", "Pinceles de carretera y vía en curva" } },
        { EdsBrushes, { "Battle map editor's road and railway brushes", "Pinceaux route et voie ferrée de l'éditeur de bataille", "Straßen- und Gleispinsel des Schlachtkarten-Editors", "Pennelli strada e ferrovia dell'editor di battaglia", "Pinceles de carretera y vía del editor de batalla" } },
        { OpRow, { "Opening battle: %s", "Bataille d'ouverture : %s", "Eröffnungsschlacht: %s", "Battaglia d'apertura: %s", "Batalla inicial: %s" } },
        { OpNone, { "none, the war map first", "aucune, la carte de guerre d'abord", "keine, zuerst die Kriegskarte", "nessuna, prima la mappa di guerra", "ninguna, primero el mapa de guerra" } },
        { OpHome, { "your home attacked", "votre base attaquée", "Ihre Heimat angegriffen", "la tua base attaccata", "tu base atacada" } },
        { OpFront, { "the front, you attack", "le front, vous attaquez", "die Front, Sie greifen an", "il fronte, attacchi tu", "el frente, usted ataca" } },
        { OpTip, { "The game opens on a battle map rather than the war map: your home attacked, or one of the other side's sectors on the front for you to take. When it's over the war map carries on (opening= in the seed line).", "La partie s'ouvre sur une carte de bataille plutôt que sur la carte de guerre : votre base attaquée, ou un secteur adverse sur le front à prendre. Ensuite la carte de guerre continue (opening= dans la ligne de graine).", "Das Spiel beginnt auf einer Schlachtkarte statt der Kriegskarte: Ihre Heimat angegriffen oder ein gegnerischer Sektor an der Front zum Einnehmen. Danach geht die Kriegskarte weiter (opening= in der Seed-Zeile).", "La partita si apre su una mappa di battaglia invece che sulla mappa di guerra: la tua base attaccata, o un settore nemico sul fronte da prendere. Poi la mappa di guerra continua (opening= nella riga del seme).", "La partida empieza en un mapa de batalla en vez del mapa de guerra: tu base atacada, o un sector enemigo del frente para tomar. Después sigue el mapa de guerra (opening= en la línea de semilla)." } },
        { HmDragRow, { "Drag the homes on the map: %s", "Déplacer les bases sur la carte : %s", "Heimatbasen auf der Karte ziehen: %s", "Trascina le basi sulla mappa: %s", "Arrastrar las bases en el mapa: %s" } },
        { HmDragTip, { "On, the dotted home sectors on the earth beside the menu can be dragged to any other sector: put the Humans' home in Southampton or the Grampians. Dropped on the other side's home, the two swap. Kept in the seed line (homes=).", "Activé, les secteurs de base en pointillés sur la carte peuvent être déplacés vers n'importe quel secteur : la base humaine à Southampton ou dans les Grampians. Posée sur la base adverse, les deux s'échangent. Gardé dans la ligne de graine (homes=).", "Ein: die gepunkteten Heimatsektoren auf der Karte lassen sich auf jeden anderen Sektor ziehen: die Heimat der Menschen nach Southampton oder in die Grampians. Auf die gegnerische Heimat gezogen, tauschen beide. In der Seed-Zeile (homes=).", "Attivo, i settori base punteggiati sulla mappa si possono trascinare su qualsiasi settore: la base umana a Southampton o nei Grampiani. Rilasciata sulla base avversaria, le due si scambiano. Tenuto nella riga del seme (homes=).", "Activado, los sectores base punteados del mapa se pueden arrastrar a cualquier sector: la base humana en Southampton o en los Grampianos. Soltada sobre la base contraria, se intercambian. Guardado en la línea de semilla (homes=)." } },
        { HmSwap, { "Swap HQs", "Échanger les QG", "HQs tauschen", "Scambia i QG", "Intercambiar los CG" } },
        { CaMenu, { "Carrying", "Transport", "Transport", "Trasporto", "Transporte" } },
        { CaTip, { "Martian Flying Machines and Human Ironclads that carry land units over the sea, each an option.", "Les machines volantes martiennes et les cuirassés humains qui transportent des unités terrestres par-dessus la mer, chacun une option.", "Marsianische Flugmaschinen und menschliche Panzerschiffe, die Landeinheiten über das Meer tragen, jeweils eine Option.", "Macchine volanti marziane e corazzate umane che trasportano unità di terra oltre il mare, ognuna un'opzione.", "Máquinas voladoras marcianas y acorazados humanos que llevan unidades de tierra sobre el mar, cada uno una opción." } },
        { CaFliers, { "Flying Machines carry", "Les machines volantes transportent", "Flugmaschinen tragen", "Le macchine volanti trasportano", "Las máquinas voladoras transportan" } },
        { CaFlierLoad, { "Each Flying Machine carries: %s", "Chaque machine volante transporte : %s", "Jede Flugmaschine trägt: %s", "Ogni macchina volante trasporta: %s", "Cada máquina voladora lleva: %s" } },
        { CaBoats, { "Ironclads carry", "Les cuirassés transportent", "Panzerschiffe tragen", "Le corazzate trasportano", "Los acorazados transportan" } },
        { CaBoatLoad, { "Each Ironclad carries: %s", "Chaque cuirassé transporte : %s", "Jedes Panzerschiff trägt: %s", "Ogni corazzata trasporta: %s", "Cada acorazado lleva: %s" } },
        { CaBalloons, { "Observation Balloons carry", "Les ballons d'observation transportent", "Beobachtungsballone tragen", "I palloni d'osservazione trasportano", "Los globos de observación transportan" } },
        { CaBalloonLoad, { "Each Balloon carries: %s", "Chaque ballon transporte : %s", "Jeder Ballon trägt: %s", "Ogni pallone trasporta: %s", "Cada globo lleva: %s" } },
        { CaTable, { "A Balloon sets its load down over land, as a Flying Machine does. A mod can add its own carriers of any kind (sea, sky or land) with [Modern] \"Carriers\" in WoWRevived.ini: type:load:where, e.g. 28:2:any.", "Un ballon pose sa charge au-dessus de la terre, comme une machine volante. Un mod peut ajouter ses propres transporteurs (mer, ciel ou terre) avec [Modern] \"Carriers\" dans WoWRevived.ini : type:charge:où, p. ex. 28:2:any.", "Ein Ballon setzt seine Last über Land ab, wie eine Flugmaschine. Ein Mod kann eigene Träger jeder Art (See, Luft, Land) mit [Modern] \"Carriers\" in WoWRevived.ini hinzufügen: Typ:Last:Wo, z. B. 28:2:any.", "Un pallone fa scendere il carico sopra la terra, come una macchina volante. Una mod può aggiungere i propri trasportatori (mare, cielo o terra) con [Modern] \"Carriers\" in WoWRevived.ini: tipo:carico:dove, es. 28:2:any.", "Un globo baja su carga sobre tierra, como una máquina voladora. Un mod puede añadir sus propios transportes (mar, cielo o tierra) con [Modern] \"Carriers\" en WoWRevived.ini: tipo:carga:dónde, p. ej. 28:2:any." } },
        { CaHelp, { "Send land units together with carriers (select them all, then Move) and, if the carriers have room for them all, they go the carriers' way: over the sea with Ironclads, anywhere with Flying Machines. A Flying Machine group is 3 machines, so it carries a Martian group of 3 at 1 each. Only land units ride: never a boat, a flier or another carrier. Not in network matches yet.", "Envoyez des unités terrestres avec des transporteurs (sélectionnez-les tous, puis Déplacer) : s'il y a de la place pour toutes, elles suivent le chemin des transporteurs, par la mer avec les cuirassés, partout avec les machines volantes. Un groupe de machines volantes en compte 3 et porte donc un groupe martien de 3 à 1 chacune. Seules les unités terrestres embarquent. Pas encore en partie réseau.", "Schicken Sie Landeinheiten zusammen mit Trägern (alle auswählen, dann Bewegen): Haben die Träger Platz für alle, nehmen sie deren Weg, übers Meer mit Panzerschiffen, überallhin mit Flugmaschinen. Eine Gruppe Flugmaschinen sind 3, sie trägt also eine Marsgruppe von 3 zu je 1. Nur Landeinheiten fahren mit. Noch nicht in Netzwerkspielen.", "Invia unità di terra insieme ai trasportatori (selezionali tutti, poi Muovi): se c'è posto per tutte, seguono la via dei trasportatori, per mare con le corazzate, ovunque con le macchine volanti. Un gruppo di macchine volanti è di 3, quindi porta un gruppo marziano di 3 a 1 ciascuna. Solo le unità di terra salgono. Non ancora nelle partite in rete.", "Envía unidades de tierra junto con transportes (selecciónalos todos, luego Mover): si caben todas, siguen el camino de los transportes, por mar con los acorazados, a cualquier parte con las máquinas voladoras. Un grupo de máquinas voladoras son 3, así que lleva un grupo marciano de 3 a 1 cada una. Solo suben unidades de tierra. Aún no en partidas en red." } },
        { DrBreak, { "Break up: %s", "Morceler : %s", "Zerteilen: %s", "Frammenta: %s", "Fragmentar: %s" } },
        { DrBreakDone, { "Sector %s broken into %s parts.", "Secteur %s morcelé en %s parties.", "Sektor %s in %s Teile zerteilt.", "Settore %s frammentato in %s parti.", "Sector %s fragmentado en %s partes." } },
        { DrBreakHelp, { "Break up: click a sector to break it into parts (2-4) inside its own borders; the wheel or a click on the button again sets how many.", "Morceler : cliquez un secteur pour le couper en parties (2 à 4) dans ses propres frontières ; la molette ou un nouveau clic sur le bouton règle combien.", "Zerteilen: Klick auf einen Sektor teilt ihn in Teile (2-4) innerhalb seiner Grenzen; das Mausrad oder ein weiterer Klick auf die Schaltfläche stellt die Anzahl ein.", "Frammenta: fai clic su un settore per dividerlo in parti (2-4) dentro i suoi confini; la rotella o un altro clic sul pulsante sceglie quante.", "Fragmentar: haga clic en un sector para dividirlo en partes (2-4) dentro de sus fronteras; la rueda o otro clic en el botón elige cuántas." } },
        { MsRow, { "Battle map sizes: %s", "Taille des cartes de bataille : %s", "Größe der Schlachtkarten: %s", "Dimensioni delle mappe di battaglia: %s", "Tamaño de los mapas de batalla: %s" } },
        { MsDealt, { "as dealt", "au hasard", "wie verteilt", "a caso", "al azar" } },
        { MsBySize, { "by sector size", "selon le secteur", "nach Sektorgröße", "secondo il settore", "según el sector" } },
        { MsFar, { "(%s sectors' battle maps far from their size)", "(%s secteurs ont une carte de bataille loin de leur taille)", "(%s Sektoren mit Schlachtkarten weit von ihrer Größe)", "(%s settori con mappe di battaglia lontane dalla loro dimensione)", "(%s sectores con mapas de batalla lejos de su tamaño)" } },
        { SsButton, { "Data Analysis", "Analyse des données", "Datenanalyse", "Analisi dei dati", "Análisis de datos" } },
        { SsTable, { "the table", "le tableau", "die Tabelle", "la tabella", "la tabla" } },
        { SsCount, { "Counting: %s", "Compte : %s", "Gezählt: %s", "Conteggio: %s", "Contando: %s" } },
        { SsCountBase, { "the base game's setups", "les configurations du jeu de base", "die Aufstellungen des Grundspiels", "le configurazioni del gioco base", "las configuraciones del juego base" } },
        { SsCountOptions, { "with every option", "avec chaque option", "mit jeder Option", "con ogni opzione", "con cada opción" } },
        { SsCountPlay, { "every playthrough", "chaque partie jouée", "jeder Spieldurchgang", "ogni partita", "cada partida" } },
        { MgRow, { "Made battle maps' size: %s", "Taille des cartes de bataille créées : %s", "Größe der gemachten Schlachtkarten: %s", "Dimensione delle mappe di battaglia create: %s", "Tamaño de los mapas de batalla creados: %s" } },
        { MgSame, { "the borrowed map's", "celle de la carte empruntée", "die der geliehenen Karte", "quella della mappa presa in prestito", "el del mapa prestado" } },
        { BtPaused, { "Paused (Pause goes on). Orders given now are carried out when it goes on.", "En pause (Pause pour reprendre). Les ordres donnés maintenant s'exécutent à la reprise.", "Angehalten (Pause läuft weiter). Jetzt gegebene Befehle werden ausgeführt, wenn es weiterläuft.", "In pausa (Pausa per riprendere). Gli ordini dati ora si eseguono alla ripresa.", "En pausa (Pausa para seguir). Las órdenes dadas ahora se cumplen al seguir." } },
        { PkRow, { "Pause key in battles: %s", "Touche Pause en bataille : %s", "Pause-Taste in Schlachten: %s", "Tasto Pausa in battaglia: %s", "Tecla Pausa en batallas: %s" } },
        { PkTip, { "On, the Pause key holds any battle that isn't a network match's (your own, a replay, a demo) and lets it go on; orders given meanwhile are carried out when it goes on.", "Activé, la touche Pause arrête toute bataille hors réseau (la vôtre, une reprise, une démonstration) et la relance ; les ordres donnés entre-temps s'exécutent à la reprise.", "Ein: die Pause-Taste hält jede Schlacht außer Netzwerkpartien an (eure, eine Wiederholung, eine Vorführung) und lässt sie weiterlaufen; Befehle von währenddessen werden dann ausgeführt.", "Attivo, il tasto Pausa ferma ogni battaglia non in rete (la vostra, un replay, una dimostrazione) e la riprende; gli ordini dati nel frattempo si eseguono alla ripresa.", "Activado, la tecla Pausa detiene cualquier batalla que no sea en red (la vuestra, una repetición, una demostración) y la reanuda; las órdenes dadas mientras se cumplen al seguir." } },
        { CuUnload, { "Unload", "Débarquer", "Entladen", "Sbarcare", "Desembarcar" } },
        { CuBattle, { "Carried units ride in battle", "Les unités transportées restent à bord en bataille", "Getragene Einheiten fahren in der Schlacht mit", "Le unità trasportate restano a bordo in battaglia", "Las unidades transportadas van a bordo en batalla" } },
        { CuHold, { "Loaded carriers hold fire", "Les transporteurs chargés ne tirent pas", "Beladene Träger feuern nicht", "I trasportatori carichi non sparano", "Los transportes cargados no disparan" } },
        { CuHelp, { "In battle, units that came in on carriers start aboard: right-click a carrier and choose Unload (or press U) to set them down, over land for a Flying Machine, by the shore for an Ironclad. A carrier that is destroyed takes its riders with it.", "En bataille, les unités arrivées par transporteur commencent à bord : clic droit sur le transporteur puis Débarquer (ou U) pour les poser, au-dessus de la terre pour une machine volante, près du rivage pour un cuirassé. Un transporteur détruit emporte ses passagers.", "In der Schlacht beginnen mit Trägern gekommene Einheiten an Bord: Rechtsklick auf den Träger, dann Entladen (oder U), um sie abzusetzen, über Land bei einer Flugmaschine, am Ufer bei einem Panzerschiff. Ein zerstörter Träger nimmt seine Insassen mit.", "In battaglia le unità arrivate coi trasportatori iniziano a bordo: clic destro sul trasportatore e Sbarcare (o U) per farle scendere, sopra la terra per una macchina volante, vicino alla riva per una corazzata. Un trasportatore distrutto porta con sé i passeggeri.", "En batalla, las unidades que llegaron en transportes empiezan a bordo: clic derecho en el transporte y Desembarcar (o U) para bajarlas, sobre tierra con una máquina voladora, junto a la orilla con un acorazado. Un transporte destruido se lleva a sus pasajeros." } },
        { CsRow, { "Attackers carried: %s", "Attaquants transportés : %s", "Angreifer getragen: %s", "Attaccanti trasportati: %s", "Atacantes transportados: %s" } },
        { CsFliers, { "Flying Machines", "machines volantes", "Flugmaschinen", "macchine volanti", "máquinas voladoras" } },
        { CsBoats, { "Ironclads", "cuirassés", "Panzerschiffe", "corazzate", "acorazados" } },
        { CsBoth, { "both", "les deux", "beide", "entrambi", "ambos" } },
        { CsTip, { "The attackers' land units start the battle aboard their own Flying Machines or Ironclads (if they have them and room for whole groups); Unload sets them down. Each carries the Carrying menu's load. In the seed line as carry=.", "Les unités terrestres des attaquants commencent à bord de leurs machines volantes ou cuirassés (s'ils en ont, avec de la place pour des groupes entiers) ; Débarquer les pose. Charge du menu Transport. Dans la ligne de graine : carry=.", "Die Landeinheiten der Angreifer beginnen an Bord ihrer Flugmaschinen oder Panzerschiffe (wenn vorhanden und Platz für ganze Gruppen); Entladen setzt sie ab. Last aus dem Menü Tragen. In der Saatzeile als carry=.", "Le unità di terra degli attaccanti iniziano a bordo delle loro macchine volanti o corazzate (se ne hanno, con posto per gruppi interi); Sbarcare le fa scendere. Carico dal menu Trasporto. Nella riga del seme: carry=.", "Las unidades de tierra de los atacantes empiezan a bordo de sus máquinas voladoras o acorazados (si los tienen y caben grupos enteros); Desembarcar las baja. Carga del menú Transporte. En la línea de semilla: carry=." } },
        { DmKeys, { "Enter: take control. Space: pause. R: again. F: a favourite. Any other key ends it.", "Entrée : prendre le contrôle. Espace : pause. R : à nouveau. F : un favori. Toute autre touche y met fin.", "Eingabe: übernehmen. Leertaste: Pause. R: noch einmal. F: ein Favorit. Jede andere Taste beendet sie.", "Invio: prendi il comando. Spazio: pausa. R: di nuovo. F: un preferito. Qualsiasi altro tasto la termina.", "Intro: tomar el control. Espacio: pausa. R: otra vez. F: un favorito. Cualquier otra tecla la termina." } },
        { DmPaused, { "Paused: Space goes on, Enter takes control.", "En pause : Espace pour reprendre, Entrée pour prendre le contrôle.", "Angehalten: Leertaste läuft weiter, Eingabe übernimmt.", "In pausa: Spazio per riprendere, Invio per prendere il comando.", "En pausa: Espacio para seguir, Intro para tomar el control." } },
        { DmTaken, { "You have the %s: Enter again for the other side, until your first order.", "Vous avez les %s : Entrée à nouveau pour l'autre camp, jusqu'à votre premier ordre.", "Ihr habt die %s: Eingabe noch einmal für die andere Seite, bis zu Eurem ersten Befehl.", "Avete gli %s: Invio di nuovo per l'altra parte, fino al vostro primo ordine.", "Tenéis a los %s: Intro otra vez para el otro bando, hasta vuestra primera orden." } },
        { DmFavoured, { "Kept in Favourites.txt: %s", "Gardée dans Favourites.txt : %s", "In Favourites.txt behalten: %s", "Tenuta in Favourites.txt: %s", "Guardada en Favourites.txt: %s" } },
        { DmTakeRow, { "Demo battles' keys: %s", "Touches des démonstrations : %s", "Tasten der Vorführschlachten: %s", "Tasti delle dimostrazioni: %s", "Teclas de las demostraciones: %s" } },
        { DmTakeTip, { "On, a demo battle can be paused (Space), taken over (Enter, and Enter again for the other side until your first order), played again from its start (R) or kept as a favourite (F); every demo's seed line goes in SaveGame\\Demos.txt and the seed book. Off, any key ends it, as before.", "Activé, une démonstration peut être mise en pause (Espace), reprise en main (Entrée, et Entrée à nouveau pour l'autre camp jusqu'au premier ordre), rejouée depuis le début (R) ou gardée en favori (F) ; la ligne de graine de chaque démonstration va dans SaveGame\\Demos.txt et le carnet de graines. Désactivé, toute touche y met fin.", "Ein: eine Vorführschlacht lässt sich anhalten (Leertaste), übernehmen (Eingabe, und noch einmal für die andere Seite bis zum ersten Befehl), von vorn spielen (R) oder als Favorit behalten (F); die Startwertzeile jeder Vorführung kommt in SaveGame\\Demos.txt und das Startwertbuch. Aus: jede Taste beendet sie.", "Attivo, una dimostrazione si può mettere in pausa (Spazio), prendere in mano (Invio, e di nuovo per l'altra parte fino al primo ordine), rigiocare dall'inizio (R) o tenere come preferita (F); la riga del seme di ogni dimostrazione va in SaveGame\\Demos.txt e nel libro dei semi. Disattivo, qualsiasi tasto la termina.", "Activado, una demostración se puede pausar (Espacio), tomar (Intro, y otra vez para el otro bando hasta la primera orden), jugar de nuevo desde el principio (R) o guardar como favorita (F); la línea de semilla de cada demostración va a SaveGame\\Demos.txt y al libro de semillas. Desactivado, cualquier tecla la termina." } },
        { GiRow, { "Group icons: %s", "Icônes de groupe : %s", "Gruppensymbole: %s", "Icone dei gruppi: %s", "Iconos de grupo: %s" } },
        { GiCrowded, { "by type when crowded", "par type si trop nombreuses", "nach Typ, wenn es zu viele sind", "per tipo se troppe", "por tipo si hay demasiados" } },
        { GiAlways, { "by type", "par type", "nach Typ", "per tipo", "por tipo" } },
        { GiTip, { "The battle's group icons, one for each of your groups as in the original, or each unit type's groups under one icon with their count (when there are more than fit on a row, or always): a click selects them all, Shift adds them, a second click looks at them. For battles with many groups, as large multiplayer games have.", "Les icônes de groupe de la bataille, une par groupe comme dans l'original, ou les groupes de chaque type d'unité sous une seule icône avec leur nombre (quand elles ne tiennent pas sur une ligne, ou toujours) : un clic les sélectionne tous, Maj les ajoute, un second clic les montre. Pour les batailles à nombreux groupes, comme les grandes parties multijoueurs.", "Die Gruppensymbole der Schlacht, eines je Gruppe wie im Original, oder die Gruppen jedes Einheitentyps unter einem Symbol mit ihrer Anzahl (wenn sie nicht in eine Reihe passen, oder immer): ein Klick wählt alle, Umschalt fügt sie hinzu, ein zweiter Klick zeigt sie. Für Schlachten mit vielen Gruppen, wie in großen Mehrspielerpartien.", "Le icone dei gruppi della battaglia, una per gruppo come nell'originale, o i gruppi di ogni tipo di unità sotto un'icona sola con il loro numero (quando non stanno in una riga, o sempre): un clic li seleziona tutti, Maiusc li aggiunge, un secondo clic li mostra. Per battaglie con molti gruppi, come le grandi partite multigiocatore.", "Los iconos de grupo de la batalla, uno por grupo como en el original, o los grupos de cada tipo de unidad bajo un solo icono con su número (cuando no caben en una fila, o siempre): un clic los selecciona todos, Mayús los añade, un segundo clic los muestra. Para batallas con muchos grupos, como las grandes partidas multijugador." } },
        { HmIslandRow, { "Homes on islands: %s", "Bases sur les îles : %s", "Heimatbasen auf Inseln: %s", "Basi sulle isole: %s", "Bases en islas: %s" } },
        { HmIslandTip, { "Off, a home can't be dragged to a sector cut off by the sea (a lone island like the Isle of Man), where neither side could build up, and a made earth puts both homes on its largest land. On, a home can be dropped on any sector.", "Désactivé, une base ne peut pas être posée sur un secteur coupé par la mer (une île seule comme l'île de Man), d'où aucun camp ne pourrait se développer, et une terre générée met les deux bases sur sa plus grande terre. Activé, n'importe quel secteur.", "Aus: eine Heimatbasis lässt sich nicht auf einen vom Meer abgeschnittenen Sektor ziehen (eine einzelne Insel wie die Isle of Man), wo keine Seite sich ausbauen könnte, und eine erzeugte Welt setzt beide auf ihr größtes Land. Ein: jeder Sektor.", "Disattivo, una base non si può trascinare su un settore isolato dal mare (un'isola sola come l'isola di Man), da cui nessuno potrebbe espandersi, e una terra generata mette entrambe le basi sulla terra più grande. Attivo, qualsiasi settore.", "Desactivado, una base no se puede soltar en un sector aislado por el mar (una isla sola como la isla de Man), desde donde nadie podría crecer, y una tierra generada pone ambas bases en su tierra más grande. Activado, cualquier sector." } },
        { CoFourthSide, { "Fourth side: turned %s", "Quatrième camp : tourné de %s", "Vierte Seite: gedreht um %s", "Quarto schieramento: ruotato di %s", "Cuarto bando: girado %s" } },
        { SkBaseEach, { "%s, a base each", "%s, une base chacun", "%s, je eine Basis", "%s, una base ciascuno", "%s, una base cada uno" } },
        { SkEachAgainst, { "each against each", "chacun contre tous", "jeder gegen jeden", "tutti contro tutti", "todos contra todos" } },
        { TxOriginal, { "The original's text colours", "Les couleurs du texte d'origine", "Die Textfarben des Originals", "I colori del testo originali", "Los colores del texto originales" } },
        { TxMenuHeading, { "Headings: %s", "Titres : %s", "Überschriften: %s", "Titoli: %s", "Títulos: %s" } },
        { TxMenuItems, { "Buttons: %s", "Boutons : %s", "Schaltflächen: %s", "Pulsanti: %s", "Botones: %s" } },
        { TxMenuStatic, { "Other text: %s", "Autre texte : %s", "Anderer Text: %s", "Altro testo: %s", "Otro texto: %s" } },
        { TxGlowFirst, { "Glow from: %s", "Lueur de : %s", "Leuchten von: %s", "Bagliore da: %s", "Brillo desde: %s" } },
        { TxGlowLast, { "Glow to: %s", "Lueur à : %s", "Leuchten bis: %s", "Bagliore a: %s", "Brillo hasta: %s" } },
        { TxMessageText, { "War map messages: %s", "Messages de la carte de guerre : %s", "Meldungen der Kriegskarte: %s", "Messaggi della mappa di guerra: %s", "Mensajes del mapa de guerra: %s" } },
        { TxInfoPage, { "Info pages: %s", "Pages d'info : %s", "Infoseiten: %s", "Pagine informative: %s", "Páginas de información: %s" } },
        { TxBoxDetail, { "Message box text: %s", "Texte des boîtes de message : %s", "Text der Meldungsfenster: %s", "Testo dei riquadri: %s", "Texto de los cuadros: %s" } },
        { TxBoxCommand, { "Message box buttons: %s", "Boutons des boîtes de message : %s", "Schaltflächen der Meldungsfenster: %s", "Pulsanti dei riquadri: %s", "Botones de los cuadros: %s" } },
        { TxBrSector, { "Sector name: %s", "Nom du secteur : %s", "Sektorname: %s", "Nome del settore: %s", "Nombre del sector: %s" } },
        { TxBrHeading, { "Headings: %s", "Titres : %s", "Überschriften: %s", "Titoli: %s", "Títulos: %s" } },
        { TxBrDetail, { "Details: %s", "Détails : %s", "Einzelheiten: %s", "Dettagli: %s", "Detalles: %s" } },
        { TxReCurrent, { "Current: %s", "En cours : %s", "Laufend: %s", "In corso: %s", "En curso: %s" } },
        { TxReNormal, { "Others: %s", "Autres : %s", "Andere: %s", "Altri: %s", "Otros: %s" } },
        { TxReNew, { "New: %s", "Nouveau : %s", "Neu: %s", "Nuovo: %s", "Nuevo: %s" } },
        { TxReHeading, { "Headings: %s", "Titres : %s", "Überschriften: %s", "Titoli: %s", "Títulos: %s" } },
        { TxReProposal, { "Proposal: %s", "Proposition : %s", "Vorschlag: %s", "Proposta: %s", "Propuesta: %s" } },
        { TxReDetail, { "Details: %s", "Détails : %s", "Einzelheiten: %s", "Dettagli: %s", "Detalles: %s" } },
        { TxReSpec, { "Specification: %s", "Caractéristiques : %s", "Technische Daten: %s", "Specifiche: %s", "Especificaciones: %s" } },
        { TxReEnh, { "Enhancement: %s", "Amélioration : %s", "Verbesserung: %s", "Miglioramento: %s", "Mejora: %s" } },
        { RlHeading, { "Made earths' look", "Aspect des terres créées", "Aussehen erschaffener Erden", "Aspetto delle terre create", "Aspecto de las tierras creadas" } },
        { RlAbout, { "How a made earth's war map is painted from its hills (Layered war map 2). Seen the next time its picture is painted.", "Comment la carte de guerre d'une terre créée est peinte d'après son relief (Carte de guerre en couches 2). Visible la prochaine fois que l'image est peinte.", "Wie die Kriegskarte einer erschaffenen Erde aus ihrem Relief gemalt wird (Kriegskarte in Schichten 2). Sichtbar, wenn das Bild das nächste Mal gemalt wird.", "Come la mappa di guerra di una terra creata è dipinta dal suo rilievo (Mappa di guerra a strati 2). Visibile la prossima volta che l'immagine è dipinta.", "Cómo se pinta el mapa de guerra de una tierra creada a partir de su relieve (Mapa de guerra en capas 2). Visible la próxima vez que se pinte la imagen." } },
        { RlLight, { "Light and shade: %s%", "Lumière et ombre : %s %", "Licht und Schatten: %s %", "Luce e ombra: %s%", "Luz y sombra: %s %" } },
        { RlHeight, { "Height colours: %s%", "Couleurs d'altitude : %s %", "Höhenfarben: %s %", "Colori dell'altitudine: %s%", "Colores de altura: %s %" } },
        { RlDither, { "Dither: %s%", "Tramage : %s %", "Rasterung: %s %", "Retinatura: %s%", "Tramado: %s %" } },
        { RlShallows, { "Shallows: %s", "Hauts-fonds : %s", "Untiefen: %s", "Bassifondi: %s", "Bajíos: %s" } },
        { RlOriginal, { "As made", "Comme à l'origine", "Wie gemacht", "Come fatto", "Como se hizo" } },
        { EeLandsScenery, { "made, with scenery (experimental)", "faites, avec décor (essai)", "erzeugt, mit Landschaft (Test)", "create, con scenario (prova)", "creados, con escenario (prueba)" } },
        { EeLandsTowns, { "made, towns moved (experimental)", "faites, villes déplacées (essai)", "erzeugt, Orte versetzt (Test)", "create, città spostate (prova)", "creados, pueblos movidos (prueba)" } },
        { EeLandsVillages, { "made, new villages (experimental)", "faites, nouveaux villages (essai)", "erzeugt, neue Dörfer (Test)", "create, nuovi villaggi (prova)", "creados, pueblos nuevos (prueba)" } },
        { SvOpen, { "Game state", "État de la partie", "Spielstand", "Stato della partita", "Estado de la partida" } },
        { SvHeading, { "Game state", "État de la partie", "Spielstand", "Stato della partita", "Estado de la partida" } },
        { SvEconomyTip, { "The economy as the war map works it out now: demand / spread demand, supply / spread supply, the ratio (1 or more: short of it past 1).", "L'économie telle que la carte de guerre la calcule : demande / demande étendue, offre / offre étendue, le rapport (1 ou plus : manque au-delà de 1).", "Die Wirtschaft, wie die Kriegskarte sie jetzt berechnet: Bedarf / verteilter Bedarf, Angebot / verteiltes Angebot, das Verhältnis (1 oder mehr: über 1 knapp).", "L'economia come la mappa di guerra la calcola ora: domanda / domanda distribuita, offerta / offerta distribuita, il rapporto (1 o più: carenza oltre 1).", "La economía tal como la calcula ahora el mapa de guerra: demanda / demanda repartida, oferta / oferta repartida, la proporción (1 o más: escasez por encima de 1)." } },
        { SvEfficiency, { "Efficiency", "Efficacité", "Effizienz", "Efficienza", "Eficiencia" } },
        { SvEfficiencyTip, { "The strain on the sector's economy, 1 - 1 / (r0 r1 r2) over its holder's three ratios.", "La tension sur l'économie du secteur, 1 - 1 / (r0 r1 r2) sur les trois rapports de son détenteur.", "Die Belastung der Wirtschaft des Sektors, 1 - 1 / (r0 r1 r2) über die drei Verhältnisse seines Halters.", "Lo sforzo sull'economia del settore, 1 - 1 / (r0 r1 r2) sui tre rapporti di chi lo tiene.", "La tensión sobre la economía del sector, 1 - 1 / (r0 r1 r2) sobre las tres proporciones de quien lo tiene." } },
        { SvReadOnly, { "Shown only: worked out from the rest.", "Affiché seulement : calculé à partir du reste.", "Nur gezeigt: aus dem Rest berechnet.", "Solo mostrato: ricavato dal resto.", "Solo se muestra: se calcula a partir del resto." } },
        { SvNotNumber, { "Text: set it in the save editor's own pages.", "Texte : à changer dans les pages de l'éditeur de sauvegarde.", "Text: in den Seiten des Spielstand-Editors zu ändern.", "Testo: si cambia nelle pagine dell'editor dei salvataggi.", "Texto: se cambia en las páginas del editor de partidas." } },
        { ScDone, { "The chain is done: %s won.", "La chaîne est finie : %s gagnées.", "Die Kette ist durch: %s gewonnen.", "La catena è finita: %s vinte.", "La cadena ha terminado: %s ganadas." } },
        { SbLoaded, { "Loaded: %s", "Chargée : %s", "Geladen: %s", "Caricato: %s", "Cargada: %s" } },
        { HudLayoutTip, { "Where the maps' panels sit: mirrored puts the war map's panel and calendar and the battle's minimap on the other side, flipped puts them at the other edge (top for bottom). The pictures and the text are drawn as they are.", "Où sont les panneaux des cartes : en miroir, le panneau et le calendrier de la carte de guerre et la minicarte de la bataille passent de l'autre côté ; retournée, au bord opposé (en haut au lieu d'en bas). Les images et le texte restent tels quels.", "Wo die Kartenanzeigen sitzen: gespiegelt kommen Leiste und Kalender der Kriegskarte und die Minikarte der Schlacht auf die andere Seite, umgedreht an den anderen Rand (oben statt unten). Bilder und Text bleiben, wie sie sind.", "Dove stanno i pannelli delle mappe: specchiata porta il pannello e il calendario della mappa di guerra e la minimappa della battaglia dall'altro lato, capovolta al bordo opposto (in alto invece che in basso). Immagini e testo restano come sono.", "Dónde están los paneles de los mapas: reflejada pone el panel y el calendario del mapa de guerra y el minimapa de la batalla al otro lado, volteada en el borde opuesto (arriba en vez de abajo). Las imágenes y el texto quedan como están." } },
        { DrMirrored, { "Mirrored, left onto right (Shift: top onto bottom): %s sectors now.", "Miroir, gauche sur droite (Maj : haut sur bas) : %s secteurs.", "Gespiegelt, links nach rechts (Umschalt: oben nach unten): jetzt %s Sektoren.", "Specchiato, sinistra su destra (Maiusc: alto su basso): ora %s settori.", "Reflejado, izquierda sobre derecha (Mayús: arriba sobre abajo): ahora %s sectores." } },
        { DrSmoothHelp, { "Smooth: drag over borders to smooth them.", "Lisser : glissez sur les frontières pour les adoucir.", "Glätten: über Grenzen ziehen, um sie zu glätten.", "Smussa: trascina sui confini per smussarli.", "Suavizar: arrastre sobre las fronteras para suavizarlas." } },
        { DrRoughenHelp, { "Roughen: drag over borders to make them ragged, as a made earth's are.", "Rendre rugueux : glissez sur les frontières pour les rendre irrégulières.", "Aufrauen: über Grenzen ziehen, um sie zu zerfransen wie die einer erzeugten Erde.", "Irruvidisci: trascina sui confini per renderli frastagliati.", "Rugoso: arrastre sobre las fronteras para hacerlas irregulares." } },
        { DrCoastHelp, { "Coast: paint sea with a ragged edge, to cut the coast in.", "Côte : peignez la mer avec un bord irrégulier, pour creuser la côte.", "Küste: Meer mit zerfranstem Rand malen, um die Küste einzuschneiden.", "Costa: dipingi il mare con un bordo frastagliato.", "Costa: pinte el mar con un borde irregular." } },
        { DrMakeFirst, { "Make this earth first (Enter): a battle map is the made earth's.", "Faites d'abord cette Terre (Entrée) : la carte de bataille est celle de la Terre faite.", "Erst diese Erde machen (Eingabe): die Schlachtkarte gehört zur gemachten Erde.", "Prima crea questa Terra (Invio): la mappa di battaglia è della Terra creata.", "Primero cree esta Tierra (Intro): el mapa de batalla es de la Tierra creada." } },
        { DrBattleFor, { "Starting the earth for sector %s's battle map ...", "Lancement de la Terre pour la carte de bataille du secteur %s ...", "Die Erde startet für die Schlachtkarte von Sektor %s ...", "Avvio della Terra per la mappa di battaglia del settore %s ...", "Iniciando la Tierra para el mapa de batalla del sector %s ..." } },
        { KyBuildList, { "The selected builder's Build List", "Liste de construction du bâtisseur choisi", "Bauliste des gewählten Erbauers", "Lista di costruzione del costruttore scelto", "Lista de construcción del constructor elegido" } },
        { KyBigMap, { "Large map (the minimap made big)", "Grande carte (la mini-carte agrandie)", "Große Karte (die Minikarte vergrößert)", "Mappa grande (la minimappa ingrandita)", "Mapa grande (el minimapa ampliado)" } },
        { KyEdPlaceMenu, { "Place menu (as U)", "Menu de placement (comme U)", "Platzierungsmenü (wie U)", "Menu di posizionamento (come U)", "Menú de colocación (como U)" } },
        { PdSector, { "Pods land: %s", "Atterrissage des capsules : %s", "Kapseln landen: %s", "Le capsule atterrano: %s", "Las cápsulas aterrizan: %s" } },
        { PdLoad, { "Pods carry: %s", "Contenu des capsules : %s", "Kapseln tragen: %s", "Le capsule portano: %s", "Las cápsulas llevan: %s" } },
        { PdSectorTip, { "Where the Martians' pods land: drawn from the eight sectors near their home, as the original, or always in one of them (any sector: [Tweak] \"Pod sector\").", "Où atterrissent les capsules martiennes : tirées parmi les huit secteurs près de leur base, comme l'original, ou toujours dans l'un d'eux (tout secteur : [Tweak] \"Pod sector\").", "Wo die Kapseln der Marsianer landen: zufällig in einem der acht Sektoren nahe ihrer Basis wie im Original, oder immer in einem davon (jeder Sektor: [Tweak] \"Pod sector\").", "Dove atterrano le capsule marziane: estratte tra gli otto settori vicini alla loro base, come l'originale, o sempre in uno di essi (qualsiasi settore: [Tweak] \"Pod sector\").", "Dónde aterrizan las cápsulas marcianas: sorteadas entre los ocho sectores cerca de su base, como el original, o siempre en uno de ellos (cualquier sector: [Tweak] \"Pod sector\")." } },
        { PdLoadTip, { "What each pod carries: drawn from the original's four loads, or always one of them (any units: [Tweak] \"Pod units\").", "Ce que porte chaque capsule : tiré parmi les quatre de l'original, ou toujours l'un d'eux (toutes unités : [Tweak] \"Pod units\").", "Was jede Kapsel trägt: zufällig eine der vier Ladungen des Originals, oder immer dieselbe (beliebige Einheiten: [Tweak] \"Pod units\").", "Cosa porta ogni capsula: estratto tra i quattro carichi dell'originale, o sempre uno di essi (qualsiasi unità: [Tweak] \"Pod units\").", "Lo que lleva cada cápsula: sorteado entre las cuatro cargas del original, o siempre una de ellas (cualquier unidad: [Tweak] \"Pod units\")." } },
        { PdPick, { "Click the sector for the pod to land in (right click: drawn)", "Cliquez sur le secteur où la capsule atterrira (clic droit : au hasard)", "Klicke den Sektor, in dem die Kapsel landen soll (Rechtsklick: zufällig)", "Fai clic sul settore dove atterrerà la capsula (clic destro: a caso)", "Haz clic en el sector donde aterrizará la cápsula (clic derecho: al azar)" } },
        { PdRequests, { "Pod requests: %s", "Demandes de capsules : %s", "Kapselanforderungen: %s", "Richieste di capsule: %s", "Peticiones de cápsulas: %s" } },
        { PdRequestsTip, { "Whether a pod can be asked for in play: in a Martian vehicle factory's Build List, then a sector picked on the war map for it to land in.", "Si une capsule peut être demandée en jeu : dans la liste de construction d'une usine martienne, puis un secteur choisi sur la carte.", "Ob eine Kapsel im Spiel angefordert werden kann: in der Bauliste einer marsianischen Fabrik, dann ein Sektor auf der Kriegskarte gewählt.", "Se una capsula può essere richiesta in gioco: nella lista di costruzione di una fabbrica marziana, poi un settore scelto sulla mappa.", "Si se puede pedir una cápsula en juego: en la lista de construcción de una fábrica marciana, y luego un sector elegido en el mapa." } },
        { PdReqOff, { "none, as the original", "aucune, comme l'original", "keine, wie im Original", "nessuna, come l'originale", "ninguna, como el original" } },
        { PdReqBuild, { "in the Build Lists", "dans les listes de construction", "in den Baulisten", "nelle liste di costruzione", "en las listas de construcción" } },
        { PdReqResearch, { "researched, then in the Build Lists", "recherchées, puis dans les listes", "erforscht, dann in den Baulisten", "ricercate, poi nelle liste", "investigadas, luego en las listas" } },
        { PdResName, { "Pods from Mars", "Capsules de Mars", "Kapseln vom Mars", "Capsule da Marte", "Cápsulas de Marte" } },
        { PdResearching, { "Researching pods from Mars", "Recherche : capsules de Mars", "Erforsche Kapseln vom Mars", "Ricerca: capsule da Marte", "Investigando cápsulas de Marte" } },
        { PdResearched, { "Pods can now be ordered from the tripod factories.", "Les capsules peuvent être commandées aux usines de tripodes.", "Kapseln können jetzt in den Dreibeinfabriken bestellt werden.", "Le capsule possono essere ordinate alle fabbriche di tripodi.", "Las cápsulas pueden pedirse a las fábricas de trípodes." } },
        { PdItemName, { "Pod", "Capsule", "Kapsel", "Capsula", "Cápsula" } },
        { PdPageName, { "Landing Pods", "Capsules d'atterrissage", "Landekapseln", "Capsule di atterraggio", "Cápsulas de aterrizaje" } },
        { PdPageText, { "Machines sent from Mars in a pod, to land wherever on Earth we choose.", "Des machines envoyées de Mars dans une capsule, pour atterrir où nous voulons sur Terre.", "Maschinen, in einer Kapsel vom Mars geschickt, landen auf der Erde, wo wir wollen.", "Macchine inviate da Marte in una capsula, per atterrare dove vogliamo sulla Terra.", "Máquinas enviadas desde Marte en una cápsula, para aterrizar donde queramos en la Tierra." } },
        { SuAttackers, { "Attacking units: %s", "Unités attaquantes : %s", "Angreifende Einheiten: %s", "Unità attaccanti: %s", "Unidades atacantes: %s" } },
        { SuDefenders, { "Defending units: %s", "Unités en défense : %s", "Verteidigende Einheiten: %s", "Unità in difesa: %s", "Unidades defensoras: %s" } },
        { SuAllDrawn, { "all from the seed", "toutes selon la graine", "alle aus dem Seed", "tutte dal seme", "todas de la semilla" } },
        { SuChosen, { "%s types chosen", "%s types choisis", "%s Typen gewählt", "%s tipi scelti", "%s tipos elegidos" } },
        { SuNumber, { "Number: %s", "Nombre : %s", "Anzahl: %s", "Numero: %s", "Número: %s" } },
        { SuDrawn, { "from the seed", "selon la graine", "aus dem Seed", "dal seme", "de la semilla" } },
        { SuNever, { "never", "jamais", "nie", "mai", "nunca" } },
        { SuReset, { "All from the seed again", "Tout selon la graine", "Alles wieder aus dem Seed", "Tutto di nuovo dal seme", "Todo de la semilla otra vez" } },
        { SuShow, { "Show the %s", "Voir les %s", "Die %s zeigen", "Mostra i %s", "Ver los %s" } },
        { SuBuilders, { "Builders drawn: %s", "Bâtisseurs tirés : %s", "Gezogene Bauer: %s", "Costruttori estratti: %s", "Constructores sorteados: %s" } },
        { SuAbout, { "Ticked: the type can be in the force. Unticked: it never is. Its number left to the seed, it's drawn as before; set, exactly that many counters of it come first and the rest is drawn. Weapons upgrade each type to the side's generation.", "Coché : le type peut être dans la force. Décoché : jamais. Son nombre laissé à la graine, il est tiré comme avant ; fixé, exactement ce nombre de pions vient d'abord et le reste est tiré. Les armes font passer chaque type à la génération du camp.", "Angehakt: der Typ kann in der Streitmacht sein. Nicht angehakt: nie. Bleibt die Anzahl beim Seed, wird er wie bisher gezogen; ist sie gesetzt, kommen genau so viele Spielsteine zuerst und der Rest wird gezogen. Die Waffen heben jeden Typ auf die Generation der Seite.", "Spuntato: il tipo può essere nella forza. Non spuntato: mai. Con il numero lasciato al seme è estratto come prima; fissato, esattamente quei segnalini vengono per primi e il resto è estratto. Le armi portano ogni tipo alla generazione della parte.", "Marcado: el tipo puede estar en la fuerza. Sin marcar: nunca. Con su número dejado a la semilla se sortea como antes; fijado, exactamente esas fichas vienen primero y el resto se sortea. Las armas llevan cada tipo a la generación del bando." } },
        { SuCheckTip, { "Whether this type can be in the force at all.", "Si ce type peut être dans la force.", "Ob dieser Typ überhaupt in der Streitmacht sein kann.", "Se questo tipo può essere nella forza.", "Si este tipo puede estar en la fuerza." } },
        { SuNumberTip, { "How many counters of this type: from the seed (drawn against the forces' budget, as before) or exactly this many, made first.", "Combien de pions de ce type : selon la graine (tirés sur le budget, comme avant) ou exactement ce nombre, faits d'abord.", "Wie viele Spielsteine dieses Typs: aus dem Seed (gegen das Budget gezogen, wie bisher) oder genau so viele, zuerst gemacht.", "Quanti segnalini di questo tipo: dal seme (estratti sul budget, come prima) o esattamente questi, fatti per primi.", "Cuántas fichas de este tipo: de la semilla (sorteadas contra el presupuesto, como antes) o exactamente estas, hechas primero." } },
        { SuBuildersTip, { "Builders (Sappers Lorry, Construction Vehicle, Handling Machine, Digging Mechanism) are little use in a fight: each one drawn is kept this share of the time. 100% as the first skirmishes; a builder chosen by number always comes.", "Les bâtisseurs (camion de sapeurs, véhicule de construction, machine de manutention, mécanisme de forage) servent peu au combat : chacun tiré est gardé cette part du temps. 100 % comme les premières escarmouches ; un bâtisseur choisi par nombre vient toujours.", "Bauer (Pionierlastwagen, Baufahrzeug, Handhabungsmaschine, Grabmechanismus) nützen im Kampf wenig: jeder gezogene bleibt nur zu diesem Anteil. 100 % wie die ersten Gefechte; ein nach Anzahl gewählter Bauer kommt immer.", "I costruttori (camion genieri, veicolo da costruzione, macchina di movimentazione, meccanismo di scavo) servono poco in battaglia: ognuno estratto è tenuto questa parte delle volte. 100% come le prime schermaglie; un costruttore scelto per numero viene sempre.", "Los constructores (camión de zapadores, vehículo de construcción, máquina de manipulación, mecanismo excavador) sirven poco en combate: cada uno sorteado se queda esta parte de las veces. 100 % como las primeras escaramuzas; un constructor elegido por número siempre viene." } },
        { WmMoved, { "%s counter(s) moved to %s. Ctrl+Z puts them back.", "%s pion(s) déplacé(s) vers %s. Ctrl+Z annule.", "%s Marke(n) nach %s verschoben. Strg+Z macht es rückgängig.", "%s segnalino/i spostato/i in %s. Ctrl+Z annulla.", "%s ficha(s) movida(s) a %s. Ctrl+Z lo deshace." } },
        { WmMoveNo, { "They can't go there: no room for them, or boats inland.", "Ils ne peuvent pas aller là : pas de place, ou des bateaux à l'intérieur des terres.", "Dort können sie nicht hin: kein Platz, oder Schiffe im Binnenland.", "Non possono andare lì: niente spazio, o navi nell'entroterra.", "No pueden ir allí: no hay sitio, o barcos tierra adentro." } },
        { WmMovedKept, { "%s counter(s) moved to %s (this game has no save of its own: it can't be undone).", "%s pion(s) déplacé(s) vers %s (cette partie n'a pas de sauvegarde à elle : impossible d'annuler).", "%s Marke(n) nach %s verschoben (dieses Spiel hat keinen eigenen Spielstand: nicht rückgängig zu machen).", "%s segnalino/i spostato/i in %s (questa partita non ha un salvataggio suo: non si può annullare).", "%s ficha(s) movida(s) a %s (esta partida no tiene partida guardada propia: no se puede deshacer)." } },
        { BeEdPaused, { "Editor: paused (Space runs it on). Orders given now are carried out when it runs.", "Éditeur : en pause (Espace pour reprendre). Les ordres donnés maintenant s'exécutent à la reprise.", "Editor: angehalten (Leertaste läuft weiter). Jetzt gegebene Befehle werden ausgeführt, wenn es weiterläuft.", "Editor: in pausa (Spazio per riprendere). Gli ordini dati ora si eseguono alla ripresa.", "Editor: en pausa (Espacio para seguir). Las órdenes dadas ahora se cumplen al seguir." } },
        { BeEdWaiting, { "%s waiting.", "%s en attente.", "%s wartend.", "%s in attesa.", "%s en espera." } },
        { KyEdPause, { "Pause the battle (orders wait)", "Mettre la bataille en pause (les ordres attendent)", "Schlacht anhalten (Befehle warten)", "Mettere in pausa la battaglia (gli ordini attendono)", "Pausar la batalla (las órdenes esperan)" } },
        { WmHolding, { "%s in hand: click a sector to place it on a free site (Shift keeps it in hand; right button or Escape lets it go).", "%s en main : cliquez sur un secteur pour le placer sur un emplacement libre (Maj le garde en main ; bouton droit ou Échap le lâche).", "%s in der Hand: Klicken Sie auf einen Sektor, um es auf einem freien Platz zu setzen (Umschalt behält es; rechte Taste oder Esc lässt es los).", "%s in mano: clicca su un settore per piazzarlo su un posto libero (Maiusc lo tiene in mano; tasto destro o Esc lo lascia).", "%s en la mano: pulse en un sector para ponerlo en un sitio libre (Mayús lo mantiene; botón derecho o Esc lo suelta)." } },
        { WmPlaced, { "%s placed in %s. Ctrl+Z takes it out.", "%s placé(e) dans %s. Ctrl+Z le retire.", "%s in %s gesetzt. Strg+Z nimmt es heraus.", "%s piazzato in %s. Ctrl+Z lo toglie.", "%s colocado en %s. Ctrl+Z lo quita." } },
        { PlUndone, { "The last order taken back (%s more can be). Ctrl+Y makes it again.", "Le dernier ordre annulé (encore %s possibles). Ctrl+Y le refait.", "Der letzte Befehl zurückgenommen (noch %s möglich). Strg+Y gibt ihn wieder.", "L'ultimo ordine annullato (altri %s possibili). Ctrl+Y lo ridà.", "La última orden deshecha (quedan %s). Ctrl+Y la rehace." } },
        { PlRedone, { "The order made again.", "L'ordre refait.", "Der Befehl wieder gegeben.", "L'ordine ridato.", "La orden rehecha." } },
        { PlNoUndo, { "Nothing to take back or make again.", "Rien à annuler ni à refaire.", "Nichts zurückzunehmen oder wiederzugeben.", "Niente da annullare o rifare.", "Nada que deshacer ni rehacer." } },
        { PlSetOff, { "Too late to take it back: they've set off.", "Trop tard pour l'annuler : ils sont partis.", "Zu spät zum Zurücknehmen: sie sind aufgebrochen.", "Troppo tardi per annullarlo: sono partiti.", "Demasiado tarde para deshacerla: ya han partido." } },
        { EdHomeHere, { "Make it the %s' home", "En faire le foyer des %s", "Zur Heimat der %s machen", "Farne la patria dei %s", "Hacerlo el hogar de los %s" } },
        { EdHomeIs, { "The %s' home", "Le foyer des %s", "Die Heimat der %s", "La patria dei %s", "El hogar de los %s" } },
        { EdHomeMoved, { "The %s' home moved to %s, their base with it. Ctrl+Z puts it back.", "Le foyer des %s déplacé à %s, avec leur base. Ctrl+Z le remet.", "Die Heimat der %s nach %s verlegt, ihre Basis mit. Strg+Z setzt sie zurück.", "La patria dei %s spostata a %s, con la loro base. Ctrl+Z la rimette.", "El hogar de los %s movido a %s, con su base. Ctrl+Z lo devuelve." } },
        { EdEverythingElse, { "Everything else (scenery)", "Tout le reste (décor)", "Alles andere (Kulisse)", "Tutto il resto (scenario)", "Todo lo demás (escenario)" } },
        { EdSceneryHere, { "Scenery on this map", "Décor de cette carte", "Kulisse dieser Karte", "Scenario di questa mappa", "Escenario de este mapa" } },
        { EdSceneryAll, { "Every scenery type", "Tous les décors", "Jede Kulisse", "Ogni scenario", "Todo el escenario" } },
        { KyEdNodes, { "Path nodes (the route finder's)", "Nœuds de chemin (du calcul d'itinéraire)", "Wegknoten (der Routensuche)", "Nodi di percorso (del calcolo dei percorsi)", "Nodos de ruta (del buscador de rutas)" } },
        { AtHeading, { "AI tables: the computer's war map tweaks (%s)", "Tables de l'IA : réglages de l'ordinateur sur la carte de guerre (%s)", "KI-Tabellen: die Kriegskarten-Werte des Computers (%s)", "Tabelle dell'IA: le regolazioni del computer sulla mappa di guerra (%s)", "Tablas de la IA: los ajustes del ordenador en el mapa de guerra (%s)" } },
        { AtStrength, { "AI tables: %s", "Tables de l'IA : %s", "KI-Tabellen: %s", "Tabelle dell'IA: %s", "Tablas de la IA: %s" } },
        { AtStrengthOf, { "Strength the computer counts", "Force comptée par l'ordinateur", "Stärke, die der Computer zählt", "Forza contata dal computer", "Fuerza que cuenta el ordenador" } },
        { AtPick, { "AI tables: whose strength?", "Tables de l'IA : la force de quel type ?", "KI-Tabellen: wessen Stärke?", "Tabelle dell'IA: la forza di quale tipo?", "Tablas de la IA: ¿la fuerza de qué tipo?" } },
        { AtHelp, { "The computer player's war map tables: they count when the war map runs again. Changes stay while this game is edited; Save as a mod keeps them.", "Les tables de l'ordinateur sur la carte de guerre : elles comptent quand la carte reprend. Les changements restent tant que cette partie est éditée ; Enregistrer comme mod les garde.", "Die Kriegskarten-Tabellen des Computers: sie zählen, wenn die Kriegskarte weiterläuft. Änderungen bleiben, solange dieses Spiel bearbeitet wird; Als Mod speichern behält sie.", "Le tabelle del computer sulla mappa di guerra: contano quando la mappa riprende. Le modifiche restano finché questa partita è in modifica; Salva come mod le conserva.", "Las tablas del ordenador en el mapa de guerra: cuentan cuando el mapa sigue. Los cambios quedan mientras se edita esta partida; Guardar como mod los conserva." } },
        { AtNextPage, { "The other tweaks", "Les autres réglages", "Die anderen Werte", "Le altre regolazioni", "Los otros ajustes" } },
        { AtTypes, { "A type's strength", "La force d'un type", "Die Stärke eines Typs", "La forza di un tipo", "La fuerza de un tipo" } },
        { AtPutBack, { "Put all back as the game's", "Tout remettre comme le jeu", "Alles wie im Spiel zurücksetzen", "Rimetti tutto come nel gioco", "Volver todo a lo del juego" } },
        { KyEdAiTables, { "AI tables (over the battle)", "Tables de l'IA (sur la bataille)", "KI-Tabellen (über der Schlacht)", "Tabelle dell'IA (sopra la battaglia)", "Tablas de la IA (sobre la batalla)" } },
        { TxHeading, { "Texts: %s", "Textes : %s", "Texte: %s", "Testi: %s", "Textos: %s" } },
        { TxGameIs, { "The game's: %s", "Celui du jeu : %s", "Im Spiel: %s", "Quello del gioco: %s", "El del juego: %s" } },
        { TxPick, { "Texts: which one?", "Textes : lequel ?", "Texte: welcher?", "Testi: quale?", "Textos: ¿cuál?" } },
        { TxHelp, { "Type the new text: it shows at once and stays while this game is edited (\\n starts a new line). Save as a mod keeps it.", "Tapez le nouveau texte : il s'affiche aussitôt et reste tant que cette partie est éditée (\\n commence une ligne). Enregistrer comme mod le garde.", "Den neuen Text tippen: er gilt sofort und bleibt, solange dieses Spiel bearbeitet wird (\\n beginnt eine Zeile). Als Mod speichern behält ihn.", "Scrivi il nuovo testo: vale subito e resta finché questa partita è in modifica (\\n inizia una riga). Salva come mod lo conserva.", "Escribe el texto nuevo: vale al momento y queda mientras se edita esta partida (\\n empieza una línea). Guardar como mod lo conserva." } },
        { TxName, { "Its name", "Son nom", "Sein Name", "Il suo nome", "Su nombre" } },
        { TxResearchName, { "Its name in research", "Son nom en recherche", "Sein Name in der Forschung", "Il suo nome nella ricerca", "Su nombre en investigación" } },
        { TxResearching, { "While researched", "En recherche", "Während der Forschung", "Durante la ricerca", "Mientras se investiga" } },
        { TxResearched, { "Once researched", "Une fois trouvé", "Nach der Forschung", "Dopo la ricerca", "Una vez investigado" } },
        { TxAll, { "Every text", "Tous les textes", "Alle Texte", "Tutti i testi", "Todos los textos" } },
        { KyEdTexts, { "Texts (over the battle)", "Textes (sur la bataille)", "Texte (über der Schlacht)", "Testi (sopra la battaglia)", "Textos (sobre la batalla)" } },
        { AeHeading, { "AI editor: AI.ojd", "Éditeur d'IA : AI.ojd", "KI-Editor: AI.ojd", "Editor dell'IA: AI.ojd", "Editor de IA: AI.ojd" } },
        { AeSummary, { "AI.ojd tells the computer player what each unit type is to it and how strong, and where its buildings go on each sector's battle map: %s.", "AI.ojd dit à l'ordinateur ce qu'est pour lui chaque type d'unité et sa force, et où vont ses bâtiments sur la carte de bataille de chaque secteur : %s.", "AI.ojd sagt dem Computer, was jeder Einheitentyp für ihn ist und wie stark, und wo seine Gebäude auf jeder Sektor-Schlachtkarte stehen: %s.", "AI.ojd dice al computer cos'è per lui ogni tipo di unità e quanto è forte, e dove vanno i suoi edifici sulla mappa di battaglia di ogni settore: %s.", "AI.ojd dice al ordenador qué es para él cada tipo de unidad y su fuerza, y dónde van sus edificios en el mapa de batalla de cada sector: %s." } },
        { AeCounts, { "%s types, %s build sites", "%s types, %s emplacements", "%s Typen, %s Bauplätze", "%s tipi, %s siti di costruzione", "%s tipos, %s sitios de construcción" } },
        { AeHow, { "How AI.ojd is read", "Comment AI.ojd est lu", "Wie AI.ojd gelesen wird", "Come si legge AI.ojd", "Cómo se lee AI.ojd" } },
        { AeHow1, { "The file is a list of records. Each starts FF, then a line number (two bytes; the game skips it), then an opcode (two bytes) and its numbers, two bytes each, the low byte first. Opcodes 0 to 2 describe a unit type, 3 to 6 its build sites.", "Le fichier est une liste d'enregistrements. Chacun commence par FF, puis un numéro de ligne (deux octets, ignoré par le jeu), puis un code (deux octets) et ses nombres, deux octets chacun, l'octet faible d'abord. Les codes 0 à 2 décrivent un type d'unité, 3 à 6 ses emplacements.", "Die Datei ist eine Liste von Einträgen. Jeder beginnt mit FF, dann eine Zeilennummer (zwei Bytes, das Spiel überspringt sie), dann ein Opcode (zwei Bytes) und seine Zahlen, je zwei Bytes, das niedrige zuerst. Opcodes 0 bis 2 beschreiben einen Einheitentyp, 3 bis 6 die Bauplätze.", "Il file è un elenco di record. Ognuno inizia con FF, poi un numero di riga (due byte, il gioco lo salta), poi un codice (due byte) e i suoi numeri, due byte ciascuno, prima il byte basso. I codici da 0 a 2 descrivono un tipo di unità, da 3 a 6 i siti di costruzione.", "El archivo es una lista de registros. Cada uno empieza con FF, luego un número de línea (dos bytes, el juego lo salta), luego un código (dos bytes) y sus números, dos bytes cada uno, primero el byte bajo. Los códigos 0 a 2 describen un tipo de unidad, 3 a 6 sus sitios de construcción." } },
        { AeHow2, { "Opcode 0 starts a type's entry; 1 gives its class, what the computer does with it; 2 its strength, what one counts for when the computer weighs forces: times 1.0 in Human games and 2.0 in Martian ones (the [Tweak] AI strength table multipliers).", "Le code 0 ouvre l'entrée d'un type ; 1 donne sa classe, ce que l'ordinateur en fait ; 2 sa force, ce qu'une unité compte quand l'ordinateur pèse les forces : fois 1,0 en partie humaine et 2,0 en partie martienne (les multiplicateurs [Tweak]).", "Opcode 0 beginnt den Eintrag eines Typs; 1 gibt seine Klasse, was der Computer damit tut; 2 seine Stärke, was eine Einheit zählt, wenn der Computer Kräfte abwägt: mal 1,0 im Menschen- und 2,0 im Marsianer-Spiel (die [Tweak]-Faktoren).", "Il codice 0 apre la voce di un tipo; 1 ne dà la classe, cosa ne fa il computer; 2 la forza, quanto conta un'unità quando il computer pesa le forze: per 1,0 nelle partite umane e 2,0 in quelle marziane (i moltiplicatori [Tweak]).", "El código 0 abre la entrada de un tipo; 1 da su clase, qué hace el ordenador con él; 2 su fuerza, cuánto cuenta una unidad cuando el ordenador pesa las fuerzas: por 1,0 en partidas humanas y 2,0 en marcianas (los multiplicadores [Tweak])." } },
        { AeHow3, { "Opcode 3 picks a side (0 the Humans, 1 the Martians) and 4 a sector (1 to 30); each 5 after them is a build site: a building type and the x, y on that sector's battle map where it goes. 6 is the same with a second point, the far end of a fence's run.", "Le code 3 choisit un camp (0 les Humains, 1 les Martiens) et 4 un secteur (1 à 30) ; chaque 5 qui suit est un emplacement : un type de bâtiment et le x, y où il va sur la carte de bataille du secteur. 6 est pareil avec un second point, l'autre bout d'une clôture.", "Opcode 3 wählt eine Seite (0 die Menschen, 1 die Marsianer) und 4 einen Sektor (1 bis 30); jedes 5 danach ist ein Bauplatz: ein Gebäudetyp und das x, y auf der Schlachtkarte des Sektors. 6 ist dasselbe mit einem zweiten Punkt, dem anderen Ende eines Zauns.", "Il codice 3 sceglie una parte (0 gli Umani, 1 i Marziani) e 4 un settore (da 1 a 30); ogni 5 che segue è un sito: un tipo di edificio e l'x, y dove va sulla mappa di battaglia del settore. 6 è uguale con un secondo punto, l'altro capo di una recinzione.", "El código 3 elige un bando (0 los humanos, 1 los marcianos) y 4 un sector (1 a 30); cada 5 que sigue es un sitio: un tipo de edificio y el x, y donde va en el mapa de batalla del sector. 6 es igual con un segundo punto, el otro extremo de una valla." } },
        { AeHow4, { "Every 5 game hours the computer takes a turn in steps: it gathers its groups and weighs them (how many times the strength, class 1 only); scores its frontline sectors by the enemy's strength and its own defences (class 7); invades where its strength beats the enemy's by the Outnumber Force; builds; then gives each idle factory (class 4) a constructor (class 2) to make if none is free, or else a combat unit.", "Toutes les 5 heures de jeu, l'ordinateur joue un tour par étapes : il rassemble ses groupes et les pèse (nombre fois force, classe 1 seulement) ; note ses secteurs du front selon la force ennemie et ses défenses (classe 7) ; envahit là où sa force dépasse l'ennemi de l'Outnumber Force ; construit ; puis donne à chaque usine libre (classe 4) un constructeur (classe 2) à faire s'il n'y en a pas de libre, sinon une unité de combat.", "Alle 5 Spielstunden macht der Computer einen Zug in Schritten: er sammelt seine Gruppen und wägt sie (Anzahl mal Stärke, nur Klasse 1); bewertet seine Frontsektoren nach feindlicher Stärke und eigener Verteidigung (Klasse 7); greift an, wo seine Stärke die feindliche um die Outnumber Force übertrifft; baut; dann gibt er jeder freien Fabrik (Klasse 4) einen Bauer (Klasse 2) zu bauen, wenn keiner frei ist, sonst eine Kampfeinheit.", "Ogni 5 ore di gioco il computer fa un turno a passi: raduna i gruppi e li pesa (numero per forza, solo classe 1); valuta i settori del fronte secondo la forza nemica e le sue difese (classe 7); invade dove la sua forza supera quella nemica dell'Outnumber Force; costruisce; poi dà a ogni fabbrica libera (classe 4) un costruttore (classe 2) da fare se nessuno è libero, altrimenti un'unità da combattimento.", "Cada 5 horas de juego el ordenador juega un turno por pasos: reúne sus grupos y los pesa (cuántos por la fuerza, solo clase 1); puntúa sus sectores del frente por la fuerza enemiga y sus defensas (clase 7); invade donde su fuerza supera la enemiga por el Outnumber Force; construye; luego da a cada fábrica libre (clase 4) un constructor (clase 2) que hacer si no hay ninguno libre, si no una unidad de combate." } },
        { AeHow5, { "To build, it takes a sector's first free site of the class it wants: the site's type is built at its x, y. A sector with no free site of a kind gets none of it. The player's buildings use the sites too: a new one goes to its type's next free site.", "Pour construire, il prend le premier emplacement libre du secteur de la classe voulue : le type de l'emplacement est bâti à son x, y. Un secteur sans emplacement libre d'un genre n'en reçoit pas. Les bâtiments du joueur s'en servent aussi : un nouveau va au prochain emplacement libre de son type.", "Zum Bauen nimmt er den ersten freien Bauplatz des Sektors der gewünschten Klasse: der Typ des Platzes wird an seinem x, y gebaut. Ein Sektor ohne freien Platz einer Art bekommt keinen. Die Gebäude des Spielers nutzen die Plätze auch: ein neues kommt auf den nächsten freien Platz seines Typs.", "Per costruire prende il primo sito libero del settore della classe voluta: il tipo del sito si costruisce al suo x, y. Un settore senza sito libero di un tipo non ne riceve. Anche gli edifici del giocatore usano i siti: uno nuovo va al prossimo sito libero del suo tipo.", "Para construir toma el primer sitio libre del sector de la clase que quiere: el tipo del sitio se construye en su x, y. Un sector sin sitio libre de una clase no recibe ninguno. Los edificios del jugador también usan los sitios: uno nuevo va al siguiente sitio libre de su tipo." } },
        { AeHow6, { "Kept to the original (the default), every change stays within what WoW.exe's loader takes: types 1-695, classes 1-7, strength 0-16383, sectors 1-30, points 0-32767, two points only for fences, so the file works in the original game too. The engine's own level lifts these for the engine alone.", "Limité à l'original (par défaut), chaque changement reste dans ce que lit le chargeur de WoW.exe : types 1-695, classes 1-7, force 0-16383, secteurs 1-30, points 0-32767, deux points seulement pour les clôtures, pour que le fichier marche aussi dans le jeu original. Le niveau du moteur lève ces limites pour le moteur seul.", "Auf das Original begrenzt (Standard) bleibt jede Änderung in dem, was der Lader von WoW.exe nimmt: Typen 1-695, Klassen 1-7, Stärke 0-16383, Sektoren 1-30, Punkte 0-32767, zwei Punkte nur für Zäune, damit die Datei auch im Originalspiel läuft. Die Stufe der Engine hebt das nur für die Engine auf.", "Limitato all'originale (predefinito), ogni modifica resta in ciò che legge il caricatore di WoW.exe: tipi 1-695, classi 1-7, forza 0-16383, settori 1-30, punti 0-32767, due punti solo per le recinzioni, così il file funziona anche nel gioco originale. Il livello del motore toglie questi limiti per il solo motore.", "Limitado al original (por defecto), cada cambio queda en lo que lee el cargador de WoW.exe: tipos 1-695, clases 1-7, fuerza 0-16383, sectores 1-30, puntos 0-32767, dos puntos solo para vallas, así el archivo funciona también en el juego original. El nivel del motor quita estos límites solo para el motor." } },
        { AeClass1, { "1 combat unit", "1 unité de combat", "1 Kampfeinheit", "1 unità da combattimento", "1 unidad de combate" } },
        { AeClass2, { "2 constructor", "2 constructeur", "2 Bauer", "2 costruttore", "2 constructor" } },
        { AeClass3, { "3 command building", "3 bâtiment de commandement", "3 Kommandogebäude", "3 edificio di comando", "3 edificio de mando" } },
        { AeClass4, { "4 factory", "4 usine", "4 Fabrik", "4 fabbrica", "4 fábrica" } },
        { AeClass5, { "5 other building", "5 autre bâtiment", "5 anderes Gebäude", "5 altro edificio", "5 otro edificio" } },
        { AeClass6, { "6 resource facility", "6 installation de ressources", "6 Rohstoffanlage", "6 impianto di risorse", "6 instalación de recursos" } },
        { AeClass7, { "7 defence", "7 défense", "7 Verteidigung", "7 difesa", "7 defensa" } },
        { AeAbout1, { "Counted in its sector's strength; moved, and sent to invade.", "Comptée dans la force du secteur ; déplacée et envoyée envahir.", "Zählt zur Stärke des Sektors; wird bewegt und zum Angriff geschickt.", "Contata nella forza del settore; mossa e mandata a invadere.", "Cuenta en la fuerza del sector; se mueve y se envía a invadir." } },
        { AeAbout2, { "What a factory makes first, while none of its kind is idle near it.", "Ce qu'une usine fait d'abord, tant qu'aucun de son genre n'est libre près d'elle.", "Was eine Fabrik zuerst baut, solange keiner seiner Art in der Nähe frei ist.", "Ciò che una fabbrica fa per primo, finché nessuno del suo tipo è libero vicino.", "Lo que una fábrica hace primero, mientras ninguno de su clase esté libre cerca." } },
        { AeAbout3, { "The sector's command building: one site a sector.", "Le bâtiment de commandement du secteur : un emplacement par secteur.", "Das Kommandogebäude des Sektors: ein Platz je Sektor.", "L'edificio di comando del settore: un sito per settore.", "El edificio de mando del sector: un sitio por sector." } },
        { AeAbout4, { "Makes units; the computer keeps its idle ones busy.", "Fait des unités ; l'ordinateur occupe celles qui sont libres.", "Baut Einheiten; der Computer hält freie beschäftigt.", "Fa unità; il computer tiene occupate quelle libere.", "Hace unidades; el ordenador mantiene ocupadas las libres." } },
        { AeAbout5, { "Built at its sites; the computer's own choices pass it by.", "Bâti à ses emplacements ; les choix de l'ordinateur l'ignorent.", "Wird an seinen Plätzen gebaut; die Wahl des Computers übergeht es.", "Costruito ai suoi siti; le scelte del computer lo ignorano.", "Se construye en sus sitios; las elecciones del ordenador lo pasan por alto." } },
        { AeAbout6, { "Brings in resources; built as eagerly as Build Resfac Eagerness says.", "Rapporte des ressources ; bâtie selon Build Resfac Eagerness.", "Bringt Rohstoffe; gebaut so eifrig, wie Build Resfac Eagerness sagt.", "Porta risorse; costruito come dice Build Resfac Eagerness.", "Trae recursos; se construye según Build Resfac Eagerness." } },
        { AeAbout7, { "Counted in its sector's defence; one war map counter for all of a kind.", "Comptée dans la défense du secteur ; un seul pion par genre sur la carte de guerre.", "Zählt zur Verteidigung des Sektors; ein Kriegskarten-Zähler für alle einer Art.", "Contata nella difesa del settore; un solo segnalino per tipo sulla mappa di guerra.", "Cuenta en la defensa del sector; una ficha del mapa de guerra para todos los de una clase." } },
        { AeTypes, { "Unit types: class and strength (%s)", "Types d'unités : classe et force (%s)", "Einheitentypen: Klasse und Stärke (%s)", "Tipi di unità: classe e forza (%s)", "Tipos de unidad: clase y fuerza (%s)" } },
        { AeSitesOf, { "Build sites: the %s' (%s)", "Emplacements : ceux des %s (%s)", "Bauplätze: die der %s (%s)", "Siti di costruzione: dei %s (%s)", "Sitios de construcción: de los %s (%s)" } },
        { AeLevelOriginal, { "Level: kept to what the original game loads", "Niveau : limité à ce que lit le jeu original", "Stufe: auf das begrenzt, was das Originalspiel lädt", "Livello: limitato a ciò che carica il gioco originale", "Nivel: limitado a lo que carga el juego original" } },
        { AeLevelEngine, { "Level: the engine's own (past the original)", "Niveau : celui du moteur (au-delà de l'original)", "Stufe: die der Engine (über das Original hinaus)", "Livello: quello del motore (oltre l'originale)", "Nivel: el del motor (más allá del original)" } },
        { AeCheck, { "Check it", "Le vérifier", "Prüfen", "Controllalo", "Comprobarlo" } },
        { AeCheckOk, { "Nothing in it is past the limits kept to.", "Rien n'y dépasse les limites gardées.", "Nichts darin geht über die Grenzen.", "Niente supera i limiti tenuti.", "Nada en él pasa de los límites." } },
        { AeProblems, { "%s things past the limits kept to; the first:", "%s choses au-delà des limites ; la première :", "%s Dinge über den Grenzen; das erste:", "%s cose oltre i limiti; la prima:", "%s cosas más allá de los límites; la primera:" } },
        { AeApply, { "Use it in this game now", "L'utiliser dans cette partie", "In diesem Spiel jetzt verwenden", "Usalo in questa partita ora", "Usarlo en esta partida ya" } },
        { AeApplied, { "Used in this game: the computer's types and sites are this file's now.", "Utilisé dans cette partie : les types et emplacements de l'ordinateur sont ceux de ce fichier.", "In diesem Spiel verwendet: Typen und Plätze des Computers sind jetzt die dieser Datei.", "Usato in questa partita: tipi e siti del computer sono ora quelli di questo file.", "Usado en esta partida: los tipos y sitios del ordenador son ahora los de este archivo." } },
        { AeSaveGame, { "Put it in the game's folder (the original reads it)", "Le mettre dans le dossier du jeu (l'original le lit)", "In den Spielordner legen (das Original liest es)", "Mettilo nella cartella del gioco (l'originale lo legge)", "Ponerlo en la carpeta del juego (el original lo lee)" } },
        { AeSavedGame, { "Written to %s; the game's own is kept as AI.ojd.original.", "Écrit dans %s ; celui du jeu est gardé en AI.ojd.original.", "Geschrieben nach %s; das des Spiels bleibt als AI.ojd.original.", "Scritto in %s; quello del gioco resta come AI.ojd.original.", "Escrito en %s; el del juego se guarda como AI.ojd.original." } },
        { AeUndo, { "Undo the last change", "Annuler le dernier changement", "Letzte Änderung zurücknehmen", "Annulla l'ultima modifica", "Deshacer el último cambio" } },
        { AeReload, { "Start again from the file", "Recommencer depuis le fichier", "Von der Datei neu beginnen", "Ricomincia dal file", "Empezar de nuevo desde el archivo" } },
        { AeClass, { "Class: %s", "Classe : %s", "Klasse: %s", "Classe: %s", "Clase: %s" } },
        { AeStrength, { "Strength (0 to %s):", "Force (0 à %s) :", "Stärke (0 bis %s):", "Forza (da 0 a %s):", "Fuerza (0 a %s):" } },
        { AeStrengthIs, { "One counts for %s in a Human game, %s in a Martian one.", "Une unité compte %s en partie humaine, %s en partie martienne.", "Eine zählt %s im Menschen-, %s im Marsianer-Spiel.", "Una conta %s in una partita umana, %s in una marziana.", "Una cuenta %s en una partida humana, %s en una marciana." } },
        { AeBytes, { "The bytes: %s", "Les octets : %s", "Die Bytes: %s", "I byte: %s", "Los bytes: %s" } },
        { AeRemoveType, { "Take this type out", "Retirer ce type", "Diesen Typ herausnehmen", "Togli questo tipo", "Quitar este tipo" } },
        { AeAddType, { "Add a type the file hasn't", "Ajouter un type absent du fichier", "Einen fehlenden Typ hinzufügen", "Aggiungi un tipo che il file non ha", "Añadir un tipo que el archivo no tiene" } },
        { AeSector, { "Sector %s: %s sites", "Secteur %s : %s emplacements", "Sektor %s: %s Plätze", "Settore %s: %s siti", "Sector %s: %s sitios" } },
        { AeAddSite, { "Add a site", "Ajouter un emplacement", "Einen Platz hinzufügen", "Aggiungi un sito", "Añadir un sitio" } },
        { AeSiteType, { "Type: %s", "Type : %s", "Typ: %s", "Tipo: %s", "Tipo: %s" } },
        { AePoint, { "%s (0 to 32767):", "%s (0 à 32767) :", "%s (0 bis 32767):", "%s (da 0 a 32767):", "%s (0 a 32767):" } },
        { AeRemoveSite, { "Take this site out", "Retirer cet emplacement", "Diesen Platz herausnehmen", "Togli questo sito", "Quitar este sitio" } },
        { AeSiteAbout, { "When the computer, or the player, builds a %s in sector %s, the first free site of its type is where it goes. I in the battle map editor shows the sites.", "Quand l'ordinateur, ou le joueur, bâtit un %s dans le secteur %s, il va au premier emplacement libre de son type. I dans l'éditeur de carte de bataille montre les emplacements.", "Baut der Computer oder der Spieler ein %s in Sektor %s, kommt es auf den ersten freien Platz seines Typs. I im Schlachtkarten-Editor zeigt die Plätze.", "Quando il computer, o il giocatore, costruisce un %s nel settore %s, va al primo sito libero del suo tipo. I nell'editor della mappa di battaglia mostra i siti.", "Cuando el ordenador, o el jugador, construye un %s en el sector %s, va al primer sitio libre de su tipo. I en el editor del mapa de batalla muestra los sitios." } },
        { AePickType, { "Which type?", "Quel type ?", "Welcher Typ?", "Quale tipo?", "¿Qué tipo?" } },
        { AeOutOfRange, { "%s is past the limits kept to; not changed.", "%s dépasse les limites ; pas changé.", "%s geht über die Grenzen; nicht geändert.", "%s supera i limiti; non cambiato.", "%s pasa de los límites; sin cambiar." } },
        { AeNext, { "Next", "Suivant", "Weiter", "Avanti", "Siguiente" } },
        { AeBack, { "Back to the list", "Retour à la liste", "Zurück zur Liste", "Torna all'elenco", "Volver a la lista" } },
        { AeSideHumans, { "Humans", "Humains", "Menschen", "Umani", "humanos" } },
        { AeSideMartians, { "Martians", "Martiens", "Marsianer", "Marziani", "marcianos" } },
        { AeNoFile, { "AI.ojd can't be read: %s", "AI.ojd illisible : %s", "AI.ojd nicht lesbar: %s", "AI.ojd non leggibile: %s", "AI.ojd no se puede leer: %s" } },
        { EdsText, { "Text editor", "Éditeur de textes", "Text-Editor", "Editor dei testi", "Editor de textos" } },
        { EdsObj, { "Object editor", "Éditeur d'objets", "Objekt-Editor", "Editor degli oggetti", "Editor de objetos" } },
        { EdsSfx, { "Sound editor", "Éditeur de sons", "Sound-Editor", "Editor dei suoni", "Editor de sonidos" } },
        { OdHeadText, { "Text editor: TEXT.ojd", "Éditeur de textes : TEXT.ojd", "Text-Editor: TEXT.ojd", "Editor dei testi: TEXT.ojd", "Editor de textos: TEXT.ojd" } },
        { OdHeadObj, { "Object editor: OBJ.ojd", "Éditeur d'objets : OBJ.ojd", "Objekt-Editor: OBJ.ojd", "Editor degli oggetti: OBJ.ojd", "Editor de objetos: OBJ.ojd" } },
        { OdHeadSfx, { "Sound editor: SFX.ojd", "Éditeur de sons : SFX.ojd", "Sound-Editor: SFX.ojd", "Editor dei suoni: SFX.ojd", "Editor de sonidos: SFX.ojd" } },
        { OdAboutText, { "TEXT.ojd holds every text the game shows, by number: some for both sides, some only when one side is played, some spoken with a sound from SFX.ojd. %s records.", "TEXT.ojd contient chaque texte du jeu, par numéro : certains pour les deux camps, d'autres pour un seul, certains dits avec un son de SFX.ojd. %s enregistrements.", "TEXT.ojd enthält jeden Text des Spiels nach Nummer: manche für beide Seiten, manche nur für eine, manche mit einem Klang aus SFX.ojd gesprochen. %s Einträge.", "TEXT.ojd contiene ogni testo del gioco, per numero: alcuni per entrambe le parti, alcuni solo per una, alcuni detti con un suono di SFX.ojd. %s record.", "TEXT.ojd guarda cada texto del juego, por número: unos para ambos bandos, otros solo para uno, algunos dichos con un sonido de SFX.ojd. %s registros." } },
        { OdAboutObj, { "OBJ.ojd describes everything on the maps: each unit type and building (its name, hit points, speed, costs, who builds it), the pictures and their files, the sectors' battle maps and resources, the times of day. %s records.", "OBJ.ojd décrit tout ce qui est sur les cartes : chaque type d'unité et bâtiment (nom, points de vie, vitesse, coûts, qui le construit), les images et leurs fichiers, les cartes de bataille et ressources des secteurs, les heures du jour. %s enregistrements.", "OBJ.ojd beschreibt alles auf den Karten: jeden Einheiten- und Gebäudetyp (Name, Trefferpunkte, Tempo, Kosten, wer ihn baut), die Bilder und ihre Dateien, die Schlachtkarten und Rohstoffe der Sektoren, die Tageszeiten. %s Einträge.", "OBJ.ojd descrive tutto sulle mappe: ogni tipo di unità ed edificio (nome, punti ferita, velocità, costi, chi lo costruisce), le immagini e i loro file, le mappe di battaglia e le risorse dei settori, le ore del giorno. %s record.", "OBJ.ojd describe todo lo de los mapas: cada tipo de unidad y edificio (nombre, puntos de vida, velocidad, costes, quién lo construye), las imágenes y sus archivos, los mapas de batalla y recursos de los sectores, las horas del día. %s registros." } },
        { OdAboutSfx, { "SFX.ojd lists every sound by number: its type (which volume setting scales it), its samples (picked from at random, in up to 3 groups of 5), and whether it loops or plays only on screen. %s records.", "SFX.ojd liste chaque son par numéro : son type (le réglage de volume qui le règle), ses échantillons (tirés au hasard, jusqu'à 3 groupes de 5), et s'il boucle ou ne joue qu'à l'écran. %s enregistrements.", "SFX.ojd listet jeden Klang nach Nummer: seinen Typ (welche Lautstärke ihn regelt), seine Samples (zufällig gewählt, bis zu 3 Gruppen zu 5), und ob er wiederholt oder nur auf dem Schirm spielt. %s Einträge.", "SFX.ojd elenca ogni suono per numero: il tipo (quale volume lo regola), i campioni (scelti a caso, fino a 3 gruppi da 5), e se si ripete o suona solo sullo schermo. %s record.", "SFX.ojd lista cada sonido por número: su tipo (qué volumen lo regula), sus muestras (elegidas al azar, hasta 3 grupos de 5), y si se repite o solo suena en pantalla. %s registros." } },
        { OdHow, { "How it's read", "Comment il est lu", "Wie sie gelesen wird", "Come si legge", "Cómo se lee" } },
        { OdHowAll, { "All four .ojd files are lists of records of one form: FF, a line number (two bytes, the game skips it), an opcode (two bytes) and the opcode's values, the low byte first. A string is its length (two bytes, its closing 0 counted) and its letters. What the opcodes are is each file's own.", "Les quatre fichiers .ojd sont des listes d'enregistrements d'une seule forme : FF, un numéro de ligne (deux octets, ignoré), un code (deux octets) et ses valeurs, l'octet faible d'abord. Une chaîne est sa longueur (deux octets, son 0 final compté) et ses lettres. Les codes sont propres à chaque fichier.", "Alle vier .ojd-Dateien sind Listen von Einträgen einer Form: FF, eine Zeilennummer (zwei Bytes, übersprungen), ein Opcode (zwei Bytes) und seine Werte, das niedrige Byte zuerst. Ein Text ist seine Länge (zwei Bytes, die End-0 mitgezählt) und seine Buchstaben. Was die Opcodes sind, hat jede Datei für sich.", "I quattro file .ojd sono elenchi di record di una sola forma: FF, un numero di riga (due byte, saltato), un codice (due byte) e i suoi valori, prima il byte basso. Una stringa è la sua lunghezza (due byte, lo 0 finale contato) e le sue lettere. Cosa sono i codici è proprio di ogni file.", "Los cuatro archivos .ojd son listas de registros de una forma: FF, un número de línea (dos bytes, se salta), un código (dos bytes) y sus valores, primero el byte bajo. Una cadena es su longitud (dos bytes, el 0 final contado) y sus letras. Qué son los códigos es propio de cada archivo." } },
        { OdHowText, { "Opcodes 0, 1 and 2 give a text its number and letters: 0 only in Martian games, 1 only in Human ones, 2 in both (the game loads one side's). 3 makes a number a copy of another; 4 has a text spoken with an SFX.ojd sound. The game's table holds 1333 numbers (0-1332); the engine's own texts are past it.", "Les codes 0, 1 et 2 donnent à un texte son numéro et ses lettres : 0 seulement en partie martienne, 1 en partie humaine, 2 dans les deux. 3 fait d'un numéro une copie d'un autre ; 4 fait dire un texte avec un son de SFX.ojd. La table du jeu a 1333 numéros (0-1332) ; ceux du moteur sont au-delà.", "Opcodes 0, 1 und 2 geben einem Text Nummer und Buchstaben: 0 nur im Marsianer-, 1 nur im Menschenspiel, 2 in beiden. 3 macht eine Nummer zur Kopie einer anderen; 4 lässt einen Text mit einem Klang aus SFX.ojd sprechen. Die Tabelle des Spiels hat 1333 Nummern (0-1332); die der Engine liegen dahinter.", "I codici 0, 1 e 2 danno a un testo numero e lettere: 0 solo nelle partite marziane, 1 solo in quelle umane, 2 in entrambe. 3 rende un numero copia di un altro; 4 fa dire un testo con un suono di SFX.ojd. La tabella del gioco ha 1333 numeri (0-1332); quelli del motore sono oltre.", "Los códigos 0, 1 y 2 dan a un texto su número y letras: 0 solo en partidas marcianas, 1 solo en humanas, 2 en ambas. 3 hace de un número una copia de otro; 4 hace decir un texto con un sonido de SFX.ojd. La tabla del juego tiene 1333 números (0-1332); los del motor están más allá." } },
        { OdHowObj, { "Opcode 15 starts a unit type (0-1008) and the records after it fill in its entry: 21 its name (a TEXT.ojd number), 26 its side, 30 its hit points, 37 its war map speed, 43 its build days, 49-51 who builds it ... 17 sets the category the next types take, 18 copies a template first. Opcode 0 starts a graphics id: its files (2-4), hotspot and effects. 8 is a sector, 9 a time of day, 14 an arrow.", "Le code 15 ouvre un type d'unité (0-1008) et les suivants remplissent son entrée : 21 son nom (un numéro de TEXT.ojd), 26 son camp, 30 ses points de vie, 37 sa vitesse, 43 ses jours de construction, 49-51 qui le construit ... 17 fixe la catégorie des types suivants, 18 copie d'abord un modèle. Le code 0 ouvre un id graphique : ses fichiers (2-4), point d'appui et effets. 8 est un secteur, 9 une heure du jour, 14 une flèche.", "Opcode 15 beginnt einen Einheitentyp (0-1008), die Einträge danach füllen ihn: 21 sein Name (eine TEXT.ojd-Nummer), 26 seine Seite, 30 Trefferpunkte, 37 Tempo auf der Kriegskarte, 43 Bautage, 49-51 wer ihn baut ... 17 setzt die Kategorie der nächsten Typen, 18 kopiert zuerst eine Vorlage. Opcode 0 beginnt eine Grafik-Id: ihre Dateien (2-4), Ankerpunkt und Effekte. 8 ist ein Sektor, 9 eine Tageszeit, 14 ein Pfeil.", "Il codice 15 apre un tipo di unità (0-1008) e i record dopo ne riempiono la voce: 21 il nome (un numero di TEXT.ojd), 26 la parte, 30 i punti ferita, 37 la velocità, 43 i giorni di costruzione, 49-51 chi lo costruisce ... 17 fissa la categoria dei tipi seguenti, 18 copia prima un modello. Il codice 0 apre un id grafico: i suoi file (2-4), punto d'appoggio ed effetti. 8 è un settore, 9 un'ora del giorno, 14 una freccia.", "El código 15 abre un tipo de unidad (0-1008) y los registros siguientes llenan su entrada: 21 su nombre (un número de TEXT.ojd), 26 su bando, 30 sus puntos de vida, 37 su velocidad, 43 sus días de construcción, 49-51 quién lo construye ... 17 fija la categoría de los tipos siguientes, 18 copia antes una plantilla. El código 0 abre un id gráfico: sus archivos (2-4), punto de anclaje y efectos. 8 es un sector, 9 una hora del día, 14 una flecha." } },
        { OdHowSfx, { "Opcode 1 starts a sound (1-449) and the records after it describe it: 2-4 its samples (4 only in Human games, 3 only in Martian ones), 17 which of up to 3 groups the next samples go in (5 at most each), 5 its volume, 7 it loops, 11 its rate, 15 stereo, 18 only on screen. 0 sets the type of the sounds after it, which picks their volume setting.", "Le code 1 ouvre un son (1-449) et les suivants le décrivent : 2-4 ses échantillons (4 seulement en partie humaine, 3 en martienne), 17 le groupe (3 au plus, 5 chacun) des suivants, 5 son volume, 7 il boucle, 11 sa fréquence, 15 stéréo, 18 seulement à l'écran. 0 fixe le type des sons suivants, qui choisit leur réglage de volume.", "Opcode 1 beginnt einen Klang (1-449), die Einträge danach beschreiben ihn: 2-4 seine Samples (4 nur im Menschen-, 3 nur im Marsianerspiel), 17 in welche von bis zu 3 Gruppen die nächsten kommen (je höchstens 5), 5 Lautstärke, 7 wiederholt, 11 Rate, 15 Stereo, 18 nur auf dem Schirm. 0 setzt den Typ der Klänge danach, der ihre Lautstärke-Einstellung wählt.", "Il codice 1 apre un suono (1-449) e i record dopo lo descrivono: 2-4 i campioni (4 solo nelle partite umane, 3 in quelle marziane), 17 in quale di 3 gruppi vanno i successivi (5 al massimo ciascuno), 5 il volume, 7 si ripete, 11 la frequenza, 15 stereo, 18 solo sullo schermo. 0 fissa il tipo dei suoni seguenti, che sceglie il loro volume.", "El código 1 abre un sonido (1-449) y los registros siguientes lo describen: 2-4 sus muestras (4 solo en partidas humanas, 3 en marcianas), 17 en cuál de hasta 3 grupos van las siguientes (5 como mucho cada uno), 5 su volumen, 7 se repite, 11 su frecuencia, 15 estéreo, 18 solo en pantalla. 0 fija el tipo de los sonidos siguientes, que elige su ajuste de volumen." } },
        { OdTexts, { "Texts by number (%s)", "Textes par numéro (%s)", "Texte nach Nummer (%s)", "Testi per numero (%s)", "Textos por número (%s)" } },
        { OdUnits, { "Unit types and buildings (%s)", "Types d'unités et bâtiments (%s)", "Einheitentypen und Gebäude (%s)", "Tipi di unità ed edifici (%s)", "Tipos de unidad y edificios (%s)" } },
        { OdGraphics, { "Graphics ids (%s)", "Ids graphiques (%s)", "Grafik-Ids (%s)", "Id grafici (%s)", "Ids gráficos (%s)" } },
        { OdSectors, { "Sectors (%s)", "Secteurs (%s)", "Sektoren (%s)", "Settori (%s)", "Sectores (%s)" } },
        { OdDayTimes, { "Times of day (%s)", "Heures du jour (%s)", "Tageszeiten (%s)", "Ore del giorno (%s)", "Horas del día (%s)" } },
        { OdArrows, { "Arrow types (%s)", "Types de flèches (%s)", "Pfeiltypen (%s)", "Tipi di frecce (%s)", "Tipos de flecha (%s)" } },
        { OdSettings, { "Records that set what follows (%s)", "Enregistrements qui règlent la suite (%s)", "Einträge, die das Folgende setzen (%s)", "Record che regolano il seguito (%s)", "Registros que fijan lo siguiente (%s)" } },
        { OdSounds, { "Sounds by number (%s)", "Sons par numéro (%s)", "Klänge nach Nummer (%s)", "Suoni per numero (%s)", "Sonidos por número (%s)" } },
        { OdGoTo, { "Go to number:", "Aller au numéro :", "Zur Nummer:", "Vai al numero:", "Ir al número:" } },
        { OdRecords, { "Its records, %s:", "Ses enregistrements, %s :", "Seine Einträge, %s:", "I suoi record, %s:", "Sus registros, %s:" } },
        { OdAddRecord, { "Add a record", "Ajouter un enregistrement", "Einen Eintrag anfügen", "Aggiungi un record", "Añadir un registro" } },
        { OdPickOp, { "Which opcode?", "Quel code ?", "Welcher Opcode?", "Quale codice?", "¿Qué código?" } },
        { OdCopy, { "Copy this record", "Copier cet enregistrement", "Diesen Eintrag kopieren", "Copia questo record", "Copiar este registro" } },
        { OdRemove, { "Take this record out", "Retirer cet enregistrement", "Diesen Eintrag entfernen", "Togli questo record", "Quitar este registro" } },
        { OdLine, { "Line %s: opcode %s", "Ligne %s : code %s", "Zeile %s: Opcode %s", "Riga %s: codice %s", "Línea %s: código %s" } },
        { OdBadValue, { "%s isn't a value this field takes; not changed.", "%s n'est pas une valeur de ce champ ; pas changé.", "%s ist kein Wert für dieses Feld; nicht geändert.", "%s non è un valore di questo campo; non cambiato.", "%s no es un valor de este campo; sin cambios." } },
        { OdPlay, { "Play it (as the game has it loaded)", "Le jouer (tel que le jeu l'a chargé)", "Abspielen (wie das Spiel ihn geladen hat)", "Suonalo (come il gioco l'ha caricato)", "Reproducirlo (como el juego lo tiene cargado)" } },
        { OdSpokenWith, { "Spoken with sound %s (SFX.ojd)", "Dit avec le son %s (SFX.ojd)", "Gesprochen mit Klang %s (SFX.ojd)", "Detto con il suono %s (SFX.ojd)", "Dicho con el sonido %s (SFX.ojd)" } },
        { OdSpeaks, { "Speaks text %s (TEXT.ojd)", "Dit le texte %s (TEXT.ojd)", "Spricht Text %s (TEXT.ojd)", "Dice il testo %s (TEXT.ojd)", "Dice el texto %s (TEXT.ojd)" } },
        { OdUsedBy, { "Used by %s (OBJ.ojd)", "Utilisé par %s (OBJ.ojd)", "Benutzt von %s (OBJ.ojd)", "Usato da %s (OBJ.ojd)", "Usado por %s (OBJ.ojd)" } },
        { OdAiEntry, { "Its AI.ojd entry: %s (Ctrl+F7)", "Son entrée AI.ojd : %s (Ctrl+F7)", "Sein AI.ojd-Eintrag: %s (Strg+F7)", "La sua voce in AI.ojd: %s (Ctrl+F7)", "Su entrada en AI.ojd: %s (Ctrl+F7)" } },
        { OdNoAi, { "No AI.ojd entry: the computer doesn't use it.", "Pas d'entrée AI.ojd : l'ordinateur ne l'utilise pas.", "Kein AI.ojd-Eintrag: der Computer nutzt ihn nicht.", "Nessuna voce in AI.ojd: il computer non lo usa.", "Sin entrada en AI.ojd: el ordenador no lo usa." } },
        { OdGoText, { "Text %s (TEXT.ojd, Ctrl+F8)", "Texte %s (TEXT.ojd, Ctrl+F8)", "Text %s (TEXT.ojd, Strg+F8)", "Testo %s (TEXT.ojd, Ctrl+F8)", "Texto %s (TEXT.ojd, Ctrl+F8)" } },
        { OdGoUnit, { "Unit type %s (OBJ.ojd, Ctrl+F9)", "Type d'unité %s (OBJ.ojd, Ctrl+F9)", "Einheitentyp %s (OBJ.ojd, Strg+F9)", "Tipo di unità %s (OBJ.ojd, Ctrl+F9)", "Tipo de unidad %s (OBJ.ojd, Ctrl+F9)" } },
        { OdGoSound, { "Sound %s (SFX.ojd, Ctrl+F10)", "Son %s (SFX.ojd, Ctrl+F10)", "Klang %s (SFX.ojd, Strg+F10)", "Suono %s (SFX.ojd, Ctrl+F10)", "Sonido %s (SFX.ojd, Ctrl+F10)" } },
        { OdSavedGame, { "%s written; the game's own is kept as %s.original.", "%s écrit ; celui du jeu est gardé en %s.original.", "%s geschrieben; das des Spiels bleibt als %s.original.", "%s scritto; quello del gioco resta come %s.original.", "%s escrito; el del juego se guarda como %s.original." } },
        { OdNoFile, { "%s can't be read", "%s illisible", "%s nicht lesbar", "%s illeggibile", "%s no se puede leer" } },
        { OdChanged, { "Changed, not saved yet: Save as a mod or put it in the game's folder.", "Changé, pas encore enregistré : comme mod ou dans le dossier du jeu.", "Geändert, noch nicht gespeichert: als Mod oder in den Spielordner.", "Cambiato, non ancora salvato: come mod o nella cartella del gioco.", "Cambiado, aún sin guardar: como mod o en la carpeta del juego." } },
        { OdNextStart, { "The game reads it when it starts: a mod once it's chosen in Mods, the game's folder at once.", "Le jeu le lit au démarrage : un mod une fois choisi dans Mods, le dossier du jeu tout de suite.", "Das Spiel liest es beim Start: ein Mod, wenn er unter Mods gewählt ist, der Spielordner sofort.", "Il gioco lo legge all'avvio: un mod una volta scelto in Mod, la cartella del gioco subito.", "El juego lo lee al empezar: un mod una vez elegido en Mods, la carpeta del juego enseguida." } },
        { OdCheckSave, { "Check it and save it", "Le vérifier et l'enregistrer", "Prüfen und speichern", "Controllalo e salvalo", "Comprobarlo y guardarlo" } },
        { OdGo, { "Go to it", "Y aller", "Hingehen", "Vai", "Ir" } },
        { RpNoSave, { "A replay is playing: nothing is saved until it's over.", "Une relecture est en cours : rien n'est enregistré avant sa fin.", "Eine Wiedergabe läuft: nichts wird gespeichert, bis sie vorbei ist.", "È in corso un replay: nulla viene salvato finché non finisce.", "Se está reproduciendo una repetición: no se guarda nada hasta que acabe." } },
        { EdTenOn, { "Ten pages on", "Dix pages plus loin", "Zehn Seiten weiter", "Dieci pagine avanti", "Diez páginas más" } },
        { UrHeading, { "Unit records: %s", "Fiche : %s", "Einheitendaten: %s", "Dati dell'unità: %s", "Datos de la unidad: %s" } },
        { UrHealth, { "Health", "Santé", "Gesundheit", "Salute", "Salud" } },
        { UrSight, { "Sight", "Vue", "Sicht", "Vista", "Vista" } },
        { UrSpeed, { "Speed", "Vitesse", "Tempo", "Velocità", "Velocidad" } },
        { UrBuild, { "Build days", "Jours de construction", "Bautage", "Giorni di costruzione", "Días de construcción" } },
        { UrResearch, { "Research days", "Jours de recherche", "Forschungstage", "Giorni di ricerca", "Días de investigación" } },
        { UrMost, { "Most in a sector", "Maximum par secteur", "Höchstens je Sektor", "Massimo per settore", "Máximo por sector" } },
        { UrPutBack, { "Put back as the game's", "Remettre comme le jeu", "Wie im Spiel zurücksetzen", "Rimetti come nel gioco", "Volver a lo del juego" } },
        { UrSave, { "Save as a mod", "Enregistrer comme mod", "Als Mod speichern", "Salva come mod", "Guardar como mod" } },
        { UrSaved, { "Saved as a mod: %s", "Enregistré comme mod : %s", "Als Mod gespeichert: %s", "Salvato come mod: %s", "Guardado como mod: %s" } },
        { UrPick, { "Unit records: which type?", "Fiches : quel type ?", "Einheitendaten: welcher Typ?", "Dati delle unità: quale tipo?", "Datos de unidades: ¿qué tipo?" } },
        { UrHelp, { "Changes show in this battle at once and stay while this game is edited; Save as a mod keeps them.", "Les changements valent tout de suite dans cette bataille et tant que cette partie est éditée ; Enregistrer comme mod les garde.", "Änderungen gelten sofort in dieser Schlacht und solange dieses Spiel bearbeitet wird; Als Mod speichern behält sie.", "Le modifiche valgono subito in questa battaglia e finché questa partita è in modifica; Salva come mod le conserva.", "Los cambios valen al momento en esta batalla y mientras se edita esta partida; Guardar como mod los conserva." } },
        { KyEdUnitRecords, { "Unit records (over the battle)", "Fiches des unités (sur la bataille)", "Einheitendaten (über der Schlacht)", "Dati delle unità (sopra la battaglia)", "Datos de unidades (sobre la batalla)" } },
        { DrMove, { "Move", "Déplacer", "Bewegen", "Sposta", "Mover" } },
        { DrMoved, { "Sector %s moved; the sectors round it filled its old place.", "Secteur %s déplacé ; ses voisins ont rempli sa place.", "Sektor %s bewegt; die Nachbarn füllen seinen alten Platz.", "Settore %s spostato; i vicini ne riempiono il posto.", "Sector %s movido; los vecinos llenan su sitio." } },
        { DrMoveHelp, { "Move: drag a sector to move its whole outline (onto land; the sectors round it fill where it was).", "Déplacer : faites glisser un secteur pour déplacer tout son contour (sur la terre ; ses voisins remplissent sa place).", "Bewegen: einen Sektor ziehen, um seinen ganzen Umriss zu bewegen (auf Land; die Nachbarn füllen seinen Platz).", "Sposta: trascina un settore per spostarne tutto il contorno (sulla terra; i vicini ne riempiono il posto).", "Mover: arrastre un sector para mover todo su contorno (sobre tierra; los vecinos llenan su sitio)." } },
        { KyWarBuildings, { "Editor: buildings to place", "Éditeur : bâtiments à placer", "Editor: Gebäude zum Setzen", "Editor: edifici da piazzare", "Editor: edificios para colocar" } },
        { ResNoImage, { "IMAGE NOT FOUND", "IMAGE INTROUVABLE", "BILD NICHT GEFUNDEN", "IMMAGINE NON TROVATA", "IMAGEN NO ENCONTRADA" } },
        { PdSectorN, { "in sector %s", "dans le secteur %s", "in Sektor %s", "nel settore %s", "en el sector %s" } },
        { PdDrawn, { "drawn, as the original", "au hasard, comme l'original", "zufällig, wie im Original", "a caso, come l'originale", "al azar, como el original" } },
        { PdLoadScout, { "a Scout Machine", "une machine d'éclaireur", "eine Spähmaschine", "una macchina esploratrice", "una máquina exploradora" } },
        { PdLoadHandling, { "Scout and Handling Machines", "machines d'éclaireur et de manutention", "Späh- und Handhabungsmaschine", "macchine esploratrice e di movimentazione", "máquinas exploradora y de manipulación" } },
        { PdLoadDigging, { "Scout Machine and Digging Mechanism", "machine d'éclaireur et mécanisme de forage", "Spähmaschine und Grabmechanismus", "macchina esploratrice e meccanismo di scavo", "máquina exploradora y mecanismo excavador" } },
        { EdPlacePod, { "A pod (lands where U was pressed)", "Une capsule (atterrit où U a été pressé)", "Eine Kapsel (landet, wo U gedrückt wurde)", "Una capsula (atterra dove è stato premuto U)", "Una cápsula (aterriza donde se pulsó U)" } },
        { DrSplit, { "Split", "Diviser", "Teilen", "Dividi", "Dividir" } },
        { DrMerge, { "Merge", "Fusionner", "Verbinden", "Unisci", "Unir" } },
        { DrRemove, { "Take out", "Retirer", "Entfernen", "Togli", "Quitar" } },
        { DrEven, { "Even out", "Égaliser", "Angleichen", "Pareggia", "Igualar" } },
        { DrShake, { "Shake", "Secouer", "Schütteln", "Scuoti", "Agitar" } },
        { DrLock, { "Lock", "Verrouiller", "Sperren", "Blocca", "Bloquear" } },
        { DrRenumber, { "Renumber", "Renuméroter", "Neu nummerieren", "Rinumera", "Renumerar" } },
        { DrWheel, { "Wheel: %s", "Molette : %s", "Rad: %s", "Rotella: %s", "Rueda: %s" } },
        { DrWheelZoom, { "zoom", "zoom", "Zoom", "zoom", "zoom" } },
        { DrWheelAdd, { "add", "ajouter", "hinzu", "aggiungi", "añadir" } },
        { DrWheelGrow, { "grow", "agrandir", "wachsen", "cresci", "crecer" } },
        { DrRandom, { "Random %s", "Hasard %s", "Zufall %s", "Caso %s", "Azar %s" } },
        { DrOn, { "on", "oui", "an", "sì", "sí" } },
        { DrOff, { "off", "non", "aus", "no", "no" } },
        { DrPoint, { "At: %s", "À : %s", "Bei: %s", "A: %s", "En: %s" } },
        { DrPointMouse, { "mouse", "souris", "Maus", "mouse", "ratón" } },
        { DrPointSelected, { "selected", "sélection", "Auswahl", "selezione", "selección" } },
        { DrScripts, { "Scripts", "Scripts", "Skripte", "Script", "Scripts" } },
        { DrMore, { "More tools", "Plus d'outils", "Mehr Werkzeuge", "Altri strumenti", "Más herramientas" } },
        { DrLess, { "Paint tools", "Peinture", "Malen", "Pittura", "Pintura" } },
        { DrSplitDone, { "Sector %s split in two: the new half is sector %s.", "Secteur %s divisé en deux : la nouvelle moitié est le secteur %s.", "Sektor %s geteilt: die neue Hälfte ist Sektor %s.", "Settore %s diviso in due: la nuova metà è il settore %s.", "Sector %s dividido en dos: la nueva mitad es el sector %s." } },
        { DrMerged, { "Sector %s joined to sector %s.", "Secteur %s rattaché au secteur %s.", "Sektor %s mit Sektor %s verbunden.", "Settore %s unito al settore %s.", "Sector %s unido al sector %s." } },
        { DrRemoved, { "Sector %s taken out: the others filled its place.", "Secteur %s retiré : les autres ont pris sa place.", "Sektor %s entfernt: die anderen füllen seinen Platz.", "Settore %s tolto: gli altri ne hanno preso il posto.", "Sector %s quitado: los demás ocupan su lugar." } },
        { DrEvened, { "Every sector settled to the same size.", "Tous les secteurs ont pris la même taille.", "Alle Sektoren haben jetzt dieselbe Größe.", "Tutti i settori hanno ora la stessa grandezza.", "Todos los sectores tienen ahora el mismo tamaño." } },
        { DrShaken, { "The borders shaken: every sector kept its size.", "Frontières secouées : chaque secteur garde sa taille.", "Grenzen geschüttelt: jeder Sektor behält seine Größe.", "Confini scossi: ogni settore mantiene la sua grandezza.", "Fronteras agitadas: cada sector conserva su tamaño." } },
        { DrLocked, { "Sector %s locked: the other tools leave it alone.", "Secteur %s verrouillé : les autres outils n'y touchent plus.", "Sektor %s gesperrt: die anderen Werkzeuge lassen ihn in Ruhe.", "Settore %s bloccato: gli altri strumenti non lo toccano.", "Sector %s bloqueado: las demás herramientas no lo tocan." } },
        { DrUnlocked, { "Sector %s unlocked.", "Secteur %s déverrouillé.", "Sektor %s entsperrt.", "Settore %s sbloccato.", "Sector %s desbloqueado." } },
        { DrRenumbered, { "Sectors numbered again in rows from the top left.", "Secteurs renumérotés en rangées depuis le haut à gauche.", "Sektoren neu nummeriert, zeilenweise von oben links.", "Settori rinumerati a righe dall'alto a sinistra.", "Sectores renumerados por filas desde arriba a la izquierda." } },
        { DrLockedNo, { "Sector %s is locked (Lock again to free it).", "Le secteur %s est verrouillé (Verrouiller pour le libérer).", "Sektor %s ist gesperrt (Sperren gibt ihn frei).", "Il settore %s è bloccato (Blocca per liberarlo).", "El sector %s está bloqueado (Bloquear para liberarlo)." } },
        { DrSplitHelp, { "Split: click a sector to cut it in two halves of the same size.", "Diviser : cliquez un secteur pour le couper en deux moitiés égales.", "Teilen: Klick auf einen Sektor teilt ihn in zwei gleich große Hälften.", "Dividi: fai clic su un settore per tagliarlo in due metà uguali.", "Dividir: haga clic en un sector para cortarlo en dos mitades iguales." } },
        { DrMergeHelp, { "Merge: press on a sector and let go over the one it joins.", "Fusionner : appuyez sur un secteur et relâchez sur celui qu'il rejoint.", "Verbinden: auf einem Sektor drücken, über dem Ziel loslassen.", "Unisci: premi su un settore e rilascia su quello a cui si unisce.", "Unir: pulse en un sector y suelte sobre el que se une." } },
        { DrRemoveHelp, { "Take out: click a sector; the others wobble in to fill its place.", "Retirer : cliquez un secteur ; les autres viennent prendre sa place.", "Entfernen: Klick auf einen Sektor; die anderen füllen seinen Platz.", "Togli: fai clic su un settore; gli altri ne prendono il posto.", "Quitar: haga clic en un sector; los demás ocupan su lugar." } },
        { DrLockHelp, { "Lock: click a sector to keep it as it is (a yellow frame).", "Verrouiller : cliquez un secteur pour le garder tel quel (cadre jaune).", "Sperren: Klick auf einen Sektor hält ihn fest (gelber Rahmen).", "Blocca: fai clic su un settore per tenerlo com'è (cornice gialla).", "Bloquear: haga clic en un sector para mantenerlo (marco amarillo)." } },
        { DrWheelHelp, { "Wheel: zoom, add (up adds, down takes out) or grow (up grows, down shrinks). +/- still zoom; Ctrl+wheel always grows.", "Molette : zoom, ajouter (haut ajoute, bas retire) ou agrandir. +/- zooment toujours ; Ctrl+molette agrandit.", "Rad: Zoom, hinzu (hoch fügt hinzu, runter entfernt) oder wachsen. +/- zoomen weiter; Strg+Rad lässt wachsen.", "Rotella: zoom, aggiungi (su aggiunge, giù toglie) o cresci. +/- fanno sempre zoom; Ctrl+rotella fa crescere.", "Rueda: zoom, añadir (arriba añade, abajo quita) o crecer. +/- siguen haciendo zoom; Ctrl+rueda hace crecer." } },
        { DrScriptRun, { "Script %s: %s lines run (Ctrl+Z undoes it all).", "Script %s : %s lignes exécutées (Ctrl+Z annule tout).", "Skript %s: %s Zeilen ausgeführt (Strg+Z macht alles rückgängig).", "Script %s: %s righe eseguite (Ctrl+Z annulla tutto).", "Script %s: %s líneas ejecutadas (Ctrl+Z lo deshace todo)." } },
        { DrScriptBad, { "Script %s: line %s not understood or couldn't be done.", "Script %s : ligne %s incomprise ou impossible.", "Skript %s: Zeile %s nicht verstanden oder nicht möglich.", "Script %s: riga %s non capita o impossibile.", "Script %s: línea %s no entendida o imposible." } },
        { DrNoScripts, { "No drawing scripts: put .txt files in Multiverse\\Scripts (MULTIVERSE.md).", "Aucun script : mettez des fichiers .txt dans Multiverse\\Scripts (MULTIVERSE.md).", "Keine Skripte: .txt-Dateien in Multiverse\\Scripts legen (MULTIVERSE.md).", "Nessuno script: metti file .txt in Multiverse\\Scripts (MULTIVERSE.md).", "Sin scripts: ponga archivos .txt en Multiverse\\Scripts (MULTIVERSE.md)." } },
        { DrScriptsHeading, { "Drawing scripts (click one to run it)", "Scripts de dessin (cliquez pour exécuter)", "Zeichenskripte (Klick führt aus)", "Script di disegno (clic per eseguire)", "Scripts de dibujo (clic para ejecutar)" } },
        { EdsCtrl, { "Ctrl", "Ctrl", "Strg", "Ctrl", "Ctrl" } },
        { DrHomesNow, { "Homes: the Humans' sector %s, the Martians' sector %s.", "Bases : secteur %s pour les Humains, secteur %s pour les Martiens.", "Heimat: Sektor %s der Menschen, Sektor %s der Marsianer.", "Basi: settore %s degli Umani, settore %s dei Marziani.", "Bases: sector %s de los humanos, sector %s de los marcianos." } },
        { DrNewSector, { "New sector", "Nouveau secteur", "Neuer Sektor", "Nuovo settore", "Nuevo sector" } },
        { DrDrawnNote, { "Drawn by hand: the size, land, islands, roughness and fractal rows don't change it.", "Dessinée à la main : taille, terres, îles, rugosité et fractale ne la changent pas.", "Von Hand gezeichnet: Größe, Land, Inseln, Rauheit und Fraktal ändern sie nicht.", "Disegnata a mano: dimensione, terra, isole, ruvidità e frattale non la cambiano.", "Dibujada a mano: tamaño, tierra, islas, aspereza y fractal no la cambian." } },
        // (round 450) the Skirmish menu's faction, enemy and role, each its own short row
        { SkFaction, { "Faction: %s", "Faction : %s", "Fraktion: %s", "Fazione: %s", "Facción: %s" } },
        { SkEnemy, { "Enemy: %s", "Ennemi : %s", "Feind: %s", "Nemico: %s", "Enemigo: %s" } },
        { SkRoleRow, { "Role: %s", "Rôle : %s", "Rolle: %s", "Ruolo: %s", "Papel: %s" } },
        { SkOtherFaction, { "the other faction", "l'autre faction", "die andere Fraktion", "l'altra fazione", "la otra facción" } },
        { SkOwnFaction, { "your own (civil war)", "la vôtre (guerre civile)", "die eigene (Bürgerkrieg)", "la tua (guerra civile)", "la tuya (guerra civil)" } },
        { PdCount, { "Pods: %s", "Capsules : %s", "Kapseln: %s", "Capsule: %s", "Cápsulas: %s" } },
        { PdInterval, { "A pod every %s hours", "Une capsule toutes les %s heures", "Eine Kapsel alle %s Stunden", "Una capsula ogni %s ore", "Una cápsula cada %s horas" } },
        { PdCountTip, { "How many pods the Martians get in all: the original's 8, none, or more.", "Le nombre de capsules des Martiens : 8 dans l'original, aucune, ou plus.", "Wie viele Kapseln die Marsianer bekommen: 8 im Original, keine oder mehr.", "Quante capsule ricevono i marziani: 8 nell'originale, nessuna o di più.", "Cuántas cápsulas reciben los marcianos: 8 en el original, ninguna o más." } },
        { PdIntervalTip, { "The hours between the Martians' pods (the original's 24).", "Les heures entre les capsules martiennes (24 dans l'original).", "Die Stunden zwischen den Kapseln der Marsianer (24 im Original).", "Le ore tra le capsule marziane (24 nell'originale).", "Las horas entre las cápsulas marcianas (24 en el original)." } },
        { CoVisNormal, { "normal", "normale", "normal", "normale", "normal" } },
        { CoVisProtan, { "red-blind (protanopia)", "rouge (protanopie)", "rotblind (Protanopie)", "rosso (protanopia)", "rojo (protanopía)" } },
        { CoVisDeutan, { "green-blind (deuteranopia)", "vert (deutéranopie)", "grünblind (Deuteranopie)", "verde (deuteranopia)", "verde (deuteranopía)" } },
        { CoVisTritan, { "blue-blind (tritanopia)", "bleu (tritanopie)", "blaublind (Tritanopie)", "blu (tritanopia)", "azul (tritanopía)" } },
        { EdForOriginalNot, { "Not made for the original game: %s", "Pas faite pour le jeu original : %s", "Nicht für das Originalspiel erstellt: %s", "Non creata per il gioco originale: %s", "No creada para el juego original: %s" } },
        { KyEdSites, { "Build sites shown or hidden", "Sites de construction affichés ou cachés", "Bauplätze zeigen oder verbergen",
                       "Siti di costruzione mostrati o nascosti", "Sitios de construcción mostrados u ocultos" } },
        { EarthOriginal, { "Original: %s", "Original : %s", "Original: %s", "Originale: %s", "Original: %s" } },
        { EarthCounts, { "%s sectors, players: %s, computer: %s", "%s secteurs, joueurs : %s, ordinateur : %s", "%s Sektoren, Spieler: %s, Computer: %s",
                         "%s settori, giocatori: %s, computer: %s", "%s sectores, jugadores: %s, ordenador: %s" } },
        { EePaintLand, { "Land painted (Backspace undoes).", "Terre peinte (Retour arrière annule).", "Land gemalt (Rücktaste macht rückgängig).", "Terra dipinta (Backspace annulla).", "Tierra pintada (Retroceso deshace)." } },
        { KyMapPaint, { "Paint sea (Shift: land)", "Peindre la mer (Maj : la terre)", "Meer malen (Umschalt: Land)", "Dipingi il mare (Maiusc: terra)", "Pintar mar (Mayús: tierra)" } },
        { SsChart, { "Chart: %s (G for the next)", "Graphique : %s (G : le suivant)", "Diagramm: %s (G: das nächste)", "Grafico: %s (G: il prossimo)", "Gráfico: %s (G: el siguiente)" } },
        { SsPie, { "the pie", "le camembert", "der Kreis", "la torta", "el pastel" } },
        { SsLines, { "the lines", "les lignes", "die Linien", "le linee", "las líneas" } },
        { SsGain, { "WoW Engine's gain", "le gain de WoW Engine", "der Zugewinn von WoW Engine", "il guadagno di WoW Engine", "la ganancia de WoW Engine" } },
        { SsHeading, { "The state space", "L'espace des états", "Der Zustandsraum", "Lo spazio degli stati", "El espacio de estados" } },
        { SsShape, { "the shape", "la forme", "die Form", "la forma", "la forma" } },
        { SsBars, { "the bars", "les barres", "Balken", "le barre", "las barras" } },
        { SsAbout, { "Every earth and map there is to make: about 10^%s within the original game's limits, 10^%e within WoW Engine's.", "Toutes les terres et cartes possibles : environ 10^%s dans les limites du jeu original, 10^%e dans celles de WoW Engine.", "Alle möglichen Erden und Karten: etwa 10^%s in den Grenzen des Originals, 10^%e in denen von WoW Engine.", "Tutte le terre e mappe possibili: circa 10^%s nei limiti del gioco originale, 10^%e in quelli di WoW Engine.", "Todas las tierras y mapas posibles: unos 10^%s en los límites del juego original, 10^%e en los de WoW Engine." } },
        { SsKey, { "Orange the original, blue WoW Engine; each spoke or bar a dimension.", "Orange l'original, bleu WoW Engine ; chaque rayon ou barre une dimension.", "Orange das Original, blau WoW Engine; jede Speiche oder jeder Balken eine Dimension.", "Arancione l'originale, blu WoW Engine; ogni raggio o barra una dimensione.", "Naranja el original, azul WoW Engine; cada radio o barra una dimensión." } },
        { DmFact, { "%s: %o in the original, %e in WoW Engine.", "%s : %o dans l'original, %e dans WoW Engine.", "%s: %o im Original, %e in WoW Engine.", "%s: %o nell'originale, %e in WoW Engine.", "%s: %o en el original, %e en WoW Engine." } },
        { PrClean, { "Clean up the kept copies", "Nettoyer les copies gardées", "Aufbewahrte Kopien aufräumen", "Pulisci le copie conservate", "Limpiar las copias guardadas" } },
        { PrCleanSure, { "Clean up: are you sure?", "Nettoyer : vraiment ?", "Aufräumen: sicher?", "Pulire: sei sicuro?", "Limpiar: ¿seguro?" } },
        { PrCleanWarn, { "Removes every .previous file (the log and record before last); saves stay. Click again.", "Supprime chaque fichier .previous (journal et enregistrement d'avant) ; les sauvegardes restent. Cliquez encore.", "Löscht jede .previous-Datei (voriges Protokoll und Aufzeichnung); Spielstände bleiben. Erneut klicken.", "Elimina ogni file .previous (registro e registrazione precedenti); i salvataggi restano. Clic di nuovo.", "Borra cada archivo .previous (registro y grabación anteriores); las partidas se quedan. Clic otra vez." } },
        { PrCleaned, { "Cleaned up: %s files removed.", "Nettoyé : %s fichiers supprimés.", "Aufgeräumt: %s Dateien gelöscht.", "Pulito: %s file eliminati.", "Limpio: %s archivos borrados." } },
        { ArSectorYours, { "Auto Resolve: %s is yours.", "Résolution automatique : %s est à vous.", "Automatische Entscheidung: %s gehört Ihnen.", "Risoluzione automatica: %s è tuo.", "Resolución automática: %s es tuyo." } },
        { ArSectorLost, { "Auto Resolve: %s is lost.", "Résolution automatique : %s est perdu.", "Automatische Entscheidung: %s ist verloren.", "Risoluzione automatica: %s è perso.", "Resolución automática: %s se ha perdido." } },
        { EdMoreTypes, { "More of them", "Autres", "Weitere", "Altri", "Más" } },
        { KyEdPlace, { "Place a unit (either side's)", "Placer une unité (des deux camps)", "Einheit setzen (beider Seiten)", "Piazza un'unità (di entrambi)", "Colocar una unidad (de ambos bandos)" } },
        { EeExplainMore, { "More of the seed", "Suite de la graine", "Mehr vom Startwert", "Altro del seme", "Más de la semilla" } },
        { EeTranslate, { "Translate to the new format", "Traduire au nouveau format", "In das neue Format übertragen", "Traduci nel nuovo formato", "Traducir al nuevo formato" } },
        { EeTranslated, { "The British Isles as a made earth: its land and 30 sectors, yours to edit (Backspace goes back).", "Les îles Britanniques en terre créée : terres et 30 secteurs, à modifier (Retour arrière revient).", "Die Britischen Inseln als gemachte Welt: Land und 30 Sektoren zum Bearbeiten (Rücktaste geht zurück).", "Le isole britanniche come terra creata: terre e 30 settori da modificare (Backspace torna indietro).", "Las islas británicas como tierra creada: tierras y 30 sectores para editar (Retroceso vuelve)." } },
        { EdOpened, { "Opened in the editor: both sides are yours to order. H switches between them; the Escape menu turns the editor off.", "Ouvert dans l'éditeur : vous commandez les deux camps. H passe de l'un à l'autre ; le menu d'Échap désactive l'éditeur.", "Im Editor geöffnet: Sie befehligen beide Seiten. H wechselt zwischen ihnen; das Escape-Menü schaltet den Editor aus.", "Aperto nell'editor: comandi entrambi gli schieramenti. H passa dall'uno all'altro; il menu di Esc disattiva l'editor.", "Abierto en el editor: mandas a ambos bandos. H cambia entre ellos; el menú de Escape desactiva el editor." } },
        { MpVisitPausing, { "Asked the other player to pause: the sector's map opens once the match is paused.", "Pause demandée à l'autre joueur : la carte du secteur s'ouvre dès que la partie est en pause.", "Den anderen Spieler um eine Pause gebeten: Die Karte des Sektors öffnet sich, sobald das Spiel angehalten ist.", "Pausa chiesta all'altro giocatore: la mappa del settore si apre appena la partita è in pausa.", "Pausa pedida al otro jugador: el mapa del sector se abre en cuanto la partida esté en pausa." } },
        { MpVisitNoPause, { "Going into a sector needs the match paused, and this match has no pause.", "Entrer dans un secteur demande que la partie soit en pause, et cette partie n'a pas de pause.", "Um einen Sektor zu betreten, muss das Spiel angehalten sein, und dieses Spiel hat keine Pause.", "Per entrare in un settore la partita deve essere in pausa, e questa partita non ha la pausa.", "Entrar en un sector requiere la partida en pausa, y esta partida no tiene pausa." } },
        { MpAsksBox, { "The other player asks to %s.", "L'autre joueur demande de %s.", "Der andere Spieler möchte %s.", "L'altro giocatore chiede di %s.", "El otro jugador pide %s." } },
        { DesignedBy, { "Designed by %s", "Conçu par %s", "Entworfen von %s", "Ideato da %s", "Diseñado por %s" } },
        { AutoResolve, { "Auto Resolve Battle", "Résolution automatique", "Schlacht automatisch entscheiden", "Risolvi automaticamente", "Resolver automáticamente" } },
        { CdMusicVolume, { "CD Music Volume", "Volume de la musique CD", "CD-Musiklautstärke", "Volume musica CD", "Volumen de la música del CD" } },
        { SkipBriefings, { "Skip briefings", "Passer les briefings", "Einsatzbesprechungen überspringen", "Salta i briefing", "Omitir las sesiones informativas" } },
        { SkipBriefings + TipOffset, {
            "Goes straight from the war map into a battle and straight back afterwards, without the briefing and debriefing screens.",
            "Passe directement de la carte de guerre à la bataille et revient directement ensuite, sans les écrans de briefing et de débriefing.",
            "Wechselt direkt von der Kriegskarte in die Schlacht und danach direkt zurück, ohne Einsatz- und Nachbesprechung.",
            "Passa direttamente dalla mappa di guerra alla battaglia e poi torna subito indietro, senza le schermate di briefing e debriefing.",
            "Pasa directamente del mapa de guerra a la batalla y vuelve directamente después, sin las pantallas de información previa y posterior." } },
        { BridgesStayBroken, { "Bridges stay broken", "Les ponts restent détruits", "Brücken bleiben zerstört", "I ponti restano distrutti", "Los puentes siguen destruidos" } },
        { BridgesStayBroken + TipOffset, {
            "A destroyed bridge stays down until a construction vehicle in the sector, with nothing else to build, rebuilds it.",
            "Un pont détruit le reste jusqu'à ce qu'un véhicule de construction du secteur, sans autre travail, le reconstruise.",
            "Eine zerstörte Brücke bleibt zerstört, bis ein Baufahrzeug im Sektor ohne andere Arbeit sie wieder aufbaut.",
            "Un ponte distrutto resta tale finché un veicolo da costruzione del settore, senza altro lavoro, non lo ricostruisce.",
            "Un puente destruido sigue así hasta que un vehículo de construcción del sector, sin otro trabajo, lo reconstruye." } },
        { WarMapBuilding, { "Building from the war map", "Construire depuis la carte de guerre", "Bauen von der Kriegskarte", "Costruire dalla mappa di guerra", "Construir desde el mapa de guerra" } },
        { WarMapBuilding + TipOffset, {
            "A construction vehicle's buildings can be ordered from the war map's Build List: each goes on a free preset site in the sector.",
            "Les bâtiments d'un véhicule de construction peuvent être commandés depuis la liste de construction de la carte de guerre : chacun va sur un emplacement prévu libre du secteur.",
            "Die Gebäude eines Baufahrzeugs können aus der Bauliste der Kriegskarte bestellt werden: jedes kommt auf einen freien vorgesehenen Platz im Sektor.",
            "Gli edifici di un veicolo da costruzione si possono ordinare dalla lista di costruzione della mappa di guerra: ognuno va su un posto previsto libero del settore.",
            "Los edificios de un vehículo de construcción pueden encargarse desde la lista de construcción del mapa de guerra: cada uno va a un sitio previsto libre del sector." } },
        { NoFreeSite, { "No free preset slots available, they have to be placed manually.", "Aucun emplacement prévu libre : il faut les placer à la main.", "Keine freien vorgesehenen Plätze: Sie müssen von Hand platziert werden.", "Nessun posto previsto libero: vanno piazzati a mano.", "No hay sitios previstos libres: hay que colocarlos a mano." } },
        { SaveUnreadable, { "This campaign couldn't be read", "Impossible de lire cette campagne", "Dieser Feldzug konnte nicht gelesen werden", "Impossibile leggere questa campagna", "No se pudo leer esta campaña" } },
        { NextCampaigns, { "Next Campaigns", "Campagnes suivantes", "Weitere Feldzüge", "Campagne successive", "Campañas siguientes" } },
        { PreviousCampaigns, { "Previous Campaigns", "Campagnes précédentes", "Vorherige Feldzüge", "Campagne precedenti", "Campañas anteriores" } },
        { ModernGameplay, { "Modern Gameplay", "Jeu moderne", "Modernes Spiel", "Gioco moderno", "Juego moderno" } },
        { ModernGameplay + TipOffset, {
            "Changes to the rules of play: upgraded buildings in battle, unlimited building, control on bridges, bridges staying broken.",
            "Changements des règles : bâtiments améliorés au combat, construction illimitée, contrôle sur les ponts, ponts qui restent détruits.",
            "Geänderte Spielregeln: ausgebaute Gebäude im Kampf, unbegrenzter Bau, Kontrolle auf Brücken, zerstörte Brücken bleiben zerstört.",
            "Modifiche alle regole: edifici potenziati in battaglia, costruzione illimitata, controllo sui ponti, ponti che restano distrutti.",
            "Cambios en las reglas: edificios mejorados en batalla, construcción ilimitada, control en los puentes, puentes que siguen destruidos." } },
        { UnlimitedBuilding + TipOffset, {
            "Your factories and construction vehicles ignore the limits on how many of each thing a sector can hold.",
            "Vos usines et véhicules de construction ignorent la limite de chaque objet par secteur.",
            "Ihre Fabriken und Baufahrzeuge ignorieren die Höchstzahl jedes Objekts pro Sektor.",
            "Le tue fabbriche e i veicoli da costruzione ignorano il limite di ogni oggetto per settore.",
            "Tus fábricas y vehículos de construcción ignoran el límite de cada objeto por sector." } },
        { BridgesFireBack + TipOffset, {
            "Units crossing a bridge aim, return fire and take new orders, instead of waiting until they are off it.",
            "Les unités sur un pont visent, ripostent et reçoivent de nouveaux ordres sans attendre d'en être sorties.",
            "Einheiten auf einer Brücke zielen, erwidern das Feuer und nehmen neue Befehle an, statt zu warten.",
            "Le unità su un ponte mirano, rispondono al fuoco e accettano nuovi ordini senza aspettare.",
            "Las unidades sobre un puente apuntan, devuelven el fuego y aceptan órdenes nuevas sin esperar." } },
        { MenuScale + TipOffset, {
            "The size of the menus, up to what fits the screen: 200% doubles every pixel.",
            "La taille des menus, jusqu'à ce que permet l'écran : 200 % double chaque pixel.",
            "Die Größe der Menüs, bis sie den Bildschirm füllen: 200 % verdoppelt jedes Pixel.",
            "La dimensione dei menu, fin dove lo schermo lo permette: 200% raddoppia ogni pixel.",
            "El tamaño de los menús, hasta lo que cabe en la pantalla: 200 % duplica cada píxel." } },
    };

    // (update 347) the engine's own string for a game string (TEXT.ojd) some copies of the game lack: 0x534, the
    // Options menu's Credits, isn't in an older Italian TEXT.ojd (WoWRevived's own TEXT-IT.ojd has it, "Crediti");
    // 0 when there's none
    inline int GameFallback(int gameId)
    {
        switch (gameId)
        {
        case 0x534: return GmCredits;
        default: return 0;
        }
    }

    inline const char* Find(int id, Language language = English)
    {
        for (const Entry& e : Table) if (e.id == id) return e.text[language];
        return nullptr;
    }

    // UTF-8 (the texts above) to Latin-1 (TEXT.ojd's bytes). Every character above is in Latin-1.
    inline std::string Latin1(const char* utf8)
    {
        std::string out;
        for (const unsigned char* c = reinterpret_cast<const unsigned char*>(utf8); *c; c++)
        {
            if (*c < 0x80) out += char(*c);
            else if ((*c & 0xE0) == 0xC0 && c[1]) { out += char(((*c & 0x1F) << 6) | (c[1] & 0x3F)); c++; }
            else out += '?';
        }
        return out;
    }
}
