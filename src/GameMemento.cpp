// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "GameMemento.h"
#include <sstream>

GameMemento::GameMemento(int typeCode, int boardSize, const std::vector<Stone>& grid,
                         Stone current, int state, int passStreak,
                         int moveCount, int placeCount, const std::vector<int>& ruleData)
    : typeCode_(typeCode), boardSize_(boardSize), grid_(grid), current_(current),
      state_(state), passStreak_(passStreak), moveCount_(moveCount),
      placeCount_(placeCount), ruleData_(ruleData) {}

void GameMemento::setPlayers(const std::string& black, const std::string& white) {
    blackName_ = black;
    whiteName_ = white;
}

void GameMemento::setMoves(const std::vector<MoveRecord>& moves) {
    moves_ = moves;
}

std::string GameMemento::serialize() const {
    std::ostringstream out;
    out << "BOARDGAME-SAVE-V2\n";
    out << typeCode_ << " " << boardSize_ << " " << current_ << " " << state_ << " "
        << passStreak_ << " " << moveCount_ << " " << placeCount_ << "\n";
    // 对弈双方身份（用户名 / 游客 / AI 描述），与账号及战绩关联
    out << "players " << (blackName_.empty() ? "游客" : blackName_)
        << " " << (whiteName_.empty() ? "游客" : whiteName_) << "\n";
    out << "grid " << grid_.size() << "\n";
    for (size_t i = 0; i < grid_.size(); ++i)
        out << static_cast<int>(grid_[i]);
    out << "\n";
    out << "rule " << ruleData_.size();
    for (size_t i = 0; i < ruleData_.size(); ++i)
        out << " " << ruleData_[i];
    out << "\n";
    // 完整行棋序列（录像）：回放模式的数据源
    out << "moves " << moves_.size() << "\n";
    for (size_t i = 0; i < moves_.size(); ++i)
        out << moves_[i].kind << " " << moves_[i].color << " "
            << moves_[i].row << " " << moves_[i].col << "\n";
    return out.str();
}

bool GameMemento::deserialize(const std::string& text, GameMemento& out) {
    std::istringstream in(text);
    std::string header;
    if (!(in >> header)) return false;
    // V1 = 第一阶段格式（无对弈双方身份与录像段）；V2 = 当前格式
    const bool v1 = (header == "BOARDGAME-SAVE-V1");
    if (!v1 && header != "BOARDGAME-SAVE-V2") return false;

    int type = 0, size = 0, cur = 0, st = 0, ps = 0, mc = 0, pc = 0;
    if (!(in >> type >> size >> cur >> st >> ps >> mc >> pc)) return false;
    if (type < 1 || type > 3) return false;
    if (size < kMinBoardSize || size > kMaxBoardSize) return false;
    if (cur != STONE_BLACK && cur != STONE_WHITE) return false;
    if (st < 0 || st > 3 || ps < 0 || mc < 0 || pc < 0 || pc > mc) return false;

    // 逐节读取：tag 先读入再判断节名，避免同一标签被读取两次
    std::string tag;
    std::string blackName, whiteName;
    if (!(in >> tag)) return false;
    if (tag == "players") {
        if (!(in >> blackName >> whiteName)) return false;
        if (!(in >> tag)) return false;   // 下一节标签（应为 grid）
    }
    long long gridLen = 0;
    if (tag != "grid" || !(in >> gridLen)) return false;
    if (gridLen != static_cast<long long>(size) * size) return false;
    std::string gridText;
    if (!(in >> gridText) || gridText.size() != static_cast<size_t>(gridLen)) return false;
    std::vector<Stone> grid(static_cast<size_t>(gridLen), STONE_EMPTY);
    for (long long i = 0; i < gridLen; ++i) {
        const char ch = gridText[static_cast<size_t>(i)];
        if (ch < '0' || ch > '2') return false;
        grid[static_cast<size_t>(i)] = static_cast<Stone>(ch - '0');
    }

    int ruleN = 0;
    if (!(in >> tag >> ruleN) || tag != "rule" || ruleN < 0 || ruleN > 16) return false;
    std::vector<int> rule(static_cast<size_t>(ruleN), 0);
    for (int i = 0; i < ruleN; ++i)
        if (!(in >> rule[static_cast<size_t>(i)])) return false;

    // moves 段：V2 存档始终携带（弃权等自动行为不生成记录，行数与 moveCount 不要求一致）；
    // V1 旧存档无此段，保持为空录像
    std::vector<MoveRecord> moves;
    if (in >> tag) {
        int movesN = 0;
        if (tag != "moves" || !(in >> movesN) || movesN < 0) return false;
        moves.reserve(static_cast<size_t>(movesN));
        for (int i = 0; i < movesN; ++i) {
            MoveRecord r = {0, 0, 0, 0};
            if (!(in >> r.kind >> r.color >> r.row >> r.col)) return false;
            if (r.kind < 1 || r.kind > 3) return false;
            if (r.color != STONE_BLACK && r.color != STONE_WHITE) return false;
            if (r.row < 0 || r.row >= size || r.col < 0 || r.col >= size) return false;
            moves.push_back(r);
        }
    }

    out = GameMemento(type, size, grid, static_cast<Stone>(cur), st, ps, mc, pc, rule);
    out.setMoves(moves);
    out.setPlayers(blackName, whiteName);
    return true;
}
