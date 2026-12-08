// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include <string>

// 网络对战通道（局域网 TCP）：主机端监听、客机端接入，行协议收发指令。
// 本地执行成功的改变局面指令经通道转发给对方客户端重放执行，
// 双方由此保持局面同步（网络对战为可选加分功能）
class NetworkChannel {
public:
    NetworkChannel() = default;
    ~NetworkChannel();

    // 主机端：监听端口并阻塞等待一个客户端接入（成功后本机执黑）
    bool host(unsigned short port, std::string& feedback);
    // 客机端：连接主机（成功后本机执白）
    bool join(const std::string& ip, unsigned short port, std::string& feedback);

    // 发送一行指令（自动追加换行分帧）
    bool sendMessage(const std::string& msg, std::string& feedback);
    // 在 timeoutMs 内等待一条完整指令；对方断开返回 false
    bool pollMessage(std::string& msg, int timeoutMs, std::string& feedback);

    bool connected() const { return fd_ >= 0; }
    void close();

private:
    bool recvMore();   // 底层非阻塞读入缓冲区

    int fd_ = -1;             // 对端连接套接字
    std::string inbuf_;       // 接收缓冲（按 '\n' 分帧）
};
