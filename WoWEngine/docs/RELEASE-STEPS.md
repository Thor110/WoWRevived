# Releasing WoW Engine (round 636, for v0.3.5; first written in round 604 for v0.3.4)

(Round 604, the owner: "Please prepare the release markdown and instructions along with patch notes.") The steps from
a green build to a published release and the Discord post, in order. The workflow does the building and the zipping;
these steps are the owner's.

## What's ready

- **The version**: 0.3.5 in WoWEngine/CMakeLists.txt (`project(WoWEngine VERSION 0.3.5 ...)`), update 653. No
  v0.3.5 release exists yet, so the workflow's "Not made already" check passes.
- **The release notes**: docs/RELEASE-NOTES.md, what's new since v0.3.4 for players. The workflow puts them at the
  top of the release, then the versions and the commit list (sieve_notes.py).
- **The patch notes**: docs/PATCHNOTES.md, every update's entry, newest first; make_release.py ships it beside the
  programs as PATCHNOTES.md, and the launcher shows it (Options, Patch notes).
- **The Discord post**: made from the release notes by the same run (the store-notes artifact, DISCORD.md: four
  messages, each under Discord's 2,000 characters), with a Steam version (STEAM.txt) beside it.

## The steps

1. **Push** the branch with these notes. (This round raised the update number in CMakeLists.txt, so the push starts an
   ordinary build too; that run makes no release. A push of docs alone starts none.)
2. **Start the release run**: GitHub, Actions, WoWEngine, **Run workflow**, on the branch the release is made from,
   with **release** ticked. ("Run workflow" always builds, docs-only push or not.)
3. **Wait for the three builds** (Windows, Linux, macOS: each builds, runs the 232 unit tests and packages). The
   **Draft release** job then makes a draft named **WoW Engine v0.3.5**, tag v0.3.5, with
   WoWEngine-v0.3.5-Windows.zip, -Linux.zip and -macOS.zip, and the notes. If a build fails, nothing is drafted:
   send me the failing job's log.
4. **Check the draft** (Releases, the draft at the top):
   - The notes start with "# WoW Engine v0.3.5" and "What's new since v0.3.4".
   - Each zip extracts to the programs with WoWInstaller, WoWLauncher, WoWEngine, PATCHNOTES.md and the README-*.txt
     guides; the Windows zip also has WoW_patched.exe, Smackw32.dll and _inmm.dll.
   - On Windows: extract over an install, start WoWLauncher; the Options page says "Patch notes (v0.3.5 update 653)".
5. **Publish** the draft (Set as the latest release).
6. **Post on Discord**: from the same run's page, download the **store-notes** artifact and post each block of
   DISCORD.md (between the "----- message n of 4 -----" lines) as one message, in order.
7. **The HD movies** stay where they are (the "loose" release): nothing to do.
8. **Tell me it's out**: the next round raises the version to 0.3.6 (so the next release run doesn't stop at "v0.3.5
   has a release already"), adds "v0.3.5 is out" to DISCORD.md, and the work goes on with TASKLIST.md and your
   players' reports.

## If something goes wrong

- **"v0.3.5 has a release already"**: a draft or release with that tag exists. Delete the draft (and its tag, if one
  was made) on GitHub and run again, or tell me to raise the version.
- **A build fails** only on one system: the draft isn't made. The job's log names the step; the Windows tests'
  failures of rounds 448-602 are fixed (round 603).
- **The notes need a change after the draft is made**: edit the draft's text on GitHub before publishing (the files
  are unaffected), and tell me so docs/RELEASE-NOTES.md matches for next time.
