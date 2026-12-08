// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "Game.h"
#include <vector>

// 黑白棋（翻转棋）：落子须夹住对方棋子并全部翻转；一方无合法棋步时自动弃权；
// 双方均无棋步或棋盘填满时数子判胜
class ReversiGame : public Game {
public:
    explicit ReversiGame(int size);
    const char* typeName() const override { return "黑白棋"; }
    int typeCode() const override { return 3; }
    bool supportsPass() const override { return false; }

    bool isLegalMove(int row, int col) const override;
    void enumerateLegalMoves(Stone who,
                             std::vector<std::pair<int, int> >& out) const override;
    bool hasLegalMoveFor(Stone who) const;

protected:
    bool checkPlaceLegal(int row, int col, std::string& reason) const override;
    void applyRuleEffect(int row, int col) override;       // 八方向翻转
    void checkEndCondition(int row, int col) override;     // 满盘即数子终局
    void onTurnAdvanced() override;                        // 无步自动弃权 / 双方无步终局

private:
    // 落子后能否在方向 d 上夹住对方棋子（返回可翻转数，0 表示不能夹）
    int countFlipsInDir(const std::vector<Stone>& g, int row, int col,
                        Stone who, int dr, int dc) const;
    int countFlipsAll(const std::vector<Stone>& g, int row, int col, Stone who) const;
    void finishByCount();                                  // 数子终局
};
