#pragma once
#include "Game.h"
namespace demo {
// 固定第 30 步的输入。仅用于独立测试与按命令生成示例画面。
inline void setup(gem::GameController& g,int score=2820,int left=1) {
    const char* rows[]={"14354301","03501552","15042012","32125505",
                        "44341015","03250230","53021325","52414431"};
    for(int r=0;r<8;r++)for(int c=0;c<8;c++)g.board[r][c]=rows[r][c]-'0';
    g.score=score;g.moves=left;g.best=0;
}
inline int index=0;
inline int refill(){
    const int fixed[]={0,0,0,2,4,3};
    return fixed[(index++)%6];
}
inline gem::Move last={{3,5},{3,6}};
}
