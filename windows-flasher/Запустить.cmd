@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
title AziBox - запуск прошивальщика
for %%F in ("runtime\python.exe" "app\bootstrap.py" "app\server.py" "app\core.py" "app\index.html" "manifest.json" "vendor\esptool.exe") do (
  if not exist "%%~F" goto incomplete
)
set "PYTHONUTF8=1"
set "PYTHONIOENCODING=utf-8"
echo Запускаем прошивальщик AziBox...
ver
echo Architecture: %PROCESSOR_ARCHITECTURE% %PROCESSOR_ARCHITEW6432%
echo Оставьте это окно открытым, пока работаете с платами.
echo.
"%~dp0runtime\python.exe" -u "%~dp0app\bootstrap.py"
set "AZIBOX_EXIT=%ERRORLEVEL%"
if not "%AZIBOX_EXIT%"=="0" (
  echo.
  echo Запуск завершился с ошибкой. Код: %AZIBOX_EXIT%
  echo Если создан файл data\startup.log, пришлите его для диагностики.
  echo Если журнал не появился, пришлите фото этого окна.
  echo Комплект рассчитан на Windows 10/11, 64 бита.
  pause
)
exit /b %AZIBOX_EXIT%

:incomplete
echo Не найдены файлы готового комплекта AziBox.
echo Распакуйте ВЕСЬ архив AziBox-Windows-Flasher, затем запустите файл из распакованной папки.
echo Не запускайте его прямо из ZIP и не переносите Запустить.cmd отдельно.
echo Архив Code - Download ZIP содержит исходники. Готовый комплект находится в папке releases:
echo https://github.com/NikitaPut/AziBox_App/tree/main/releases
echo.
pause
exit /b 1
