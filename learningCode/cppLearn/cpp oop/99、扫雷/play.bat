@echo off
REM ============================================================
REM   play.bat  --  从 cmd 启动游戏 (绕开 SAC 拦截, 配置白名单后已不再需要)
REM   用法: 双击即可
REM ============================================================
chcp 65001 >nul
setlocal
cd /d "%~dp0"

REM 自检
if not exist "minesweeper.exe" (
    echo  [错误] 当前目录找不到 minesweeper.exe, 请先编译.
    echo         g++ -std=c++17 -O2 main.cpp minesweeper.cpp -o minesweeper
    pause
    exit /b 1
)

REM 优先运行 setup_trust.bat (如果尚未配置白名单, 给用户一键引导)
powershell -NoProfile -Command ^
    "$p='%~dp0'.TrimEnd('\')+$'\'; $cur=(Get-MpPreference).ExclusionPath; if (-not ($cur -contains $p)) { exit 1 } else { exit 0 }" >nul 2>&1
if %errorlevel% neq 0 (
    echo  检测到 Smart App Control 可能拦截, 自动启动 setup_trust.bat 帮你一键配置...
    start "" "%~dp0setup_trust.bat"
    echo  请先完成白名单配置, 再回来启动游戏.
    pause
    exit /b 0
)

REM 启动游戏 (无需管理员)
start "Console Minesweeper" /wait "minesweeper.exe"

endlocal
