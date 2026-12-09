// ============================================================
//   minesweeper.cpp  --  MinesweeperGame 与 ConsoleIO 的实现
//   依赖: minesweeper.h
// ============================================================
#include "minesweeper.h"

// ============================================================
//   ConsoleIO 实现
// ============================================================
ConsoleIO::ConsoleIO() {
#ifdef _WIN32
    hOut_ = GetStdHandle(STD_OUTPUT_HANDLE);
    hIn_  = GetStdHandle(STD_INPUT_HANDLE);
    // 保存当前输入 mode, 供析构 / restoreInputMode 还原
    GetConsoleMode(hIn_, &savedInputMode_);
#endif
}

ConsoleIO::~ConsoleIO() {
#ifdef _WIN32
    // 退出时把控制台输入 mode 还原, 避免影响后续在该窗口运行的程序
    if (savedInputMode_) SetConsoleMode(hIn_, savedInputMode_);
#endif
}

#ifdef _WIN32
// ---- 启用鼠标模式: ENABLE_MOUSE_INPUT, 关闭 QuickEdit / Processed Input ----
// 关闭 QuickEdit 必做, 否则鼠标拖动只会变成"选区"而不会产生 MOUSE_EVENT
// 关闭 Processed Input 必做, 否则系统会吞掉大部分 MOUSE_EVENT
DWORD ConsoleIO::enableMouseMode() const {
    DWORD oldMode = 0;
    GetConsoleMode(hIn_, &oldMode);
    DWORD newMode = oldMode;
    newMode |= ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS;
    newMode &= ~(ENABLE_QUICK_EDIT_MODE | ENABLE_PROCESSED_INPUT);
    SetConsoleMode(hIn_, newMode);
    // 重置按下沿跟踪 (跨开关模式后状态不可信)
    prevLeft_ = prevRight_ = prevMiddle_ = false;
    return oldMode;
}

void ConsoleIO::restoreInputMode(DWORD oldMode) const {
    if (oldMode) SetConsoleMode(hIn_, oldMode);
    prevLeft_ = prevRight_ = prevMiddle_ = false;
}
#endif

void ConsoleIO::setAttr(int attr) const {
#ifdef _WIN32
    SetConsoleTextAttribute(hOut_, (WORD)attr);
#else
    int fg = attr & 0x0F;
    int bg = (attr >> 4) & 0x0F;
    std::cout << "\033[";
    bool need = false;
    if (bg) { std::cout << (40 + (bg & 7)); need = true; }
    if (fg & 8) {
        if (need) std::cout << ';';
        std::cout << '1';
        need = true;
    }
    if (need) std::cout << ';';
    std::cout << (30 + (fg & 7)) << 'm';
#endif
}

void ConsoleIO::reset() const {
#ifdef _WIN32
    SetConsoleTextAttribute(hOut_, 7);
#else
    std::cout << "\033[0m";
#endif
}

void ConsoleIO::clear() const {
#ifdef _WIN32
    COORD origin = {0, 0};
    DWORD written = 0;
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(hOut_, &csbi);
    DWORD cells = csbi.dwSize.X * csbi.dwSize.Y;
    FillConsoleOutputCharacterA(hOut_, ' ', cells, origin, &written);
    FillConsoleOutputAttribute(hOut_, csbi.wAttributes, cells, origin, &written);
    SetConsoleCursorPosition(hOut_, origin);
#else
    std::cout << "\033[2J\033[H" << std::flush;
#endif
}

void ConsoleIO::gotoxy(int x, int y) const {
#ifdef _WIN32
    COORD c = {(SHORT)x, (SHORT)y};
    SetConsoleCursorPosition(hOut_, c);
#else
    std::cout << "\033[" << (y + 1) << ';' << (x + 1) << 'H';
#endif
}

void ConsoleIO::hideCursor() const {
#ifdef _WIN32
    CONSOLE_CURSOR_INFO info;
    GetConsoleCursorInfo(hOut_, &info);
    info.bVisible = FALSE;
    SetConsoleCursorInfo(hOut_, &info);
#else
    std::cout << "\033[?25l";
#endif
}

void ConsoleIO::showCursor() const {
#ifdef _WIN32
    CONSOLE_CURSOR_INFO info;
    GetConsoleCursorInfo(hOut_, &info);
    info.bVisible = TRUE;
    SetConsoleCursorInfo(hOut_, &info);
#else
    std::cout << "\033[?25h";
#endif
}

void ConsoleIO::getSize(int& w, int& h) const {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(hOut_, &csbi);
    w = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    h = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
#else
    struct winsize ws;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);
    w = ws.ws_col;
    h = ws.ws_row;
#endif
}

int ConsoleIO::getch() const {
#ifdef _WIN32
    return _getch();
#else
    struct termios oldAttr, newAttr;
    tcgetattr(STDIN_FILENO, &oldAttr);
    newAttr = oldAttr;
    newAttr.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newAttr);
    int ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldAttr);
    return ch;
#endif
}

bool ConsoleIO::kbhit() const {
#ifdef _WIN32
    return ::_kbhit() != 0;
#else
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
#endif
}

void ConsoleIO::sleep(int ms) const {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    usleep((useconds_t)ms * 1000);
#endif
}

// ---- 统一事件读取 (一次读一个, 非阻塞; 无事件返回 valid=false) ----
// Windows: ReadConsoleInput 同时拿到 MOUSE_EVENT 与 KEY_EVENT, 用 prev 状态判定按下沿
InputEvent ConsoleIO::pollEvent() const {
    InputEvent ev;
#ifdef _WIN32
    DWORD avail = 0;
    if (!GetNumberOfConsoleInputEvents(hIn_, &avail) || avail == 0) return ev;
    INPUT_RECORD ir;
    DWORD nRead = 0;
    if (!ReadConsoleInput(hIn_, &ir, 1, &nRead) || nRead == 0) return ev;

    if (ir.EventType == MOUSE_EVENT) {
        const auto& mer = ir.Event.MouseEvent;
        ev.isMouse = true;
        ev.valid   = true;
        ev.mouse.x = mer.dwMousePosition.X;
        ev.mouse.y = mer.dwMousePosition.Y;

        const bool L = (mer.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) != 0;
        const bool R = (mer.dwButtonState & RIGHTMOST_BUTTON_PRESSED)      != 0;
        const bool M = (mer.dwButtonState & FROM_LEFT_2ND_BUTTON_PRESSED) != 0;
        ev.mouse.moved       = (mer.dwEventFlags & MOUSE_MOVED) != 0;
        ev.mouse.leftPress   = L && !prevLeft_;
        ev.mouse.rightPress  = R && !prevRight_;
        ev.mouse.middlePress = M && !prevMiddle_;
        prevLeft_   = L;
        prevRight_  = R;
        prevMiddle_ = M;
    } else if (ir.EventType == KEY_EVENT && ir.Event.KeyEvent.bKeyDown) {
        ev.isKey = true;
        ev.valid = true;
        ev.shift = (ir.Event.KeyEvent.dwControlKeyState & SHIFT_PRESSED) != 0;
        const WORD vk = ir.Event.KeyEvent.wVirtualKeyCode;
        const CHAR ch = ir.Event.KeyEvent.uChar.AsciiChar;
        if (ch != 0 && ch != (CHAR)0xE0) {
            ev.key = (int)(unsigned char)ch;
        } else if (vk == VK_ESCAPE) {
            ev.key = 27;
        } else {
            // 其余虚拟键 (方向键 / 功能键) 忽略
            ev.valid = false;
        }
    }
    // WINDOW_BUFFER_SIZE_EVENT / FOCUS_EVENT / MENU_EVENT 都忽略
#else
    // 非 Windows: 仅键盘兜底 (现有 kbhit/getch 实现)
    if (!kbhit()) return ev;
    int ch = getch();
    ev.isKey = true;
    ev.valid = true;
    ev.key   = ch;
#endif
    return ev;
}

// ============================================================
//   MinesweeperGame  --  内部辅助
// ============================================================
inline bool MinesweeperGame::inBounds(int r, int c) const {
    return r >= 0 && r < rows_ && c >= 0 && c < cols_;
}

int MinesweeperGame::getNumColor(int n) const {
    switch (n) {
        case 1: return Color::NUM_1;
        case 2: return Color::NUM_2;
        case 3: return Color::NUM_3;
        case 4: return Color::NUM_4;
        case 5: return Color::NUM_5;
        case 6: return Color::NUM_6;
        case 7: return Color::NUM_7;
        case 8: return Color::NUM_8;
        default: return Color::GRAY;
    }
}

int MinesweeperGame::currentTime() const {
    if (!timerStarted_) return 0;
    auto dur = std::chrono::steady_clock::now() - startTime_;
    return (int)std::chrono::duration_cast<std::chrono::seconds>(dur).count();
}

// ============================================================
//   MinesweeperGame  --  公开接口
// ============================================================
MinesweeperGame::MinesweeperGame(int r, int c, int m,
                                 Difficulty d, const std::string& name)
    : rows_(r), cols_(c), totalMines_(m),
      cursorRow_(r / 2), cursorCol_(c / 2),
      flaggedCount_(0), revealedCount_(0),
      firstClick_(true), state_(GameState::Playing),
      difficulty_(d), difficultyName_(name),
      lostByMine_(false),
      mouseOnBoard_(false),                        // 启动时无任何高亮, 等鼠标真正落到 cell 上才亮
      timerStarted_(false),
      rng_((unsigned)std::chrono::steady_clock::now().time_since_epoch().count()),
      dirty_(true), lastDrawnTime_(-1) {
    board_.assign(rows_, std::vector<Cell>(cols_));
}

// -------- 初始化 / 布雷 --------
void MinesweeperGame::initBoard() {
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            board_[r][c] = Cell();
    flaggedCount_ = 0;
    revealedCount_ = 0;
    firstClick_ = true;
    state_ = GameState::Playing;
    timerStarted_ = false;
    lostByMine_ = false;
    mouseOnBoard_ = false;                          // 重开后无高亮, 等鼠标落到 cell
    cursorRow_ = rows_ / 2;
    cursorCol_ = cols_ / 2;
    lastDrawnTime_ = -1;                              // 强制下次重绘刷新计时器
    dirty_ = true;                                   // 标记需要重绘
}

void MinesweeperGame::placeMines(int excludeR, int excludeC) {
    std::vector<std::vector<bool>> excluded(rows_, std::vector<bool>(cols_, false));
    for (int i = 0; i < 8; ++i) {
        int nr = excludeR + dr_[i];
        int nc = excludeC + dc_[i];
        if (inBounds(nr, nc)) excluded[nr][nc] = true;
    }
    excluded[excludeR][excludeC] = true;

    int available = rows_ * cols_;
    for (int r = 0; r < rows_; ++r)
        for (int c = 0; c < cols_; ++c)
            if (excluded[r][c]) --available;

    if (totalMines_ > available) totalMines_ = available;

    std::vector<int> perm(rows_ * cols_);
    std::iota(perm.begin(), perm.end(), 0);
    std::shuffle(perm.begin(), perm.end(), rng_);

    int placed = 0;
    for (int idx : perm) {
        if (placed >= totalMines_) break;
        int r = idx / cols_, c = idx % cols_;
        if (excluded[r][c]) continue;
        board_[r][c].isMine = true;
        ++placed;
    }
}

void MinesweeperGame::calculateAdjacent() {
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (board_[r][c].isMine) continue;
            int cnt = 0;
            for (int i = 0; i < 8; ++i) {
                int nr = r + dr_[i], nc = c + dc_[i];
                if (inBounds(nr, nc) && board_[nr][nc].isMine) ++cnt;
            }
            board_[r][c].adjacentMines = cnt;
        }
    }
}

// -------- 翻开 --------
void MinesweeperGame::reveal(int r, int c) {
    if (!inBounds(r, c)) return;
    Cell& cell = board_[r][c];

    if (cell.state == CellState::Revealed || cell.state == CellState::Flagged)
        return;
    if (cell.state == CellState::Questioned) {
        cell.state = CellState::Hidden;     // 问号视作未标记
    }

    // 首次点击: 先布雷, 再翻开 (排除中心 + 周围 8 格)
    if (firstClick_) {
        firstClick_ = false;
        timerStarted_ = true;
        startTime_ = std::chrono::steady_clock::now();
        placeMines(r, c);
        calculateAdjacent();
    }

    cell.state = CellState::Revealed;
    ++revealedCount_;

    if (cell.isMine) {
        state_ = GameState::Lost;
        lostByMine_ = true;
        return;
    }

    // 0 数字 -> BFS 自动展开周围空白区
    if (cell.adjacentMines == 0) {
        std::queue<std::pair<int,int>> q;
        q.push({r, c});
        while (!q.empty()) {
            auto [cr, cc] = q.front(); q.pop();
            for (int i = 0; i < 8; ++i) {
                int nr = cr + dr_[i], nc = cc + dc_[i];
                if (!inBounds(nr, nc)) continue;
                Cell& nc2 = board_[nr][nc];
                if (nc2.state != CellState::Hidden) continue;
                if (nc2.isMine) continue;
                nc2.state = CellState::Revealed;
                ++revealedCount_;
                if (nc2.adjacentMines == 0)
                    q.push({nr, nc});
            }
        }
    }
}

// -------- 插旗 (Hidden -> Flagged -> Questioned -> Hidden 循环) --------
void MinesweeperGame::flag(int r, int c) {
    if (!inBounds(r, c)) return;
    Cell& cell = board_[r][c];
    if (cell.state == CellState::Revealed) return;
    if (cell.state == CellState::Hidden) {
        cell.state = CellState::Flagged;
        ++flaggedCount_;
    } else if (cell.state == CellState::Flagged) {
        cell.state = CellState::Questioned;
        --flaggedCount_;
    } else if (cell.state == CellState::Questioned) {
        cell.state = CellState::Hidden;
    }
}

// -------- 胜利判定 --------
bool MinesweeperGame::checkWin() const {
    if (state_ != GameState::Playing) return false;
    int need = rows_ * cols_ - totalMines_;
    return revealedCount_ >= need;
}

// -------- 绘制单个格子 (被 draw 调用) --------
void MinesweeperGame::drawCellContent(int r, int c) {
    Cell& cell = board_[r][c];
    // 仅当鼠标严格落在某个 cell 字符区时, 该 cell 才高亮
    // 鼠标在 │/─── 边距或棋盘外, 全部 cell 都不亮
    bool isCursor = mouseOnBoard_ && (r == cursorRow_ && c == cursorCol_);

    int fg = Color::GRAY;
    std::string content = " ";

    if (cell.state == CellState::Revealed) {
        if (cell.isMine) {
            fg = Color::MINE;
            content = "*";
        } else if (cell.adjacentMines > 0) {
            fg = getNumColor(cell.adjacentMines);
            content = std::string(1, char('0' + cell.adjacentMines));
        } else {
            fg = Color::GRAY;
            content = " ";
        }
    } else if (cell.state == CellState::Flagged) {
        fg = Color::FLAG;
        content = "F";                              // 网格单格宽; 🚩 双宽会破坏对齐
    } else if (cell.state == CellState::Questioned) {
        fg = Color::QUESTION;
        content = "?";
    } else {
        fg = Color::HIDDEN;
        content = ".";
    }

    if (isCursor) {
        con_.setAttr(Color::cursorAttr(fg));
        std::cout << "[" << content << "]";
    } else {
        con_.setAttr(fg);
        std::cout << " " << content << " ";
    }
    con_.reset();
}

// -------- 绘制整个界面 --------
// clearScreen = true: 全屏清空 (用于从菜单切到游戏 / 一局结束后重开)
// clearScreen = false: 仅用 gotoxy 在已知坐标覆写, 避免整屏闪烁
void MinesweeperGame::draw(bool clearScreen) {
    if (clearScreen) {
        con_.clear();
    }
    con_.hideCursor();

    int scrW, scrH;
    con_.getSize(scrW, scrH);

    // 每行高度 = 2 (cell + separator), 顶部 1 行, 底部 1 行
    int boardH = rows_ * 2 + 1;
    // 每行宽度 = 1 (左) + cols*4 - 1 (最后格少 1 分隔) + 1 (右) = cols*4 + 1
    int boardW = cols_ * 4 + 1;

    // 顶部状态栏占 3 行 (status / help / blank)
    int totalH = boardH + 3;
    int offsetX = std::max(0, (scrW - boardW) / 2);
    int offsetY = std::max(0, (scrH - totalH) / 2);

    // ---- 状态栏 ----
    int remaining = totalMines_ - flaggedCount_;
    int time = currentTime();

    std::stringstream ss;
    ss << "剩余雷数: " << std::setw(3) << std::setfill('0') << std::max(0, remaining)
       << "   用时: " << std::setw(3) << std::setfill('0') << time
       << "   难度: " << difficultyName_
       << "   状态: "
       << (state_ == GameState::Playing ? "进行中" :
          (state_ == GameState::Won     ? "胜利!" : "失败!"));
    std::string statusLine = ss.str();

    con_.setAttr(Color::TITLE);
    con_.gotoxy(std::max(0, (scrW - (int)statusLine.size()) / 2), offsetY);
    std::cout << statusLine;
    con_.reset();

    std::string helpLine =
        "鼠标左键: 翻开  右键: 插旗(循环)  [R]: 重开  [Esc]: 返回菜单";
    con_.setAttr(Color::HELP);
    con_.gotoxy(std::max(0, (scrW - (int)helpLine.size()) / 2), offsetY + 1);
    std::cout << helpLine;
    con_.reset();

    int by = offsetY + 3;

    // ---- 顶边框 (┌─┬─┐) ----
    con_.gotoxy(offsetX, by);
    con_.setAttr(Color::BORDER);
    std::cout << "┌";
    for (int c = 0; c < cols_; ++c) {
        std::cout << "───";
        std::cout << (c == cols_ - 1 ? "┐" : "┬");
    }
    con_.reset();

    // ---- 棋盘行 ----
    for (int r = 0; r < rows_; ++r) {
        // cell row
        con_.gotoxy(offsetX, by + 1 + r * 2);
        con_.setAttr(Color::BORDER);
        std::cout << "│";
        con_.reset();
        for (int c = 0; c < cols_; ++c) {
            if (c > 0) {
                con_.setAttr(Color::BORDER);
                std::cout << "│";
                con_.reset();
            }
            drawCellContent(r, c);   // 3 字符
        }
        con_.setAttr(Color::BORDER);
        std::cout << "│";
        con_.reset();

        // 行间分隔
        if (r < rows_ - 1) {
            con_.gotoxy(offsetX, by + 2 + r * 2);
            con_.setAttr(Color::BORDER);
            std::cout << "├";
            for (int c = 0; c < cols_; ++c) {
                std::cout << "───";
                std::cout << (c == cols_ - 1 ? "┤" : "┼");
            }
            con_.reset();
        }
    }

    // ---- 底边框 (└─┴─┘) ----
    con_.gotoxy(offsetX, by + rows_ * 2);
    con_.setAttr(Color::BORDER);
    std::cout << "└";
    for (int c = 0; c < cols_; ++c) {
        std::cout << "───";
        std::cout << (c == cols_ - 1 ? "┘" : "┴");
    }
    con_.reset();

    std::cout << std::flush;
}

// -------- 终局弹窗 (清屏 + 居中大字 + 统计 + 提示) --------
void MinesweeperGame::drawEndScreen() {
    con_.clear();
    con_.hideCursor();

    int scrW, scrH;
    con_.getSize(scrW, scrH);

    bool won = (state_ == GameState::Won);

    // 5 行 ASCII 大字横幅 (每行高度 = 字符高度, 全部 5 列为一个字符宽度)
    std::vector<std::string> banner;
    if (won) {
        banner = {
            "Y   Y   O O O   U   U     W   W   I I I  N   N  ! ! !",
            " Y Y   O     O  U   U     W   W     I    NN  N  !   !",
            "  Y    O     O  U   U     W   W     I    N N N  ! ! !",
            "  Y    O     O  U   U     W W W     I    N  NN      !",
            "  Y     O O O    UUU      W W W   I I I  N   N  ! ! !",
        };
    } else {
        banner = {
            "G G G   A A A   M   M  E E E E  R R R      O O O  V   V  E E E  R R R !",
            "G       A   A   M M M  E       R   R      O   O  V   V  E      R   R  ",
            "G       AAAAA   M M M  EEEE    RRRR       O   O  V   V  EEEE   RRRR   ",
            "G   G   A   A   M   M  E       R  R       O   O  V   V  E      R  R   ",
            "G G G   A   A   M   M  E E E   R   R       OOO   V V V  E E E  R   R !",
        };
    }

    int bannerW = 0;
    for (const std::string& line : banner)
        bannerW = std::max(bannerW, (int)line.size());

    const std::string decoTop    = std::string(bannerW, '*');
    const std::string decoBottom = std::string(bannerW, '*');

    std::string subtitle = won ? "C O N G R A T U L A T I O N S !" :
                                  "B O O M   !   Y O U   H I T   A   M I N E !";

    std::stringstream statsSS;
    statsSS << (won ? "通关用时: " : "存活时间: ")
            << std::setw(3) << std::setfill('0') << currentTime() << " 秒"
            << "      难度: " << difficultyName_
            << "      雷数: " << totalMines_;
    std::string stats = statsSS.str();
    std::string hint  = "[R] 再来一局   [Esc] 返回菜单";

    int totalLines = 1 + (int)banner.size() + 1 + 1 + 1 + 1 + 1 + 1;
    int startY = std::max(0, (scrH - totalLines) / 2);

    auto drawLine = [&](int idx, const std::string& line, int colorAttr) {
        int x = std::max(0, (scrW - (int)line.size()) / 2);
        con_.gotoxy(x, startY + idx);
        con_.setAttr(colorAttr);
        std::cout << line;
        con_.reset();
    };

    drawLine(0, decoTop,    Color::TITLE);
    for (int i = 0; i < (int)banner.size(); ++i)
        drawLine(1 + i, banner[i], won ? Color::WIN : Color::LOSE);
    drawLine(1 + (int)banner.size(),                subtitle, Color::TITLE);
    drawLine(1 + (int)banner.size() + 2,            stats,    Color::STATUS);
    drawLine(1 + (int)banner.size() + 4,            hint,     Color::WHITE);
    drawLine(1 + (int)banner.size() + 5,            decoBottom, Color::TITLE);

    std::cout << std::flush;
}

// ============================================================
//   输入处理 (事件驱动: 鼠标为主, R / Esc 兜底)
// ============================================================

// ---- chord 自动展开 (从键盘 Shift+Space / 左键点击数字格复用) ----
void MinesweeperGame::chordAt(int r, int c) {
    if (state_ != GameState::Playing) return;
    if (!inBounds(r, c)) return;
    Cell& cell = board_[r][c];
    if (cell.state != CellState::Revealed) return;
    if (cell.adjacentMines == 0) return;

    // 周围旗数必须严格等于数字
    int flags = 0;
    for (int i = 0; i < 8; ++i) {
        int nr = r + dr_[i], nc = c + dc_[i];
        if (inBounds(nr, nc) && board_[nr][nc].state == CellState::Flagged)
            ++flags;
    }
    if (flags != cell.adjacentMines) return;

    // 翻开所有非旗的未翻开/问号格
    for (int i = 0; i < 8; ++i) {
        int nr = r + dr_[i], nc = c + dc_[i];
        if (!inBounds(nr, nc)) continue;
        if (board_[nr][nc].state == CellState::Hidden ||
            board_[nr][nc].state == CellState::Questioned) {
            reveal(nr, nc);
            if (state_ == GameState::Lost) return;
        }
    }
}

// ---- 鼠标屏幕坐标 -> (row, col) ----
// 与 draw() 的 offset 公式严格对齐, 落在棋盘外返回 false.
// 为了让鼠标点击更"宽容", 命中区域做扩大化:
//   * 横向: col c 命中区 = rx in [4c, 4c+3]  (4 字符宽, 包含前一个 │)
//           最后一列额外包含最右侧 │, 共 5 字符
//   * 纵向: row r 命中区 = ry in [2r, 2r+1]  (2 字符高, 包含上一个 ───)
//           第一行额外包含顶部 ┌─, 末行额外包含底部 └─
//   * 整体命中区比可视格大 2~3 倍, 鼠标好按
bool MinesweeperGame::mouseToCell(int mx, int my, int& r, int& c) const {
    int scrW, scrH;
    con_.getSize(scrW, scrH);
    const int boardW = cols_ * 4 + 1;
    const int totalH = rows_ * 2 + 1 + 3;
    const int offsetX = std::max(0, (scrW - boardW) / 2);
    const int by      = std::max(0, (scrH - totalH) / 2) + 3;

    // X: cc = clamp(rx/4, 0, cols_-1)
    const int rx = mx - offsetX;
    if (rx < 0 || rx > 4 * cols_) return false;
    int cc = rx / 4;
    if (cc >= cols_) cc = cols_ - 1;          // rx == 4*cols_ 时, 最右 │ 归到末列
    if (cc < 0)      cc = 0;                 // 防御 (rx == 0 时 cc == 0, 不会触发)
    c = cc;

    // Y: rr = clamp(ry/2, 0, rows_-1)
    const int ry = my - by;
    if (ry < 0 || ry > 2 * rows_) return false;
    int rr = ry / 2;
    if (rr >= rows_) rr = rows_ - 1;         // ry == 2*rows_ 时, 底边框归到末行
    if (rr < 0)      rr = 0;
    r = rr;
    return true;
}

// ---- 严格命中: 鼠标必须落在 cell 的 3 字符内容区 ----
// 与 draw() 的 offset 公式严格对齐, 但**不**做宽容吸附:
//   * X: 命中 cell c 的字符 i 需 rx == 4c + 1 + i,  i ∈ {0,1,2}
//        即 rx ∈ [4c+1, 4c+3], 排除 │ (rx = 4c) 和右 │ (rx = 4*cols)
//   * Y: 命中 row r 需 ry == 2r+1 (奇数行), 排除顶/底 ─── 和行间 ───
// 鼠标在 │、───、棋盘外时, 都返回 false.
bool MinesweeperGame::isOnCellContent(int mx, int my, int& r, int& c) const {
    int scrW, scrH;
    con_.getSize(scrW, scrH);
    const int boardW = cols_ * 4 + 1;
    const int totalH = rows_ * 2 + 1 + 3;
    const int offsetX = std::max(0, (scrW - boardW) / 2);
    const int by      = std::max(0, (scrH - totalH) / 2) + 3;

    const int rx = mx - offsetX;
    if (rx < 1 || rx > 4 * cols_ - 1) return false;       // 排除左 │ / 右 │ 和棋盘外
    const int cc = (rx - 1) / 4;
    if (cc < 0 || cc >= cols_) return false;
    if ((rx - 1) % 4 >= 3) return false;                  // 不会到这里, 防御性
    c = cc;

    const int ry = my - by;
    if (ry < 1 || ry > 2 * rows_ - 1) return false;       // 排除顶/底 ─── 和棋盘外
    if (ry % 2 != 1) return false;                       // 必须是 cell 行 (奇数), 排除行间 ───
    const int rr = (ry - 1) / 2;
    if (rr < 0 || rr >= rows_) return false;
    r = rr;
    return true;
}

// ---- 处理一个输入事件 ----
void MinesweeperGame::processEvent(const InputEvent& ev) {
    // 终局阶段: 只接受 R / Esc
    if (state_ != GameState::Playing) {
        if (ev.isKey && (ev.key == 'r' || ev.key == 'R')) {
            initBoard();
        } else if (ev.isKey && ev.key == 27) {
            state_ = GameState::Lost;
        }
        return;
    }

    // ---- 鼠标事件 ----
    if (ev.isMouse) {
        // 1) 高亮跟手: 严格命中 -> 亮; 否则清除高亮
        //    严格命中指鼠标落在 cell 的 3 字符内容区, 不在 │/─── 也不在棋盘外
        int hr = -1, hc = -1;
        if (isOnCellContent(ev.mouse.x, ev.mouse.y, hr, hc)) {
            if (cursorRow_ != hr || cursorCol_ != hc || !mouseOnBoard_) {
                cursorRow_ = hr;
                cursorCol_ = hc;
                mouseOnBoard_ = true;
                dirty_ = true;
            }
        } else {
            if (mouseOnBoard_) {
                mouseOnBoard_ = false;
                dirty_ = true;
            }
        }

        // 2) 点击: 仍用宽容命中 (落在 │/─── 也算点击相邻 cell, 更好按)
        int r = -1, c = -1;
        if (!mouseToCell(ev.mouse.x, ev.mouse.y, r, c)) return;  // 棋盘外, 忽略点击

        // 左键按下: 翻开 (已翻开数字格则触发 chord)
        if (ev.mouse.leftPress) {
            Cell& cell = board_[r][c];
            if (cell.state == CellState::Revealed && cell.adjacentMines > 0)
                chordAt(r, c);
            else
                reveal(r, c);
            dirty_ = true;
        }

        // 右键按下: 3 态循环插旗 / 问号 / 隐藏
        if (ev.mouse.rightPress) {
            flag(r, c);
            dirty_ = true;
        }

        // 中键按用户选择: 忽略
        return;
    }

    // ---- 键盘兜底: 仅 R / Esc ----
    if (ev.isKey) {
        if (ev.key == 'r' || ev.key == 'R') {
            initBoard();
        } else if (ev.key == 27) {
            state_ = GameState::Lost;
        }
    }
}

// ---- 主帧输入: 排空队列中所有事件 (一帧最多 64 个, 防卡死) ----
void MinesweeperGame::handleInput() {
    for (int i = 0; i < 64; ++i) {
        InputEvent ev = con_.pollEvent();
        if (!ev.valid) break;
        processEvent(ev);
        if (state_ != GameState::Playing) break;      // 终局事件后续跳过
    }
    if (state_ == GameState::Playing && checkWin()) {
        state_ = GameState::Won;
    }
}

// ============================================================
//   主循环 (一局游戏内)
//   ---- 关键修复 ----
//   之前每次循环都 clear()+draw(), 60ms 一次, 整屏闪烁.
//   现在只在以下情况重绘:
//     1. 棋盘状态变化 (移动光标 / 翻开 / 插旗 / 自动展开) -> dirty_
//     2. 计时器秒数变化 -> lastDrawnTime_ 改变, 仍需刷新状态栏
//   重绘时不再清屏 (clearScreen=false), 只在已知坐标覆写; 闪烁消失.
//   ---- 鼠标模式 ----
//   入口开 ENABLE_MOUSE_INPUT, 关闭 QuickEdit / Processed Input;
//   出口还原 savedMode, 不污染外部终端.
// ============================================================
void MinesweeperGame::run() {
#ifdef _WIN32
    DWORD savedMode = con_.enableMouseMode();          // 记旧 mode, 开鼠标
#else
    DWORD savedMode = 0;
#endif
    con_.hideCursor();

    // ---- 窗口太小检测 ----
    // 中级及以上棋盘较宽较高, 小窗下 gotoxy 越界换行, 行与行错位 -> 看起来"格子乱了"
    // 装不下就明确提示, 让用户放大窗口后重试, 避免错位误导
    {
        int scrW0, scrH0;
        con_.getSize(scrW0, scrH0);
        const int needW = cols_ * 4 + 1;
        const int needH = rows_ * 2 + 1 + 3;            // 棋盘 + 顶部状态栏 3 行
        if (scrW0 < needW || scrH0 < needH) {
            con_.clear();
            con_.setAttr(Color::LOSE);
            con_.gotoxy(0, 0);
            std::cout << "  窗口太小, 无法显示 " << difficultyName_ << " 棋盘";
            con_.reset();
            con_.gotoxy(0, 1);
            std::cout << "  需要最小尺寸: " << needW << " 列 x " << needH << " 行";
            con_.gotoxy(0, 2);
            std::cout << "  当前窗口尺寸: " << scrW0 << " 列 x " << scrH0 << " 行";
            con_.gotoxy(0, 4);
            std::cout << "  请最大化窗口或拖动边缘放大, 再点 开始游戏";
            con_.gotoxy(0, 6);
            std::cout << "  按任意键返回菜单...";
            std::cout << std::flush;
            con_.showCursor();
            con_.getch();
            con_.clear();
#ifdef _WIN32
            con_.restoreInputMode(savedMode);
#endif
            return;
        }
    }

    draw(true);                                       // 首次: 清屏把菜单擦掉
    lastDrawnTime_ = currentTime();
    dirty_ = false;

    bool running = true;
    while (running) {
        handleInput();                                // 排空事件队列, 必要时置 dirty_

        if (state_ == GameState::Playing) {
            int now = currentTime();
            if (dirty_ || now != lastDrawnTime_) {
                draw(false);                          // 覆写, 不清屏 -> 无闪烁
                lastDrawnTime_ = now;
                dirty_ = false;
            }
            con_.sleep(40);                           // 25Hz 轮询, 输入仍即时响应
        } else {
            // ---- 终局弹窗阶段: 停在结算页, 等待用户明确选择 ----
            drawEndScreen();                          // 终局弹窗自带 clear, 显示大字

            // 踩雷失败时先停留 1.5s, 让玩家看清结算页 (期间所有输入一律丢弃)
            if (state_ == GameState::Lost && lostByMine_) {
                for (int i = 0; i < 30; ++i) {
                    con_.sleep(50);
                    InputEvent tmp = con_.pollEvent();    // 仅消耗, 不处理
                    (void)tmp;
                }
                lostByMine_ = false;
            }

            // 只识别两个选择: R 再来一局, Esc 返回主菜单.
            // 其它输入 (鼠标点击 / 其它键) 一律忽略, 继续停在结算页.
            while (true) {
                InputEvent ev;
                do {
                    ev = con_.pollEvent();
                    if (!ev.valid) con_.sleep(50);
                } while (!ev.valid);

                if (ev.isKey && (ev.key == 'r' || ev.key == 'R')) {
                    initBoard();
                    draw(true);                       // 重开: 清屏重画
                    lastDrawnTime_ = currentTime();
                    dirty_ = false;
                    break;
                } else if (ev.isKey && ev.key == 27) {
                    running = false;
                    break;
                }
                // 其它输入 (鼠标 / 其它键) 不响应, 继续等
            }
        }
    }

    con_.showCursor();
    con_.reset();
#ifdef _WIN32
    con_.restoreInputMode(savedMode);                 // 还原控制台原 mode
#endif
}
