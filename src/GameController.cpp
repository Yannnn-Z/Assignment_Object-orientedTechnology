// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "GameController.h"
#include "GameFactory.h"
#include <fstream>
#include <sstream>

bool GameController::inProgress() const {
    return game_ != 0 && game_->playing();
}

void GameController::setParticipant(int slot, Player* player) {
    if (slot >= 0 && slot < 2) participants_[slot] = player;
}

std::string GameController::participantName(int slot) const {
    const Player* p = participants_[slot];
    if (p != 0) return p->displayName();
    return slot == 0 ? "黑方（未设置）" : "白方（未设置）";
}

bool GameController::consumeJustFinished() {
    const bool done = justFinished_;
    justFinished_ = false;
    return done;
}

void GameController::recordMove(const MoveRecord& rec) {
    records_.push_back(rec);
}

void GameController::onGameFinishedIfEnded() {
    if (game_ == 0 || game_->playing() || justFinished_) return;
    justFinished_ = true;
    // 终局回调双方参与者：登录玩家更新战绩并落盘，AI / 游客不响应
    if (participants_[0] != 0)
        participants_[0]->onGameFinished(STONE_BLACK, game_->state());
    if (participants_[1] != 0)
        participants_[1]->onGameFinished(STONE_WHITE, game_->state());
}

bool GameController::startGame(int type, int size, std::string& feedback) {
    if (inProgress()) {
        feedback = "对局正在进行中，如需重开请先执行 restart。";
        return false;
    }
    std::unique_ptr<Game> game = GameFactory::create(type, size, feedback);
    if (!game) return false;
    game_ = std::move(game);
    undoStack_.clear();
    undoUsed_[0] = undoUsed_[1] = 0;
    records_.clear();                 // 新对局：录像从头记录
    justFinished_ = false;
    lastType_ = type;
    lastSize_ = size;
    std::ostringstream t;
    t << game_->typeName() << "对局开始（" << size << "×" << size << "），黑方先行。";
    feedback = t.str();
    return true;
}

bool GameController::restart(std::string& feedback) {
    if (!inProgress()) {
        feedback = "当前没有进行中的对局，无法重新开始。";
        return false;
    }
    std::unique_ptr<Game> game = GameFactory::create(lastType_, lastSize_, feedback);
    if (!game) return false;
    game_ = std::move(game);
    undoStack_.clear();
    undoUsed_[0] = undoUsed_[1] = 0;
    records_.clear();
    justFinished_ = false;
    std::ostringstream t;
    t << game_->typeName() << "对局已重新开始（" << lastSize_ << "×" << lastSize_ << "），黑方先行。";
    feedback = t.str();
    return true;
}

bool GameController::place(int row, int col, std::string& feedback) {
    if (!game_) {
        feedback = "尚未开始游戏，请先执行 start。";
        return false;
    }
    GameMemento snapshot = game_->createMemento();   // 先拍快照，落子成功才入栈
    const Stone mover = game_->currentPlayer();
    if (!game_->place(row, col, feedback)) return false;
    undoStack_.push_back(snapshot);
    MoveRecord rec = {MOVE_PLACE, mover, row, col};
    recordMove(rec);
    onGameFinishedIfEnded();
    return true;
}

bool GameController::passTurn(std::string& feedback) {
    if (!game_) {
        feedback = "尚未开始游戏，请先执行 start。";
        return false;
    }
    GameMemento snapshot = game_->createMemento();
    const Stone mover = game_->currentPlayer();
    if (!game_->pass(feedback)) return false;
    undoStack_.push_back(snapshot);
    MoveRecord rec = {MOVE_PASS, mover, 0, 0};
    recordMove(rec);
    onGameFinishedIfEnded();
    return true;
}

bool GameController::undo(std::string& feedback) {
    if (!inProgress()) {
        feedback = "对局未在进行中，无法悔棋。";
        return false;
    }
    if (undoStack_.empty()) {
        feedback = "无棋可悔。";
        return false;
    }
    const Stone mover = opponentOf(game_->currentPlayer());   // 被撤销一手的行棋方
    const int idx = mover == STONE_BLACK ? 0 : 1;
    if (undoUsed_[idx] >= kUndoLimitPerPlayer) {
        feedback = std::string(stoneName(mover)) + "悔棋次数已达上限（" +
                   std::to_string(kUndoLimitPerPlayer) + " 次/局）。";
        return false;
    }
    game_->restoreMemento(undoStack_.back());
    undoStack_.pop_back();
    if (!records_.empty()) records_.pop_back();   // 撤销的这手同时退出录像
    ++undoUsed_[idx];
    feedback = "悔棋成功，已撤销" + std::string(stoneName(mover)) +
               "的最近一手，轮到" + stoneName(game_->currentPlayer()) + "行棋。";
    return true;
}

void GameController::resign(std::string& feedback) {
    if (!inProgress()) {
        feedback = "对局未在进行中，无法认负。";
        return;
    }
    const Stone mover = game_->currentPlayer();
    game_->resign(mover, feedback);
    MoveRecord rec = {MOVE_RESIGN, mover, 0, 0};
    recordMove(rec);
    onGameFinishedIfEnded();
}

bool GameController::saveToFile(const std::string& path, std::string& feedback) {
    if (!game_) {
        feedback = "尚未开始游戏，无局面可保存。";
        return false;
    }
    std::ofstream out(path.c_str());
    if (!out) {
        feedback = "保存局面失败：无法写入文件 " + path + "。";
        return false;
    }
    GameMemento m = game_->createMemento();
    m.setMoves(records_);                       // 局面 + 完整行棋序列（录像）
    m.setPlayers(participantName(0), participantName(1));   // 对弈双方身份入档
    out << m.serialize();
    if (!out) {
        feedback = "保存局面失败：写入文件 " + path + " 时出错。";
        return false;
    }
    feedback = "当前局面（含录像）已保存到 " + path + "。";
    return true;
}

bool GameController::loadFromFile(const std::string& path, std::string& feedback) {
    std::ifstream in(path.c_str());
    if (!in) {
        feedback = "读取局面失败：文件 " + path + " 不存在。";
        return false;
    }
    std::ostringstream buf;
    buf << in.rdbuf();
    GameMemento m;
    if (!GameMemento::deserialize(buf.str(), m)) {
        feedback = "读取局面失败：文件 " + path + " 内容不合法。";
        return false;
    }
    std::string reason;
    std::unique_ptr<Game> game = GameFactory::create(m.typeCode(), m.boardSize(), reason);
    if (!game) {
        feedback = "读取局面失败：存档中的对局参数不合法。";
        return false;
    }
    game->restoreMemento(m);
    game_ = std::move(game);
    undoStack_.clear();
    undoUsed_[0] = undoUsed_[1] = 0;      // 读档覆盖当前局面，悔棋记录重新计
    records_ = m.moves();                 // 录像随存档恢复，再存档不丢失过程
    justFinished_ = game_->finished();    // 读入已终局的存档不再触发记账
    lastType_ = m.typeCode();
    lastSize_ = m.boardSize();
    std::ostringstream t;
    t << "读取成功：已载入" << game_->typeName() << " " << m.boardSize() << "×"
      << m.boardSize() << " 局面（第 " << m.moveCount() << " 手，录像 "
      << records_.size() << " 手），轮到" << stoneName(game_->currentPlayer()) << "行棋。";
    feedback = t.str();
    return true;
}
