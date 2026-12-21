#include "RSDK/Core/RetroEngine.hpp"
#include <vector>
#include <cstdio>
#include <cstring>
#include <algorithm>
using namespace RSDK;
static char titleTrack[64];static uint32 titleLoop;
// Read authored object positions without switching the active game scene.
extern "C" __declspec(dllexport) int Desktop_TitleLayout(int*out,int capacity){
 FileInfo f;InitFileInfo(&f);if(!out||!LoadFile(&f,"Data/Stages/Title/Scene1.bin",FMODE_RB))return 0;
 if(ReadInt32(&f,false)!=RSDK_SIGNATURE_SCN){CloseFile(&f);return 0;}
 Seek_Cur(&f,16);int len=ReadInt8(&f);Seek_Cur(&f,len+1);int layers=ReadInt8(&f);
 for(int n=0;n<layers;n++){ReadInt8(&f);char name[256];ReadString(&f,name);ReadInt8(&f);ReadInt8(&f);ReadInt16(&f);ReadInt16(&f);ReadInt16(&f);ReadInt16(&f);int bands=(uint16)ReadInt16(&f);Seek_Cur(&f,bands*6);for(int a=0;a<2;a++){uint8*data=nullptr;ReadCompressed(&f,&data);RemoveStorageEntry((void**)&data);}}
 RETRO_HASH_MD5(sonic);GEN_HASH_MD5("TitleSonic",sonic);RETRO_HASH_MD5(logo);GEN_HASH_MD5("TitleLogo",logo);RETRO_HASH_MD5(typeHash);GEN_HASH_MD5("type",typeHash);
 RETRO_HASH_MD5(music);GEN_HASH_MD5("Music",music);RETRO_HASH_MD5(trackHash);GEN_HASH_MD5("trackFile",trackHash);RETRO_HASH_MD5(loopHash);GEN_HASH_MD5("trackLoop",loopHash);
 int slots[64]={};int count=ReadInt8(&f),used=0;
 for(int n=0;n<count;n++){
  RETRO_HASH_MD5(hash);ReadBytes(&f,hash,16);int kind=HASH_MATCH_MD5(hash,sonic)?1:HASH_MATCH_MD5(hash,logo)?2:HASH_MATCH_MD5(hash,music)?3:0;
  int vars=ReadInt8(&f);std::vector<int>types(vars),isType(vars);
  for(int v=1;v<vars;v++){ReadBytes(&f,hash,16);isType[v]=HASH_MATCH_MD5(hash,typeHash)?1:HASH_MATCH_MD5(hash,trackHash)?2:HASH_MATCH_MD5(hash,loopHash)?3:0;types[v]=ReadInt8(&f);}
  int entities=(uint16)ReadInt16(&f);
  for(int e=0;e<entities;e++){
   int slot=ReadInt16(&f);int x=ReadInt32(&f,false),y=ReadInt32(&f,false),type=-1;
   for(int v=1;v<vars;v++){int value=0;switch(types[v]){
    case VAR_UINT8:case VAR_INT8:value=ReadInt8(&f);break;
    case VAR_UINT16:case VAR_INT16:value=ReadInt16(&f);break;
    case VAR_UINT32:case VAR_INT32:case VAR_ENUM:case VAR_BOOL:case VAR_FLOAT:value=ReadInt32(&f,false);break;
    case VAR_VECTOR2:Seek_Cur(&f,8);break;
    case VAR_STRING:{int chars=(uint16)ReadInt16(&f);for(int c=0;c<chars;c++){int ch=ReadInt16(&f);if(kind==3&&isType[v]==2&&c<63){titleTrack[c]=(char)ch;titleTrack[c+1]=0;}}break;}
    case VAR_COLOR:Seek_Cur(&f,4);break;
    default:CloseFile(&f);return 0;
   }if(isType[v]==1)type=value;if(kind==3&&isType[v]==3)titleLoop=(uint32)value;}
   if(kind&&kind!=3&&used<capacity&&used<64){slots[used]=slot;out[used*4]=kind;out[used*4+1]=type;out[used*4+2]=x;out[used*4+3]=y;used++;}
  }
 }
 CloseFile(&f);for(int a=0;a<used;a++)for(int b=a+1;b<used;b++)if(slots[b]<slots[a]){std::swap(slots[a],slots[b]);for(int v=0;v<4;v++)std::swap(out[a*4+v],out[b*4+v]);}return used;
}
static uint16 titlePalette[256],titleSaved[PALETTE_BANK_COUNT][256];static bool titlePaletteLoaded;
extern "C" __declspec(dllexport) int Desktop_TitlePaletteBegin(int tick){
 if(!titlePaletteLoaded){
  memcpy(titlePalette,fullPalette[0],sizeof(titlePalette));FileInfo f;InitFileInfo(&f);
  if(!LoadFile(&f,"Data/Stages/Title/StageConfig.bin",FMODE_RB))return 0;
  if(ReadInt32(&f,false)!=RSDK_SIGNATURE_CFG){CloseFile(&f);return 0;}
  ReadInt8(&f);int count=ReadInt8(&f);char name[256];for(int n=0;n<count;n++)ReadString(&f,name);
  for(int p=0;p<8;p++){uint16 rows=ReadInt16(&f);for(int r=0;r<16;r++)if(rows&(1<<r))for(int c=0;c<16;c++){int red=ReadInt8(&f),green=ReadInt8(&f),blue=ReadInt8(&f);if(!p)titlePalette[r*16+c]=RGB888_TO_RGB565(red,green,blue);}}
  CloseFile(&f);titlePaletteLoaded=true;
 }
 memcpy(titleSaved,fullPalette,sizeof(titleSaved));for(int p=0;p<PALETTE_BANK_COUNT;p++){memcpy(fullPalette[p],titlePalette,sizeof(titlePalette));fullPalette[p][55]=0xF81F;for(int n=0;n<4;n++)fullPalette[p][140+n]=titlePalette[140+((n+tick/6)%4)];}return 1;
}
extern "C" __declspec(dllexport) void Desktop_TitlePaletteEnd(){memcpy(fullPalette,titleSaved,sizeof(titleSaved));}
extern "C" __declspec(dllexport) const char* Desktop_TitleMusic(uint32*loop){if(loop)*loop=titleLoop;return titleTrack;}

extern "C" __declspec(dllexport) uint16 Desktop_LifecycleAcceptSfx(){uint16 sfx=GetSfx("Global/MenuAccept.wav");if(sfx==(uint16)-1){LoadSfx((char*)"Global/MenuAccept.wav",1,SCOPE_STAGE);sfx=GetSfx("Global/MenuAccept.wav");}return sfx;}

extern "C" __declspec(dllexport) uint16 Desktop_LifecycleExitSfx(){FileInfo f;InitFileInfo(&f);if(!LoadFile(&f,"Data/SoundFX/Global/OuttaHere.wav",FMODE_RB))return (uint16)-1;CloseFile(&f);uint16 id=GetSfx("Global/OuttaHere.wav");if(id==(uint16)-1){LoadSfx((char*)"Global/OuttaHere.wav",1,SCOPE_STAGE);id=GetSfx("Global/OuttaHere.wav");}return id;}
// Read authored boss set pieces without replacing the desktop scene.
// Rows: kind, slot, x, y, type, count, length, direction, moving, stagger, timer, planeFilter.
static int desktopBossAttribute(int kind,const uint32*hash,int fallback){
 const char*plane[]={"flags","size","angle","onPath"};const char*crate[]={"frameID","childCount","ignoreItemBox"};
 const char*block[]={"width","height","planeFilter","noCrush","activeNormal","timeAttackOnly","noChibi"};
 const char*match[]={"playerID"};const char*tip[]={"bossID","childCount","interval","intervalOffset","duration"};const char*label[]={"listID","frame"};const char*collapse[]={"type","targetLayer"};const char*shaft[]={"size"};const char*trash[]={"type","frameID"};const char*light[]={"size","enabled"};const char*button[]={"type","walkOnto","tag"};
 const char**list=nullptr;int count=0;
 const char*water[]={"type","height","size","speed"};const char*tileplat[]={"type","size","targetPos"};const char*pop[]={"direction","orientation","tag","manualTrigger","delay"};const char*cable[]={"cableID"};
 switch(kind){case 55:list=water;count=4;break;case 54:list=pop;count=5;break;case 52:list=cable;count=1;break;case 46:list=tileplat;count=3;break;case 29:list=match;count=1;break;case 32:list=tip;count=5;break;case 34:list=label;count=2;break;case 27:list=collapse;count=2;break;case 25:list=shaft;count=1;break;case 9:list=plane;count=4;break;case 16:list=crate;count=3;break;case 17:list=block;count=7;break;case 19:list=trash;count=2;break;case 22:list=light;count=2;break;case 23:list=button;count=3;break;default:return fallback;}
 for(int n=0;n<count;n++){uint32 candidate[4];GEN_HASH_MD5(list[n],candidate);if(HASH_MATCH_MD5(hash,candidate))return kind==55?(n==2?3:n==3?5:n):kind==27&&n==1?3:kind==46&&n==2?3:n;}return -1;
}
extern "C" __declspec(dllexport) int Desktop_BossLayout(const char*folder,const char*scene,int*out,int capacity){
 FileInfo f;InitFileInfo(&f);char path[256];snprintf(path,sizeof(path),"Data/Stages/%s/Scene%s.bin",folder,scene);
 if(!out||!LoadFile(&f,path,FMODE_RB))return 0;
 if(ReadInt32(&f,false)!=RSDK_SIGNATURE_SCN){CloseFile(&f);return 0;}
 Seek_Cur(&f,16);int len=ReadInt8(&f);Seek_Cur(&f,len+1);int layers=ReadInt8(&f);
 for(int n=0;n<layers;n++){ReadInt8(&f);char name[256];ReadString(&f,name);ReadInt8(&f);ReadInt8(&f);for(int i=0;i<4;i++)ReadInt16(&f);int bands=(uint16)ReadInt16(&f);Seek_Cur(&f,bands*6);for(int i=0;i<2;i++){uint8*data=nullptr;ReadCompressed(&f,&data);RemoveStorageEntry((void**)&data);}}
 const char*names[]={"WeatherMobile","WeatherTV","TVPole","Spikes","HeavyGunner","ERZStart","PhantomKing","KleptoMobile","PlaneSwitch","AmoebaDroid","ChemicalPool","MeterDroid","Valve","GasPlatform","Shiversaw","Crate","InvisibleBlock","BigSqueeze","FBZTrash","FBZSinkTrash","Eggman","LightBarrier","Button","SpiderMobile","PropellerShaft","EggPistonsMKII","CollapsingPlatform","CPZBoss","PuyoMatch","PlatformNode","CPZShutter","TippingPlatform","PuyoIndicator","PuyoLabel","ScrewMobile","DiveEggman","HeavyKing","KingClaw","HPZEmerald","LaundroMobile","MegaOctus","Drillerdroid","CrimsonEye","PhantomEgg","LRZRockPile","TilePlatform","PhantomGunner","PhantomShinobi","PhantomRider","PhantomMystic","PhantomMissile","TMZCable","TMZAlert","PopOut","Water"};constexpr int nameCount=sizeof(names)/sizeof(names[0]);uint32 hashes[nameCount][4];for(int n=0;n<nameCount;n++){GEN_HASH_MD5(names[n],hashes[n]);}
 const char*attrs[]={"type","count","length","direction","moving","stagger","timer","planeFilter"};uint32 attrHashes[8][4];for(int n=0;n<8;n++){GEN_HASH_MD5(attrs[n],attrHashes[n]);}
 const char*planeAttrs[]={"flags","size","angle","onPath"};uint32 planeHashes[4][4];for(int n=0;n<4;n++){GEN_HASH_MD5(planeAttrs[n],planeHashes[n]);}
 const char*crateAttrs[]={"frameID","childCount","ignoreItemBox"};uint32 crateHashes[3][4];for(int n=0;n<3;n++){GEN_HASH_MD5(crateAttrs[n],crateHashes[n]);}
 const char*blockAttrs[]={"width","height","planeFilter","noCrush","activeNormal","timeAttackOnly","noChibi"};uint32 blockHashes[7][4];for(int n=0;n<7;n++){GEN_HASH_MD5(blockAttrs[n],blockHashes[n]);}
 RETRO_HASH_MD5(frameHash);GEN_HASH_MD5("frameID",frameHash);RETRO_HASH_MD5(sizeHash);GEN_HASH_MD5("size",sizeHash);RETRO_HASH_MD5(enabledHash);GEN_HASH_MD5("enabled",enabledHash);
 int objects=ReadInt8(&f),used=0;
 for(int n=0;n<objects;n++){
  uint32 hash[4];ReadBytes(&f,hash,16);int kind=0;for(int i=0;i<nameCount;i++)if(HASH_MATCH_MD5(hash,hashes[i]))kind=i+1;
  int vars=ReadInt8(&f);std::vector<int>types(vars),attributes(vars,-1);
  for(int v=1;v<vars;v++){ReadBytes(&f,hash,16);for(int i=0;i<8;i++)if(HASH_MATCH_MD5(hash,attrHashes[i]))attributes[v]=i;attributes[v]=desktopBossAttribute(kind,hash,attributes[v]);types[v]=ReadInt8(&f);}
  int entities=(uint16)ReadInt16(&f);
  for(int e=0;e<entities;e++){
   int row[12]={};row[0]=kind;row[1]=ReadInt16(&f);row[2]=ReadInt32(&f,false);row[3]=ReadInt32(&f,false);
   for(int v=1;v<vars;v++){int value=0;switch(types[v]){
    case VAR_UINT8:case VAR_INT8:value=ReadInt8(&f);break;
    case VAR_UINT16:case VAR_INT16:value=ReadInt16(&f);break;
    case VAR_UINT32:case VAR_INT32:case VAR_ENUM:case VAR_BOOL:case VAR_FLOAT:value=ReadInt32(&f,false);break;
    case VAR_VECTOR2:{int x=ReadInt32(&f,false),y=ReadInt32(&f,false);if((kind==46||kind==55)&&attributes[v]>=0){row[4+attributes[v]]=x;row[5+attributes[v]]=y;}if(kind==11||kind==20||kind==24||kind==27){row[5]=x;row[6]=y;}break;}
    case VAR_STRING:{int chars=(uint16)ReadInt16(&f);Seek_Cur(&f,chars*2);break;}
    case VAR_COLOR:Seek_Cur(&f,4);break;
    default:CloseFile(&f);return 0;
   }if(attributes[v]>=0&&types[v]!=VAR_VECTOR2)row[4+attributes[v]]=value;}
   if((kind||(!strcmp(folder,"TMZ3")&&row[1]==59))&&used<capacity){memcpy(out+used*12,row,sizeof(row));used++;}
  }
 }
 CloseFile(&f);return used;
}
// Native SPZ2 effect palettes, scoped so desktop/player palettes are untouched.
extern "C" __declspec(dllexport) int Desktop_WeatherPaletteScope(int begin,int tick){
 static uint16 native[PALETTE_BANK_COUNT][256],saved[PALETTE_BANK_COUNT][256];static uint16 rows[PALETTE_BANK_COUNT];static bool loaded;
 if(!begin){memcpy(fullPalette,saved,sizeof(saved));return 1;}
 if(!loaded){
  FileInfo f;InitFileInfo(&f);if(!LoadFile(&f,"Data/Stages/SPZ2/StageConfig.bin",FMODE_RB))return 0;
  if(ReadInt32(&f,false)!=RSDK_SIGNATURE_CFG){CloseFile(&f);return 0;}ReadInt8(&f);int count=ReadInt8(&f);char name[256];for(int n=0;n<count;n++)ReadString(&f,name);
  for(int p=0;p<PALETTE_BANK_COUNT;p++){rows[p]=ReadInt16(&f);for(int row=0;row<16;row++)if(rows[p]&(1<<row))for(int c=0;c<16;c++){int r=ReadInt8(&f),g=ReadInt8(&f),b=ReadInt8(&f);native[p][row*16+c]=RGB888_TO_RGB565(r,g,b);}}
  CloseFile(&f);loaded=true;
 }
 memcpy(saved,fullPalette,sizeof(saved));for(int p=0;p<PALETTE_BANK_COUNT;p++)for(int row=0;row<16;row++)if(rows[p]&(1<<row))memcpy(fullPalette[p]+row*16,native[p]+row*16,16*sizeof(uint16));
 SetPaletteFade(0,1,3,abs(Sin512((tick*3)&511)>>1),144,151);return 1;
}
