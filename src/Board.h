// ============================================================
//  面向对象技术及应用大作业：棋类对战平台（第二阶段）
// --------------------------------------------
//  姓名：张南彦
//  学号：2026214282

#pragma once
#include "Stone.h"
#include <vector>

// 棋盘：维护 size*size 的格子数组，网格缓冲在多局之间复用，避免重复分配
class Board {
public:
    void reset(int size);
    int size() const { return size_; }
    bool inBounds(int row, int col) const;          // 0-based 坐标
    Stone at(int row, int col) const;
    void set(int row, int col, Stone s);
    bool isFull() const;
    int count(Stone s) const;                        // 某色棋子总数（数子法用）
    const std::vector<Stone>& grid() const { return grid_; }
    std::vector<Stone>& gridRef() { return grid_; }   // 供规则效果直接修改网格
    void setGrid(const std::vector<Stone>& grid);    // 从快照整体恢复
private:
    int size_ = 0;
    std::vector<Stone> grid_;
};
