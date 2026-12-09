@echo off
REM ============================================================
REM   remove_trust.bat  --  把本目录从 Windows Defender 白名单移除
REM   ------------------------------------------------------------
REM   与 setup_trust.bat 配套使用, 双击运行即可 (需要 UAC 提升)
REM ============================================================
chcp 65001 >nul
setlocal

net session >nul 2>&1
if %errorlevel% neq 0 (
    echo  请允许 UAC 提升...
    powershell -Command "Start-Process -Verb RunAs -FilePath '%~f0'"
    exit /b
)

set "TARGET_DIR=%~dp0"
if "%TARGET_DIR:~-1%"=="\" set "TARGET_DIR=%TARGET_DIR:~0,-1%"

echo.
echo  正在从 Windows Defender 排除列表中移除: %TARGET_DIR%
echo.

powershell -NoProfile -ExecutionPolicy Bypass -Command ^
    "$p='%TARGET_DIR%'; if ((Get-MpPreference).ExclusionPath -contains $p) { Remove-MpPreference -ExclusionPath $p }"

echo  完成. 验证:
powershell -NoProfile -Command ^
    "$p='%TARGET_DIR%'; $cur=(Get-MpPreference).ExclusionPath; if ($cur -contains $p) { Write-Host '  [失败] 仍存在于排除列表' -ForegroundColor Red } else { Write-Host '  [OK] 已不在排除列表' -ForegroundColor Green }"
echo.
pause
endlocal
