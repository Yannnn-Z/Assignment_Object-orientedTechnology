// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "Player.h"

std::string HumanPlayer::displayName() const {
    return AccountManager::recordText(account_);
}

void HumanPlayer::login(Account* a, std::string& feedback) {
    account_ = a;
    feedback = std::string(stoneName(color_)) + "已登录：" +
               AccountManager::recordText(a) + "。";
}

void HumanPlayer::logout() {
    account_ = 0;
}

void HumanPlayer::onGameFinished(Stone self, GameState result) {
    if (account_ == 0) return;                 // 游客不记战绩
    if (result == STATE_PLAYING) return;        // 未真正终局
    account_->games += 1;
    if ((self == STONE_BLACK && result == STATE_BLACK_WIN) ||
        (self == STONE_WHITE && result == STATE_WHITE_WIN))
        account_->wins += 1;
    AccountManager::instance().save(AccountManager::instance().defaultFile());
}

AIPlayer::AIPlayer(Stone color, std::unique_ptr<AIStrategy> strategy)
    : color_(color), strategy_(std::move(strategy)) {}

std::string AIPlayer::displayName() const {
    return strategy_->name();
}
