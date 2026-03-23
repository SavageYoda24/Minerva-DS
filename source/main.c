// ================================================================
//  MINERVA — The Myrient Archive
//  Nintendo DS Homebrew | devkitARM + libnds
//  This is the version confirmed working on real 3DS XL hardware.
//  Video: MODE_5_2D, BG2 16bpp bitmap, double-buffered via dmaCopy
// ================================================================
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <fat.h>

#define SW   256
#define SH   192
#define SCRW (SW*SH)
#define TW   16
#define TH   16
#define MAP_W 32
#define MAP_H 24
#define VIEW_W 16
#define VIEW_H 12

static u16 topBuf[SCRW];
static u16 botBuf[SCRW];
static u16 *topHW;
static u16 *botHW;

static void flip(void){
    swiWaitForVBlank();
    dmaCopy(topBuf,topHW,SCRW*2);
    dmaCopy(botBuf,botHW,SCRW*2);
}

#define BGR(r,g,b) ((u16)(BIT(15)|((b)<<10)|((g)<<5)|(r)))
#define CK_BLACK  BGR( 0, 0, 0)
#define CK_WHITE  BGR(31,31,31)
#define CK_BLUE   BGR( 5,14,26)
#define CK_LBLUE  BGR(14,22,31)
#define CK_DIM    BGR(10,12,15)
#define CK_RED    BGR(26, 4, 2)
#define CK_GOLD   BGR(28,22, 4)
#define CK_GREEN  BGR( 4,22, 6)
#define CK_PINK   BGR(28,14,16)
#define CK_PURP   BGR(16, 6,22)
#define CK_ORNG   BGR(28,16, 2)
#define C_GR1   BGR( 4,18, 4)
#define C_GR2   BGR( 6,22, 6)
#define C_GR4   BGR( 8,26, 8)
#define C_TR1   BGR( 3,14, 3)
#define C_TR2   BGR( 5,19, 5)
#define C_TRK   BGR(12, 7, 2)
#define C_PT1   BGR(18,17,12)
#define C_PT2   BGR(22,20,15)
#define C_PT3   BGR(12,12, 8)
#define C_FL1   BGR( 8, 9,14)
#define C_FL2   BGR(11,12,17)
#define C_FL3   BGR( 5, 6, 9)
#define C_WD1   BGR(14, 9, 3)
#define C_WD2   BGR(18,12, 4)
#define C_WD3   BGR(10, 7, 2)
#define C_WA1   BGR( 8, 9,16)
#define C_WA2   BGR(12,13,22)
#define C_WA3   BGR( 4, 5,10)
#define C_WT1   BGR( 4,10,22)
#define C_WT2   BGR( 6,14,28)
#define C_RF1   BGR( 7, 6,10)
#define C_RF2   BGR(10, 9,14)
#define C_RF3   BGR( 4, 4, 7)
#define C_RW1   BGR(10, 9,15)
#define C_RW2   BGR(15,14,22)
#define C_RW3   BGR( 5, 5,10)
#define C_TM1   BGR(16,14,10)
#define C_TM2   BGR(20,18,13)
#define C_TW1   BGR(22,20,16)
#define C_TW2   BGR(26,24,20)
#define C_CV1   BGR( 8, 7,10)
#define C_CV2   BGR(11,10,14)
#define C_RK1   BGR(14,13,16)
#define C_RK2   BGR(18,17,20)
#define C_LV1   BGR(26,12, 2)
#define C_LV2   BGR(28,18, 4)
#define C_SD1   BGR(26,24,16)
#define C_SD2   BGR(22,20,13)
#define C_DK1   BGR(14,10, 5)
#define C_DK2   BGR(10, 7, 3)
#define C_SH1   BGR(12, 8, 3)
#define C_BK1   BGR(22, 4, 4)
#define C_BK2   BGR( 4,10,20)
#define C_BK3   BGR( 4,16, 6)
#define C_BK4   BGR(24,18, 4)
#define C_CA1   BGR(10, 3,14)
#define C_CA2   BGR(14, 5,20)
#define C_CA3   BGR(20,10,26)
#define C_FG1   BGR( 6,14,28)
#define C_FG2   BGR(10,20,31)
#define C_EX1   BGR( 6,18,30)
#define C_SG1   BGR(20,15, 5)
#define C_CT1   BGR(20,20,22)
#define C_CT2   BGR(24,24,26)
#define C_DR1   BGR(18,14, 4)
#define C_DR2   BGR( 3, 2, 1)
#define C_SKIN1 BGR(28,22,16)
#define C_SKIN2 BGR(22,16,10)
#define C_SKIN3 BGR(16,11, 6)
#define C_HR1   BGR( 4, 3, 1)
#define C_HR2   BGR(20,15, 4)
#define C_HR3   BGR(16, 8, 2)
#define C_HR4   BGR(22, 4, 4)
#define C_HR5   BGR(18,18,18)
#define C_HR6   BGR( 6, 4,16)
#define C_SHIRT BGR( 4,12,24)
#define C_PANTS BGR( 4, 8,12)
#define C_UIBG  BGR( 1, 1, 3)
#define C_UIBDR BGR( 4, 8,14)
#define C_UIHL  BGR( 1, 4,10)

static inline void Tdot(int x,int y,u16 c){if((u32)x<SW&&(u32)y<SH)topBuf[y*SW+x]=c;}
static inline void Bdot(int x,int y,u16 c){if((u32)x<SW&&(u32)y<SH)botBuf[y*SW+x]=c;}
static void Tfl(int x,int y,int w,int h,u16 c){
    int x2=x+w,y2=y+h;
    if(x<0)x=0; if(y<0)y=0; if(x2>SW)x2=SW; if(y2>SH)y2=SH;
    for(int dy=y;dy<y2;dy++) for(int dx=x;dx<x2;dx++) topBuf[dy*SW+dx]=c;
}
static void Bfl(int x,int y,int w,int h,u16 c){
    int x2=x+w,y2=y+h;
    if(x<0)x=0; if(y<0)y=0; if(x2>SW)x2=SW; if(y2>SH)y2=SH;
    for(int dy=y;dy<y2;dy++) for(int dx=x;dx<x2;dx++) botBuf[dy*SW+dx]=c;
}
static void Thl(int x,int y,int w,u16 c){int e=x+w;if(e>SW)e=SW;if(x<0)x=0;if((u32)y<SH)for(int i=x;i<e;i++)topBuf[y*SW+i]=c;}
static void Tvl(int x,int y,int h,u16 c){int e=y+h;if(e>SH)e=SH;if(y<0)y=0;if((u32)x<SW)for(int i=y;i<e;i++)topBuf[i*SW+x]=c;}
static void Trc(int x,int y,int w,int h,u16 c){Thl(x,y,w,c);Thl(x,y+h-1,w,c);Tvl(x,y,h,c);Tvl(x+w-1,y,h,c);}
static void Bhl(int x,int y,int w,u16 c){int e=x+w;if(e>SW)e=SW;if(x<0)x=0;if((u32)y<SH)for(int i=x;i<e;i++)botBuf[y*SW+i]=c;}
static void Bvl(int x,int y,int h,u16 c){int e=y+h;if(e>SH)e=SH;if(y<0)y=0;if((u32)x<SW)for(int i=y;i<e;i++)botBuf[i*SW+x]=c;}
static void Brc(int x,int y,int w,int h,u16 c){Bhl(x,y,w,c);Bhl(x,y+h-1,w,c);Bvl(x,y,h,c);Bvl(x+w-1,y,h,c);}

#define T_GRASS  0
#define T_PATH   1
#define T_WALL   2
#define T_FLOOR  3
#define T_WOOD   4
#define T_WATER  5
#define T_TREE   6
#define T_RFLOOR 7
#define T_RWALL  8
#define T_TEMPLE 9
#define T_TWALL  10
#define T_CAVE   11
#define T_ROCK   12
#define T_LAVA   13
#define T_SAND   14
#define T_DOCK   15
#define T_EXIT   16
#define T_FRAG   17
#define T_DOOR   18
#define T_SHELF  19
#define T_CARPET 20
#define T_SIGN   21
#define T_TRASH  22
#define T_CRATE  23
#define T_BARREL 24
#define T_STALL  25
#define T_PILLAR 26
#define T_CHEST  27
#define T_COUNTER 28
#define T_BLACK  29
#define NUM_T    30

static const u8 SOLID[NUM_T]={
    0,0,1,0,0,0,1,0,1,0,1,0,1,0,0,
    0,0,0,0,1,0,0,1,1,1,1,1,1,1,1
    // T_DOOR=0(walkable), T_SIGN=0(walkable/readable)
};

static void drawTile(int px,int py,u8 t,int tick){
    int alt=((px/TW)+(py/TH))&1;
    switch(t){
    case T_GRASS:{
        Tfl(px,py,TW,TH,alt?C_GR1:C_GR2);
        u8 s=(u8)((px/TW)*13+(py/TH)*7);
        for(int i=0;i<4;i++) Tdot(px+((s+i*31)%13)+1,py+((s+i*47)%13)+1,C_GR4);
        if(s%7==0) Tfl(px+(s%8)+2,py+(s%6)+3,2,2,CK_GOLD);
        if(s%11==0) Tfl(px+(s%9)+1,py+(s%7)+2,2,2,CK_PINK);
        break;}
    case T_PATH:{
        Tfl(px,py,TW,TH,alt?C_PT1:C_PT2);
        Thl(px,py+TH/2,TW,C_PT3);
        Tvl(px+TW/2,py,TH/2,C_PT3);
        Tdot(px+3,py+3,C_PT2);
        Tdot(px+TW-4,py+TH-4,C_PT2);
        break;}
    case T_WALL:{
        Tfl(px,py,TW,TH,C_WA3);
        Tfl(px,py,TW,5,C_WA2);
        Thl(px,py,TW,CK_WHITE);
        for(int row=0;row<3;row++){
            int ry=py+5+row*3+1,off=(row&1)?TW/2:0;
            for(int b=0;b<3;b++){
                int bx=px+off+b*6,bw=5;
                if(bx<px){bw-=px-bx;bx=px;}
                if(bx+bw>px+TW)bw=px+TW-bx;
                if(bw>0){Tfl(bx,ry,bw,2,C_WA1);Thl(bx,ry,bw,C_WA2);}
            }
        }
        break;}
    case T_FLOOR:{
        // Clean museum tiles — light checkered pattern
        u16 base=alt?BGR(12,13,18):BGR(14,15,20);
        Tfl(px,py,TW,TH,base);
        // subtle grid lines only
        Thl(px,py,TW,BGR(8,9,14));
        Tvl(px,py,TH,BGR(8,9,14));
        // corner highlight
        Tdot(px+1,py+1,BGR(18,19,24));
        break;}
    case T_WOOD:{
        Tfl(px,py,TW,TH,alt?C_WD1:C_WD2);
        Thl(px,py+4,TW,C_WD3);Thl(px,py+9,TW,C_WD3);
        if((px/TW)%3==0)Tvl(px,py,TH,C_WD3);
        break;}
    case T_WATER:{
        int ph=(tick/4)&7;
        Tfl(px,py,TW,TH,C_WT1);
        for(int wy=0;wy<TH;wy+=2)
            for(int wx=0;wx<TW;wx++)
                if(((wx+wy*2+ph)&7)<3)Tdot(px+wx,py+wy,C_WT2);
        break;}
    case T_TREE:{
        Tfl(px,py,TW,TH,C_GR1);
        Tfl(px+5,py+9,6,7,C_TRK);
        Tfl(px+1,py+7,TW-2,4,C_TR1);
        Tfl(px+2,py+4,TW-4,5,C_TR2);
        Tfl(px+3,py+1,TW-6,5,BGR(4,16,4));
        Tdot(px+TW/2,py+1,C_GR4);
        break;}
    case T_RFLOOR:{
        // Ancient mosaic floor - warm sandy tones, deliberate pattern
        u16 t1=BGR(18,14,8),t2=BGR(22,17,10),t3=BGR(14,11,6),t4=BGR(26,20,12);
        Tfl(px,py,TW,TH,t2);
        // mosaic tile grid - clear grout lines
        Thl(px,py,TW,t3);Thl(px,py+8,TW,t3);
        Tvl(px,py,TH,t3);Tvl(px+8,py,TH,t3);
        // tile faces
        Tfl(px+1,py+1,7,7,t1);
        Tfl(px+9,py+1,7,7,alt?t2:t4);
        Tfl(px+1,py+9,7,7,alt?t4:t1);
        Tfl(px+9,py+9,7,7,t1);
        // corner accents
        if(((px/TW)+(py/TH))%3==0){
            Tdot(px+4,py+4,t4);Tdot(px+12,py+12,t4);
        }
        break;}
    case T_RWALL:{
        // Carved stone wall - warm tan/sandstone with deliberate masonry
        u16 w1=BGR(20,16,10),w2=BGR(24,20,13),w3=BGR(14,11,7),w4=BGR(28,24,16);
        Tfl(px,py,TW,TH,w1);
        // top face (perspective)
        Tfl(px,py,TW,4,w2);Thl(px,py,TW,w4);
        // large cut stone blocks
        Tfl(px+1,py+4,7,5,w2);Tfl(px+9,py+4,6,5,w1);
        Thl(px+1,py+4,TW-2,w3);Thl(px+1,py+9,TW-2,w3);
        Tvl(px+8,py+4,5,w3);
        Tfl(px+1,py+10,5,5,w1);Tfl(px+7,py+10,TW-8,5,w2);
        Thl(px+1,py+10,TW-2,w3);Tvl(px+6,py+10,5,w3);
        // carved detail on every 3rd block
        if(((px/TW)*3+(py/TH))%5==0){
            Tfl(px+3,py+5,3,3,w3);Tdot(px+4,py+6,CK_GOLD);
        }
        break;}
    case T_TEMPLE:{
        Tfl(px,py,TW,TH,alt?C_TM1:C_TM2);
        Trc(px,py,TW,TH,BGR(12,10,7));
        if(((px/TW)+(py/TH))%5==0){Tdot(px+4,py+4,CK_GOLD);Tdot(px+TW-5,py+TH-5,CK_GOLD);}
        break;}
    case T_TWALL:{
        Tfl(px,py,TW,TH,BGR(16,14,11));
        Tfl(px,py,TW,4,C_TW2);Thl(px,py,TW,CK_WHITE);
        Tfl(px+1,py+4,TW-2,5,C_TW1);Thl(px+1,py+4,TW-2,C_TW2);
        Tfl(px+1,py+10,TW-2,5,C_TW1);Thl(px+1,py+10,TW-2,C_TW2);
        if(((px/TW)*3+(py/TH))%5==0)Tdot(px+TW/2,py+6,CK_GOLD);
        break;}
    case T_CAVE:{
        // Rough stone cave floor - irregular, no grid lines
        u16 base=BGR(6,5,8),dark=BGR(4,3,6),mid=BGR(9,8,11),lite=BGR(12,11,14);
        Tfl(px,py,TW,TH,base);
        // irregular stone chunks - not aligned to grid
        u8 seed=(u8)((px/TW)*17+(py/TH)*11);
        Tfl(px+1,py+1,5,4,mid);
        Tfl(px+7,py+2,6,3,dark);
        Tfl(px+2,py+6,4,5,mid);
        Tfl(px+8,py+7,5,4,dark);
        Tfl(px+1,py+11,6,3,mid);
        Tfl(px+9,py+12,5,3,dark);
        // random crack dots
        Tdot(px+(seed%12)+1,py+(seed%10)+1,dark);
        Tdot(px+((seed+5)%12)+1,py+((seed+3)%10)+1,lite);
        Tdot(px+(seed%8)+4,py+(seed%8)+4,dark);
        break;}
    case T_ROCK:{
        // Dark jagged cave wall
        u16 b1=BGR(4,3,6),b2=BGR(7,6,9),b3=BGR(10,9,12),b4=BGR(14,13,16);
        Tfl(px,py,TW,TH,b1);
        // rough uneven surface - no neat brick rows
        Tfl(px,py,TW,3,b2);
        Tfl(px+2,py+3,TW-4,2,b3);
        Tfl(px,py+5,4,4,b2);Tfl(px+5,py+5,6,4,b3);Tfl(px+12,py+5,4,4,b2);
        Tfl(px+1,py+9,5,4,b3);Tfl(px+7,py+9,4,4,b2);Tfl(px+12,py+9,3,4,b3);
        Tfl(px,py+13,TW,3,b2);
        // stalactite hints at top
        Tvl(px+3,py,4,b3);Tvl(px+8,py,3,b3);Tvl(px+13,py,5,b3);
        Tdot(px+3,py+4,b4);Tdot(px+8,py+3,b4);Tdot(px+13,py+5,b4);
        break;}
    case T_LAVA:{
        int ph=(tick/3)&7;
        Tfl(px,py,TW,TH,C_LV1);
        for(int wy=0;wy<TH;wy++)
            for(int wx=0;wx<TW;wx++)
                if(((wx+wy+ph)&3)==0)Tdot(px+wx,py+wy,C_LV2);
        break;}
    case T_SAND:{
        Tfl(px,py,TW,TH,alt?C_SD1:C_SD2);
        u8 s=(u8)((px/TW)*7+(py/TH)*11);
        for(int i=0;i<3;i++)Tdot(px+((s+i*23)%13)+1,py+((s+i*17)%13)+1,C_SD1);
        break;}
    case T_DOCK:{
        Tfl(px,py,TW,TH,alt?C_DK1:BGR(12,8,4));
        Thl(px,py+3,TW,C_DK2);Thl(px,py+7,TW,C_DK2);Thl(px,py+11,TW,C_DK2);
        if((px/TW)%4==0)Tvl(px,py,TH,C_DK2);
        break;}
    case T_EXIT:{
        // Glowing warp portal - concentric rings pulsing
        int p=(tick/5)&7;
        u16 bg=BGR(0,2,6), c1=BGR(4,16,28), c2=BGR(6,22,30), c3=BGR(10,28,30);
        u16 pulse=(p<4)?c2:c3;
        Tfl(px,py,TW,TH,bg);
        // outer ring
        Trc(px+1,py+1,TW-2,TH-2,c1);
        // middle ring pulsing
        Trc(px+3,py+3,TW-6,TH-6,pulse);
        // inner glow
        Tfl(px+5,py+5,TW-10,TH-10,p<4?c1:c2);
        // center bright
        Tfl(px+6,py+6,TW-12,TH-12,p<2?c3:c2);
        // sparkle
        if(p==0){Tdot(px+TW/2,py+2,BGR(20,28,31));Tdot(px+2,py+TH/2,BGR(20,28,31));}
        if(p==4){Tdot(px+TW/2,py+TH-3,BGR(20,28,31));Tdot(px+TW-3,py+TH/2,BGR(20,28,31));}
        break;}
    case T_FRAG:{
        Tfl(px,py,TW,TH,alt?C_RF1:C_RF2);
        int p=(tick/4)&7;u16 gc=(p<4)?C_FG1:C_FG2;
        int cx=px+TW/2,cy=py+TH/2;
        Thl(cx-3,cy-4,7,gc);Thl(cx-4,cy-3,9,gc);Thl(cx-4,cy-1,9,gc);
        Thl(cx-4,cy,9,gc);Thl(cx-3,cy+1,7,gc);Thl(cx-2,cy+2,5,gc);
        Thl(cx-1,cy+3,3,gc);Tdot(cx,cy+4,gc);
        if(p==0){Tdot(cx,cy-6,CK_WHITE);Tdot(cx-6,cy,CK_WHITE);Tdot(cx+6,cy,CK_WHITE);}
        break;}
    case T_DOOR:{
        Tfl(px,py,TW,TH,C_DR1);
        Tfl(px+2,py+1,TW-4,TH-2,C_DR2);
        Trc(px+3,py+2,TW-6,TH-4,BGR(6,5,1));
        Tdot(px+TW-4,py+TH/2,CK_GOLD);
        break;}
    case T_SHELF:{
        Tfl(px,py,TW,TH,C_SH1);
        Thl(px,py+5,TW,BGR(20,14,5));Thl(px,py+11,TW,BGR(20,14,5));
        static const u16 bk[]={C_BK1,C_BK2,C_BK3,C_BK4,C_BK1,C_BK3,C_BK2,C_BK4};
        for(int i=0;i<8;i++){
            Tfl(px+i*2,py+1,1,4,bk[i]);
            Tfl(px+i*2,py+6,1,4,bk[(i+4)%8]);
            Tfl(px+i*2,py+12,1,3,bk[(i+2)%8]);
        }
        break;}
    case T_CARPET:{
        Tfl(px,py,TW,TH,alt?C_CA1:C_CA2);
        Trc(px+1,py+1,TW-2,TH-2,C_CA3);
        Tdot(px+TW/2,py+3,C_CA3);Tdot(px+TW/2,py+TH-4,C_CA3);
        Tdot(px+3,py+TH/2,C_CA3);Tdot(px+TW-4,py+TH/2,C_CA3);
        break;}
    case T_SIGN:{
        Tfl(px,py,TW,TH,C_PT1);
        Tvl(px+TW/2-1,py+8,TH-8,BGR(10,7,2));Tvl(px+TW/2,py+8,TH-8,BGR(10,7,2));
        Tfl(px+1,py+1,TW-2,8,C_SG1);Trc(px+1,py+1,TW-2,8,BGR(13,9,3));
        Thl(px+3,py+3,TW-6,BGR(13,9,3));Thl(px+3,py+6,TW-6,BGR(13,9,3));
        break;}
    case T_TRASH:{
        Tfl(px,py,TW,TH,C_PT1);
        Tfl(px+3,py+3,10,2,BGR(4,10,4));Thl(px+3,py+3,10,BGR(10,22,10));
        Tfl(px+3,py+5,10,9,BGR(6,14,6));Tfl(px+4,py+6,8,7,BGR(8,18,8));
        Tfl(px+3,py+13,10,2,BGR(3,8,3));
        break;}
    case T_CRATE:{
        Tfl(px,py,TW,TH,C_PT1);
        Tfl(px+2,py+3,12,11,BGR(16,10,3));Tfl(px+3,py+4,10,9,BGR(20,13,4));
        Thl(px+2,py+8,12,BGR(12,8,2));Tvl(px+8,py+3,11,BGR(12,8,2));
        Tfl(px+2,py+2,12,2,BGR(18,12,4));Thl(px+2,py+2,12,BGR(24,18,6));
        break;}
    case T_BARREL:{
        // Rounded barrel shape
        u16 bd=BGR(14,8,2),bm=BGR(20,14,4),bl=BGR(24,18,6),bnd=BGR(10,10,12);
        Tfl(px,py,TW,TH,C_PT1);
        // body - rounded sides
        Tfl(px+4,py+2,8,12,bm);
        Tfl(px+3,py+3,10,10,bm);
        Tfl(px+5,py+2,6,12,bl); // highlight strip
        // metal bands
        Tfl(px+3,py+4,10,2,bnd);
        Tfl(px+3,py+9,10,2,bnd);
        // top cap
        Tfl(px+4,py+1,8,2,bl);
        Tfl(px+5,py+1,6,1,BGR(28,22,8));
        // bottom
        Tfl(px+4,py+13,8,2,bd);
        // side curve shadows
        Tdot(px+3,py+2,bd);Tdot(px+12,py+2,bd);
        Tdot(px+3,py+13,bd);Tdot(px+12,py+13,bd);
        break;}
    case T_STALL:{
        // Fruit/market stand with striped awning and produce
        Tfl(px,py,TW,TH,BGR(10,7,3));
        // wooden counter base
        Tfl(px+1,py+9,TW-2,6,BGR(16,10,3));
        Tfl(px+2,py+10,TW-4,4,BGR(20,13,4));
        Thl(px+1,py+9,TW-2,BGR(24,16,5));
        // striped awning - red and yellow stripes
        for(int i=0;i<4;i++){
            Tfl(px+i*4,py+1,2,7,(i%2==0)?BGR(26,6,4):BGR(28,22,4));
            Tfl(px+i*4+2,py+1,2,7,(i%2==0)?BGR(28,22,4):BGR(26,6,4));
        }
        Thl(px,py+1,TW,BGR(20,18,4));
        Thl(px,py+7,TW,BGR(4,2,0));
        // awning fringe
        for(int i=1;i<TW-1;i+=3) Tdot(px+i,py+8,BGR(28,22,4));
        // produce on counter - colorful dots
        Tdot(px+3,py+9,BGR(28,8,4));   // red apple
        Tdot(px+6,py+9,BGR(28,20,4));  // orange
        Tdot(px+9,py+9,BGR(4,26,4));   // green
        Tdot(px+12,py+9,BGR(28,24,6)); // yellow
        Tfl(px+3,py+8,2,2,BGR(26,6,4));
        Tfl(px+7,py+8,2,2,BGR(26,16,2));
        Tfl(px+11,py+8,2,2,BGR(4,22,4));
        break;}
    case T_PILLAR:{
        Tfl(px,py,TW,TH,C_TM1);
        Tfl(px+3,py,TW-6,TH,BGR(24,22,18));
        Tvl(px+4,py,TH,BGR(28,26,22));
        Thl(px+3,py,TW-6,BGR(28,26,22));
        break;}
    case T_CHEST:{
        // Glass display case - shows fragment inside when found
        Tfl(px,py,TW,TH,C_FL1);
        // glass walls
        Tfl(px+1,py+2,TW-2,TH-4,BGR(8,12,18));
        Trc(px+1,py+2,TW-2,TH-4,BGR(16,22,28));
        // glass shine
        Tvl(px+3,py+3,TH-6,BGR(18,24,30));
        // pedestal
        Tfl(px+2,py+TH-4,TW-4,3,BGR(18,17,14));
        Thl(px+2,py+TH-4,TW-4,BGR(26,24,20));
        // gold fragment glow inside
        int cx2=px+TW/2,cy2=py+TH/2-1;
        Tfl(cx2-2,cy2-2,5,5,CK_GOLD);
        Tdot(cx2,cy2-3,CK_WHITE);Tdot(cx2-3,cy2,CK_WHITE);Tdot(cx2+3,cy2,CK_WHITE);
        break;}
    case T_COUNTER:{
        // Computer terminal with glowing screen
        u16 bg=BGR(8,10,14),desk=BGR(14,16,20),scrn=BGR(4,18,28);
        int p2=(tick/8)&7;
        u16 glow=(p2<4)?BGR(4,20,30):BGR(6,24,28);
        Tfl(px,py,TW,TH,bg);
        // desk body
        Tfl(px+1,py+8,TW-2,TH-9,desk);
        Thl(px+1,py+8,TW-2,BGR(20,22,26));
        // monitor
        Tfl(px+2,py+1,TW-4,7,BGR(4,6,10));
        Trc(px+2,py+1,TW-4,7,BGR(10,14,20));
        // screen glow
        Tfl(px+3,py+2,TW-6,5,scrn);
        Thl(px+3,py+2,TW-6,glow);
        // screen content - scrolling lines
        int sl=(tick/4)%5;
        for(int ln=0;ln<3;ln++)
            Thl(px+4,(py+3+ln+sl)%(py+7-py+3)+py+3,TW-8,
                ln==0?BGR(16,28,20):BGR(6,14,10));
        // keyboard
        Tfl(px+3,py+9,TW-6,3,BGR(12,14,18));
        Trc(px+3,py+9,TW-6,3,BGR(16,18,22));
        break;}
    default:
        Tfl(px,py,TW,TH,CK_BLACK);
    }
}

static void drawSprite(int wx,int wy,u16 skin,u16 shirt,u16 hair,
                       int dir,int tick,int seed,bool isPlayer){
    int bob=((tick/10)+seed)&1;
    Tfl(wx+3,wy+18,10,2,BGR(1,1,1));
    Tfl(wx+3,wy+15+bob,4,3,BGR(4,3,1));Tfl(wx+9,wy+15+bob,4,3,BGR(4,3,1));
    Tfl(wx+4,wy+10+bob,3,6,C_PANTS);Tfl(wx+9,wy+10+bob,3,6,C_PANTS);
    Tfl(wx+2,wy+4+bob,12,7,shirt);
    Thl(wx+2,wy+4+bob,12,BGR(
        ((shirt>>0&31)+4)<31?((shirt>>0&31)+4):31,
        ((shirt>>5&31)+4)<31?((shirt>>5&31)+4):31,
        ((shirt>>10&31)+4)<31?((shirt>>10&31)+4):31));
    Tfl(wx+1,wy+5+bob,1,4,skin);Tfl(wx+14,wy+5+bob,1,4,skin);
    Tfl(wx+7,wy+3+bob,2,2,skin);
    Tfl(wx+4,wy-3+bob,8,6,skin);
    if(!isPlayer&&seed%3==2){
        Tfl(wx+3,wy-3+bob,10,2,hair);
        Tdot(wx+3,wy-1+bob,hair);Tdot(wx+12,wy-1+bob,hair);
    } else {
        Tfl(wx+4,wy-3+bob,8,2,hair);
    }
    switch(dir){
    case 0:
        Tdot(wx+5,wy-1+bob,CK_BLACK);Tdot(wx+10,wy-1+bob,CK_BLACK);
        Tfl(wx+6,wy+1+bob,4,1,BGR(18,12,10));
        break;
    case 1: Tfl(wx+4,wy-3+bob,8,4,hair); break;
    case 2: Tdot(wx+5,wy-1+bob,CK_BLACK); break;
    case 3: Tdot(wx+10,wy-1+bob,CK_BLACK); break;
    }
    if(!isPlayer){
        if(seed%13==4){Tvl(wx+1,wy-3+bob,6,BGR(16,14,4));Tdot(wx+1,wy-4+bob,CK_PURP);}
        if(seed%13==12){Trc(wx+2,wy-4+bob,12,8,BGR(18,18,20));}
    }
}

// Female sprite variant (skirt, longer hair)
static void drawFemale(int wx,int wy,u16 skin,u16 shirt,u16 hair,
                       int dir,int tick,int seed){
    int bob=((tick/10)+seed)&1;
    Tfl(wx+3,wy+18,10,2,BGR(1,1,1));
    // skirt instead of legs
    Tfl(wx+3,wy+10+bob,10,7,shirt);
    Tfl(wx+4,wy+11+bob,8,5,BGR(
        ((shirt>>0&31)+6)<31?((shirt>>0&31)+6):31,
        ((shirt>>5&31)+2)<31?((shirt>>5&31)+2):31,
        ((shirt>>10&31)+6)<31?((shirt>>10&31)+6):31));
    // shoes
    Tfl(wx+3,wy+16+bob,4,3,BGR(4,3,1));Tfl(wx+9,wy+16+bob,4,3,BGR(4,3,1));
    // body
    Tfl(wx+2,wy+4+bob,12,7,shirt);
    Thl(wx+2,wy+4+bob,12,BGR(
        ((shirt>>0&31)+4)<31?((shirt>>0&31)+4):31,
        ((shirt>>5&31)+4)<31?((shirt>>5&31)+4):31,
        ((shirt>>10&31)+4)<31?((shirt>>10&31)+4):31));
    Tfl(wx+1,wy+5+bob,1,4,skin);Tfl(wx+14,wy+5+bob,1,4,skin);
    Tfl(wx+7,wy+3+bob,2,2,skin);
    Tfl(wx+4,wy-3+bob,8,6,skin);
    // long hair with bun
    Tfl(wx+3,wy-4+bob,10,3,hair);
    Tfl(wx+3,wy-1+bob,2,5,hair); // left side hair
    Tfl(wx+11,wy-1+bob,2,5,hair); // right side hair
    Tfl(wx+11,wy-5+bob,3,3,hair); // bun
    Trc(wx+11,wy-5+bob,3,3,BGR(
        ((hair>>0&31)+4)<31?((hair>>0&31)+4):31,
        ((hair>>5&31)+4)<31?((hair>>5&31)+4):31,
        ((hair>>10&31)+4)<31?((hair>>10&31)+4):31));
    switch(dir){
    case 0:
        Tdot(wx+5,wy-1+bob,CK_BLACK);Tdot(wx+10,wy-1+bob,CK_BLACK);
        Tfl(wx+6,wy+1+bob,4,1,BGR(22,14,12));
        break;
    case 1: Tfl(wx+4,wy-3+bob,8,5,hair); break;
    case 2: Tdot(wx+5,wy-1+bob,CK_BLACK); break;
    case 3: Tdot(wx+10,wy-1+bob,CK_BLACK); break;
    }
}

static const u8 F57[][5]={
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},{0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02},{0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},
    {0x00,0x56,0x36,0x00,0x00},{0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},{0x32,0x49,0x79,0x41,0x3E},
    {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x04,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40},{0x00,0x01,0x02,0x04,0x00},{0x20,0x54,0x54,0x54,0x78},
    {0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7F},
    {0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},{0x08,0x54,0x54,0x54,0x3C},
    {0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},
    {0x7F,0x10,0x28,0x44,0x00},{0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x18,0x04,0x78},
    {0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},{0x7C,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x18,0x7C},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x40,0x3C},{0x1C,0x20,0x40,0x20,0x1C},
    {0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x0C,0x50,0x50,0x50,0x3C},
    {0x44,0x64,0x54,0x4C,0x44},{0x00,0x08,0x36,0x41,0x00},{0x00,0x00,0x7F,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00},{0x08,0x08,0x2A,0x1C,0x08},
};
static void Tg(int x,int y,char c,u16 col){if(c<32||c>126)return;const u8*g=F57[(int)(c-32)];for(int cx=0;cx<5;cx++){u8 b=g[cx];for(int ry=0;ry<7;ry++)if(b&(1<<ry))Tdot(x+cx,y+ry,col);}}
static void Bg(int x,int y,char c,u16 col){if(c<32||c>126)return;const u8*g=F57[(int)(c-32)];for(int cx=0;cx<5;cx++){u8 b=g[cx];for(int ry=0;ry<7;ry++)if(b&(1<<ry))Bdot(x+cx,y+ry,col);}}
static void Tt(int x,int y,const char*s,u16 col){int cx=x;while(*s){if(*s=='\n'){y+=9;cx=x;s++;continue;}Tg(cx,y,*s,col);cx+=6;s++;}}
static void Bt(int x,int y,const char*s,u16 col){int cx=x;while(*s){if(*s=='\n'){y+=9;cx=x;s++;continue;}Bg(cx,y,*s,col);cx+=6;s++;}}
static void TtC(int y,const char*s,u16 col){Tt((SW-(int)strlen(s)*6)/2,y,s,col);}
static void BtC(int y,const char*s,u16 col){Bt((SW-(int)strlen(s)*6)/2,y,s,col);}

#define NMAX   10
#define FMAX    6
#define EMAX   10
#define SMAX    4
#define LMAX   12
#define LL    100
#define NL     20
#define TF_TOT 21

typedef struct{ int x,y,m,tx,ty; } Exit;
typedef struct{
    int x,y; u8 tid; int fid;
    char lab[28]; char desc[LL]; char msg[LL];
} HFrag;
typedef struct{ int x,y; char lines[4][LL]; int n; } Sign;
typedef struct{
    int x,y; u16 skin,shirt,hair; int dir;
    char name[NL]; char lines[LMAX][LL]; int n;
} NPC;
typedef struct{
    const char *name;
    u8 tiles[MAP_H][MAP_W];
    NPC   npcs[NMAX]; int nn;
    Exit  exits[EMAX]; int ne;
    HFrag hfrags[FMAX]; int nhf;
    Sign  signs[SMAX]; int ns;
    bool  hasTerm; int termX,termY;
} Map;

#define GG T_GRASS
#define PT T_PATH
#define WW T_WALL
#define FL T_FLOOR
#define WD T_WOOD
#define WA T_WATER
#define TR T_TREE
#define RF T_RFLOOR
#define RW T_RWALL
#define TM T_TEMPLE
#define TV T_TWALL
#define CV T_CAVE
#define RK T_ROCK
#define LV T_LAVA
#define SD T_SAND
#define DK T_DOCK
#define EX T_EXIT
#define FG T_FRAG
#define DR T_DOOR
#define SV T_SHELF
#define CA T_CARPET
#define SG T_SIGN
#define TC T_TRASH
#define CR T_CRATE
#define BA T_BARREL
#define ST T_STALL
#define PL T_PILLAR
#define CH T_CHEST
#define CT T_COUNTER
#define __ T_BLACK

static Map M0={
  .name="THE ARCHIVE MUSEUM",
  .tiles={
    {WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW},
    {WW,SG,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,SG,FL,FL,WW},
    {WW,FL,SV,SV,SV,FL,FL,SV,SV,SV,FL,FL,FL,FL,FL,FL,FL,SV,SV,SV,FL,FL,SV,SV,SV,FL,FL,FL,FL,FL,FL,WW},
    {WW,FL,SV,FL,SV,FL,FL,SV,FL,SV,FL,FL,FL,FL,FL,FL,FL,SV,FL,SV,FL,FL,SV,FL,SV,FL,FL,FL,FL,FL,FL,WW},
    {WW,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,CT,CT,CT,CT,CT,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,WW},
    {WW,CA,CA,CA,CA,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,CA,CA,CA,CA,FL,FL,FL,FL,FL,WW},
    {WW,CA,CA,CA,CA,FL,WW,WW,WW,WW,WW,WW,FL,FL,FL,FL,WW,WW,WW,WW,WW,FL,CA,CA,CA,CA,FL,FL,FL,FL,FL,WW},
    {WW,CA,CA,CA,CA,FL,WW,FL,FL,FL,FL,WW,FL,FL,FL,FL,WW,FL,FL,FL,WW,FL,CA,CA,CA,CA,FL,FL,FL,FL,FL,WW},
    {WW,FL,FL,FL,FL,FL,WW,FL,FL,FL,FL,WW,FL,FL,FL,FL,WW,FL,FL,FL,WW,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,WW},
    {WW,FL,FL,FL,FL,FL,WW,FL,FL,FL,FL,WW,FL,FL,FL,FL,WW,FL,FL,FL,WW,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,WW},
    {WW,FL,FL,FL,FL,FL,WW,WW,DR,WW,WW,WW,FL,FL,FL,FL,WW,WW,WW,DR,WW,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,WW},
    {WW,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,WW},
    {WW,FL,SG,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,SG,FL,FL,FL,FL,FL,FL,FL,WW},
    {WW,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,EX,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,FL,WW},
    {WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
  },
  .npcs={
    {4,11,C_SKIN1,CK_ORNG,C_HR1,0,"PIXEL",
     {"Welcome. I'm Pixel.",
      "The Myrient Archive is broken.",
      "Someone scattered its fragments",
      "across the city and beyond.",
      "We don't know how many.",
      "We don't know where.",
      "We only know they're hidden",
      "in ordinary objects.",
      "Face anything suspicious. Press A.",
      "Upload here. We're out of time."},10},
    {25,11,C_SKIN2,BGR(10,18,26),C_HR2,0,"DQ/SRK",
     {"Someone hit the archive hard.",
      "The fragments are all named.",
      "Each one is a piece of history.",
      "Preservation work spanning decades.",
      "Someone hid them deliberately.",
      "They knew what they were doing.",
      "Don't let them win.",
      "Upload everything you find here."},8},
    {15,10,C_SKIN1,CK_PINK,C_HR4,0,"PRINCESS LILLIE",
     {"I guard this museum every night.",
      "Three years I have walked these halls.",
      "The fragments are hidden out there,",
      "in the city and beyond.",
      "Objects that had no business",
      "glowing in the dark.",
      "You will know one when you see it.",
      "Something pulls at you.",
      "Come back here when you find them.",
      "Watch the display cases fill."},10},
  },.nn=3,
  .exits={{15,13,1,15,6}},.ne=1,
  .hfrags={},.nhf=0,
  .hasTerm=true,.termX=15,.termY=11,
  .signs={
    {4,3,{"ARCHIVIST TERMINAL","Find the terminals","in the museum center."},3},
    {28,2,{"MYRIENT GALLERY","All exhibits restored","upon archive completion."},3},
  },.ns=2,
};

static Map M1={
  .name="MINERVA CITY",
  .tiles={
    {WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW},
    {GG,GG,TR,TR,GG,GG,WW,WD,WD,WD,WD,WW,GG,GG,GG,GG,GG,WW,WD,WD,WD,WW,GG,GG,TR,TR,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,WW,WD,CT,WD,WD,WW,GG,GG,GG,GG,GG,WW,WD,TC,WD,WW,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,WW,WD,WD,WD,WD,WW,GG,GG,GG,GG,GG,WW,WD,WD,WD,WW,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,WW,WW,DR,WW,WW,WW,GG,GG,GG,GG,GG,WW,WW,DR,WW,WW,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,ST,ST,EX,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,EX,PT},
    {PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT,PT},
    {TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,GG,GG,GG,GG,GG,GG,GG,GG,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR},
    {GG,GG,TR,TR,GG,GG,WW,WW,WW,WW,WW,WW,GG,GG,GG,GG,GG,WW,WW,WW,WW,WW,GG,GG,TR,TR,GG,GG,GG,GG,GG,GG},
    {GG,GG,TR,TR,GG,GG,WW,WD,WD,WD,WD,WW,GG,GG,GG,GG,GG,WW,WD,WD,WD,WW,GG,GG,TR,TR,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,WW,WD,SG,WD,WD,WW,GG,GG,ST,ST,GG,WW,WD,WD,WD,WW,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,WW,WD,WD,WD,WD,WW,GG,GG,ST,ST,GG,WW,WD,BA,WD,WW,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,WW,WW,DR,WW,WW,WW,GG,GG,GG,GG,GG,WW,WW,DR,WW,WW,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,EX,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
  },
  .npcs={
    {8,6,C_SKIN3,BGR(10,24,16),C_HR1,0,"SAVAGEYODA",
     {"Something is off about this street.",
      "The garbage collectors stopped",
      "coming weeks ago.",
      "The market vendors seem nervous.",
      "I don't ask questions anymore.",
      "I just... feel things sometimes.",
      "Objects that shouldn't glow.",
      "You'll know them when you see them."},8},
    {19,6,C_SKIN2,CK_PURP,C_HR5,0,"MAGE",
     {"I have catalogued every object",
      "on this street. Twice.",
      "Ordinary containers hold",
      "extraordinary things.",
      "The stalls. The barrels.",
      "The bins behind the buildings.",
      "The Myrient chose every location",
      "deliberately. Nothing is random."},8},
    {13,11,C_SKIN1,BGR(26,10,4),C_HR3,0,"MINERVA",
     {"I am Minerva. Yes, like the city.",
      "My family has protected this place",
      "for eleven generations.",
      "Someone scattered the fragments",
      "across the city. I don't know who.",
      "You must find all of them.",
      "Check every suspicious object.",
      "The archive depends on it."},8},
  },.nn=3,
  .exits={
    {15,5,0,15,12},  // NORTH -> museum
    {30,7,2,3,7},    // EAST  -> woods (land col 3, not on return EX)
    {15,14,3,15,2},  // SOUTH -> cave
  },.ne=3,
  .hfrags={
    {19,2,T_TRASH,0,"BITSAVERS",
     "A copper disc etched with patterns that predate recorded language.",
     "A trash can in the north building. Something metallic glints at the bottom."},
    {14,5,T_STALL,1,"EGGMANS ARCADE",
     "A page of text in a script no living scholar can read.",
     "The north market stall. One item on the counter pulses with faint blue light."},
    {14,11,T_STALL,2,"EXO COLLECTION",
     "A small gear of unknown alloy. Perfectly preserved. Perfectly impossible.",
     "The south market stall. Something hidden under the counter glows faintly."},
    {19,12,T_BARREL,3,"FINALBURN NEO",
     "A clay tablet pressed with symbols too precise to be handmade.",
     "A barrel in the south building. A faint hum comes from inside."},
    {8,2,T_TRASH,4,"HW TARGET DB",
     "A prism that splits light into colors outside the visible spectrum.",
     "A trash can near the north building door. Something glints inside."},
    {5,12,T_CRATE,5,"HBMAME",
     "A scroll case containing a map of geography that no longer exists.",
     "A crate near the south building. The wood feels unusually warm."},
  },.nhf=6,
  .hasTerm=false,
  .signs={{28,12,{"EAST MARKET","Explore carefully.","Seek the unusual."},3}},.ns=1,
};

// NOTE: TOSEC, TOSEC-ISO, TOSEC-PIX, Total DOS, Touhou are in later maps

static Map M2={
  .name="THORNWOOD FOREST",
  .tiles={
    {TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR,TR},
    {TR,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,TR,TR,GG,GG,GG,TR,TR,GG,GG,GG,GG,TR,TR,GG,GG,GG,TC,GG,GG,TR,TR,GG,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,TR,TR,GG,GG,PT,GG,GG,GG,GG,GG,GG,TR,TR,GG,GG,GG,GG,GG,GG,TR,TR,BA,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,GG,GG,GG,PT,PT,PT,TR,TR,GG,GG,GG,TR,TR,TR,TR,GG,GG,GG,GG,GG,GG,TR,TR,TR,GG,GG,GG,GG,TR,TR},
    {TR,GG,GG,GG,PT,PT,GG,PT,PT,PT,TR,TR,TR,GG,GG,GG,GG,GG,GG,GG,GG,TR,TR,TR,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,GG,GG,PT,GG,GG,GG,GG,PT,PT,PT,PT,PT,PT,PT,PT,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,EX,GG,PT,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,PT,PT,PT,PT,PT,PT,GG,GG,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,TR,TR,PT,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,PT,TR,TR,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,TR,TR,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,PT,TR,TR,GG,GG,GG,GG,GG,GG,TR,TR},
    {TR,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,EX,GG,GG,GG,GG,GG,GG,GG,GG,TR,TR},
    {GG,EX,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,GG,EX,GG,GG,GG,GG,GG,GG,GG,GG,TR,TR},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
  },
  .npcs={
    {3,5,C_SKIN2,BGR(14,22,26),C_HR6,0,"ALASKAN",
     {"Cold in here. I like it.",
      "The woods are not what they seem.",
      "I have seen objects glow at night.",
      "Off the path. In the undergrowth.",
      "Things left behind on purpose.",
      "The trees here are very old.",
      "Older than the city.",
      "They watched it all happen."},8},
    {20,6,C_SKIN1,BGR(26,10,4),C_HR3,2,"DREW",
     {"I've been walking these woods",
      "for three days.",
      "Something hums near the junction.",
      "And something east of the trail",
      "calls to me at night.",
      "The cave is north of here.",
      "I haven't gone in.",
      "The lava makes me nervous.",
      "Maybe you're braver than I am."},9},
  },.nn=2,
  .exits={
    {2,7,1,29,7},    // WEST  -> city (return)
    {15,10,3,15,2},  // SOUTH -> cave
  },.ne=2,
  .hfrags={
    {18,2,T_TRASH,6,"INTERNET ARCHIVE",
     "Half a bronze key with directions to a vault on no known map.",
     "A rusted bin off the trail. Something metallic catches the light inside."},
    {23,3,T_BARREL,7,"LASERDISC COLL.",
     "A star chart showing the night sky from 6000 years ago. Accurate to the minute.",
     "A barrel deep in the undergrowth. Strange carvings on the wood."},
  },.nhf=2,
  .hasTerm=false,
  .signs={{28,1,{"DEEPER WOODS","The path winds on.","Stay curious."},3}},.ns=1,
};

static Map M3={
  .name="THE EMBER CAVES",
  .tiles={
    {RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK},
    {RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK,RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK,RK,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,CV,RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,EX,CV,RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,CV,CV,CV,LV,LV,LV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,CV,CV,CV,LV,LV,LV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK},
    {RK,CV,CV,CV,CV,CV,CV,CV,CR,CV,CV,CV,CV,CV,CV,BA,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,CV,CV,RK,RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK,RK,CV,CV,CV,CV,CV,CV,CV,RK,RK,CV,CV,CV,CV,CV,RK},
    {RK,CV,RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,CV,RK},
    {RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK,RK},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
  },
  .npcs={
    {4,6,C_SKIN2,CK_ORNG,C_HR3,0,"MAYKSTUFF",
     {"My scanner is maxing out.",
      "The cave walls contain the same",
      "alloy as the fragment casings.",
      "This whole cave is one big machine.",
      "I've found markings near the lava.",
      "Ancient ones. Pre-language.",
      "The containers here feel warm.",
      "Not from the lava.",
      "From something inside them."},9},
    {22,8,C_SKIN2,BGR(16,16,20),C_HR5,0,"SLOTHSTRONAUT",
     {"...zzzz...",
      "I have drifted through time",
      "for three hundred years.",
      "I was HERE when they built this.",
      "The Myrient forged something",
      "in this very cave.",
      "Something important.",
      "Find it. Find all of it.",
      "The archive must be restored.",
      "...zzzz..."},10},
  },.nn=2,
  .exits={
    {15,2,1,15,13},  // Actually: city south portal is at row14, so row13 is safe
    {30,6,4,3,6},    // EAST  -> ruins (land col 3)
  },.ne=2,
  .hfrags={
    {8,7,T_CRATE,8,"LOST LEVEL",
     "A glass rod with liquid that glows in darkness and moves against gravity.",
     "A crate near the lava. Warm to the touch but not from the lava."},
    {15,7,T_BARREL,9,"MAME",
     "A figurine of cave crystal. Vibrates at a frequency only animals can hear.",
     "A barrel in a rock alcove. Strange carvings surround it."},
    {5,2,T_CRATE,14,"TOSEC",
     "A taxonomy of software knowledge. Every title, every version, catalogued.",
     "A crate near the cave entrance. Something organized is inside."},
    {20,10,T_BARREL,15,"TOSEC-ISO",
     "Disc images preserved across decades. The optical format of memory.",
     "A barrel tucked in a dark corner. Cold to the touch, for some reason."},
  },.nhf=4,
  .hasTerm=false,
  .signs={},.ns=0,
};

static Map M4={
  .name="THE SUNKEN RUINS",
  .tiles={
    {RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW},
    {RW,RF,RF,RF,RF,RF,RW,RW,RF,RF,RF,RF,RF,RW,RW,RF,RF,RW,RW,RF,RF,RF,RF,RF,RW,RW,RF,RF,RF,RF,RF,RW},
    {RW,RF,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,RF,RF,RW,RF,RW,RF,RF,RF,RF,RF,RW,RF,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,RF,RF,RW,RF,RW,RF,RF,RF,RF,RF,RW,RF,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,EX,RF,RW,CR,RW,RF,RF,RF,RF,RF,RW,BA,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,EX,RF,RW},
    {RW,RF,RF,RF,RW,RF,RW,RF,RF,RF,RF,RF,RW,RF,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,RW,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW,RW,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,RF,RF,RF,RF,RF,RF,TC,RF,RF,CR,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RF,RW},
    {RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW,RW},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
  },
  .npcs={
    {3,3,C_SKIN2,BGR(22,20,4),C_HR2,0,"OMAHA",
     {"These ruins are 8000 years old.",
      "The architecture is impossible.",
      "No mortar. Just pressure.",
      "Eight thousand years and not",
      "a single stone has shifted.",
      "I found markings in the alcoves.",
      "Both east and west.",
      "Someone stored things here",
      "very deliberately.",
      "Search every corner."},10},
    {20,3,C_SKIN1,BGR(6,18,10),C_HR2,0,"TFZ",
     {"The resonance in here is immense.",
      "Every fragment has a frequency.",
      "I can feel several of them nearby.",
      "The east alcove vibrates.",
      "The west alcove hums.",
      "Something near the south wall",
      "makes a sound I can't describe.",
      "Whatever the Myrient encoded",
      "in these — it is very much alive."},9},
    {7,9,C_SKIN3,BGR(4,22,22),C_HR1,0,"SQUID",
     {"I ink therefore I am.",
      "That trash bin near me glows.",
      "I have standards about touching",
      "glowing trash bins.",
      "Some of them.",
      "The crate east also hums.",
      "And something near the entrance",
      "has been rattling for days.",
      "I don't investigate rattles."},9},
    {24,5,C_SKIN2,BGR(16,16,20),C_HR5,0,"SLOTHSTRONAUT",
     {"...I've been here 247 years.",
      "Waiting for someone like you.",
      "Five fragments in these ruins.",
      "Find them. Upload at the museum.",
      "Then go to the temple.",
      "Six more wait there.",
      "The last one only appears after",
      "all others are uploaded.",
      "The Myrient planned this.",
      "Everything has a purpose. ...zzz"},10},
  },.nn=4,
  .exits={
    {2,6,3,29,6},    // WEST  -> cave (return)
    {30,6,5,3,7},    // EAST  -> vault (land col 3)
  },.ne=2,
  .hfrags={
    {3,9,T_CRATE,10,"MISCELLANEOUS",
     "An obsidian disc with the complete Myrient alphabet. 340 characters.",
     "A heavy crate near the south wall. Obsidian hums faintly inside."},
    {13,6,T_BARREL,11,"NO-INTRO",
     "A perfect sphere of unknown material. Neither hot nor cold. No seams.",
     "A barrel in the eastern alcove. The most perfect sphere you have ever seen."},
    {8,9,T_TRASH,12,"REDUMP",
     "A golden thread impossibly thin. When held it vibrates like a human voice.",
     "A trash bin near the south wall. Inside wrapped in cloth is a thread of gold."},
    {11,9,T_CRATE,13,"RETROACHIEVEMENTS",
     "The other half of the bronze key. Together they form a complete whole.",
     "A crate in the corner. The bronze inside fits the key you found in the cave."},
    {2,9,T_TRASH,16,"TOSEC-PIX",
     "Screenshots of software history. A visual record of what once ran.",
     "A trash bin near the entrance. An old disc sleeve sticks out the top."},
  },.nhf=5,
  .hasTerm=false,
  .signs={},.ns=0,
};

static Map M5={
  .name="THE VAULT",
  .tiles={
    {TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV},
    {TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,PL,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,PL,TM,TM,TV},
    {TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,TM,TM,TV,TV,TV,TM,TM,TM,TM,TM,TV,TV,TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,TM,TM,TV,TM,TV,TM,TM,TM,TM,TM,TV,TM,TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,EX,TM,TV,CR,TV,TM,TM,TM,TM,TM,TV,BA,TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,TM,TM,TV,TV,TV,TM,TM,TM,TM,TM,TV,TV,TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,TM,TM,TM,TM,TM,TM,CH,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TM,PL,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,PL,TM,TM,TV},
    {TV,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TM,TV},
    {TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV,TV},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
    {__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__,__},
  },
  .npcs={
    {9,3,C_SKIN1,CK_ORNG,C_HR1,0,"PIXEL",
     {"You found the Myrient Temple.",
      "Something powerful is hidden here.",
      "Scattered throughout these halls.",
      "In alcoves. In corners.",
      "In things that shouldn't glow.",
      "And the altar chest...",
      "It is sealed for now.",
      "The seal breaks only when",
      "the archive is nearly whole.",
      "Upload what you have. Then return."},10},
    {24,3,C_SKIN2,CK_PURP,C_HR5,0,"MAGE",
     {"This is the Myrient Sanctum.",
      "The altar chest holds the last",
      "fragment — TeknoParrot.",
      "But it is sealed.",
      "It opens only when all 20 others",
      "have been uploaded to the archive.",
      "The Myrient designed it this way.",
      "A final test of dedication.",
      "Upload everything. Then return.",
      "The archive will be whole again."},10},
  },.nn=2,
  .exits={
    {2,7,4,29,6},    // WEST  -> ruins (return)
  },.ne=1,
  .hfrags={
    {5,6,T_CRATE,13,"RETROACHIEVEMENTS",
     "A golden thread impossibly thin. Vibrates like a human voice when held.",
     "A crate in the western alcove. Something golden catches the torchlight."},
    {13,6,T_BARREL,14,"TEKNOPARROT",
     "A mechanical parrot that recites arcade game histories in perfect detail.",
     "The altar chest opens. Inside glows the Keystone — the final fragment."},
    {3,8,T_TRASH,17,"TOTAL DOS COLL.",
     "Every DOS program ever released. A complete record of an era.",
     "A trash bin near the altar steps. Ancient floppy discs inside."},
    {7,4,T_CRATE,18,"TOUHOU PROJECT",
     "Bullet pattern data from 30 years of danmaku. Encoded in crystal.",
     "A crate by the west pillar. Faint music seems to come from inside."},
    {10,2,T_BARREL,19,"T-EN COLLECTION",
     "Fan translations bridging worlds. Language as a form of preservation.",
     "A barrel near the north wall. Handwritten notes are stuffed inside."},
    {18,10,T_TRASH,20,"TEKNOPARROT",
     "The final fragment. Arcade hardware emulation encoded in a golden feather.",
     "A bin near the east wall. Something golden and mechanical glints inside."},
  },.nhf=6,
  .hasTerm=false,
  .signs={},.ns=0,
};

static Map *MAPS[6];

typedef enum{
    SCR_TITLE,SCR_NAME,SCR_GAME,
    SCR_DLG,SCR_SECRET,SCR_FRAG,
    SCR_MENU,SCR_ARCHIVE,SCR_WIN
} Screen;

typedef struct{
    Screen scr;
    int mapId,px,py,camX,camY,dir;
    int animFrame,animTick;
    bool moved;
    bool fnd[TF_TOT],upl[TF_TOT];
    int fc,uc;
    char pname[NL];
    char dspk[NL],dlines[LMAX][LL]; int dn,di;
    char secLines[4][LL]; int secN;
    bool secHF; int secFid; char secLab[28],secDesc[LL];
    char flab[28],fdesc[LL];
    int menuI,tick,mcool,mncool;
    char nbuf[NL]; int nlen,kbs;
} GS;
static GS G;
static int kbCurR=0, kbCurC=0;
static int titleCursor=0; // 0=new game, 1=load save

static void camUp(void){
    G.camX=G.px-VIEW_W/2; G.camY=G.py-VIEW_H/2;
    if(G.camX<0)G.camX=0; if(G.camY<0)G.camY=0;
    if(G.camX>MAP_W-VIEW_W)G.camX=MAP_W-VIEW_W;
    if(G.camY>MAP_H-VIEW_H)G.camY=MAP_H-VIEW_H;
}

#define SAVEPATH "fat:/minerva4.sav"
#define SAVMAGIC 0x4D4E5236u
typedef struct{
    u32 magic;
    bool fnd[TF_TOT],upl[TF_TOT];
    int fc,uc,mapId,px,py,dir;
    char pname[NL];
} SaveData;

static void doSave(void){
    FILE*f=fopen(SAVEPATH,"wb");if(!f)return;
    SaveData s;s.magic=SAVMAGIC;
    memcpy(s.fnd,G.fnd,TF_TOT);memcpy(s.upl,G.upl,TF_TOT);
    s.fc=G.fc;s.uc=G.uc;s.mapId=G.mapId;s.px=G.px;s.py=G.py;s.dir=G.dir;
    memcpy(s.pname,G.pname,NL);
    fwrite(&s,sizeof(s),1,f);fclose(f);
}
static bool doLoad(void){
    FILE*f=fopen(SAVEPATH,"rb");if(!f)return false;
    SaveData s;
    if(fread(&s,sizeof(s),1,f)!=1||s.magic!=SAVMAGIC){fclose(f);return false;}
    fclose(f);
    memcpy(G.fnd,s.fnd,TF_TOT);memcpy(G.upl,s.upl,TF_TOT);
    G.fc=s.fc;G.uc=s.uc;G.mapId=s.mapId;G.px=s.px;G.py=s.py;G.dir=s.dir;
    memcpy(G.pname,s.pname,NL);
    return true;
}

static void dlg(const char*spk,const char l[][LL],int n){
    memcpy(G.dspk,spk,NL);G.dn=n;G.di=0;
    for(int i=0;i<n;i++)memcpy(G.dlines[i],l[i],LL);
    G.scr=SCR_DLG;
}

static u8 getTile(int m,int tx,int ty){
    if(tx<0||tx>=MAP_W||ty<0||ty>=MAP_H)return T_WALL;
    switch(m){
        case 0:return M0.tiles[ty][tx];
        case 1:return M1.tiles[ty][tx];
        case 2:return M2.tiles[ty][tx];
        case 3:return M3.tiles[ty][tx];
        case 4:return M4.tiles[ty][tx];
        case 5:return M5.tiles[ty][tx];
        default:return T_WALL;
    }
}

static int warpCool=0; // frames after warp before next warp allowed

static bool checkLand(int nx,int ny){
    if(warpCool>0){warpCool--;return false;} // prevent immediate re-warp
    Map*m=MAPS[G.mapId];
    for(int i=0;i<m->ne;i++){
        Exit*e=&m->exits[i];
        if(e->x==nx&&e->y==ny){
            G.mapId=e->m;G.px=e->tx;G.py=e->ty;
            warpCool=30; // 30 frame cooldown after warp (half second)
            camUp();return true;
        }
    }
    return false;
}

static void tryMove(int dx,int dy){
    int nd=G.dir;
    if(dx==1)nd=3;else if(dx==-1)nd=2;
    else if(dy==-1)nd=1;else if(dy==1)nd=0;
    if(nd!=G.dir){G.dir=nd;return;}
    int nx=G.px+dx,ny=G.py+dy;
    u8 t=getTile(G.mapId,nx,ny);
    if(t<NUM_T&&SOLID[t])return;
    Map*m=MAPS[G.mapId];
    for(int i=0;i<m->nhf;i++){
        HFrag*hf=&m->hfrags[i];
        if(hf->x==nx&&hf->y==ny&&!G.fnd[hf->fid]){
            G.scr=SCR_SECRET;G.secN=0;
            memcpy(G.secLines[G.secN++],"You search the object...",LL);
            memcpy(G.secLines[G.secN++],hf->msg,LL);
            memcpy(G.secLines[G.secN++],"A Myrient Fragment!",LL);
            G.secHF=true;G.secFid=hf->fid;
            memcpy(G.secLab,hf->lab,28);memcpy(G.secDesc,hf->desc,LL);
            return;
        }
    }
    G.px=nx;G.py=ny;G.moved=true;camUp();
    if(checkLand(nx,ny))return; // warped — stop processing
}

static void tryInteract(void){
    Map*m=MAPS[G.mapId];
    if(m->hasTerm){
        // Terminal: standing at row termY+1 (south face) within 4 cols of center
        // OR directly adjacent any side
        bool atTermRow=(G.py==m->termY+1&&abs(G.px-m->termX)<=3);
        bool adjTerm=(G.px==m->termX&&G.py==m->termY-1)||  // north
                     (G.px==m->termX&&G.py==m->termY+1)||  // south
                     (G.py==m->termY&&G.px==m->termX-1)||  // west
                     (G.py==m->termY&&G.px==m->termX+1);   // east
        if(atTermRow||adjTerm){G.scr=SCR_ARCHIVE;return;}
    }
    for(int i=0;i<m->nn;i++){
        NPC*n=&m->npcs[i];
        // Only interact when standing directly adjacent and FACING the NPC
        int dx2=n->x-G.px, dy2=n->y-G.py;
        bool facingNPC=false;
        if(G.dir==3&&dx2==1&&dy2==0)facingNPC=true;  // facing right, NPC to right
        if(G.dir==2&&dx2==-1&&dy2==0)facingNPC=true; // facing left, NPC to left
        if(G.dir==0&&dy2==1&&dx2==0)facingNPC=true;  // facing down, NPC below
        if(G.dir==1&&dy2==-1&&dx2==0)facingNPC=true; // facing up, NPC above
        if(facingNPC){dlg(n->name,n->lines,n->n);return;}
    }
    for(int i=0;i<m->ns;i++){
        Sign*s=&m->signs[i];
        // Read sign if it is the tile directly in front of player
        int fx2=G.px+(G.dir==3?1:G.dir==2?-1:0);
        int fy2=G.py+(G.dir==0?1:G.dir==1?-1:0);
        if(s->x==fx2&&s->y==fy2){dlg("NOTICE",s->lines,s->n);return;}
        // Also readable if standing right next to it any direction
        if(abs(s->x-G.px)<=1&&s->y==G.py){dlg("NOTICE",s->lines,s->n);return;}
        if(abs(s->y-G.py)<=1&&s->x==G.px){dlg("NOTICE",s->lines,s->n);return;}
    }
    int fx=G.px+(G.dir==3?1:G.dir==2?-1:0);
    int fy=G.py+(G.dir==0?1:G.dir==1?-1:0);
    for(int i=0;i<m->nhf;i++){
        HFrag*hf=&m->hfrags[i];
        if(hf->x==fx&&hf->y==fy){
            if(!G.fnd[hf->fid]){
                G.scr=SCR_SECRET;G.secN=0;
                memcpy(G.secLines[G.secN++],"You search the object...",LL);
                memcpy(G.secLines[G.secN++],hf->msg,LL);
                memcpy(G.secLines[G.secN++],"A Myrient Fragment!",LL);
                G.secHF=true;G.secFid=hf->fid;
                memcpy(G.secLab,hf->lab,28);memcpy(G.secDesc,hf->desc,LL);
            } else {
                static const char al[2][LL]={"You search the object...","Nothing left here."};
                dlg("SEARCH",al,2);
            }
            return;
        }
    }
    // FIX: Allow searching any container object even if empty
    {
        int fx=G.px+(G.dir==3?1:G.dir==2?-1:0);
        int fy=G.py+(G.dir==0?1:G.dir==1?-1:0);
        u8 ft=getTile(G.mapId,fx,fy);
        if(ft==T_TRASH||ft==T_CRATE||ft==T_BARREL||ft==T_STALL){
            // T_CHEST excluded - only searchable if hfrag present
            static const char empty[2][LL]={
                "You search carefully...",
                "Nothing of interest here."
            };
            dlg("SEARCH",empty,2);
            return;
        }
    }
}

static void renderTop(void){
    memset(topBuf,0,sizeof(topBuf));
    Map*m=MAPS[G.mapId];
    for(int r=0;r<VIEW_H-1;r++){
        for(int c=0;c<VIEW_W;c++){
            int wx=G.camX+c,wy=G.camY+r;
            int px2=c*TW,py2=r*TH+12;
            u8 t=getTile(G.mapId,wx,wy);
            for(int hf=0;hf<m->nhf;hf++){
                HFrag*hfp=&m->hfrags[hf];
                if(hfp->x==wx&&hfp->y==wy){
                    if(!G.fnd[hfp->fid]){
                        // Only override if NOT a special tile (exit/counter)
                        if(t!=T_EXIT&&t!=T_COUNTER)
                            t=hfp->tid;
                    } else {
                        if(t!=T_EXIT&&t!=T_COUNTER){
                            if(G.mapId==0||G.mapId==1)t=T_FLOOR;
                            else if(G.mapId==2)t=T_GRASS;
                            else if(G.mapId==3)t=T_CAVE;
                            else if(G.mapId==4)t=T_RFLOOR;
                            else t=T_TEMPLE;
                        }
                    }
                }
            }
            drawTile(px2,py2,t,G.tick);
        }
    }
    for(int i=0;i<m->nn;i++){
        NPC*n=&m->npcs[i];
        int sx=(n->x-G.camX)*TW,sy=(n->y-G.camY)*TH+12-4;
        if(sx>=-TW&&sx<SW&&sy>=-TH&&sy<SH){
            // Check if this NPC is female (Princess Lillie)
            if(strcmp(n->name,"PRINCESS LILLIE")==0)
                drawFemale(sx,sy,n->skin,n->shirt,n->hair,n->dir,G.tick,i);
            else
                drawSprite(sx,sy,n->skin,n->shirt,n->hair,n->dir,G.tick,i,false);
            // Only show ! when player is 1 tile away (directly adjacent)
            if(G.scr==SCR_GAME&&abs(n->x-G.px)<=1&&abs(n->y-G.py)<=1&&
               (n->x==G.px||n->y==G.py)){
                Tfl(sx+5,sy-10,8,8,CK_WHITE);
                Trc(sx+5,sy-10,8,8,CK_BLACK);
                Tg(sx+6,sy-9,'!',CK_BLACK);
            }
        }
    }
    int psX=(G.px-G.camX)*TW,psY=(G.py-G.camY)*TH+12-4;
    drawSprite(psX,psY,C_SKIN1,C_SHIRT,C_HR3,G.dir,G.tick,0,true);
    int nw=(int)strlen(G.pname)*6+2;
    if(psY-12>12){Tfl(psX+TW/2-nw/2,psY-12,nw,9,BGR(0,0,1));Tt(psX+TW/2-nw/2+1,psY-11,G.pname,CK_LBLUE);}
    // Draw uploaded fragment display cases in museum
    if(G.mapId==0){
        // Display cases in rows across the open museum floor
        static const int dcX[]={3,5,7,9,11,13,15,17,19,21,23,25,27,29,
                                  3,5,7,9,11,13,14};
        static const int dcY[]={12,12,12,12,12,12,12,12,12,12,12,12,12,12,
                                  11,11,11,11,11,11,11};
        for(int i=0;i<TF_TOT&&i<21;i++){
            if(G.upl[i]){
                int wx=dcX[i],wy=dcY[i];
                int sx=(wx-G.camX)*TW,sy=(wy-G.camY)*TH+12;
                if(sx>=0&&sx<SW&&sy>=12&&sy<SH)
                    drawTile(sx,sy,T_CHEST,G.tick);
            }
        }
    }
    // HUD — dark blue bar, no black gap
    Tfl(0,0,SW,11,BGR(0,1,3));
    Thl(0,11,SW,BGR(2,5,10));
    Tt(2,2,m->name,CK_DIM);
    char fc[20];snprintf(fc,sizeof(fc),"F:%d U:%d/21",G.fc,G.uc);
    Tt(SW-(int)strlen(fc)*6-2,2,fc,CK_GOLD);
}

static void renderBotGame(void){
    memset(botBuf,0,sizeof(botBuf));
    Bfl(0,0,SW,SH,BGR(0,0,1));
    // Minimap — larger and clearer
    int mx=2,my=2,mw=SW-4,mh=110;
    Bfl(0,0,SW,SH,BGR(0,0,2));
    Bfl(mx,my,mw,mh,BGR(0,0,0));
    Brc(mx,my,mw,mh,BGR(8,14,22));
    float sx=(float)(mw-2)/MAP_W,sy2=(float)(mh-2)/MAP_H;
    for(int r=0;r<MAP_H;r++){
        for(int c=0;c<MAP_W;c++){
            u8 t=getTile(G.mapId,c,r);
            u16 col=BGR(0,0,0);
            switch(t){
                case T_GRASS: col=BGR(6,20,6); break;
                case T_TREE:  col=BGR(2,12,2); break;
                case T_PATH:  col=BGR(20,18,12); break;
                case T_WALL:  col=BGR(10,11,20); break;
                case T_RWALL: col=BGR(12,10,18); break;
                case T_TWALL: col=BGR(14,12,10); break;
                case T_ROCK:  col=BGR(14,13,18); break;
                case T_FLOOR: col=BGR(10,12,20); break;
                case T_WOOD:  col=BGR(16,11,5); break;
                case T_RFLOOR:col=BGR(9,8,14); break;
                case T_TEMPLE:col=BGR(18,16,12); break;
                case T_CARPET:col=BGR(14,6,20); break;
                case T_WATER: col=BGR(4,14,28); break;
                case T_CAVE:  col=BGR(10,9,14); break;
                case T_LAVA:  col=BGR(28,10,2); break;
                case T_EXIT:  col=BGR(4,20,28); break;
                case T_DOOR:  col=BGR(20,14,4); break;
                case T_TRASH: col=BGR(6,18,6); break;
                case T_CRATE: col=BGR(18,12,4); break;
                case T_BARREL:col=BGR(16,10,3); break;
                case T_STALL: col=BGR(22,8,4); break;
                case T_BLACK: col=BGR(0,0,0); break;
                default:      col=BGR(6,6,10); break;
            }
            int px2=(int)(c*sx)+mx+1,py2=(int)(r*sy2)+my+1;
            int pw=(int)((c+1)*sx)-((int)(c*sx));if(pw<1)pw=1;
            int ph=(int)((r+1)*sy2)-((int)(r*sy2));if(ph<1)ph=1;
            Bfl(px2,py2,pw,ph,col);
        }
    }
    // NPC dots
    Map*mm=MAPS[G.mapId];
    for(int i=0;i<mm->nn;i++){
        int ndx=(int)(mm->npcs[i].x*sx)+mx+1;
        int ndy=(int)(mm->npcs[i].y*sy2)+my+1;
        Bfl(ndx-1,ndy-1,3,3,BGR(28,22,4));
    }
    // Exit markers
    for(int i=0;i<mm->ne;i++){
        int edx=(int)(mm->exits[i].x*sx)+mx+1;
        int edy=(int)(mm->exits[i].y*sy2)+my+1;
        Bfl(edx,edy,2,2,BGR(4,22,28));
    }
    // Player dot — bright red, 3x3
    int pdx=(int)(G.px*sx)+mx+1;
    int pdy=(int)(G.py*sy2)+my+1;
    Bfl(pdx-1,pdy-1,4,4,BGR(28,4,4));
    Bfl(pdx,pdy,2,2,BGR(31,16,16));
    // Map name header
    Bfl(mx,my,mw,9,BGR(0,3,8));
    Bt(mx+2,my+1,MAPS[G.mapId]->name,BGR(14,22,31));
    int cy=my+mh+4;
    Bfl(0,cy,SW,50,BGR(0,0,2));Brc(0,cy,SW,50,C_UIBDR);
    char s1[32];snprintf(s1,sizeof(s1),"COLLECTED: %d / 21",G.fc);Bt(4,cy+4,s1,CK_GOLD);
    char s2[32];snprintf(s2,sizeof(s2),"UPLOADED:  %d / 21",G.uc);Bt(4,cy+14,s2,CK_LBLUE);
    for(int i=0;i<TF_TOT;i++){
        int dx=2+i*12,dy=cy+27;
        u16 col=BGR(3,3,5);
        if(G.upl[i])col=BGR(5,16,26);
        else if(G.fnd[i])col=BGR(22,16,3);
        Bfl(dx,dy,13,9,col);Brc(dx,dy,13,9,C_UIBDR);
    }
    int hy=cy+54;
    if(hy>SH-36)hy=SH-36; // clamp so text never goes off screen
    Bfl(0,hy,SW,SH-hy,BGR(0,1,3));
    Bhl(0,hy,SW,BGR(2,6,12));
    Bt(2,hy+3,"A:SEARCH  START:MENU",C_UIBDR);
    if(MAPS[G.mapId]->hasTerm)
        Bt(2,hy+14,"> ARCHIVIST TERMINAL <",BGR(4,24,6));
    else
        Bt(2,hy+14,"Go to MUSEUM to upload!",BGR(14,8,20));
}

static void renderBotDlg(void){
    memset(botBuf,0,sizeof(botBuf));
    Bfl(0,0,SW,SH,C_UIBG);Brc(2,2,SW-4,SH-4,C_UIBDR);
    Bfl(2,2,SW-4,14,C_UIHL);Bt(6,5,G.dspk,CK_LBLUE);
    // page counter now handled in text render below
    // Show current line + next line together on one screen
    int yp=18;
    for(int li=G.di;li<G.di+2&&li<G.dn;li++){
        const char*ln=G.dlines[li];
        u16 lc=(li==G.di)?CK_WHITE:BGR(18,20,24);
        char rows[4][34]={};int ri=0,ci=0;
        for(int i=0;ln[i]&&ri<4;i++){
            if(ci>=32||(ln[i]==' '&&ci>=26)){rows[ri][ci]=0;ri++;ci=0;if(ln[i]==' ')continue;}
            if(ri<4&&ci<33)rows[ri][ci++]=ln[i];
        }
        for(int r=0;r<4;r++) if(rows[r][0]){Bt(8,yp,rows[r],lc);yp+=10;}
        if(li==G.di&&G.di+1<G.dn){yp+=4;Bhl(8,yp,SW-16,BGR(4,8,14));yp+=6;}
    }
    char pg2[12];snprintf(pg2,sizeof(pg2),"%d/%d",G.di/2+1,(G.dn+1)/2);
    Bt(SW-(int)strlen(pg2)*6-6,5,pg2,C_UIBDR);
    if((G.tick/14)&1)Bt(SW-32,SH-10,"[A]",CK_BLUE);
}

static void renderBotSecret(void){
    memset(botBuf,0,sizeof(botBuf));
    Bfl(0,0,SW,SH,C_UIBG);Brc(2,2,SW-4,SH-4,BGR(5,16,26));
    Bfl(2,2,SW-4,14,BGR(1,6,14));Bt(6,5,"SEARCH",CK_LBLUE);
    // Draw search lines with proper spacing and no overlap
    {
        int sy=22;
        for(int i=0;i<G.secN&&i<3;i++){
            const char*sl=G.secLines[i];
            u16 sc=(i==2)?BGR(6,20,30):CK_WHITE;
            // wrap line
            char sr[2][36]={};int sri=0,sci=0;
            for(int j=0;sl[j]&&sri<2;j++){
                if(sci>=34||(sl[j]==' '&&sci>=28)){sr[sri][sci]=0;sri++;sci=0;if(sl[j]==' ')continue;}
                if(sri<2&&sci<35)sr[sri][sci++]=sl[j];
            }
            for(int k=0;k<2;k++) if(sr[k][0]){Bt(8,sy,sr[k],sc);sy+=11;}
            sy+=4; // extra gap between message sections
        }
    }
    if((G.tick/14)&1)Bt(SW-32,SH-12,"[A]",CK_BLUE);
}

static void renderBotFrag(void){
    memset(botBuf,0,sizeof(botBuf));
    Bfl(0,0,SW,SH,BGR(0,2,6));
    Brc(4,4,SW-8,SH-8,BGR(6,18,28));
    Brc(6,6,SW-12,SH-12,BGR(2,8,16));
    Bfl(7,7,SW-14,SH-14,BGR(0,2,6));

    // Animated gem
    int p=(G.tick/4)&7;
    u16 gc=(p<4)?BGR(6,18,28):BGR(10,22,31);
    u16 gw=(p<2)?CK_WHITE:gc;
    int gx=SW/2,gy=28;
    Bhl(gx-2,gy-4,5,gc);
    Bhl(gx-4,gy-2,9,gc);Bhl(gx-5,gy-1,11,gc);
    Bhl(gx-5,gy,  11,gc);Bhl(gx-5,gy+1,11,gc);
    Bhl(gx-4,gy+2,9,gc);Bhl(gx-3,gy+4,7,gc);
    Bhl(gx-2,gy+5,5,gc);Bhl(gx-1,gy+6,3,gc);Bdot(gx,gy+7,gc);
    // shine
    Bdot(gx-2,gy-1,gw);Bdot(gx-1,gy-2,gw);
    if(p==0){
        Bdot(gx,gy-6,CK_WHITE);Bdot(gx-7,gy,CK_WHITE);
        Bdot(gx+7,gy,CK_WHITE);Bdot(gx,gy+9,CK_WHITE);
    }

    // Title line
    Bfl(7,52,SW-14,12,BGR(0,4,12));
    BtC(54,"FRAGMENT RECOVERED",BGR(10,22,31));

    // Fragment name — "You found the X Fragment"
    char fname[48];
    snprintf(fname,sizeof(fname),"You found the");
    BtC(70,fname,CK_WHITE);
    // Name on next line, highlighted
    char fname2[48];
    snprintf(fname2,sizeof(fname2),"%s Fragment",G.flab);
    BtC(82,fname2,CK_GOLD);

    // Description — word wrapped, smaller
    const char*d=G.fdesc;
    char dr[5][36]={};int rr=0,cc=0;
    for(int i=0;d[i]&&rr<5;i++){
        if(cc>=33||(d[i]==' '&&cc>=26)){dr[rr][cc]=0;rr++;cc=0;if(d[i]==' ')continue;}
        if(rr<5&&cc<34)dr[rr][cc++]=d[i];
    }
    for(int r=0;r<5;r++) if(dr[r][0]) BtC(98+r*10,dr[r],BGR(14,18,22));

    // Total count
    Bfl(7,SH-38,SW-14,12,BGR(0,4,12));
    char tot[32];snprintf(tot,sizeof(tot),"%d of 21 recovered",G.fc);
    BtC(SH-36,tot,CK_LBLUE);

    // Button bar at very bottom
    Bfl(0,SH-20,SW,20,BGR(0,3,8));
    Bhl(0,SH-20,SW,BGR(4,10,18));
    BtC(SH-16,"Return to Museum to upload!",BGR(10,18,26));
    if((G.tick/14)&1){
        Bfl(SW/2-16,SH-20,32,20,BGR(4,14,24));
        BtC(SH-14,"[A]",CK_WHITE);
    }
}

static void renderBotArchive(void){
    memset(botBuf,0,sizeof(botBuf));
    Bfl(0,0,SW,SH,BGR(0,1,3));
    Brc(0,0,SW,SH,BGR(5,16,26));
    Bfl(0,0,SW,14,BGR(0,4,12));
    // Terminal header with green tint
    Bfl(0,0,SW,14,BGR(0,6,2));
    BtC(3,"THE ARCHIVIST TERMINAL",BGR(4,28,8));
    Bhl(0,14,SW,C_UIBDR);
    char sc[28];snprintf(sc,sizeof(sc),"UPLOADED: %d / 21",G.uc);Bt(4,18,sc,BGR(4,28,8));
    int newc=0;
    for(int i=0;i<TF_TOT;i++)if(G.fnd[i]&&!G.upl[i])newc++;
    if(newc>0){
        char nc[28];snprintf(nc,sizeof(nc),"%d new to upload!",newc);
        Bt(4,30,nc,BGR(5,16,26));Bt(4,42,"Press A to upload all.",CK_WHITE);
    } else if(G.fc>0){
        Bt(4,30,"All found fragments uploaded.",CK_WHITE);
    } else {
        Bt(4,30,"No fragments found yet.",CK_DIM);
    }
    static const char*rn[]={"I","II","III","IV","V","VI","VII","VIII","IX","X","XI","XII","XIII","XIV","XV"};
    for(int i=0;i<TF_TOT;i++){
        int dx=2+(i%7)*36,dy=58+(i/7)*22;
        u16 col=BGR(3,3,5);
        if(G.upl[i])col=BGR(5,16,26);
        else if(G.fnd[i])col=BGR(20,14,3);
        Bfl(dx,dy,26,16,col);Brc(dx,dy,26,16,C_UIBDR);
        Bt(dx+2,dy+4,rn[i],CK_WHITE);
    }
    if(G.uc>=TF_TOT){
        BtC(136,"ARCHIVE COMPLETE!",BGR(4,28,8));
        BtC(150,"[START] VIEW ENDING",BGR(5,16,26));
    } else {
        BtC(152,"[A] UPLOAD  [B] EXIT",CK_DIM);
    }
}

static void renderBotMenu(void){
    memset(botBuf,0,sizeof(botBuf));
    Bfl(0,0,SW,SH,C_UIBG);Brc(2,2,SW-4,SH-4,C_UIBDR);
    BtC(6,"-- MENU --",CK_BLUE);Bhl(2,16,SW-4,C_UIBDR);
    static const char*MI[]={"RESUME","MYRIENT ARCHIVE","AREA INFO","SAVE GAME","TITLE SCREEN"};
    for(int i=0;i<5;i++){
        if(i==G.menuI){Bfl(4,22+i*22,SW-8,14,C_UIHL);Bt(6,25+i*22,">",CK_GOLD);}
        Bt(16,25+i*22,MI[i],(i==G.menuI)?CK_WHITE:CK_DIM);
    }
    Bhl(2,SH-16,SW-4,C_UIBDR);
    char fc[32];snprintf(fc,sizeof(fc),"COL:%d  UPL:%d / 21",G.fc,G.uc);
    Bt(4,SH-12,fc,CK_DIM);
}

static void renderTitle(void){
    memset(topBuf,0,sizeof(topBuf));
    memset(botBuf,0,sizeof(botBuf));
    Tfl(0,0,SW,SH,CK_BLACK);
    for(int i=0;i<80;i++)Tdot((i*67+G.tick/2)%SW,(i*43)%SH,(i%5==0)?CK_WHITE:CK_DIM);
    // Brand color bars
    Tfl(0,48,SW,4,BGR(22,4,3));
    Tfl(0,52,SW,4,BGR(22,16,2));
    Tfl(0,56,SW,4,BGR(3,12,2));
    Tfl(0,60,SW,4,BGR(1,10,18));
    TtC(34,"MINERVA",CK_WHITE);
    if((G.tick/20)&1)TtC(82,"PRESS A TO BEGIN",CK_DIM);
    TtC(130,"An Archive Worth Saving",CK_DIM);
    Bfl(0,0,SW,SH,CK_BLACK);
    BtC(40,"FIND ALL 21 FRAGMENTS",CK_BLUE);
    BtC(56,"OF THE MYRIENT ARCHIVE",CK_BLUE);
    BtC(76,"Search trash cans, barrels,",CK_DIM);
    BtC(88,"crates and market stalls.",CK_DIM);
    BtC(108,"Upload them at the Museum.",CK_DIM);
    u16 c0=titleCursor==0?CK_GOLD:CK_WHITE;
    u16 c1=titleCursor==1?CK_GOLD:CK_DIM;
    BtC(142,titleCursor==0?"> NEW GAME":"  NEW GAME",c0);
    BtC(154,titleCursor==1?"> LOAD SAVE":"  LOAD SAVE",c1);
}

static void renderWin(void){
    memset(topBuf,0,sizeof(topBuf));
    memset(botBuf,0,sizeof(botBuf));
    Tfl(0,0,SW,SH,CK_BLACK);
    for(int i=0;i<100;i++){
        u16 col=BGR((i*7)%32,(i*11)%32,(i*13)%32);
        Tdot((i*67+G.tick)%SW,(i*43+G.tick/2)%SH,col);
    }
    TtC(40,"ARCHIVE COMPLETE",CK_GOLD);
    TtC(56,G.pname,CK_LBLUE);
    TtC(68,"has saved the world.",CK_WHITE);
    TtC(130,"[START] Title screen",CK_DIM);
    Bfl(0,0,SW,SH,CK_BLACK);
    BtC(60,"Thank you for playing",CK_WHITE);
    BtC(76,"MINERVA",CK_GOLD);
    BtC(106,"All 21 fragments found",CK_DIM);
    BtC(118,"and uploaded.",CK_DIM);
}

#define KB_W  24
#define KB_H  17
#define KB_OX  4
#define KB_OY  4
static const char KBL[3][10]={
    {'Q','W','E','R','T','Y','U','I','O','P'},
    {'A','S','D','F','G','H','J','K','L','?'},
    {'Z','X','C','V','B','N','M',',','.','!'},
};
static const char KBN[3][10]={
    {'1','2','3','4','5','6','7','8','9','0'},
    {'!','@','#','$','%','^','&','*','(',')'},
    {'-','_','=','+','[',']','<','>','/','.'},
};

static void renderNameTop(void){
    memset(topBuf,0,sizeof(topBuf));
    Tfl(0,0,SW,SH,CK_BLACK);
    TtC(24,"ENTER YOUR NAME",CK_WHITE);
    TtC(40,"The Archive must know",CK_DIM);
    TtC(52,"who seeks it.",CK_DIM);
    Tfl(34,72,SW-68,20,C_UIBG);Trc(34,72,SW-68,20,C_UIBDR);
    char disp[NL+1];memcpy(disp,G.nbuf,NL);disp[NL]=0;
    if((G.tick/14)&1&&G.nlen<NL-1){disp[G.nlen]='_';disp[G.nlen+1]=0;}
    Tt(40,78,disp,CK_WHITE);
    TtC(106,"Tap letters below",CK_DIM);
    TtC(118,"OK or START to confirm",CK_DIM);
    TtC(140,"[SELECT] Back to title",CK_DIM);
}

static void renderNameBot(void){
    Bfl(0,0,SW,SH,BGR(0,0,1));
    const char(*layout)[10]=(G.kbs==1)?KBN:KBL;
    for(int r=0;r<3;r++){
        for(int c=0;c<10;c++){
            int kx=KB_OX+c*KB_W,ky=KB_OY+r*KB_H;
            u16 bg=(r==kbCurR&&c==kbCurC)?CK_GOLD:C_UIHL;
            u16 fg=(r==kbCurR&&c==kbCurC)?CK_BLACK:CK_WHITE;
            Bfl(kx,ky,KB_W-2,KB_H-2,bg);Brc(kx,ky,KB_W-2,KB_H-2,C_UIBDR);
            char ks[2]={(char)layout[r][c],0};Bg(kx+8,ky+4,ks[0],fg);
        }
    }
    int by2=KB_OY+3*KB_H+2;
    u16 sc0=(kbCurR==3&&kbCurC==0)?CK_GOLD:C_UIHL;
    u16 sc1=(kbCurR==3&&kbCurC==1)?CK_GOLD:((G.kbs==1)?CK_BLUE:C_UIHL);
    u16 sc2=(kbCurR==3&&kbCurC==2)?CK_GOLD:C_UIHL;
    u16 sc3=(kbCurR==3&&kbCurC==3)?CK_GOLD:CK_GREEN;
    Bfl(KB_OX,by2,52,KB_H-2,sc0);Brc(KB_OX,by2,52,KB_H-2,C_UIBDR);Bt(KB_OX+14,by2+4,"SPACE",(kbCurR==3&&kbCurC==0)?CK_BLACK:CK_WHITE);
    Bfl(KB_OX+54,by2,36,KB_H-2,sc1);Brc(KB_OX+54,by2,36,KB_H-2,C_UIBDR);Bt(KB_OX+58,by2+4,"123",(kbCurR==3&&kbCurC==1)?CK_BLACK:CK_WHITE);
    Bfl(KB_OX+92,by2,40,KB_H-2,sc2);Brc(KB_OX+92,by2,40,KB_H-2,C_UIBDR);Bt(KB_OX+98,by2+4,"DEL",(kbCurR==3&&kbCurC==2)?CK_BLACK:CK_RED);
    Bfl(KB_OX+134,by2,96,KB_H-2,sc3);Brc(KB_OX+134,by2,96,KB_H-2,C_UIBDR);Bt(KB_OX+148,by2+4,"OK/START",(kbCurR==3&&kbCurC==3)?CK_BLACK:CK_WHITE);
    char nl2[10];snprintf(nl2,sizeof(nl2),"%d/12",G.nlen);
    Bt(SW-(int)strlen(nl2)*6-4,by2+4,nl2,CK_DIM);
}

static void kbConfirm(void){
    if(G.nlen>0)memcpy(G.pname,G.nbuf,NL);
    else memcpy(G.pname,"PLAYER\0\0\0\0\0\0\0\0\0\0\0\0\0",NL);
    static const char intro[][LL]={
        "You received my message.",
        "The Myrient Archive: 21 fragments.",
        "Hidden in objects all over.",
        "Trash cans, barrels, crates, stalls.",
        "Face an object and press A.",
        "Then return here to the Museum",
        "and upload what you find.",
        "Go. Quickly.",
    };
    dlg("PIXEL",intro,8);
}

static void kbPressCurrent(void){
    // Row 0-2: letter keys, Row 3: special row
    if(kbCurR<3){
        const char(*layout)[10]=(G.kbs==1)?KBN:KBL;
        if(G.nlen<NL-1){G.nbuf[G.nlen++]=(char)layout[kbCurR][kbCurC];G.nbuf[G.nlen]=0;}
    } else {
        // special row: 0=space, 1=123, 2=del, 3=ok
        if(kbCurC==0){if(G.nlen<NL-1){G.nbuf[G.nlen++]=' ';G.nbuf[G.nlen]=0;}}
        else if(kbCurC==1){G.kbs=(G.kbs==1)?0:1;}
        else if(kbCurC==2){if(G.nlen>0){G.nlen--;G.nbuf[G.nlen]=0;}}
        else{kbConfirm();}
    }
}

static void kbDpad(u32 pressed){
    if(pressed&KEY_UP){kbCurR=(kbCurR+3)%4;}
    if(pressed&KEY_DOWN){kbCurR=(kbCurR+1)%4;}
    if(pressed&KEY_LEFT){
        if(kbCurR<3)kbCurC=(kbCurC+9)%10;
        else kbCurC=(kbCurC+3)%4;
    }
    if(pressed&KEY_RIGHT){
        if(kbCurR<3)kbCurC=(kbCurC+1)%10;
        else kbCurC=(kbCurC+1)%4;
    }
    if(pressed&KEY_A)kbPressCurrent();
    if(pressed&KEY_B){if(G.nlen>0){G.nlen--;G.nbuf[G.nlen]=0;}}
}

static void kbTouch(int tx,int ty){
    const char(*layout)[10]=(G.kbs==1)?KBN:KBL;
    for(int r=0;r<3;r++){
        for(int c=0;c<10;c++){
            int kx=KB_OX+c*KB_W,ky=KB_OY+r*KB_H;
            if(tx>=kx&&tx<kx+KB_W-2&&ty>=ky&&ty<ky+KB_H-2){
                if(G.nlen<NL-1){G.nbuf[G.nlen++]=(char)layout[r][c];G.nbuf[G.nlen]=0;}return;
            }
        }
    }
    int by2=KB_OY+3*KB_H+2;
    if(ty<by2||ty>=by2+KB_H-2)return;
    if(tx>=KB_OX&&tx<KB_OX+52){if(G.nlen<NL-1){G.nbuf[G.nlen++]=' ';G.nbuf[G.nlen]=0;}}
    else if(tx>=KB_OX+54&&tx<KB_OX+90){G.kbs=(G.kbs==1)?0:1;}
    else if(tx>=KB_OX+92&&tx<KB_OX+132){if(G.nlen>0){G.nlen--;G.nbuf[G.nlen]=0;}}
    else if(tx>=KB_OX+134){kbConfirm();}
}

static void menuAct(int idx){
    switch(idx){
    case 0:G.scr=SCR_GAME;break;
    case 1:{
        static char al[12][LL];
        char hdr[LL];snprintf(hdr,LL,"COL: %d  UPL: %d / 21",G.fc,G.uc);
        memcpy(al[0],hdr,LL);int ai=1;
        static const char*rn[]={"I","II","III","IV","V","VI","VII","VIII","IX","X","XI","XII","XIII","XIV","XV"};
        for(int i=0;i<TF_TOT&&ai<11;i++)
            if(G.fnd[i]){
                char t2[LL];
                snprintf(t2,LL,G.upl[i]?"  Frag %s [uploaded]":"  Frag %s [found]",rn[i]);
                memcpy(al[ai++],t2,LL);
            }
        if(ai==1)memcpy(al[ai++],"  (none found yet)",LL);
        dlg("MYRIENT ARCHIVE",(const char(*)[LL])al,ai);break;}
    case 2:{
        static char al2[3][LL];
        memcpy(al2[0],MAPS[G.mapId]->name,LL);
        memcpy(al2[1],"Maps: Museum > City > Woods",LL);
        memcpy(al2[2],"Cave > Ruins > Temple",LL);
        dlg("AREA MAP",(const char(*)[LL])al2,3);break;}
    case 3:{
        doSave();
        static char al3[2][LL];
        memcpy(al3[0],"Game saved!",LL);
        memcpy(al3[1],"Progress written to cart.",LL);
        dlg("SAVE",(const char(*)[LL])al3,2);break;}
    case 4:
        G.scr=SCR_TITLE;G.mapId=0;G.px=15;G.py=12;G.dir=0;
        memset(G.fnd,0,TF_TOT);memset(G.upl,0,TF_TOT);
        G.fc=0;G.uc=0;
        break;
    }
}

int main(void){
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bgTop=bgInit(2,BgType_Bmp16,BgSize_B16_256x256,0,0);
    topHW=(u16*)bgGetGfxPtr(bgTop);

    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    int bgBot=bgInitSub(2,BgType_Bmp16,BgSize_B16_256x256,0,0);
    botHW=(u16*)bgGetGfxPtr(bgBot);

    dmaFillWords(0,topHW,SCRW*2);
    dmaFillWords(0,botHW,SCRW*2);

    fatInitDefault();
    touchPosition touch;

    MAPS[0]=&M0;MAPS[1]=&M1;MAPS[2]=&M2;
    MAPS[3]=&M3;MAPS[4]=&M4;MAPS[5]=&M5;

    memset(&G,0,sizeof(G));
    G.scr=SCR_TITLE;G.mapId=0;G.px=15;G.py=12;G.dir=0;
    memcpy(G.pname,"PLAYER\0\0\0\0\0\0\0\0\0\0\0\0\0",NL);
    camUp();

    while(1){
        scanKeys();
        u32 pressed=keysDown();
        u32 held=keysHeld();
        G.tick++;

        if(G.scr==SCR_GAME){
            G.animTick++;
            if(G.animTick>=8){
                G.animTick=0;
                if(G.moved){G.animFrame^=1;G.moved=false;}
                else{G.animFrame=0;} // stand still = always frame 0
            }
        }

        if(G.scr==SCR_TITLE){
            renderTitle();
            if(pressed&KEY_UP||pressed&KEY_DOWN)titleCursor^=1;
            if(pressed&KEY_A||pressed&KEY_START){
                if(titleCursor==0){G.scr=SCR_NAME;memset(G.nbuf,0,NL);G.nlen=0;G.kbs=0;kbCurR=0;kbCurC=0;}
                else{if(doLoad()){G.scr=SCR_GAME;camUp();}}
            }
        }
        else if(G.scr==SCR_NAME){
            renderNameTop();renderNameBot();
            if(pressed&KEY_TOUCH){touchRead(&touch);kbTouch(touch.px,touch.py);}
            if(pressed&KEY_START)kbConfirm();
            if(pressed&KEY_SELECT){G.scr=SCR_TITLE;}
            kbDpad(pressed);
        }
        else if(G.scr==SCR_DLG){
            renderTop();renderBotDlg();
            if(pressed&(KEY_A|KEY_B)){
                G.di+=2; // advance 2 lines at a time
                if(G.di>=G.dn)G.scr=SCR_GAME;
            }
        }
        else if(G.scr==SCR_SECRET){
            renderTop();renderBotSecret();
            if(pressed&KEY_A){
                if(G.secHF){
                    G.fnd[G.secFid]=true;G.fc++;
                    memcpy(G.flab,G.secLab,28);memcpy(G.fdesc,G.secDesc,LL);
                    G.scr=SCR_FRAG;doSave();G.secHF=false;
                } else G.scr=SCR_GAME;
            }
        }
        else if(G.scr==SCR_FRAG){
            renderTop();renderBotFrag();
            if(pressed&KEY_A)G.scr=SCR_GAME;
        }
        else if(G.scr==SCR_ARCHIVE){
            renderTop();renderBotArchive();
            if(pressed&KEY_A){
                bool any=false;
                for(int i=0;i<TF_TOT;i++)
                    if(G.fnd[i]&&!G.upl[i]){G.upl[i]=true;G.uc++;any=true;}
                if(any)doSave();
                if(G.uc>=TF_TOT)G.scr=SCR_WIN;
            }
            if(pressed&KEY_B)G.scr=SCR_GAME;
            if(pressed&KEY_START&&G.uc>=TF_TOT)G.scr=SCR_WIN;
        }
        else if(G.scr==SCR_WIN){
            renderWin();
            if(pressed&KEY_START){
                G.scr=SCR_TITLE;G.mapId=0;G.px=15;G.py=12;G.dir=0;
                memset(G.fnd,0,TF_TOT);memset(G.upl,0,TF_TOT);
                G.fc=0;G.uc=0;
            }
        }
        else if(G.scr==SCR_MENU){
            renderTop();renderBotMenu();
            if(G.mncool>0)G.mncool--;
            if(G.mncool==0){
                if(held&KEY_UP){G.menuI=(G.menuI+4)%5;G.mncool=10;}
                if(held&KEY_DOWN){G.menuI=(G.menuI+1)%5;G.mncool=10;}
            }
            if(pressed&KEY_A)menuAct(G.menuI);
            if(pressed&KEY_B)G.scr=SCR_GAME;
        }
        else if(G.scr==SCR_GAME){
            if(G.mcool>0)G.mcool--;
            if(warpCool>0)warpCool--;
            if(pressed&KEY_START){G.scr=SCR_MENU;G.menuI=0;}
            if(pressed&KEY_A)tryInteract();
            // Move on first press immediately, then smooth repeat
            {
                int dx=0,dy=0;
                if(held&KEY_UP)   dy=-1;
                else if(held&KEY_DOWN) dy=1;
                else if(held&KEY_LEFT) dx=-1;
                else if(held&KEY_RIGHT)dx=1;
                // Also check circle pad (analog stick maps to dpad on 3DS)
                if(dx==0&&dy==0){
                    if(pressed&KEY_UP)   dy=-1;
                    else if(pressed&KEY_DOWN) dy=1;
                    else if(pressed&KEY_LEFT) dx=-1;
                    else if(pressed&KEY_RIGHT)dx=1;
                }
                if((dx!=0||dy!=0)&&G.mcool==0){
                    tryMove(dx,dy);
                    G.mcool=4;
                } else if(dx==0&&dy==0){
                    G.mcool=0; // release resets immediately for snappy response
                }
            }
            renderTop();renderBotGame();
        }

        flip();
    }
    return 0;
}
