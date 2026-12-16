// two consoles in local wireless (DSWiFi): one packet per frame each way, the last one received wins
#include <dswifi9.h>
extern "C"{extern volatile u32 DBG[32];}extern u16 gFace[FACEW*FACEH];
#define NPK 208                                            // with the headers a reply must stay inside one of the two 256 byte buffers of the wireless chip
#define NID 0x54473258
static int nSt;static bool nHostF,nInit;alignas(4) static u8 nRx[NPK+4];static u16 nSum(const u8*d,int n){u32 a=1,b=n;for(int i=0;i<n;i++){a+=d[i];b+=a;}return (u16)(a*31+b);}static volatile int nLen;static volatile u32 nSeq;static u32 nSeen,nV;static int nT;
static void nGot(int base,int len){if(len>NPK+4)len=NPK+4;Wifi_RxRawReadPacket(base,len,nRx);nLen=len;nSeq++;}
static void nFromHost(Wifi_MPPacketType t,int base,int len){if(t==WIFI_MPTYPE_CMD&&len>0)nGot(base,len);}
static void nFromClient(Wifi_MPPacketType t,int,int base,int len){if(t==WIFI_MPTYPE_REPLY&&len>0)nGot(base,len);}
bool netHas(){return true;}bool netHost(){return nHostF;}
void netClose(){if(!nSt)return;nSt=0;Wifi_IdleMode();}
void netOpen(bool host){netClose();if(!nInit){if(!Wifi_InitDefault(INIT_ONLY|WIFI_LOCAL_ONLY|WIFI_DS_MODE_ONLY|WIFI_DISABLE_LED)){nSt=5;return;}nInit=true;}nHostF=host;nT=0;nSeen=nSeq;
	if(host){(void)!Wifi_MultiplayerHostMode(1,NPK+4,NPK+4);Wifi_MultiplayerFromClientSetPacketHandler(nFromClient);}else{Wifi_MultiplayerClientMode(NPK+4);Wifi_MultiplayerFromHostSetPacketHandler(nFromHost);}nSt=1;}
static void nTick(){nT++;DBG[24]=nSt;DBG[25]=nHostF?Wifi_MultiplayerGetNumClients():Wifi_GetNumAP();DBG[26]=nSeq;DBG[27]=Wifi_AssocStatus();switch(nSt){
	case 1:if(!Wifi_LibraryModeReady())break;nT=0;nSt=2;if(nHostF){Wifi_SetChannel(7);Wifi_MultiplayerAllowNewClients(true);Wifi_BeaconStart("TortureGame2X",NID);}else Wifi_ScanMode();break;
	case 2:if(nHostF){if(Wifi_MultiplayerGetNumClients()>0){nSt=4;nT=0;}}else for(int i=0,n=Wifi_GetNumAP();i<n;i++){Wifi_AccessPoint a;if(Wifi_GetAPData(i,&a)!=WIFI_RETURN_OK)continue;if(a.nintendo.game_id==NID&&a.nintendo.allows_connections){Wifi_ConnectOpenAP(&a);nSt=3;nT=0;break;}}break;
	case 3:{int s=Wifi_AssocStatus();if(s==ASSOCSTATUS_ASSOCIATED){nSt=4;nT=0;}else if((s==ASSOCSTATUS_CANNOTCONNECT&&nT>20)||nT>400){Wifi_ScanMode();nSt=2;nT=0;}break;}
	case 4:{bool ok=nHostF?Wifi_MultiplayerGetNumClients()>0:Wifi_AssocStatus()==ASSOCSTATUS_ASSOCIATED;if(ok)nT=0;else if(nT>60)nSt=5;if(ok)DBG[30]++;else DBG[31]++;break;}}}
int netState(){if(nSt&&nV!=vblCount){nV=vblCount;nTick();}return nSt==0?0:nSt<4?1:nSt==4?2:3;}
void netSend(const void*d,int n){if(nSt!=4)return;alignas(4) static u8 b[NPK+4];n=(n+1)&~1;if(n>NPK)n=NPK;memcpy(b+4,d,n);*(u16*)b=n;*(u16*)(b+2)=nSum(b+4,n);n+=4;if(nHostF)Wifi_MultiplayerHostCmdTxFrame(b,n);else Wifi_MultiplayerClientReplyTxFrame(b,n);}
bool netRecv(void*d,int n){if(nSeq==nSeen)return false;int ime=enterCriticalSection();nSeen=nSeq;alignas(4) static u8 c[NPK+4];int l=nLen;memcpy(c,nRx,l);leaveCriticalSection(ime);int m=*(u16*)c;if(m>l-4||nSum(c+4,m)!=*(u16*)(c+2)){DBG[29]++;return false;}memset(d,0,n);memcpy(d,c+4,m<n?m:n);return true;}
// ---- the exchange of the victims: everything that makes the body, and the painted layers as differences from the clean ones
static const int SWMAX=300*1024,SWC=196;struct PkS{u8 kind,done;u16 ack,idx,tot;u32 len;u8 d[SWC];};
static struct{u8*tx,*rx;int tn;u32 rn;int ack,tot,rack,last,cyc,wait;bool fin;u8 got[(SWMAX/SWC>>3)+2];}SW;
struct SwH{u32 magic,xn;Opt o;float g[8];};
static u16*const SWB[3]={SKIN0,MUS0,BON0};static bool room_(const Link&k){return k.used&&k.b<0;}
// a small LZ: runs of plain bytes, then a copy from what was already written. Both sides of the link use the same build
static u32 lzPack(const u8*a,u32 n,u8*o,u32 mx){static u32 H[2048];memset(H,0xff,sizeof H);u32 i=0,s=0,k=0;auto lit=[&](u32 e){while(s<e){u32 c=e-s;if(c>127)c=127;if(k+c+1>mx)return false;o[k++]=c;memcpy(o+k,a+s,c);k+=c;s+=c;}return true;};
	while(i+4<=n){u32 v=a[i]|a[i+1]<<8|a[i+2]<<16|a[i+3]<<24,h=(v*2654435761u)>>21,p=H[h];H[h]=i;if(p!=~0u&&i-p<65535&&a[p]==a[i]&&a[p+1]==a[i+1]&&a[p+2]==a[i+2]&&a[p+3]==a[i+3]){u32 l=4;while(l<0x7fff&&i+l<n&&a[p+l]==a[i+l])l++;if(!lit(i)||k+5>mx)return 0;u32 d=i-p;if(l<67){o[k++]=128|(l-4);}else{o[k++]=128|63;o[k++]=l&255;o[k++]=l>>8;}o[k++]=d&255;o[k++]=d>>8;i+=l;s=i;}else i++;}
	if(!lit(n)||k+8>mx)return 0;o[k++]=0;while(k&3)o[k++]=0;return k;}
static bool lzUnpack(const u8*a,u32 n,u8*o,u32 m){u32 i=0,k=0;while(i<n){u32 c=a[i++];if(!c)break;if(c<128){if(k+c>m||i+c>n)return false;memcpy(o+k,a+i,c);k+=c;i+=c;}else{u32 l=(c&127)+4;if(l==67){l=a[i]|a[i+1]<<8;i+=2;}u32 d=a[i]|a[i+1]<<8;i+=2;if(!d||d>k||k+l>m)return false;for(u32 j=0;j<l;j++,k++)o[k]=o[k-d];}}return k==m;}
static void swFree(){free(SW.tx);free(SW.rx);SW.tx=SW.rx=0;}
static bool swBuild(){
	paintFlush(cpuGetTiming(),0x7fffffff);u8*b=SW.tx;int n=0;auto put=[&](const void*p,int l){memcpy(b+n,p,l);n+=l;};static u8 xb[15000];SwH h;memset(&h,0,sizeof h);h.magic=0x31575354;h.xn=xState(xb,sizeof xb,1);if((int)h.xn<=0)return false;h.o=opt;float g[8]={health,lowest,bpm,stressv,timeNow,(float)alive,(float)arteries,(float)wrists};memcpy(h.g,g,sizeof g);
	put(&h,sizeof h);put(gFace,FACEW*FACEH*2);put(P,sizeof P);put(K,sizeof K);put(B,sizeof B);put(BD,sizeof BD);put(PK,sizeof PK);put(xb,h.xn);n=(n+3)&~3;
	for(int l=0;l<3;l++){const u16*a=LAY[l],*c=SWB[l];int i=0;while(i<AW*AH){int s=i;while(i<AW*AH&&a[i]==c[i])i++;int f=i,e=i;while(i<AW*AH&&i-e<4){if(a[i]!=c[i])e=i+1;i++;}i=e;if(n+8+(e-f)*2>SWMAX)return false;u16 q[2]={(u16)(f-s),(u16)(e-f)};put(q,4);put(a+f,(e-f)*2);}}
	u8*z=(u8*)malloc(SWMAX);if(!z)return false;u32 m=lzPack(b,n,z,SWMAX-8);if(!m){free(z);return false;}free(SW.tx);SW.tx=z;*(u32*)(z+m)=n;n=m+4;SW.tn=n;SW.tot=(n+SWC-1)/SWC;DBG[28]=n;return true;}
static bool swApply(){
	if(SW.rn<16)return false;u32 full=*(u32*)(SW.rx+SW.rn-4);free(SW.tx);SW.tx=0;if(full>(u32)SWMAX)return false;u8*un=(u8*)malloc(full+4);if(!un)return false;if(!lzUnpack(SW.rx,SW.rn-4,un,full)){free(un);return false;}free(SW.rx);SW.rx=un;SW.rn=full;
	const u8*b=SW.rx;u32 n=0;auto get=[&](void*p,u32 l){memcpy(p,b+n,l);n+=l;};SwH h;get(&h,sizeof h);if(h.magic!=0x31575354||h.xn>15000)return false;Opt o=h.o;opt.body=o.body%BO_N;opt.head=o.head%3;opt.hair=o.hair;opt.skin=o.skin;opt.clothes=o.clothes;opt.face=o.face;get(gFace,FACEW*FACEH*2);
	skinCompose(gFace);toolCancel();toolsReset();worldReset(false);paintClear();get(P,sizeof P);get(K,sizeof K);get(B,sizeof B);get(BD,sizeof BD);get(PK,sizeof PK);const u8*xb=b+n;n+=h.xn;n=(n+3)&~3;
	for(int l=0;l<3;l++){u16*a=LAY[l];memcpy(a,SWB[l],sizeof LAY[l]);int i=0;while(i<AW*AH&&n+4<=SW.rn){u16 q[2];get(q,4);i+=q[0];if(i+q[1]>AW*AH||n+q[1]*2>SW.rn)return false;get(a+i,q[1]*2);i+=q[1];}}
	const float*g=h.g;health=g[0];lowest=g[1];bpm=g[2];stressv=g[3];alive=g[5]>0;arteries=(int)g[6];wrists=(u8)g[7];memset(SP,0,sizeof SP);memset(D,0,sizeof D);
	nPieces=nLinks=nDrops=0;for(int i=0;i<MAXP;i++)if(P[i].used){nPieces++;setShape(i,false);}for(int i=0;i<MAXK;i++)if(K[i].used){nLinks++;if(room_(K[i])||K[i].type==LK_MOUSE)linkDel(i);}PK[MAXK-1].on=0;xState((u8*)xb,h.xn,2);ordDirty=true;
	for(int i=0;i<AW*AH;i++){u32 c=LAY[0][i];if(!(c&0x8000)){c=LAY[1][i];if(!(c&0x8000))c=LAY[2][i];}COMP[i]=c;}dirty0=0;dirty1=AH;connectivity();return true;}
int swapStep(int&pct){ // pct<0 starts it; then once per frame: 0 going on 1 done 2 failed
	if(pct<0){swFree();memset(&SW,0,sizeof SW);SW.tx=(u8*)malloc(SWMAX);SW.rx=(u8*)malloc(SWMAX);if(!SW.tx||!SW.rx||!swBuild()){swFree();}return 0;}
	if(!SW.tx||netState()!=2){swFree();return 2;}
	static PkS k;static u8 rb[sizeof(PkS)];if(netRecv(rb,sizeof rb)&&rb[0]==20){const PkS&r=*(const PkS*)rb;SW.wait=0;SW.rack=r.ack;if(r.done)SW.fin=true;if(r.len<=(u32)SWMAX&&r.len){SW.rn=r.len;int t=r.tot;if(r.idx<t&&!(SW.got[r.idx>>3]>>(r.idx&7)&1)){SW.got[r.idx>>3]|=1<<(r.idx&7);int l=r.len-r.idx*SWC;memcpy(SW.rx+r.idx*SWC,r.d,l<SWC?l:SWC);}while(SW.ack<t&&SW.got[SW.ack>>3]>>(SW.ack&7)&1)SW.ack++;SW.last=t;}}
	else if(++SW.wait>480){swFree();return 2;}
	memset(&k,0,12);k.kind=20;bool all=SW.last&&SW.ack>=SW.last;k.done=all;k.ack=SW.ack;k.tot=SW.tot;k.len=SW.tn;int i=SW.rack+(SW.cyc++%3);if(i>=SW.tot)i=SW.rack<SW.tot?SW.rack:SW.tot-1;k.idx=i;int l=SW.tn-i*SWC;if(l>SWC)l=SWC;memcpy(k.d,SW.tx+i*SWC,l);netSend(&k,12+l);
	int tt=SW.tot+(SW.last?SW.last:SW.tot);pct=100*(SW.ack+SW.rack)/(tt?tt:1);if(pct>100)pct=100;
	if(all&&SW.fin){static int out;if(++out>30){out=0;bool ok=swApply();swFree();return ok?1:2;}}return 0;}
