// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "ReversiGame.h"
#include <sstream>

static const int DR[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
static const int DC[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

ReversiGame::ReversiGame(int size) : Game(size) {
    // 标准初始局面：棋盘中央 2×2 对角各放两枚黑白棋子，黑方先行
    const int mid = size / 2;
    board_.set(mid - 1, mid - 1, STONE_WHITE);
    board_.set(mid,     mid,     STONE_WHITE);
    board_.set(mid - 1, mid,     STONE_BLACK);
    board_.set(mid,     mid - 1, STONE_BLACK);
    moveCount_ = 0;
    placeCount_ = 0;
    lastMoveText_ = "（无）";
}

int ReversiGame::countFlipsInDir(const std::vector<Stone>& g, int row, int col,
                                 Stone who, int dr, int dc) const {
    const int n = board_.size();
    int r = row + dr, c = col + dc;
    int cnt = 0;
    while (r >= 0 && r < n && c >= 0 && c < n) {
        const Stone s = g[static_cast<size_t>(r) * n + c];
        if (s == opponentOf(who)) {
            ++cnt;
        } else if (s == who) {
            return cnt;               // 端点为本方：中间 cnt 枚全部被夹
        } else {
            return 0;                // 遇空点：夹不住
        }
        r += dr;
        c += dc;
    }
    return 0;                        // 走出棋盘：夹不住
}

int ReversiGame::countFlipsAll(const std::vector<Stone>& g,
                               int row, int col, Stone who) const {
    int total = 0;
    for (int d = 0; d < 8; ++d)
        total += countFlipsInDir(g, row, col, who, DR[d], DC[d]);
    return total;
}

bool ReversiGame::isLegalMove(int row, int col) const {
    if (!board_.inBounds(row, col) || board_.at(row, col) != STONE_EMPTY)
        return false;
    return countFlipsAll(board_.grid(), row, col, current_) > 0;
}

void ReversiGame::enumerateLegalMoves(Stone who,
                                      std::vector<std::pair<int, int> >& out) const {
    out.clear();
    const int n = board_.size();
    const std::vector<Stone>& g = board_.grid();
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c) {
            if (g[static_cast<size_t>(r) * n + c] != STONE_EMPTY) continue;
            if (countFlipsAll(g, r, c, who) > 0)
                out.push_back(std::make_pair(r, c));
        }
}

bool ReversiGame::hasLegalMoveFor(Stone who) const {
    const int n = board_.size();
    const std::vector<Stone>& g = board_.grid();
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c) {
            if (g[static_cast<size_t>(r) * n + c] != STONE_EMPTY) continue;
            if (countFlipsAll(g, r, c, who) > 0) return true;
        }
    return false;
}

bool ReversiGame::checkPlaceLegal(int row, int col, std::string& reason) const {
    if (board_.at(row, col) != STONE_EMPTY) {
        reason = "该位置已有棋子，请选择空点落子。";
        return false;
    }
    if (countFlipsAll(board_.grid(), row, col, current_) == 0) {
        reason = "该位置不能夹住对方棋子，不是合法落子点。";
        return false;
    }
    return true;
}

void ReversiGame::applyRuleEffect(int row, int col) {
    // 八方向翻转被夹住的对方棋子
    const int n = board_.size();
    std::vector<Stone>& g = board_.gridRef();
    int flipped = 0;
    for (int d = 0; d < 8; ++d) {
        const int cnt = countFlipsInDir(g, row, col, current_, DR[d], DC[d]);
        if (cnt <= 0) continue;
        int r = row + DR[d], c = col + DC[d];
        for (int i = 0; i < cnt; ++i) {
            g[static_cast<size_t>(r) * n + c] = current_;
            ++flipped;
            r += DR[d];
            c += DC[d];
        }
    }
    lastMoveText_ += "（翻转 " + std::to_string(flipped) + " 枚）";
}

void ReversiGame::checkEndCondition(int, int) {
    if (board_.isFull())
        finishByCount();
}

void ReversiGame::onTurnAdvanced() {
    if (finished()) return;
    if (hasLegalMoveFor(current_)) return;      // 当前方有步：正常继续

    // 当前方无合法棋步
    if (!hasLegalMoveFor(opponentOf(current_))) {
        finishByCount();                        // 双方均无步：终局
        return;
    }
    // 被迫弃权：轮回对方行棋
    lastMoveText_ = std::string(stoneName(current_)) + "无合法棋步，被迫弃权";
    current_ = opponentOf(current_);
}

void ReversiGame::finishByCount() {
    const long long black = board_.count(STONE_BLACK);
    const long long white = board_.count(STONE_WHITE);
    std::ostringstream t;
    t << "终局数子：黑 " << black << " 子，白 " << white << " 子";
    if (black > white)
        finish(STATE_BLACK_WIN, t.str() + "，黑方获胜。");
    else if (black < white)
        finish(STATE_WHITE_WIN, t.str() + "，白方获胜。");
    else
        finish(STATE_DRAW, t.str() + "，双方平局。");
}
