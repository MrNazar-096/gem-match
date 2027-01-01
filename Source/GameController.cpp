#include "Game.h"
namespace gem {
void GameController::reset() {
    board=fresh(rng);
    score=best=0;
    moves=Limit;
}
Outcome GameController::outcome() const {
    if(moves>0) return Outcome::Playing;
    return score>=Target?Outcome::Won:Outcome::Lost;
}
Turn GameController::play(Move m,Refill fixed) {
    Turn turn;
    if(moves<=0 || !trySwap(board,m)) return turn;
    turn.valid=true;
    --moves;
    // 队列的一项包含一整轮消除位置。补位完成才知道下一轮的内容。
    RingQueue<Match,2> pending;
    pending.push(matches(board));
    while(!pending.empty()) {
        auto group=pending.pop();
        const int round=int(turn.history.size())+1;
        const int points=int(group.size())*20*round;
        turn.history.push_back({board,group,points});
        turn.gained+=points;
        for(auto [r,c]:group) board[r][c]=Empty;
        fall(board,rng,fixed);
        auto next=matches(board);
        if(!next.empty()) pending.push(std::move(next));
    }
    score+=turn.gained;
    best=std::max(best,int(turn.history.size()));
    turn.stable=board;
    if(moves>0 && !hint(board)) turn.shuffleAttempts=reshuffle(board,rng);
    return turn;
}
}
