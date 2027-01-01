#pragma once
#include <array>
#include <set>
#include <vector>
#include <random>
#include <optional>
#include <algorithm>
#include <stdexcept>

namespace gem {
constexpr int N=8, Types=6, Empty=-1, Limit=30, Target=3000;
using Cell=std::pair<int,int>;
using Move=std::pair<Cell,Cell>;
using Board=std::array<std::array<int,N>,N>;
using Match=std::set<Cell>;

// 环形队列。head 指向下一次出队位置，count 区分满和空。
template<class T, size_t Capacity>
class RingQueue {
    static_assert(Capacity>0);
    std::array<T,Capacity> slots{};
    size_t head=0, count=0;
public:
    bool empty() const { return count==0; }
    void push(T item) {
        if(count==Capacity) throw std::overflow_error("queue full");
        slots[(head+count)%Capacity]=std::move(item);
        ++count;
    }
    T pop() {
        if(empty()) throw std::underflow_error("queue empty");
        auto value=std::move(slots[head]);
        head=(head+1)%Capacity;
        --count;
        return value;
    }
};

// 顺序栈。按列自上而下压栈，自下而上回填，保持原有相对顺序。
class ColumnStack {
    std::array<int,N> items{};
    int count=0;
public:
    bool empty() const { return count==0; }
    void push(int x) {
        if(count==N) throw std::overflow_error("stack full");
        items[count++]=x;
    }
    int pop() {
        if(empty()) throw std::underflow_error("stack empty");
        return items[--count];
    }
};
bool inside(Cell a);
void swapCells(Board& b, Move m);
Match matches(const Board& b);
bool trySwap(Board& b,Move m);
std::optional<Move> hint(Board b,int* checks=nullptr);
bool playable(const Board& b);
Board fresh(std::mt19937& rng);
int reshuffle(Board& b,std::mt19937& rng);
using Refill=int(*)();
void fall(Board& b,std::mt19937& rng,Refill fixed=nullptr);
struct Round {
    Board before;
    Match cells;
    int points;
};
enum class Outcome { Playing, Won, Lost };
struct Turn {
    bool valid=false;
    std::vector<Round> history;
    int gained=0, shuffleAttempts=0; // 0 无需洗牌，1~60 重排成功，61 重建
    Board stable{}; // 洗牌前的稳定棋盘
};
class GameController {
    std::mt19937 rng;
public:
    Board board{};
    int score=0,moves=Limit,best=0;
    explicit GameController(unsigned seed=std::random_device{}()):rng(seed){reset();}
    void reset();
    Outcome outcome() const;
    Turn play(Move m, Refill fixed=nullptr);
};
}
