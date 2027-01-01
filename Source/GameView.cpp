// Windows 桌面视图。使用同一个绘制函数输出窗口和复盘截图。
#include <windows.h>
#include <windowsx.h>
#include <gdiplus.h>
#include <mmsystem.h>
#include <cmath>
#include <string>
#include "Fixture.h"
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"winmm.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
using namespace Gdiplus;
using namespace gem;
using std::wstring;
using std::to_wstring;
namespace {
constexpr int W=640,H=888,L=32,T=194,D=72;
constexpr DWORD ink=0xfff5f5ff,muted=0xffb7b9d5;
const DWORD hue[]={0xffff3355,0xff368ffd,0xff13d394,0xffffad24,0xffa259ff,0xffff65ae};
Cell none={-1,-1};
void panel(Graphics& g,float x,float y,float w,float h,float r,DWORD fill,DWORD edge=0){
    GraphicsPath p;
    float d=2*r;
    p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
    p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
    SolidBrush brush(fill);g.FillPath(&brush,&p);
    if(edge){Pen border(edge,1.6f);g.DrawPath(&border,&p);}
}
void label(Graphics& g,wstring t,int x,int y,int w,int h,float size,DWORD c=ink,bool bold=false,bool center=false){
    Font font(L"Microsoft YaHei",size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
    SolidBrush brush(c);StringFormat fmt;
    fmt.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);
    fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);
    g.DrawString(t.c_str(),-1,&font,RectF(float(x),float(y),float(w),float(h)),&fmt,&brush);
}
Color shadeColor(Color c){return Color(255,155+c.GetR()*100/255,155+c.GetG()*100/255,155+c.GetB()*100/255);}
void jewel(Graphics& g,int type,float x,float y,float s=1){
    auto state=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(s,s);
    GraphicsPath p;
    if(type==0)p.AddEllipse(-21,-21,42,42);
    if(type==1){Point pts[]={{0,-25},{22,0},{0,25},{-22,0}};p.AddPolygon(pts,4);}
    if(type==2){for(int i=0;i<4;i++)p.AddArc((i==0||i==3)?-20:4,i<2?-20:4,16,16,float(180+90*i),90.f);p.CloseFigure();}
    if(type==3){Point pts[]={{0,-25},{24,19},{-24,19}};p.AddPolygon(pts,3);}
    if(type==4){Point pts[]={{0,-25},{21,-12},{21,12},{0,25},{-21,12},{-21,-12}};p.AddPolygon(pts,6);}
    if(type==5){p.AddBezier(0,23,-41,-9,-9,-31,0,-14);p.AddBezier(0,-14,9,-31,41,-9,0,23);}
    Color c(hue[type]);
    for(int i=11;i>0;i-=2){Pen halo(Color(9,c.GetR(),c.GetG(),c.GetB()),float(i*2));g.DrawPath(&halo,&p);}
    PathGradientBrush shade(&p);
    shade.SetCenterPoint(PointF(-7,-8));
    shade.SetCenterColor(Color(255,155+c.GetR()*100/255,155+c.GetG()*100/255,155+c.GetB()*100/255));
    Color dark(255,c.GetR()*7/10,c.GetG()*7/10,c.GetB()*7/10);int n=1;shade.SetSurroundColors(&dark,&n);
    Color cs[]={dark,c,shadeColor(c)};REAL positions[]={0,.53f,1};shade.SetInterpolationColors(cs,positions,3);
    g.FillPath(&shade,&p);Pen line(Color(145,c.GetR(),c.GetG(),c.GetB()),1.1f);g.DrawPath(&line,&p);
    SolidBrush white(0xcaffffff);g.RotateTransform(-30);
    g.FillEllipse(&white,-7,type==3?-10:-16,11,7);g.Restore(state);
}
// 合成短促的点击/消除提示音，不依赖音频文件。
void effect(int pitch){
    static unsigned char wav[44+2204];
    PlaySoundW(nullptr,nullptr,0);
    auto put=[&](int pos,unsigned x){for(int i=0;i<4;i++)wav[pos+i]=(x>>(8*i))&255;};
    memcpy(wav,"RIFF",4);put(4,sizeof(wav)-8);memcpy(wav+8,"WAVEfmt ",8);
    put(16,16);put(20,65537);put(24,22050);put(28,22050);put(32,0x80001);
    memcpy(wav+36,"data",4);put(40,2204);
    for(int i=0;i<2204;i++)wav[44+i]=static_cast<unsigned char>(128+42*sin(6.283185*pitch*i/22050.0)*(1-i/2204.0));
    PlaySoundW(reinterpret_cast<LPCWSTR>(wav),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
struct View {
    GameController game;
    Cell selected=none,press=none;
    std::optional<Move> tips;
    bool sound=true,busy=false;
    Board old{};
    Move move{};
    Turn turn;
    ULONGLONG since=0;
    wstring msg=L"点击相邻宝石或滑动交换，横竖三连即可消除";
    int lastSound=-1;
    static constexpr int swapMs=180,roundMs=510;
    int duration() const {return turn.valid?swapMs+int(turn.history.size())*roundMs:360;}
    void start(Move m){
        if(busy||game.outcome()!=Outcome::Playing)return;
        selected=press=none;tips.reset();old=game.board;move=m;
        previousBest=game.best;turn=game.play(m,fixture?demo::refill:nullptr);since=GetTickCount64();busy=true;lastSound=-1;
        msg=turn.valid?L"正在交换":L"没有形成三连，已换回原位，不扣步";
        if(sound)effect(turn.valid?520:190);
    }
    void tick(){
        if(!busy)return;
        int elapsed=int(GetTickCount64()-since);
        if(elapsed>=duration()){
            busy=false;
            if(turn.valid)msg=turn.shuffleAttempts?L"没有可行交换，已自动洗牌，分数和步数保留":
                L"本步共 "+to_wstring(turn.history.size())+L" 轮，得 "+to_wstring(turn.gained)+L" 分";
            if(sound&&game.outcome()!=Outcome::Playing)effect(game.outcome()==Outcome::Won?1000:220);
        }else if(elapsed>=swapMs&&turn.valid){
            int k=(elapsed-swapMs)/roundMs;
            if(lastSound!=k){lastSound=k;if(sound)effect(650+60*(k%6));}
        }
    }
    void reset(){
        if(busy)return;
        game.reset();selected=press=none;tips.reset();turn={};msg=L"新的一局开始了，30 步内挑战 3000 分";
    }
    void help(){
        if(busy||game.outcome()!=Outcome::Playing)return;
        tips=hint(game.board);selected=none;msg=L"试试交换金色方框里的两颗宝石";
    }
    Cell cell(int x,int y){
        if(x<L||x>=L+8*D||y<T||y>=T+8*D)return none;
        return {(y-T)/D,(x-L)/D};
    }
    void down(int x,int y){
        if(busy)return;
        if(y>=789&&y<845 && x>=32&&x<608){
            if(x<205)help();
            else if(x>=221&&x<419)reset();
            else if(x>=435){sound=!sound;if(sound)effect(610);}
            return;
        }
        if(game.outcome()!=Outcome::Playing){
            if(x>=214&&x<426&&y>=526&&y<=580)reset();
            return;
        }
        press=cell(x,y);
    }
    void up(int x,int y){
        Cell a=press,b=cell(x,y);press=none;
        if(busy||!inside(a)||!inside(b))return;
        tips.reset();
        auto adjacent=[](Cell p,Cell q){return abs(p.first-q.first)+abs(p.second-q.second)==1;};
        if(a!=b){
            if(adjacent(a,b)) start({a,b});
            else if(a.first==b.first)start({a,{a.first,a.second+(b.second>a.second?1:-1)}});
            else if(a.second==b.second)start({a,{a.first+(b.first>a.first?1:-1),a.second}});
            return;
        }
        if(selected==b) selected=none;
        else if(inside(selected)&&adjacent(selected,b))start({selected,b});
        else selected=b;
    }

    void paint(Graphics& g,int ms){
        g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        LinearGradientBrush back(Point(0,0),Point(W,H),Color(0xff171730),Color(0xff070c19));g.FillRectangle(&back,0,0,W,H);
        bool shifting=busy&&(!turn.valid||ms<swapMs);
        int k=busy&&!shifting?std::min((ms-swapMs)/roundMs,int(turn.history.size())-1):-1;
        int local=k>=0?(ms-swapMs)%roundMs:0;
        auto& board=shifting?old:k>=0?turn.history[k].before:game.board;
        int score=game.score;
        if(busy)for(int i=k+1;i<int(turn.history.size());i++)score-=turn.history[i].points;
        const wchar_t* names[]={L"分数",L"剩余步数",L"最高连锁"};
        int stats[]={score,game.moves+(shifting&&turn.valid?1:0),busy?std::max(previousBest,k+1):game.best};
        for(int j=0;j<3;j++){
            int x=32+j*196;
            panel(g,float(x),22,184,86,16,0xff202139,0xff373853);
            label(g,names[j],x+13,29,156,26,16,muted);
            label(g,to_wstring(stats[j]),x+13,50,155,52,35,j==1&&stats[j]<=5?0xffff5479:ink,true);
        }
        label(g,L"目标进度",32,117,140,34,17,muted);
        label(g,to_wstring(score)+L" / 3000 分",434,117,184,34,18,ink,true,true);
        panel(g,32,155,576,10,5,0xff36354f);
        if(score>0){
            LinearGradientBrush bar(Point(32,0),Point(608,0),Color(0xff855bff),Color(0xff41c7fa));
            Color colors[]={Color(0xff815aff),Color(0xff42c3f8),Color(0xffffca39)};REAL at[]={0,.55f,1};
            bar.SetInterpolationColors(colors,at,3);g.FillRectangle(&bar,32,155,std::min(576,score*576/Target),10);
        }
        panel(g,31,193,578,578,16,0xff090b1d,0xff393953);
        Pen line(0xff212238,1);
        for(int i=1;i<8;i++){g.DrawLine(&line,L+i*D,T,L+i*D,T+576);g.DrawLine(&line,L,T+i*D,L+576,T+i*D);}
        for(int r=0;r<8;r++)for(int c=0;c<8;c++){
            Cell a={r,c};float x=float(L+36+c*D),y=float(T+36+r*D);
            if(a==selected||(tips&&(a==tips->first||a==tips->second)))panel(g,x-32,y-32,64,64,11,0x25ffd249,0xffffd95c);
            if(shifting&&(a==move.first||a==move.second)){
                auto b=a==move.first?move.second:move.first;
                float t=1-std::abs(1-ms/float(swapMs));t=t*t*(3-2*t);
                x+=D*t*(b.second-c);y+=D*t*(b.first-r);
            }
            if(k>=0&&local>=220){
                const auto& round=turn.history[k];
                const auto& after=k+1<int(turn.history.size())?turn.history[k+1].before:turn.stable;
                int gaps=0,offset=0;
                for(int j=0;j<N;j++)if(round.cells.count({j,c}))gaps++;
                if(r<gaps)offset=gaps;
                else{int wanted=r-gaps;
                    for(int j=0;j<N;j++)if(!round.cells.count({j,c}) && wanted--==0){offset=r-j;break;}}
                float t=std::min(1.f,(local-220)/260.f);
                y-=D*offset*(1-t)*(1-t);
                if(y>T+5)jewel(g,after[r][c],x,y);
            }else if(k>=0&&turn.history[k].cells.count(a)){
                float t=local/220.f;
                jewel(g,board[r][c],x,y,1.1f-t);
                SolidBrush dust(hue[board[r][c]]);
                for(int n=0;n<9;n++)g.FillEllipse(&dust,x+(16+20*t)*cosf(n*.698f),y+(16+20*t)*sinf(n*.698f),5.f,5.f);
            }else jewel(g,board[r][c],x,y);
        }
        // 四连光束，五连及以上追加双环。只读动画快照，不参与计分。
        if(k>=0 && local<220){
            const auto& frame=turn.history[k];
            float t=local/220.f;
            for(auto [r,c]:frame.cells)for(Cell d:{Cell{0,1},Cell{1,0}}){
                auto same=[&](int i){
                    Cell p{r+d.first*i,c+d.second*i};
                    return inside(p)&&frame.before[p.first][p.second]==frame.before[r][c];
                };
                if(same(-1))continue;
                int len=1;while(same(len))++len;
                if(len<4)continue;
                Pen glow(Color(BYTE(230*(1-t)),255,249,199),4.f);
                float x=float(L+c*D+36),y=float(T+r*D+36);
                float dx=float((len-1)*D*d.second),dy=float((len-1)*D*d.first);
                g.DrawLine(&glow,x,y,x+dx,y+dy);
                if(len>=5)for(float radius:{28.f+t*32,41.f+t*32})
                    g.DrawEllipse(&glow,x+dx/2-radius,y+dy/2-radius,radius*2,radius*2);
            }
        }
        panel(g,32,789,173,56,14,0xff25273b);
        panel(g,221,789,198,56,14,0xff6d55e7);
        panel(g,435,789,173,56,14,0xff25273b);
        label(g,L"提示  H",32,789,173,56,19,ink,true,true);
        label(g,L"重新开始  R",221,789,198,56,19,ink,true,true);
        label(g,sound?L"音效  开":L"音效  关",435,789,173,56,19,ink,true,true);
        wstring info=k<0?msg:L"第 "+to_wstring(k+1)+L" 轮连锁    +"+to_wstring(turn.history[k].points)+L" 分";
        label(g,info,0,847,W,37,16,k<0?muted:0xffffd366,false,true);
        if(!busy&&game.outcome()!=Outcome::Playing){
            bool win=game.outcome()==Outcome::Won;
            panel(g,32,194,576,576,16,0xaa020417);
            panel(g,97,332,446,288,24,0xff1b1e36,0xff595888);
            label(g,win?L"挑战成功！":L"步数用完了",97,365,446,60,35,win?0xffffd560:ink,true,true);
            label(g,L"最终得分  "+to_wstring(score)+L"    ·    最高连锁  "+to_wstring(game.best),97,442,446,42,21,ink,false,true);
            panel(g,214,526,212,54,13,0xff7257ed);label(g,L"再来一局",214,526,212,54,21,ink,true,true);
        }
    }
    int previousBest=0;
    bool fixture=false;
};
View view;
void save(const wchar_t* file,int ms){
    Bitmap img(W,H,PixelFormat32bppARGB);
    {Graphics g(&img);view.paint(g,ms);}
    CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
    if(img.Save(file,&png)!=Ok)throw std::runtime_error("PNG");
}
// 无窗口重放，同样走点击处理函数和控制器。
int replay(){
    view.fixture=true;view.sound=false;demo::setup(view.game);view.game.best=1;view.help();view.tips=demo::last;
    save(L"start.png",0);
    view.down(428,446);view.up(428,446);view.down(500,446);view.up(500,446);
    if(!view.busy||view.game.score!=3000)return 1;
    view.reset();if(view.game.moves!=0)return 2;
    save(L"first.png",110+180);save(L"second.png",110+180+510);
    view.since-=2000;view.tick();save(L"win.png",0);
    view.reset();if(view.game.moves!=30)return 3;
    demo::setup(view.game,2800);view.game.best=1;demo::index=0;
    view.down(428,446);view.up(500,446);view.since-=2000;view.tick();
    if(view.game.outcome()!=Outcome::Lost)return 4;
    save(L"loss.png",0);view.reset();view.game=GameController(2026);view.help();if(!view.tips)return 5;save(L"hint.png",0);
    return 0;
}
float zoom=1;
LRESULT CALLBACK window(HWND h,UINT m,WPARAM key,LPARAM param){
    auto x=int(GET_X_LPARAM(param)/zoom),y=int(GET_Y_LPARAM(param)/zoom);
    switch(m){
    case WM_ERASEBKGND:return 1;
    case WM_LBUTTONDOWN:SetCapture(h);view.down(x,y);break;
    case WM_LBUTTONUP:ReleaseCapture();view.up(x,y);break;
    case WM_KEYDOWN:if(key=='R')view.reset();if(key=='H')view.help();break;
    case WM_TIMER:if(!view.busy)return 0;view.tick();break;
    case WM_PAINT:{
        PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);
        Bitmap buf(W,H,PixelFormat32bppPARGB);
        {Graphics gr(&buf);view.paint(gr,int(GetTickCount64()-view.since));}
        {Graphics screen(dc);screen.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        screen.DrawImage(&buf,0,0,int(W*zoom),int(H*zoom));}
        EndPaint(h,&ps);return 0;
    }
    case WM_DESTROY:PostQuitMessage(0);return 0;
    default:return DefWindowProcW(h,m,key,param);
    }
    InvalidateRect(h,nullptr,FALSE);return 0;
}
}
int WINAPI wWinMain(HINSTANCE app,HINSTANCE,LPWSTR cmd,int show){
    SetProcessDPIAware();GdiplusStartupInput cfg;ULONG_PTR token;
    if(GdiplusStartup(&token,&cfg,nullptr)!=Ok)return 10;
    if(wcscmp(cmd,L"--replay")==0){int rc=replay();GdiplusShutdown(token);return rc;}
    RECT desk{};SystemParametersInfo(SPI_GETWORKAREA,0,&desk,0);
    zoom=std::min({1.4f,(desk.bottom-desk.top-82)/float(H),(desk.right-desk.left-38)/float(W)});
    WNDCLASSW wc{};wc.hInstance=app;wc.lpfnWndProc=window;wc.lpszClassName=L"GemMatch5";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);
    RegisterClassW(&wc);
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT rect{0,0,int(W*zoom),int(H*zoom)};AdjustWindowRect(&rect,style,FALSE);
    int w=rect.right-rect.left,ht=rect.bottom-rect.top;
    auto h=CreateWindowW(wc.lpszClassName,L"宝石消消乐   /   30 步挑战",style,(desk.left+desk.right-w)/2,(desk.top+desk.bottom-ht)/2,w,ht,nullptr,nullptr,app,nullptr);
    if(!h)return 11;
    SetTimer(h,1,16,nullptr);ShowWindow(h,show);
    MSG e{};while(GetMessageW(&e,nullptr,0,0)>0){TranslateMessage(&e);DispatchMessageW(&e);}
    GdiplusShutdown(token);return 0;
}

