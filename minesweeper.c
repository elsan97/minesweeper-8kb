#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define W 9
#define H 9
#define M 10
#define CS 24
#define PAD 2

static Display *d;
static Window win;
static GC gc;
static int cells[W*H];
static int state[W*H];
static int over, won, first;

static void gen(int sx, int sy){
    memset(cells,0,sizeof(cells));
    int placed=0;
    while(placed<M){
        int x=rand()%W, y=rand()%H;
        if(x==sx&&y==sy) continue;
        int i=y*W+x;
        if(cells[i]==-1) continue;
        cells[i]=-1; placed++;
    }
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int i=y*W+x;
        if(cells[i]==-1) continue;
        int n=0;
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            if(!dx&&!dy) continue;
            int nx=x+dx, ny=y+dy;
            if(nx<0||nx>=W||ny<0||ny>=H) continue;
            if(cells[ny*W+nx]==-1) n++;
        }
        cells[i]=n;
    }
}

static void reveal(int x,int y){
    if(x<0||x>=W||y<0||y>=H) return;
    int i=y*W+x;
    if(state[i]||cells[i]==-1) return;
    state[i]=1;
    if(cells[i]==0){
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
            if(dx||dy) reveal(x+dx,y+dy);
    }
}

static void check(void){
    int open=0;
    for(int i=0;i<W*H;i++) if(state[i]==1) open++;
    if(open==W*H-M) won=1;
}

static const unsigned char font[8][7]={
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, /* 2 */
    {0x0E,0x11,0x01,0x06,0x01,0x11,0x0E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
};

static void draw(void){
    XSetForeground(d,gc,0x000000);
    XFillRectangle(d,win,gc,0,0,W*CS+PAD*2,H*CS+PAD*2);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int i=y*W+x;
        int px=PAD+x*CS, py=PAD+y*CS;
        int isMine = cells[i]==-1;
        if(state[i]==1 || (over && isMine)){
            XSetForeground(d,gc,isMine?0xFF0000:0x404040);
            XFillRectangle(d,win,gc,px+1,py+1,CS-2,CS-2);
            if(!isMine && cells[i]>0 && cells[i]<=8){
                XSetForeground(d,gc,0xFFFFFF);
                const unsigned char *f=font[cells[i]-1];
                for(int r=0;r<7;r++)for(int c=0;c<5;c++)
                    if(f[r]&(1<<(4-c)))
                        XFillRectangle(d,win,gc,px+8+c*2,py+5+r*2,2,2);
            }
        } else {
            XSetForeground(d,gc,state[i]==2?0x00AA00:0xC0C0C0);
            XFillRectangle(d,win,gc,px+1,py+1,CS-2,CS-2);
        }
    }
    if(over||won){
        XSetForeground(d,gc,won?0x00FF00:0xFF0000);
        XFillRectangle(d,win,gc,0,0,W*CS+PAD*2,4);
    }
    XFlush(d);
}

static void reset(void){
    memset(state,0,sizeof(state));
    over=won=first=0;
    srand(time(0));
}

int main(void){
    d=XOpenDisplay(0);
    if(!d) return 1;
    int scr=DefaultScreen(d);
    win=XCreateSimpleWindow(d,RootWindow(d,scr),0,0,W*CS+PAD*2,H*CS+PAD*2,0,0,0);
    XSelectInput(d,win,ExposureMask|ButtonPressMask|KeyPressMask);
    XMapWindow(d,win);
    gc=XCreateGC(d,win,0,0);
    reset();
    XEvent e;
    for(;;){
        XNextEvent(d,&e);
        if(e.type==Expose) draw();
        else if(e.type==KeyPress){
            if(XLookupKeysym(&e.xkey,0)==XK_r) reset();
            draw();
        } else if(e.type==ButtonPress){
            if(over||won) continue;
            int x=(e.xbutton.x-PAD)/CS, y=(e.xbutton.y-PAD)/CS;
            if(x<0||x>=W||y<0||y>=H) continue;
            int i=y*W+x;
            if(e.xbutton.button==1){
                if(state[i]==2) continue;
                if(!first){ gen(x,y); first=1; }
                if(cells[i]==-1){ state[i]=1; over=1; }
                else { reveal(x,y); check(); }
            } else if(e.xbutton.button==3){
                if(state[i]==0) state[i]=2;
                else if(state[i]==2) state[i]=0;
            }
            draw();
            if(over || won){
                sleep(3);
                reset();
                draw();
            }
        }
    }
}
