#pragma once
#include <nds.h>
extern const u16 asSkin[40960];
extern const u16 asMuscle[40960];
extern const u16 asBone[40960];
struct P2{s32 x,y;};struct LimbD{s32 x,y,rot,dm;float brk,mass,dens;u8 ax,ay,aw,ah;s32 bx,by;int n,pad;P2 p[8];};extern const LimbD LIMB[17];struct JointD{u8 child,parent;P2 a,b;s32 lo,hi;float brk;};extern const JointD JNT[16];struct BreakD{u8 limb,other,n;P2 p[4];};extern const BreakD BRK[32];
#define L_HEAD 10
#define L_NECK 9
#define L_CHEST 8
#define L_WAIST 6
#define L_ABDOMEN 7
#define L_FOREARML 1
#define L_FOREARMR 4
#define L_BICEPL 2
#define L_BICEPR 5
#define L_HANDL 0
#define L_HANDR 3
extern const u16 asRoom[49152];
extern const u8 asTools[32768];
extern const u16 asToolsPal[256];
struct SprD{u8 x,y,w,h;s16 px,py;};enum{S_Hand,S_RopeMiddle,S_Razor,S_Knife,S_Scalpel,S_ChainsawBody,S_ChainsawBar,S_Sword,S_Spike,S_StapleGun,S_StapleGunHandle,S_SyringeBody,S_SyringePlunger,S_PaintBrushSmall,S_PaintBrush,S_PaintRoller,S_Sponge,S_SprayCan,S_Nail01,S_Nail02,S_Nail03,S_ShellCasingsPistol,S_ShellCasingsAK47,S_ShellCasingsShotgun,S_Staple,S_BrainMatter01,S_BrainMatter02,S_BrainMatter03,S_BrainMatter04,S_HealthBarHeart,S_RollerBristlesPaint,S_BristlesPaint,S_SmallBristlesPaint,S_N};extern const SprD SPR[S_N];
extern const u8 asFx[4096];
enum{X_Soft,X_Disc,X_Ring,X_Puff1,X_Puff2,X_Puff3,X_Drop,X_White,X_CrossPistol,X_CrossShotgun,X_CrossAK,X_N};extern const SprD FXS[X_N];
extern const u8 asMask[32821];
struct MaskD{u32 off;u8 w,h,px,py;};enum{M_SplatSmall01,M_SplatSmall02,M_SplatSmall03,M_SplatterSmallSpray01,M_SplatterSmallSpray02,M_SplatterSmallSpray03,M_SplatterSmallSpray04,M_SplatterSmallSpray05,M_SplatterSmallSpray06,M_SplatterLargeSpray01,M_SplatterLargeSpray02,M_SplatterLargeSpray03,M_SplatterLargeSpray04,M_SplatterLargeSpray05,M_SplatterLargeSpray06,M_SplatterDirSprayMed01,M_SplatterDirSprayMed02,M_SplatterDirSprayMed03,M_SplatterDirSprayMed04,M_SplatterFineSpraySmall01,M_SplatterFineSpraySmall02,M_SplatterFineSpraySmall03,M_SplatterFineSpraySmall04,M_SplatterFineSpraySmall05,M_SplatterFineSpraySmall06,M_SplatterMedSpray05,M_SplatterMedSpray06,M_SprayPaintBrushes01,M_SprayPaintBrushes03,M_BrainMatter01,M_N};extern const MaskD MSK[M_N];
extern const u8 asFont[6523];
struct GlyD{u16 off;u8 w,h;s8 top;u8 adv;};extern const GlyD GLY[256];
extern const u8 asGrid00[49152];
extern const u8 asGrid01[49152];
extern const u8 asTitle0[49152];
extern const u8 asPause00[49152];
extern const u8 asPause01[49152];
extern const u8 asGrid10[49152];
extern const u8 asGrid11[49152];
extern const u8 asTitle1[49152];
extern const u8 asPause10[49152];
extern const u8 asPause11[49152];
extern const u8 asIco[20480];
extern const u16 asUiPal[256];
#define UI_SW 240
#define UI_WHITE 248
#define UI_BLACK 249
#define UI_GREY 250
extern const u8 asLogo[49152];
extern const u8 asHeart[408];
extern const u16 asTopPal[256];
extern "C"{extern const u8 asSound[];}struct SndD{u32 off,len;u16 rate;u8 vol,loop;};enum{SND_Pistol,SND_Shotgun,SND_AK,SND_Impact1,SND_Impact2,SND_Impact3,SND_Sharp1,SND_Sharp2,SND_Sharp3,SND_Thud1,SND_Thud2,SND_Thud3,SND_Break1,SND_Break2,SND_Break3,SND_Bone1,SND_Bone2,SND_Bone3,SND_Bone4,SND_Squish1,SND_Squish2,SND_Squish3,SND_Squish4,SND_Dull1,SND_Dull2,SND_Dull3,SND_Death,SND_Shell1,SND_Shell2,SND_Shell3,SND_ShellSG,SND_StapleGun,SND_Staple1,SND_Staple2,SND_Hammer1,SND_Hammer2,SND_Hammer3,SND_Swing,SND_SwordHit,SND_SawOn,SND_SawIdle,SND_SawRev,SND_SawOff,SND_Shave1,SND_Shave2,SND_Spray,SND_Shake1,SND_Shake2,SND_Click,SND_Wind,SND_N};extern const SndD SNDS[SND_N];
