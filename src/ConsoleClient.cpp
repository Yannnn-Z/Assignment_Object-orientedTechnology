// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "ConsoleClient.h"
#include "AccountManager.h"
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <thread>

ConsoleClient::ConsoleClient(GameController& controller, UIBuilder& builder)
    : controller_(controller), builder_(builder) {
    // 双方默认为未登录人类玩家（游客）
    humans_[0].reset(new HumanPlayer(STONE_BLACK));
    humans_[1].reset(new HumanPlayer(STONE_WHITE));
    controller_.setParticipant(0, humans_[0].get());
    controller_.setParticipant(1, humans_[1].get());
    AccountManager::instance().load(AccountManager::instance().defaultFile());
}

bool ConsoleClient::parseInt(const std::string& text, int& value) {
    std::istringstream in(text);
    return (in >> value) && in.eof();
}

void ConsoleClient::renderFrame(const std::string& message) {
    if (replaying_) {
        RenderContext ctx(replay_.game(), message, showHelp_,
                          replay_.blackName(), replay_.whiteName(),
                          "录像回放模式（next 下一手 / back 回退 / auto 自动 / quit 退出回放）");
        UIDirector::display(builder_, ctx);
        return;
    }
    std::string banner = "棋类对战平台（五子棋 / 围棋 / 黑白棋）";
    if (net_ != 0 && net_->connected())
        banner += std::string("·网络对战（本机执") +
                  stoneName(myColor_) + "）";
    RenderContext ctx(controller_.game(), message, showHelp_,
                      controller_.participantName(0),
                      controller_.participantName(1), banner);
    UIDirector::display(builder_, ctx);
}

bool ConsoleClient::autoMoveIfAI(std::string& message) {
    if (!controller_.inProgress()) return false;
    const Stone cur = controller_.game()->currentPlayer();
    const int slot = cur == STONE_BLACK ? 0 : 1;
    AIPlayer* ai = ais_[slot].get();
    if (ai == 0) return false;

    std::this_thread::sleep_for(std::chrono::milliseconds(400));   // 观感停顿
    MoveChoice choice;
    choice.row = choice.col = 0;
    choice.pass = false;
    const Game* game = controller_.game();
    if (!ai->strategy().pickMove(*game, cur, choice)) {
        message = "AI 无法落子（内部错误）。";
        return true;
    }
    std::string prefix = std::string("[") + ai->displayName() + "] ";
    if (choice.pass) {
        controller_.passTurn(message);
        message = prefix + message;
    } else {
        controller_.place(choice.row, choice.col, message);
        message = prefix + message;
    }
    return true;
}

void ConsoleClient::syncAction(const std::string& msg) {
    if (net_ == 0 || !net_->connected()) return;
    std::string fb;
    if (!net_->sendMessage(msg, fb))
        std::cout << "  [网络] " << fb << "\n";
}

void ConsoleClient::dropNetwork() {
    net_.reset();
    netWaitingStart_ = false;
}

void ConsoleClient::waitForRemote(std::string& message) {
    message = "轮到对方行棋，等待远端指令……（本地可 Ctrl+C 退出）";
    renderFrame(message);
    while (true) {
        if (net_ == 0 || !net_->connected()) {
            message = "网络连接已断开，网络对战结束。";
            return;
        }
        std::string msg;
        std::string fb;
        if (!net_->pollMessage(msg, 300, fb)) {
            if (!fb.empty()) {              // 断开等硬错误
                message = fb + " 网络对战已结束。";
                dropNetwork();
                return;
            }
            continue;                       // 超时继续等
        }
        std::istringstream in(msg);
        std::string op;
        in >> op;
        if (op == "move") {
            int r = 0, c = 0;
            in >> r >> c;
            controller_.place(r, c, message);
            return;
        }
        if (op == "pass") {
            controller_.passTurn(message);
            return;
        }
        if (op == "undo") {
            controller_.undo(message);
            return;
        }
        if (op == "resign") {
            controller_.resign(message);
            return;
        }
        if (op == "restart") {
            controller_.restart(message);
            return;
        }
        message = "收到未知远端指令：" + msg;
        return;
    }
}

void ConsoleClient::run() {
    std::string message = "欢迎使用棋类对战平台！输入 start 开始对局。";
    std::string line;
    while (true) {
        // 先渲染上一条指令/行动的反馈，再做任何自动行动（回放、AI、网络等待），
        // 保证 start/ai/next 等指令的反馈不被吞掉
        renderFrame(message);

        if (replaying_) {
            std::cout << "\n请输入回放指令：";
            if (!std::getline(std::cin, line)) break;
            if (line.empty()) continue;
            std::istringstream in(line);
            std::string op;
            in >> op;
            for (size_t i = 0; i < op.size(); ++i)
                op[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(op[i])));
            if (op == "quit" || op == "exit") {
                std::string fb;
                replay_.exit(fb);
                replaying_ = false;
                message = fb;
                continue;
            }
            handleReplayCommand(line, message);
            continue;
        }

        // 网络模式：join 方先阻塞等待对方开局参数
        if (netWaitingStart_) {
            message = "已连接主机，本机执白方，等待对方开局……";
            while (netWaitingStart_) {
                std::string msg, fb;
                if (net_ == 0 || !net_->pollMessage(msg, 200, fb)) {
                    if (!fb.empty()) {              // 对方断开等硬错误
                        message = fb + " 网络对战已结束。";
                        dropNetwork();
                        break;
                    }
                    continue;                       // 超时继续等
                }
                std::istringstream in(msg);
                std::string op;
                int type = 0, size = 0;
                in >> op >> type >> size;
                if (op == "start") {
                    controller_.startGame(type, size, message);
                    netWaitingStart_ = false;
                }
            }
            continue;
        }

        // 对局进行中：AI 轮次自动行棋，其结果在下一轮顶部渲染
        if (autoMoveIfAI(message)) {
            if (controller_.consumeJustFinished())
                message += " 对局结束，登录玩家的战绩已更新。";
            continue;
        }

        // 网络模式：轮到对方时等待远端指令
        if (net_ != 0 && net_->connected() && controller_.inProgress() &&
            controller_.game()->currentPlayer() != myColor_) {
            waitForRemote(message);
            continue;
        }

        std::cout << "\n请输入指令：";
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) {
            message = "请输入指令（hint on 可显示操作提示）。";
            continue;
        }
        if (!handleCommand(line, message)) break;
    }
    std::cout << "\n已退出棋类对战平台，再见！\n";
}

bool ConsoleClient::handleCommand(const std::string& line, std::string& message) {
    std::istringstream in(line);
    std::string cmd, rest;
    in >> cmd;
    std::getline(in, rest);
    while (!rest.empty() && rest[0] == ' ') rest.erase(rest.begin());
    for (size_t i = 0; i < cmd.size(); ++i)
        cmd[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(cmd[i])));

    if (cmd == "quit" || cmd == "exit") {
        message = "正在退出程序。";
        return false;
    }
    if (cmd == "start") {
        handleStart(rest, message);
        // 网络主机模式：开局参数同步给对方
        if (net_ != 0 && net_->connected() && controller_.inProgress()) {
            std::ostringstream sync;
            sync << "start " << controller_.game()->typeCode() << " "
                 << controller_.game()->board().size();
            syncAction(sync.str());
        }
        return true;
    }
    if (cmd == "restart") {
        if (controller_.restart(message)) syncAction("restart");
        return true;
    }
    if (cmd == "move") {
        std::istringstream a(rest);
        int r = 0, c = 0;
        std::string extra;
        if (!(a >> r >> c) || (a >> extra)) {
            message = "指令格式错误，正确用法：move 行 列（1 起始的整数坐标）。";
            return true;
        }
        if (controller_.place(r - 1, c - 1, message)) {
            std::ostringstream sync;
            sync << "move " << (r - 1) << " " << (c - 1);
            syncAction(sync.str());
            if (controller_.consumeJustFinished())
                message += " 对局结束，登录玩家的战绩已更新。";
        }
        return true;
    }
    if (cmd == "pass") {
        if (controller_.passTurn(message)) {
            syncAction("pass");
            if (controller_.consumeJustFinished())
                message += " 对局结束，登录玩家的战绩已更新。";
        }
        return true;
    }
    if (cmd == "undo") {
        if (controller_.undo(message)) syncAction("undo");
        return true;
    }
    if (cmd == "resign") {
        controller_.resign(message);
        syncAction("resign");
        controller_.consumeJustFinished();
        return true;
    }
    if (cmd == "save" || cmd == "load") {
        std::istringstream a(rest);
        std::string file, extra;
        if (!(a >> file) || (a >> extra) || file.empty()) {
            message = "指令格式错误，正确用法：" + cmd + " 文件名。";
            return true;
        }
        if (cmd == "save") {
            controller_.saveToFile(file, message);
        } else {
            if (net_ != 0 && net_->connected()) {
                message = "网络对战进行中不支持读取存档（会造成双方局面不同步）。";
                return true;
            }
            controller_.loadFromFile(file, message);
        }
        return true;
    }
    if (cmd == "hint") {
        std::istringstream a(rest);
        std::string arg;
        a >> arg;
        if (arg == "on")       showHelp_ = true;
        else if (arg == "off") showHelp_ = false;
        else if (arg.empty())  showHelp_ = !showHelp_;
        else {
            message = "指令格式错误，正确用法：hint on|off。";
            return true;
        }
        message = showHelp_ ? "已显示操作提示。" : "已隐藏操作提示（hint on 可重新显示）。";
        return true;
    }
    if (cmd == "ai")
        return handleAI(rest, message), true;
    if (cmd == "register" || cmd == "login" || cmd == "logout")
        return handleAccount(cmd, rest, message), true;
    if (cmd == "replay")
        return handleReplay(rest, message), true;
    if (cmd == "net")
        return handleNet(rest, message), true;
    message = "未知指令：“" + cmd + "”。可执行 hint on 查看全部指令。";
    return true;
}

bool ConsoleClient::handleStart(const std::string& args, std::string& message) {
    int type = 0, size = 0;
    std::istringstream a(args);
    const bool hasArgs = static_cast<bool>(a >> type >> size);

    if (!hasArgs) {
        std::string line;
        std::cout << "请选择游戏类型（1-五子棋  2-围棋  3-黑白棋）：";
        if (!std::getline(std::cin, line) || !parseInt(line, type)) {
            message = "游戏类型需为整数 1、2 或 3，开局已取消。";
            return false;
        }
        std::cout << "请输入棋盘大小（8~19，黑白棋推荐 8）：";
        if (!std::getline(std::cin, line) || !parseInt(line, size)) {
            message = "棋盘大小需为整数，开局已取消。";
            return false;
        }
    }
    controller_.startGame(type, size, message);
    return true;
}

bool ConsoleClient::handleAI(const std::string& args, std::string& message) {
    if (!controller_.started() || controller_.game() == 0) {
        message = "请先 start 开局，再设置 AI。";
        return false;
    }
    int black = -1, white = -1;
    std::istringstream a(args);
    const bool hasArgs = static_cast<bool>(a >> black >> white);
    if (!hasArgs) {
        message = "指令格式错误，正确用法：ai 黑方级别 白方级别（0-人类 1-随机 2-启发式 3-MCTS）。";
        return false;
    }
    if (black < 0 || black > 3 || white < 0 || white > 3) {
        message = "级别需为 0~3：0-人类 1-随机AI 2-启发式AI 3-MCTS AI。";
        return false;
    }
    if (net_ != 0 && net_->connected()) {
        message = "网络对战模式下不支持 AI 参与者。";
        return false;
    }
    const int typeCode = controller_.game()->typeCode();
    const char* typeName = controller_.game()->typeName();
    for (int slot = 0; slot < 2; ++slot) {
        const int level = slot == 0 ? black : white;
        if (level == 0) {
            ais_[slot].reset();
            controller_.setParticipant(slot, humans_[slot].get());
            continue;
        }
        // 级别可用性校验：五子棋支持 1/2；围棋支持 1；黑白棋支持 1/2/3
        bool ok = true;
        std::string why;
        if (typeCode == 1 && level >= 3) { ok = false; why = "五子棋未实现 MCTS AI，可选级别 1-随机 2-评分。"; }
        if (typeCode == 2 && level >= 2) { ok = false; why = "围棋当前提供 1 级随机 AI。"; }
        if (!ok) {
            message = why;
            return false;
        }
        std::unique_ptr<AIStrategy> s;
        const Stone color = slot == 0 ? STONE_BLACK : STONE_WHITE;
        if (level == 1) {
            s.reset(new RandomAI(static_cast<unsigned>(std::time(0)) + slot));
        } else if (level == 2) {
            if (typeCode == 1) s.reset(new GomokuHeuristicAI());
            else              s.reset(new ReversiWeightAI());
        } else {
            s.reset(new ReversiMctsAI(1200));   // 每手 1200ms 预算，保证搜索强度
        }
        ais_[slot].reset(new AIPlayer(color, std::move(s)));
        controller_.setParticipant(slot, ais_[slot].get());
    }
    message = std::string(typeName) + "对弈双方已设置：黑方 " +
              controller_.participantName(0) + "，白方 " +
              controller_.participantName(1) + "。";
    return true;
}

bool ConsoleClient::handleAccount(const std::string& cmd, const std::string& rest,
                                  std::string& message) {
    AccountManager& mgr = AccountManager::instance();
    std::istringstream a(rest);

    if (cmd == "register") {
        std::string user, pwd;
        if (!(a >> user >> pwd)) {
            message = "指令格式错误，正确用法：register 用户名 密码（密码至少 4 位）。";
            return false;
        }
        mgr.registerAccount(user, pwd, message);
        return true;
    }
    if (cmd == "login") {
        std::string side, user, pwd;
        if (!(a >> side >> user >> pwd) || (side != "B" && side != "W")) {
            message = "指令格式错误，正确用法：login B|W 用户名 密码。";
            return false;
        }
        Account* acc = mgr.login(user, pwd, message);
        if (acc == 0) return false;
        const int slot = side == "B" ? 0 : 1;
        humans_[slot]->login(acc, message);
        if (ais_[slot] != 0) {
            // 该方当前是 AI：登记到录像身份需要先切回人类
            ais_[slot].reset();
            controller_.setParticipant(slot, humans_[slot].get());
            message += "（该方原为 AI，已切换为人类）";
        }
        return true;
    }
    // logout
    std::string side;
    if (!(a >> side) || (side != "B" && side != "W")) {
        message = "指令格式错误，正确用法：logout B|W。";
        return false;
    }
    const int slot = side == "B" ? 0 : 1;
    if (ais_[slot] != 0) {
        message = "该方当前是 AI，无需登出。";
        return false;
    }
    humans_[slot]->logout();
    message = std::string(stoneName(slot == 0 ? STONE_BLACK : STONE_WHITE)) +
              "已登出，身份回到游客。";
    return true;
}

bool ConsoleClient::handleReplay(const std::string& args, std::string& message) {
    std::istringstream a(args);
    std::string file;
    if (!(a >> file) || file.empty()) {
        message = "指令格式错误，正确用法：replay 存档文件名。";
        return false;
    }
    if (controller_.inProgress()) {
        message = "对局进行中无法进入回放，请先结束或 restart。";
        return false;
    }
    if (!replay_.load(file, message)) return false;
    replaying_ = true;
    return true;
}

bool ConsoleClient::handleReplayCommand(const std::string& line, std::string& message) {
    std::istringstream in(line);
    std::string op;
    in >> op;
    for (size_t i = 0; i < op.size(); ++i)
        op[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(op[i])));

    if (op == "next") {
        if (!replay_.next(message) && message.find("已播放到最后一手") != std::string::npos)
            return true;
        return true;
    }
    if (op == "back") {
        replay_.back(message);
        return true;
    }
    if (op == "auto") {
        // 自动播放到录像结束
        while (true) {
            std::string fb;
            if (!replay_.next(fb)) break;
            renderFrame(fb);
            std::this_thread::sleep_for(std::chrono::milliseconds(700));
        }
        message = "录像已自动播放完毕（共 " +
                  std::to_string(replay_.totalMoves()) + " 手）。";
        return true;
    }
    message = "未知回放指令：“" + op + "”。可用：next / back / auto / quit。";
    return true;
}

bool ConsoleClient::handleNet(const std::string& args, std::string& message) {
    std::istringstream a(args);
    std::string op;
    a >> op;

    if (op == "off") {
        if (net_ == 0) {
            message = "当前没有网络连接。";
            return false;
        }
        dropNetwork();
        message = "已主动断开网络对战。";
        return true;
    }
    if (op == "host") {
        if (controller_.inProgress()) {
            message = "对局进行中无法发起网络对战。";
            return false;
        }
        int port = 0;
        if (!(a >> port) || port <= 0 || port > 65535) {
            message = "指令格式错误，正确用法：net host 端口（1~65535）。";
            return false;
        }
        net_.reset(new NetworkChannel());
        std::string fb;
        if (!net_->host(static_cast<unsigned short>(port), fb)) {
            message = fb;
            dropNetwork();
            return false;
        }
        myColor_ = STONE_BLACK;
        message = fb;
        return true;
    }
    if (op == "join") {
        if (controller_.inProgress()) {
            message = "对局进行中无法加入网络对战。";
            return false;
        }
        std::string ip;
        int port = 0;
        if (!(a >> ip >> port) || port <= 0 || port > 65535) {
            message = "指令格式错误，正确用法：net join IP 端口。";
            return false;
        }
        net_.reset(new NetworkChannel());
        std::string fb;
        if (!net_->join(ip, static_cast<unsigned short>(port), fb)) {
            message = fb;
            dropNetwork();
            return false;
        }
        myColor_ = STONE_WHITE;
        netWaitingStart_ = true;   // 等待对方发送开局参数
        message = fb;
        return true;
    }
    message = "指令格式错误，正确用法：net host 端口 | net join IP 端口 | net off。";
    return false;
}
