# Mega Man 8 Recomp v0.1.9 — Tengu Man's tune, and the shared launcher

With a PlayStation disc of the game, Tengu Man's stage plays the PlayStation's tune; and the launcher is now the one the maintainer's other recomps share. **Widescreen is still experimental**.

- **Tengu Man's stage music:** with either PlayStation disc added, Tengu Man's stage plays the PlayStation's tune for it, a different one from the Saturn's. "Tengu Man's stage music" chooses PlayStation (at first) or Saturn, on the Audio tab of the game's menu and the launcher, and in RecompLauncher ([#3](https://github.com/desmou/MM8Recomp/issues/3)).
- **Settings:** every setting is in three places, with the same names: the launcher's tabs (Controls, Display, Graphics, Audio, then Build & updates), the game's own menu (Esc), which has the same tabs now, and RecompLauncher. New on the launcher: Window mode's Borderless, Window size, Scaling mode and Scaling filter (Sharp, Smooth and the CRT and scanline shaders), Aspect ratio's Square pixels, CRT output and CRT screen, Rumble's strengths (Off, Low, Medium, High), Run-ahead and Touch controls. Smooth motion is Frame rate. Your earlier choices are kept.
- **Shaders:** the Scaling filter's shaders (the CRT screens, the scanlines, xBRZ and ScaleFX) now draw. Earlier versions offered them, as Shader on the game's Display page, but the files they are drawn with were never put beside the game, so choosing one changed nothing ([#2](https://github.com/desmou/MM8Recomp/issues/2)). The setup now downloads them (14 MB).
- **Your discs:** choose the Saturn disc, as before; your other discs are found beside it, or added by hand on Build & updates.
- **Your files:** a standard installation keeps your settings and saves in `%APPDATA%\Mega Man 8 Recomp`, and the build in `%LOCALAPPDATA%\Mega Man 8 Recomp`. The launcher moves them there itself the first time it starts; nothing is lost.
- **Updating:** this version builds the game again from your disc, as every new version does. Windows launchers from v0.1.2 on offer it by themselves; on Linux, download the new tarball and start it: it offers to update the installed one.

The preview is unsigned. [Player guide and status](https://github.com/desmou/MM8Recomp/blob/v0.1.9/README.md#status) · [Widescreen's known issues](https://github.com/desmou/MM8Recomp/blob/v0.1.9/docs/WIDESCREEN.md#known-issues)
