#pragma once
#include <nds.h>
extern const u16 asSkin[36864];
extern const u16 asMuscle[36864];
extern const u16 asBone[36864];
extern const u8 FACEM[2745];
#define HEAD_TSq 98304
#define FACE_X0 0.00000f
#define FACE_Y0 0.00000f
#define FACE_W 43.20000f
#define FACE_H 59.32800f
struct P2f{float x,y;};static const P2f FACEO[40]={{0.92667f,0.50000f},{0.92800f,0.45064f},{0.92798f,0.39874f},{0.92768f,0.34132f},{0.92878f,0.27316f},{0.91719f,0.19622f},{0.86835f,0.13084f},{0.79661f,0.07612f},{0.70601f,0.03832f},{0.60481f,0.01814f},{0.50000f,0.01214f},{0.39519f,0.01814f},{0.29502f,0.04063f},{0.20945f,0.08477f},{0.14145f,0.14066f},{0.09224f,0.20308f},{0.08201f,0.27887f},{0.08123f,0.34463f},{0.08154f,0.40099f},{0.08188f,0.45178f},{0.08000f,0.50000f},{0.08188f,0.54822f},{0.08154f,0.59901f},{0.10202f,0.64766f},{0.12516f,0.69831f},{0.15587f,0.75058f},{0.19827f,0.80240f},{0.25031f,0.85684f},{0.31665f,0.91089f},{0.39832f,0.96747f},{0.50000f,0.98301f},{0.60273f,0.97227f},{0.69056f,0.92705f},{0.76331f,0.87630f},{0.82524f,0.82596f},{0.86770f,0.76774f},{0.89912f,0.71115f},{0.92768f,0.65868f},{0.92798f,0.60126f},{0.92800f,0.54936f}};
struct P2{s32 x,y;};struct LimbD{s32 x,y,rot,dm;float brk,mass,dens;u8 ax,ay,aw,ah;s32 bx,by;int n,pad;P2 p[8];};extern const LimbD LIMB0[17];struct JointD{u8 child,parent;P2 a,b;s32 lo,hi;float brk;};extern const JointD JNT[16];struct BreakD{u8 limb,other,n;P2 p[4];};extern const BreakD BRK[32];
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
#define L_THIGHL 13
#define L_THIGHR 16
#define L_CALFL 12
#define L_CALFR 15
#define L_FOOTL 11
#define L_FOOTR 14
extern const u16 asRoom[49152];
extern const u8 asTools[24576];
extern const u16 asToolsPal[256];
extern "C"{extern const u8 asRooms[];}
extern const u8 asPage[122880];
extern const u16 asPagePal[7680];
#define NPAGE 30
#define BUB_PG 19
#define BUB_N 24
struct SprD{u8 x,y,w,h;s16 px,py;u8 pg;};enum{S_Hand,S_RopeMiddle,S_Razor,S_Knife,S_Scalpel,S_ChainsawBody,S_ChainsawBar,S_Sword,S_Spike,S_StapleGun,S_StapleGunHandle,S_SyringeBody,S_SyringePlunger,S_PaintBrushSmall,S_PaintBrush,S_PaintRoller,S_Sponge,S_SprayCan,S_Nail01,S_Nail02,S_Nail03,S_ShellCasingsPistol,S_ShellCasingsAK47,S_ShellCasingsShotgun,S_Staple,S_BrainMatter01,S_BrainMatter02,S_BrainMatter03,S_BrainMatter04,S_HealthBarHeart,S_RollerBristlesPaint,S_BristlesPaint,S_SmallBristlesPaint,S_Hammer,S_Torch,S_Acid,S_Grenade,S_Crossbow,S_Bolt,S_Paddle,S_Bandage,S_Needle,S_Flame,S_Wrench,S_Crowbar,S_HandSaw,S_Fork,S_Spoon,S_Feather,S_TKnife,S_Hose,S_RCBomb,S_Rocket,S_TrapOpen,S_TrapShut,S_Orb,S_Trash,S_Guts,S_Liver,S_Stomach,S_Lung,S_Kidney,S_Eye,S_Flap,S_Peeler,S_HairS,S_HairLB,S_HairLF,S_HairP,S_DogBody,S_DogHead,S_DogHeadO,S_DogLegF,S_DogLegB,S_DogTail,S_CrowBody,S_CrowWing,S_Piranha,S_Parasite,S_Gut,S_Stub,S_Mince,S_Shard1,S_Shard2,S_VPin,S_Button,S_Chain,S_Harpoon,S_Ball,S_DroneGun,S_SawDisc,S_SawBox,S_Glue,S_Winch,S_Press,S_Turret,S_TurretGun,S_Whistle,S_CannonBarrel,S_CannonWheel,S_CannonBase,S_Grinder,S_GrindRoll,S_GuillBlade,S_Beam,S_Lunette,S_SteamBody,S_SteamDrum,S_Drone,S_FanFrame,S_FanBlade,S_FanGrill,S_Magnet,S_Target,S_Axe,S_Drill,S_ChairT,S_ChairB,S_MoundL,S_MoundR,S_Shovel,S_Hook,S_Helmet,S_Lever,S_LeverArm,S_Clod,S_Goal,S_NetPole,S_BowlPin,S_BtnGo,S_Snowman,S_SantaHat,S_Nitro,S_N};extern const SprD SPR[S_N];
extern const u16 SPRK[S_N];
extern const u8 asFx[8192];
enum{X_Soft,X_Disc,X_Ring,X_Puff1,X_Puff2,X_Puff3,X_Drop,X_White,X_CrossPistol,X_CrossShotgun,X_CrossAK,X_Glyph,X_N};extern const SprD FXS[X_N];
#define M_GLYPH 31
extern const u8 asMask[76181];
struct MaskD{u32 off;u8 w,h,px,py;};enum{M_SplatSmall01,M_SplatSmall02,M_SplatSmall03,M_SplatterSmallSpray01,M_SplatterSmallSpray02,M_SplatterSmallSpray03,M_SplatterSmallSpray04,M_SplatterSmallSpray05,M_SplatterSmallSpray06,M_SplatterLargeSpray01,M_SplatterLargeSpray02,M_SplatterLargeSpray03,M_SplatterLargeSpray04,M_SplatterLargeSpray05,M_SplatterLargeSpray06,M_SplatterDirSprayMed01,M_SplatterDirSprayMed02,M_SplatterDirSprayMed03,M_SplatterDirSprayMed04,M_SplatterFineSpraySmall01,M_SplatterFineSpraySmall02,M_SplatterFineSpraySmall03,M_SplatterFineSpraySmall04,M_SplatterFineSpraySmall05,M_SplatterFineSpraySmall06,M_SplatterMedSpray05,M_SplatterMedSpray06,M_SprayPaintBrushes01,M_SprayPaintBrushes03,M_BrainMatter01,M_Soft,M_Gl0,M_Gl1,M_Gl2,M_Gl3,M_Gl4,M_Gl5,M_Gl6,M_Gl7,M_Gl8,M_Gl9,M_Gl10,M_Gl11,M_Gl12,M_Gl13,M_Gl14,M_Gl15,M_Gl16,M_Gl17,M_Gl18,M_Gl19,M_Gl20,M_Gl21,M_Gl22,M_Gl23,M_Gl24,M_Gl25,M_Gl26,M_Gl27,M_Gl28,M_Gl29,M_Gl30,M_Gl31,M_Gl32,M_Gl33,M_Gl34,M_Gl35,M_Gl36,M_Gl37,M_Gl38,M_N};extern const MaskD MSK[M_N];
extern const u8 asFont[27241];
struct GlyD{u16 off;u8 w,h;s8 top;u8 adv;};extern const GlyD GLY[3][256];
extern const u8 asIco[68992];
extern const u16 asUiPal[256];
#define UI_SW 64
#define UI_WHITE 8
#define UI_BLACK 6
#define UI_GREY 74
extern const u8 asLogo[49152];
extern const u8 asHeart[408];
extern const u16 asTopPal[256];
extern "C"{extern const u8 asSound[];}struct SndD{u32 off,len;u16 rate;u8 vol,loop;};enum{SND_Pistol,SND_Shotgun,SND_AK,SND_Impact1,SND_Impact2,SND_Impact3,SND_Sharp1,SND_Sharp2,SND_Sharp3,SND_Thud1,SND_Thud2,SND_Thud3,SND_Break1,SND_Break2,SND_Break3,SND_Bone1,SND_Bone2,SND_Bone3,SND_Bone4,SND_Squish1,SND_Squish2,SND_Squish3,SND_Squish4,SND_Dull1,SND_Dull2,SND_Dull3,SND_Death,SND_Shell1,SND_Shell2,SND_Shell3,SND_ShellSG,SND_StapleGun,SND_Staple1,SND_Staple2,SND_Hammer1,SND_Hammer2,SND_Hammer3,SND_Swing,SND_SwordHit,SND_SawOn,SND_SawIdle,SND_SawRev,SND_SawOff,SND_Shave1,SND_Shave2,SND_Spray,SND_Shake1,SND_Shake2,SND_Click,SND_Wind,SND_Explosion,SND_Fire,SND_Water,SND_Sizzle,SND_Zap,SND_Beep,SND_Snap,SND_Magic,SND_Grunt1,SND_Grunt2,SND_Grunt3,SND_Scream1,SND_Scream2,SND_Whimper,SND_Laugh,SND_Choke,SND_Bark,SND_Growl,SND_Shatter,SND_Engine,SND_DrillL,SND_DroneL,SND_Caw,SND_Splash,SND_ChainS,SND_Thunk,SND_Grind,SND_Bells,SND_FGrunt1,SND_FGrunt2,SND_FScream1,SND_FScream2,SND_N};extern const SndD SNDS[SND_N];
