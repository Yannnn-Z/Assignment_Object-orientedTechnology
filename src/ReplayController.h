// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "Game.h"
#include "GameMemento.h"
#include <memory>
#include <string>
#include <vector>

// 回放控制器：从存档的完整行棋序列（录像）重演对局。
// next() 逐步重演并保存每步前的快照，back() 恢复快照回退一步；
// 撤权等自动行为不生成记录，重演时由规则钩子自然再现，序列天然一致
class ReplayController {
public:
    bool load(const std::string& path, std::string& feedback);
    void exit(std::string& feedback);                 // 退出回放（弃置回放局面）

    bool next(std::string& feedback);                  // 演到下一手；到尾提示
    bool back(std::string& feedback);                  // 回退一手；到头提示
    bool finishedAll() const { return idx_ >= static_cast<int>(records_.size()); }

    const Game* game() const { return game_.get(); }  // 当前回放局面（null = 尚未开始）
    const std::string& blackName() const { return blackName_; }
    const std::string& whiteName() const { return whiteName_; }
    int totalMoves() const { return static_cast<int>(records_.size()); }
    int currentIndex() const { return idx_; }
    const GameMemento& saved() const { return saved_; }

private:
    std::unique_ptr<Game> makeInitialGame(std::string& feedback) const;

    GameMemento saved_;                            // 完整存档
    std::vector<MoveRecord> records_;              // 录像序列
    std::unique_ptr<Game> game_;                   // 重演中的局面
    std::vector<GameMemento> stepStack_;           // 每步前快照（back 用）
    int idx_ = 0;
    std::string blackName_, whiteName_;
};
