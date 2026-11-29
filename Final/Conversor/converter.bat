@echo off
setlocal
rem Converte a pasta de assets do APK (ou do mod) para o formato do port (conversor Java).
rem   converter.bat                      (pergunta as pastas; tambem funciona com duplo clique)
rem   converter.bat "<pasta assets do APK>" "<pasta destino>"
where java >nul 2>nul
if errorlevel 1 (
  echo Java nao encontrado: instale o Java 17 ou mais novo ^(https://adoptium.net^).
  pause
  exit /b 1
)
set "IN=%~1"
set "OUT=%~2"
if not "%OUT%"=="" goto converter
echo == Conversor Tap Battle ^(assets do APK -^> PSP/PC^) ==
:pergunta_in
set "IN="
set /p "IN=Pasta com os assets originais (do APK): "
set "IN=%IN:"=%"
if not exist "%IN%\" (
  echo   pasta nao encontrada: %IN%
  goto pergunta_in
)
set "DEF=%IN%_convertido"
set "OUT="
set /p "OUT=Pasta de destino [%DEF%]: "
if "%OUT%"=="" set "OUT=%DEF%"
set "OUT=%OUT:"=%"
:converter
if not exist "%OUT%" mkdir "%OUT%"
java -jar "%~dp0tb-converter.jar" --in "%IN%" --out "%OUT%" --report "%OUT%\relatorio_conversao.txt"
echo Pronto. Relatorio em: %OUT%\relatorio_conversao.txt
pause
