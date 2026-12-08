// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#include "AIStrategy.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdint>

// ---------------- 一级：随机 ----------------
RandomAI::RandomAI(unsigned seed) {
    std::srand(seed);   // 进程内一次设置种子；多次构造沿用同一序列
}

bool RandomAI::pickMove(const Game& game, Stone who, MoveChoice& out) {
    std::vector<std::pair<int, int> > moves;
    game.enumerateLegalMoves(who, moves);
    if (moves.empty()) {
        out.pass = true;      // 无合法点：虚着（仅围棋走到这里）
        return true;
    }
    const size_t idx = static_cast<size_t>(std::rand()) % moves.size();
    out.row = moves[idx].first;
    out.col = moves[idx].second;
    out.pass = false;
    return true;
}

// ---------------- 二级：五子棋评分 ----------------
// 依据 (row,col) 落 s 后四方向的连子模式打分
long long GomokuHeuristicAI::lineScore(const Game& game, int row, int col, Stone s,
                                       int dr, int dc) const {
    const Board& b = game.board();
    int cnt = 1;
    bool openA = false, openB = false;
    // 正方向
    int r = row + dr, c = col + dc;
    while (b.inBounds(r, c) && b.at(r, c) == s) { ++cnt; r += dr; c += dc; }
    openA = b.inBounds(r, c) && b.at(r, c) == STONE_EMPTY;
    // 反方向
    r = row - dr; c = col - dc;
    while (b.inBounds(r, c) && b.at(r, c) == s) { ++cnt; r -= dr; c -= dc; }
    openB = b.inBounds(r, c) && b.at(r, c) == STONE_EMPTY;

    const bool open = openA && openB;
    if (cnt >= 5) return 100000000;
    if (cnt == 4) return open ? 10000000 : 100000;
    if (cnt == 3) return open ? 1000000 : 10000;
    if (cnt == 2) return open ? 5000 : 100;
    return open ? 50 : 10;
}

long long GomokuHeuristicAI::evalPoint(const Game& game, int row, int col, Stone s) const {
    static const int DR[4] = {0, 1, 1, 1};
    static const int DC[4] = {1, 0, 1, -1};
    long long total = 0;
    for (int d = 0; d < 4; ++d)
        total += lineScore(game, row, col, s, DR[d], DC[d]);
    return total;
}

bool GomokuHeuristicAI::pickMove(const Game& game, Stone who, MoveChoice& out) {
    const Board& b = game.board();
    const int n = b.size();
    // 候选：与任意已有棋子相邻两格内的空点；棋盘为空时取天元
    bool anyStone = false;
    std::vector<std::pair<int, int> > candidates;
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c) {
            if (b.at(r, c) != STONE_EMPTY) { anyStone = true; continue; }
            bool near = false;
            for (int dr = -2; dr <= 2 && !near; ++dr)
                for (int dc = -2; dc <= 2; ++dc) {
                    const int rr = r + dr, cc = c + dc;
                    if (b.inBounds(rr, cc) && b.at(rr, cc) != STONE_EMPTY) {
                        near = true;
                        break;
                    }
                }
            if (near) candidates.push_back(std::make_pair(r, c));
        }
    if (candidates.empty()) {
        if (anyStone) { out.pass = false; out.row = -1; out.col = -1; return false; }
        out.row = n / 2;
        out.col = n / 2;
        out.pass = false;
        return true;
    }

    // 进攻分 + 0.9 × 防守分：既冲自己连子，也堵对方要点
    long long best = -1;
    size_t bestIdx = 0;
    for (size_t i = 0; i < candidates.size(); ++i) {
        const int r = candidates[i].first, c = candidates[i].second;
        const long long attack = evalPoint(game, r, c, who);
        const long long defend = evalPoint(game, r, c, opponentOf(who));
        const long long score = attack + defend * 9 / 10;
        if (score > best) {
            best = score;
            bestIdx = i;
        }
    }
    out.row = candidates[bestIdx].first;
    out.col = candidates[bestIdx].second;
    out.pass = false;
    return true;
}

// ---------------- 黑白棋轻量模拟器 ----------------
static const int SRD[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
static const int SDC[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

void ReversiSim::setup(const Game& game) {
    n = game.board().size();
    g = game.board().grid();
    turn = game.currentPlayer();
    passes = 0;
}

bool ReversiSim::canFlip(int row, int col, Stone who) const {
    if (row < 0 || row >= n || col < 0 || col >= n) return false;
    if (g[static_cast<size_t>(row) * n + col] != STONE_EMPTY) return false;
    for (int d = 0; d < 8; ++d) {
        int r = row + SRD[d], c = col + SDC[d], cnt = 0;
        while (r >= 0 && r < n && c >= 0 && c < n) {
            const Stone s = g[static_cast<size_t>(r) * n + c];
            if (s == opponentOf(who)) {
                ++cnt;
            } else if (s == who) {
                if (cnt > 0) return true;
                break;
            } else {
                break;
            }
            r += SRD[d];
            c += SDC[d];
        }
    }
    return false;
}

bool ReversiSim::hasMove(Stone who) const {
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            if (canFlip(r, c, who)) return true;
    return false;
}

int ReversiSim::countMoves(Stone who) const {
    int cnt = 0;
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            if (canFlip(r, c, who)) ++cnt;
    return cnt;
}

void ReversiSim::play(int row, int col, Stone who) {
    g[static_cast<size_t>(row) * n + col] = who;
    for (int d = 0; d < 8; ++d) {
        int r = row + SRD[d], c = col + SDC[d], cnt = 0;
        while (r >= 0 && r < n && c >= 0 && c < n) {
            const Stone s = g[static_cast<size_t>(r) * n + c];
            if (s == opponentOf(who)) {
                ++cnt;
            } else if (s == who) {
                for (int i = 0; i < cnt; ++i) {
                    r -= SRD[d];
                    c -= SDC[d];
                    g[static_cast<size_t>(r) * n + c] = who;
                }
                break;
            } else {
                break;
            }
            r += SRD[d];
            c += SDC[d];
        }
    }
    turn = opponentOf(who);   // 落子完成，行棋权交对方
    passes = 0;
}

// 落子后调用：沿弃权链把行棋权推进到下一个有步方，
// 双方连续无步（passes>=2）即终局
void ReversiSim::advance() {
    while (!hasMove(turn)) {
        ++passes;
        if (over()) return;
        turn = opponentOf(turn);
    }
}

namespace {
using Bits = std::uint64_t;
const Bits CORNERS = 0x8100000000000081ULL;

Bits shiftDiscs(Bits discs, int direction) {
    const Bits notLeft = 0xFEFEFEFEFEFEFEFEULL;
    const Bits notRight = 0x7F7F7F7F7F7F7F7FULL;
    switch (direction) {
        case 0: return (discs & notLeft) >> 9;
        case 1: return discs >> 8;
        case 2: return (discs & notRight) >> 7;
        case 3: return (discs & notLeft) >> 1;
        case 4: return (discs & notRight) << 1;
        case 5: return (discs & notLeft) << 7;
        case 6: return discs << 8;
        default: return (discs & notRight) << 9;
    }
}

Bits legalDiscs(Bits own, Bits opponent) {
    Bits legal = 0;
    const Bits empty = ~(own | opponent);
    for (int d = 0; d < 8; ++d) {
        Bits run = shiftDiscs(own, d) & opponent;
        for (int step = 1; step < 6; ++step)
            run |= shiftDiscs(run, d) & opponent;
        legal |= shiftDiscs(run, d) & empty;
    }
    return legal;
}

void playDisc(Bits move, Bits& own, Bits& opponent) {
    Bits flips = 0;
    for (int d = 0; d < 8; ++d) {
        Bits run = 0;
        Bits next = shiftDiscs(move, d);
        while (next & opponent) {
            run |= next;
            next = shiftDiscs(next, d);
        }
        if (next & own) flips |= run;
    }
    own |= move | flips;
    opponent &= ~flips;
}

// 在 8×8 棋盘上用 64 位掩码加速模拟，增大同一时限内的样本数。
int playout8(const ReversiSim& sim, Stone me, std::mt19937& rng) {
    Bits discs[2] = {0, 0};
    for (size_t i = 0; i < sim.g.size(); ++i)
        if (sim.g[i] != STONE_EMPTY)
            discs[sim.g[i] == STONE_BLACK ? 0 : 1] |= Bits(1) << i;

    int turn = sim.turn == STONE_BLACK ? 0 : 1;
    int passes = sim.passes;
    while (passes < 2) {
        Bits& own = discs[turn];
        Bits& opponent = discs[1 - turn];
        Bits legal = legalDiscs(own, opponent);
        if (legal) {
            if (legal & CORNERS) legal &= CORNERS;
            int index = std::uniform_int_distribution<int>(0, __builtin_popcountll(legal) - 1)(rng);
            while (index-- > 0) legal &= legal - 1;
            playDisc(legal & (~legal + 1), own, opponent);
            passes = 0;
        } else {
            ++passes;
        }
        turn = 1 - turn;
    }
    const int side = me == STONE_BLACK ? 0 : 1;
    const int diff = __builtin_popcountll(discs[side]) - __builtin_popcountll(discs[1 - side]);
    return (diff > 0) - (diff < 0);
}
}  // namespace

int ReversiSim::randomPlayout(Stone me, std::mt19937& rng) const {
    if (n == 8) return playout8(*this, me, rng);
    ReversiSim s = *this;
    std::vector<int> legal;
    legal.reserve(g.size());
    while (!s.over()) {
        if (!s.hasMove(s.turn)) {
            s.advance();
            continue;
        }
        legal.clear();
        for (int r = 0; r < s.n; ++r)
            for (int c = 0; c < s.n; ++c)
                if (s.canFlip(r, c, s.turn))
                    legal.push_back(r * s.n + c);
        const int pick = legal[std::uniform_int_distribution<size_t>(0, legal.size() - 1)(rng)];
        s.play(pick / s.n, pick % s.n, s.turn);
        s.advance();
    }
    long long black = 0, white = 0;
    for (size_t i = 0; i < s.g.size(); ++i) {
        if (s.g[i] == STONE_BLACK) ++black;
        else if (s.g[i] == STONE_WHITE) ++white;
    }
    if (black == white) return 0;
    const bool meBlack = (me == STONE_BLACK);
    const bool blackWin = black > white;
    return (meBlack == blackWin) ? 1 : -1;
}

// ---------------- 二级：黑白棋启发式 ----------------
// 经典位置权重：角 > 稳定边 > 内部，贴角位为负分（易送角）
int ReversiWeightAI::positionWeight(int n, int row, int col) {
    const int last = n - 1;
    const bool edgeR = (row == 0 || row == last);
    const bool edgeC = (col == 0 || col == last);
    if (edgeR && edgeC) return 100;                       // 角
    if (edgeR || edgeC) {                                 // 边：贴角 -20，其余 10
        const bool nearCorner =
            (row == 0 || row == last ? (col == 1 || col == last - 1)
                                     : (row == 1 || row == last - 1));
        return nearCorner ? -20 : 10;
    }
    const bool innerR = (row == 1 || row == last - 1);
    const bool innerC = (col == 1 || col == last - 1);
    if (innerR && innerC) return -40;                     // 角的内对角
    if (innerR || innerC) return -3;                      // 贴角内侧
    return 1;                                             // 中央
}

bool ReversiWeightAI::pickMove(const Game& game, Stone who, MoveChoice& out) {
    std::vector<std::pair<int, int> > moves;
    game.enumerateLegalMoves(who, moves);
    if (moves.empty()) {
        out.pass = true;
        return true;
    }

    // 评分 = 8 × 行动力差 + 位置权重 + 潜在机动差（启发式可解释且开销小）。
    // 行动力（下步可选着法数）是黑白棋中期最强先手指标，权重占主导
    ReversiSim sim;
    sim.setup(game);
    const int n = game.board().size();
    long long best = 0;
    size_t bestIdx = 0;
    bool have = false;   // 首个候选无条件接管（负分也可能成为最优）
    for (size_t i = 0; i < moves.size(); ++i) {
        const int r = moves[i].first, c = moves[i].second;

        ReversiSim after = sim;
        after.play(r, c, who);
        after.advance();                       // 自动处理对方无步弃权
        if (after.over()) {
            // 直接终结对手（对方无步且局面结束）：数子判定
            long long black = 0, white = 0;
            for (size_t k = 0; k < after.g.size(); ++k) {
                if (after.g[k] == STONE_BLACK) ++black;
                else if (after.g[k] == STONE_WHITE) ++white;
            }
            const bool meBlack = (who == STONE_BLACK);
            const long long diff = meBlack ? (black - white) : (white - black);
            if (diff > 0) { out.row = r; out.col = c; out.pass = false; return true; }
            continue;                          // 输的终局不选
        }

        // 行动力差：对手被迫弃权时其行动力为 0，天然形成大加分
        const int myMobility = after.countMoves(who);
        const int oppMobility = after.countMoves(opponentOf(who));
        long long score = 8 * (myMobility - oppMobility) + positionWeight(n, r, c);

        // 角绝对优先：能直接取角必取
        if ((r == 0 || r == n - 1) && (c == 0 || c == n - 1))
            score += 200;

        // 防送角：若这手会让对手下一步直接取角，强烈回避
        if (after.turn != who) {          // 轮到对手
            for (int rr = 0; rr < n; ++rr)
                for (int cc = 0; cc < n; ++cc) {
                    const bool corner =
                        (rr == 0 || rr == n - 1) && (cc == 0 || cc == n - 1);
                    if (corner && after.canFlip(rr, cc, after.turn)) {
                        score -= 60;
                        rr = n;   // 双重跳出
                        break;
                    }
                }
        }
        if (!have || score > best) {
            have = true;
            best = score;
            bestIdx = i;
        }
    }
    out.row = moves[bestIdx].first;
    out.col = moves[bestIdx].second;
    out.pass = false;
    return true;
}

// ---------------- 三级：MCTS（黑白棋） ----------------
namespace {
// MCTS 树节点（池式分配，避免反复堆分配）
struct MctsNode {
    int visits = 0;
    double bias = 0;
    double wins = 0;                 // 从“落子方”（mover）视角的累计胜分
    int moveIdx = -1;                // 导致本局面的着法（根为 -1）
    Stone mover = STONE_BLACK;       // 落下 moveIdx 这一手的一方（根无意义）
    int parent = -1;
    std::vector<int> children;
    std::vector<int> untried;        // 尚未扩展的着法（网格下标）
};

inline void collectLegal(const ReversiSim& s, std::vector<int>& out) {
    out.clear();
    for (int r = 0; r < s.n; ++r)
        for (int c = 0; c < s.n; ++c)
            if (s.canFlip(r, c, s.turn))
                out.push_back(r * s.n + c);
}
}   // namespace

ReversiMctsAI::ReversiMctsAI(long long timeBudgetMs)
    : timeBudgetMs_(timeBudgetMs), rng_(std::random_device{}()) {}

bool ReversiMctsAI::pickMove(const Game& game, Stone who, MoveChoice& out) {
    std::vector<std::pair<int, int> > moves;
    game.enumerateLegalMoves(who, moves);
    if (moves.empty()) {
        out.pass = true;
        return true;
    }
    if (moves.size() == 1) {          // 唯一着法直接下，省时
        out.row = moves[0].first;
        out.col = moves[0].second;
        out.pass = false;
        return true;
    }

    ReversiSim root;
    root.setup(game);
    std::vector<MctsNode> nodes;
    nodes.reserve(4096);
    std::vector<int> legalBuf;
    collectLegal(root, legalBuf);
    MctsNode rootN;
    rootN.untried = legalBuf;
    nodes.push_back(rootN);

    const std::chrono::steady_clock::time_point deadline =
        std::chrono::steady_clock::now() +
        std::chrono::milliseconds(timeBudgetMs_);
    int iterations = 0;
    while (std::chrono::steady_clock::now() < deadline) {
        // ---- 1. Selection：沿已扩展子节点 UCT 下行 ----
        ReversiSim sim = root;
        int cur = 0;
        while (nodes[static_cast<size_t>(cur)].untried.empty() &&
               !nodes[static_cast<size_t>(cur)].children.empty() &&
               !sim.over()) {
            const MctsNode& node = nodes[static_cast<size_t>(cur)];
            int bestChild = node.children.front();
            double bestVal = -1.0;
            for (size_t i = 0; i < node.children.size(); ++i) {
                const MctsNode& ch = nodes[static_cast<size_t>(node.children[i])];
                const double uct =
                    ch.wins / ch.visits +
                    1.25 * std::sqrt(std::log(static_cast<double>(node.visits + 1)) /
                                     ch.visits) + ch.bias / (ch.visits + 1);
                if (uct > bestVal) {
                    bestVal = uct;
                    bestChild = node.children[i];
                }
            }
            cur = bestChild;
            sim.play(nodes[static_cast<size_t>(cur)].moveIdx / sim.n,
                     nodes[static_cast<size_t>(cur)].moveIdx % sim.n, sim.turn);
            sim.advance();
        }

        // ---- 2. Expansion：扩展一个未试探着法 ----
        if (!nodes[static_cast<size_t>(cur)].untried.empty() && !sim.over()) {
            const size_t pick = std::uniform_int_distribution<size_t>(
                0, nodes[static_cast<size_t>(cur)].untried.size() - 1)(rng_);
            const int moveIdx =
                nodes[static_cast<size_t>(cur)].untried[static_cast<size_t>(pick)];
            nodes[static_cast<size_t>(cur)].untried.erase(
                nodes[static_cast<size_t>(cur)].untried.begin() + pick);

            ReversiSim childSim = sim;
            const Stone mover = childSim.turn;       // 落这一手的一方
            childSim.play(moveIdx / childSim.n, moveIdx % childSim.n, childSim.turn);
            childSim.advance();

            MctsNode child;
            child.moveIdx = moveIdx;
            child.parent = cur;
            child.mover = mover;
            // 行动力与角占领作为探索先验，随节点访问次数衰减。
            const Stone opponent = opponentOf(mover);
            int cornerBalance = 0;
            for (int r : {0, childSim.n - 1})
                for (int c : {0, childSim.n - 1}) {
                    const Stone stone = childSim.g[r * childSim.n + c];
                    cornerBalance += (stone == mover) - (stone == opponent);
                }
            child.bias = 0.4 * (childSim.countMoves(mover) - childSim.countMoves(opponent))
                         + 2.0 * cornerBalance;
            collectLegal(childSim, legalBuf);
            child.untried = legalBuf;
            const int childIndex = static_cast<int>(nodes.size());
            nodes.push_back(child);
            nodes[static_cast<size_t>(cur)].children.push_back(childIndex);
            cur = childIndex;
            sim = childSim;
        }

        // ---- 3. Simulation：随机走到终局 ----
        const int reward = sim.randomPlayout(who, rng_);   // who 视角：+1 胜 -1 负 0 平

        // ---- 4. Backpropagation：按各节点“落子方”视角累计 ----
        int back = cur;
        while (back >= 0) {
            MctsNode& bn = nodes[static_cast<size_t>(back)];
            ++bn.visits;
            bn.wins += (bn.mover == who) ? reward : -reward;
            back = bn.parent;
        }
        ++iterations;
        if (iterations > 200000) break;   // 迭代上限保险
    }

    // 访问次数最多的子节点 = 最终选择
    const MctsNode& rn = nodes[0];
    int bestChild = -1, bestVisits = -1;
    for (size_t i = 0; i < rn.children.size(); ++i) {
        const MctsNode& ch = nodes[static_cast<size_t>(rn.children[i])];
        if (ch.visits > bestVisits) {
            bestVisits = ch.visits;
            bestChild = rn.children[i];
        }
    }
    if (bestChild < 0) {                  // 时间极短未展开任何节点：退化为首着法
        out.row = moves[0].first;
        out.col = moves[0].second;
        out.pass = false;
        return true;
    }
    const int moveIdx = nodes[static_cast<size_t>(bestChild)].moveIdx;
    out.row = moveIdx / root.n;
    out.col = moveIdx % root.n;
    out.pass = false;
    return true;
}
