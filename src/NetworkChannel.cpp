// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "NetworkChannel.h"
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

NetworkChannel::~NetworkChannel() {
    close();
}

void NetworkChannel::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
    inbuf_.clear();
}

bool NetworkChannel::host(unsigned short port, std::string& feedback) {
    close();
    const int listenFd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd < 0) {
        feedback = "网络错误：创建监听套接字失败。";
        return false;
    }
    int opt = 1;
    ::setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (::bind(listenFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        feedback = "网络错误：端口 " + std::to_string(port) + " 绑定失败（可能被占用）。";
        ::close(listenFd);
        return false;
    }
    if (::listen(listenFd, 1) < 0) {
        feedback = "网络错误：监听失败。";
        ::close(listenFd);
        return false;
    }
    feedback = "正在等待对方接入（端口 " + std::to_string(port) + "）……";
    const int conn = ::accept(listenFd, 0, 0);   // 阻塞等待
    ::close(listenFd);
    if (conn < 0) {
        feedback = "网络错误：接受连接失败。";
        return false;
    }
    fd_ = conn;
    opt = 1;
    ::setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));   // 指令即时送达
    feedback = "对方已接入，本机执黑方；请用 start 开局并落子。";
    return true;
}

bool NetworkChannel::join(const std::string& ip, unsigned short port,
                          std::string& feedback) {
    close();
    const int s = ::socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        feedback = "网络错误：创建套接字失败。";
        return false;
    }
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        feedback = "网络错误：IP 地址 " + ip + " 不合法。";
        ::close(s);
        return false;
    }
    if (::connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        feedback = "网络错误：连接 " + ip + ":" + std::to_string(port) + " 失败。";
        ::close(s);
        return false;
    }
    fd_ = s;
    int opt = 1;
    ::setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
    feedback = "已连接主机，本机执白方；等待对方开局……";
    return true;
}

bool NetworkChannel::sendMessage(const std::string& msg, std::string& feedback) {
    if (fd_ < 0) {
        feedback = "网络未连接。";
        return false;
    }
    std::string line = msg + "\n";
    size_t sent = 0;
    while (sent < line.size()) {
        const ssize_t n = ::send(fd_, line.data() + sent, line.size() - sent, 0);
        if (n <= 0) {
            close();
            feedback = "发送失败：对方已断开连接。";
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

bool NetworkChannel::recvMore() {
    char buf[2048];
    const ssize_t n = ::recv(fd_, buf, sizeof(buf), 0);
    if (n <= 0) return false;   // 对端关闭或出错
    inbuf_.append(buf, static_cast<size_t>(n));
    return true;
}

bool NetworkChannel::pollMessage(std::string& msg, int timeoutMs, std::string& feedback) {
    if (fd_ < 0) {
        feedback = "网络未连接。";
        return false;
    }
    // 缓冲区已有完整行则直接返回
    const size_t nl = inbuf_.find('\n');
    if (nl != std::string::npos) {
        msg = inbuf_.substr(0, nl);
        inbuf_.erase(0, nl + 1);
        return true;
    }
    pollfd p;
    p.fd = fd_;
    p.events = POLLIN;
    const int ready = ::poll(&p, 1, timeoutMs);
    if (ready < 0) {
        if (errno == EINTR) return pollMessage(msg, 0, feedback);
        close();
        feedback = "网络错误：等待数据失败。";
        return false;
    }
    if (ready == 0) return false;   // 超时：本次没有消息（不算断开）

    if (!recvMore()) {
        close();
        feedback = "对方已断开连接。";
        return false;
    }
    const size_t nl2 = inbuf_.find('\n');
    if (nl2 == std::string::npos) return false;   // 半行：下次再拼
    msg = inbuf_.substr(0, nl2);
    inbuf_.erase(0, nl2 + 1);
    return true;
}
