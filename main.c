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
static const int tcost[3]={60,75,120},trange[3]={52,48,56},tdmg[3]={10,4,28},trate[3]={40,48,80};

static u16 back[256*192];
static const u16 cactus_img[418]={0,0,0,0,0,0,0,0,32807,32846,32880,32807,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,32817,32857,32858,32845,0,0,0,0,0,0,0,0,0,0,0,0,44429,51796,32768,32871,32946,32878,0,0,43373,0,0,0,0,0,0,0,0,0,0,39111,40298,33257,33455,33554,33554,33293,40267,51829,0,0,0,0,0,0,0,0,0,0,32929,33352,33585,43636,36530,33621,33456,42511,40135,0,0,0,0,0,0,0,0,46543,41226,32903,35148,34027,53943,43441,35186,36147,44501,39147,0,0,0,0,0,0,0,0,43373,42286,34891,38064,37041,39183,38129,37074,37105,33997,32935,0,0,0,0,0,0,0,0,32769,32867,33027,33094,34121,33033,33197,33326,33423,33554,33359,0,0,0,0,0,0,0,0,0,33092,37516,37682,33552,33389,33193,33556,33721,34383,34186,32800,35309,36367,0,0,0,0,39176,0,33057,36393,36528,33586,33588,38086,37193,33588,38053,34219,37095,35572,33654,39307,0,0,34251,34581,40299,33889,33217,33483,33553,33653,34088,33195,33687,33128,33261,37062,36528,33619,33193,0,34914,33421,33719,38315,33062,33289,33384,33518,33587,33588,33586,33587,33653,33391,33092,33552,33551,33126,0,0,33287,33583,33521,33620,33388,33286,33484,33552,33586,33585,33620,33618,33357,33255,33549,33418,34019,0,0,37223,33349,33483,33450,33090,33318,33449,33485,33551,33553,33620,33584,33323,33057,34310,35109,40136,0,0,0,36165,39368,32864,33025,33415,33416,33483,33517,33518,33552,33550,33289,32768,40233,0,0,0,0,0,0,42282,0,33123,33382,33416,33482,33484,33517,33517,33516,33126,0,0,0,0,0,0,0,0,0,0,33091,33348,33381,33416,33481,33484,33483,33449,33092,0,0,0,0,0,0,0,0,0,0,32962,33156,33187,33415,33415,33481,33416,33285,32896,0,0,0,0,0,0,0,0,32993,33060,33421,33518,33221,33187,33381,33447,33219,33255,33094,33287,33124,0,0,0,0,0,0,32960,33448,33579,33513,33382,33089,33217,33218,33186,33514,33614,33286,32896,0,0,0,0,0,0,32864,33090,33122,33025,33952,33984,33952,33984,33984,32993,33155,33026,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static Bug bug[MAXB];
static Tower tw[MAXT];
static int count,coins,lives,wave,queue,timer,level,pick,sel=-1,state; /* state 1 lost, 2 won */
static u8 road[12][16];

static void box(int x,int y,int w,int h,u16 c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)
  if(i>=0&&i<256&&j>=0&&j<192)back[j*256+i]=c|BIT(15);
}
static void cactus(int x,int y){
 for(int j=0;j<22;j++)for(int i=0;i<19;i++){u16 c=cactus_img[j*19+i];if(c)box(x+i,y+j,1,1,c);}
}
static float px(int i){return path[level][i*2]*16+8;}
static float py(int i){return path[level][i*2+1]*16+8;}
static int ends(int i){ /* true past the last corner */
 int n=0; while(n<19&&!(path[level][n]==-1&&(n==18||path[level][n+1]==0))) n++;
 return i>=n/2;
}
static void load(void){
 memset(road,0,sizeof road); memset(bug,0,sizeof bug);
 count=wave=queue=timer=state=0; sel=-1; coins=360+level*40; lives=15;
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
  float hp=(24+wave*8+wave*wave*1.0f)*(1+level*0.04f)*(boss?4:1)*(kind==1?0.5f:kind==2?2.0f:1);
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
   if(b->hp<=0){b->alive=0;coins+=b->boss?60:8;}
  }
 }
 if(lives<=0){lives=0;state=1;}
 else if(had&&!left()&&!queue){coins+=20+wave*3;if(wave==10)state=2;}
}
static int isroad(int x,int y){return x<0||x>15||y<0||y>11||road[y][x];}
static void dot(int x,int y,int r,u16 c){
 for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)box(x+i,y+j,1,1,c);
}
static void draw(void){
 for(int cy=0;cy<12;cy++)for(int cx=0;cx<16;cx++){
  int x=cx*16,y=cy*16,n=(cx*7+cy*5+cx*cy*3)%13;
  if(road[cy][cx]){
   u16 edge=RGB15(17,12,6);
   box(x,y,16,16,RGB15(27,22,15));
   box(x+3,y+4,2,2,RGB15(22,17,11)); box(x+10,y+11,2,1,RGB15(30,27,20));
   if(!isroad(cx,cy-1))box(x,y,16,2,edge);
   if(!isroad(cx,cy+1))box(x,y+14,16,2,edge);
   if(!isroad(cx-1,cy))box(x,y,2,16,edge);
   if(!isroad(cx+1,cy))box(x+14,y,2,16,edge);
  }else{
   box(x,y,16,16,(cx+cy)%2?RGB15(10,20,8):RGB15(11,22,9));
   box(x+3,y+5,1,3,RGB15(6,15,5)); box(x+11,y+11,1,3,RGB15(16,27,11));
   if(n==0){box(x+7,y+6,3,3,RGB15(31,31,31)); box(x+8,y+7,1,1,RGB15(31,24,0));}
   if(n==5){box(x+4,y+10,3,3,RGB15(31,18,22)); box(x+5,y+11,1,1,RGB15(31,28,6));}
   if(n==9){dot(x+10,y+5,3,RGB15(17,18,17)); box(x+8,y+3,2,1,RGB15(25,26,25));}
  }
 }
 for(int i=1;!ends(i);i++)if(ends(i+1)){ /* house at the exit */
  int x=px(i),y=py(i); x=x<10?10:x>245?245:x; y=y<10?10:y>181?181:y;
  box(x-7,y-2,14,10,RGB15(31,28,22));
  for(int j=0;j<7;j++)box(x-2-j,y-9+j,4+j*2,1,RGB15(26,6,4));
  box(x-2,y+2,4,6,RGB15(14,8,3));
 }
 for(int i=0;i<count;i++){
  int x=tw[i].gx*16,y=tw[i].gy*16,k=tw[i].kind;
  box(x+2,y+13,12,3,RGB15(8,9,8));
  if(k==0)cactus(x-1,y-6);
  else if(k==1){
   dot(x+8,y+7,7,RGB15(12,22,31)); dot(x+8,y+7,5,RGB15(22,29,31));
   box(x+7,y+2,2,11,RGB15(31,31,31)); box(x+3,y+6,11,2,RGB15(31,31,31));
  }else{
   box(x+5,y+8,6,6,RGB15(30,27,21)); dot(x+8,y+6,6,RGB15(28,5,4));
   box(x+2,y+8,13,2,RGB15(19,2,2)); dot(x+5,y+4,1,RGB15(31,31,31)); dot(x+11,y+5,1,RGB15(31,31,31));
  }
  for(int l=0;l<tw[i].lvl;l++)box(x+3+l*4,y+13,3,3,RGB15(31,27,0));
 }
 for(int i=0;i<MAXB;i++){Bug *b=&bug[i]; if(!b->alive)continue;
  int r=b->boss?8:b->kind==2?6:4,x=b->x,y=b->y;
  u16 c=b->boss?RGB15(20,0,20):b->kind==1?RGB15(31,16,0):b->kind==2?RGB15(8,8,10):RGB15(18,4,2);
  dot(x,y,r,c); if(b->slow>0)dot(x,y,r/2,RGB15(18,26,31));
  box(x-3,y-2,2,2,RGB15(31,31,31)); box(x+2,y-2,2,2,RGB15(31,31,31));
  box(x-6,y-r-3,12,2,RGB15(8,0,0));
  int w=12*b->hp/b->max; box(x-6,y-r-3,w,2,RGB15(31,29,4));
 }
 if(sel>=0){
  int x=tw[sel].gx*16,y=tw[sel].gy*16,r=trange[tw[sel].kind];
  u16 c=RGB15(31,31,0);
  box(x-1,y-1,18,2,c); box(x-1,y+15,18,2,c); box(x-1,y-1,2,18,c); box(x+15,y-1,2,18,c);
  for(int dy=-r;dy<=r;dy+=3)for(int dx=-r;dx<=r;dx+=3){int d=dx*dx+dy*dy;
   if(d<=r*r&&d>(r-3)*(r-3))box(x+8+dx,y+8+dy,2,2,RGB15(31,31,31));}
 }
}
static void text(void){
 static const char *tdesc[3]={"Cheap, quick shots. Max 5.","Slows enemies down.","Splash damage on groups."};
 iprintf("\x1b[0;1HGARDEN GUARD      Level %d/8 ",level+1);
 iprintf("\x1b[2;1HCoins %-5d Lives %-3d Wave %d/10 ",coins,lives,wave);
 for(int i=0;i<3;i++){
  int row=4+i*3,on=i==pick;
  if(on)iprintf("\x1b[33;1m");
  iprintf("\x1b[%d;1H%s",row,on?"+----------------------------+":"                              ");
  iprintf("\x1b[%d;1H%c %-8s %4d coins       %c",row+1,on?'|':' ',tname[i],tcost[i],on?'|':' ');
  iprintf("\x1b[%d;1H%s",row+2,on?"+----------------------------+":"                              ");
  if(on)iprintf("\x1b[39;0m");
 }
 iprintf("\x1b[14;1H%-30s",tdesc[pick]);
 if(sel>=0){Tower *t=&tw[sel];
  iprintf("\x1b[16;1H%-8s level %d            ",tname[t->kind],t->lvl);
  if(t->lvl<3)iprintf("\x1b[17;1HA upgrade %-4d  B sell %-4d   ",tcost[t->kind]*t->lvl*4/5,t->paid*7/10);
  else iprintf("\x1b[17;1HMax level       B sell %-4d   ",t->paid*7/10);
 }else iprintf("\x1b[16;1H%-30s\x1b[17;1H%-30s","","");
 iprintf("\x1b[19;1HLeft/Right: choose tower\n Tap grass: build\n Tap a tower: select");
 iprintf("\x1b[23;1H%-30s",state==1?"You lost. START to retry":state==2?"Level clear! START for next":queue||left()?"Wave in progress":"Press START for next wave");
}
static void title_draw(void){
 box(0,0,256,192,RGB15(12,23,30));
 box(206,16,26,26,RGB15(31,28,6));
 box(30,34,44,10,RGB15(31,31,31)); box(40,26,22,10,RGB15(31,31,31));
 for(int x=0;x<256;x++){int d=(x-128)*(x-128); box(x,112+d/600,1,80,RGB15(11,23,8));}
 for(int y=124;y<192;y+=4)box(120+((y/16)%2)*10-(y-124)/6,y,16+(y-124)/3,4,RGB15(27,23,16));
 cactus(56,120); cactus(186,126);
 for(int i=0;i<40;i++)box((i*67)%252,142+(i*29)%46,3,3,i%2?RGB15(31,31,31):RGB15(31,24,6));
}
static void title_text(void){
 iprintf("\x1b[5;8HG A R D E N");
 iprintf("\x1b[7;9HG U A R D");
 iprintf("\x1b[11;3HStop the invaders!");
 iprintf("\x1b[16;3HTap or press START");
}
int main(void){
 int title=1;
 videoSetMode(MODE_FB0); vramSetBankA(VRAM_A_LCD);
 consoleDemoInit(); lcdMainOnBottom();
 load();
 while(pmMainLoop()){
  scanKeys(); int k=keysDown();
  if(title){
   if(k&(KEY_TOUCH|KEY_START)){title=0;consoleClear();}
   else{title_draw();title_text();}
   swiWaitForVBlank(); DC_FlushRange(back,sizeof back); dmaCopy(back,VRAM_A,sizeof back);
   continue;
  }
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
