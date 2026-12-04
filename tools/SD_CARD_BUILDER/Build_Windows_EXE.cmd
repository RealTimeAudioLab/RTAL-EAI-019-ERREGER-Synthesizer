@echo off
cd /d "%~dp0"
where py >nul 2>nul || (echo Install Python 3.12 or newer from python.org first. & pause & exit /b 1)
py -3 -m venv .build_env || goto fail
.build_env\Scripts\python.exe -m pip install "pyinstaller>=6.11,<7" || goto fail
.build_env\Scripts\python.exe -m PyInstaller --noconfirm --clean --onefile --windowed --name RTAL_Erreger_SD_Card_Builder_V1_0_0_FINAL builder_gui.py || goto fail
echo EXE is in dist\RTAL_Erreger_SD_Card_Builder_V1_0_0_FINAL.exe
pause
exit /b 0
:fail
echo Build failed. Review the error messages above.
pause
exit /b 1
