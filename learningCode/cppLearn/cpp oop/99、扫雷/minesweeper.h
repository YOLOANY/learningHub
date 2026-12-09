// ============================================================
//   minesweeper.h  --  控制台扫雷游戏 公开头文件
//   ------------------------------------------------------------
//   只导出:
//     - 平台无关的颜色 / 控制台工具类 (ConsoleIO)
//     - 经典配色常量 (Color)
//     - 状态枚举 (CellState / GameState / Difficulty)
//     - 单元格结构体 (Cell)
//     - 游戏主类 (MinesweeperGame) - 封装所有游戏逻辑
//   main.cpp 通过包含此头并使用 MinesweeperGame 来启动一局游戏
// ============================================================
#pragma once

#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <queue>
#include <algorithm>
#include <numeric>
#include <thread>
#include <iomanip>
#include <sstream>
#include <cstdlib>

#ifdef _WIN32
  #include <conio.h>
  #include <windows.h>
#else
  #include <termios.h>
  #include <unistd.h>
  #include <sys/ioctl.h>
  #include <sys/select.h>
#endif

// ============================================================
//   输入事件类型 (鼠标 + 键盘统一抽象)
// ------------------------------------------------------------
//   ConsoleIO::pollEvent() 返回 InputEvent:
//     - 是鼠标事件: isMouse=true, mouse 字段有效
//     - 是键盘事件: isKey=true,  key 字段为 ASCII 或映射的虚拟键 (27 = Esc)
// ============================================================
struct MouseEvent {
    int  x = 0, y = 0;        // 鼠标坐标 (字符列, 行)
    bool leftPress   = false; // 鼠标按下沿 (up → down)
    bool rightPress  = false;
    bool middlePress = false;
    bool moved       = false; // 纯移动 (无按键变化)
};

struct InputEvent {
    MouseEvent mouse;
    int  key  = 0;            // ASCII 字符 ('r' = 0x72) 或 27=Esc
    bool isMouse = false;
    bool isKey   = false;     // 是否为键盘事件
    bool valid   = false;     // 是否有事件可读
    bool shift   = false;     // 仅对键盘事件有效
};

// ============================================================
//   平台抽象层: 颜色 / 屏幕 / 键盘
//   Windows 使用 SetConsoleTextAttribute + ReadConsoleInput
//   非 Windows 将 Windows 调色板转换为 ANSI 转义码, 鼠标仅键盘兜底
// ============================================================
class ConsoleIO {
#ifdef _WIN32
    HANDLE hOut_;
    HANDLE hIn_;
    DWORD  savedInputMode_ = 0;               // 构造函数记录, 析构时还原
    mutable bool prevLeft_   = false;          // 检测按钮按下沿
    mutable bool prevRight_  = false;
    mutable bool prevMiddle_ = false;
#endif
public:
    ConsoleIO();
    ~ConsoleIO();

    void setAttr(int attr) const;
    void reset() const;
    void clear() const;
    void gotoxy(int x, int y) const;
    void hideCursor() const;
    void showCursor() const;
    void getSize(int& w, int& h) const;
    int  getch() const;
    bool kbhit() const;
    void sleep(int ms) const;

    // ---- 统一事件读取 (非阻塞, 无事件时 valid=false) ----
    InputEvent pollEvent() const;

#ifdef _WIN32
    // ---- 鼠标模式开关 (run 入口调用, 出口还原) ----
    // enableMouseMode 返回原 mode, 供 restoreInputMode 还原
    DWORD enableMouseMode() const;
    void  restoreInputMode(DWORD oldMode) const;
#endif
};

// ============================================================
//   颜色定义 (Windows 调色板 0-15, 非 Windows 自动转 ANSI)
// ============================================================
namespace Color {
    constexpr int BLACK        = 0;
    constexpr int DARK_BLUE    = 1;
    constexpr int DARK_GREEN   = 2;
    constexpr int DARK_CYAN    = 3;
    constexpr int DARK_RED     = 4;
    constexpr int DARK_MAGENTA = 5;
    constexpr int DARK_YELLOW  = 6;
    constexpr int GRAY         = 7;
    constexpr int DARK_GRAY    = 8;
    constexpr int BLUE         = 9;
    constexpr int GREEN        = 10;
    constexpr int CYAN         = 11;
    constexpr int RED          = 12;
    constexpr int MAGENTA      = 13;
    constexpr int YELLOW       = 14;
    constexpr int WHITE        = 15;

    // 经典扫雷配色: 1蓝 2绿 3红 4深蓝 5棕 6青 7黑 8紫
    constexpr int NUM_1 = BLUE;
    constexpr int NUM_2 = GREEN;
    constexpr int NUM_3 = RED;
    constexpr int NUM_4 = DARK_BLUE;
    constexpr int NUM_5 = DARK_RED;
    constexpr int NUM_6 = CYAN;
    constexpr int NUM_7 = BLACK;
    constexpr int NUM_8 = DARK_MAGENTA;

    constexpr int FLAG       = RED;
    constexpr int MINE       = RED;
    constexpr int QUESTION   = YELLOW;
    constexpr int CURSOR_BG  = GRAY;       // 光标背景: 浅灰
    constexpr int TITLE      = YELLOW;
    constexpr int WIN        = GREEN;
    constexpr int LOSE       = RED;
    constexpr int BORDER     = GRAY;
    constexpr int HIDDEN     = DARK_GRAY;
    constexpr int STATUS     = WHITE;
    constexpr int HELP       = DARK_GRAY;

    // 光标属性: 反色背景 + 前景色
    inline int cursorAttr(int fg) {
        return (CURSOR_BG << 4) | (fg & 0x0F);
    }
}

// ============================================================
//   数据结构 / 枚举 (单独定义, 不内嵌于游戏类)
// ============================================================
enum class CellState {
    Hidden,      // 未翻开
    Revealed,    // 已翻开
    Flagged,     // 插旗 (F)
    Questioned   // 问号 (?)
};

enum class GameState {
    Playing,
    Won,
    Lost
};

enum class Difficulty {
    Beginner,
    Intermediate,
    Expert,
    Hell
};

struct Cell {
    bool      isMine;
    int       adjacentMines;
    CellState state;
    Cell() : isMine(false), adjacentMines(0), state(CellState::Hidden) {}
};

// ============================================================
//   游戏主类: 封装所有逻辑 (状态机 / 布雷 / 翻开 / 渲染 / 输入)
// ============================================================
class MinesweeperGame {
private:
    // ---- 棋盘参数 / 状态 ----
    int rows_, cols_, totalMines_;
    int cursorRow_, cursorCol_;
    int flaggedCount_, revealedCount_;
    bool firstClick_;
    GameState state_;
    Difficulty difficulty_;
    std::string difficultyName_;
    bool lostByMine_;            // 区分踩雷失败 vs Esc 主动退出, 失败时多停留一会儿
    bool mouseOnBoard_;          // 鼠标严格落在某个 cell 内容区 (不在 │/─── 也不在棋盘外) 才置 true

    std::chrono::steady_clock::time_point startTime_;
    bool timerStarted_;

    std::vector<std::vector<Cell>> board_;
    ConsoleIO con_;
    std::mt19937 rng_;

    // ---- 渲染优化: 仅在状态变化或每秒 tick 时才重绘 ----
    bool dirty_;             // 标记棋盘状态发生改变 (输入 / 自动展开 / 重置)
    int  lastDrawnTime_;     // 上次绘制的计时器秒数, 用于按秒驱动重绘

    // 8 方向偏移 (按行优先, 顺时针)
    static constexpr int dr_[8] = {-1,-1,-1, 0, 0, 1, 1, 1};
    static constexpr int dc_[8] = {-1, 0, 1,-1, 1,-1, 0, 1};

    inline bool inBounds(int r, int c) const;
    int         getNumColor(int n) const;
    int         currentTime() const;

    // ---- 内部辅助: 配对 checkWin / chord 等共用的渲染函数 ----
    void drawCellContent(int r, int c);

    // ---- 鼠标坐标反查 (屏幕坐标 -> (row, col)), 棋盘外返回 false ----
    bool mouseToCell(int mx, int my, int& r, int& c) const;
    // ---- 严格命中: 仅当鼠标落在 cell 3 字符内容区 (不在 │/─── 也不在棋盘外) 时返回 true ----
    bool isOnCellContent(int mx, int my, int& r, int& c) const;
    // ---- chord 自动展开 (周围旗数 == 数字 时展开) ----
    void chordAt(int r, int c);
    // ---- 处理单个事件 (handleInput 拆分出的纯函数) ----
    void processEvent(const InputEvent& ev);

public:
    // ---- 构造 ----
    MinesweeperGame(int r, int c, int m,
                    Difficulty d, const std::string& name);

    // ---- 状态机 ----
    void initBoard();             // 重置棋盘状态
    void placeMines(int excludeR, int excludeC);   // 在 (r, c) 周围 3x3 之外布雷
    void calculateAdjacent();    // 计算每格的 adjacentMines
    void reveal(int r, int c);   // 翻开 (BFS 自动展开 0 数字区)
    void flag(int r, int c);     // 切换插旗 (循环: Hidden -> Flagged -> Questioned)
    bool checkWin() const;       // 判断是否所有安全格已翻开

    // ---- 渲染 ----
    void draw(bool clearScreen = true);  // 绘制界面; true = 同时清屏 (仅首次或终态时用)
    void drawEndScreen();        // 终局弹窗 (清屏 + 居中大字 + 统计 + 提示)

    // ---- 输入 ----
    void handleInput();          // 读取一次按键并更新状态

    // ---- 主循环 ----
    void run();                  // 阻塞运行直到玩家退出当前这局

    // ---- 访问器 (供 main.cpp 显示统计) ----
    int  rows() const  { return rows_; }
    int  cols() const  { return cols_; }
    int  mines() const { return totalMines_; }
    const std::string& name() const { return difficultyName_; }
    GameState gameState() const { return state_; }
    Difficulty difficulty() const { return difficulty_; }
    // 终局用时 (秒); 游戏进行中返回当前已用时, 终局后为最终成绩
    int  finalTime() const { return currentTime(); }
};
