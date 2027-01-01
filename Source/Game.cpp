#include "Game.h"
namespace gem {
bool inside(Cell p) {
    return p.first>=0 && p.first<N && p.second>=0 && p.second<N;
}
void swapCells(Board& b,Move m) {
    auto [r,c]=m.first;
    auto [y,x]=m.second;
    std::swap(b[r][c],b[y][x]);
}

// 分别扫描行、列中的连续段，共享坐标只进入集合一次。
Match matches(const Board& b) {
    Match result;
    for(int axis=0;axis<2;axis++) for(int line=0;line<N;line++) {
        auto at=[&](int k){return axis? b[k][line]:b[line][k];};
        for(int first=0,last;first<N;first=last) {
            last=first+1;
            while(last<N && at(last)==at(first)) ++last;
            if(at(first)!=Empty && last-first>=3)
                for(int k=first;k<last;k++) result.insert(axis?Cell{k,line}:Cell{line,k});
        }
    }
    return result;
}

bool trySwap(Board& b,Move m) {
    auto [a,z]=m;
    if(!inside(a)||!inside(z)||std::abs(a.first-z.first)+std::abs(a.second-z.second)!=1)
        return false;
    swapCells(b,m);
    if(!matches(b).empty()) return true;
    swapCells(b,m);
    return false;
}

// 在棋盘副本上查路。只检查右和下，同一对格子无需尝试两次。
std::optional<Move> hint(Board b,int* checks) {
    if(checks) *checks=0;
    for(int r=0;r<N;r++) for(int c=0;c<N;c++) {
        for(Cell next:{Cell{r,c+1},Cell{r+1,c}}) {
            if(!inside(next)) continue;
            if(checks) ++*checks;
            Move m={{r,c},next};
            if(trySwap(b,m)) return m;
        }
    }
    return std::nullopt;
}
bool playable(const Board& b) {return matches(b).empty()&&hint(b).has_value();}
static int color(std::mt19937& rng) {
    return std::uniform_int_distribution<int>(0,Types-1)(rng);
}
Board fresh(std::mt19937& rng) {
    Board b{};
    do {
        for(int r=0;r<N;r++) for(int c=0;c<N;c++) {
            int t;
            do t=color(rng);
            while((r>=2 && t==b[r-1][c] && t==b[r-2][c]) ||
                  (c>=2 && t==b[r][c-1] && t==b[r][c-2]));
            b[r][c]=t;
        }
    } while(!playable(b));
    return b;
}
int reshuffle(Board& b,std::mt19937& rng) {
    std::vector<int> all;
    for(auto& row:b) all.insert(all.end(),row.begin(),row.end());
    for(int k=1;k<=60;k++) {
        std::shuffle(all.begin(),all.end(),rng);
        for(int i=0;i<N*N;i++) b[i/N][i%N]=all[i];
        if(playable(b)) return k;
    }
    b=fresh(rng);
    return 61;
}
void fall(Board& b,std::mt19937& rng,Refill fixed) {
    for(int c=0;c<N;c++) {
        ColumnStack stack;
        for(int r=0;r<N;r++) if(b[r][c]!=Empty) stack.push(b[r][c]);
        for(int r=N-1;r>=0;r--)
            b[r][c]=stack.empty()?(fixed?fixed():color(rng)):stack.pop();
    }
}
}
