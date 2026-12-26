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
static const char *tname[6]={"Cactus","Frost","Bomb","Zapper","Flame","Sniper"};
static const char *tdesc[6]={"Cheap, quick shots. Max 5.","Slows enemies down.","Splash damage on groups.","Hits up to 3 enemies.","Fast short-range burn.","Huge range and damage."};
static const int tcost[6]={60,75,120,140,150,175},trange[6]={52,48,56,54,38,110},tdmg[6]={10,4,28,14,6,80},trate[6]={40,48,80,36,12,130},need[6]={0,0,0,2,4,6};
typedef struct{const char *name;u16 a,b,road;}Theme;
#define T(n,r,g,b,R,G,B) {n,RGB15(r,g,b),RGB15(r+1,g+2,b+1),RGB15(R,G,B)}
static const Theme th[20]={T("Garden",10,20,8,27,22,15),T("Desert",26,21,11,29,26,18),T("Snow",25,27,28,20,22,26),T("Night",5,9,12,16,15,14),T("Beach",27,24,15,29,27,20),
T("Volcano",12,6,6,22,13,8),T("Swamp",11,14,6,20,18,11),T("Candy",29,19,23,30,28,22),T("Jungle",5,14,6,23,18,10),T("Cave",11,10,9,20,19,17),
T("Ocean",6,17,23,28,25,18),T("Farm",17,22,9,25,19,12),T("Space",4,3,9,13,13,20),T("Haunted",10,8,13,19,17,19),T("Toybox",27,22,12,30,28,23),
T("Autumn",23,14,6,28,23,15),T("Crystal",19,21,28,29,29,30),T("Factory",15,16,17,24,23,20),T("Sky",18,25,30,30,30,28),T("Castle",13,17,11,21,21,20)};
static const struct{const char *name,*rule;int lv,coins,lives,limit,mask;}chl[5]={
{"No Cactus","Frost and Bomb only",0,700,15,99,6},{"Tight Budget","Only 250 coins",1,250,15,99,63},{"Last Stand","1 life",2,900,1,99,63},
{"Rich Rush","Faster enemies",3,900,15,99,63},{"Six Towers","Max 6 towers",0,600,15,6,63}};
static int ch=-1,unlocked,stars[20],done[5],speed=1,autoon,autot,screen,cur,sure;

static u16 back[256*192];
static const u16 cactus_img[418]={0,0,0,0,0,0,0,0,32807,32846,32880,32807,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,32817,32857,32858,32845,0,0,0,0,0,0,0,0,0,0,0,0,44429,51796,32768,32871,32946,32878,0,0,43373,0,0,0,0,0,0,0,0,0,0,39111,40298,33257,33455,33554,33554,33293,40267,51829,0,0,0,0,0,0,0,0,0,0,32929,33352,33585,43636,36530,33621,33456,42511,40135,0,0,0,0,0,0,0,0,46543,41226,32903,35148,34027,53943,43441,35186,36147,44501,39147,0,0,0,0,0,0,0,0,43373,42286,34891,38064,37041,39183,38129,37074,37105,33997,32935,0,0,0,0,0,0,0,0,32769,32867,33027,33094,34121,33033,33197,33326,33423,33554,33359,0,0,0,0,0,0,0,0,0,33092,37516,37682,33552,33389,33193,33556,33721,34383,34186,32800,35309,36367,0,0,0,0,39176,0,33057,36393,36528,33586,33588,38086,37193,33588,38053,34219,37095,35572,33654,39307,0,0,34251,34581,40299,33889,33217,33483,33553,33653,34088,33195,33687,33128,33261,37062,36528,33619,33193,0,34914,33421,33719,38315,33062,33289,33384,33518,33587,33588,33586,33587,33653,33391,33092,33552,33551,33126,0,0,33287,33583,33521,33620,33388,33286,33484,33552,33586,33585,33620,33618,33357,33255,33549,33418,34019,0,0,37223,33349,33483,33450,33090,33318,33449,33485,33551,33553,33620,33584,33323,33057,34310,35109,40136,0,0,0,36165,39368,32864,33025,33415,33416,33483,33517,33518,33552,33550,33289,32768,40233,0,0,0,0,0,0,42282,0,33123,33382,33416,33482,33484,33517,33517,33516,33126,0,0,0,0,0,0,0,0,0,0,33091,33348,33381,33416,33481,33484,33483,33449,33092,0,0,0,0,0,0,0,0,0,0,32962,33156,33187,33415,33415,33481,33416,33285,32896,0,0,0,0,0,0,0,0,32993,33060,33421,33518,33221,33187,33381,33447,33219,33255,33094,33287,33124,0,0,0,0,0,0,32960,33448,33579,33513,33382,33089,33217,33218,33186,33514,33614,33286,32896,0,0,0,0,0,0,32864,33090,33122,33025,33952,33984,33952,33984,33984,32993,33155,33026,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static Bug bug[MAXB];
static Tower tw[MAXT];
static int count,coins,lives,wave,queue,timer,level,pick,sel=-1,state; /* state 1 lost, 2 won */
static u8 road[12][16];
static int frame,kills;
typedef struct{int x,y,ax,ay,kind,life;}Shot;
static Shot shot[MAXT];

static void box(int x,int y,int w,int h,u16 c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)
  if(i>=0&&i<256&&j>=0&&j<192)back[j*256+i]=c|BIT(15);
}
static void cactus(int x,int y){
 for(int j=0;j<22;j++)for(int i=0;i<19;i++){u16 c=cactus_img[j*19+i];if(c)box(x+i,y+j,1,1,c);}
}
static int cellx(int i){int v=path[level%8][i*2];return level>=8&&level<16?15-v:v;}
static int celly(int i){int v=path[level%8][i*2+1];return level>=16?11-v:v;}
static float px(int i){return cellx(i)*16+8;}
static float py(int i){return celly(i)*16+8;}
static int ends(int i){ /* true past the last corner */
 int n=0; while(n<19&&!(path[level%8][n]==-1&&(n==18||path[level%8][n+1]==0))) n++;
 return i>=n/2;
}
static void load(void){
 memset(road,0,sizeof road); memset(bug,0,sizeof bug);
 count=wave=queue=timer=state=kills=0; memset(shot,0,sizeof shot); sel=-1; coins=360+level*40; lives=15; autot=0;
 if(ch>=0){coins=chl[ch].coins;lives=chl[ch].lives;}
 for(int i=1;!ends(i);i++){
  int x=cellx(i-1),y=celly(i-1),ex=cellx(i),ey=celly(i);
  for(;;){
   if(x>=0&&x<16&&y>=0&&y<12)road[y][x]=1;
   if(x==ex&&y==ey)break;
   x+=(ex>x)-(ex<x); y+=(ey>y)-(ey<y);
  }
 }
}
static void spawn(void){
 for(int i=0;i<MAXB;i++)if(!bug[i].alive){
  int boss=wave%5==0&&queue==1,kind=wave<2?0:queue%(wave<4?3:4);
  float hp=(24+wave*8+wave*wave*1.0f)*(1+level*0.035f)*(boss?4:1)*(kind==1?0.5f:kind==2?2.0f:kind==3?1.3f:1);
  float spd=(kind==1?1.1f:kind==2?0.45f:0.7f)+wave*0.02f;
  if(ch==3)spd*=1.15f;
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
  shot[i]=(Shot){x,y,a->x,a->y,t->kind,10};
  float dmg=tdmg[t->kind]*(1+(t->lvl-1)*0.8f),ax=a->x,ay=a->y;
  int chain=0;
  for(int j=0;j<MAXB;j++){Bug *b=&bug[j]; if(!b->alive)continue;
   float d2=(b->x-ax)*(b->x-ax)+(b->y-ay)*(b->y-ay);
   if(b!=a&&!((t->kind==2&&d2<625)||(t->kind==4&&d2<400)||(t->kind==3&&d2<1600&&chain++<2)))continue;
   b->hp-=dmg; if(t->kind==1)b->slow=90;
   if(b->hp<=0){b->alive=0;kills++;coins+=b->boss?60:8;}
  }
 }
 if(lives<=0){lives=0;state=1;}
 else if(had&&!left()&&!queue){coins+=20+wave*3;if(wave==10){state=2;
  if(ch>=0)done[ch]=1;else{int s=lives>=13?3:lives>=8?2:1;if(s>stars[level])stars[level]=s;if(level<19&&unlocked<level+1)unlocked=level+1;}}}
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
   box(x,y,16,16,th[level].road);
   box(x+3,y+4,2,2,RGB15(22,17,11)); box(x+10,y+11,2,1,RGB15(30,27,20));
   if(!isroad(cx,cy-1))box(x,y,16,2,edge);
   if(!isroad(cx,cy+1))box(x,y+14,16,2,edge);
   if(!isroad(cx-1,cy))box(x,y,2,16,edge);
   if(!isroad(cx+1,cy))box(x+14,y,2,16,edge);
  }else{
   box(x,y,16,16,(cx+cy)%2?th[level].a:th[level].b);
   box(x+3,y+5,1,3,RGB15(6,15,5)); box(x+11,y+11,1,3,RGB15(16,27,11));
   if(n==3&&(level==0||level==6||level==8||level==11)){box(x+7,y+9,2,5,RGB15(15,9,4)); dot(x+8,y+6,5,RGB15(4,14,5)); dot(x+6,y+4,2,RGB15(9,21,8));}
   if(n==7&&cx%3==0&&(level==0||level==6||level==10)){dot(x+8,y+8,6,RGB15(8,18,28)); box(x+5,y+6+(frame/20)%3,4,1,RGB15(22,28,31));}
   if((level==2||level==12||level==18)&&n%3==1)box(x+5,y+7,2,2,RGB15(31,31,31));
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
  }else if(k==3){dot(x+8,y+8,6,RGB15(10,10,14));box(x+8,y+2,3,6,RGB15(31,30,0));box(x+5,y+7,6,2,RGB15(31,30,0));box(x+6,y+9,3,5,RGB15(31,30,0));}
  else if(k==4){dot(x+8,y+9,5,RGB15(31,10,0));dot(x+8,y+6,3,RGB15(31,20,0));dot(x+8,y+10,2,RGB15(31,30,8));}
  else if(k==5){dot(x+8,y+8,6,RGB15(9,7,18));box(x+8,y+3,9,3,RGB15(3,3,3));dot(x+8,y+8,2,RGB15(31,6,6));}
  else{
   box(x+5,y+8,6,6,RGB15(30,27,21)); dot(x+8,y+6,6,RGB15(28,5,4));
   box(x+2,y+8,13,2,RGB15(19,2,2)); dot(x+5,y+4,1,RGB15(31,31,31)); dot(x+11,y+5,1,RGB15(31,31,31));
  }
  for(int l=0;l<tw[i].lvl;l++)box(x+3+l*4,y+13,3,3,RGB15(31,27,0));
 }
 for(int i=0;i<MAXB;i++){Bug *b=&bug[i]; if(!b->alive)continue;
  int r=b->boss?8:b->kind==2?6:4,x=b->x,y=b->y;
  u16 c=b->boss?RGB15(20,0,20):b->kind==1?RGB15(31,16,0):b->kind==2?RGB15(8,8,10):RGB15(18,4,2);
  int step2=(frame/6+i)%2;
  box(x-r,y+r-1+step2,2,2,RGB15(3,2,2)); box(x+r-2,y+r-step2,2,2,RGB15(3,2,2));
  box(x-4,y-r-1,1,3,c); box(x+3,y-r-1,1,3,c);
  if(b->boss){box(x-5,y-r-9,10,3,RGB15(31,27,0)); for(int k=0;k<3;k++)box(x-5+k*4,y-r-12,2,3,RGB15(31,27,0));}
  dot(x,y,r,c); if(b->slow>0)dot(x,y,r/2,RGB15(18,26,31));
  box(x-3,y-2,2,2,RGB15(31,31,31)); box(x+2,y-2,2,2,RGB15(31,31,31));
  box(x-6,y-r-3,12,2,RGB15(8,0,0));
  int w=12*b->hp/b->max; box(x-6,y-r-3,w,2,RGB15(31,29,4));
 }
 for(int i=0;i<count;i++){Shot *s=&shot[i]; if(s->life<=0)continue;
  int p=10-s->life,x=s->x+(s->ax-s->x)*p/9,y=s->y+(s->ay-s->y)*p/9;
  dot(x,y,s->kind==2?3:2,s->kind==0?RGB15(3,12,2):s->kind==1?RGB15(24,30,31):s->kind==3?RGB15(31,31,0):s->kind==4?RGB15(31,14,0):RGB15(5,4,4));
  if(s->kind==2&&s->life<5)for(int q=-12;q<=12;q+=4){box(s->ax+q,s->ay-12+(q<0?-q:q)/2,3,3,RGB15(31,20,0));box(s->ax+q,s->ay+12-(q<0?-q:q)/2,3,3,RGB15(31,28,5));}
  s->life--;
 }
 if(sel>=0){
  int x=tw[sel].gx*16,y=tw[sel].gy*16,r=trange[tw[sel].kind];
  u16 c=RGB15(31,31,0);
  box(x-1,y-1,18,2,c); box(x-1,y+15,18,2,c); box(x-1,y-1,2,18,c); box(x+15,y-1,2,18,c);
  for(int dy=-r;dy<=r;dy+=3)for(int dx=-r;dx<=r;dx+=3){int d=dx*dx+dy*dy;
   if(d<=r*r&&d>(r-3)*(r-3))box(x+8+dx,y+8+dy,2,2,RGB15(31,31,31));}
 }
}
/* top screen panels: 8-bit bitmap behind the text console */
static u8 ui[256*192];
static void fill(int x,int y,int w,int ht,int c){
 for(int j=y;j<y+ht;j++)for(int i=x;i<x+w;i++)if(i>=0&&i<256&&j>=0&&j<192)ui[j*256+i]=c;
}
static void panel(int y,int ht,int edge,int in){
 fill(4,y,248,ht,edge); fill(3,y+2,250,ht-4,edge); fill(6,y+2,244,ht-4,in); fill(6,y+2,244,1,4);
}
static void ui_draw(void){
 for(int y=0;y<192;y++)fill(0,y,256,1,(y/8)%2?1:2);
 if(screen==5){
  panel(0,17,3,5);
  panel(22,108,3,5);
  for(int i=0;i<6;i++){
   int y=23+i*16;
   if(i==pick){fill(7,y,242,16,6);fill(9,y+1,238,14,7);}
   int c=need[i]>unlocked?5:8+i;
   fill(222,y+3,12,10,c); fill(224,y+1,8,14,c); fill(225,y+4,3,3,14);
  }
  panel(119,31,3,5); panel(151,33,3,5); panel(182,10,6,7);
 }else if(screen==0){
  panel(18,46,6,7); panel(68,56,3,5); panel(146,18,6,7);
 }else{
  int top=screen==2?16:screen==3?30:screen==1?38:14;
  panel(0,14,6,7); panel(14,screen==2?164:screen==3?136:150,3,5);
  if(screen==1)fill(8,top+cur*16,240,12,7);
  if(screen==2)fill(8,16+cur*8,240,8,7);
  if(screen==3)fill(8,31+cur*24,240,18,7);
 }
}
static int ui_bg;
static void ui_init(void){
 videoSetModeSub(MODE_5_2D|DISPLAY_BG0_ACTIVE);
 ui_bg=bgInitSub(3,BgType_Bmp8,BgSize_B8_256x256,4,0);
 bgSetPriority(ui_bg,3); bgSetPriority(0,0);
 static const u16 pal[15]={0,RGB15(3,9,4),RGB15(4,11,5),RGB15(18,12,6),RGB15(12,15,12),RGB15(2,5,4),RGB15(31,27,4),RGB15(7,13,6),
  RGB15(6,22,6),RGB15(14,26,31),RGB15(28,5,4),RGB15(29,28,4),RGB15(31,14,0),RGB15(15,11,26),RGB15(31,31,31)};
 for(int i=1;i<15;i++)BG_PALETTE_SUB[i]=pal[i];
}
static void ui_show(void){DC_FlushRange(ui,sizeof ui);dmaCopy(ui,bgGetGfxPtr(ui_bg),sizeof ui);}

static void text(void){
 iprintf("\x1b[0;1H%-9s Level %d/20 x%d %s",th[level].name,level+1,speed,autoon?"AUTO":"    ");
 iprintf("\x1b[1;1HCoins %-5d Lives %-3d Wave %d/10 ",coins,lives,wave);
 for(int i=0;i<6;i++){
  if(i==pick)iprintf("\x1b[33;1m");
  if(need[i]>unlocked)iprintf("\x1b[%d;2HLocked: beat level %-5d",3+i*2,need[i]);
  else iprintf("\x1b[%d;2H%-8s %4d coins    ",3+i*2,tname[i],tcost[i]);
  iprintf("\x1b[39;0m");
 }
 iprintf("\x1b[15;1H%-30s",ch>=0?chl[ch].rule:tdesc[pick]);
 iprintf("\x1b[16;1HHit %-3d Range %-3d Kills %-5d",tdmg[pick],trange[pick],kills);
 if(sel>=0){Tower *t=&tw[sel];
  iprintf("\x1b[17;1H%-7s Lv%d A:%-4d B:%-4d ",tname[t->kind],t->lvl,t->lvl<3?tcost[t->kind]*t->lvl*4/5:0,t->paid*7/10);
 }else iprintf("\x1b[17;1H%-30s","");
 iprintf("\x1b[19;1HLeft/Right tower   A upgrade\n B sell  X speed  Y auto\n START wave  SELECT menu");
 iprintf("\x1b[23;1H%-30s",state==1?"You lost. START to retry":state==2?"You won! START to go on":queue||left()?"Wave in progress":(wave+1)%5==0?"BOSS NEXT! Press START":"Press START for next wave");
}
static void tree(int x,int y,int s){
 box(x-1,y,3,s+4,RGB15(12,8,4)); dot(x,y+s+4,s/2,RGB15(7,17,6));
 dot(x,y-3,s,RGB15(4,13,5)); dot(x-s/2,y,s*2/3,RGB15(4,13,5)); dot(x+s/2,y,s*2/3,RGB15(5,14,6));
 dot(x-2,y-5,s*2/3,RGB15(7,18,7)); dot(x-3,y-7,s/3,RGB15(12,23,9));
}
static void title_draw(void){
 for(int y=0;y<120;y+=3)box(0,y,256,3,RGB15(10+y/8,21+y/14,30));
 dot(218,28,19,RGB15(24,28,28)); dot(218,28,14,RGB15(31,30,18)); dot(218,28,11,RGB15(31,28,8));
 for(int i=0;i<3;i++){int x=(frame/(4+i)+i*105)%310-30,y=20+i*17;
  u16 s=RGB15(25,28,31),w=RGB15(31,31,31);
  dot(x,y+2,7,s);dot(x+10,y,9,s);dot(x+21,y+2,7,s);dot(x,y,6,w);dot(x+9,y-4,8,w);dot(x+19,y,6,w);}
 for(int i=0;i<3;i++){int x=(frame/2+i*19)%290-16,y=50+i*6,f=(frame/10+i)%2?2:-1;
  for(int j=1;j<5;j++){box(x-j,y-j*f/2,1,1,RGB15(6,7,10));box(x+j,y-j*f/2,1,1,RGB15(6,7,10));}}
 for(int x=0;x<256;x++){
  int m=x%110-55; m=m<0?-m:m; box(x,66+m*2/3,1,60,RGB15(15,20,25));
  int d=(x-60)*(x-60),e=(x-200)*(x-200);
  int y1=94+d/500,y2=114+e/700;
  box(x,y1,1,192-y1,RGB15(15,24,11)); box(x,y1,1,2,RGB15(20,28,14));
  box(x,y2,1,192-y2,RGB15(9,19,7)); box(x,y2,1,2,RGB15(14,24,9));
 }
 for(int i=0;i<260;i++){int x=(i*97)%256,y=132+(i*53)%60,w=(frame/24+i)%3-1;
  u16 c=i%3?RGB15(6,15,5):RGB15(14,25,9); box(x,y,1,3,c); box(x+w,y-2,1,2,c);}
 for(int y=124;y<192;y+=2){int w=10+(y-124)/2,m=126+((y-124)%40<20?(y-124)%20:20-(y-124)%20)/2-(y-124)/6;
  box(m-w/2-1,y,w+2,2,RGB15(19,15,8)); box(m-w/2,y,w,2,RGB15(27,23,15)); box(m-w/4+(y*7)%9,y,2,1,RGB15(22,18,11));}
 dot(218,160,13,RGB15(6,13,17)); dot(234,162,10,RGB15(6,13,17)); dot(219,159,11,RGB15(11,21,28)); dot(233,161,8,RGB15(11,21,28));
 box(214+(frame/20)%5,156,8,1,RGB15(24,29,31)); box(228-(frame/25)%4,165,6,1,RGB15(20,27,31));
 tree(16,104,9); tree(40,114,7); tree(236,108,10); tree(176,104,6);
 box(112,98,28,20,RGB15(31,28,22)); box(132,98,8,20,RGB15(26,22,17));
 for(int j=0;j<14;j++)box(125-j*3/2,84+j,3+j*3,1,j%3?RGB15(26,8,4):RGB15(20,5,3));
 box(122,106,8,12,RGB15(14,8,3)); box(128,112,1,2,RGB15(31,27,6)); box(115,103,5,5,RGB15(14,23,30)); box(133,103,5,5,RGB15(14,23,30));
 for(int i=0;i<3;i++)dot(137+(frame/8+i*5)%12,80-(frame/4+i*9)%27,3,RGB15(28,29,30));
 cactus(48,134); cactus(188,136); cactus(76,156);
 for(int i=0;i<34;i++){int x=(i*67)%244+4,y=146+(i*29)%42,w=(frame/30+i)%2;
  u16 c=i%3==0?RGB15(31,31,31):i%3==1?RGB15(31,18,22):RGB15(31,27,4);
  box(x+w,y,1,4,RGB15(5,13,4)); box(x+w-1,y-1,3,1,c); box(x+w,y-2,1,3,c); box(x+w,y-1,1,1,RGB15(31,22,0));}
 for(int i=0;i<3;i++){int x=(frame/3+i*90)%270-8,y=140+i*9+((frame/8+i)%6),f=(frame/5+i)%2?3:1;
  u16 c=i==1?RGB15(31,17,4):RGB15(29,14,28); box(x-f,y-2,f,4,c); box(x+1,y-2,f,4,c); box(x,y-2,1,5,RGB15(3,3,3));}
}
static const char *items[5]={"Play","Select level","Challenges","How to play","Title screen"};
static void menus(void){
 if(screen==0){
  iprintf("\x1b[3;3H\x1b[33;1m+------------------------+\x1b[4;3H|      G A R D E N       |\x1b[5;3H|       G U A R D        |\x1b[6;3H+------------------------+\x1b[39;0m");
  iprintf("\x1b[9;5HStop the invaders!\x1b[12;3H20 levels    6 towers\x1b[14;3H20 bosses    5 challenges");
  iprintf("\x1b[19;6H%s",(frame/30)%2?"Tap or press START":"                  ");
 }else if(screen==1){
  iprintf("\x1b[2;3HMAIN MENU");
  for(int i=0;i<5;i++)iprintf("\x1b[%d;3H%s %-14s",5+i*2,i==cur?">":" ",items[i]);
  iprintf("\x1b[20;3HUp/Down, then A");
 }else if(screen==2){
  iprintf("\x1b[0;3HSELECT LEVEL");
  for(int i=0;i<20;i++)iprintf("\x1b[%d;2H%s%2d %-9s %-3s",2+i,i==cur?">":" ",i+1,i>unlocked?"Locked":th[i].name,stars[i]==3?"***":stars[i]==2?"**":stars[i]?"*":"");
  iprintf("\x1b[23;2HA play   B back");
 }else if(screen==3){
  iprintf("\x1b[1;3HCHALLENGES");
  for(int i=0;i<5;i++)iprintf("\x1b[%d;1H%s %-13s %s\x1b[%d;4H%-24s",4+i*3,i==cur?">":" ",chl[i].name,done[i]?"DONE":"",5+i*3,chl[i].rule);
  iprintf("\x1b[22;3HA play   B back");
 }else iprintf("\x1b[2;2HHOW TO PLAY\n\n Tap grass to build.\n Tap a tower to pick it.\n Stop enemies before the\n house. Every 5th wave has\n a boss worth 5 lives.\n X = speed, Y = auto.\n\n B back");
}
static void start(int l,int c){ch=c;level=l;load();screen=5;consoleClear();}
static void menu_keys(int k){
 int n=screen==1?5:screen==2?unlocked+1:5,old=screen;
 if(screen==0){if(k&(KEY_TOUCH|KEY_START|KEY_A)){screen=1;cur=0;}}
 else{
  if(k&KEY_DOWN)cur=(cur+1)%n;
  if(k&KEY_UP)cur=(cur+n-1)%n;
  if(k&KEY_B){screen=1;cur=0;}
  else if(k&KEY_A){
   if(old==1){if(cur==0){if(wave&&!state){screen=5;consoleClear();}else start(level,-1);}else if(cur==4){screen=0;}else{screen=cur+1;cur=0;}}
   else if(old==2)start(cur,-1);
   else if(old==3)start(chl[cur].lv,cur);
  }
 }
 if(screen!=old&&screen!=5)consoleClear();
}
int main(void){
 videoSetMode(MODE_FB0); vramSetBankA(VRAM_A_LCD);
 consoleDemoInit(); lcdMainOnBottom(); ui_init();
 load();
 while(pmMainLoop()){
  scanKeys(); int k=keysDown(); frame++;
  if(screen!=5){
   menu_keys(k);
   if(screen!=5){title_draw();menus();}
  }else{
   if(k&KEY_SELECT){screen=1;cur=0;consoleClear();continue;}
   if(k&KEY_LEFT)pick=(pick+5)%6;
   if(k&KEY_RIGHT)pick=(pick+1)%6;
   if(k&KEY_X)speed=speed%3+1;
   if(k&KEY_Y)autoon=!autoon;
   int go=k&KEY_START;
   if(autoon&&wave&&!state&&!queue&&!left()&&++autot>180)go=1;
   if(go){
    autot=0;
    if(state){if(state==2&&ch<0)level=(level+1)%20;load();}
    else if(!queue&&!left()){wave++;queue=8+wave*2;timer=0;}
   }
   if((k&KEY_TOUCH)&&!state){
    touchPosition p; touchRead(&p);
    int gx=p.px/16,gy=p.py/16,cactus_n=0; sel=-1;
    for(int i=0;i<count;i++){if(tw[i].gx==gx&&tw[i].gy==gy)sel=i;if(tw[i].kind==0)cactus_n++;}
    int ok=need[pick]<=unlocked&&!(pick==0&&cactus_n>=5);
    if(ch>=0)ok=ok&&(chl[ch].mask>>pick&1)&&count<chl[ch].limit;
    if(sel<0&&gy<12&&!road[gy][gx]&&ok&&count<MAXT&&coins>=tcost[pick]){
     coins-=tcost[pick]; tw[count++]=(Tower){gx,gy,pick,1,0,tcost[pick]};
    }
   }
   if(sel>=0&&!state){
    Tower *t=&tw[sel]; int up=tcost[t->kind]*t->lvl*4/5;
    if((k&KEY_A)&&t->lvl<3&&coins>=up){coins-=up;t->paid+=up;t->lvl++;}
    if(k&KEY_B){coins+=t->paid*7/10;tw[sel]=tw[--count];shot[sel].life=0;sel=-1;}
   }
   for(int i=0;i<speed;i++)step();
   draw(); text();
  }
  ui_draw();
  swiWaitForVBlank(); ui_show();
  DC_FlushRange(back,sizeof back); dmaCopy(back,VRAM_A,sizeof back);
 }
 return 0;
}
