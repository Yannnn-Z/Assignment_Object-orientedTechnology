// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "Game.h"
#include "GameMemento.h"
#include "Player.h"
#include <memory>
#include <string>
#include <vector>

// 对局控制者：平台后端的外观，同时是备忘录与录像的管理者。
// 客户端只与本类交互，统一处理开局、悔棋栈、录像序列、存档读写与认负，
// 不接触任何具体棋种类——由此以同样的形式对待不同游戏类型。
// 参与者（人类 / AI）由客户端注入，终局时经多态回调记账，控制者不感知身份差异
class GameController {
public:
    static const int kUndoLimitPerPlayer = 3;   // 每方每局悔棋上限

    bool startGame(int type, int size, std::string& feedback);   // 未开始或已结束时
    bool restart(std::string& feedback);                          // 对局进行中重开
    bool started() const { return game_ != 0; }
    bool inProgress() const;
    Game* game() { return game_.get(); }
    const Game* game() const { return game_.get(); }

    bool place(int row, int col, std::string& feedback);
    bool passTurn(std::string& feedback);
    bool undo(std::string& feedback);
    void resign(std::string& feedback);
    bool saveToFile(const std::string& path, std::string& feedback);
    bool loadFromFile(const std::string& path, std::string& feedback);

    // ---- 参与者管理（客户端持有对象，控制者保存指针用于记账与存档身份）----
    void setParticipant(int slot, Player* player);   // slot 0=黑 1=白；传空表示该方缺省
    Player* participant(int slot) { return participants_[slot]; }
    std::string participantName(int slot) const;     // 显示名（游客 / 用户名（战绩） / AI 名）

    // 对局结束瞬间返回 true（供客户端立即记账与同步），随后回落 false
    bool consumeJustFinished();

private:
    void recordMove(const MoveRecord& rec);          // 行棋成功后追加录像
    void onGameFinishedIfEnded();                    // 终局回调参与者记账

    std::unique_ptr<Game> game_;
    std::vector<GameMemento> undoStack_;   // 悔棋快照栈
    int undoUsed_[2] = {0, 0};             // [0] 黑方已悔次数 [1] 白方已悔次数
    int lastType_ = 0, lastSize_ = 0;
    std::vector<MoveRecord> records_;     // 本局行棋序列（录像）
    Player* participants_[2] = {0, 0};     // 黑 / 白参与者（客户端所有，控制者引用）
    bool justFinished_ = false;
};
