#define HEAD_TS 1.50000f
#define FACE_X0 0.00000f
#define FACE_Y0 0.00000f
#define FACE_W 56.25000f
#define FACE_H 77.25000f


#define NLIMB 17
#define BODY_TEX 256
#define BODY_PPU 187.50000f

#define NJOINT 16

#define NBREAK 32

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
enum {S_Hand,S_Pistol,S_Shotgun,S_AK47,S_Razor,S_Knife,S_Scalpel,S_ChainsawBody,S_ChainsawBar,S_Sword,S_Spike,S_StapleGun,S_StapleGunHandle,S_SyringeBody,S_SyringePlunger,S_PaintBrushSmall,S_PaintBrush,S_PaintRoller,S_Sponge,S_SprayCan,S_Nail01,S_Nail02,S_Nail03,S_ShellCasingsPistol,S_ShellCasingsAK47,S_ShellCasingsShotgun,S_Staple,S_BrainMatter01,S_BrainMatter02,S_BrainMatter03,S_BrainMatter04,S_RopeStart,S_RopeMiddle,S_RopeEnd,S_HealthBarHeart,S_ChainsawChain,S_Hammer,S_Torch,S_Acid,S_Grenade,S_Crossbow,S_Bolt,S_Paddle,S_Bandage,S_Needle,S_Flame,S_PFace,S_PShirt,S_PRoom,S_PCam,S_PHead,S_Wrench,S_Crowbar,S_HandSaw,S_Fork,S_Spoon,S_Feather,S_TKnife,S_Hose,S_RCBomb,S_RPG,S_Rocket,S_TrapOpen,S_TrapShut,S_Orb,S_StencilIc,S_Trash,S_Guts,S_Liver,S_Stomach,S_Lung,S_Kidney,S_Eye,S_Flap,S_Peeler,S_HairS,S_HairLB,S_HairLF,S_HairP,S_PHair,S_PSkin,S_PPose,S_PSave,S_PLoad,S_DogBody,S_DogHead,S_DogHeadO,S_DogLegF,S_DogLegB,S_DogTail,S_CrowBody,S_CrowWing,S_Piranha,S_Parasite,S_SawDisc,S_SawBox,S_Press,S_Turret,S_TurretGun,S_CannonBarrel,S_CannonWheel,S_CannonBase,S_Ball,S_Grinder,S_GrindRoll,S_GuillBlade,S_Beam,S_Lunette,S_SteamDrum,S_SteamBody,S_Harpoon,S_Chain,S_Winch,S_Axe,S_Drone,S_DroneGun,S_Magnet,S_Glue,S_Drill,S_Nitro,S_FanFrame,S_FanGrill,S_FanBlade,S_Snowman,S_SantaHat,S_Shard1,S_Shard2,S_Mince,S_Gut,S_Stub,S_Target,S_Whistle,S_Button,S_VPin,S_IcDogs,S_IcPool,S_IcWalls,S_IcTurret,S_IcCannon,S_IcGrind,S_IcGuill,S_IcSteam,S_IcHarp,S_IcPend,S_IcDrone,S_IcFan,S_IcSaw,S_IcXmas,S_IcHat,S_IcBody,S_IcDoll,S_IcReplay,S_Hook,S_Helmet,S_Lever,S_LeverArm,S_Shovel,S_Clod,S_BowlPin,S_Goal,S_NetPole,S_ChairT,S_ChairB,S_MoundL,S_MoundR,S_BtnGo,S_IcHook,S_IcChair,S_IcShovel,S_IcParts,S_IcUndo,S_IcAlbum,S_IcSport,S_IcCup,S_IcDomino,S_IcWheel,S_IcSwap,S_SplatSmall01,S_SplatTiny01,S_SplatSmall02,S_SplatTiny02,S_SplatSmall03,S_SplatTiny03,S_SplatterSmallSpray01,S_SplatterLargeSpray01,S_SplatterFineSpraySmall01,S_SprayPaintBrushes01,S_SplatterSmallSpray02,S_SplatterLargeSpray02,S_SplatterFineSpraySmall02,S_SprayPaintBrushes02,S_SplatterSmallSpray03,S_SplatterLargeSpray03,S_SplatterFineSpraySmall03,S_SprayPaintBrushes03,S_SplatterSmallSpray04,S_SplatterLargeSpray04,S_SplatterFineSpraySmall04,S_SprayPaintBrushes04,S_SplatterSmallSpray05,S_SplatterLargeSpray05,S_SplatterFineSpraySmall05,S_SprayPaintBrushes05,S_SplatterSmallSpray06,S_SplatterLargeSpray06,S_SplatterFineSpraySmall06,S_SprayPaintBrushes06,S_SplatterMedSpray05,S_SplatterMedSpray06,S_SplatterDirSprayMed01,S_SplatterDirSprayMed02,S_SplatterDirSprayMed03,S_SplatterDirSprayMed04,S_SplatterFineSparse,S_BloodSplatterHorizontal0,S_BloodSplatterHorizontal2,S_BloodSplatterHorizontal4,S_StencilSmallRound,S_Droplet,S_Puff01,S_Puff02,S_Puff03,S_SwordStroke,S_KnifeStroke,S_KnifeBloodStroke,S_KnifeStabSmearStroke,S_JointBreakStroke,S_RazorStroke,S_RazorBloodStroke,S_PaintSmallStroke,S_PaintMedStroke,S_PaintRollerStroke,S_SpongeStroke,S_GauzeStroke,S_BristlesPaint,S_SmallBristlesPaint,S_RollerBristlesPaint,S_SyringeLiquid,S_SoftDot,S_Disc,S_Ring,S_White,S_Concrete,S_Line,S_IcHand,S_IcRope,S_IcPistol,S_IcRazor,S_IcKnife,S_IcChainsaw,S_IcSword,S_IcSpike,S_IcStaple,S_IcAdrenaline,S_IcAnesthetic,S_IcBrush,S_IcSpray,S_IcSponge,S_CrossPistol,S_CrossShotgun,S_CrossAK,S_IcCross,S_IcTick,S_IcOutline,S_UWhite,S_Round,S_COUNT};



#define ROOM_PPU 128.0f
#define LOGO_W 255
#define LOGO_H 228
enum {SND_Pistol,SND_Shotgun,SND_AK,SND_Impact1,SND_Impact2,SND_Impact3,SND_Sharp1,SND_Sharp2,SND_Sharp3,SND_Thud1,SND_Thud2,SND_Thud3,SND_Break1,SND_Break2,SND_Break3,SND_Bone1,SND_Bone2,SND_Bone3,SND_Bone4,SND_Squish1,SND_Squish2,SND_Squish3,SND_Squish4,SND_Dull1,SND_Dull2,SND_Dull3,SND_Death,SND_Shell1,SND_Shell2,SND_Shell3,SND_ShellSG,SND_StapleGun,SND_Staple1,SND_Staple2,SND_Hammer1,SND_Hammer2,SND_Hammer3,SND_Swing,SND_SwordHit,SND_SawOn,SND_SawIdle,SND_SawRev,SND_SawOff,SND_Shave1,SND_Shave2,SND_Spray,SND_Shake1,SND_Shake2,SND_Click,SND_Wind,SND_Explosion,SND_Fire,SND_Water,SND_Sizzle,SND_Zap,SND_Beep,SND_Snap,SND_Magic,SND_Grunt1,SND_Grunt2,SND_Grunt3,SND_Scream1,SND_Scream2,SND_Whimper,SND_Laugh,SND_Choke,SND_Bark,SND_Growl,SND_Shatter,SND_Engine,SND_DrillL,SND_DroneL,SND_Caw,SND_Splash,SND_ChainS,SND_Thunk,SND_Grind,SND_Bells,SND_FGrunt1,SND_FGrunt2,SND_FScream1,SND_FScream2,SND_COUNT};


extern const u8 FACEM[4582];
extern const V2f FACEO[40];
extern const LimbDef LIMBS[NLIMB];
extern const JointDef JOINTS[NJOINT];
extern const BreakDef BREAKS[NBREAK];
extern const SpriteDef SPRITES[S_COUNT];
extern const GlyphDef FONT0[256];
extern const GlyphDef FONT1[256];
extern const SoundDef SOUNDS[SND_COUNT];
