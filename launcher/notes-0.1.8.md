# Mega Man 8 Recomp v0.1.8 — Setup in any folder

The setup no longer fills the launcher's folder with the build, so the launcher can be kept in a deep folder and its folder copied or moved. Everything else is as in v0.1.7; **widescreen is still experimental**.

- **Fixed:** on Windows, a launcher kept in a folder whose path was longer than about 90 characters could fail to build the game, because the build's own files went past Windows' 259-character limit for a path ([#1](https://github.com/desmou/MM8Recomp/issues/1)).
- **How:** the game is built in a folder of its own (on Windows, in the temporary folder), which is deleted when the setup ends. Only the game program is kept in `Data`. Its deepest path is now about 85 characters below the launcher's folder, or about 135 if the build tools were downloaded into it, where it was 170 before. `Data` also holds some 400 fewer files, about 60 MB less.
- **Moving or copying:** a launcher folder that has built the game can be moved or copied, `Data` and all, and the game plays from the new place without building again.
- **How far it is checked:** on Windows, a whole setup from a folder 147 characters deep, and a built folder moved and played; on Linux under WSL, a whole setup.
- **Updating:** this version builds the game again from your disc, as every new version does, and then removes the older build. Windows launchers from v0.1.2 on offer it by themselves; on Linux, download the new tarball.

The preview is unsigned. [Player guide and status](https://github.com/desmou/MM8Recomp/blob/v0.1.8/README.md#status) · [Widescreen's known issues](https://github.com/desmou/MM8Recomp/blob/v0.1.8/docs/WIDESCREEN.md#known-issues)
