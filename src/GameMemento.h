// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "Stone.h"
#include <string>
#include <vector>

// 棋盘尺寸限制
const int kMinBoardSize = 8;
const int kMaxBoardSize = 19;

// 录像记录类型：落子 / 虚着 / 认负
enum MoveKind {
    MOVE_PLACE = 1,
    MOVE_PASS = 2,
    MOVE_RESIGN = 3,
};

// 录像记录：一手的完整描述（kind + 行棋方 + 坐标），row/col 为 0-based
// 回放时从初始局面逐步重演全部记录即可复原对局过程
struct MoveRecord {
    int kind;
    int color;
    int row;
    int col;
};

// 备忘录：某一时刻对局的完整状态快照（供悔棋与存档共用）
// 棋子网格与规则附加数据（如围棋提子数）全部封在内部，外界只能整体传递。
// 存档版本 V2：额外携带对弈双方身份与完整行棋序列（录像与回放数据源）
class GameMemento {
public:
    GameMemento() = default;

    GameMemento(int typeCode, int boardSize, const std::vector<Stone>& grid,
                Stone current, int state, int passStreak,
                int moveCount, int placeCount, const std::vector<int>& ruleData);

    int typeCode() const { return typeCode_; }
    int boardSize() const { return boardSize_; }
    const std::vector<Stone>& grid() const { return grid_; }
    Stone current() const { return current_; }
    int state() const { return state_; }
    int passStreak() const { return passStreak_; }
    int moveCount() const { return moveCount_; }
    int placeCount() const { return placeCount_; }
    const std::vector<int>& ruleData() const { return ruleData_; }

    // ---- V2：对弈双方身份与录像序列 ----
    const std::string& blackName() const { return blackName_; }
    const std::string& whiteName() const { return whiteName_; }
    void setPlayers(const std::string& black, const std::string& white);
    const std::vector<MoveRecord>& moves() const { return moves_; }
    void setMoves(const std::vector<MoveRecord>& moves);

    // 存档序列化 / 反序列化，内容不合法返回 false。
    // V2 可读取 V1 旧存档（无身份与录像段时取默认值）
    std::string serialize() const;
    static bool deserialize(const std::string& text, GameMemento& out);

private:
    int typeCode_ = 0;        // 1 五子棋 2 围棋 3 黑白棋
    int boardSize_ = 0;
    std::vector<Stone> grid_;
    Stone current_ = STONE_BLACK;
    int state_ = 0;           // GameState
    int passStreak_ = 0;
    int moveCount_ = 0;
    int placeCount_ = 0;
    std::vector<int> ruleData_;   // 子类规则附加状态
    std::string blackName_;       // 黑方身份（用户名/游客/AI 描述）
    std::string whiteName_;       // 白方身份
    std::vector<MoveRecord> moves_;   // 到达该时刻的全部行棋记录
};
