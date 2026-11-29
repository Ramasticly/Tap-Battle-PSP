@echo off
rem Converte a pasta de assets do APK (ou do mod) para o formato do port.
rem   converter.bat <pasta assets do APK> <pasta destino>
rem Exemplo:  converter.bat "C:\TapBattle\assets" "..\Pc\windows\assets"
if "%~2"=="" (
  echo uso: converter.bat ^<pasta assets do APK^> ^<pasta destino^>
  exit /b 2
)
where java >nul 2>nul
if errorlevel 1 (
  echo Java nao encontrado: instale o Java 17 ou mais novo ^(https://adoptium.net^).
  pause
  exit /b 1
)
if not exist "%~2" mkdir "%~2"
java -jar "%~dp0tb-converter.jar" --in "%~1" --out "%~2" --report "%~2\relatorio_conversao.txt"
echo Pronto. Relatorio em: %~2\relatorio_conversao.txt
pause
