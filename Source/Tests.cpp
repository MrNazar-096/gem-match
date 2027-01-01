#include "Fixture.h"
#include <iostream>
using namespace gem;
int tests=0;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAILED at "<<__LINE__<<" "<<#x<<std::endl;return 1;}}while(false)
void pass(const char* label){std::cout<<"PASS "<<++tests<<"  "<<label<<std::endl;}
Board dead() {
    Board b{};
    for(int i=0;i<N;i++)for(int j=0;j<N;j++) b[i][j]=(i+j)%6;
    return b;
}
int fillDead(){static int i=0;return i++%3;}
auto counts(Board b){std::array<int,Types> a{};for(auto row:b)for(int t:row)++a.at(t);return a;}
int main(){
    RingQueue<int,2> q;
    q.push(3);q.push(5);CHECK(q.pop()==3);q.push(7);
    CHECK(q.pop()==5 && q.pop()==7 && q.empty());pass("FIFO wrap-around");
    Board b=dead();std::mt19937 rng(2026);
    b[0][0]=1;b[1][0]=Empty;b[3][0]=Empty;
    fall(b,rng);CHECK(b[2][0]==1 && b[3][0]==2 && b[4][0]==4);pass("column stack: stable order");
    for(int i=0;i<200;i++)CHECK(playable(fresh(rng)));pass("200 playable openings");
    b=dead();int checks=0;
    CHECK(!hint(b,&checks)&&checks==112);pass("dead board: 112 pairs");
    int pairs=0;
    for(int r=0;r<N;r++)for(int c=0;c<N;c++)for(Cell t:{Cell{r,c+1},Cell{r+1,c}}){
        CHECK(!trySwap(b,{{r,c},t})&&b==dead());if(inside(t))++pairs;
    }
    CHECK(pairs==112 && !trySwap(b,{{0,0},{1,1}}) && !trySwap(b,{{-1,0},{0,0}}));
    pass("edges, diagonal, rollback");
    GameController g(5);g.board=dead();
    CHECK(!g.play({{0,0},{0,1}}).valid && g.moves==30&&g.score==0&&g.board==dead());
    pass("invalid exchange costs nothing");
    for(int i=2;i<=4;i++)b[i][3]=b[3][i]=0;
    CHECK(matches(b).size()==5);pass("cross: 5 unique cells");
    for(int start:{2820,2800}){
        demo::setup(g,start);demo::index=0;
        auto t=g.play(demo::last,demo::refill);
        CHECK(t.history.size()==2 && t.history[0].points==60 && t.history[1].points==120);
        CHECK(g.moves==0 && g.best==2 && g.score==start+180 && t.shuffleAttempts==0);
        CHECK(g.outcome()==(start==2820?Outcome::Won:Outcome::Lost));
        pass(start==2820?"2820 + 60 + 120 = 3000 WIN":"2800 + 60 + 120 = 2980 LOSS");
    }
    auto prev=g.board;
    CHECK(!g.play(demo::last).valid && g.board==prev && g.score==2980);pass("end locks board");
    g.reset();CHECK(g.moves==30&&g.score==0&&g.best==0&&playable(g.board));pass("restart");
    demo::setup(g,2820,2);demo::index=0;g.play(demo::last,demo::refill);
    CHECK(g.moves==1&&g.score==3000&&g.outcome()==Outcome::Playing);
    g.play(hint(g.board).value());CHECK(g.score>3000&&g.outcome()==Outcome::Won);
    pass("early target permits next turn");
    bool ok=false;
    for(int k=0;k<100&&!ok;k++){
        b=dead();int n=reshuffle(b,rng);if(n<=60){CHECK(counts(b)==counts(dead())&&playable(b));ok=true;}
    }
    CHECK(ok);pass("permutation preserves colors");
    b={};CHECK(reshuffle(b,rng)==61&&playable(b));pass("60 failures then rebuild");
    for(int left:{30,1}){
        g.reset();g.board=dead();g.moves=left;
        g.board[0][1]=0;g.board[0][2]=3;g.board[0][3]=0;
        auto t=g.play({{0,2},{0,3}},fillDead);
        CHECK(t.stable==dead() && g.score==60 && g.moves==left-1);
        if(left>1){CHECK(t.shuffleAttempts>0&&playable(g.board));pass("dead after swap: 60 points / 29 moves");}
        else{CHECK(!t.shuffleAttempts&&g.board==dead());pass("no shuffle at end");}
    }
    for(int k=0;k<50;k++){
        g.reset();
        for(int j=1;j<=30;j++){
            CHECK(playable(g.board));auto t=g.play(hint(g.board).value());
            CHECK(t.valid && g.moves==30-j && matches(g.board).empty());
            CHECK((g.outcome()==Outcome::Playing)==(j<30));
            for(auto row:g.board)for(int x:row)CHECK(x>=0&&x<Types);
        }
    }
    pass("50 games / 1500 valid moves");
    std::cout<<"TOTAL "<<tests<<" PASS"<<std::endl;
}
