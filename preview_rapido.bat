@echo off
REM preview_rapido.bat — Atualiza todos os 23 screenshots 1280x720 em preview_real\ em segundos
REM Uso: preview_rapido.bat        (avatar Caracterizado)
REM      preview_rapido.bat 0      (avatar Neutro)
setlocal
cd /d "%~dp0"
set AVATAR_MODE=%1
if "%AVATAR_MODE%"=="" set AVATAR_MODE=1

where wsl >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [WSL] Rodando preview_rapido.sh...
    wsl bash ./preview_rapido.sh %AVATAR_MODE%
    goto :done
)

where g++ >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [MinGW/MSYS2] Compilando render_preview.cpp...
    if not exist preview_real mkdir preview_real
    g++ -std=c++17 -O2 -Inative/src native/tests/render_preview.cpp -lSDL2 -lSDL2_image -lm -o preview_real\render_preview.exe
    if errorlevel 1 goto :err
    set SDL_VIDEODRIVER=dummy
    preview_real\render_preview.exe --all preview_real %AVATAR_MODE%
    goto :done
)

echo ERRO: Instale WSL (Ubuntu com libsdl2-dev e libsdl2-image-dev) ou MSYS2 g++ para rodar o preview local.
pause
exit /b 1

:err
echo ERRO ao compilar render_preview.cpp.
pause
exit /b 1

:done
echo.
echo Pronto! Confira as imagens em preview_real\
start "" explorer "%~dp0preview_real"
endlocal
