// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "GameController.h"
#include "NetworkChannel.h"
#include "Player.h"
#include "ReplayController.h"
#include "UIBuilder.h"
#include <memory>
#include <string>

// 命令行客户端：负责接收并解析用户指令、转发给后端执行、渲染界面并反馈结果。
// 指令格式类异常（参数缺失、非数字、未知指令）在客户端判断；
// 业务规则类异常（位置占用/越界、棋盘尺寸、悔棋限制、存档合法性）由后端判断。
// 第二阶段新增：AI 行棋驱动、账户指令、回放模式、网络对战指令同步
class ConsoleClient {
public:
    ConsoleClient(GameController& controller, UIBuilder& builder);
    void run();

private:
    // 返回 false 表示退出程序
    bool handleCommand(const std::string& line, std::string& message);
    bool handleStart(const std::string& args, std::string& message);
    bool handleAI(const std::string& args, std::string& message);
    bool handleAccount(const std::string& cmd, const std::string& rest,
                       std::string& message);
    bool handleReplay(const std::string& args, std::string& message);
    bool handleNet(const std::string& args, std::string& message);
    bool handleReplayCommand(const std::string& line, std::string& message);
    static bool parseInt(const std::string& text, int& value);

    void renderFrame(const std::string& message);   // 组装上下文并渲染一屏
    bool autoMoveIfAI(std::string& message);        // AI 轮次自动落子；返回是否已行动
    void waitForRemote(std::string& message);       // 网络模式等待对方行动
    void syncAction(const std::string& msg);        // 本地成功动作广播给对方
    void dropNetwork();                             // 断开网络并复位

    GameController& controller_;
    UIBuilder& builder_;
    bool showHelp_ = true;

    // ---- 参与者（客户端拥有对象，注入控制者记账）----
    std::unique_ptr<HumanPlayer> humans_[2];
    std::unique_ptr<AIPlayer> ais_[2];   // 非空表示该方当前为 AI

    // ---- 回放模式 ----
    ReplayController replay_;
    bool replaying_ = false;

    // ---- 网络对战 ----
    std::unique_ptr<NetworkChannel> net_;
    Stone myColor_ = STONE_BLACK;   // 本机执子（host=黑，join=白）
    bool netWaitingStart_ = false;  // join 方等待对方开局参数
};
