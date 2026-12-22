@echo off
setlocal
cd /d "%~dp0"
echo Black Tide - optional 23.36 GB Poly Haven source textures
echo Run before the first Unreal import. Use a fresh extraction.
py -3 Art\masters.py --download
if errorlevel 1 (
  echo Download incomplete. Check Python, storage and network, then retry.
  pause
  exit /b 1
)
echo Next, follow step 3 in START-HERE.txt.
pause
