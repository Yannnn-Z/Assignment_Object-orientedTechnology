// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "ReplayController.h"
#include "GameFactory.h"
#include <fstream>
#include <sstream>

std::unique_ptr<Game> ReplayController::makeInitialGame(std::string& feedback) const {
    std::unique_ptr<Game> game = GameFactory::create(saved_.typeCode(),
                                                     saved_.boardSize(), feedback);
    return game;    // 构造函数即初始局面（黑白棋自带中央四子）
}

bool ReplayController::load(const std::string& path, std::string& feedback) {
    std::ifstream in(path.c_str());
    if (!in) {
        feedback = "读取录像失败：文件 " + path + " 不存在。";
        return false;
    }
    std::ostringstream buf;
    buf << in.rdbuf();
    GameMemento m;
    if (!GameMemento::deserialize(buf.str(), m)) {
        feedback = "读取录像失败：文件 " + path + " 内容不合法。";
        return false;
    }
    saved_ = m;
    records_ = m.moves();
    blackName_ = m.blackName();
    whiteName_ = m.whiteName();
    idx_ = 0;
    game_.reset();
    stepStack_.clear();
    if (blackName_.empty()) blackName_ = "黑方";
    if (whiteName_.empty()) whiteName_ = "白方";

    std::ostringstream t;
    t << "已载入录像：" << saved_.boardSize() << "×" << saved_.boardSize() << " 对局，共 "
      << records_.size() << " 手记录。可执行 next / back / auto / quit。";
    feedback = t.str();
    return true;
}

void ReplayController::exit(std::string& feedback) {
    game_.reset();
    stepStack_.clear();
    idx_ = 0;
    feedback = "已退出回放模式。";
}

bool ReplayController::next(std::string& feedback) {
    if (finishedAll()) {
        feedback = "录像已播放到最后一手。";
        return false;
    }
    if (game_ == 0) {
        std::string reason;
        game_ = makeInitialGame(reason);
        if (!game_) {
            feedback = reason;
            return false;
        }
    }
    const MoveRecord& rec = records_[static_cast<size_t>(idx_)];
    stepStack_.push_back(game_->createMemento());   // 这一手之前的局面
    std::string moveFeedback;
    bool ok = false;
    switch (rec.kind) {
        case MOVE_PLACE:
            ok = game_->place(rec.row, rec.col, moveFeedback);
            break;
        case MOVE_PASS:
            ok = game_->pass(moveFeedback);
            break;
        case MOVE_RESIGN:
            game_->resign(static_cast<Stone>(rec.color), moveFeedback);
            ok = true;
            break;
        default:
            break;
    }
    if (!ok) {
        stepStack_.pop_back();
        feedback = "录像第 " + std::to_string(idx_ + 1) + " 手重演出错：" + moveFeedback;
        return false;
    }
    ++idx_;
    std::ostringstream t;
    t << "回放第 " << idx_ << " / " << records_.size() << " 手：";
    feedback = t.str() + moveFeedback;
    return true;
}

bool ReplayController::back(std::string& feedback) {
    if (idx_ == 0 || stepStack_.empty()) {
        feedback = "已在录像开头。";
        return false;
    }
    game_->restoreMemento(stepStack_.back());
    stepStack_.pop_back();
    --idx_;
    std::ostringstream t;
    t << "回退到第 " << idx_ << " / " << records_.size() << " 手。";
    feedback = t.str();
    return true;
}
