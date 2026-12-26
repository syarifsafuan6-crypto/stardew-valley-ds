#include <nds.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <fat.h>

/* Original farming-life-sim homebrew prototype. No proprietary Stardew assets. */
#define MAP_W 16
#define MAP_H 12
#define TILE 16
#define PLOT_COUNT 8
#define SCREEN_W 256

enum Tile { GRASS, PATH, TREE, HOUSE, WELL, SOIL, SEED, CROP };
typedef struct { int x, y; enum Tile type; unsigned char growth; bool watered; } Plot;

static int playerX=5, playerY=7, facingX=0, facingY=-1;
static unsigned day=1, gold=500, energy=100, minutesToday=360, seeds=5, harvests=0;
static unsigned season=0, movementDelay=0, walkFrame=0;
static int npcX=7, npcY=5;
static bool showDialog=false, shopOpen=false, indoors=false, saveAvailable=false;
static const char *savePath="/stardew_ds.sav";
#define SAVE_MAGIC 0x53564453u
typedef struct { unsigned magic, day, gold, energy, minutesToday, seeds, harvests, season; int playerX, playerY; Plot plots[PLOT_COUNT]; } SaveData;
static const char *seasonNames[]={"SPRING","SUMMER","FALL","WINTER"};
static unsigned dialogPage=0;
static Plot plots[PLOT_COUNT]={{9,5,GRASS,0,false},{10,5,GRASS,0,false},{11,5,GRASS,0,false},{12,5,GRASS,0,false},{9,6,GRASS,0,false},{10,6,GRASS,0,false},{11,6,GRASS,0,false},{12,6,GRASS,0,false}};
static PrintConsole bottomConsole;
static u16 *frame;

#define C(r,g,b) RGB15(r,g,b)
static const u16 grass1=C(10,22,8), grass2=C(12,25,9), grass3=C(8,19,7);
static const u16 soil=C(17,10,5), soilWet=C(9,8,15), pathC=C(23,18,10);
static const u16 leaf=C(5,17,6), leaf2=C(8,23,8), trunk=C(18,10,4);
static const u16 roof=C(22,7,6), wall=C(27,22,14), trim=C(12,8,5), water=C(8,19,29);
static const u16 skin=C(29,20,13), hair=C(8,5,3), shirt=C(7,13,26), pants=C(8,9,16), white=C(31,31,27);

static void pixel(int x,int y,u16 color){ if(x>=0&&x<256&&y>=0&&y<256) frame[y*256+x]=color; }
static void rect(int x,int y,int w,int h,u16 c){ for(int yy=y;yy<y+h;yy++) for(int xx=x;xx<x+w;xx++) pixel(xx,yy,c); }
static void tileRect(int tx,int ty,u16 c){rect(tx*TILE,ty*TILE,TILE,TILE,c);}
static bool inside(int x,int y){return x>=0&&x<MAP_W&&y>=0&&y<MAP_H;}
static int findPlot(int x,int y){for(int i=0;i<PLOT_COUNT;i++)if(plots[i].x==x&&plots[i].y==y)return i;return -1;}
static enum Tile baseTile(int x,int y){if(x>=2&&x<=4&&y>=1&&y<=3)return HOUSE;if(x==13&&y==3)return WELL;if((x==1&&y==5)||(x==14&&y==8)||(x==14&&y==9))return TREE;if(y==9&&x>1&&x<15)return PATH;return GRASS;}
static void drawTree(int tx,int ty){int x=tx*TILE,y=ty*TILE;rect(x+6,y+9,5,8,trunk);rect(x+2,y+2,13,9,leaf);rect(x+4,y,9,12,leaf2);pixel(x+5,y+4,grass2);}
static void drawHouse(void){int x=2*TILE,y=1*TILE;rect(x+1,y+7,46,25,wall);rect(x,y+4,48,6,roof);rect(x+5,y,38,7,roof);rect(x+18,y+19,10,13,trim);rect(x+4,y+13,8,8,water);rect(x+36,y+13,8,8,water);}
static void updateNPC(void){
 /* Simple daily schedule: Pierre moves between the shop, square and farm path. */
 if(minutesToday < 600){npcX=7;npcY=5;}
 else if(minutesToday < 1020){npcX=12;npcY=7;}
 else {npcX=6;npcY=8;}
}
static void drawNPC(void){int x=npcX*TILE,y=npcY*TILE;rect(x+3,y+2,10,4,C(12,7,4));rect(x+4,y+5,8,5,C(27,18,12));rect(x+3,y+10,10,5,C(23,17,8));rect(x+4,y+15,3,1,C(7,7,10));rect(x+10,y+15,3,1,C(7,7,10));pixel(x+6,y+7,white);pixel(x+10,y+7,white);}
static void drawPlayer(void){int x=playerX*TILE,y=playerY*TILE;/* tiny original 12x15 farmer sprite */
 rect(x+3,y+1,10,4,hair);rect(x+4,y+4,8,5,skin);rect(x+3,y+3,2,3,hair);rect(x+11,y+3,2,3,hair);
 rect(x+3,y+9,10,5,shirt);rect(x+1,y+9,3,5,shirt);rect(x+12,y+9,3,5,shirt);
 if(walkFrame&1){rect(x+3,y+14,4,2,pants);rect(x+10,y+14,3,2,pants);}
 else {rect(x+4,y+14,3,2,pants);rect(x+10,y+14,3,2,pants);}
 pixel(x+6,y+6,white);pixel(x+10,y+6,white);
}
static void drawCrop(int x,int y,unsigned growth,bool watered){int px=x*TILE,py=y*TILE;u16 stem=C(5,18,5),leafc=C(9,25,7);if(watered)rect(px+1,py+13,14,2,water);rect(px+7,py+7,2,7,stem);if(growth>=1){rect(px+3,py+7,5,3,leafc);rect(px+8,py+5,5,3,leafc);}if(growth>=2){rect(px+4,py+3,8,6,leafc);pixel(px+8,py+1,C(29,24,5));}if(growth>=3){rect(px+4,py+2,8,9,C(8,22,6));rect(px+6,py+4,5,5,C(28,8,5));pixel(px+7,py+5,C(31,20,8));}}
static void drawWorld(void){
 if(indoors){
  rect(0,0,256,192,C(18,12,8));
  rect(16,16,224,160,C(25,19,12));
  for(int y=24;y<184;y+=16)for(int x=24;x<248;x+=16)rect(x,y,14,14,C(22,16,10));
  rect(72,38,112,54,C(14,9,6)); rect(76,42,104,46,C(28,20,12));
  rect(88,54,24,22,C(9,17,22)); rect(144,54,24,22,C(9,17,22));
  rect(104,112,48,48,C(17,11,7)); rect(110,118,36,36,C(24,15,8));
  rect(112,168,32,24,C(8,6,5));
  drawPlayer();
  return;
 }
 u16 seasonalGrass=grass1, seasonalAlt=grass2;
 if(season==1){seasonalGrass=C(12,24,8);seasonalAlt=C(18,27,7);}else if(season==2){seasonalGrass=C(18,18,7);seasonalAlt=C(25,18,6);}else if(season==3){seasonalGrass=C(20,22,25);seasonalAlt=C(25,27,31);}
 for(int y=0;y<MAP_H;y++)for(int x=0;x<MAP_W;x++){u16 c=seasonalGrass;if(((x*7+y*11)%9)==0)c=seasonalAlt;else if(((x*3+y*5)%13)==0)c=grass3;tileRect(x,y,c);}
 for(int x=2;x<18;x++)tileRect(x,9,pathC);
 drawHouse();
 for(int y=0;y<MAP_H;y++)for(int x=0;x<MAP_W;x++){enum Tile t=baseTile(x,y);if(t==TREE)drawTree(x,y);if(t==WELL){int px=x*TILE,py=y*TILE;rect(px+2,py+3,12,11,trim);rect(px+4,py+5,8,7,water);rect(px+1,py+2,14,2,wall);}}
 for(int i=0;i<PLOT_COUNT;i++){Plot *p=&plots[i];int x=p->x*TILE,y=p->y*TILE;if(p->type==GRASS)continue;rect(x+1,y+2,14,12,p->watered?soilWet:soil);if(p->type==SEED||p->type==CROP)drawCrop(p->x,p->y,p->growth,p->watered);}
 drawNPC();
 drawPlayer();
 /* Facing marker */
 pixel((playerX+facingX)*TILE+8,(playerY+facingY)*TILE+8,C(31,27,8));
}
static void drawUI(void){
 consoleSelect(&bottomConsole);consoleClear();
 iprintf("   STARDEW VALLEY DS  0.6\n");
 iprintf(" Day %u  %s  %02u:%02u\n",day,seasonNames[season],minutesToday/60,minutesToday%60);
 iprintf(" Gold: %u    Energy: %u\n",gold,energy);
 iprintf(" Seeds: %u   Harvest: %u\n\n",seeds,harvests);
 iprintf(" D-PAD Move   A Hoe/Buy\n X Plant      B Water/Close\n Y Harvest    L Talk\n R Seed shop  START Sleep\n");
 if(indoors){iprintf("\nFARMHOUSE INTERIOR\nSELECT: Leave house\nA: Save game\n");}
 else if(shopOpen){iprintf("\nPIERRE'S SEED SHOP\nA: Buy 5 seeds (50g)\nB: Close shop\n");}
 else if(showDialog){iprintf("\nVILLAGER: Hello, farmer!\nThe valley is lovely today.\nA/B: Close dialogue\n");}
 else {iprintf("\nSELECT: Enter farmhouse\nSTART: Sleep / save\n%s\n",saveAvailable?"Save card detected":"No save card detected");}
}
static void draw(void){drawWorld();drawUI();}
static void spendTime(unsigned n){minutesToday+=n;if(minutesToday>=1440)minutesToday=1439;}
static bool blocked(int x,int y){
 if(indoors)return (x<1||x>14||y<1||y>10);
 if(!inside(x,y))return true;
 enum Tile t=baseTile(x,y);
 if(t==TREE||t==HOUSE||t==WELL)return true;
 if(x==npcX&&y==npcY)return true;
 return false;
}
static void actionHoe(void){int p=findPlot(playerX+facingX,playerY+facingY);if(p>=0&&plots[p].type==GRASS&&energy>=2){plots[p].type=SOIL;energy-=2;spendTime(10);}}
static void actionPlant(void){int p=findPlot(playerX+facingX,playerY+facingY);if(p>=0&&plots[p].type==SOIL&&seeds&&energy){plots[p].type=SEED;plots[p].growth=0;plots[p].watered=false;seeds--;energy--;spendTime(10);}}
static void actionWater(void){int p=findPlot(playerX+facingX,playerY+facingY);if(p>=0&&(plots[p].type==SEED||plots[p].type==CROP)&&!plots[p].watered&&energy){plots[p].watered=true;energy--;spendTime(10);}}
static void actionHarvest(void){int p=findPlot(playerX+facingX,playerY+facingY);if(p>=0&&plots[p].type==CROP&&plots[p].growth>=3){plots[p].type=SOIL;plots[p].growth=0;plots[p].watered=false;gold+=60;harvests++;energy=energy>95?100:energy+5;spendTime(10);}}
static void sleepNextDay(void){day++;if(day>28){day=1;season=(season+1)%4;}minutesToday=360;energy=100;for(int i=0;i<PLOT_COUNT;i++){if(plots[i].type==SEED||plots[i].type==CROP){if(plots[i].watered&&plots[i].growth<3)plots[i].growth++;plots[i].type=plots[i].growth>=3?CROP:SEED;}plots[i].watered=false;}if(day%3==0)seeds++;}
static void interactNPC(void){
 int dx=playerX-npcX,dy=playerY-npcY;
 if(dx>=-1&&dx<=1&&dy>=-1&&dy<=1&&(dx||dy)){showDialog=true;shopOpen=false;}
}
static void buySeeds(void){if(gold>=50){gold-=50;seeds+=5;}}
static void saveGame(void){
 if(!saveAvailable)return;
 SaveData d; memset(&d,0,sizeof(d)); d.magic=SAVE_MAGIC; d.day=day; d.gold=gold; d.energy=energy; d.minutesToday=minutesToday; d.seeds=seeds; d.harvests=harvests; d.season=season; d.playerX=playerX; d.playerY=playerY;
 memcpy(d.plots,plots,sizeof(plots));
 FILE *f=fopen(savePath,"wb"); if(f){fwrite(&d,sizeof(d),1,f);fclose(f);}
}
static void loadGame(void){
 if(!saveAvailable)return;
 SaveData d; FILE *f=fopen(savePath,"rb"); if(!f)return;
 bool ok=fread(&d,sizeof(d),1,f)==1; fclose(f);
 if(!ok||d.magic!=SAVE_MAGIC||d.day<1||d.day>28||d.season>3)return;
 day=d.day;gold=d.gold;energy=d.energy;minutesToday=d.minutesToday;seeds=d.seeds;harvests=d.harvests;season=d.season;playerX=d.playerX;playerY=d.playerY;
 if(!inside(playerX,playerY)){playerX=5;playerY=7;}
 memcpy(plots,d.plots,sizeof(plots));
}
static void toggleHouse(void){
 if(!indoors){if((playerX==3&&playerY==4)||(playerX==3&&playerY==3)){indoors=true;playerX=8;playerY=9;}}
 else {indoors=false;playerX=3;playerY=4;}
}
int main(void){
 videoSetMode(MODE_5_2D|DISPLAY_BG3_ACTIVE);vramSetBankA(VRAM_A_MAIN_BG);
 int bg=bgInit(3,BgType_Bmp16,BgSize_B16_256x256,0,0);frame=bgGetGfxPtr(bg);
 videoSetModeSub(MODE_0_2D|DISPLAY_BG0_ACTIVE);vramSetBankC(VRAM_C_SUB_BG);
 consoleInit(&bottomConsole,0,BgType_Text4bpp,BgSize_T_256x256,31,0, false,true);
 saveAvailable=fatInitDefault(); if(saveAvailable)loadGame();
 draw();
 while(1){scanKeys();int down=keysDown(),held=keysHeld();bool changed=false;
  bool moveNow=(movementDelay==0);if(moveNow)movementDelay=7;else movementDelay--;
  if(moveNow&&(held&KEY_LEFT)){facingX=-1;facingY=0;if(!blocked(playerX-1,playerY)){playerX--;walkFrame++;spendTime(2);}changed=true;}
  else if(moveNow&&(held&KEY_RIGHT)){facingX=1;facingY=0;if(!blocked(playerX+1,playerY)){playerX++;walkFrame++;spendTime(2);}changed=true;}
  else if(moveNow&&(held&KEY_UP)){facingX=0;facingY=-1;if(!blocked(playerX,playerY-1)){playerY--;walkFrame++;spendTime(2);}changed=true;}
  else if(moveNow&&(held&KEY_DOWN)){facingX=0;facingY=1;if(!blocked(playerX,playerY+1)){playerY++;walkFrame++;spendTime(2);}changed=true;}
  if(down&KEY_A){if(indoors)saveGame();else if(shopOpen)buySeeds();else if(showDialog){showDialog=false;}else actionHoe();changed=true;}if(down&KEY_X){actionPlant();changed=true;}if(down&KEY_Y){actionHarvest();changed=true;}if(down&KEY_L){interactNPC();changed=true;}if(down&KEY_R){shopOpen=!shopOpen;showDialog=false;changed=true;}if(down&KEY_B){if(shopOpen){shopOpen=false;changed=true;}else if(showDialog){showDialog=false;changed=true;}else {actionWater();changed=true;}}if(down&KEY_SELECT){toggleHouse();changed=true;}if(down&KEY_START){if(!indoors)sleepNextDay();saveGame();changed=true;}
  if(!indoors)updateNPC();if(changed)draw();swiWaitForVBlank();
 }
 return 0;
}
