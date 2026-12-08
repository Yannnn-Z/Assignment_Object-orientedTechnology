// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "AccountManager.h"
#include <fstream>
#include <sstream>

AccountManager& AccountManager::instance() {
    static AccountManager mgr;   // C++11 局部静态：首次调用构造，且线程安全
    return mgr;
}

AccountManager::AccountManager() : defaultFile_("accounts.txt") {}

std::string AccountManager::hashPassword(const std::string& pwd) {
    // FNV-1a：稳定可复现，本地保存避免明文密码
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < pwd.size(); ++i) {
        h ^= static_cast<unsigned char>(pwd[i]);
        h *= 1099511628211ULL;
    }
    std::ostringstream out;
    out << std::hex << h;
    return out.str();
}

Account* AccountManager::find(const std::string& name) {
    for (size_t i = 0; i < accounts_.size(); ++i)
        if (accounts_[i]->name == name) return accounts_[i].get();
    return 0;
}

Account* AccountManager::registerAccount(const std::string& name, const std::string& pwd,
                                         std::string& feedback) {
    if (name.empty() || name.find(' ') != std::string::npos) {
        feedback = "用户名不能为空且不能包含空格。";
        return 0;
    }
    if (pwd.size() < 4) {
        feedback = "密码长度至少 4 位。";
        return 0;
    }
    if (find(name) != 0) {
        feedback = "注册失败：用户名 “" + name + "” 已存在。";
        return 0;
    }
    std::unique_ptr<Account> a(new Account);
    a->name = name;
    a->pwdHash = hashPassword(pwd);
    accounts_.push_back(std::move(a));
    save(defaultFile_);
    feedback = "注册成功：欢迎 " + name + "，可用 login 登录。";
    return accounts_.back().get();
}

Account* AccountManager::login(const std::string& name, const std::string& pwd,
                               std::string& feedback) {
    Account* a = find(name);
    if (a == 0) {
        feedback = "登录失败：用户 " + name + " 不存在。";
        return 0;
    }
    if (a->pwdHash != hashPassword(pwd)) {
        feedback = "登录失败：密码不正确。";
        return 0;
    }
    feedback = "登录成功：欢迎回来，" + name + "（" + recordText(a) + "）。";
    return a;
}

std::string AccountManager::recordText(const Account* a) {
    if (a == 0) return "游客";
    std::ostringstream out;
    out << a->name << "（" << a->games << "战" << a->wins << "胜）";
    return out.str();
}

bool AccountManager::load(const std::string& path) {
    accounts_.clear();
    std::ifstream in(path.c_str());
    if (!in) return true;   // 无文件：首次运行，属正常
    std::string name, hash;
    int games = 0, wins = 0;
    while (in >> name >> hash >> games >> wins) {
        std::unique_ptr<Account> a(new Account);
        a->name = name;
        a->pwdHash = hash;
        a->games = games;
        a->wins = wins;
        accounts_.push_back(std::move(a));
    }
    return true;
}

bool AccountManager::save(const std::string& path) const {
    std::ofstream out(path.c_str());
    if (!out) return false;
    for (size_t i = 0; i < accounts_.size(); ++i)
        out << accounts_[i]->name << " " << accounts_[i]->pwdHash
            << " " << accounts_[i]->games << " " << accounts_[i]->wins << "\n";
    return true;
}
