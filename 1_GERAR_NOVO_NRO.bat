@echo off
chcp 65001 >nul
cd /d "%~dp0"
if errorlevel 1 goto erro_pasta
title The Resistance Switch - Gerador de .NRO
echo ==========================================================
echo   THE RESISTANCE SWITCH - GERADOR DE .NRO (PC)
echo   Testes + sprites + build + .nro (release completo)
echo ==========================================================
echo.

where node >nul 2>nul
if errorlevel 1 goto erro_node
where npm >nul 2>nul
if errorlevel 1 goto erro_node

if not exist node_modules (
  echo [0/4] Instalando pacotes necessarios pela primeira vez...
  call npm install
  if errorlevel 1 goto erro_install
  echo.
)

echo [1/4] Rodando os testes (npm test)...
call npm test
if errorlevel 1 goto erro_testes
echo.

echo [2/4] Gerando os sprites (npm run sprites)...
call npm run sprites
if errorlevel 1 goto erro_sprites
echo.

echo [3/4] Gerando o bundle do Switch (npm run build:switch)...
call npm run build:switch
if errorlevel 1 goto erro_build
echo.

echo [4/4] Empacotando o .nro (npm run nro:fat)...
call npm run nro:fat
if errorlevel 1 goto erro_nro
echo.

if not exist the-resistance-switch.nro goto erro_sem_nro

echo ==========================================================
echo   Pronto! O arquivo the-resistance-switch.nro foi atualizado.
for %%A in (the-resistance-switch.nro) do echo   Tamanho: %%~zA bytes
echo   Copie para sdmc:/switch/ no microSD ou use o
echo   2_SERVIDOR_WIFI_SWITCH.bat para atualizar pelo Wi-Fi.
echo ==========================================================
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
echo ERRO: Node.js/npm nao encontrado neste PC.
echo Instale o Node.js (https://nodejs.org), feche e abra de novo.
pause
exit /b 1

:erro_install
echo.
echo ERRO no passo [0/4]: npm install falhou. O .nro NAO foi gerado.
echo Confira sua internet e tente de novo.
pause
exit /b 1

:erro_testes
echo.
echo ERRO no passo [1/4]: os testes (npm test) falharam.
echo O .nro NAO foi gerado, para nao publicar versao quebrada.
echo Corrija o erro mostrado acima e rode de novo.
pause
exit /b 1

:erro_sprites
echo.
echo ERRO no passo [2/4]: gerar sprites (npm run sprites) falhou.
echo O .nro NAO foi gerado.
echo Confira se o Python esta instalado e rode: pip install Pillow
pause
exit /b 1

:erro_build
echo.
echo ERRO no passo [3/4]: build do Switch (npm run build:switch) falhou.
echo O .nro NAO foi gerado. Veja a mensagem de erro acima
echo (colisao de nomes, arquivo fora do MODULE_ORDER, nxjs.ini...).
pause
exit /b 1

:erro_nro
echo.
echo ERRO no passo [4/4]: empacotar o .nro (npm run nro:fat) falhou.
echo Veja a mensagem de erro acima e tente de novo.
pause
exit /b 1

:erro_sem_nro
echo.
echo ERRO: os passos rodaram, mas the-resistance-switch.nro nao existe.
echo Algo falhou no empacotamento. Rode de novo e veja as mensagens.
pause
exit /b 1
