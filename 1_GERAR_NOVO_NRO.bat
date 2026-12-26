@echo off
chcp 65001 >nul
echo ==========================================================
echo   THE RESISTANCE SWITCH - GERADOR DE .NRO (PC)
echo ==========================================================
if not exist node_modules (
  echo Instalando pacotes necessarios pela primeira vez...
  call npm install
)
call npm run build:switch
call npm run nro:fat
echo.
echo Pronto! O arquivo the-resistance-switch.nro foi atualizado!
pause
