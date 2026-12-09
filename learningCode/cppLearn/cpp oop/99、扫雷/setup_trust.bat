@echo off
REM ============================================================
REM   setup_trust.bat  --  把本目录加入 Windows Defender 白名单
REM   ------------------------------------------------------------
REM   用途: 解决 Win11 Smart App Control 拦截未签名 EXE
REM   用法: 双击运行, 同意 UAC 提升一次即可, 以后任意启动 minesweeper.exe 都不会再被拦
REM   撤销: 双击 remove_trust.bat
REM ============================================================
chcp 65001 >nul
setlocal

REM ---- 自身提权 (重命名为 _Admin 后再以管理员运行) ----
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo  请允许 UAC 提升...
    powershell -Command "Start-Process -Verb RunAs -FilePath '%~f0'"
    exit /b
)

REM ---- 这里是管理员权限 ----
set "TARGET_DIR=%~dp0"
REM 去掉末尾的 \
if "%TARGET_DIR:~-1%"=="\" set "TARGET_DIR=%TARGET_DIR:~0,-1%"

echo.
echo  当前目录: %TARGET_DIR%
echo.

REM ---- 检查是否已在排除列表中 ----
powershell -NoProfile -Command ^
    "$p='%TARGET_DIR%'; $cur=(Get-MpPreference).ExclusionPath; if ($cur -contains $p) { Write-Host '  已存在, 无需重复添加.' -ForegroundColor Yellow; exit 0 } else { exit 1 }"
if %errorlevel% equ 0 goto :ALREADY

echo  正在向 Windows Defender 添加排除项...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
    "Add-MpPreference -ExclusionPath '%TARGET_DIR%'"
if %errorlevel% neq 0 (
    echo  [失败] 请检查 Defender 是否启用, 或手动添加排除项.
    pause
    exit /b 1
)

:ALREADY
echo.
echo  ==========================================
echo   配置完成! 现在可以双击 minesweeper.exe 启动游戏.
echo   (如果仍被拦截, 请重启一次资源管理器或稍等几秒)
echo  ==========================================
echo.
pause
endlocal
