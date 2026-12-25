# Arpgore-ilator (TearedTech) - distortion VST3

## Build it (nothing to install)
1. On github.com create a new **private** repository.
2. Unzip this. In the repo choose **uploading an existing file** and drag in everything *inside* the
   Arpgore-ilator folder, including `.github`. Commit.
   - If `.github` did not upload: **Add file > Create new file**, name it `.github/workflows/build.yml`,
     paste that file's contents, commit.
3. Open the **Actions** tab. "Build Windows VST3" starts by itself (or press **Run workflow**). Allow 5-15 minutes.
4. Open the finished run and download the **Arpgore-ilator-VST3** artifact. Unzip it.
5. Copy the whole `Arpgore-ilator.vst3` folder to `C:\Program Files\Common Files\VST3`.
6. FL Studio: **Options > Manage plugins > Find installed plugins**. Put it on a mixer insert.

If the build goes red, copy the error from the failed step and send it back.

## Controls
- Drive, Tone, Mix, Output. Modes: Gore (lopsided, aggressive), Tube (smooth), Fold (metallic), Crush (stepped).
- Sound FX: turns the gunshot and opening clip off. Effects are also skipped during export.

## Notes
- No sound on click or open? FL may put idle plugins to sleep. Press play, or turn off Smart disable.
- Swap the face or opening sound by replacing `Assets/face.jpg` (square) or `Assets/open.wav`.
- Fonts: Rubik Glitch and Audiowide (SIL Open Font License, included). JUCE has its own license terms
  (juce.com) if you ever distribute the plugin.
