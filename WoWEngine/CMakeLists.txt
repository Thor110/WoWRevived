cmake_minimum_required(VERSION 3.20)

# (update 288) A Mac build is universal: one program for Apple Silicon (arm64) and Intel Macs (x86_64). Set before
# project(), as CMake requires; -DCMAKE_OSX_ARCHITECTURES=arm64 (or x86_64) builds one of them alone.
if(CMAKE_HOST_APPLE AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "The Mac architectures built (both: a universal program)")
endif()

# The version, for the programs (Version.h) and the release (tools/make_release.py reads it from here).
# Change it only here.
project(WoWEngine VERSION 0.3.5 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(WOW_FETCH_SDL "Download and build SDL3 when it isn't installed" ON)
set(WOW_SDL_TAG "release-3.2.30" CACHE STRING "SDL3 release used when downloading")

# (update 287) Windows' headers without their min and max macros, which break std::min / std::max (IniStore.h
# includes windows.h; the Windows build of wowdump stopped on it)
if(WIN32)
    add_compile_definitions(NOMINMAX)
endif()
if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
    # (update 279, the network game, docs/NETWORK.md N0.8) floating-point sums kept as written: no contracting a
    # multiply and an add into one, so every build of the engine computes the battle alike
    # (/fp:precise alone: it contracts nothing since Visual Studio 2022, and /fp:contract- is an option some of its
    # compilers don't know, update 287)
    add_compile_options(/fp:precise)
    # (update 258) a Release build has its debug information too, in WoWEngine.pdb beside the program, which a
    # release ships: a crash's lines in WoWEngine.log then name the routines (main.cpp, LogStack). /Z7 keeps it in
    # the objects until the link (no shared .pdb for parallel compiles); /OPT:REF and /OPT:ICF keep the program as
    # small as without it.
    add_compile_options($<$<CONFIG:Release>:/Z7>)
    add_link_options($<$<CONFIG:Release>:/DEBUG> $<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    # (update 279, N0.8) the same: no fused multiply-add, the sums kept in the order written
    add_compile_options(-ffp-contract=off)
endif()

# --- core: file formats and game data, no SDL so the tools and the Sieve can use it on their own ---
add_library(wowcore STATIC
    src/core/Archive.cpp
    src/core/Ffuh.cpp
    src/core/GameFiles.cpp
    src/core/Palette.cpp
    src/core/Smacker.cpp
    src/core/Sprite.cpp
    src/core/TextOjd.cpp
    src/core/ObjOjd.cpp
    src/core/Research.cpp
    src/core/Skirmish.cpp
    src/warmap/Generate.cpp
    src/warmap/EarthPaint.cpp
    src/warmap/Graticule.cpp
    src/warmap/RealEarth.cpp
    src/warmap/SkirmishStart.cpp
    src/core/MadeIcon.cpp
    src/core/MenuLayout.cpp
    src/core/RideCamera.cpp
    src/core/PresetFile.cpp
    src/core/Tidy.cpp
    src/core/OriginalLimits.cpp
    src/core/SaveBlocks.cpp
    src/core/SaveSort.cpp
    src/core/StateBrowser.cpp
    src/warmap/Drawing.cpp
    src/warmap/DrawScript.cpp
    src/core/LandMaker.cpp
    src/core/MapRepairs.cpp
    src/core/LargerMinimaps.cpp
    src/core/Package.cpp
    src/core/ProcMap.cpp
    src/core/Fractal.cpp
    src/core/Hooks.cpp
    src/core/Font.cpp
    src/core/Vfs.cpp
    src/core/Bmp.cpp
    src/core/Export.cpp
    src/core/BuildList.cpp
    src/core/ShadeTable.cpp
    src/core/SaveGame.cpp
    src/core/SaveFile.cpp
    src/core/CivilWar.cpp
    src/core/CustomCampaign.cpp
    src/core/Wav.cpp
    src/core/Flac.cpp
    src/core/Repack.cpp
    third_party/stb_vorbis.c
    third_party/dr_mp3.c
    third_party/dr_flac.c
    src/core/WofMesh.cpp
    src/core/Raster3D.cpp
    src/core/IobMaker.cpp
    src/core/IobMesh.cpp
    third_party/cgltf.c
    src/core/Png.cpp
    src/core/Zip.cpp
    src/core/Ico.cpp
    src/core/TexturePack.cpp
    src/core/SoundTable.cpp
    src/core/Models.cpp
    src/core/Landscape.cpp
    src/core/TerrainView.cpp
    src/core/Scenery.cpp
    src/core/Railways.cpp
    src/core/Station.cpp
    src/core/IsoObject.cpp
    src/core/Bridge.cpp
    src/core/Deployment.cpp
    src/core/WofView.cpp
    src/core/AiTable.cpp
    src/core/AiOjd.cpp
    src/core/OjdFile.cpp
    src/game/Command.cpp
    src/game/Lockstep.cpp
    src/game/Match.cpp
    src/net/Socket.cpp
    src/net/Link.cpp
    src/net/Session.cpp
)
target_include_directories(wowcore PUBLIC src ${CMAKE_CURRENT_BINARY_DIR}/generated)
# (update 281) the network game's sockets: Winsock on Windows
if(WIN32)
    target_link_libraries(wowcore PUBLIC ws2_32)
endif()
# (round 650) core/LandMaker writes a map's patches on threads
find_package(Threads REQUIRED)
target_link_libraries(wowcore PUBLIC Threads::Threads)
# (update 248) the Ogg Vorbis decoder, Sean Barrett's public-domain stb_vorbis v1.22, as it comes; its warnings aren't ours
# (update 270) and dr_mp3 v0.7.4 (public domain or MIT-0) for a custom campaign's briefing narration, as it comes
# (update 363) and dr_flac v0.13.5 (public domain or MIT-0) for FLAC music, sounds and narration, as it comes
set_source_files_properties(third_party/stb_vorbis.c third_party/cgltf.c third_party/dr_mp3.c third_party/dr_flac.c PROPERTIES COMPILE_OPTIONS "$<IF:$<C_COMPILER_ID:MSVC>,/w,-w>")
# (update 316, docs/HOOKS.md) the update this build is: the number of its delivery (WoWEngine-update-NNN.zip), kept
# in its version manifest so saves, records and builds name it. (Round 418, the owner: the version chain kept in order:
# it's the round's number, raised with each zip, and tests/CoreTests.cpp checks it against docs/PATCHNOTES.md's newest
# entry and SIEVE-UPDATES.md's newest row, so the three can't drift apart again; it had stood at 370 since round 370.)
set(WOWENGINE_UPDATE 652)
configure_file(src/Version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/Version.h @ONLY)

# --- installer: copies the game from the discs or their images and rips the music (no SDL) ---
add_library(wowinstall STATIC
    src/install/Disc.cpp
    src/install/DriveAudio.cpp
    src/install/Iso9660.cpp
    src/install/Installer.cpp
    src/install/Shrink.cpp
)
target_link_libraries(wowinstall PUBLIC wowcore)
# IniStore.h (shared with the patch DLLs): the installer writes the install's language into WoWRevived.ini
target_include_directories(wowinstall PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../WoWPatches/Common)
# The unit tests (tests/, `ctest`): the file formats, the save's round trip, the war map's rules and tables, and
# WoWRevived.ini, on data made in the tests; no game files and no SDL. On unless -DWOW_BUILD_TESTS=OFF; not in a
# release. The workflow (.github/workflows/wowengine.yml) runs them on Windows, Linux and macOS.
option(WOW_BUILD_TESTS "Build the unit tests (wowtests, run by ctest)" ON)
if(WOW_BUILD_TESTS)
    enable_testing()
    add_executable(wowtests
        tests/TestMain.cpp
        tests/CoreTests.cpp
        tests/SaveTests.cpp
        tests/WarMapTests.cpp
        tests/NetTests.cpp
        tests/IniTests.cpp
        tests/TextureTests.cpp
        tests/SkirmishTests.cpp
        tests/HooksTests.cpp
    )
    target_link_libraries(wowtests PRIVATE wowcore wowinstall)     # (round 558: the install's playlist)
    target_include_directories(wowtests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/../WoWPatches/Common)
    target_compile_definitions(wowtests PRIVATE WOWENGINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME unit COMMAND wowtests)
endif()
# The two command line tools are for working on the engine, not for players: they aren't built unless asked for
# (cmake -DWOW_BUILD_TOOLS=ON) and aren't in a release.
#   wowinstall-cli: WoWLauncher's install from the discs, as a command with its steps printed
#   wowdump:        lists and extracts the archives, prints the tables and saves, renders sprites and models
option(WOW_BUILD_TOOLS "Build the developer command line tools (wowdump, wowinstall-cli)" OFF)
# macOS: the programs as .app bundles, or (OFF) as plain programs in one folder with their files beside them, as on
# Windows and Linux. A release is the folder (tools/make_release.py, the GitHub workflow): inside a bundle the
# programs look for what's beside them in the bundle's Contents/Resources (SDL_GetBasePath).
option(WOW_MACOS_BUNDLE "Build the macOS programs as .app bundles" ON)
if(WOW_BUILD_TOOLS)
    add_executable(wowinstall-cli tools/WoWInstall.cpp)
    target_link_libraries(wowinstall-cli PRIVATE wowinstall)
    add_executable(wowdump tools/wowdump.cpp)
    target_link_libraries(wowdump PRIVATE wowcore)
    if(WIN32)
        target_sources(wowdump PRIVATE resources/wowrelay.rc)   # (round 365) WoWViewer's icon, as wowrelay's
    endif()
    target_include_directories(wowdump PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../WoWPatches/Common)   # IniStore.h, for --default-ini
endif()

# --- wowrelay: the network game's relay server (update 281; docs/NETWORK.md, README-RELAY.txt): no SDL ---
add_executable(wowrelay src/relay/main.cpp)
target_link_libraries(wowrelay PRIVATE wowcore)
if(WIN32)
    target_sources(wowrelay PRIVATE resources/wowrelay.rc)   # (round 360) WoWViewer's icon, from the game's files
endif()

# --- the engine itself ---
find_package(SDL3 CONFIG QUIET)
if(NOT SDL3_FOUND AND WOW_FETCH_SDL)
    include(FetchContent)
    message(STATUS "SDL3 not found, downloading ${WOW_SDL_TAG}")
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG ${WOW_SDL_TAG}
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(SDL3)
endif()

if(TARGET SDL3::SDL3)
    add_executable(WoWEngine WIN32 MACOSX_BUNDLE
        src/main.cpp
        src/platform/Video.cpp
        src/platform/Music.cpp
        src/platform/Narration.cpp
        src/platform/Sound.cpp
        src/platform/Discord.cpp
        src/frontend/ResearchScreen.cpp
        src/frontend/Resources.cpp
        src/frontend/Canvas.cpp
        src/frontend/Settings.cpp
        src/frontend/Screen.cpp
        src/frontend/Menu.cpp
        src/frontend/CdPlayer.cpp
        src/frontend/Briefing.cpp
        src/frontend/Credits.cpp
        src/frontend/FrontEnd.cpp
        src/frontend/Multiplayer.cpp
        src/frontend/Skirmish.cpp
        src/frontend/Editor.cpp
        src/frontend/AiEditor.cpp
        src/frontend/StateScreen.cpp
        src/frontend/OjdEditors.cpp
        src/frontend/MovieScreen.cpp
        src/frontend/Splash.cpp
        src/platform/Movie.cpp
        src/battlemap/BattleMap.cpp
        src/battlemap/Driving.cpp
        src/battlemap/Routes.cpp
        src/battlemap/Walk.cpp
        src/frontend/Colours.cpp
        src/frontend/TextColours.cpp
        src/frontend/MadeIcons.cpp
        src/frontend/Keys.cpp
        src/frontend/SidesPreview.cpp
        src/frontend/ReskinDump.cpp
        src/frontend/Mods.cpp
        src/frontend/MenuFile.cpp
        src/frontend/DemoMenu.cpp
        src/frontend/Earth.cpp
        src/frontend/Presets.cpp
        src/frontend/StateSpaceView.cpp
        src/frontend/EarthEditor.cpp
        src/battlemap/Combat.cpp
        src/battlemap/Weapons.cpp
    src/battlemap/Effects.cpp
    src/battlemap/Carrying.cpp
    src/battlemap/Reinforcements.cpp
    src/battlemap/Sinking.cpp
    src/battlemap/BattleAi.cpp
    src/battlemap/Fog.cpp
    src/battlemap/Building.cpp
    src/battlemap/Orders.cpp
    src/battlemap/Textures.cpp
    src/battlemap/Fences.cpp
        src/warmap/WarMap.cpp
        src/warmap/Production.cpp
        src/warmap/BuildWindow.cpp
        src/warmap/WarMapOrders.cpp
        src/warmap/WarMapAi.cpp
        src/warmap/Skirmish.cpp
    )
    if(WIN32)
        # WoWRevived's .mp4 movies through Media Foundation
        target_sources(WoWEngine PRIVATE src/platform/Mp4Movie.cpp)
        target_link_libraries(WoWEngine PRIVATE mfplat mfreadwrite mfuuid ole32)
    else()
        # (update 249) and elsewhere through the ffmpeg program, where it's installed (nothing linked)
        target_sources(WoWEngine PRIVATE src/platform/FfmpegMovie.cpp)
    endif()
    # IniStore.h is shared with the patch DLLs so the engine reads the same WoWRevived.ini
    target_include_directories(WoWEngine PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../WoWPatches/Common)
    target_link_libraries(WoWEngine PRIVATE wowcore SDL3::SDL3)
    # a build run where it was made finds the engine's loose files (dat, maps) in the source folder
    target_compile_definitions(WoWEngine PRIVATE WOWENGINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(WIN32)
        # the programs' icon (the game's own, as WoWLauncher's C# build has it)
        target_sources(WoWEngine PRIVATE resources/WoWEngine.rc)
    endif()

    # WoWLauncher: installs the game from the discs, then starts it as the Human or Martian side
    add_executable(WoWLauncher WIN32 MACOSX_BUNDLE
        src/launcher/main.cpp
        src/launcher/OriginalOptions.cpp
        src/launcher/Ui.cpp
        src/platform/Video.cpp
    )
    target_link_libraries(WoWLauncher PRIVATE wowinstall SDL3::SDL3)
    if(WIN32)
        target_sources(WoWLauncher PRIVATE resources/WoWEngine.rc)
    endif()
    # a build run where it was made finds the updated text in the source's resources folder
    target_compile_definitions(WoWLauncher PRIVATE WOWENGINE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    # the launcher's picture, next to the programs
    add_custom_command(TARGET WoWLauncher POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/resources/launcher.bmp $<TARGET_FILE_DIR:WoWLauncher>/launcher.bmp)
    add_custom_command(TARGET WoWLauncher POST_BUILD    # (round 434) the interface icons by role
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/resources/UI-ICONS.txt $<TARGET_FILE_DIR:WoWLauncher>/UI-ICONS.txt)
    add_custom_command(TARGET WoWLauncher POST_BUILD    # (round 430) the HD movies' links, beside the launcher
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/resources/HD-MOVIES.txt $<TARGET_FILE_DIR:WoWLauncher>/HD-MOVIES.txt)
    if(WIN32)
        # keep SDL3.dll next to the exe
        add_custom_command(TARGET WoWEngine POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:WoWEngine>)
        # WoWRevived's updated TEXT.ojd for each language, in "resources" beside the programs: WoWLauncher copies
        # the install's language's in as the game's TEXT.ojd (src/install/Installer.cpp)
        foreach(text_language EN FR DE IT ES)
            if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/resources/TEXT-${text_language}.ojd)
                add_custom_command(TARGET WoWLauncher POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/resources/TEXT-${text_language}.ojd $<TARGET_FILE_DIR:WoWLauncher>/resources/TEXT-${text_language}.ojd)
            endif()
        endforeach()
        # (update 265) WoWRevived's manuals, which the install puts in the main folder (the playlist written by the
        # install itself since round 558)
        foreach(extra wotw-man-english-v1.pdf wotw-man-german-v1.pdf wotw-man-spanish-v1.pdf)
            if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/resources/${extra})
                add_custom_command(TARGET WoWLauncher POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/resources/${extra} $<TARGET_FILE_DIR:WoWLauncher>/resources/${extra})
            endif()
        endforeach()
        # Discord's rich presence (src/platform/Discord.cpp): discord-rpc.dll and its licence next to the exe. The
        # DLL has to be built for the same processor as the engine (x64 for the x64 presets), or it won't load.
        if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/resources/discord-rpc.dll)
            add_custom_command(TARGET WoWEngine POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/resources/discord-rpc.dll $<TARGET_FILE_DIR:WoWEngine>/discord-rpc.dll
                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/resources/discord-rpc-LICENSE.txt $<TARGET_FILE_DIR:WoWEngine>/discord-rpc-LICENSE.txt)
        endif()
    endif()
    if(NOT WIN32)
        # a release (tools/make_release.py) has the SDL3 library beside the programs, so they look for it in their own
        # folder ($ORIGIN, @loader_path on macOS); BUILD_RPATH_USE_ORIGIN keeps the build's own path to _deps relative,
        # so a build folder that is moved still works (update 234: the release found SDL3 only in the folder it was
        # built in)
        if(APPLE)
            set(wow_origin "@loader_path")
        else()
            set(wow_origin "\$ORIGIN")
        endif()
        set_target_properties(WoWEngine WoWLauncher PROPERTIES BUILD_RPATH_USE_ORIGIN ON BUILD_RPATH "${wow_origin}")
    endif()
    if(APPLE AND NOT WOW_MACOS_BUNDLE)
        set_target_properties(WoWEngine WoWLauncher PROPERTIES MACOSX_BUNDLE OFF)
    endif()
else()
    message(WARNING "SDL3 not available: only the libraries (and the tools, with WOW_BUILD_TOOLS) will be built")
endif()
