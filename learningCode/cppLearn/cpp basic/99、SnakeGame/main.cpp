/*
 * 项目名称：Windows控制台贪吃蛇（Snake）
 * 编译环境：Visual Studio 2019/2022，Windows 平台，C++14 及以上
 * 关键头文件：
 *      <windows.h>   - 控制台 API（光标定位、隐藏光标、键盘异步检测 GetAsyncKeyState）
 *      <vector>      - STL 动态数组，存储蛇身每一节坐标
 *      <string>      - 字符串
 *      <thread>      - std::this_thread::sleep_for 控制游戏节奏
 *      <chrono>      - 时间单位（毫秒）
 *      <random>      - 现代 C++ 随机数（避免老式 rand 重复序列问题）
 *      <algorithm>   - std::find 等算法
 *
 * 玩法说明：
 *      启动后先进入主菜单，选项：
 *          [1] 开始游戏  [2] 游戏模式设置  [3] 退出程序
 *      进入游戏后：
 *          ↑ ↓ ← →     控制方向，禁止直接 180° 反向
 *          空格键       暂停 / 继续
 *          ESC 键       短按返回上一级菜单（主菜单则退出程序）
 *                      长按（≥ ESC_LONG_PRESS_MS）立即退出程序
 *                      上述行为在 主菜单 / 设置子菜单 / 游戏中 / 暂停 / GameOver 等待 任何状态下都生效
 *      游戏中：排位赛会随分数加速；积分赛速度固定
 *      撞墙或撞到自己则游戏结束，按任意键直接重开（同模式/难度），
 *      短按 ESC 仍可返回主菜单
 *
 * 排名功能：
 *      程序同目录下根据当前模式生成不同的排行榜文件：
 *          排位赛  → rank_ranked.dat
 *          积分赛  → rank_easy.dat / rank_normal.dat / rank_hard.dat
 *      每次蛇死亡都会"对比"本局分数与历史记录后，**追加**一行到对应文件，
 *      所以每个文件是完整的死亡日志，不限条数（事后可回溯每一局）。
 *      内存里只保留前 10 名（SAVE_TOP_N）用于排名判定，进入前 10 时有醒目提示；
 *      游戏结束画面只展示 前 5 名（DISPLAY_TOP_N），榜外不显示具体名次。
 *      启动时从对应文件读取并排序，截断到前 10 作为榜，确保跨会话保留战绩。
 *      各个模式/难度的排行榜完全隔离，互不影响。
 *
 * 配置持久化：
 *      程序同目录下的 game_config.dat 记录最近一次选用的 mode / difficulty
 *      （两行文本，0/1 表示 Score/Ranked，0/1/2 表示 Easy/Normal/Hard）。
 *      启动时 loadConfig() 读回，构造里用它算出对应的排行榜 dat 路径，
 *      所以"上次选了什么模式/难度"会跨进程保留。改设置时 saveConfig() 立即落盘。
 *
 * 菜单功能：
 *      启动后进入主菜单：[1]开始游戏  [2]游戏模式设置  [3]退出程序
 *      游戏模式设置：积分赛（简单/普通/困难，无加速）或 排位赛（沿用加速逻辑）
 *      子菜单按键：A/B 切换模式，1/2/3 设置积分赛难度，ESC 短按返回主菜单 / 长按退出程序
 */

#include <windows.h>
#include <iostream>     // std::cout / std::endl
#include <fstream>      // std::ifstream / std::ofstream（排行榜文件读写）
#include <iomanip>      // std::setw 表格对齐
#include <sstream>      // std::ostringstream（排行榜字符串拼接）
#include <ctime>        // std::time / localtime_s / strftime（历史记录时间戳）
#include <cstdlib>      // std::exit（ESC 长按退出程序）
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <random>
#include <algorithm>

 // ============================================================
 // 一、基础配置与常量
 // ============================================================

 // 地图宽高（单位：字符格）。注意：宽 N 表示地图内部 x 取值 1..N（含边框后画布列数 0..N+1）；
 // 高 N 同理。下游所有按列居中的文字、状态栏、排行榜都以这两个常量为基础。
static const int MAP_WIDTH = 60;
static const int MAP_HEIGHT = 20;

// 状态栏位于地图下方第 MAP_HEIGHT+1 行
static const int INFO_LINE = MAP_HEIGHT + 1;

// 排行榜：保存前 SAVE_TOP_N 名，游戏结束画面只展示前 DISPLAY_TOP_N 名
//   SAVE_TOP_N   - 内存里只保留前 10 用于排名判定（文件本身不限条数，app 追加）
//   DISPLAY_TOP_N - 绘制排行榜时显示的最大条数（不超过 SAVE_TOP_N）
static const int SAVE_TOP_N    = 10;   // 保存前 10 高
static const int DISPLAY_TOP_N = 5;    // 仅展示前 5 高
// 排行榜文件**名**由 updateRankFilePath() 根据当前模式+难度动态决定：
//   排位赛  → rank_ranked.dat
//   积分赛  → rank_easy.dat / rank_normal.dat / rank_hard.dat
// 路径运行时通过 GetModuleFileNameA 拼接，钉死在 .exe 同目录

// 游戏运行状态
enum class GameState {
    Running,    // 游戏中
    Paused,     // 暂停
    GameOver    // 结束
};

// 方向枚举，顺序对应 ↑ → ↓ ← 顺时针，方便后续做反向判断
enum class Direction {
    Up = 0,
    Right = 1,
    Down = 2,
    Left = 3
};

// 二维坐标点
struct Point {
    int x;
    int y;
    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }
};

// 历史排行榜的单条记录：分数 + 达成时间
struct ScoreEntry {
    int         score;  // 本局最终得分
    std::string date;   // "YYYY-MM-DD HH:MM:SS"，由 getCurrentDateTime() 生成
};

// ============================================================
// 二、控制台工具函数（封装 windows.h 调用，便于复用）
// ============================================================

// 把光标移动到 (x, y)，后续输出将从这里开始
void setCursorPosition(int x, int y) {
    COORD coord = { static_cast<SHORT>(x), static_cast<SHORT>(y) };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

// 隐藏 / 显示控制台光标
//   dwSize: 光标粗细（1~100），bVisible: 是否可见
void setCursorVisible(bool visible, DWORD size = 25) {
    CONSOLE_CURSOR_INFO cursorInfo;
    cursorInfo.dwSize = size;
    cursorInfo.bVisible = visible ? TRUE : FALSE;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursorInfo);
}

// 设置控制台窗口标题
void setConsoleTitle(const std::string& title) {
    SetConsoleTitleA(title.c_str());
}

// 用指定颜色在指定坐标画一个字符
//   wAttributes: 颜色组合，例如 FOREGROUND_RED | FOREGROUND_INTENSITY
void drawChar(int x, int y, char ch, WORD color) {
    setCursorPosition(x, y);
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
    std::cout << ch;
}

// 用指定颜色输出一段字符串
void drawString(int x, int y, const std::string& s, WORD color) {
    setCursorPosition(x, y);
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
    std::cout << s;
}

// 恢复默认颜色（亮白）
void resetColor() {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
        FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

// ============================================================
// 三、游戏类：把蛇、食物、地图、状态都封装到一个类里
// ============================================================
class SnakeGame {
public:
    // 【===修改===】构造函数改用 updateRankFilePath 替代内联路径计算
    //   原因：以前只支持单一 history.dat，现在根据模式+难度动态选 dat 文件
    SnakeGame() : rng(std::random_device{}()) {
        // 关键：把历史文件钉死在 .exe 同目录，而不是 CWD
        // 原因：玩家可能从快捷方式 / IDE / 不同命令行启动，CWD 不可控；
        // 用 GetModuleFileNameA 拿到 .exe 真实路径，排行榜就一定和 .exe 在一起。
        updateConfigFilePath();   // 【===新增===】先算出 game_config.dat 路径
        loadConfig();             // 【===新增===】先把上次保存的模式/难度读回来
        updateRankFilePath();     // 根据加载后的模式+难度算出对应 dat 文件
        loadTopScores();          // 先把历史排行榜读入内存
        resetGame();              // 构造时初始化一局
    }

    // 【===修改===】run 改为顶层菜单 + 一局游戏的循环：
    //   主菜单 → (1 开始游戏) → playOneGame → 死亡 / 短按 ESC → 返回主菜单 ...
    //            (2 设置)      → runSettingsMenu → ESC 短按返回 / 长按退出 ...
    //            (3 退出)      → return → main 结束
    //   ESC 在任何层级下：短按 = 返回上一级（主菜单则退出），长按 = 立即退出程序
    void run() {
        setConsoleTitle("C++ 贪吃蛇  -  菜单: 1 开始  2 设置  3 退出   |   游戏中: ↑↓←→ 移动  空格 暂停  ESC 短按返回上级  长按退出");
        setCursorVisible(false);    // 隐藏光标，画面更干净
        drawFrame();                // 画边框（保留，菜单绘制在边框内）

        while (true) {
            clearMenuArea();        // 【===新增===】清空地图内区域，准备画主菜单
            MenuResult result = runMainMenu();

            if (result == MenuResult::ExitProgram) {
                return;             // 退出整个程序
            }
            if (result == MenuResult::ShowSettings) {
                runSettingsMenu();  // 进入子菜单，ESC 后回到这里
                continue;           // 回到主菜单
            }
            if (result == MenuResult::StartGame) {
                // 死亡后按任意键直接重开（保持当前模式/难度），
                // 短按 ESC 才回主菜单。
                while (true) {
                    PlayResult pr = playOneGame();
                    if (pr == PlayResult::ReturnToMenu) break;
                    // pr == Restart：直接下一局
                }
            }
        }
    }

private:
    // -------- 数据成员 --------
    std::vector<Point> snake;          // 蛇身：snake[0] 是蛇头
    Point food;                        // 食物坐标
    Direction dir = Direction::Right;  // 当前方向
    GameState state = GameState::Running;
    int score = 0;                     // 得分（等于蛇身长度 - 初始长度）
    int totalTicks = 0;                // 步数计数器（占位，可扩展）

    // 现代 C++ 随机数引擎：用 random_device 种子，每次运行序列不同
    std::mt19937 rng;

    // 历史排行榜记录：每条带分数 + 时间戳，下标 0 = 第 1 名。
    // 注意：当前模式对应的 dat 文件是完整的死亡日志（不限条数），
    // 但内存里只保留前 SAVE_TOP_N 条用于排名判定；显示也只展示前 DISPLAY_TOP_N 条。
    std::vector<ScoreEntry> topScores;
    // 排行榜文件的完整路径，由 updateRankFilePath 根据当前模式+难度动态算出，
    // 钉死在 .exe 同目录，避免 CWD 漂移导致存档丢失
    std::string rankFilePath;
    // 【===新增===】配置文件路径，存当前 mode / difficulty 两个整数，
    // 钉死在 .exe 同目录（game_config.dat）；程序启动读入、改设置时立即写入
    std::string configFilePath;
    // 本局最终获得的排名（0 = 未上榜）。在游戏结束瞬间计算后保存
    int lastRank = 0;
    // ESC 边沿检测的"上一帧状态"。跨 handleInput / waitForAnyKey / 菜单 共享，
    // 用于区分"刚按下/刚松开/持续按住"，由 handleEsc() 决定短按返回还是长按退出
    bool escWasDown = false;
    // ESC 按下瞬间的时间戳。escWasDown 由 false→true 时记录，
    // 用于计算"按住了多久"以区分短按/长按
    std::chrono::steady_clock::time_point escDownStart;
    // 游戏中短按 ESC 时置位，由 playOneGame 循环检查后返回主菜单
    bool requestReturnToMenu = false;

    // 【===新增===】游戏模式与难度
    //   GameMode::ScoreMode  - 积分赛：固定速度（按难度），吃食物不加速
    //   GameMode::RankedMode - 排位赛：沿用 180 - score*8 的加速公式
    //   Difficulty 仅对积分赛有意义（排位赛时显示"—"且不可改）
    enum class GameMode { ScoreMode, RankedMode };
    enum class Difficulty { Easy, Normal, Hard };
    GameMode currentMode = GameMode::ScoreMode;
    Difficulty currentDifficulty = Difficulty::Normal;

    // 【===新增===】菜单按键边沿检测状态。模仿 escWasDown 写法：每帧对比 GetAsyncKeyState，
    //   仅在"按下瞬间"触发一次，避免长按重复触发
    bool key1WasDown = false;
    bool key2WasDown = false;
    bool key3WasDown = false;
    bool keyAWasDown = false;
    bool keyBWasDown = false;

    // 【===新增===】主菜单返回值
    enum class MenuResult { StartGame, ShowSettings, ExitProgram };

    // 【===新增===】一局游戏结束后的去向：
    //   Restart       - 自然死亡 / 任意键 → 直接重开一局（保持当前模式/难度）
    //   ReturnToMenu  - 短按 ESC → 返回主菜单
    enum class PlayResult { Restart, ReturnToMenu };

    // 【===新增===】积分赛难度对应的固定毫秒
    static int difficultyDelayMs(Difficulty d) {
        switch (d) {
            case Difficulty::Easy:   return 130;   // ~7.7 格/秒，悠闲
            case Difficulty::Normal: return 90;    // ~11 格/秒，适中
            case Difficulty::Hard:   return 60;    // ~16.7 格/秒，挑战
        }
        return 90;
    }

    // 【===新增===】辅助：把模式/难度转成中文标签
    std::string modeLabel() const {
        return currentMode == GameMode::RankedMode ? "排位赛" : "积分赛";
    }
    std::string difficultyLabel() const {
        if (currentMode == GameMode::RankedMode) return "—";
        switch (currentDifficulty) {
            case Difficulty::Easy:   return "简单";
            case Difficulty::Normal: return "普通";
            case Difficulty::Hard:   return "困难";
        }
        return "普通";
    }
    // 从完整路径里只取文件名（菜单里展示短一点）
    std::string rankFileLabel() const {
        size_t pos = rankFilePath.find_last_of("\\/");
        return pos == std::string::npos ? rankFilePath : rankFilePath.substr(pos + 1);
    }

    // -------- 内部方法 --------

    // ESC 长按阈值：按下到松开的时间超过此值算"长按"
    static const int ESC_LONG_PRESS_MS = 500;

    // ESC 状态机返回值：调用方根据返回值决定下一步动作
    enum class EscAction { None, Back, Exit };

    // ESC 边沿 + 长按检测：
    //   * 短按（按下到松开 < ESC_LONG_PRESS_MS）→ Back（返回上一级）
    //   * 长按（持续按下 ≥ ESC_LONG_PRESS_MS）→ Exit（立即退出程序）
    //   * 边沿触发由 escWasDown 保证，长按不会反复触发 Exit
    //   * 跨 handleInput / waitForAnyKey / runMainMenu / runSettingsMenu 共享 escWasDown
    EscAction handleEsc() {
        bool escIsDown = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

        if (escIsDown) {
            if (!escWasDown) {
                // 刚按下：记录开始时间
                escDownStart = std::chrono::steady_clock::now();
            } else {
                // 持续按下：检查是否达到长按阈值
                auto now = std::chrono::steady_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - escDownStart).count();
                if (duration >= ESC_LONG_PRESS_MS) {
                    escWasDown = escIsDown;   // 保持 escWasDown=true，避免松手时再误判
                    return EscAction::Exit;    // 长按 → 退出程序
                }
            }
        } else {
            if (escWasDown) {
                // 刚松开：检查是否短按
                escWasDown = false;
                auto now = std::chrono::steady_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - escDownStart).count();
                if (duration < ESC_LONG_PRESS_MS) {
                    return EscAction::Back;   // 短按 → 返回上一级
                }
                // 长按后松开：忽略（已触发过退出）
            }
        }

        escWasDown = escIsDown;
        return EscAction::None;
    }

    // 重置一局游戏：把蛇放在地图中央，长度 3，朝右
    void resetGame() {
        snake.clear();
        int cx = MAP_WIDTH / 2;
        int cy = MAP_HEIGHT / 2;
        // 初始蛇身：头在中，向左依次排开（即向右前进）
        snake.push_back({ cx,     cy });   // 头
        snake.push_back({ cx - 1, cy });
        snake.push_back({ cx - 2, cy });   // 尾
        dir = Direction::Right;
        score = 0;
        totalTicks = 0;
        lastRank = 0;            // 新一局重置本局排名
        state = GameState::Running;
    }

    // 用空格把指定矩形区域刷掉（用于清除上局 GAME OVER / 排行榜 残留）
    void clearArea(int x, int y, int w, int h) const {
        for (int row = 0; row < h; ++row) {
            setCursorPosition(x, y + row);
            for (int col = 0; col < w; ++col) std::cout << ' ';
        }
    }

    // 根据当前方向，返回一帧对应的“基础间隔毫秒数”
    // 【===修改===】加模式分支：
    //   * 积分赛：忽略 score，返回难度对应的固定毫秒（无加速）
    //   * 排位赛：沿用旧公式 180 - score*8，下限 50ms
    int currentDelayMs() const {
        if (currentMode == GameMode::ScoreMode) {
            return difficultyDelayMs(currentDifficulty);
        }
        // 排位赛：分数越高间隔越短（速度越快），最低不低于 50ms
        int d = 180 - score * 8;
        if (d < 50) d = 50;
        return d;
    }

    // 画地图边框：用 '#' 作为外圈
    void drawFrame() const {
        WORD wallColor = FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        // 上边框
        for (int x = 0; x < MAP_WIDTH + 2; ++x) drawChar(x, 0, '#', wallColor);
        // 下边框
        for (int x = 0; x < MAP_WIDTH + 2; ++x) drawChar(x, MAP_HEIGHT + 1, '#', wallColor);
        // 左右边框
        for (int y = 0; y < MAP_HEIGHT + 2; ++y) {
            drawChar(0, y, '#', wallColor);
            drawChar(MAP_WIDTH + 1, y, '#', wallColor);
        }
    }

    // 在地图内随机生成一个不在蛇身上的食物
    void spawnFood() {
        // 收集所有空闲点
        std::vector<Point> empty;
        empty.reserve(MAP_WIDTH * MAP_HEIGHT);
        for (int y = 1; y <= MAP_HEIGHT; ++y) {
            for (int x = 1; x <= MAP_WIDTH; ++x) {
                Point p{ x, y };
                // 用 std::find 判断是否与蛇身重合
                if (std::find(snake.begin(), snake.end(), p) == snake.end()) {
                    empty.push_back(p);
                }
            }
        }
        if (empty.empty()) {
            // 地图被蛇填满 = 玩家通关
            endGame();
            return;
        }
        std::uniform_int_distribution<size_t> dist(0, empty.size() - 1);
        food = empty[dist(rng)];
    }

    // 读取并处理键盘输入：使用 GetAsyncKeyState 进行非阻塞检测
    // GetAsyncKeyState 返回值的最高位(0x8000)为 1 表示键当前处于按下状态
    // 这种方式每帧直接查询键位，不会阻塞主循环
    void handleInput() {
        // ESC 短按 = 请求返回主菜单；长按 = 立即退出程序
        EscAction esc = handleEsc();
        if (esc == EscAction::Back) {
            requestReturnToMenu = true;
            return;                          // 不再处理其他输入
        } else if (esc == EscAction::Exit) {
            std::exit(0);
        }

        // 方向键：↑↓←→  按下即换方向
        // 由于 tryChangeDir 对同方向是幂等的，长按不会出问题
        if (GetAsyncKeyState(VK_UP) & 0x8000) tryChangeDir(Direction::Up);
        if (GetAsyncKeyState(VK_DOWN) & 0x8000) tryChangeDir(Direction::Down);
        if (GetAsyncKeyState(VK_LEFT) & 0x8000) tryChangeDir(Direction::Left);
        if (GetAsyncKeyState(VK_RIGHT) & 0x8000) tryChangeDir(Direction::Right);

        // 空格键：暂停 / 继续。需要检测"按下"边沿，避免长按时反复切换
        // 用静态变量记录上次的按下状态
        static bool spaceWasDown = false;
        bool spaceIsDown = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        if (spaceIsDown && !spaceWasDown) {
            if (state == GameState::Running) {
                state = GameState::Paused;
                drawInfoLine();  // 立即刷新提示文字
            }
            else if (state == GameState::Paused) {
                state = GameState::Running;
                drawInfoLine();
            }
        }
        spaceWasDown = spaceIsDown;
    }

    // 等待任意键被按下：用于游戏结束后等待玩家按键返回主菜单
    // 轮询常见虚拟键码（字母、数字、功能键、方向键、空格、回车、ESC），
    // 检测到按键后再等待其释放，避免同一键被算作多次触发
    void waitForAnyKey() {
        // 覆盖大多数玩家可能按下的键
        // 注意：VK_ESCAPE 也保留在列表里——handleEsc 会先一步处理 ESC，
        // 短按 ESC 直接返回（回到主菜单），长按 ESC 立即退出程序
        static const int commonKeys[] = {
            VK_SPACE, VK_RETURN, VK_ESCAPE, VK_TAB, VK_BACK, VK_SHIFT,
            VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT,
            VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6,
            VK_F7, VK_F8, VK_F9, VK_F10, VK_F11, VK_F12,
            'A','B','C','D','E','F','G','H','I','J','K','L','M',
            'N','O','P','Q','R','S','T','U','V','W','X','Y','Z',
            '0','1','2','3','4','5','6','7','8','9'
        };

        // 先等一个新键被按下
        bool detected = false;
        while (!detected) {
            // 轮询期间也响应 ESC：短按返回主菜单，长按直接退出
            EscAction esc = handleEsc();
            if (esc == EscAction::Back) {
                return;                          // 返回主菜单（外层 playOneGame 会清理）
            } else if (esc == EscAction::Exit) {
                std::exit(0);
            }
            for (int vk : commonKeys) {
                if (GetAsyncKeyState(vk) & 0x8000) {
                    detected = true;
                    break;
                }
            }
            if (!detected) {
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        }

        // 再等待该键被释放（简单防抖）
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        while (true) {
            // 释放等待期间也响应 ESC：用户改主意想退就直接退
            EscAction esc = handleEsc();
            if (esc == EscAction::Back) {
                return;
            } else if (esc == EscAction::Exit) {
                std::exit(0);
            }
            bool anyDown = false;
            for (int vk : commonKeys) {
                if (GetAsyncKeyState(vk) & 0x8000) { anyDown = true; break; }
            }
            if (!anyDown) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    // 切换方向：禁止 180° 反向掉头
    // Direction 枚举按 ↑→↓← 顺时针为 0/1/2/3，所以"恰好相反"的两个方向枚举值相差 2：
    //   Up(0)   ↔  Down(2)        |   Right(1)  ↔  Left(3)
    // 因此 |dir - newDir| == 2 就是 180° 反向，必须禁止（否则蛇会瞬间撞自己 = Game Over）
    // 90° 转向差值为 1 或 3，相同方向差值为 0，都不会等于 2，合法放行
    void tryChangeDir(Direction newDir) {
        if (state != GameState::Running) return;
        if (std::abs(static_cast<int>(dir) - static_cast<int>(newDir)) == 2) return;
        dir = newDir;
    }

    // 推进一帧：移动蛇、判断吃食物、撞墙、撞自己
    void update() {
        // 根据当前方向计算新蛇头坐标
        Point head = snake.front();
        switch (dir) {
        case Direction::Up:    head.y -= 1; break;
        case Direction::Down:  head.y += 1; break;
        case Direction::Left:  head.x -= 1; break;
        case Direction::Right: head.x += 1; break;
        }

        // 撞墙判定：注意地图有效范围是 x∈[1, MAP_WIDTH], y∈[1, MAP_HEIGHT]
        if (head.x < 1 || head.x > MAP_WIDTH ||
            head.y < 1 || head.y > MAP_HEIGHT) {
            endGame();
            return;
        }

        // 撞自身判定：蛇头撞到身体的任意一节（注意：尾巴此刻还没移走，
        // 允许在"刚好追到尾巴"这一帧继续前进，所以要排除最后一节；
        // 但为了简单且符合多数实现，这里直接判定整个身体，安全第一）
        for (size_t i = 0; i < snake.size(); ++i) {
            if (snake[i] == head) {
                endGame();
                return;
            }
        }

        bool eat = (head == food);
        // 在头部插入新节点
        snake.insert(snake.begin(), head);

        if (eat) {
            ++score;
            spawnFood();
        }
        else {
            // 没吃到：把旧尾巴从数组里删掉，并擦掉屏幕上对应那一格。
            // 否则旧的 'O' 字符会留在原地，蛇每走一格就多一段残影，看起来像在"越走越长"。
            // 注意：必须在 pop_back 之前记录旧尾巴坐标，因为 pop_back 之后那一格就没了
            Point oldTail = snake.back();
            snake.pop_back();
            drawChar(oldTail.x, oldTail.y, ' ',
                FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        }

        ++totalTicks;
        // 注意：此处不再 sleep。节奏由 run() 主循环中的时间累加器统一控制，
        // 这样可以保持高频键盘轮询（~10ms），方向键响应即时。
    }

    // 绘制游戏画面：蛇、食物、状态栏
    void render() {
        // 画蛇：身体用 'O'，头用 '@'
        WORD bodyColor = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        WORD headColor = FOREGROUND_GREEN | FOREGROUND_RED | FOREGROUND_INTENSITY;
        WORD foodColor = FOREGROUND_RED | FOREGROUND_INTENSITY;

        for (size_t i = 0; i < snake.size(); ++i) {
            const auto& p = snake[i];
            char ch = (i == 0) ? '@' : 'O';
            WORD  cl = (i == 0) ? headColor : bodyColor;
            // 坐标 +1 是因为边框占了第 0 行 / 第 0 列
            drawChar(p.x, p.y, ch, cl);
        }

        // 画食物
        drawChar(food.x, food.y, '*', foodColor);

        drawInfoLine();
    }

    // 状态栏：分数、提示信息
    void drawInfoLine() const {
        // 状态栏文字用单行清空再重写，避免残留
        std::string info = "  得分: " + std::to_string(score)
            + "    速度: " + std::to_string(1000 / currentDelayMs()) + " 格/秒";
        if (!topScores.empty()) {
            info += "    最高分: " + std::to_string(topScores.front().score);
        }
        // 【===修改===】原"任意键重开"改成"任意键回主菜单"，配合新流程
        if (state == GameState::Paused)  info += "      [已暂停 - 空格继续   ESC 短按回主菜单 / 长按退出]";
        if (state == GameState::GameOver) info += "      [游戏结束 - 任意键重开   ESC 短按回主菜单 / 长按退出]";

        // 状态栏放在边框下方一行，用暗灰色显示
        drawString(0, INFO_LINE, std::string(MAP_WIDTH + 2, ' '),
            FOREGROUND_INTENSITY);
        drawString(0, INFO_LINE, info, FOREGROUND_INTENSITY);
        resetColor();
    }

    // 游戏结束画面：用醒目的红色字显示
    void renderGameOver() {
        // 先清掉中央的蛇身残留（蛇死时整条身段还停在地图上，文字会从
        // 字符间隙里漏出来，看着像"花"），再画 GAME OVER / 排行榜
        clearArea(0, MAP_HEIGHT / 2, MAP_WIDTH + 2, 10);

        WORD red = FOREGROUND_RED | FOREGROUND_INTENSITY;
        std::string msg = "  *** GAME OVER  最终得分: "
            + std::to_string(score) + " ***";
        drawString(2, MAP_HEIGHT / 2, msg, red);
        drawInfoLine();
        drawRanking(lastRank);   // 排行榜紧跟在 GAME OVER 提示下方
    }

    // 统一处理“游戏结束”：写入排行榜 → 持久化 → 切换状态 → 渲染
    void endGame() {
        state = GameState::GameOver;
        lastRank = tryInsertScore(score);   // 返回 0 表示未进 SAVE_TOP_N（前 10）
        saveTopScores();                    // 立即落盘，下次启动还能看到
        renderGameOver();
    }

    // ============== 排行榜 ==============

    // 获取当前本地时间字符串，格式 "YYYY-MM-DD HH:MM:SS"，用于历史记录的时间戳
    std::string getCurrentDateTime() const {
        std::time_t now = std::time(nullptr);
        std::tm t;
        localtime_s(&t, &now);
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
        return std::string(buf);
    }

    // 从当前模式对应的 dat 文件读取历史记录到 topScores
    //   文件格式：每行 "YYYY-MM-DD HH:MM:SS|score"
    //   文件是死亡日志，条数不限（可能几千几万条）；
    //   全部读入后按分数降序排序，截断到 SAVE_TOP_N 即可。
    //   向后兼容：旧版只存裸数字的 history.dat 也能读，没有日期的会标记为 "(旧记录)"
    //   文件不存在 / 解析失败都安全降级为空表
    void loadTopScores() {
        topScores.clear();
        std::ifstream fin(rankFilePath);
        if (!fin.is_open()) return;        // 第一次运行还没文件，直接空榜
        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty()) continue;
            ScoreEntry entry;
            size_t sep = line.find('|');
            if (sep != std::string::npos) {
                // 新格式：日期|分数
                entry.date = line.substr(0, sep);
                try { entry.score = std::stoi(line.substr(sep + 1)); }
                catch (...) { continue; }   // 解析失败的行直接跳过
            }
            else {
                // 旧格式：只有分数，日期用占位符标记
                try { entry.score = std::stoi(line); }
                catch (...) { continue; }
                entry.date = "(旧记录)";
            }
            topScores.push_back(entry);
        }
        // 按分数降序排好，并截断到 SAVE_TOP_N（保留前 10 高，足够历史参考）
        std::sort(topScores.begin(), topScores.end(),
            [](const ScoreEntry& a, const ScoreEntry& b) {
                return a.score > b.score;
            });
        if ((int)topScores.size() > SAVE_TOP_N) topScores.resize(SAVE_TOP_N);
    }

    // 把"本局死亡记录"追加到当前模式对应的 dat 文件（每行 "日期|分数"）
    // 关键：使用追加模式（std::ios::app）——不论本局分数是否进了前 10，
    //      这一次死亡都会被记录到文件里，不会丢失。
    // 同时显式 flush + close，确保数据落盘后再返回，
    // 避免游戏异常退出时缓冲区里的数据丢失
    void saveTopScores() const {
        std::ofstream fout(rankFilePath, std::ios::app);
        if (!fout.is_open()) return;        // 权限不足时静默失败，不影响游戏
        fout << getCurrentDateTime() << '|' << score << '\n';
        fout.flush();   // 强制把 C++ 流缓冲区刷到 OS
        fout.close();   // 显式关闭，触发 OS 层的 fsync
    }

    // 把分数 s 尝试插入榜中。
    // 返回值：1 表示第 1 名，2 表示第 2 名，依此类推；0 表示未上榜
    int tryInsertScore(int s) {
        // 构造新条目：分数 + 当前时间戳
        ScoreEntry entry;
        entry.score = s;
        entry.date = getCurrentDateTime();

        // 找到第一个 e.score < s 的位置，s 应该插在它前面
        auto it = std::find_if(topScores.begin(), topScores.end(),
            [s](const ScoreEntry& e) { return s > e.score; });
        topScores.insert(it, entry);                       // 即使在末尾也合法
        // 截断到 SAVE_TOP_N：保留前 10 高，超出部分丢弃
        if ((int)topScores.size() > SAVE_TOP_N) topScores.resize(SAVE_TOP_N);

        // 计算新分数排在第几名（0 表示未进 SAVE_TOP_N）
        // 用 score + date 双键匹配，确保刚好找到刚插入的那条
        auto pos = std::find_if(topScores.begin(), topScores.end(),
            [&](const ScoreEntry& e) {
                return e.score == entry.score && e.date == entry.date;
            });
        int rank = (int)(pos - topScores.begin()) + 1;
        if (rank > SAVE_TOP_N) return 0;
        return rank;
    }

    // 在游戏结束画面下方绘制历史排行榜
    // highlightRank: 本局获得的排名（0 = 未上榜，1..SAVE_TOP_N 表示进了前 10）
    // 只展示前 DISPLAY_TOP_N 条；6~10 名不展示在排行榜上，但会在末尾追加一行"进入前 10"提示
    void drawRanking(int highlightRank) const {
        WORD dim  = FOREGROUND_INTENSITY;                                      // 灰色
        WORD gold = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;  // 金色
        WORD name = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;  // 青色
        WORD hot  = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;  // 高亮色

        // 标题：明确告知展示的是前 5，存档是前 10
        // 居中显示：标题控制台显示宽 45 列（7 ASCII + 5×2 中文 + 7 ASCII + 1 + 3 + 1 + 1 + 2 + 1 + 5×2 + 1 + 3 + 1 + 2 + 3 = 45）
        const int RANK_TITLE_WIDTH = 45;
        int titleCol = (MAP_WIDTH - RANK_TITLE_WIDTH) / 2;
        if (titleCol < 2) titleCol = 2;
        drawString(titleCol, MAP_HEIGHT / 2 + 2,
            "  ===  历史排行榜 TOP 5  (存档保留前 10)  ===", name);

        if (topScores.empty()) {
            drawString(2, MAP_HEIGHT / 2 + 3, "  (暂无记录)", dim);
            return;
        }

        // 奖牌 emoji（前 5 名）
        static const char* medals[] = { "①", "②", "③", "④", "⑤" };

        // 只渲染前 DISPLAY_TOP_N 条（这里取 min 防止不足 5 条时越界）
        int rows = (int)topScores.size() < DISPLAY_TOP_N
                 ? (int)topScores.size()
                 : DISPLAY_TOP_N;

        for (int i = 0; i < rows; ++i) {
            WORD color = dim;
            // 第 1 名金牌，2~3 名银/铜，其余灰色
            if (i == 0)      color = gold;
            else if (i == 1) color = FOREGROUND_INTENSITY;
            else             color = dim;

            // 本局刚打出的那一行（且名次在前 5 显示范围内）用醒目色
            if ((i + 1) == highlightRank) {
                color = hot;
            }

            std::ostringstream oss;
            oss << "  " << medals[i] << "  第" << (i + 1) << "名   "
                << std::setw(4) << topScores[i].score << " 分   "
                << topScores[i].date
                << ((i + 1) == highlightRank ? "   <-- 新纪录！" : "");
            drawString(2, MAP_HEIGHT / 2 + 3 + i, oss.str(), color);
        }

        // 进入前 10 但未进入展示前 5：在展示区下方单独追加一行"进入前 10！"提示
        // 前导空格用 6（比之前 8 少 2），整体宽度从 60 列收到 58 列，
        // 适配 60 列宽地图时不溢出右边界；缩进仍能跟前 5 名的奖牌列对齐
        if (highlightRank >= DISPLAY_TOP_N + 1 && highlightRank <= SAVE_TOP_N) {
            std::ostringstream oss;
            oss << "      第" << highlightRank << "名   "
                << std::setw(4) << topScores[highlightRank - 1].score << " 分   "
                << topScores[highlightRank - 1].date
                << "   <-- 进入前 10！";
            // 显示在展示前 5 的最后一行下方
            drawString(2, MAP_HEIGHT / 2 + 3 + rows, oss.str(), hot);
        }
    }

    // 隐藏排行榜 + GAME OVER 区域：把那块从屏幕上彻底抹掉
    //   用于玩家按任意键返回主菜单前的清理
    //   * 纵向：MAP_HEIGHT/2 起 9 行，覆盖 GAME OVER 文字 + 标题 + 前 5 名 + "进入前 10"提示
    //   * 横向：MAP_WIDTH + 2 列（地图全宽 + 边框），保证 60 列宽地图也能彻底清干净
    void hideRanking() const {
        clearArea(0, MAP_HEIGHT / 2, MAP_WIDTH + 2, 9);
    }

    // ============== 【===新增===】菜单系统 ==============

    // 【===新增===】根据当前模式+难度算出对应的 dat 文件完整路径
    //   排位赛  → rank_ranked.dat
    //   积分赛  → rank_easy.dat / rank_normal.dat / rank_hard.dat
    // 调用时机：构造函数、用户切换模式/难度时
    void updateRankFilePath() {
        char exePath[MAX_PATH] = { 0 };
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string dir(exePath);
        size_t pos = dir.find_last_of("\\/");
        if (pos != std::string::npos) dir.resize(pos + 1);
        else                        dir.clear();

        const char* fileName = nullptr;
        if (currentMode == GameMode::RankedMode) {
            fileName = "rank_ranked.dat";
        } else {
            switch (currentDifficulty) {
                case Difficulty::Easy:   fileName = "rank_easy.dat";   break;
                case Difficulty::Normal: fileName = "rank_normal.dat"; break;
                case Difficulty::Hard:   fileName = "rank_hard.dat";   break;
            }
        }
        rankFilePath = dir + fileName;
    }

    // 【===新增===】算出 game_config.dat 的完整路径
    //   同样用 GetModuleFileNameA 钉死在 .exe 同目录
    void updateConfigFilePath() {
        char exePath[MAX_PATH] = { 0 };
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string dir(exePath);
        size_t pos = dir.find_last_of("\\/");
        if (pos != std::string::npos) dir.resize(pos + 1);
        else                        dir.clear();
        configFilePath = dir + "game_config.dat";
    }

    // 【===新增===】从 game_config.dat 读回上次保存的 mode / difficulty
    //   文件不存在 / 解析失败 / 数值越界 都安全降级为默认值（ScoreMode + Normal）
    //   这样第一次运行、文件被误删、手动改坏都不会崩
    void loadConfig() {
        std::ifstream fin(configFilePath);
        if (!fin.is_open()) return;     // 首次运行没文件，使用默认
        int mode = -1, diff = -1;
        fin >> mode >> diff;
        if (mode == 0 || mode == 1)        currentMode      = (GameMode)mode;
        if (diff >= 0 && diff <= 2)        currentDifficulty = (Difficulty)diff;
    }

    // 【===新增===】把当前 mode / difficulty 写回 game_config.dat
    //   写入时机：用户在设置菜单切换模式/难度的瞬间，立即落盘
    //   这样下次启动时，updateRankFilePath + loadTopScores 拿到的就是用户上次的选择
    //   写失败（如权限不足）静默忽略，不影响游戏
    void saveConfig() const {
        std::ofstream fout(configFilePath);
        if (!fout.is_open()) return;
        fout << (int)currentMode << '\n';
        fout << (int)currentDifficulty << '\n';
        fout.close();
    }

    // 【===新增===】清空地图框内区域（菜单/游戏切换时调用）
    void clearMenuArea() const {
        clearArea(1, 1, MAP_WIDTH, MAP_HEIGHT);
    }

    // 【===新增===】重置所有菜单按键的边沿检测状态
    //   切换菜单屏幕时调用，避免上一屏幕残留的"按下"状态在新屏幕里误触发
    //   注意：escWasDown 不在这里重置——它跨菜单共享，保证 ESC 全局只触发一次
    void resetMenuEdgeState() {
        key1WasDown = false;
        key2WasDown = false;
        key3WasDown = false;
        keyAWasDown = false;
        keyBWasDown = false;
    }

    // 【===新增===】绘制主菜单（在地图框内居中）
    void drawMainMenu() const {
        WORD titleColor = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        WORD optColor   = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        WORD infoColor  = FOREGROUND_INTENSITY;
        WORD lineColor  = FOREGROUND_BLUE | FOREGROUND_INTENSITY;

        int cx = MAP_WIDTH / 2;  // 列 20 ≈ 居中

        // 标题
        drawString(cx - 8, 4, "  C++ 贪吃蛇  ", titleColor);

        // 三个选项
        drawString(cx - 10, 6, "[1] 开 始 游 戏",  optColor);
        drawString(cx - 10, 7, "[2] 游戏模式设置",  optColor);
        drawString(cx - 10, 8, "[3] 退 出 程 序",  optColor);

        // 分隔线
        drawString(cx - 10, 10, "────────────────", lineColor);

        // 当前状态
        drawString(cx - 10, 11, "  当前模式: " + modeLabel(),        infoColor);
        drawString(cx - 10, 12, "  当前难度: " + difficultyLabel(),   infoColor);
        // 最高分：取当前 mode/difficulty 对应排行榜的第一名（topScores 已按分数降序）；
        // 没有任何记录时显示"暂无记录"。比直接暴露 .dat 文件名更友好。
        std::string highScoreText = "暂无记录";
        if (!topScores.empty()) {
            highScoreText = std::to_string(topScores.front().score) + " 分";
        }
        drawString(cx - 10, 13, "  最高分:   " + highScoreText,      infoColor);

        // 分隔线
        drawString(cx - 10, 15, "────────────────", lineColor);

        // 操作提示
        drawString(cx - 12, 17, "  按数字键选择，ESC 短按/长按退出程序", infoColor);
    }

    // 【===新增===】绘制游戏模式设置子菜单
    void drawSettingsMenu() const {
        WORD titleColor  = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        WORD optColor    = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        WORD grayColor   = FOREGROUND_INTENSITY;
        WORD infoColor   = FOREGROUND_INTENSITY;
        WORD lineColor   = FOREGROUND_BLUE | FOREGROUND_INTENSITY;

        // 标题
        drawString(MAP_WIDTH / 2 - 6, 3, "  游戏模式设置  ", titleColor);

        // 当前状态
        drawString(2, 5, "  当前模式: " + modeLabel(),       infoColor);
        drawString(2, 6, "  当前难度: " + difficultyLabel(),  infoColor);

        // 分隔线（长度跟随 MAP_WIDTH，避免 60 列地图里 24 短横太短；
        //             注：`─` 是多字节字符，无法做单字面量重复，所以用 ASCII `-`）
        drawString(2, 8, std::string(MAP_WIDTH / 2 + 10, '-'), lineColor);

        // 模式切换
        drawString(2, 9, "切换游戏模式:", titleColor);
        std::string scoreStr = "  [A] 积分赛 (无加速、固定速度)";
        std::string rankStr  = "  [B] 排位赛 (分数越高越快)";
        if (currentMode == GameMode::ScoreMode) {
            scoreStr += "  <-- 当前";
            drawString(2, 10, scoreStr, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
            drawString(2, 11, rankStr,  optColor);
        } else {
            rankStr += "  <-- 当前";
            drawString(2, 10, scoreStr, optColor);
            drawString(2, 11, rankStr,  FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        }

        // 难度设置
        drawString(2, 13, "设置积分赛难度:", titleColor);
        std::string easyStr   = "  [1] 简单";
        std::string normalStr = "  [2] 普通";
        std::string hardStr   = "  [3] 困难";
        if (currentMode == GameMode::RankedMode) {
            // 排位赛时难度灰显，不可改
            easyStr   += "  (排位赛不可用)";
            normalStr += "  (排位赛不可用)";
            hardStr   += "  (排位赛不可用)";
            drawString(2, 14, easyStr,   grayColor);
            drawString(2, 15, normalStr, grayColor);
            drawString(2, 16, hardStr,   grayColor);
        } else {
            // 积分赛时高亮当前难度
            if (currentDifficulty == Difficulty::Easy)   easyStr   += "  <-- 当前";
            if (currentDifficulty == Difficulty::Normal) normalStr += "  <-- 当前";
            if (currentDifficulty == Difficulty::Hard)   hardStr   += "  <-- 当前";
            drawString(2, 14, easyStr,   optColor);
            drawString(2, 15, normalStr, optColor);
            drawString(2, 16, hardStr,   optColor);
        }

        // 返回提示（加 2 个前导空格，让 [ESC] 跟上面 [A] [1] 的方括号对齐；
        //             末尾"退出"即可，不重复"程序"避免和主菜单 [3] 退出程序 重复）
        drawString(2, 18, "  [ESC] 短按返回主菜单 / 长按退出程序 ", infoColor);
    }

    // 【===新增===】主菜单循环。阻塞直到用户按 1/2/3 或 ESC
    //   ESC 在主菜单：短按 / 长按 都视为退出程序（主菜单已是顶级）
    MenuResult runMainMenu() {
        drawMainMenu();
        resetMenuEdgeState();

        while (true) {
            // ESC 在主菜单：短按 / 长按 都视为退出程序（主菜单已是顶级）
            EscAction esc = handleEsc();
            if (esc == EscAction::Back || esc == EscAction::Exit) {
                return MenuResult::ExitProgram;
            }

            // 1 开始游戏
            bool k1 = (GetAsyncKeyState('1') & 0x8000) != 0;
            if (k1 && !key1WasDown) return MenuResult::StartGame;
            key1WasDown = k1;

            // 2 设置
            bool k2 = (GetAsyncKeyState('2') & 0x8000) != 0;
            if (k2 && !key2WasDown) return MenuResult::ShowSettings;
            key2WasDown = k2;

            // 3 退出
            bool k3 = (GetAsyncKeyState('3') & 0x8000) != 0;
            if (k3 && !key3WasDown) return MenuResult::ExitProgram;
            key3WasDown = k3;

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    // 【===新增===】设置子菜单循环。阻塞直到用户操作（A/B 切模式、1/2/3 切难度、ESC 返回主菜单）
    //   ESC 在子菜单里：短按 = 返回主菜单，长按 = 退出程序——由 handleEsc() 统一处理。
    void runSettingsMenu() {
        clearMenuArea();
        drawSettingsMenu();
        resetMenuEdgeState();

        while (true) {
            // ESC 短按 = 返回主菜单；长按 = 退出程序
            EscAction esc = handleEsc();
            if (esc == EscAction::Back) {
                return;   // 返回主菜单
            } else if (esc == EscAction::Exit) {
                std::exit(0);
            }

            // A 切到积分赛
            bool kA = (GetAsyncKeyState('A') & 0x8000) != 0;
            if (kA && !keyAWasDown) {
                if (currentMode != GameMode::ScoreMode) {
                    currentMode = GameMode::ScoreMode;
                    saveConfig();                 // 【===新增===】立即把新模式落盘
                    updateRankFilePath();
                    loadTopScores();
                    clearMenuArea();
                    drawSettingsMenu();
                }
            }
            keyAWasDown = kA;

            // B 切到排位赛
            bool kB = (GetAsyncKeyState('B') & 0x8000) != 0;
            if (kB && !keyBWasDown) {
                if (currentMode != GameMode::RankedMode) {
                    currentMode = GameMode::RankedMode;
                    saveConfig();                 // 【===新增===】立即把新模式落盘
                    updateRankFilePath();
                    loadTopScores();
                    clearMenuArea();
                    drawSettingsMenu();
                }
            }
            keyBWasDown = kB;

            // 1 简单（仅积分赛生效）
            bool k1 = (GetAsyncKeyState('1') & 0x8000) != 0;
            if (k1 && !key1WasDown) {
                if (currentMode == GameMode::ScoreMode && currentDifficulty != Difficulty::Easy) {
                    currentDifficulty = Difficulty::Easy;
                    saveConfig();                 // 【===新增===】立即把新难度落盘
                    updateRankFilePath();
                    loadTopScores();
                    clearMenuArea();
                    drawSettingsMenu();
                }
            }
            key1WasDown = k1;

            // 2 普通
            bool k2 = (GetAsyncKeyState('2') & 0x8000) != 0;
            if (k2 && !key2WasDown) {
                if (currentMode == GameMode::ScoreMode && currentDifficulty != Difficulty::Normal) {
                    currentDifficulty = Difficulty::Normal;
                    saveConfig();                 // 【===新增===】立即把新难度落盘
                    updateRankFilePath();
                    loadTopScores();
                    clearMenuArea();
                    drawSettingsMenu();
                }
            }
            key2WasDown = k2;

            // 3 困难
            bool k3 = (GetAsyncKeyState('3') & 0x8000) != 0;
            if (k3 && !key3WasDown) {
                if (currentMode == GameMode::ScoreMode && currentDifficulty != Difficulty::Hard) {
                    currentDifficulty = Difficulty::Hard;
                    saveConfig();                 // 【===新增===】立即把新难度落盘
                    updateRankFilePath();
                    loadTopScores();
                    clearMenuArea();
                    drawSettingsMenu();
                }
            }
            key3WasDown = k3;

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    // 【===修改===】玩一局游戏。返回 PlayResult：
    //   Restart       - 自然死亡，玩家按任意键后直接重开
    //   ReturnToMenu  - 短按 ESC 主动返回主菜单
    PlayResult playOneGame() {
        // 模式/难度可能在设置菜单里被改过，重新加载对应 dat
        updateRankFilePath();
        loadTopScores();

        // 关键：每局开始都重置 snake / dir / score / state 等游戏状态。
        // 否则第二局起蛇还停在上一局"撞死"的位置，第一帧 update() 立刻又判 GameOver，
        // 表现为"游戏无法正常重启"。构造函数里也调过一次，但 playOneGame 不调就会留下脏数据。
        resetGame();

        clearArea(1, 1, MAP_WIDTH, MAP_HEIGHT);  // 【===新增===】清空上一屏幕（主菜单）残留
        drawFrame();
        spawnFood();
        render();

        // 调试：把当前模式 + 存档路径打到状态栏下方
        setCursorPosition(0, INFO_LINE + 1);
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_INTENSITY);
        std::cout << "  [模式: " << modeLabel() << " / " << difficultyLabel()
                  << "  存档: " << rankFileLabel() << "]";
        resetColor();

        using clock = std::chrono::steady_clock;
        auto lastTick = clock::now();

        while (true) {
            handleInput();

            // 短按 ESC 主动返回主菜单（不经过 GameOver 流程）
            if (requestReturnToMenu) {
                requestReturnToMenu = false;
                // 清理状态栏 + 模式行残留，避免回到主菜单后还有游戏文字显示
                drawString(0, INFO_LINE, std::string(MAP_WIDTH + 2, ' '),
                    FOREGROUND_INTENSITY);
                drawString(0, INFO_LINE + 1, std::string(MAP_WIDTH + 2, ' '),
                    FOREGROUND_INTENSITY);
                resetColor();
                return PlayResult::ReturnToMenu;
            }

            if (state == GameState::GameOver) {
                // 死亡 → 等待任意键（任意键都吃；ESC 短按走 handleEsc 返回菜单）
                waitForAnyKey();

                // 清掉 GAME OVER 文字 + 排行榜残留
                hideRanking();

                // 走"任意键"路径：直接重开下一局（保持当前 mode / difficulty）
                return PlayResult::Restart;
            }

            if (state == GameState::Running) {
                auto now = clock::now();
                int delay = currentDelayMs();
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTick).count();
                if (elapsed >= delay) {
                    lastTick = now;
                    update();
                    render();
                }
            }
            // 短睡让出 CPU，但保持 10ms 以内的轮询间隔保证方向响应即时
            // Paused 状态也走这里，所以空格键暂停/继续同样灵敏
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
};

// ============================================================
// 四、main 入口
// ============================================================
int main() {
    // 设置控制台代码页为 UTF-8，方便显示中文（控制台字体需为支持中文的等宽字体）
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    SnakeGame game;
    game.run();
    return 0;
}
