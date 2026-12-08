// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include <memory>
#include <string>
#include <vector>

// 账户实体：用户名、密码散列与战绩
struct Account {
    std::string name;
    std::string pwdHash;
    int games = 0;   // 对战场次
    int wins = 0;     // 胜场
};

// 账户管理器（单例）：注册 / 登录校验 / 战绩维护，账户数据保存于本地文件。
// 对局结束时更新战绩并立即落盘，录像身份信息由客户端从账户读取后写入存档
class AccountManager {
public:
    static AccountManager& instance();   // Meyer's 单例：首次调用时构造，线程安全

    // 注册成功返回账户指针；用户名重复、含空格或过短给出原因
    Account* registerAccount(const std::string& name, const std::string& pwd,
                              std::string& feedback);
    // 登录成功返回账户指针；密码以散列比对
    Account* login(const std::string& name, const std::string& pwd,
                   std::string& feedback);

    // 战绩显示：张三（12战6胜）；游客（未登录）显示为“游客”
    static std::string recordText(const Account* a);

    bool load(const std::string& path);         // 启动时从本地文件载入
    bool save(const std::string& path) const;    // 变更后写回
    const std::string& defaultFile() const { return defaultFile_; }

private:
    AccountManager();
    AccountManager(const AccountManager&) = delete;
    AccountManager& operator=(const AccountManager&) = delete;

    static std::string hashPassword(const std::string& pwd);   // FNV-1a 稳定散列
    Account* find(const std::string& name);

    std::vector<std::unique_ptr<Account> > accounts_;
    std::string defaultFile_;   // 默认账户文件（程序运行目录 accounts.txt）
};
