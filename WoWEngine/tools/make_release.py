#!/usr/bin/env python3
"""Makes a WoWEngine release: out/WoWEngine-v<version>/ and out/WoWEngine-v<version>.zip.

    python make_release.py [--build] [--debug] [--build-dir DIR] [--seven-zip]
    python make_release.py --notes

Beside the release (round 446, the owner: "have the make release also generate the patch notes for discord and
steam"): out/store-notes/ (outside the release's own folder, so never in the players' zips), the player's release notes (docs/RELEASE-NOTES.md) as Discord messages
(Markdown, each under Discord's 2,000 characters, DISCORD.md) and as a Steam announcement (Steam's BBCode,
STEAM.txt), with the full list of changes linked. --notes makes only those.

The version comes from project(WoWEngine VERSION ...) in CMakeLists.txt, the one place it is set.
The programs come from the Release build in out/build/x64-Release (out/build/release on Linux and macOS),
the folder Visual Studio's x64-Release preset builds into. If that build isn't there, or with --build, the
script builds it first with the CMake presets; on Windows that needs CMake and the Visual Studio compiler
on the PATH (Visual Studio's "x64 Native Tools Command Prompt"), otherwise build x64-Release in Visual Studio
and run this again.

  --build       build (or rebuild) before packaging
  --debug       package the Debug build instead (x64-Debug / debug)
  --build-dir   package the programs from this folder instead
  --seven-zip   also make a .7z with 7-Zip (7z or 7z.exe on the PATH, or in Program Files)
  --notes       make only the Discord and Steam notes
"""
import argparse, os, re, shutil, subprocess, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent      # the WoWEngine folder
REPO = ROOT.parent                                 # the WoWRevived repository, for its LICENSE
WINDOWS = os.name == 'nt'
MACOS = sys.platform == 'darwin'
EXE = '.exe' if WINDOWS else ''


def version():
    text = (ROOT / 'CMakeLists.txt').read_text(encoding='utf-8')
    match = re.search(r'project\s*\(\s*WoWEngine\s+VERSION\s+([0-9.]+)', text)
    if not match:
        sys.exit('Couldn\'t find "project(WoWEngine VERSION x.y.z" in CMakeLists.txt')
    return match.group(1)


def run(args):
    print('>', ' '.join(args))
    subprocess.run(args, cwd=ROOT, check=True)


def build(preset):
    if not shutil.which('cmake'):
        sys.exit('CMake isn\'t on the PATH. Build the ' + preset + ' configuration in Visual Studio (open the WoWEngine '
                 'folder, pick ' + preset + ', Build All), or run this from the "x64 Native Tools Command Prompt".')
    run(['cmake', '--preset', preset] + (['-DWOW_MACOS_BUNDLE=OFF'] if MACOS else []))
    run(['cmake', '--build', '--preset', preset])


ORIGINAL_DLLS = ('Smackw32.dll', '_inmm.dll')


def find_cmake():
    """(round 559) CMake: on the PATH, else the one Visual Studio installs with its C++ tools (found through vswhere,
    then the usual folders), else CMake's own installer's folder. Visual Studio's generator, which the original game's
    DLLs are built with, finds the compiler by itself, so no Native Tools prompt is needed for them."""
    found = shutil.which('cmake')
    if found:
        return found
    if not WINDOWS:
        return None
    tail = Path('Common7') / 'IDE' / 'CommonExtensions' / 'Microsoft' / 'CMake' / 'CMake' / 'bin' / 'cmake.exe'
    installs = []
    vswhere = Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)')) / 'Microsoft Visual Studio' / 'Installer' / 'vswhere.exe'
    if vswhere.exists():
        try:
            out = subprocess.run([str(vswhere), '-all', '-prerelease', '-products', '*', '-property', 'installationPath'],
                                 capture_output=True, text=True, check=False).stdout
            installs += [Path(line.strip()) for line in out.splitlines() if line.strip()]
        except OSError:
            pass
    for folder in (os.environ.get('ProgramFiles', ''), os.environ.get('ProgramFiles(x86)', '')):
        if folder:
            installs += sorted((Path(folder) / 'Microsoft Visual Studio').glob('*/*'), reverse=True)
    for install in installs:
        if (install / tail).exists():
            return str(install / tail)
    for folder in (os.environ.get('ProgramFiles', ''), os.environ.get('ProgramFiles(x86)', '')):
        if folder and (Path(folder) / 'CMake' / 'bin' / 'cmake.exe').exists():
            return str(Path(folder) / 'CMake' / 'bin' / 'cmake.exe')
    return None


def original_dlls():
    """(round 558) WoWRevived's Smackw32.dll and _inmm.dll for the release's resources/original: those already there
    (the workflow builds them in), else built from ../WoWPatches with CMake as 32-bit Windows DLLs (Visual Studio's
    generator, -A Win32) into out/build/patches. Exits naming what's missing when they can't be made."""
    there = ROOT / 'resources' / 'original'
    if all((there / name).exists() for name in ORIGINAL_DLLS):
        return {}       # (copied with the folder already)
    patches = REPO / 'WoWPatches'
    build_dir = ROOT / 'out' / 'build' / 'patches'
    cmake = find_cmake()
    if not cmake:
        sys.exit('CMake wasn\'t found (on the PATH, or with Visual Studio\'s C++ tools), so the original game\'s DLLs ('
                 + ', '.join(ORIGINAL_DLLS) + ') can\'t be built from WoWPatches. Install Visual Studio\'s "Desktop '
                 'development with C++" (it brings CMake), or build WoWPatches (Release, Win32) and put the two DLLs in '
                 'WoWEngine/resources/original.')
    env = dict(os.environ)
    env.pop('CMAKE_GENERATOR', None)     # (the Visual Studio generator, which takes -A Win32; not a preset's Ninja)
    print('> building WoWPatches (32-bit) for the original game\'s DLLs')
    print('  with', cmake)
    subprocess.run([cmake, '-S', str(patches), '-B', str(build_dir), '-A', 'Win32'], cwd=ROOT, check=True, env=env)
    subprocess.run([cmake, '--build', str(build_dir), '--config', 'Release'], cwd=ROOT, check=True, env=env)
    made = {name: build_dir / 'Release' / name for name in ORIGINAL_DLLS}
    missing = [name for name, path in made.items() if not path.exists()]
    if missing:
        sys.exit('WoWPatches built, but without ' + ', '.join(missing) + ' (looked in ' + str(build_dir / 'Release') + ')')
    return made


def find_seven_zip():
    for name in ('7z', '7z.exe', '7za'):
        if shutil.which(name):
            return shutil.which(name)
    for folder in (os.environ.get('ProgramFiles', ''), os.environ.get('ProgramFiles(x86)', '')):
        candidate = Path(folder) / '7-Zip' / '7z.exe'
        if folder and candidate.exists():
            return str(candidate)
    return None


def note_blocks(text):
    """The release notes' Markdown as blocks: ('h', level, text), ('li', text), ('ol', number, text), ('p', text);
    the hard-wrapped lines joined back into one."""
    blocks = []
    for line in text.splitlines():
        if not line.strip():
            blocks.append(('gap',))
            continue
        h = re.match(r'^(#+)\s+(.*)', line)
        li = re.match(r'^\s*[-*]\s+(.*)', line)
        ol = re.match(r'^\s*(\d+)\.\s+(.*)', line)
        if h:
            blocks.append(('h', len(h.group(1)), h.group(2).strip()))
        elif li:
            blocks.append(('li', li.group(1).strip()))
        elif ol:
            blocks.append(('ol', ol.group(1), ol.group(2).strip()))
        elif blocks and blocks[-1][0] in ('li', 'ol', 'p'):
            last = blocks[-1]
            blocks[-1] = last[:-1] + (last[-1] + ' ' + line.strip(),)
        else:
            blocks.append(('p', line.strip()))
    return blocks


def discord_notes(text, ver):
    """Discord: Markdown it shows (headers, bold, lists), links in <> so they don't unfold into previews, and the
    whole cut into messages of at most 2,000 characters, each a whole block."""
    url = re.compile(r'(?<!<)(https?://[^\s)<>]+?)(?=[,.;:]?(?:\s|\)|$))')
    lines = []
    for b in note_blocks(text):
        if b[0] == 'gap':
            if lines and lines[-1] != '':
                lines.append('')
            continue
        body = url.sub(r'<\1>', b[-1])
        if b[0] == 'h':
            lines.append(('# ' if b[1] == 1 else '## ') + body)
        elif b[0] == 'li':
            lines.append('- ' + body)
        elif b[0] == 'ol':
            lines.append(f'{b[1]}. ' + body)
        else:
            lines.append(body)
    messages, current = [], ''
    for line in lines:
        piece = line + '\n'
        if len(current) + len(piece) > 1900 and current.strip():
            messages.append(current.strip())
            current = ''
        current += piece
    if current.strip():
        messages.append(current.strip())
    out = [f'WoW Engine v{ver}: Discord, {len(messages)} message(s); post each block between the lines as one message.', '']
    for i, m in enumerate(messages, 1):
        out += [f'----- message {i} of {len(messages)} ({len(m)} characters) -----', m, '']
    return '\n'.join(out)


def steam_notes(text):
    """Steam: its BBCode ([h1], [h2], [b], [i], [list] and [olist] of [*], [url])."""
    def inline(t):
        t = re.sub(r'\[([^\]]+)\]\((https?://[^)]+)\)', r'[url=\2]\1[/url]', t)
        t = re.sub(r'(?<![=\]])(https?://[^\s)\[]+?)(?=[,.;:]?(?:\s|\)|$))', r'[url]\1[/url]', t)
        t = re.sub(r'\*\*(.+?)\*\*', r'[b]\1[/b]', t)
        t = re.sub(r'(?<![*\w])\*(?!\s)(.+?)(?<!\s)\*(?![*\w])', r'[i]\1[/i]', t)
        return t
    out, open_list = [], None
    def close():
        nonlocal open_list
        if open_list:
            out.append('[/list]' if open_list == 'li' else '[/olist]')
            open_list = None
    for b in note_blocks(text):
        if b[0] in ('li', 'ol'):
            if open_list != b[0]:
                close()
                out.append('[list]' if b[0] == 'li' else '[olist]')
                open_list = b[0]
            out.append('[*]' + inline(b[-1]))
            continue
        close()
        if b[0] == 'gap':
            if out and out[-1] != '':
                out.append('')
        elif b[0] == 'h':
            out.append(f'[h{min(b[1], 3)}]' + inline(b[2]) + f'[/h{min(b[1], 3)}]')
        else:
            out.append(inline(b[-1]))
    close()
    return '\n'.join(out).strip() + '\n'


def store_notes(ver):
    """out/store-notes/: DISCORD.md and STEAM.txt from docs/RELEASE-NOTES.md (the workflow keeps it as the
    store-notes artifact)."""
    source = ROOT / 'docs' / 'RELEASE-NOTES.md'
    if not source.exists():
        print('No docs/RELEASE-NOTES.md, so no Discord or Steam notes')
        return
    text = source.read_text(encoding='utf-8')
    folder = ROOT / 'out' / 'store-notes'
    folder.mkdir(parents=True, exist_ok=True)
    (folder / 'DISCORD.md').write_text(discord_notes(text, ver), encoding='utf-8')
    (folder / 'STEAM.txt').write_text(steam_notes(text), encoding='utf-8')
    print(f'Made {folder} (DISCORD.md, STEAM.txt)')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--build', action='store_true')
    parser.add_argument('--debug', action='store_true')
    parser.add_argument('--build-dir')
    parser.add_argument('--seven-zip', action='store_true')
    parser.add_argument('--notes', action='store_true')
    args = parser.parse_args()

    ver = version()
    if args.notes:
        store_notes(ver)
        return
    preset = ('x64-Debug' if args.debug else 'x64-Release') if WINDOWS else ('debug' if args.debug else 'release')
    build_dir = Path(args.build_dir) if args.build_dir else ROOT / 'out' / 'build' / preset
    print(f'WoWEngine v{ver}, {preset} build in {build_dir}')

    if MACOS and (build_dir / 'WoWEngine.app').exists() and not (build_dir / 'WoWEngine').exists():
        sys.exit('The build has the programs as .app bundles; a release is the plain programs in one folder. Configure '
                 'with -DWOW_MACOS_BUNDLE=OFF (cmake --preset release -DWOW_MACOS_BUNDLE=OFF), build, and run this again.')
    if args.build or not (build_dir / ('WoWEngine' + EXE)).exists():
        if args.build_dir:
            sys.exit(f'There\'s no WoWEngine{EXE} in {build_dir}')
        build(preset)

    name = f'WoWEngine-v{ver}' + ('-debug' if args.debug else '')
    out = ROOT / 'out' / name
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)

    files = [
        (build_dir / ('WoWEngine' + EXE), True),
        (build_dir / ('WoWLauncher' + EXE), True),
        # (update 281) the network game's relay server, for anyone who runs one (README-RELAY.txt)
        (build_dir / ('wowrelay' + EXE), False),
        (build_dir / 'launcher.bmp', True),
        (ROOT / 'README.md', True),
        # (round 418, the owner: "make version ship with patch notes") every update's notes, newest first, each headed by
        # its zip, round and version, so the release says what it is and what came before it
        (ROOT / 'docs' / 'PATCHNOTES.md', True),
        # the players' and modders' guides (update 247): plain text, beside the programs
        (ROOT / 'readme' / 'README-OVERRIDE.txt', True),
        (ROOT / 'readme' / 'README-CUSTOM-CAMPAIGNS.txt', True),
        (ROOT / 'readme' / 'README-MULTIPLAYER.txt', True),   # (update 282) playing a network match
        (ROOT / 'readme' / 'README-SKIRMISH.txt', True),      # (update 309) skirmishes, seeds and replays
        (ROOT / 'readme' / 'README-WALKABOUT.txt', True),     # (update 326) walking about the battle map
        (ROOT / 'readme' / 'README-FAQ.txt', True),           # (update 330) questions and answers
        (ROOT / 'readme' / 'README-RELAY.txt', True),
        (ROOT / 'readme' / 'README-TEXTURE-PACKS.txt', True),
        (ROOT / 'readme' / 'README-SOUNDS.txt', True),
        (ROOT / 'readme' / 'README-MODS.txt', True),          # (round 366) the Mods folder and menu
        # (round 381) no WoWRevived.default.ini: the launcher and the game each write the documented WoWRevived.ini
        # (every setting, its description and default) when it's missing, and add new settings to it
        (ROOT / 'readme' / 'THIRD-PARTY.txt', True),          # the licences of SDL3, stb_vorbis and cgltf
        # (round 419, the owner: every guide to customising the game) WoWRevived's own: the original engine's limits and the
        # language packs, listed with the others on the launcher's Guides page
        (REPO / 'ENGINE_LIMITS.md', False),
        (REPO / 'LANGUAGE-PACK-TUTORIAL.md', False),
        (REPO / 'LICENSE', False),
    ]
    if MACOS:
        files.append((ROOT / 'readme' / 'README-MACOS.txt', True))   # opening unsigned programs, ffmpeg
    if WINDOWS:
        # the programs' debug information (update 258): a crash's lines in WoWEngine.log name the routines with it
        files.append((build_dir / 'WoWEngine.pdb', False))
        files.append((build_dir / 'WoWLauncher.pdb', False))
        files.append((build_dir / ('SDL3d.dll' if args.debug else 'SDL3.dll'), False))
        files.append((build_dir / 'SDL3.dll', False))
    if WINDOWS:
        # Discord's rich presence: the DLL and its licence (from the build folder, where the build puts them, or
        # straight from resources)
        for extra in ('discord-rpc.dll', 'discord-rpc-LICENSE.txt'):
            files.append((build_dir / extra if (build_dir / extra).exists() else ROOT / 'resources' / extra, False))
    else:
        # SDL3 built by the project sits in _deps; an installed SDL3 is found by the system instead
        for lib in sorted((build_dir / '_deps').glob('sdl3-build/libSDL3.so*')) + sorted((build_dir / '_deps').glob('sdl3-build/libSDL3*.dylib')):
            files.append((lib, False))

    # (round 399, the owner: "package it in resources but keep it only for the windows version") WoWRevived's patched
    # original executable, and any of its DLLs put beside it, in resources/original: the Windows launcher's Options
    # can start the original game with it (copied into the game's folder the first time)
    if WINDOWS:
        for source in sorted((ROOT / 'resources' / 'original').glob('*')):
            (out / 'resources' / 'original').mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, out / 'resources' / 'original' / source.name)
            print('  resources/original/' + source.name)
        # (round 558, the owner: "I am also still not seeing smackw32 or _inmm in my locally installed version and
        # packaged out/0.3.4 build") the two DLLs WoW_patched.exe needs, built here from WoWPatches (32-bit, as the
        # workflow does) when resources/original doesn't have them already; a release without them can't start the
        # original game, so it isn't made
        if (ROOT / 'resources' / 'original' / 'WoW_patched.exe').exists():
            # (round 562, the owner: the zip came out as _inmm.dll.zip, its folder _inmm.dll: this loop's name was the
            # release's own, left as the last DLL's) its own names, the release's name kept
            for dll, path in original_dlls().items():
                shutil.copy2(path, out / 'resources' / 'original' / dll)
                print('  resources/original/' + dll + ' (built from WoWPatches)')

    # (round 381, the owner) a WoWInstaller shortcut beside the programs for each system, so it's plain where to
    # begin: it starts WoWLauncher, which installs the game from the discs and then takes the shortcut away
    if WINDOWS:
        (out / 'WoWInstaller.cmd').write_bytes(b'@echo off\r\nrem Installs the game from its discs (WoWLauncher), then this file goes.\r\nstart "" "%~dp0WoWLauncher.exe"\r\n')
    else:
        shortcut = out / ('WoWInstaller.command' if MACOS else 'WoWInstaller.sh')
        shortcut.write_bytes(b'#!/bin/sh\n# Installs the game from its discs (WoWLauncher), then this file goes.\ncd "$(dirname "$0")" && exec ./WoWLauncher "$@"\n')
        shortcut.chmod(0o755)
    print('  WoWInstaller shortcut')
    # (round 384, the owner) a shortcut for each side, kept after the install: WoWEngine started as the Humans or the
    # Martians straight away, the same as WoWLauncher's two buttons (H on the main menu switches sides too)
    for side, flag in (('Human', '--human'), ('Martian', '--martian')):
        if WINDOWS:
            (out / f'WoW {side} Game.cmd').write_bytes(
                f'@echo off\r\nrem Starts WoW Engine as the {side}s.\r\nstart "" "%~dp0WoWEngine.exe" {flag}\r\n'.encode())
        else:
            shortcut = out / (f'WoW {side} Game.command' if MACOS else f'WoW {side} Game.sh')
            shortcut.write_bytes(f'#!/bin/sh\n# Starts WoW Engine as the {side}s.\ncd "$(dirname "$0")" && exec ./WoWEngine {flag} "$@"\n'.encode())
            shortcut.chmod(0o755)
    print('  WoW Human Game and WoW Martian Game shortcuts')
    # (round 405, TASKLIST Q10) on Linux a .desktop launcher beside the programs: double-clicked in a file manager it
    # starts WoWLauncher from its own folder (%k, the .desktop file's path), so it works wherever the release is put
    if not WINDOWS and not MACOS:
        desktop = out / 'WoWEngine.desktop'
        desktop.write_bytes(('[Desktop Entry]\nType=Application\nName=WoW Engine\n'
                             'Comment=Jeff Wayne\'s The War of the Worlds, rebuilt\n'
                             'Exec=sh -c \'cd "$(dirname "%k")" && exec ./WoWLauncher\'\n'
                             'Terminal=false\nCategories=Game;StrategyGame;\n').encode())
        desktop.chmod(0o755)
        print('  WoWEngine.desktop')

    missing = []
    for path, required in files:
        if path.exists():
            if path.is_symlink():
                target = out / path.name
                target.symlink_to(os.readlink(path))
            else:
                shutil.copy2(path, out / path.name)
            print('  ' + path.name)
        elif required:
            missing.append(str(path))
    if missing:
        sys.exit('Missing from the build: ' + ', '.join(missing))

    # WoWRevived's updated TEXT.ojd for each language, in "resources": WoWLauncher copies the one for the discs'
    # language in as the game's TEXT.ojd
    (out / 'resources').mkdir(exist_ok=True)
    for code in ('EN', 'FR', 'DE', 'IT', 'ES'):
        source = ROOT / 'resources' / f'TEXT-{code}.ojd'
        if source.exists():
            shutil.copy2(source, out / 'resources' / source.name)
            print('  resources/' + source.name)
    # (update 265) WoWRevived's playlist and English manual: the install puts them in the main folder
    # (round 430) the HD movies' links, beside the launcher that reads them
    # (round 434) the interface icons by role, for the launcher and the game to read (not read yet, round 593; docs/ARTWORK.md)
    if (ROOT / 'resources' / 'UI-ICONS.txt').exists():
        shutil.copy2(ROOT / 'resources' / 'UI-ICONS.txt', out / 'UI-ICONS.txt')
        print('  UI-ICONS.txt')
    if (ROOT / 'resources' / 'HD-MOVIES.txt').exists():
        shutil.copy2(ROOT / 'resources' / 'HD-MOVIES.txt', out / 'HD-MOVIES.txt')
        print('  HD-MOVIES.txt')
    # (round 455) the example drawing scripts, in the main folder's Multiverse\\Scripts where the drawing finds them
    for source in sorted((ROOT / 'resources' / 'Multiverse' / 'Scripts').glob('*.txt')):
        (out / 'Multiverse' / 'Scripts').mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, out / 'Multiverse' / 'Scripts' / source.name)
        print('  Multiverse/Scripts/' + source.name)
    # (round 580) the seed lines to try things with (carrying as each side), in Multiverse\\Seeds where the seed book finds them
    for source in sorted((ROOT / 'resources' / 'Multiverse' / 'Seeds').glob('*.txt')):
        (out / 'Multiverse' / 'Seeds').mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, out / 'Multiverse' / 'Seeds' / source.name)
        print('  Multiverse/Seeds/' + source.name)
    # (round 559) the example menu layouts (WoWEngine.ini), in the main folder's Menus: copied in as WoWEngine.ini
    for source in sorted((ROOT / 'resources' / 'Menus').glob('*')):
        if source.suffix.lower() in ('.ini', '.txt'):
            (out / 'Menus').mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, out / 'Menus' / source.name)
            print('  Menus/' + source.name)
    # (round 589, V034-PLAN.md 7.7) the preset files (the Modern game), in the main folder's Presets
    for source in sorted((ROOT / 'resources' / 'Presets').glob('*.txt')):
        (out / 'Presets').mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, out / 'Presets' / source.name)
        print('  Presets/' + source.name)
    # (round 558) the playlist no longer shipped: the install writes it (src/install/Installer.cpp, WritePlaylist)
    for extra in ('wotw-man-english-v1.pdf', 'wotw-man-german-v1.pdf', 'wotw-man-spanish-v1.pdf'):
        source = ROOT / 'resources' / extra
        if source.exists():
            shutil.copy2(source, out / 'resources' / extra)
            print('  resources/' + extra)

    # the engine's loose files: into DAT and MAPS of the release folder, which is where the game is then installed
    # (WoWLauncher adds the game's own files beside them), so they are read as the game's loose files are
    for source, target in (('dat', 'DAT'), ('maps', 'MAPS'), ('sfx', 'SFX'), ('vox', 'VOX')):
        if (ROOT / source).is_dir():
            shutil.copytree(ROOT / source, out / target, dirs_exist_ok=True)
            print('  ' + target + '/')

    # the custom campaigns' examples (docs/CUSTOM.md, update 247): Campaigns in the main folder, beside Human.000
    if (ROOT / 'Campaigns').is_dir():
        shutil.copytree(ROOT / 'Campaigns', out / 'Campaigns', dirs_exist_ok=True)
    # (round 414) the player icons' presets (Colours, Your icon), in the main folder's Icons
    if (ROOT / 'Icons').is_dir():
        shutil.copytree(ROOT / 'Icons', out / 'Icons', dirs_exist_ok=True)
    # (round 378, docs/FRACTALS.md) the fractal templates, Sieve's charted rulesets, in the main folder's Fractals
    if (ROOT / 'Fractals').is_dir():
        shutil.copytree(ROOT / 'Fractals', out / 'Fractals', dirs_exist_ok=True)
        print('  Campaigns/')

    archive = ROOT / 'out' / (name + '.zip')
    if archive.exists():
        archive.unlink()
    with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for item in sorted(out.rglob('*')):
            z.write(item, Path(name) / item.relative_to(out))
    print(f'Made {out}')
    print(f'Made {archive} ({archive.stat().st_size // 1024} KB)')
    store_notes(ver)

    if args.seven_zip:
        seven = find_seven_zip()
        if not seven:
            print('7-Zip wasn\'t found, so there\'s no .7z')
        else:
            target = ROOT / 'out' / (name + '.7z')
            if target.exists():
                target.unlink()
            subprocess.run([seven, 'a', '-t7z', '-mx=9', str(target), name], cwd=ROOT / 'out', check=True)
            print(f'Made {target}')


if __name__ == '__main__':
    try:
        main()
    except subprocess.CalledProcessError as e:
        sys.exit(f'Stopped: {" ".join(e.cmd)} failed')
