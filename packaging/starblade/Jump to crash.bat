@echo off
rem Starblade: replay the last crash (crash.rec, kept when the game stopped) at speed, then hand you the cabinet
rem 10 seconds before the crash -- the quick way to check a fix. The settings file is not changed by a replay.
cd /d "%~dp0"
if not exist crash.rec (
  echo There is no crash recording here yet: crash.rec appears beside the game when it crashes.
  pause
  exit /b
)
start "" "Starblade-ArcadeLAN.exe" extracted --fullscreen --replay crash.rec
