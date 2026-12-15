@echo off
setlocal DisableDelayedExpansion
set "YardPlayFile=%~f0"
set "YardProject=%~dp0DED_MOROZ.uproject"
set "YardEditor=C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
powershell.exe -NoProfile -Command ^
    "$ErrorActionPreference = 'Stop';" ^
    "Get-Content -LiteralPath $env:YardPlayFile -Encoding UTF8 | Where-Object { $_.StartsWith(':: ') } | ForEach-Object { Write-Host $_.Substring(3) };" ^
    "$project = [char]34 + $env:YardProject + [char]34;" ^
    "$editor = Start-Process -FilePath $env:YardEditor -ArgumentList $project,'/Game/Maps/TestCourtyard','-DisablePython' -PassThru;" ^
    "Write-Host ('Unreal Editor PID ' + $editor.Id); Start-Sleep -Seconds 5"
exit /b %errorlevel%

:: В этом окне Unreal Editor недоступны Python и зависящие от него инструменты.
:: Для игры нажмите Play, затем F11.
:: Для работы с Python откройте DED_MOROZ.uproject обычным способом.
