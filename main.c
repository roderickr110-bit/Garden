#include <nds.h>
#include <stdio.h>
#include <string.h>

#define MAXB 64
#define MAXT 60
typedef struct { float x,y,hp,max,spd,slow; int next,alive,boss,kind; } Bug;
typedef struct { int gx,gy,kind,lvl,cd,paid; } Tower;

/* path corners in 16px cells; -1 ends a path */
static const int path[8][20]={
 {-1,1,12,1,12,5,3,5,3,9,16,9,-1},
 {2,-1,2,9,7,9,7,2,12,2,12,12,-1},
 {-1,10,4,10,4,2,10,2,10,8,16,8,-1},
 {-1,5,3,5,3,1,8,1,8,10,13,10,13,4,16,4,-1},
 {8,-1,8,3,2,3,2,8,13,8,13,12,-1},
 {16,1,1,1,1,6,12,6,12,10,-1,10,-1},
 {-1,2,6,2,6,9,11,9,11,3,16,3,-1},
 {13,-1,13,3,2,3,2,6,13,6,13,9,4,9,4,12,-1}};
static const char *tname[3]={"Cactus","Frost","Bomb"};
static const int tcost[3]={60,75,120},trange[3]={42,38,48},tdmg[3]={10,4,28},trate[3]={54,54,96};

static u16 back[256*192];
static Bug bug[MAXB];
static Tower tw[MAXT];
static int count,coins,lives,wave,queue,timer,level,pick,sel=-1,state; /* state 1 lost, 2 won */
static u8 road[12][16];

static void box(int x,int y,int w,int h,u16 c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)
  if(i>=0&&i<256&&j>=0&&j<192)back[j*256+i]=c|BIT(15);
}
static float px(int i){return path[level][i*2]*16+8;}
static float py(int i){return path[level][i*2+1]*16+8;}
static int ends(int i){ /* true past the last corner */
 int n=0; while(n<19&&!(path[level][n]==-1&&(n==18||path[level][n+1]==0))) n++;
 return i>=n/2;
}
static void load(void){
 memset(road,0,sizeof road); memset(bug,0,sizeof bug);
 count=wave=queue=timer=state=0; sel=-1; coins=250+level*30; lives=15;
 for(int i=1;!ends(i);i++){
  int x=path[level][i*2-2],y=path[level][i*2-1],ex=path[level][i*2],ey=path[level][i*2+1];
  for(;;){
   if(x>=0&&x<16&&y>=0&&y<12)road[y][x]=1;
   if(x==ex&&y==ey)break;
   x+=(ex>x)-(ex<x); y+=(ey>y)-(ey<y);
  }
 }
}
static void spawn(void){
 for(int i=0;i<MAXB;i++)if(!bug[i].alive){
  int boss=wave%5==0&&queue==1,kind=wave<3?0:queue%3;
  float hp=(24+wave*9+wave*wave)*(1+level*0.08f)*(boss?6:1)*(kind==1?0.5f:kind==2?2.0f:1);
  float spd=(kind==1?1.1f:kind==2?0.45f:0.7f)+wave*0.02f;
  bug[i]=(Bug){px(0),py(0),hp,hp,boss?0.4f:spd,0,1,1,boss,kind};
  return;
 }
}
static int left(void){int n=0;for(int i=0;i<MAXB;i++)n+=bug[i].alive;return n;}
static void step(void){
 if(state)return;
 int had=left();
 if(queue&&--timer<=0){spawn();queue--;timer=32;}
 for(int i=0;i<MAXB;i++){
  Bug *b=&bug[i]; if(!b->alive)continue;
  float s=b->slow>0?b->spd/2:b->spd; b->slow--;
  float dx=px(b->next)-b->x,dy=py(b->next)-b->y;
  if(dx>s)b->x+=s; else if(dx<-s)b->x-=s; else b->x+=dx;
  if(dy>s)b->y+=s; else if(dy<-s)b->y-=s; else b->y+=dy;
  if(b->x==px(b->next)&&b->y==py(b->next)&&ends(++b->next)){b->alive=0;lives-=b->boss?5:1;}
 }
 for(int i=0;i<count;i++){
  Tower *t=&tw[i]; if(t->cd>0){t->cd--;continue;}
  float x=t->gx*16+8,y=t->gy*16+8,r=trange[t->kind];
  Bug *a=NULL;
  for(int j=0;j<MAXB;j++){Bug *b=&bug[j];
   if(b->alive&&(b->x-x)*(b->x-x)+(b->y-y)*(b->y-y)<r*r&&(!a||b->next>a->next))a=b;}
  if(!a)continue;
  t->cd=trate[t->kind];
  float dmg=tdmg[t->kind]*(1+(t->lvl-1)*0.8f),ax=a->x,ay=a->y;
  for(int j=0;j<MAXB;j++){Bug *b=&bug[j]; if(!b->alive)continue;
   if(b!=a&&!(t->kind==2&&(b->x-ax)*(b->x-ax)+(b->y-ay)*(b->y-ay)<625))continue;
   b->hp-=dmg; if(t->kind==1)b->slow=90;
   if(b->hp<=0){b->alive=0;coins+=b->boss?60:5;}
  }
 }
 if(lives<=0){lives=0;state=1;}
 else if(had&&!left()&&!queue){coins+=20+wave*3;if(wave==10)state=2;}
}
static void draw(void){
 for(int y=0;y<12;y++)for(int x=0;x<16;x++)
  box(x*16,y*16,16,16,road[y][x]?RGB15(26,22,16):(x+y)%2?RGB15(10,20,8):RGB15(11,22,9));
 for(int i=0;i<count;i++){
  int x=tw[i].gx*16,y=tw[i].gy*16,k=tw[i].kind;
  if(i==sel)box(x,y,16,16,RGB15(31,31,31));
  box(x+2,y+2,12,12,k==0?RGB15(2,14,3):k==1?RGB15(14,26,31):RGB15(26,6,5));
  for(int l=0;l<tw[i].lvl;l++)box(x+3+l*4,y+11,3,3,RGB15(31,27,0));
 }
 for(int i=0;i<MAXB;i++){Bug *b=&bug[i]; if(!b->alive)continue;
  int r=b->boss?8:b->kind==2?6:4,x=b->x,y=b->y;
  box(x-r,y-r,r*2,r*2,b->boss?RGB15(20,0,20):b->kind==1?RGB15(31,16,0):b->kind==2?RGB15(8,8,8):RGB15(18,4,2));
  box(x-6,y-r-3,12,2,RGB15(8,0,0));
  int w=12*b->hp/b->max; box(x-6,y-r-3,w,2,RGB15(31,29,4));
 }
}
static void text(void){
 iprintf("\x1b[1;1HGARDEN GUARD  Level %d/8 ",level+1);
 iprintf("\x1b[4;1HCoins %-5d Lives %-3d Wave %d/10 ",coins,lives,wave);
 iprintf("\x1b[7;1HTower: %-6s cost %-4d",tname[pick],tcost[pick]);
 iprintf("\x1b[9;1HLeft/Right: pick tower\n Tap grass: build (5 Cactus max)\n Tap tower: select\n A: upgrade  B: sell\n START: next wave");
 iprintf("\x1b[16;1H%-30s",state==1?"You lost. START to retry":state==2?"Level clear! START for next":"");
}
int main(void){
 videoSetMode(MODE_FB0); vramSetBankA(VRAM_A_LCD);
 consoleDemoInit(); lcdMainOnBottom();
 load();
 while(pmMainLoop()){
  scanKeys(); int k=keysDown();
  if(k&KEY_LEFT)pick=(pick+2)%3;
  if(k&KEY_RIGHT)pick=(pick+1)%3;
  if(k&KEY_START){
   if(state){if(state==2)level=(level+1)%8;load();}
   else if(!queue&&!left()){wave++;queue=8+wave*2;timer=0;}
  }
  if((k&KEY_TOUCH)&&!state){
   touchPosition p; touchRead(&p);
   int gx=p.px/16,gy=p.py/16,cactus=0; sel=-1;
   for(int i=0;i<count;i++){if(tw[i].gx==gx&&tw[i].gy==gy)sel=i;if(tw[i].kind==0)cactus++;}
   if(sel<0&&gy<12&&!road[gy][gx]&&count<MAXT&&coins>=tcost[pick]&&!(pick==0&&cactus>=5)){
    coins-=tcost[pick]; tw[count++]=(Tower){gx,gy,pick,1,0,tcost[pick]};
   }
  }
  if(sel>=0&&!state){
   Tower *t=&tw[sel]; int up=tcost[t->kind]*t->lvl*4/5;
   if((k&KEY_A)&&t->lvl<3&&coins>=up){coins-=up;t->paid+=up;t->lvl++;}
   if(k&KEY_B){coins+=t->paid*7/10;tw[sel]=tw[--count];sel=-1;}
  }
  step(); draw(); text();
  swiWaitForVBlank();
  DC_FlushRange(back,sizeof back); dmaCopy(back,VRAM_A,sizeof back);
 }
 return 0;
}
