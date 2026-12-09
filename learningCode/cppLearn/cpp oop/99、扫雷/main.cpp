// ============================================================
//   main.cpp  --  主菜单循环 与 main 入口
//   ------------------------------------------------------------
//   本文件只负责:
//     - 控制台初始化 (UTF-8 代码页, VT 处理, 窗口标题)
//     - 主菜单 / 难度选择 / 排行榜 / 胜利结算 的渲染与事件循环
//     - 创建 MinesweeperGame 实例并启动一局
//   所有游戏逻辑都在 MinesweeperGame 中实现
//
//   菜单结构:
//     主菜单 (4 选项):  开始游戏 / 难度设置 / 排行榜 / 退出游戏
//       └─ 难度选择 (4 选项, Esc 取消):  初级 / 中级 / 高级 / 地狱
//     排行榜 (只读):    按任意键返回
//     胜利结算 (只读):  按任意键返回主菜单
//
//   持久化 (minesweeper.save, 与 exe 同目录):
//     LAST=<0..3>           -- 上次选中的难度 (启动时还原)
//     BEGINNER=t,t,t        -- 各难度前三短用时 (升序, 最多 3 个)
//     INTERMEDIATE=t,t,t
//     EXPERT=t,t,t
//     HELL=t,t,t
// ============================================================
#include "minesweeper.h"

#include <iostream>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <map>
#include <vector>
#include <cstdio>

// ============================================================
//   通用工具
// ============================================================

// 重复字符串 n 次 (用于 box-drawing 的 ─ 重复 N 列)
// 不能用 std::string(n, '─') 因为 '─' 是 UTF-8 多字节序列, 装不进 char
static std::string repeat(int n, const std::string& s) {
    std::string r;
    r.reserve(n * (int)s.size());
    for (int i = 0; i < n; ++i) r += s;
    return r;
}

// 排空残留事件 (从游戏返回主菜单时, 清掉队列里残留的按键 / 鼠标)
static void drainInput(ConsoleIO& con) {
    for (int i = 0; i < 64; ++i) {
        InputEvent ev = con.pollEvent();
        if (!ev.valid) break;
    }
}

// 计算 UTF-8 字符串的"视觉列宽":
//   - CJK 统一表意文字 (U+4E00..U+9FFF 等) = 2 列
//   - 全角符号 (U+3000..U+303F, U+FF00..U+FFEF) = 2 列
//   - 其他 (含 ASCII / 半角标点 / ✦ ★ 等) = 1 列
// 居中渲染必须按视觉列宽, 不能按字节数 (UTF-8 中文 3 字节但只占 2 列)
static int visibleLen(const std::string& s) {
    int n = 0;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x80) {                                // ASCII
            n += 1; i += 1;
        } else if (c < 0xC0) {                         // 孤立的续接字节, 跳过
            i += 1;
        } else if (c < 0xE0) {                         // 2 字节 UTF-8
            n += 1; i += 2;
        } else if (c < 0xF0) {                         // 3 字节 UTF-8
            int cp = ((c & 0x0F) << 12)
                   | (((unsigned char)s[i+1] & 0x3F) << 6)
                   |  ((unsigned char)s[i+2] & 0x3F);
            // CJK / 全角 = 2 列, 其余 (✦ ★ 等符号) = 1 列
            if ((cp >= 0x4E00 && cp <= 0x9FFF) ||      // CJK 统一
                (cp >= 0x3400 && cp <= 0x4DBF) ||      // CJK Ext-A
                (cp >= 0x3000 && cp <= 0x303F) ||      // CJK 符号
                (cp >= 0x3040 && cp <= 0x30FF) ||      // 平假 / 片假
                (cp >= 0xFF00 && cp <= 0xFFEF)) {      // 全角
                n += 2;
            } else {
                n += 1;
            }
            i += 3;
        } else {                                       // 4 字节 UTF-8
            n += 2; i += 4;
        }
    }
    return n;
}

// ============================================================
//   难度配置 / 名称 互转
// ============================================================
struct GameConfig {
    int         rows, cols, mines;
    Difficulty  diff;
    std::string name;
};

// 把 Difficulty 写盘用的大写 key, 顺序必须和枚举值一一对应
static const char* difficultyKey(Difficulty d) {
    switch (d) {
        case Difficulty::Beginner:     return "BEGINNER";
        case Difficulty::Intermediate: return "INTERMEDIATE";
        case Difficulty::Expert:       return "EXPERT";
        case Difficulty::Hell:         return "HELL";
    }
    return "BEGINNER";
}

// 读盘时把 key 反查回枚举. 未知 key 一律退回 Beginner (调用方再判断)
static Difficulty difficultyFromKey(const std::string& s) {
    if (s == "BEGINNER")     return Difficulty::Beginner;
    if (s == "INTERMEDIATE") return Difficulty::Intermediate;
    if (s == "EXPERT")       return Difficulty::Expert;
    if (s == "HELL")         return Difficulty::Hell;
    return Difficulty::Beginner;
}

// 用一个 Difficulty 还原出对应的默认棋盘参数 (用于从存档恢复)
static void applyDefaultForDifficulty(Difficulty d, GameConfig& cfg) {
    switch (d) {
        case Difficulty::Beginner:
            cfg = {9,  9,  10, Difficulty::Beginner,     "初级"};
            break;
        case Difficulty::Intermediate:
            cfg = {16, 16, 40, Difficulty::Intermediate, "中级"};
            break;
        case Difficulty::Expert:
            cfg = {16, 30, 99, Difficulty::Expert,       "高级"};
            break;
        case Difficulty::Hell:
            cfg = {20, 30, 150, Difficulty::Hell,        "地狱"};
            break;
    }
}

// ============================================================
//   排行榜 (每个难度独立保存前三短用时)
//   - times[d] 始终升序, 长度最多 3
//   - addTime 自动排序并裁剪
// ============================================================
struct Leaderboard {
    std::map<Difficulty, std::vector<int>> times;

    // 加入一个新成绩, 返回排名 (1..3); 未上榜返回 0
    int addTime(Difficulty d, int t) {
        auto& v = times[d];
        v.push_back(t);
        std::sort(v.begin(), v.end());
        if (v.size() > 3) v.resize(3);
        for (size_t i = 0; i < v.size(); ++i)
            if (v[i] == t) return (int)(i + 1);
        return 0;
    }

    std::vector<int> getTimes(Difficulty d) const {
        auto it = times.find(d);
        if (it == times.end()) return {};
        return it->second;
    }

    // ---- 存档: 一行一个 key=value ----
    // LAST=2
    // BEGINNER=98,120,150
    // INTERMEDIATE=200,250,300
    // EXPERT=...
    // HELL=...
    void save(const std::string& path, Difficulty last) const {
        std::ofstream f(path);
        if (!f) return;
        f << "LAST=" << (int)last << "\n";
        for (int i = 0; i < 4; ++i) {
            Difficulty d = (Difficulty)i;
            f << difficultyKey(d) << "=";
            auto it = times.find(d);
            if (it != times.end()) {
                for (size_t j = 0; j < it->second.size(); ++j) {
                    if (j > 0) f << ",";
                    f << it->second[j];
                }
            }
            f << "\n";
        }
    }

    // 读盘. 容错: 行格式错 / 数字非正 都忽略. lastOut 仅在 LAST 行存在且合法时被覆盖.
    void load(const std::string& path, Difficulty& lastOut) {
        std::ifstream f(path);
        if (!f) return;
        std::string line;
        while (std::getline(f, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);
            if (key == "LAST") {
                int idx = std::atoi(val.c_str());
                if (idx >= 0 && idx < 4) lastOut = (Difficulty)idx;
                continue;
            }
            // 用 round-trip 校验 key 是合法难度名, 避免误把乱写行当成绩
            if (difficultyKey(difficultyFromKey(key)) != key) continue;
            Difficulty d = difficultyFromKey(key);
            std::vector<int> v;
            std::stringstream ss(val);
            std::string item;
            while (std::getline(ss, item, ',')) {
                if (item.empty()) continue;
                int t = std::atoi(item.c_str());
                if (t > 0) v.push_back(t);
            }
            std::sort(v.begin(), v.end());
            if (v.size() > 3) v.resize(3);
            times[d] = v;
        }
    }
};

// ============================================================
//   当前难度配置 (跨菜单调用持久化, "难度设置" 修改后立即生效)
// ============================================================
static const std::string SAVE_PATH = "minesweeper.save";
static GameConfig g_currentConfig = {9, 9, 10, Difficulty::Beginner, "初级"};
static Leaderboard g_leaderboard;

// 把 g_currentConfig + g_leaderboard 一次性写盘
static void saveAll() {
    g_leaderboard.save(SAVE_PATH, g_currentConfig.diff);
}

// ============================================================
//   难度项的"展示信息" (主菜单 / 难度选择 / 排行榜 都复用)
// ============================================================
struct DifficultyInfo {
    Difficulty      diff;
    const char*     cn;        // 中文名 (3 字符宽, 用于列对齐)
    const char*     size;      // "9 × 9" 等
    int             mines;
    int             color;
    const char*     desc;      // 难度选择 hover 时显示
};

static const DifficultyInfo DIFF_TABLE[4] = {
    { Difficulty::Beginner,     "初  级", " 9 ×  9 ", 10,  Color::WIN,
      "新手入门 · 9 × 9 棋盘 · 10 雷" },
    { Difficulty::Intermediate, "中  级", "16 × 16 ", 40,  Color::YELLOW,
      "标准玩法 · 16 × 16 棋盘 · 40 雷" },
    { Difficulty::Expert,       "高  级", "16 × 30 ", 99,  Color::LOSE,
      "硬核挑战 · 16 × 30 棋盘 · 99 雷" },
    { Difficulty::Hell,         "地  狱", "20 × 30 ", 150, Color::MAGENTA,
      "极限挑战 · 20 × 30 棋盘 · 150 雷" },
};

static const DifficultyInfo& infoOf(Difficulty d) {
    for (const auto& it : DIFF_TABLE)
        if (it.diff == d) return it;
    return DIFF_TABLE[0];
}

// 根据枚举反查在 4 项表中的下标 (0..3)
static int indexOf(Difficulty d) {
    for (int i = 0; i < 4; ++i)
        if (DIFF_TABLE[i].diff == d) return i;
    return 0;
}

// 渲染单条 "1. 120秒" / "—" 字符串
static std::string formatRank(int rank, int seconds) {
    if (seconds <= 0) return "—";
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d. %3d 秒", rank, seconds);
    return std::string(buf);
}

// 渲染一整行前三成绩, 用空格拼接
static std::string formatLeaderboardLine(const std::vector<int>& top3) {
    std::string s;
    for (int i = 0; i < 3; ++i) {
        if (i > 0) s += "    ";
        s += formatRank(i + 1, i < (int)top3.size() ? top3[i] : 0);
    }
    return s;
}

// ============================================================
//   主菜单
//   ------------------------------------------------------------
//   4 个选项: [1] 开始游戏  [2] 难度设置  [3] 排行榜  [4] 退出游戏
//   顶部显示当前默认难度 + 该难度的最佳成绩
//   鼠标 hover 实时反色高亮
//   返回 0=开始游戏 1=难度设置 2=排行榜 3=退出游戏
// ============================================================
static int showMainMenu(ConsoleIO& con) {
    con.clear();
    con.hideCursor();
    int scrW, scrH;
    con.getSize(scrW, scrH);

    // ---- 4 个选项 ----
    struct Item {
        int         key;
        const char* cn;
        int         color;
    };
    static const Item items[4] = {
        {1, "开  始  游  戏", Color::WIN     },     // 绿: 主要操作
        {2, "难  度  设  置", Color::CYAN    },     // 青: 设置
        {3, "排  行  榜",     Color::YELLOW  },     // 黄: 展示
        {4, "退  出  游  戏", Color::LOSE    },     // 红: 退出
    };

    // ---- 框尺寸 ----
    const int INNER = 46;
    const int BOX_W = INNER + 2;                              // 48
    // 顶 + 空 + 标题 + 副标题 + 空 + 当前难度 + 分隔 + 空 + 4选项 + 空 + 底 = 13
    const int BOX_H = 13;
    const int TOTAL_H = BOX_H + 2;                            // 框外下方 1 空 + 1 prompt
    const int x0 = std::max(0, (scrW - BOX_W) / 2);
    const int y0 = std::max(0, (scrH - TOTAL_H) / 2);

    // ---- 工具 lambda ----
    auto put = [&](int x, int y, const std::string& s, int color) {
        con.setAttr(color);
        con.gotoxy(x, y);
        std::cout << s;
        con.reset();
    };
    auto center = [&](int y, const std::string& s, int color) {
        put(std::max(0, x0 + (BOX_W - visibleLen(s)) / 2), y, s, color);
    };
    auto row = [&](int y, const std::string& s, int color) {
        put(x0, y, s, color);
    };

    // ---- 框线 ----
    row(y0,             std::string("┌") + repeat(INNER, "─") + "┐", Color::BORDER);
    row(y0 + BOX_H - 1, std::string("└") + repeat(INNER, "─") + "┘", Color::BORDER);
    for (int y = y0 + 1; y < y0 + BOX_H - 1; ++y) {
        put(x0,             y, "│", Color::BORDER);
        put(x0 + BOX_W - 1, y, "│", Color::BORDER);
    }
    row(y0 + 6, std::string("├") + repeat(INNER, "─") + "┤", Color::BORDER);

    // ---- 标题区 ----
    center(y0 + 2, "✦  控 制 台 扫 雷  ✦", Color::TITLE);
    center(y0 + 3, "Console  Minesweeper", Color::HELP);

    // ---- 当前难度 (附带最佳成绩, 提示用户上次选择) ----
    std::vector<int> best = g_leaderboard.getTimes(g_currentConfig.diff);
    std::string cur = "当前难度: " + g_currentConfig.name
                    + "  " + std::to_string(g_currentConfig.rows) + " × "
                    + std::to_string(g_currentConfig.cols) + ",  "
                    + std::to_string(g_currentConfig.mines) + " 雷";
    if (!best.empty()) {
        cur += "   ★ 最佳: " + std::to_string(best[0]) + " 秒";
    }
    center(y0 + 5, cur, Color::STATUS);

    // ---- 选项行 ----
    std::string paddedItems[4];
    for (int i = 0; i < 4; ++i) {
        const auto& it = items[i];
        char buf[80];
        std::snprintf(buf, sizeof(buf), "  [%d]  %s", it.key, it.cn);
        std::string line(buf);
        int pad = (INNER - (int)line.size()) / 2;
        if (pad < 0) pad = 0;
        paddedItems[i] = std::string(pad, ' ')
                       + line
                       + std::string(INNER - (int)line.size() - pad, ' ');
    }
    auto drawItem = [&](int idx, bool hover) {
        const auto& it = items[idx];
        int attr = hover ? Color::cursorAttr(it.color) : it.color;
        put(x0 + 1, y0 + 8 + idx, paddedItems[idx], attr);
    };
    for (int i = 0; i < 4; ++i) drawItem(i, false);

    // ---- prompt ----
    const std::string prompt = "按 1-4 选择 (或点击), 4 退出:";
    int py = y0 + BOX_H + 1;
    center(py, prompt, Color::WHITE);
    con.showCursor();
    int px = x0 + (BOX_W - visibleLen(prompt)) / 2 + visibleLen(prompt);
    con.gotoxy(px, py);
    std::cout << std::flush;

    // ---- 事件循环 ----
    int hoverIdx = -1;
    while (true) {
        InputEvent ev = con.pollEvent();
        if (!ev.valid) {
            con.sleep(50);
            continue;
        }
        if (ev.isMouse) {
            int mx = ev.mouse.x, my = ev.mouse.y;
            int newHover = -1;
            if (mx >= x0 && mx <= x0 + BOX_W - 1) {
                int idx = my - (y0 + 8);
                if (idx >= 0 && idx < 4) newHover = idx;
            }
            if (newHover != hoverIdx) {
                if (hoverIdx != -1) drawItem(hoverIdx, false);
                if (newHover != -1) drawItem(newHover, true);
                hoverIdx = newHover;
                std::cout << std::flush;
            }
            if (ev.mouse.leftPress && newHover != -1) {
                drawItem(newHover, true);
                std::cout << std::flush;
                con.sleep(120);
                return newHover;
            }
            continue;
        }
        if (ev.isKey && ev.key >= '1' && ev.key <= '4') {
            con.gotoxy(px, py);
            con.setAttr(Color::WIN);
            std::cout << (char)ev.key;
            con.reset();
            std::cout << std::flush;
            con.sleep(150);
            return ev.key - '1';
        }
    }
}

// ============================================================
//   难度选择 (4 选项, Esc 取消)
//   ------------------------------------------------------------
//   - 4 个固定难度 (初级/中级/高级/地狱)
//   - 当前默认项尾部追加 "★" 标记
//   - 描述行随 hover 切换
//   - 底部 1 行展示 hover 项的前三短用时 (主排行榜预览)
//   - 返回 1-4 选中, 0 取消
// ============================================================
static int showDifficultyPicker(ConsoleIO& con) {
    con.clear();
    con.hideCursor();
    int scrW, scrH;
    con.getSize(scrW, scrH);

    const int INNER = 50;
    const int BOX_W = INNER + 2;                                      // 52
    // 顶 + 空 + 标题 + 副标题 + 空 + 分隔1 + 空 + 4选项 + 空 + 分隔2 + 描述 + 空 + 分隔3 + 排行 + 空 + 底 = 19
    const int BOX_H = 19;
    const int TOTAL_H = BOX_H;
    const int x0 = std::max(0, (scrW - BOX_W) / 2);
    const int y0 = std::max(0, (scrH - TOTAL_H) / 2);

    auto put = [&](int x, int y, const std::string& s, int color) {
        con.setAttr(color);
        con.gotoxy(x, y);
        std::cout << s;
        con.reset();
    };
    auto center = [&](int y, const std::string& s, int color) {
        put(std::max(0, x0 + (BOX_W - visibleLen(s)) / 2), y, s, color);
    };
    auto row = [&](int y, const std::string& s, int color) {
        put(x0, y, s, color);
    };

    // ---- 框线 + 3 条横向分隔 ----
    row(y0,             std::string("┌") + repeat(INNER, "─") + "┐", Color::BORDER);
    row(y0 + BOX_H - 1, std::string("└") + repeat(INNER, "─") + "┘", Color::BORDER);
    for (int y = y0 + 1; y < y0 + BOX_H - 1; ++y) {
        put(x0,             y, "│", Color::BORDER);
        put(x0 + BOX_W - 1, y, "│", Color::BORDER);
    }
    row(y0 + 5,  std::string("├") + repeat(INNER, "─") + "┤", Color::BORDER);  // 分隔1
    row(y0 + 12, std::string("├") + repeat(INNER, "─") + "┤", Color::BORDER);  // 分隔2
    row(y0 + 15, std::string("├") + repeat(INNER, "─") + "┤", Color::BORDER);  // 分隔3

    // ---- 标题区 ----
    center(y0 + 2, "✦  选  择  难  度  ✦", Color::TITLE);
    center(y0 + 3, "Choose  Difficulty",    Color::HELP);

    // ---- 4 个选项 (基线 + ★ + 居中) ----
    std::string baseline[4];
    int maxBaseLen = 0;
    for (int i = 0; i < 4; ++i) {
        const auto& it = DIFF_TABLE[i];
        char buf[80];
        std::snprintf(buf, sizeof(buf), "  [%d]  %s   %s   %d 雷",
                      i + 1, it.cn, it.size, it.mines);
        baseline[i] = buf;
        int len = visibleLen(baseline[i]);
        if (len > maxBaseLen) maxBaseLen = len;
    }
    std::string paddedItems[4];
    for (int i = 0; i < 4; ++i) {
        std::string line = baseline[i];
        line.append(maxBaseLen - visibleLen(line), ' ');
        line += (g_currentConfig.diff == DIFF_TABLE[i].diff) ? "  ★" : "   ";
        int visLen = visibleLen(line);
        int pad = (INNER - visLen) / 2;
        if (pad < 0) pad = 0;
        paddedItems[i] = std::string(pad, ' ')
                       + line
                       + std::string(INNER - visLen - pad, ' ');
    }
    auto drawItem = [&](int idx, bool hover) {
        const auto& it = DIFF_TABLE[idx];
        int attr = hover ? Color::cursorAttr(it.color) : it.color;
        put(x0 + 1, y0 + 7 + idx, paddedItems[idx], attr);
    };
    for (int i = 0; i < 4; ++i) drawItem(i, false);

    // ---- 描述行 (随 hover 实时更新; 左右补空格到 INNER, 防短内容残留) ----
    auto drawDesc = [&](int idx) {
        std::string desc = "▸ " + std::string(DIFF_TABLE[idx].desc);
        int pad = (INNER - visibleLen(desc)) / 2;
        if (pad < 0) pad = 0;
        desc = std::string(pad, ' ') + desc
             + std::string(INNER - visibleLen(desc) - pad, ' ');
        put(x0 + 1, y0 + 13, desc, DIFF_TABLE[idx].color);
    };
    // 初始: 显示当前默认难度的描述
    int currentIdx = indexOf(g_currentConfig.diff);
    drawDesc(currentIdx);

    // ---- 排行榜预览行 (随 hover 实时更新; 同样整行填满 INNER) ----
    auto drawLb = [&](int idx) {
        std::vector<int> v = g_leaderboard.getTimes(DIFF_TABLE[idx].diff);
        std::string content;
        if (v.empty()) {
            content = "★ 排行榜 (前三):  暂无记录";
        } else {
            content = "★ 排行榜 (前三):  " + formatLeaderboardLine(v);
        }
        int pad = (INNER - visibleLen(content)) / 2;
        if (pad < 0) pad = 0;
        content = std::string(pad, ' ') + content
                + std::string(INNER - visibleLen(content) - pad, ' ');
        // 与描述同色, 保证 hover 到底部两行视觉一致
        put(x0 + 1, y0 + 16, content, DIFF_TABLE[idx].color);
    };
    drawLb(currentIdx);

    // ---- 事件循环 ----
    int hoverIdx = -1;
    while (true) {
        InputEvent ev = con.pollEvent();
        if (!ev.valid) {
            con.sleep(50);
            continue;
        }
        if (ev.isMouse) {
            int mx = ev.mouse.x, my = ev.mouse.y;
            int newHover = -1;
            if (mx >= x0 && mx <= x0 + BOX_W - 1) {
                int idx = my - (y0 + 7);
                if (idx >= 0 && idx < 4) newHover = idx;
            }
            if (newHover != hoverIdx) {
                if (hoverIdx != -1) drawItem(hoverIdx, false);
                if (newHover != -1) drawItem(newHover, true);
                drawDesc(newHover == -1 ? currentIdx : newHover);
                drawLb  (newHover == -1 ? currentIdx : newHover);
                hoverIdx = newHover;
                std::cout << std::flush;
            }
            if (ev.mouse.leftPress && newHover != -1) {
                drawItem(newHover, true);
                std::cout << std::flush;
                con.sleep(120);
                return newHover + 1;
            }
            continue;
        }
        if (ev.isKey) {
            if (ev.key == 27) {                       // Esc
                return 0;
            }
            if (ev.key >= '1' && ev.key <= '4') {
                con.sleep(120);
                return ev.key - '0';
            }
        }
    }
}

// ============================================================
//   排行榜 (只读页面, 按任意键返回)
//   ------------------------------------------------------------
//   一次展示全部 4 个难度的前三短用时
// ============================================================
static void showLeaderboard(ConsoleIO& con) {
    con.clear();
    con.hideCursor();
    int scrW, scrH;
    con.getSize(scrW, scrH);

    const int INNER = 56;
    const int BOX_W = INNER + 2;                                      // 58
    // 顶 + 空 + 标题 + 副标题 + 空 + 分隔1 + 空 + 4行(描述+成绩) + 空 + 分隔2 + 提示 + 底 = 19
    const int BOX_H = 19;
    const int TOTAL_H = BOX_H;
    const int x0 = std::max(0, (scrW - BOX_W) / 2);
    const int y0 = std::max(0, (scrH - TOTAL_H) / 2);

    auto put = [&](int x, int y, const std::string& s, int color) {
        con.setAttr(color);
        con.gotoxy(x, y);
        std::cout << s;
        con.reset();
    };
    auto center = [&](int y, const std::string& s, int color) {
        put(std::max(0, x0 + (BOX_W - visibleLen(s)) / 2), y, s, color);
    };
    auto row = [&](int y, const std::string& s, int color) {
        put(x0, y, s, color);
    };

    // ---- 框线 ----
    row(y0,             std::string("┌") + repeat(INNER, "─") + "┐", Color::BORDER);
    row(y0 + BOX_H - 1, std::string("└") + repeat(INNER, "─") + "┘", Color::BORDER);
    for (int y = y0 + 1; y < y0 + BOX_H - 1; ++y) {
        put(x0,             y, "│", Color::BORDER);
        put(x0 + BOX_W - 1, y, "│", Color::BORDER);
    }
    row(y0 + 5,  std::string("├") + repeat(INNER, "─") + "┤", Color::BORDER);
    row(y0 + 16, std::string("├") + repeat(INNER, "─") + "┤", Color::BORDER);

    // ---- 标题 ----
    center(y0 + 2, "✦  排  行  榜  ✦",     Color::TITLE);
    center(y0 + 3, "Top 3  Fastest  Times", Color::HELP);

    // ---- 4 个难度各占 2 行: 标题 + 成绩 ----
    for (int i = 0; i < 4; ++i) {
        const auto& it = DIFF_TABLE[i];
        std::vector<int> v = g_leaderboard.getTimes(it.diff);

        // 标题行: "初级  ( 9 × 9, 10 雷 )"
        char headBuf[80];
        std::snprintf(headBuf, sizeof(headBuf), "%s   ( %s, %d 雷 )",
                      it.cn, it.size, it.mines);
        std::string head = std::string(headBuf);
        int headPad = (INNER - visibleLen(head)) / 2;
        if (headPad < 0) headPad = 0;
        head = std::string(headPad, ' ') + head
             + std::string(INNER - visibleLen(head) - headPad, ' ');
        put(x0 + 1, y0 + 7 + i * 2, head, it.color);

        // 成绩行 (整行填满 INNER, 避免短内容残留; 与标题同色保证视觉一致)
        std::string line = v.empty() ? std::string("暂无记录")
                                      : formatLeaderboardLine(v);
        int lp = (INNER - visibleLen(line)) / 2;
        if (lp < 0) lp = 0;
        line = std::string(lp, ' ') + line
             + std::string(INNER - visibleLen(line) - lp, ' ');
        put(x0 + 1, y0 + 8 + i * 2, line, it.color);
    }

    // ---- 提示 ----
    const std::string hint = "按任意键返回主菜单";
    center(y0 + 17, hint, Color::WHITE);
    std::cout << std::flush;

    // ---- 等待任意事件 ----
    while (true) {
        InputEvent ev = con.pollEvent();
        if (!ev.valid) {
            con.sleep(50);
            continue;
        }
        if (ev.isMouse || ev.isKey) return;
    }
}

// ============================================================
//   胜利结算 (只在胜利后弹出, 按任意键返回主菜单)
//   ------------------------------------------------------------
//   显示: 难度 + 用时 + 排名 + 新前三
// ============================================================
static void showWinResult(ConsoleIO& con, Difficulty d, int newTime, int rank) {
    con.clear();
    con.hideCursor();
    int scrW, scrH;
    con.getSize(scrW, scrH);

    const auto& info = infoOf(d);
    std::vector<int> v = g_leaderboard.getTimes(d);

    const int INNER = 50;
    const int BOX_W = INNER + 2;                                      // 52
    // 顶 + 空 + 标题 + 空 + 统计 + 空 + 排名 + 空 + 分隔 + 排行标题 + 3行 + 空 + 提示 + 空 + 底 = 16
    const int BOX_H = 16;
    const int TOTAL_H = BOX_H;
    const int x0 = std::max(0, (scrW - BOX_W) / 2);
    const int y0 = std::max(0, (scrH - TOTAL_H) / 2);

    auto put = [&](int x, int y, const std::string& s, int color) {
        con.setAttr(color);
        con.gotoxy(x, y);
        std::cout << s;
        con.reset();
    };
    auto center = [&](int y, const std::string& s, int color) {
        put(std::max(0, x0 + (BOX_W - visibleLen(s)) / 2), y, s, color);
    };
    auto row = [&](int y, const std::string& s, int color) {
        put(x0, y, s, color);
    };

    // ---- 框线 ----
    row(y0,             std::string("┌") + repeat(INNER, "─") + "┐", Color::BORDER);
    row(y0 + BOX_H - 1, std::string("└") + repeat(INNER, "─") + "┘", Color::BORDER);
    for (int y = y0 + 1; y < y0 + BOX_H - 1; ++y) {
        put(x0,             y, "│", Color::BORDER);
        put(x0 + BOX_W - 1, y, "│", Color::BORDER);
    }
    row(y0 + 8, std::string("├") + repeat(INNER, "─") + "┤", Color::BORDER);

    // ---- 标题 ----
    center(y0 + 2, "✦  成  绩  记  录  ✦", Color::TITLE);

    // ---- 统计行: 难度 + 用时 ----
    char statBuf[80];
    std::snprintf(statBuf, sizeof(statBuf),
                  "%s   用时: %3d 秒", info.cn, newTime);
    center(y0 + 4, statBuf, Color::STATUS);

    // ---- 排名行 ----
    std::string rankLine;
    if (rank == 1)       rankLine = "★ 新纪录!  排名: 第 1 名";
    else if (rank == 2)  rankLine = "★ 进入前三!  排名: 第 2 名";
    else if (rank == 3)  rankLine = "★ 进入前三!  排名: 第 3 名";
    else                 rankLine = "未进入前三, 继续加油!";
    int rankColor = (rank >= 1 && rank <= 3) ? Color::WIN : Color::HELP;
    center(y0 + 6, rankLine, rankColor);

    // ---- 排行榜: 标题 + 3 行 ----
    center(y0 + 9, "─── 前 三 名 ───", Color::HELP);
    for (int i = 0; i < 3; ++i) {
        std::string line;
        int color;
        if (i < (int)v.size()) {
            line = formatRank(i + 1, v[i]);
            if (v[i] == newTime) {
                line += "  ◀ 新";
                color = Color::YELLOW;
            } else {
                color = Color::WIN;
            }
        } else {
            line = formatRank(i + 1, 0);
            color = Color::HELP;
        }
        int pad = (INNER - visibleLen(line)) / 2;
        if (pad < 0) pad = 0;
        line = std::string(pad, ' ') + line
             + std::string(INNER - visibleLen(line) - pad, ' ');
        put(x0 + 1, y0 + 10 + i, line, color);
    }

    // ---- 提示 ----
    center(y0 + BOX_H - 3, "按任意键返回主菜单", Color::WHITE);
    std::cout << std::flush;

    // ---- 等待任意事件 ----
    while (true) {
        InputEvent ev = con.pollEvent();
        if (!ev.valid) {
            con.sleep(50);
            continue;
        }
        if (ev.isMouse || ev.isKey) return;
    }
}

// ============================================================
//   退出页面 (告别语, 短暂停留后退出)
// ============================================================
static void showGoodbye(ConsoleIO& con) {
    con.clear();
    con.hideCursor();
    int scrW, scrH;
    con.getSize(scrW, scrH);
    int y = std::max(0, scrH / 2 - 1);

    const std::string l1 = "再  会  ,  玩  家  !";
    const std::string l2 = "Thanks for playing  ✦";

    con.setAttr(Color::TITLE);
    con.gotoxy(std::max(0, (scrW - visibleLen(l1)) / 2), y);
    std::cout << l1;
    con.reset();

    con.setAttr(Color::HELP);
    con.gotoxy(std::max(0, (scrW - visibleLen(l2)) / 2), y + 2);
    std::cout << l2;
    con.reset();

    std::cout << std::flush;
    con.sleep(1200);
}

// ============================================================
//   主入口
// ============================================================
int main() {
#ifdef _WIN32
    // UTF-8 代码页, 让边框字符正常显示
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    SetConsoleTitleA("Console Minesweeper");
    // 启用 VT 处理 (Windows 10+)
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hOut, &mode);
    #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
      #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
    #endif
    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif

    ConsoleIO con;

    // ---- 一次性开鼠标模式 (Windows), 退出时还原 ----
#ifdef _WIN32
    DWORD savedMode = con.enableMouseMode();
#else
    DWORD savedMode = 0;
#endif

    // ---- 启动时从存档恢复: 上次难度 + 排行榜 ----
    {
        Difficulty last = Difficulty::Beginner;
        g_leaderboard.load(SAVE_PATH, last);
        // 用存档里的难度覆盖默认 (即便 BEGINNER 也会用, 行为可预期)
        applyDefaultForDifficulty(last, g_currentConfig);
    }

    while (true) {
        drainInput(con);
        int mainChoice = showMainMenu(con);

        if (mainChoice == 3) {                          // 退出游戏
            saveAll();
            showGoodbye(con);
            break;
        }

        if (mainChoice == 2) {                          // 排行榜 (只读)
            showLeaderboard(con);
            continue;
        }

        if (mainChoice == 1) {                          // 难度设置
            int pick = showDifficultyPicker(con);
            if (pick == 0) continue;                    // 取消, 回到主菜单
            // 应用选择 (1..4 -> 对应 4 个固定难度), 立刻写盘保留
            applyDefaultForDifficulty((Difficulty)(pick - 1), g_currentConfig);
            saveAll();
            continue;
        }

        // mainChoice == 0: 开始游戏 —— 用当前默认难度, 不再弹选择器
        // (要换难度请走 [2] 难度设置)
        {
            MinesweeperGame game(g_currentConfig.rows, g_currentConfig.cols,
                                 g_currentConfig.mines, g_currentConfig.diff,
                                 g_currentConfig.name);
            game.run();

            // 胜利后: 写入排行榜 + 弹结算页
            if (game.gameState() == GameState::Won) {
                int t = game.finalTime();
                int rank = g_leaderboard.addTime(g_currentConfig.diff, t);
                saveAll();
                showWinResult(con, g_currentConfig.diff, t, rank);
            }
        }
    }

    con.reset();
#ifdef _WIN32
    con.restoreInputMode(savedMode);
#endif
    return 0;
}
