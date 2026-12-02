# (round 412, the owner: the original executable "needs the two custom dlls ... compile through the build process just
# for the windows installer and resources folder") WoWRevived's two DLLs for WoW_patched.exe, built as the Visual
# Studio projects beside them are (Release|Win32): 32-bit, the static runtime, __stdcall by default, each with its
# .def. Windows and MSVC only; the workflow's Windows job configures this with -A Win32 and copies both into
# WoWEngine/resources/original, which make_release.py packages for the Windows release only.
#   Smackw32.dll  the Smacker library replaced (the videos through Media Foundation), Smackw32/
#   _inmm.dll     winmm's stand-in (timers, CD audio as files, the registry kept in WoWRevived.ini), _inmm/
cmake_minimum_required(VERSION 3.21)
project(WoWRevivedPatches LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "WoWPatches builds with MSVC for 32-bit Windows only (cmake -A Win32)")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

function(wow_patch_dll target output source def)
    add_library(${target} SHARED ${source} ${def})
    set_target_properties(${target} PROPERTIES OUTPUT_NAME ${output} PREFIX "")
    target_compile_definitions(${target} PRIVATE WIN32 _WINDOWS _USRDLL WINMM_DRIVER9X_EXPORTS $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)
    target_compile_options(${target} PRIVATE /utf-8 /Gz /W3)
    target_link_libraries(${target} PRIVATE winmm)
endfunction()

wow_patch_dll(Smackw32 Smackw32 Smackw32/Smackw32.cpp Smackw32/Smackw32.def)
target_link_libraries(Smackw32 PRIVATE mfplay mfplat mfuuid strmiids mf gdiplus)

wow_patch_dll(inmm _inmm _inmm/winmm_driver9x.cpp _inmm/winmm_driver9x.def)
