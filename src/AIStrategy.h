// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "Game.h"
#include "Stone.h"
#include <memory>
#include <random>
#include <string>
#include <vector>

// AI 落子选择结果
struct MoveChoice {
    int row;
    int col;
    bool pass;    // 无点可下时虚着（仅围棋）
};

// 黑白棋轻量模拟器：复制局面做快速推演（合法性/翻转/弃权/随机走到底），
// 供位权 AI 的行动力评估与 MCTS 的树内模拟共用，与真实对局类解耦
struct ReversiSim {
    int n = 0;
    std::vector<Stone> g;
    Stone turn = STONE_BLACK;   // 当前行棋方
    int passes = 0;             // 连续弃权计数

    void setup(const Game& game);
    bool canFlip(int row, int col, Stone who) const;
    bool hasMove(Stone who) const;
    int countMoves(Stone who) const;          // 合法着法数（行动力）
    void play(int row, int col, Stone who);   // 落子 + 八方向翻转
    void advance();                           // 无步自动弃权 / 双方无步结束
    bool over() const { return passes >= 2; }
    int randomPlayout(Stone me, std::mt19937& rng) const;        // 走到底，返回 me 视角胜负
};

// 抽象策略：AI 算法族。
// 客户端/控制器只依赖本抽象，按级别创建后交由 AIPlayer 使用，
// 平台因此无差异地对待人类与任意级别的 AI
class AIStrategy {
public:
    virtual ~AIStrategy() = default;
    virtual int level() const = 0;            // 1 随机 2 启发式 3 蒙特卡洛树搜索
    virtual const char* name() const = 0;     // 展示名（如“AI·二级（五子棋评分）”）
    // 依据 game 局面为 who 方选点；返回 false 表示放弃（不会发生，除非无解且不允许虚着）
    virtual bool pickMove(const Game& game, Stone who, MoveChoice& out) = 0;
};

// 一级 AI：在全部合法位置中等概率随机落子（三种棋通用）
class RandomAI : public AIStrategy {
public:
    explicit RandomAI(unsigned seed);
    int level() const override { return 1; }
    const char* name() const override { return "AI·一级（随机）"; }
    bool pickMove(const Game& game, Stone who, MoveChoice& out) override;
};

// 二级 AI（五子棋）：连子模式评分 + 防守，选最优点
class GomokuHeuristicAI : public AIStrategy {
public:
    int level() const override { return 2; }
    const char* name() const override { return "AI·二级（五子棋评分）"; }
    bool pickMove(const Game& game, Stone who, MoveChoice& out) override;
private:
    long long evalPoint(const Game& game, int row, int col, Stone s) const;
    // 统计 (row,col) 若落 s 后在方向 d 上的连子模式得分
    long long lineScore(const Game& game, int row, int col, Stone s,
                        int dr, int dc) const;
};

// 二级 AI（黑白棋）：行动力差为主 + 经典位置权重为辅
class ReversiWeightAI : public AIStrategy {
public:
    int level() const override { return 2; }
    const char* name() const override { return "AI·二级（黑白棋启发式）"; }
    bool pickMove(const Game& game, Stone who, MoveChoice& out) override;
private:
    static int positionWeight(int n, int row, int col);
};

// 三级 AI（黑白棋）：蒙特卡洛树搜索（UCT + 随机模拟推演）
class ReversiMctsAI : public AIStrategy {
public:
    explicit ReversiMctsAI(long long timeBudgetMs);
    int level() const override { return 3; }
    const char* name() const override { return "AI·三级（MCTS）"; }
    bool pickMove(const Game& game, Stone who, MoveChoice& out) override;

private:
    long long timeBudgetMs_;    // 每手时间预算（毫秒）
    std::mt19937 rng_;
};
