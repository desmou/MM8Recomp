@echo off
rem SPDX-License-Identifier: GPL-3.0-only
rem Builds Mega Man 8 from your own disc image: see prepare_windows.ps1 and build_windows.py beside this file.
rem   scripts\prepare_windows.cmd --game "D:\Discs\Mega Man 8 (USA).cue" --build-root "D:\Games\MM8"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "%~dp0prepare_windows.ps1" %*
exit /b %ERRORLEVEL%
