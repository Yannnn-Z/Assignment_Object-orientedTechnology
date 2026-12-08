// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "AccountManager.h"
#include "AIStrategy.h"
#include "Game.h"
#include <memory>
#include <string>

// 对弈参与者抽象。
// 平台对参与者只问三件事：是不是 AI、显示名是什么、终局时如何记账，
// 未登录玩家、登录玩家、任意级别 AI 都以同一接口出现，实现无差异对待
class Player {
public:
    virtual ~Player() = default;
    virtual bool isAI() const = 0;
    virtual std::string displayName() const = 0;
    // 对局结束时回调：self 为本方执子色，result 为终局阶段
    virtual void onGameFinished(Stone self, GameState result) { (void)self; (void)result; }
};

// 人类玩家：可关联账户（未登录即游客），终局时更新账户战绩
class HumanPlayer : public Player {
public:
    explicit HumanPlayer(Stone color) : color_(color) {}

    bool isAI() const override { return false; }
    std::string displayName() const override;   // 用户名（战绩）或 游客

    Account* account() const { return account_; }
    void login(Account* a, std::string& feedback);
    void logout();

    void onGameFinished(Stone self, GameState result) override;   // 记账并落盘

private:
    Stone color_;
    Account* account_ = 0;
};

// AI 玩家：持有一种 AI 策略，轮到时由客户端驱动其自动行棋
class AIPlayer : public Player {
public:
    AIPlayer(Stone color, std::unique_ptr<AIStrategy> strategy);

    bool isAI() const override { return true; }
    std::string displayName() const override;

    AIStrategy& strategy() { return *strategy_; }
    Stone color() const { return color_; }

private:
    Stone color_;
    std::unique_ptr<AIStrategy> strategy_;
};
