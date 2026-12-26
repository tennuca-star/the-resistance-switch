@echo off
chcp 65001 >nul
cd /d "%~dp0"
if errorlevel 1 goto erro_pasta
title The Resistance Switch - Servidor Wi-Fi (PC para Switch)
echo ==========================================================
echo   THE RESISTANCE SWITCH - SERVIDOR DE ATUALIZACAO Wi-Fi
echo ==========================================================
echo.

where node >nul 2>nul
if errorlevel 1 goto erro_node

if not exist the-resistance-switch.nro goto erro_sem_nro

echo Iniciando o servidor (feche com Ctrl+C)...
echo No Switch: aba ATUALIZACOES e digite o IP:porta mostrado abaixo.
echo.
node scripts\pc-update-server.mjs
if errorlevel 1 goto erro_servidor

echo.
echo Servidor encerrado.
pause
exit /b 0

:erro_pasta
echo.
echo ERRO: nao consegui entrar na pasta do jogo (%~dp0).
echo Rode este .bat de dentro da pasta do projeto.
pause
exit /b 1

:erro_node
echo.
echo ERRO: Node.js nao encontrado neste PC.
echo Instale o Node.js (https://nodejs.org), feche e abra de novo.
pause
exit /b 1

:erro_sem_nro
echo.
echo ERRO: the-resistance-switch.nro nao encontrado nesta pasta.
echo Rode primeiro o 1_GERAR_NOVO_NRO.bat para gerar o .nro.
pause
exit /b 1

:erro_servidor
echo.
echo ERRO: o servidor de atualizacao parou com erro (veja acima).
echo Se for "porta ja esta em uso", feche a outra janela do servidor
echo ou rode com outra porta: set PORT=8788 ^&^& node scripts\pc-update-server.mjs
pause
exit /b 1
