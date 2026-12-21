#include "RSDK/Core/RetroEngine.hpp"
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <array>
#include <unordered_set>
#include <unordered_map>
using namespace RSDK;
struct EditorProfileData{double calls=0,total=0,max=0;};static EditorProfileData editorProfile[4];
struct EditorProfileScope{int id;LARGE_INTEGER start={};bool enabled;EditorProfileScope(int n):id(n){static int active=-1;if(active<0){char flag[8];active=GetEnvironmentVariableA("DESKTOP_MANIA_PROFILE",flag,sizeof(flag))!=0;}enabled=active!=0;if(enabled)QueryPerformanceCounter(&start);}~EditorProfileScope(){if(enabled){LARGE_INTEGER now,f;QueryPerformanceCounter(&now);QueryPerformanceFrequency(&f);double ms=(now.QuadPart-start.QuadPart)*1000.0/f.QuadPart;auto&p=editorProfile[id];p.calls++;p.total+=ms;p.max=std::max(p.max,ms);}}};
extern "C" __declspec(dllexport) void Desktop_EditorProfile(double*out,int reset){if(reset){memset(editorProfile,0,sizeof(editorProfile));return;}for(int n=0;n<4;n++){out[n*3]=editorProfile[n].calls;out[n*3+1]=editorProfile[n].total;out[n*3+2]=editorProfile[n].max;}}
// Local audit only: retail scene files remain in the isolated test directory.
extern "C" __declspec(dllexport) int Desktop_EditorCPZSceneAudit(){
 char flag[8];if(!GetEnvironmentVariableA("DESKTOP_MANIA_TEST",flag,sizeof(flag)))return 0;
 const char*names[]={"Scene1.bin","Scene2.bin","StageConfig.bin"};int written=0;
 for(const char*name:names){char path[128],out[128];snprintf(path,sizeof(path),"Data/Stages/CPZ/%s",name);snprintf(out,sizeof(out),"audit-CPZ-%s",name);FileInfo f;InitFileInfo(&f);if(!LoadFile(&f,path,FMODE_RB))continue;
  std::vector<uint8>bytes(f.fileSize);ReadBytes(&f,bytes.data(),bytes.size());CloseFile(&f);FILE*fp=fopen(out,"wb");if(fp){written+=fwrite(bytes.data(),1,bytes.size(),fp)==bytes.size();fclose(fp);}
 }return written;
}
struct EditorBank {uint8 pixels[TILESET_SIZE];uint16 palette[256];int green[1024];CollisionMask masks[2][4096];TileInfo info[2][4096];};
struct EditorFeature{uint16 owner=0;uint8 type=0,act=0;int x=0,y=0,a=0,b=0,c=0,d=0;};
struct EditorStamp {int featureFlip=0,w=8,h=8,category=0,ramp=0,bankCode=-1,hiddenRows=0,lowY=0,highY=0,highX=0,sourceX=0,sourceY=0,loopFlip=0;std::string name;std::vector<uint16> tiles[2];};
struct EditorAct {const char*zone,*label,*folder,*scene;bool loaded=false;std::shared_ptr<EditorBank>bank;std::vector<EditorStamp>stamps;std::vector<int>categories[5];std::vector<EditorFeature>features,water;int sourceWidth=0,sourceHeight=0;};
static EditorAct acts[]={
 {"Green Hill","Act 1","GHZ","1"},{"Green Hill","Act 2","GHZ","2"},
 {"Chemical Plant","Act 1","CPZ","1"},{"Chemical Plant","Act 2","CPZ","2"},
 {"Studiopolis","Act 1","SPZ1","1"},{"Studiopolis","Act 2","SPZ2","1"},
 {"Flying Battery","Act 1","FBZ","1"},{"Flying Battery","Act 2","FBZ","2"},
 {"Press Garden","Act 1","PSZ1","1"},{"Press Garden","Act 2","PSZ2","2"},
 {"Stardust Speedway","Act 1","SSZ1","1"},{"Stardust Speedway","Act 2","SSZ2","1"},{"Stardust Speedway","Metal Sonic arena","SSZ2","2"},
 {"Hydrocity","Act 1","HCZ","1"},{"Hydrocity","Act 2","HCZ","2"},
 {"Mirage Saloon","Act 1 - Sonic / Tails","MSZ","1"},{"Mirage Saloon","Act 1 - Knuckles","MSZ","1k"},{"Mirage Saloon","Act 2","MSZ","2"},{"Mirage Saloon","Act 1 - Encore","MSZ","1e"},
 {"Oil Ocean","Act 1","OOZ1","1"},{"Oil Ocean","Act 2","OOZ2","2"},
 {"Lava Reef","Act 1","LRZ1","1"},{"Lava Reef","Act 2","LRZ2","1"},{"Lava Reef","Hidden Palace","LRZ3","1"},
 {"Metallic Madness","Act 1","MMZ","1"},{"Metallic Madness","Act 2","MMZ","2"},
 {"Titanic Monarch","Act 1","TMZ1","1"},{"Titanic Monarch","Act 2","TMZ2","1"},{"Titanic Monarch","Final arena","TMZ3","1"},
 {"Egg Reverie","Final boss","ERZ","1"},{"Angel Island","Mania","AIZ","1"},{"Angel Island","Encore","AIZ","2"}
};
static constexpr int ACTS=sizeof(acts)/sizeof(acts[0]);
struct EditorOverlap{uint16 tile,owner,cell,next;uint8 act,flags;};
struct EditorWorld {uint16 tiles[2][256*64];uint8 act[2][256*64];uint16 owner[2][256*64];uint8 hidden[2][256*64];uint32 nextOwner;struct{int owner,x,y;}loops[128];struct{int owner,ox,oy;}placements[256];EditorOverlap overlaps[4096];EditorFeature features[384];};
static_assert(sizeof(EditorWorld)<=262144,"Editor undo/save buffer");
static EditorWorld world;static int currentAct;static uint32 editorRevision=1,editorAnimationRevision;
static std::unordered_set<uint64_t> editorRuntimeMissing;
static uint64_t runtimeTileKey(int layer,int cell,int owner){return ((uint64_t)owner<<15)|(layer<<14)|cell;}
#include "desktop-editor-overlap.inc"
extern "C" __declspec(dllexport) uint32 Desktop_EditorRevision(){return editorRevision+editorAnimationRevision;}
extern "C" __declspec(dllexport) uint32 Desktop_EditorGeometryRevision(){return editorRevision;}
static EditorWorld dragBase;static int dragOwner,dragMouseX,dragMouseY,dragMinX,dragMinY,dragMaxX,dragMaxY,dragOffsetX,dragOffsetY;
struct DragCell{int layer,x,y;uint16 tile;uint8 act,hidden;};static std::vector<DragCell>dragCells;

static std::shared_ptr<EditorBank> cleanBank;
static EditorBank*getBank(int code){return code==128?cleanBank.get(): code>=0&&code<ACTS?acts[code].bank.get():nullptr;}
static uint16 collisionLayout[4][32*32];
struct RampRig{uint16 owner;int l,t,r,b,ox=0,oy=0,side,inverted=0;};static std::vector<RampRig>rampRigs;static bool rigsDirty=true;static int windowRects[256][4],windowCount,desktopFloor=600;
static int rigIndices[65536];static int wrapWidth,wrapEnabled,screenWallsEnabled;
static RampRig*rigFor(uint16 owner){int index=rigIndices[owner]-1;return index>=0&&index<(int)rampRigs.size()&&rampRigs[index].owner==owner?&rampRigs[index]:nullptr;}
extern "C" __declspec(dllexport) void Desktop_EditorWorld(int width,int wrap){wrapWidth=width;wrapEnabled=wrap;}
extern "C" __declspec(dllexport) void Desktop_EditorScreenWalls(int enabled){screenWallsEnabled=enabled;}
static int periodicX(int x){if(wrapEnabled&&wrapWidth>0){x%=wrapWidth;if(x<0)x+=wrapWidth;}return x;}
static void setPlacement(int owner,int ox,int oy){for(auto&p:world.placements)if(p.owner==owner){if(p.ox!=ox||p.oy!=oy)editorRevision++;p.ox=ox;p.oy=oy;return;}for(auto&p:world.placements)if(!p.owner){editorRevision++;p.owner=owner;p.ox=ox;p.oy=oy;return;}}
static void rebuildRigs(){if(!rigsDirty)return;rigsDirty=false;auto previous=rampRigs;rampRigs.clear();memset(rigIndices,0,sizeof(rigIndices));static int bounds[65536][5];memset(bounds,0,sizeof(bounds));std::vector<int>owners;for(int l=0;l<2;l++)for(int c=0;c<16384;c++)eachCellTile(l,c,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(!owner||tile==65535)return true;auto*b=bounds[owner];int x=c&255,y=c/256;if(!b[4]){b[0]=b[2]=x;b[1]=b[3]=y;b[4]=1;owners.push_back(owner);}else{b[0]=std::min(b[0],x);b[1]=std::min(b[1],y);b[2]=std::max(b[2],x);b[3]=std::max(b[3],y);}return true;});
for(int owner:owners){auto*b=bounds[owner];if(b[2]-b[0]!=4||b[3]-b[1]!=3)continue;int side=0,inverted=0;for(int l=0;l<2;l++)for(int y=b[1];y<=b[3];y++)for(int x=b[0];x<=b[2];x++){int cell=x+y*256;eachCellTile(l,cell,[&](uint16 tile,uint8 act,uint16 id,uint8 hidden){if(id==owner&&act==0&&tile!=65535&&(tile&1023)==380){side=tile&1024?-1:1;inverted=(tile&2048)==0;}return true;});}if(!side)continue;RampRig rig={(uint16)owner,b[0]*16,b[1]*16,(b[2]+1)*16,(b[3]+1)*16,0,0,side,inverted};for(auto&old:previous)if(old.owner==owner){rig.ox=old.ox;rig.oy=old.oy;}bool placed=false;for(auto&p:world.placements)if(p.owner==owner){rig.ox=p.ox;rig.oy=p.oy;placed=true;break;}if(!placed&&!inverted&&abs(rig.b-desktopFloor)<=16)rig.oy=desktopFloor-rig.b;rigIndices[owner]=rampRigs.size()+1;rampRigs.push_back(rig);}}
extern "C" __declspec(dllexport) void Desktop_EditorWindows(int*rects,int count,int floor,int snap){desktopFloor=floor;windowCount=std::min(count,256);for(int i=0;i<windowCount;i++)memcpy(windowRects[i],rects+i*4,16);rebuildRigs();if(snap)for(auto&r:rampRigs){int anchor=r.side>0?r.r-1:r.l+1;int best=17;for(int n=0;n<windowCount;n++){int edge=r.side>0?windowRects[n][0]:windowRects[n][2];int distance=abs(edge-anchor);if(distance<best&&r.b+r.oy>=windowRects[n][1]&&r.t+r.oy<=windowRects[n][3]+16){best=distance;r.ox=edge-anchor;setPlacement(r.owner,r.ox,r.oy);}}}}
struct SourceBand{int factor=256,speed=0;};struct SourceLayer {std::string name;int w,h,type=0,group=0,factor=256,speed=0;std::vector<uint16>tiles;std::vector<uint8>lines;std::vector<SourceBand>bands;};
static uint16 sourceTile(const SourceLayer*l,int x,int y){return l&&x>=0&&y>=0&&x<l->w&&y<l->h?l->tiles[x+y*l->w]:0xFFFF;}
// Editor scene data has a C++ lifetime. Keep temporary inflation out of the
// live game's relocatable DATASET_TMP arena while actors retain native frames.
static bool editorSceneInflate(FileInfo*f,std::vector<uint8>&out){
 if(f->fileSize-f->readPos<8)return false;uint32 block=ReadInt32(f,false),be=ReadInt32(f,false);
 uint32 size=(be<<24)|((be<<8)&0xFF0000)|((be>>8)&0xFF00)|(be>>24);
 if(block<4||block-4>(uint32)std::max(0,f->fileSize-f->readPos)||size>64u*1024u*1024u)return false;
 std::vector<uint8>packed(block-4);ReadBytes(f,packed.data(),packed.size());out.resize(size);uLongf written=size;
 if(uncompress(out.data(),&written,packed.data(),packed.size())!=0||written!=size){out.clear();return false;}return true;
}
static std::vector<SourceLayer> readScene(EditorAct&a,int bossLayers=0){
    char path[128];snprintf(path,sizeof(path),"Data/Stages/%s/Scene%s.bin",a.folder,a.scene);FileInfo f;InitFileInfo(&f);std::vector<SourceLayer>layers;
    if(!LoadFile(&f,path,FMODE_RB))return layers;
    if(ReadInt32(&f,false)!=RSDK_SIGNATURE_SCN){CloseFile(&f);return layers;}
    Seek_Cur(&f,16);int len=ReadInt8(&f);Seek_Cur(&f,len+1);int count=ReadInt8(&f);
    for(int n=0;n<count;n++){ReadInt8(&f);char name[256];ReadString(&f,name);int type=ReadInt8(&f),group=ReadInt8(&f);int w=(uint16)ReadInt16(&f),h=(uint16)ReadInt16(&f),factor=(int16)ReadInt16(&f),speed=(int16)ReadInt16(&f);int scroll=(uint16)ReadInt16(&f);std::vector<SourceBand>bands(scroll);for(int b=0;b<scroll;b++){bands[b].factor=(int16)ReadInt16(&f);bands[b].speed=(int16)ReadInt16(&f);Seek_Cur(&f,2);}
        std::vector<uint8>lines,data;if(!editorSceneInflate(&f,lines)||!editorSceneInflate(&f,data)){CloseFile(&f);return {};}uint8*bytes=data.data();int size=data.size();
        if((bossLayers>=3&&!strcmp(name,"Move")||strstr(name,"FG")||(bossLayers&&!strcmp(name,"Lift Background"))||bossLayers>=2&&group<DRAWGROUP_COUNT) && w>0 && h>0 && (int64)w*h*2<=size){SourceLayer layer;layer.name=name;layer.w=w;layer.h=h;layer.type=type;layer.group=group;layer.factor=factor;layer.speed=speed;layer.lines=std::move(lines);layer.bands=std::move(bands);layer.tiles.resize(w*h);memcpy(layer.tiles.data(),bytes,w*h*2);layers.push_back(std::move(layer));}
    }CloseFile(&f);return layers;
}
static std::shared_ptr<EditorBank> loadBank(EditorAct&a){
    for(auto&other:acts)if(other.bank&&!strcmp(other.folder,a.folder))return other.bank;
    auto bank=std::make_shared<EditorBank>();char path[128];
    snprintf(path,sizeof(path),"Data/Stages/%s/16x16Tiles.gif",a.folder);ImageGIF gif;
    if(!gif.Load(path,true))return nullptr;gif.pixels=bank->pixels;gif.Load(nullptr,false);gif.pixels=nullptr;
    for(int i=0;i<256;i++){uint32 c=gif.palette[i];bank->palette[i]=rgb32To16_R[(c>>16)&255]|rgb32To16_G[(c>>8)&255]|rgb32To16_B[c&255];}
    FileInfo f;InitFileInfo(&f);snprintf(path,sizeof(path),"Data/Stages/%s/StageConfig.bin",a.folder);
    if(LoadFile(&f,path,FMODE_RB)){if(ReadInt32(&f,false)==RSDK_SIGNATURE_CFG){ReadInt8(&f);int objects=ReadInt8(&f);char name[256];for(int n=0;n<objects;n++)ReadString(&f,name);
        for(int p=0;p<8;p++){uint16 rows=ReadInt16(&f);for(int r=0;r<16;r++)if(rows&(1<<r))for(int c=0;c<16;c++){int red=ReadInt8(&f),green=ReadInt8(&f),blue=ReadInt8(&f);if(!p)bank->palette[r*16+c]=rgb32To16_R[red]|rgb32To16_G[green]|rgb32To16_B[blue];}}}CloseFile(&f);}
    for(int t=0;t<1024;t++){bank->green[t]=0;for(int p=0;p<256;p++){uint16 c=bank->palette[bank->pixels[t*256+p]];int r=c>>11,g=((c>>5)&63)/2,b=c&31;if(g>r+4&&g>b+4&&g>10)bank->green[t]++;}}
    static CollisionMask savedMasks[2][4096];static TileInfo savedInfo[2][4096];memcpy(savedMasks,collisionMasks,sizeof(savedMasks));memcpy(savedInfo,tileInfo,sizeof(savedInfo));
    snprintf(path,sizeof(path),"Data/Stages/%s/TileConfig.bin",a.folder);LoadTileConfig(path);memcpy(bank->masks,collisionMasks,sizeof(bank->masks));memcpy(bank->info,tileInfo,sizeof(bank->info));memcpy(collisionMasks,savedMasks,sizeof(savedMasks));memcpy(tileInfo,savedInfo,sizeof(savedInfo));return bank;
}
static EditorStamp extract(const SourceLayer*low,const SourceLayer*high,int x,int y,int w,int h){EditorStamp s;s.w=w;s.h=h;
    for(int l=0;l<2;l++){s.tiles[l].resize(w*h);for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++)s.tiles[l][xx+yy*w]=sourceTile(l?high:low,x+xx,y+yy);}return s;}
static int addStamp(EditorAct&a,EditorStamp s,int category){int id=a.stamps.size();s.category=category;a.categories[category].push_back(id);a.stamps.push_back(std::move(s));return id;}
static bool editorBackgroundTVTick(int,int);
#include "desktop-editor-animation.inc"
static int greenCount(EditorBank&b,uint16 tile){return tile==0xFFFF?0:b.green[tile&1023];}
static bool grassFloor(EditorBank&b,const SourceLayer*low,const SourceLayer*high,int px,int nearY,int*height,int*angle){int best=100000,bestY=0,bestAngle=0;
    for(int l=0;l<2;l++)for(int cy=std::max(0,(nearY-48)/16);cy<=(nearY+24)/16;cy++){uint16 t=sourceTile(l?high:low,px/16,cy);if(t==0xFFFF||!(t&0x1000))continue;int m=b.masks[0][t&4095].floorMasks[px&15],a=b.info[0][t&4095].floorAngle;if(m==255||(a>=64&&a<=192))continue;
        int green=greenCount(b,t)+greenCount(b,sourceTile(high,px/16,cy))+greenCount(b,sourceTile(low,px/16,cy-1))+greenCount(b,sourceTile(high,px/16,cy-1));if(green<8)continue;int y=cy*16+m,d=abs(y-nearY);if(d<best){best=d;bestY=y;bestAngle=a;}}
    if(best==100000)return false;*height=bestY;*angle=bestAngle;return true;
}
static EditorStamp mirrorStamp(EditorStamp s){s.featureFlip^=1;for(int l=0;l<2;l++)for(int y=0;y<s.h;y++){std::reverse(s.tiles[l].begin()+y*s.w,s.tiles[l].begin()+(y+1)*s.w);for(int x=0;x<s.w;x++){auto&t=s.tiles[l][x+y*s.w];if(t!=0xFFFF)t^=1024;}}s.ramp=-s.ramp;s.highX=s.w*16-s.highX;return s;}
static EditorStamp invertStamp(EditorStamp s){s.featureFlip^=2;for(int l=0;l<2;l++){for(int y=0;y<s.h/2;y++)for(int x=0;x<s.w;x++)std::swap(s.tiles[l][x+y*s.w],s.tiles[l][x+(s.h-1-y)*s.w]);for(auto&t:s.tiles[l])if(t!=0xFFFF)t=((t^2048)&0x0FFF)|((t&0x5000)<<1)|((t&0xA000)>>1);}s.ramp*=2;s.lowY=s.h*16-s.lowY;s.highY=s.h*16-s.highY;return s;}
static EditorStamp nativeRamp(EditorAct&a,const SourceLayer*low,const SourceLayer*high,bool window){
    // The original bare concave ramp at the beginning of Green Hill Act 1.
    // Preserve its tile pixels, flips, angles and both collision planes.
    auto s=extract(low,high,window?114:112,window?56:55,window?5:14,window?4:11);
    s.sourceX=112;s.sourceY=55;s.lowY=80;s.highY=16;s.highX=112;s.ramp=window?1:0;
    s.name=window?"Window ramp up right":"Grass connector ramp up right";
    s.tiles[1].assign(s.w*s.h,0xFFFF);
    for(int x=0;x<s.w;x++){
        int surface=-1;
        for(int y=0;y<s.h;y++){uint16 t=s.tiles[0][x+y*s.w];if(t!=0xFFFF&&(t&0x1000)){bool valid=false;for(int k=0;k<16;k++)if(a.bank->masks[0][t&4095].floorMasks[k]!=255)valid=true;if(valid){surface=y;break;}}}
        for(int y=0;y<(surface<0?s.h:surface);y++)s.tiles[0][x+y*s.w]=0xFFFF;
    }
    if(window){s.sourceX=114;s.sourceY=56;s.lowY=64;s.highY=0;s.highX=79;}
    return s;
}static void cleanTerrain(EditorAct&a,EditorStamp&s,const SourceLayer*low){
    uint16 caps[4096];int scores[4096];std::fill(caps,caps+4096,0xFFFF);std::fill(scores,scores+4096,100000);auto&b=*a.bank;
    for(int y=1;y<low->h;y++)for(int x=0;x<low->w;x++){uint16 t=sourceTile(low,x,y),cap=sourceTile(low,x,y-1);if(t==0xFFFF||!(t&0xF000)||cap==0xFFFF||(cap&0xF000)||greenCount(b,cap)<8)continue;int nongreen=0;
        for(int p=0;p<256;p++){uint8 c=b.pixels[(cap&1023)*256+p];if(!c)continue;uint16 rgb=b.palette[c];int r=rgb>>11,g=((rgb>>5)&63)/2,blue=rgb&31;if(g<=r||g<=blue)nongreen++;}
        int upper=0,lower=0;for(int p=0;p<256;p++)if(b.pixels[(cap&1023)*256+p]){if(p<128)upper++;else lower++;}bool fullBase=true;for(int k=0;k<16;k++){int xx=cap&1024?15-k:k,yy=cap&2048?0:15;if(!b.pixels[(cap&1023)*256+yy*16+xx])fullBase=false;}int score=nongreen;if(fullBase&&!upper&&lower>=64&&score<16&&score<scores[t&4095]){scores[t&4095]=score;caps[t&4095]=cap;}}
    s.tiles[1].assign(s.w*s.h,0xFFFF);
    for(int x=0;x<s.w;x++){int surface=-1;for(int y=0;y<s.h;y++)if(s.tiles[0][x+y*s.w]!=0xFFFF&&(s.tiles[0][x+y*s.w]&0xF000)){uint16 t=s.tiles[0][x+y*s.w];bool active=false;for(int k=0;k<16;k++)if(b.masks[0][t&4095].floorMasks[k]!=255){active=true;break;}if(active){surface=y;break;}}if(surface<0){for(int y=0;y<s.h;y++)s.tiles[0][x+y*s.w]=0xFFFF;continue;}
        uint16 primary=s.tiles[0][x+surface*s.w];for(int y=0;y<surface;y++)s.tiles[0][x+y*s.w]=0xFFFF;if(surface>0&&greenCount(b,primary)<8&&caps[primary&4095]!=0xFFFF)s.tiles[0][x+(surface-1)*s.w]=caps[primary&4095];}
}
static void naturalPieces(EditorAct&a,const SourceLayer*low,const SourceLayer*high){if(!low)return;EditorStamp pieces[3];bool found[3]={};auto&b=*a.bank;
    for(int cy=1;cy<low->h-4;cy++)for(int cx=0;cx<low->w-26;cx++){
        uint16 first=sourceTile(low,cx,cy);if(first==0xFFFF||!(first&0x1000)||b.info[0][first&4095].floorAngle!=0)continue;int y0=cy*16+b.masks[0][first&4095].floorMasks[8];if(b.masks[0][first&4095].floorMasks[8]==255)continue;
        int y=y0,angle=0,minY=y0,maxY=y0;bool flat=true;
        for(int step=1;step<=24;step++){int nextY,nextAngle;if(!grassFloor(b,low,high,(cx+step)*16+8,y,&nextY,&nextAngle))break;y=nextY;angle=nextAngle;minY=std::min(minY,y);maxY=std::max(maxY,y);if(y!=y0||angle)flat=false;
            int kind=-1;if(!found[0]&&step==15&&flat)kind=0;
            if(!found[1]&&step>=8&&step<=24&&abs(y-y0)<=2&&!angle&&maxY-minY>=12&&maxY-minY<=64)kind=1;
            if(!found[2]&&step>=5&&y0-y>=64&&angle>192&&angle<=216&&maxY<=y0+4)kind=2;
            if(kind<0)continue;int top=std::max(0,minY/16-1),height=(maxY+15)/16-top+6;auto s=extract(low,high,cx,top,step+(kind==2?3:1),height);s.name=kind==0?"Flat grass":kind==1?"Bumpy grass":"Curved ramp up right";s.ramp=kind==2?1:0;s.lowY=y0-top*16;s.highY=kind==2?0:s.lowY;s.highX=kind==2?(step+1)*16:s.w*16;s.sourceX=cx;s.sourceY=top;cleanTerrain(a,s,low);pieces[kind]=std::move(s);found[kind]=true;
            PrintLog(PRINT_NORMAL,"NATURAL %d source=%d,%d size=%dx%d low=%d angle=%d",kind,cx,top,step+1,height,y0-top*16,angle);break;
        }
        if(found[0]&&found[1]&&found[2])goto done;
    }
 done:
    cleanBank=std::make_shared<EditorBank>();memcpy(cleanBank.get(),a.bank.get(),sizeof(EditorBank));
    for(int tile=0;tile<1024;tile++){if(cleanBank->green[tile]<8)continue;int start=16;for(int y=0;y<16;y++){int green=0;for(int x=0;x<16;x++){uint8 c=cleanBank->pixels[tile*256+y*16+x];uint16 rgb=cleanBank->palette[c];int r=rgb>>11,g=((rgb>>5)&63)/2,blue=rgb&31;if(c&&g>r+4&&g>blue+4)green++;}if(green>=13){start=y;break;}}if(start>6&&start<16)for(int y=0;y<start;y++)memset(cleanBank->pixels+tile*256+y*16,0,16);}
    for(int n=0;n<2;n++)if(found[n])pieces[n].bankCode=128;
    for(int n=0;n<3;n++)if(found[n]){addStamp(a,pieces[n],3);if(n==1){auto s=mirrorStamp(pieces[n]);s.name="Bumpy grass - mirrored";addStamp(a,std::move(s),3);}if(n==2){auto s=mirrorStamp(pieces[n]);s.name="Curved ramp up left";addStamp(a,std::move(s),3);}}
}
static void addLoop(EditorAct&a,const SourceLayer*low,const SourceLayer*high){
    if(!low)return;
    auto solid=[&](int x,int y){for(int l=0;l<2;l++){uint16 t=sourceTile(l?high:low,x,y);if(t!=0xFFFF && a.bank->pixels[(t&1023)*256+8*16+8])return true;}return false;};
    for(int y=2;y<low->h-12;y++)for(int x=4;x<low->w-12;x++){
        if(!solid(x,y)||solid(x,y+1))continue;
        int height=2;while(height<24&&!solid(x,y+height))height++;if(height<8||height>=24)continue;
        int mid=y+height/2,left=x,right=x;while(x-left<20&&!solid(left-1,mid))left--;while(right-x<20&&!solid(right+1,mid))right++;
        int width=right-left+1;if(width<8||width>24||!solid(left-1,mid)||!solid(right+1,mid))continue;
        int topLeft=x,topRight=x;while(x-topLeft<20&&!solid(topLeft-1,y+1))topLeft--;while(topRight-x<20&&!solid(topRight+1,y+1))topRight++;
        if(topRight-topLeft+1>width-4 || y<3)continue;
        int bottomLeft=x,bottomRight=x;while(x-bottomLeft<20&&!solid(bottomLeft-1,y+height-1))bottomLeft--;while(bottomRight-x<20&&!solid(bottomRight+1,y+height-1))bottomRight++;if(bottomRight-bottomLeft+1>width-4)continue;
        auto s=extract(low,high,left-4,y-3,width+8,height+7);s.name="Complete loop";addStamp(a,std::move(s),3);
        PrintLog(PRINT_NORMAL,"LOOP source=%d,%d size=%dx%d",left-4,y-3,width+8,height+7);return;
    }
}
static int loopInnerFloor(const EditorStamp&s,const EditorBank&bank){int x=s.w*8,bestEnd=s.lowY,bestLength=0,start=0;for(int y=0;y<=s.h*16;y++){bool solid=y==s.h*16;if(!solid)for(int l=0;l<2&&!solid;l++){uint16 tile=s.tiles[l][(x>>4)+(y>>4)*s.w];if(tile==65535)continue;for(int p=0;p<2&&!solid;p++){if(!(tile&(p?0xC000:0x3000)))continue;auto&m=bank.masks[p][tile&4095];int floor=m.floorMasks[x&15],roof=m.roofMasks[x&15];solid=floor!=255&&roof!=255&&(y&15)>=floor&&(y&15)<=roof;}}if(solid){if(y-start>bestLength){bestLength=y-start;bestEnd=y;}start=y+1;}}return bestLength>64?bestEnd:s.lowY;}
#include "desktop-editor-special.inc"
#include "desktop-editor-native-objects.inc"
#include "desktop-editor-silhouettes.inc"
#include "desktop-editor-background-tv.inc"
static bool loadAct(int index){if(index<0||index>=ACTS)return false;auto&a=acts[index];if(a.loaded)return !a.stamps.empty();a.loaded=true;a.bank=loadBank(a);if(!a.bank)return false;
    auto layers=readScene(a);const SourceLayer*low=nullptr,*high=nullptr;for(auto&l:layers){if(!low)low=&l;else if(!high)high=&l;if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}if(!low)return false;
    int width=std::max(low->w,high?high->w:0),height=std::max(low->h,high?high->h:0);
    std::vector<uint64>hashes;std::vector<EditorStamp>allSections;
    for(int y=0;y<height;y+=8)for(int x=0;x<width;x+=8){auto s=extract(low,high,x,y,8,8);bool any=false,solid=false,slope=false;int rising=0,falling=0,walls=0;uint64 hash=1469598103934665603ULL;
        for(int l=0;l<2;l++)for(auto tile:s.tiles[l]){hash=(hash^tile)*1099511628211ULL;if(tile!=0xFFFF){any=true;if(tile&0x5000){solid=true;int angle=a.bank->info[0][tile&4095].floorAngle;if(angle&&(angle<64||angle>192)){slope=true;if(angle>192)rising++;else falling++;}if(angle==64||angle==128||angle==192){walls++;slope=true;}}}}
        if(!any)continue;
        auto section=s;section.sourceX=x;section.sourceY=y;section.name="All - section "+std::to_string(x/8+1)+","+std::to_string(y/8+1);allSections.push_back(std::move(section));
        if(std::find(hashes.begin(),hashes.end(),hash)!=hashes.end())continue;hashes.push_back(hash);s.sourceX=x;s.sourceY=y;s.name=std::string(!solid?"Scenery":!slope?"Flat / solid ground":rising&&falling?"Curves / mixed slopes":rising?"Ramp rises right":falling?"Ramp rises left":"Walls / ceilings")+" - section "+std::to_string(x/8+1)+","+std::to_string(y/8+1);addStamp(a,std::move(s),!solid?2:slope?1:0);
    }
    for(int c=0;c<3;c++)std::stable_sort(a.categories[c].begin(),a.categories[c].end(),[&](int left,int right){auto&l=a.stamps[left];auto&r=a.stamps[right];auto ln=l.name.substr(0,l.name.find(" - section")),rn=r.name.substr(0,r.name.find(" - section"));return ln!=rn?ln<rn:l.sourceY!=r.sourceY?l.sourceY<r.sourceY:l.sourceX<r.sourceX;});
    if(index==0){naturalPieces(a,low,high);auto quarter=nativeRamp(a,low,high,true);addStamp(a,quarter,3);auto reverse=mirrorStamp(quarter);reverse.name="Window ramp up left";addStamp(a,std::move(reverse),3);auto wide=nativeRamp(a,low,high,false);addStamp(a,wide,3);auto wideLeft=mirrorStamp(wide);wideLeft.name="Grass connector ramp up left";addStamp(a,std::move(wideLeft),3);auto loop=extract(low,high,332,22,24,22);loop.name="Complete loop";loop.sourceX=332;loop.sourceY=22;int floor,angle;if(grassFloor(*a.bank,low,high,332*16+8,624,&floor,&angle))loop.lowY=floor-22*16;else loop.lowY=352;for(int l=0;l<2;l++)for(int y=0;y<22;y++)for(int x=0;x<loop.w;x++){uint16 t=loop.tiles[l][x+y*loop.w];if(t!=0xFFFF&&((x<4||x>=20)||(!(t&0xF000)&&greenCount(*a.bank,t)>8)))loop.tiles[l][x+y*loop.w]=0xFFFF;}loop.lowY=loopInnerFloor(loop,*a.bank);PrintLog(PRINT_NORMAL,"LOOP inner floor=%d",loop.lowY);auto invertedLoop=invertStamp(loop);addStamp(a,std::move(loop),3);invertedLoop.name="Complete loop - upside down";invertedLoop.loopFlip=1;auto opening=extract(low,high,80,44,48,24);opening.name="Opening valley - complete scenery";opening.sourceX=80;opening.sourceY=44;opening.lowY=200;addStamp(a,std::move(opening),3);auto upsideRight=invertStamp(quarter);upsideRight.name="Window ramp upside down - right";addStamp(a,upsideRight,3);auto upsideLeft=mirrorStamp(upsideRight);upsideLeft.name="Window ramp upside down - left";addStamp(a,std::move(upsideLeft),3);addStamp(a,std::move(invertedLoop),3);}
    a.sourceWidth=width*16;a.sourceHeight=height*16;loadEditorFeatures(a);
    if(index==0){int left=100000,right=0,top=100000,bottom=0;for(auto&f:a.features)if(f.type==1){left=std::min(left,f.x-f.a/2-32);right=std::max(right,f.x+f.a/2+32);top=std::min(top,f.y-abs(f.b)-32);bottom=std::max(bottom,f.y+abs(f.b)+32);}if(right>left){left/=16;top/=16;int w=(right+15)/16-left,h=(bottom+15)/16-top;auto s=extract(low,high,left,top,w,h);s.sourceX=left;s.sourceY=top;s.name="Corkscrew track";addStamp(a,std::move(s),3);}}

    std::stable_sort(allSections.begin(),allSections.end(),[](const EditorStamp&l,const EditorStamp&r){return l.sourceX!=r.sourceX?l.sourceX<r.sourceX:l.sourceY<r.sourceY;});
    for(auto&section:allSections){section.name="All - Section "+std::to_string(section.sourceX/8+1)+", row "+std::to_string(section.sourceY/8+1);addStamp(a,std::move(section),4);}
    PrintLog(PRINT_NORMAL,"BUILDER %d %s %s: %d floors, %d slopes, %d scenery, %d easy",index,a.zone,a.label,(int)a.categories[0].size(),(int)a.categories[1].size(),(int)a.categories[2].size(),(int)a.categories[3].size());return true;
}
extern "C" __declspec(dllexport) int Desktop_EditorActCount(){return ACTS;}
extern "C" __declspec(dllexport) const char*Desktop_EditorActZone(int n){return n>=0&&n<ACTS?acts[n].zone:"";}
extern "C" __declspec(dllexport) const char*Desktop_EditorActName(int n){return n>=0&&n<ACTS?acts[n].label:"";}
extern "C" __declspec(dllexport) int Desktop_EditorSelectAct(int n){if(!loadAct(n))return 0;currentAct=n;return 1;}
extern "C" __declspec(dllexport) int Desktop_EditorCapture(){memset(&world,0,sizeof(world));memset(world.tiles,0xFF,sizeof(world.tiles));currentAct=0;loadAct(0);return acts[0].stamps.size();}
extern "C" __declspec(dllexport) int Desktop_EditorCount(int c){return c>=0&&c<5?acts[currentAct].categories[c].size():0;}
extern "C" __declspec(dllexport) int Desktop_EditorStamp(int c,int v){auto&a=acts[currentAct];if(c<0||c>4||a.categories[c].empty())return -1;v%=a.categories[c].size();return a.categories[c][v];}
extern "C" __declspec(dllexport) const char*Desktop_EditorStampName(int id){auto&a=acts[currentAct];return id>=0&&id<(int)a.stamps.size()?a.stamps[id].name.c_str():"";}
extern "C" __declspec(dllexport) int Desktop_EditorSize(int id,int*out){auto&a=acts[currentAct];if(id<0||id>=(int)a.stamps.size())return 0;auto&s=a.stamps[id];out[0]=s.w*16;out[1]=s.h*16;out[2]=s.ramp;return 1;}
extern "C" __declspec(dllexport) int Desktop_EditorAnchor(int id,int*out){auto&a=acts[currentAct];if(id<0||id>=(int)a.stamps.size())return 0;auto&s=a.stamps[id];out[0]=s.highX;out[1]=s.highY;out[2]=s.ramp>0?8:s.w*16-8;out[3]=s.lowY;return 1;}
extern "C" __declspec(dllexport) int Desktop_EditorLoops(int*out,int capacity){int n=0;for(auto&loop:world.loops)if(loop.owner && n<capacity){out[n*3]=loop.x;out[n*3+1]=loop.y;out[n*3+2]=loop.owner<0;n++;}return n;}
extern "C" __declspec(dllexport) void Desktop_EditorPaint(int id,int tx,int ty){editorRevision++;rigsDirty=true;auto&a=acts[currentAct];if(id<-1||id>=(int)a.stamps.size())return;int w=id<0?8:a.stamps[id].w,h=id<0?8:a.stamps[id].h;if(id>=0){int needed=0,free=0;for(auto&n:world.overlaps)free+=!n.owner;for(int l=0;l<2;l++)for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(a.stamps[id].tiles[l][x+y*w]!=65535){if(!worldTileRange(tx+x,ty+y))return;if(!gridTile(tx+x,ty+y)||world.tiles[l][tx+x+(ty+y)*256]!=65535)needed++;}int freeFeatures=0;for(auto&f:world.features)freeFeatures+=!f.owner;if(needed>free||world.nextOwner>=65535||placeEditorFeatures(a,a.stamps[id],1,tx,ty,false)>freeFeatures)return;}
uint16 owner=++world.nextOwner;if(!owner)owner=++world.nextOwner;
    if(id>=0)placeEditorFeatures(a,a.stamps[id],owner,tx,ty);
    if(id>=0&&(a.stamps[id].name=="Complete loop"||a.stamps[id].loopFlip)){for(auto&loop:world.loops)if(!loop.owner){loop.owner=a.stamps[id].loopFlip?-(int)owner:owner;loop.x=tx*16;loop.y=ty*16;break;}}
    for(int l=0;l<2;l++)for(int y=0;y<h;y++)for(int x=0;x<w;x++)if((id>=0&&worldTileRange(tx+x,ty+y))||gridTile(tx+x,ty+y)){int cell=tx+x+(ty+y)*256;if(id<0){uint16 old=world.owner[l][cell];if(old)removeTerrainOwner(old);continue;}uint16 tile=a.stamps[id].tiles[l][x+y*w];if(tile==65535)continue;placeWorldTile(l,tx+x,ty+y,tile,a.stamps[id].bankCode>=0?a.stamps[id].bankCode:currentAct,owner,x==a.stamps[id].highX/16&&y<a.stamps[id].hiddenRows);}}
extern "C" __declspec(dllexport) int Desktop_EditorOwnerAt(int,int);
extern "C" __declspec(dllexport) int Desktop_EditorEraseAt(int x,int y){editorRevision++;rigsDirty=true;if(x<0||x>=4096||y<0||y>=1024)return 0;int cell=(x>>4)+((y>>4)<<8);uint16 owner=Desktop_EditorOwnerAt(x,y);if(!owner)return 0;for(auto&p:world.placements)if(p.owner==owner)p.owner=0;for(auto&loop:world.loops)if(abs(loop.owner)==owner)loop.owner=0;for(auto&f:world.features)if(f.owner==owner)f.owner=0;
    removeTerrainOwner(owner);return 1;}
extern "C" __declspec(dllexport) int Desktop_EditorOwnerAt(int x,int y){rebuildRigs();uint16 best=0;
auto probe=[&](int xx,int yy,uint16 only){if(xx<0||xx>=4096||yy<0||yy>=1024)return;int cell=(xx>>4)+(yy>>4)*256;for(int l=0;l<2;l++)eachCellTile(l,cell,[&](uint16 t,uint8 act,uint16 owner,uint8 hidden){if(hidden||owner<=best||(only?owner!=only:rigFor(owner)!=nullptr))return true;auto*b=getBank(act);int px=xx&15,py=yy&15;if(t&1024)px=15-px;if(t&2048)py=15-py;if(b&&b->pixels[(t&1023)*256+py*16+px])best=owner;return true;});};
probe(x,y,0);for(auto&r:rampRigs)if(x>=r.l+r.ox+(r.side<0)&&x<r.r+r.ox-(r.side>0)&&y>=r.t+r.oy&&y<r.b+r.oy)probe(x-r.ox,y-r.oy,r.owner);return best;}
// Move the selected owner to the highest draw priority without growing owner IDs.
static uint16 promoteTerrainOwner(uint16 selected){
 uint16 top=(uint16)world.nextOwner;if(selected==top)return selected;
 auto promote=[&](uint16 id)->uint16{return id==selected?top:(id>selected?id-1:id);};
 for(int l=0;l<2;l++)for(int c=0;c<16384;c++)world.owner[l][c]=promote(world.owner[l][c]);
 for(auto&n:world.overlaps)n.owner=promote(n.owner);
 for(auto&n:world.loops)if(n.owner)n.owner=(n.owner<0?-1:1)*promote((uint16)abs(n.owner));
 for(auto&n:world.placements)n.owner=promote((uint16)n.owner);
 for(auto&n:world.features)n.owner=promote(n.owner);
 editorRevision++;overlapRevision=0;rigsDirty=true;return top;
}
extern "C" __declspec(dllexport) int Desktop_EditorDragBegin(int x,int y){dragOwner=Desktop_EditorOwnerAt(x,y);if(!dragOwner)return 0;dragOwner=promoteTerrainOwner(dragOwner);dragOffsetX=dragOffsetY=0;dragCells.clear();dragMouseX=x;dragMouseY=y;dragMinX=256;dragMinY=64;dragMaxX=dragMaxY=0;
for(int l=0;l<2;l++)for(int c=0;c<16384;c++)eachCellTile(l,c,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(owner==dragOwner){int tx=c&255,ty=c/256;dragCells.push_back({l,tx,ty,tile,act,hidden});dragMinX=std::min(dragMinX,tx);dragMinY=std::min(dragMinY,ty);dragMaxX=std::max(dragMaxX,tx);dragMaxY=std::max(dragMaxY,ty);}return true;});
for(auto&n:world.overlaps)if(n.owner==dragOwner&&(n.flags&4)){int tx=offGridX(n),ty=offGridY(n);dragCells.push_back({n.flags&1,tx,ty,n.tile,n.act,(uint8)((n.flags>>1)&1)});dragMinX=std::min(dragMinX,tx);dragMinY=std::min(dragMinY,ty);dragMaxX=std::max(dragMaxX,tx);dragMaxY=std::max(dragMaxY,ty);}
removeTerrainOwner(dragOwner);dragBase=world;for(auto&c:dragCells)placeWorldTile(c.layer,c.x,c.y,c.tile,c.act,dragOwner,c.hidden);editorRevision++;rigsDirty=true;return dragOwner;}
// Keep one real tile cell reachable, including at corners of sparse pieces.
static void keepDraggedTileVisible(int&dx,int&dy){
 int width=std::max(16,wrapWidth>0?wrapWidth:screens[0].size.x),height=std::max(16,screens[0].size.y),right=(width-16)/16,bottom=(height-16)/16;
 dx=std::max(-dragMaxX,std::min(right-dragMinX,dx));dy=std::max(-dragMaxY,std::min(bottom-dragMinY,dy));
 int bestX=dx,bestY=dy;int64_t best=INT64_MAX;for(auto&c:dragCells){if(c.hidden)continue;auto*b=getBank(c.act);if(!b)continue;bool visible=false;for(int n=0;n<256&&!visible;n++)visible=b->pixels[(c.tile&1023)*256+n]!=0;if(!visible)continue;int x=std::max(-c.x,std::min(right-c.x,dx)),y=std::max(-c.y,std::min(bottom-c.y,dy));int64_t cost=(int64_t)(x-dx)*(x-dx)+(int64_t)(y-dy)*(y-dy);if(cost<best){best=cost;bestX=x;bestY=y;}if(!cost)break;}dx=bestX;dy=bestY;
}
extern "C" __declspec(dllexport) void Desktop_EditorDragMove(int x,int y){if(!dragOwner)return;int dx=(int)std::lround((x-dragMouseX)/16.0),dy=(int)std::lround((y-dragMouseY)/16.0);dx=std::max(-512,std::min(512,dx));dy=std::max(-512,std::min(512,dy));keepDraggedTileVisible(dx,dy);int needed=0,free=0;for(auto&n:dragBase.overlaps)free+=!n.owner;for(auto&c:dragCells){int tx=c.x+dx,ty=c.y+dy;if(!worldTileRange(tx,ty))return;if(!gridTile(tx,ty)||dragBase.tiles[c.layer][tx+ty*256]!=65535)needed++;}if(needed>free)return;if(dx==dragOffsetX&&dy==dragOffsetY)return;editorRevision++;rigsDirty=true;dragOffsetX=dx;dragOffsetY=dy;world=dragBase;overlapRevision=0;for(auto&c:dragCells){placeWorldTile(c.layer,c.x+dx,c.y+dy,c.tile,c.act,dragOwner,c.hidden);}for(auto&loop:world.loops)if(abs(loop.owner)==dragOwner){loop.x+=dx*16;loop.y+=dy*16;}for(auto&f:world.features)if(f.owner==dragOwner){f.x+=dx*16;f.y+=dy*16;}}
extern "C" __declspec(dllexport) int Desktop_EditorDragInfo(int*out){if(!dragOwner)return 0;rebuildRigs();auto*r=rigFor(dragOwner);int ox=r?r->ox:0,oy=r?r->oy:0;out[0]=(dragMinX+dragOffsetX)*16+ox;out[1]=(dragMinY+dragOffsetY)*16+oy;out[2]=(dragMaxX+dragOffsetX+1)*16+ox;out[3]=(dragMaxY+dragOffsetY+1)*16+oy;out[4]=r?r->side*(r->inverted?2:1):0;return 1;}
extern "C" __declspec(dllexport) void Desktop_EditorDragSnap(int side,int edge,int freeY){if(!dragOwner)return;int originX=edge-(side>0?79:1),originY=freeY-(abs(side)==2?0:64);int targetX=(int)std::lround(originX/16.0),targetY=(int)std::lround(originY/16.0);Desktop_EditorDragMove(dragMouseX+(targetX-dragMinX)*16,dragMouseY+(targetY-dragMinY)*16);setPlacement(dragOwner,originX-targetX*16,originY-targetY*16);rigsDirty=true;}
extern "C" __declspec(dllexport) void Desktop_EditorDragEnd(){dragOwner=0;dragCells.clear();}
extern "C" __declspec(dllexport) void Desktop_EditorClear(){editorRuntimeMissing.clear();editorRevision++;rigsDirty=true;rampRigs.clear();memset(rigIndices,0,sizeof(rigIndices));memset(&world,0,sizeof(world));memset(world.tiles,0xFF,sizeof(world.tiles));}
extern "C" __declspec(dllexport) void*Desktop_EditorData(){return &world;}
extern "C" __declspec(dllexport) int Desktop_EditorDataSize(){return sizeof(world);}
extern "C" __declspec(dllexport) int Desktop_EditorPreviousDataSize(){return offsetof(EditorWorld,features);}
extern "C" __declspec(dllexport) int Desktop_EditorOlderDataSize(){return offsetof(EditorWorld,overlaps);}
extern "C" __declspec(dllexport) int Desktop_EditorLegacyDataSize(){return offsetof(EditorWorld,placements);}
extern "C" __declspec(dllexport) void Desktop_EditorAlignLast(int ox,int oy){rebuildRigs();if(rigFor(world.nextOwner)){setPlacement(world.nextOwner,ox,oy);rigsDirty=true;}}
static void trimLegacyRamps(){std::vector<uint16>owners;for(int l=0;l<2;l++)for(int c=0;c<16384;c++)if(world.hidden[l][c]&&world.owner[l][c]&&std::find(owners.begin(),owners.end(),world.owner[l][c])==owners.end())owners.push_back(world.owner[l][c]);for(auto owner:owners){int minx=256,miny=64,maxx=-1,maxy=-1;for(int l=0;l<2;l++)for(int c=0;c<16384;c++)if(world.owner[l][c]==owner&&world.act[l][c]==0&&world.tiles[l][c]!=65535){int id=world.tiles[l][c]&1023;if(id>=380&&id<=385){minx=std::min(minx,c&255);maxx=std::max(maxx,c&255);miny=std::min(miny,c/256);maxy=std::max(maxy,c/256);}}if(maxx-minx!=4||maxy-miny!=3)continue;for(int l=0;l<2;l++)for(int c=0;c<16384;c++)if(world.owner[l][c]==owner){if(world.hidden[l][c]||(c&255)<minx||(c&255)>maxx||c/256<miny||c/256>maxy){world.tiles[l][c]=65535;world.owner[l][c]=0;}world.hidden[l][c]=0;}}}
extern "C" __declspec(dllexport) void Desktop_EditorRefresh(){editorRuntimeMissing.clear();for(auto&f:world.features)if(f.type==6)f.owner=0;overlapRevision=0;editorRevision++;rigsDirty=true;rampRigs.clear();trimLegacyRamps();if(!world.nextOwner){for(int cy=0;cy<64;cy+=8)for(int cx=0;cx<256;cx+=8){uint16 owner=++world.nextOwner;for(int l=0;l<2;l++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)if(world.tiles[l][cx+x+((cy+y)<<8)]!=0xFFFF)world.owner[l][cx+x+((cy+y)<<8)]=owner;}}for(int l=0;l<2;l++)for(int n=0;n<16384;n++)if(world.tiles[l][n]!=0xFFFF){int act=world.act[l][n];if(act==128){loadAct(0);}else if(act>=ACTS||!loadAct(act))world.tiles[l][n]=0xFFFF;}for(auto&n:world.overlaps)if(n.owner){if(n.act==128)loadAct(0);else if(n.act>=ACTS||!loadAct(n.act))n.owner=0;}rebuildOverlapHeads();restoreEditorFeatures();}
extern "C" __declspec(dllexport) void Desktop_EditorCaption(const char*t,int x,int y){DrawDevString(t,x,y,ALIGN_LEFT,0xFFFFFF);}
static bool editorWaterHasRegions;static bool editorWaterEnabled=true;static void editorWaterCache();
static bool editorWaterCellHasRegion(int);
static uint16 editorWaterTileColor(int,int,int,uint16,EditorBank*);
static void drawTile(EditorBank&b,uint16 tile,int x,int y,int clipMin=-99999,int clipMax=99999){if(tile==0xFFFF)return;uint8*source=&b.pixels[(tile&1023)*256];for(int yy=0;yy<16;yy++){int sy=y+yy;if(sy<0||sy>=currentScreen->size.y)continue;for(int xx=0;xx<16;xx++){int sx=x+xx;int px=tile&1024?15-xx:xx,py=tile&2048?15-yy:yy;uint8 color=source[py*16+px];if(color&&sx>=clipMin&&sx<clipMax&&sx>=0&&sx<currentScreen->size.x)currentScreen->frameBuffer[sy*currentScreen->pitch+sx]=editorWaterHasRegions?editorWaterTileColor(sx,sy,color,b.palette[color],&b):b.palette[color];}}}
extern "C" __declspec(dllexport) void Desktop_EditorRenderReference(int*r){editorWaterCache();r[0]=currentScreen->size.x;r[1]=currentScreen->size.y;r[2]=r[3]=0;rebuildRigs();
struct DrawTile{int x,y,layer;uint16 tile,owner;uint8 act;};static std::vector<DrawTile>drawTiles;static uint32 revision;
if(revision!=editorRevision){revision=editorRevision;drawTiles.clear();for(int l=0;l<2;l++)for(int c=0;c<16384;c++)eachCellTile(l,c,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(!hidden)drawTiles.push_back({(c&255)*16,(c/256)*16,l,tile,owner,act});return true;});std::stable_sort(drawTiles.begin(),drawTiles.end(),[](const DrawTile&a,const DrawTile&b){return a.owner!=b.owner?a.owner<b.owner:a.layer<b.layer;});}
int tvOwner=-1;bool tvDrawn=false;for(auto&t:drawTiles){if(tvOwner!=t.owner){if(tvOwner>=0){if(!tvDrawn)editorBackgroundTVDrawOwner(tvOwner,1);editorBackgroundTVDrawOwner(tvOwner,3);}tvOwner=t.owner;tvDrawn=false;editorBackgroundTVDrawOwner(tvOwner,0);}if(t.layer==1&&!tvDrawn){editorBackgroundTVDrawOwner(tvOwner,1);tvDrawn=true;}auto*b=getBank(t.act);if(!b)continue;auto*rig=rigFor(t.owner);int ox=rig?rig->ox:0,oy=rig?rig->oy:0;drawTile(*b,t.tile,t.x+ox,t.y+oy,rig&&rig->side<0?rig->l+ox+1:-99999,rig&&rig->side>0?rig->r+ox-1:99999);r[0]=std::min(r[0],t.x+ox);r[1]=std::min(r[1],t.y+oy);r[2]=std::max(r[2],t.x+ox+16);r[3]=std::max(r[3],t.y+oy+16);}if(tvOwner>=0){if(!tvDrawn)editorBackgroundTVDrawOwner(tvOwner,1);editorBackgroundTVDrawOwner(tvOwner,3);}}
#include "desktop-editor-render-cache.inc"
extern "C" __declspec(dllexport) void Desktop_EditorPreview(int id,int x,int y){auto&a=acts[currentAct];if(id<0||id>=(int)a.stamps.size())return;auto&s=a.stamps[id];editorBackgroundTVPreview(s,x,y,0);for(int l=0;l<2;l++){if(l==1)editorBackgroundTVPreview(s,x,y,1);for(int yy=0;yy<s.h;yy++)for(int xx=0;xx<s.w;xx++)if(!(xx==s.highX/16&&yy<s.hiddenRows))drawTile(*getBank(s.bankCode>=0?s.bankCode:currentAct),s.tiles[l][xx+yy*s.w],x+xx*16,y+yy*16,s.ramp<0?x+1:-99999,s.ramp>0?x+s.w*16-1:99999);}editorBackgroundTVPreview(s,x,y,3);}
static bool rampPixel(const RampRig&,int,int,int,TileInfo*);
extern "C" __declspec(dllexport) int Desktop_RiderArenaFloor(int,int*,int*);
extern "C" __declspec(dllexport) int Desktop_BossArenaFloor(int,int,int,int,int*,int*);
extern "C" __declspec(dllexport) int Desktop_EditorFloor(int x,int from,int to,int plane,int*height,int*angle){x=periodicX(x);if(x<0||x>=4096)return 0;int best=0x7FFFFFFF,bestAngle=0,bossHeight,bossAngle;if(Desktop_RiderArenaFloor(x,&bossHeight,&bossAngle)&&bossHeight>=from&&bossHeight<=to){best=bossHeight;bestAngle=bossAngle;}if(Desktop_BossArenaFloor(x,from,to,plane,&bossHeight,&bossAngle)&&bossHeight<best){best=bossHeight;bestAngle=bossAngle;}for(auto&r:rampRigs){if(x<r.l+r.ox||x>=r.r+r.ox)continue;for(int y=std::max(from,r.t+r.oy);y<=std::min(to,r.b+r.oy-1);y++){TileInfo info;if(rampPixel(r,x,y,plane&1,&info)){if((info.floorAngle<64||info.floorAngle>192)&&y<best){best=y;bestAngle=info.floorAngle;}break;}}}
    for(int l=0;l<2;l++)for(int ty=std::max(0,from/16-1);ty<=std::min(63,to/16+1);ty++){int cell=(x>>4)+(ty<<8);eachCellTile(l,cell,[&](uint16 t,uint8 act,uint16 owner,uint8 hidden){if(rigFor(owner)||!(t&(plane?0x4000:0x1000)))return true;auto*b=getBank(act);if(!b)return true;int mask=b->masks[plane&1][t&4095].floorMasks[x&15],a=b->info[plane&1][t&4095].floorAngle,y=ty*16+mask;if(mask!=255&&y>=from&&y<=to&&y<best&&(a<64||a>192)){best=y;bestAngle=a;}return true;});}
    if(best==0x7FFFFFFF)return 0;*height=best;*angle=bestAngle;return 1;}
// A shifted ramp and the window it joins share Mania's normal sensor collision path.
static bool rampPixel(const RampRig&r,int x,int y,int plane,TileInfo*info){
 x-=r.ox;y-=r.oy;if(x<r.l+(r.side<0)||x>=r.r-(r.side>0)||y<r.t||y>=r.b)return false;
 bool hit=false;for(int l=1;l>=0;l--){int cell=(x>>4)+(y>>4)*256;eachCellTile(l,cell,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(owner!=r.owner||!(tile&(plane?0x4000:0x1000)))return true;auto*b=getBank(act);if(!b)return true;auto&m=b->masks[plane][tile&4095];int floor=m.floorMasks[x&15],roof=m.roofMasks[x&15];if(floor!=255&&roof!=255&&(y&15)>=floor&&(y&15)<=roof){if(info)*info=b->info[plane][tile&4095];hit=true;return false;}return true;});if(hit)return true;}return false;
}
static bool classicPixel(int layer,int px,int py,int plane,TileInfo*info,int*flags){px=periodicX(px);if(px<0||px>=4096||py<0||py>=1024)return false;int cell=(px>>4)+(py>>4)*256;bool hit=false;eachCellTile(layer,cell,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(rigFor(owner)||!(tile&(plane?0xC000:0x3000)))return true;auto*b=getBank(act);if(!b)return true;auto&m=b->masks[plane][tile&4095];int floor=m.floorMasks[px&15],roof=m.roofMasks[px&15];if(floor==255||roof==255||(py&15)<floor||(py&15)>roof)return true;*info=b->info[plane][tile&4095];*flags|=tile&0xF000;hit=true;return false;});return hit;}
#include "desktop-editor-spz2-reels.inc"
extern "C" __declspec(dllexport) int Desktop_EditorMove(void*player,void*outer,void*inner){EditorProfileScope profile(0);
 rebuildOverlapHeads();auto*e=(Entity*)player;auto*box=(Hitbox*)outer;if(!e||!box||!inner||!e->tileCollisions)return 0;int x=e->position.x>>16,y=e->position.y>>16,originX=((x>>4)-7)*16,originY=((y>>4)-7)*16;
 struct Saved{CollisionMask masks[2];TileInfo info[2];};static Saved saved[4096];int count=0;bool nearTerrain=false;memset(collisionLayout,255,sizeof(collisionLayout));
 struct NearRamp{const RampRig*rig;int dx;};struct NearWindow{int index,dx;};static std::vector<NearRamp>nearRamps;static std::vector<NearWindow>nearWindows;nearRamps.clear();nearWindows.clear();
 static std::vector<int>nearReels;nearReels.clear();for(int n=0;n<(int)spz2Reels.size();n++){auto&r=spz2Reels[n];if(originX<r[0]+64&&originX+240>r[0]-64&&originY<r[1]+64&&originY+240>r[1]-64)nearReels.push_back(n);}
 std::stable_sort(nearReels.begin(),nearReels.end(),[&](int a,int b){auto&l=spz2Reels[a];auto&r=spz2Reels[b];return abs(x-l[0])+abs(y-l[1])<abs(x-r[0])+abs(y-r[1]);});
 const int nativeReelCount=std::min(4,(int)nearReels.size());static std::vector<int>fallbackReels;fallbackReels.assign(nearReels.begin()+nativeReelCount,nearReels.end());static std::vector<int>nearInverters;nearInverters.clear();for(int n=0;n<(int)spz2Inverters.size();n++){auto&r=spz2Inverters[n];if(originX<r[0]+r[2]&&originX+240>r[0]-r[2]&&originY<r[1]+r[3]&&originY+240>r[1]-r[3])nearInverters.push_back(n);}
 int repeats=wrapEnabled&&wrapWidth>0?1:0;for(int repeat=-repeats;repeat<=repeats;repeat++){int dx=repeat*wrapWidth;for(auto&r:rampRigs)if(originX<r.r+r.ox+dx&&originX+240>r.l+r.ox+dx&&originY<r.b+r.oy&&originY+240>r.t+r.oy)nearRamps.push_back({&r,dx});if(e->onGround)for(int n=0;n<windowCount;n++)if(originX<windowRects[n][2]+dx&&originX+240>windowRects[n][0]+dx&&originY<windowRects[n][3]&&originY+240>windowRects[n][1])nearWindows.push_back({n,dx});}
 auto add=[&](int layer,int cx,int cy,int flags,CollisionMask*m,TileInfo*i){if(count>=4096)return;for(int p=0;p<2;p++){saved[count].masks[p]=collisionMasks[p][count];saved[count].info[p]=tileInfo[p][count];collisionMasks[p][count]=m[p];tileInfo[p][count]=i[p];}collisionLayout[layer][cx+cy*32]=flags|count++;int px=originX+cx*16,py=originY+cy*16,fx=x+(e->velocity.x>>16),fy=y+box->bottom+(e->velocity.y>>16);if(px<=std::max(x,fx)+24&&px+16>=std::min(x,fx)-24&&py<=std::max(y+box->bottom,fy)+24&&py+16>=std::min(y+box->top,fy)-24)nearTerrain=true;};
 for(int cy=0;cy<15;cy++)for(int cx=0;cx<15;cx++){int px=originX+cx*16,py=originY+cy*16;for(int layer=0;layer<4;layer++){
  bool classic=layer<2,edge=wrapEnabled&&(px<0||px+16>wrapWidth);
  if(classic&&!edge&&px>=0&&px<4096&&py>=0&&py<1024&&!overlapHeads[layer][(px>>4)+(py>>4)*256]){if(px<0||px>=4096||py<0||py>=1024)continue;int cell=(px>>4)+(py>>4)*256;uint16 tile=world.tiles[layer][cell];if(tile==65535||!(tile&0xF000)||rigFor(world.owner[layer][cell])||editorRuntimeMissing.count(runtimeTileKey(layer,cell,world.owner[layer][cell])))continue;auto*b=getBank(world.act[layer][cell]);if(!b)continue;CollisionMask m[2]={b->masks[0][tile&4095],b->masks[1][tile&4095]};TileInfo i[2]={b->info[0][tile&4095],b->info[1][tile&4095]};add(layer,cx,cy,tile&0xF000,m,i);continue;}
  bool screenWall=layer==3&&screenWallsEnabled&&!wrapEnabled&&wrapWidth>0&&e->onGround&&(px<0||px+16>wrapWidth);
  bool eligible=classic||screenWall||(layer==2&&(!fallbackReels.empty()||!nearInverters.empty()));if(layer==2)for(auto&r:nearRamps)if(px<r.rig->r+r.rig->ox+r.dx&&px+16>r.rig->l+r.rig->ox+r.dx&&py<r.rig->b+r.rig->oy&&py+16>r.rig->t+r.rig->oy){eligible=true;break;}if(layer==3)for(auto&w:nearWindows){int*n=windowRects[w.index];if(px<n[2]+w.dx&&px+16>n[0]+w.dx&&py<n[3]&&py+16>n[1]){eligible=true;break;}}if(!eligible)continue;
  CollisionMask masks[2];TileInfo infos[2];bool any=false;int flags=classic?0:0xF000;memset(masks,255,sizeof(masks));for(int p=0;p<2;p++){bool solid[16][16]={};TileInfo info={0,192,64,128,0};bool angleFound=false;for(int yy=0;yy<16;yy++)for(int xx=0;xx<16;xx++){int sx=px+xx,sy=py+yy;bool occupied=false;TileInfo sample;
   if(classic){occupied=classicPixel(layer,sx,sy,p,&sample,&flags);if(occupied&&!angleFound&&(sample.floorAngle||sample.roofAngle!=128)){info=sample;angleFound=true;}}
   else if(layer==2){for(auto&r:nearRamps)if(rampPixel(*r.rig,sx-r.dx,sy,p,&sample)){occupied=true;if(!angleFound&&(r.rig->inverted?sample.roofAngle!=128:sample.floorAngle!=0)){info=sample;angleFound=true;}break;}if(!occupied&&!fallbackReels.empty())occupied=spz2ReelPixel(sx,sy,p,fallbackReels,&sample);if(!occupied)for(int id:nearInverters){auto&r=spz2Inverters[id];if(sx>=r[0]-r[2]&&sx<r[0]+r[2]&&sy>=r[1]-r[3]&&sy<r[1]+r[3]){occupied=true;sample={0,192,64,128,0};break;}}if(occupied&&!angleFound){info=sample;angleFound=true;}}
   else {occupied=screenWall&&sy>=0&&sy<screens[0].size.y&&(sx<0||sx>=wrapWidth);if(!occupied)for(auto&w:nearWindows){int*n=windowRects[w.index];if(sx>=n[0]+w.dx&&sx<n[2]+w.dx&&sy>=n[1]&&sy<n[3]){occupied=true;break;}}}
   solid[yy][xx]=occupied;any|=occupied;
  }for(int a=0;a<16;a++)for(int b=0;b<16;b++){if(solid[b][a]){if(masks[p].floorMasks[a]==255)masks[p].floorMasks[a]=b;masks[p].roofMasks[a]=b;}if(solid[a][b]){if(masks[p].lWallMasks[a]==255)masks[p].lWallMasks[a]=b;masks[p].rWallMasks[a]=b;}}infos[p]=info;}if(any)add(layer,cx,cy,flags,masks,infos);
 }}
 // Preserve each reel's original tile boundaries and angles at its actual pixel
 // origin. Re-rasterizing these curved masks on the actor's grid caused jitter.
 static uint16 reelLayout[4][64];int reelLayers=0;struct SavedLayer{uint16*layout;uint16 xsize,ysize;uint8 widthShift;Vector2 position;};SavedLayer oldLayers[LAYER_COUNT];for(int l=0;l<LAYER_COUNT;l++)oldLayers[l]={tileLayers[l].layout,tileLayers[l].xsize,tileLayers[l].ysize,tileLayers[l].widthShift,tileLayers[l].position};
 if(acts[5].bank&&!spz2ReelLayer.tiles.empty())for(int q=0;q<nativeReelCount;q++){auto&r=spz2Reels[nearReels[q]];std::fill(reelLayout[q],reelLayout[q]+64,65535);for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){uint16 t=sourceTile(&spz2ReelLayer,xx+4,yy+4);if(t==65535||!(t&0xF000)||count>=4096)continue;auto&bank=*acts[5].bank;for(int p=0;p<2;p++){saved[count].masks[p]=collisionMasks[p][count];saved[count].info[p]=tileInfo[p][count];collisionMasks[p][count]=bank.masks[p][t&4095];tileInfo[p][count]=bank.info[p][t&4095];}reelLayout[q][xx+yy*8]=(t&0xF000)|count++;}int l=4+q;tileLayers[l].layout=reelLayout[q];tileLayers[l].xsize=tileLayers[l].ysize=8;tileLayers[l].widthShift=3;tileLayers[l].position={r[0]-64,r[1]-64};reelLayers|=1<<l;nearTerrain=true;}
 if(nearTerrain){int oldMask=e->collisionLayers;for(int l=0;l<4;l++){tileLayers[l].layout=collisionLayout[l];tileLayers[l].xsize=tileLayers[l].ysize=32;tileLayers[l].widthShift=5;tileLayers[l].position={originX,originY};}e->collisionLayers=15|reelLayers;ProcessObjectMovement(e,(Hitbox*)outer,(Hitbox*)inner);e->collisionLayers=oldMask;}for(int l=0;l<LAYER_COUNT;l++){tileLayers[l].layout=oldLayers[l].layout;tileLayers[l].xsize=oldLayers[l].xsize;tileLayers[l].ysize=oldLayers[l].ysize;tileLayers[l].widthShift=oldLayers[l].widthShift;tileLayers[l].position=oldLayers[l].position;}
 for(int n=0;n<count;n++)for(int p=0;p<2;p++){collisionMasks[p][n]=saved[n].masks[p];tileInfo[p][n]=saved[n].info[p];}return nearTerrain?1:0;
}

extern "C" __declspec(dllexport) const char*Desktop_EditorActFolder(int n){return n>=0&&n<ACTS?acts[n].folder:"";}
extern "C" __declspec(dllexport) const char*Desktop_EditorActScene(int n){return n>=0&&n<ACTS?acts[n].scene:"";}

// Native LRZ3 arena ramp tiles, held separately from saved editor terrain.
struct RiderRamp {EditorStamp stamp;int x,y;std::vector<int>floor,angle;};
static std::vector<RiderRamp> riderRamps;
static std::vector<std::array<int,3>> riderMonitors;
static bool riderProfile(EditorStamp&s,EditorBank&b,std::vector<int>&floor,std::vector<int>&angle){
 floor.assign(s.w*16,-1);angle.assign(s.w*16,0);int valid=0;
 for(int x=0;x<s.w*16;x++)for(int y=0;y<s.h*16&&floor[x]<0;y++)for(int l=0;l<2;l++){
  uint16 t=s.tiles[l][(x>>4)+(y>>4)*s.w];if(t==65535)continue;
  for(int p=0;p<2;p++)if(t&(p?0xC000:0x3000)){int m=b.masks[p][t&4095].floorMasks[x&15],a=b.info[p][t&4095].floorAngle;if(m!=255&&(a<64||a>192)&&y%16>=m){floor[x]=y;angle[x]=a;valid++;break;}}
 }
 for(int x=0;x<s.w;x++){
  int surface=s.h;for(int k=0;k<16;k++)if(floor[x*16+k]>=0)surface=std::min(surface,floor[x*16+k]/16);
  for(int l=0;l<2;l++)for(int y=0;y<surface;y++)s.tiles[l][x+y*s.w]=65535;
 }
 return valid>=s.w*12;
}
extern "C" __declspec(dllexport) int Desktop_RiderArenaCreate(int*rects,int count){
 riderRamps.clear();riderMonitors.clear();if(!rects||!count)return 0;
 if(!loadAct(23))return 0;auto&a=acts[23];auto layers=readScene(a);const SourceLayer*low=nullptr,*high=nullptr;for(auto&l:layers){if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}if(!low)return 0;
 // The native charge triggers sit at 1580/2136, beneath the LRZ3 arena ramps.
 EditorStamp originals[2]={extract(low,high,96,32,14,17),extract(low,high,122,32,14,17)};
 for(int side=0;side<2;side++){std::vector<int>f,ang;if(!riderProfile(originals[side],*a.bank,f,ang)){PrintLog(PRINT_NORMAL,"RIDER ramp source unavailable side=%d",side);return 0;}}
 for(int n=0;n<std::min(count,8);n++){
  int left=rects[n*4],right=rects[n*4+1],floorY=rects[n*4+2];riderMonitors.push_back({left,right,floorY});
  for(int side=0;side<2;side++){RiderRamp ramp;ramp.stamp=originals[side];riderProfile(ramp.stamp,*a.bank,ramp.floor,ramp.angle);int base=0;for(int x=side?ramp.stamp.w*16-24:0;x<(side?ramp.stamp.w*16:24);x++)base=std::max(base,ramp.floor[x]);ramp.x=side?right-32-ramp.stamp.w*16:left+32;ramp.y=floorY-base;riderRamps.push_back(std::move(ramp));}
 }
 return riderRamps.size();
}
extern "C" __declspec(dllexport) int Desktop_RiderArenaFloor(int x,int*height,int*angle){
 int floor=-1;for(auto&m:riderMonitors)if(x>=m[0]&&x<m[1])floor=m[2];if(floor<0)return 0;*height=floor;*angle=0;
 for(auto&r:riderRamps){int dx=x-r.x;if(dx>=0&&dx<(int)r.floor.size()&&r.floor[dx]>=0&&r.y+r.floor[dx]<*height){*height=r.y+r.floor[dx];*angle=r.angle[dx];}}
 return 1;
}
extern "C" __declspec(dllexport) void Desktop_RiderArenaRender(int*bounds){
 bounds[0]=bounds[1]=100000;bounds[2]=bounds[3]=0;if(riderRamps.empty())return;auto&b=*acts[23].bank;
 for(auto&r:riderRamps){for(int l=0;l<2;l++)for(int y=0;y<r.stamp.h;y++)for(int x=0;x<r.stamp.w;x++)drawTile(b,r.stamp.tiles[l][x+y*r.stamp.w],r.x+x*16,r.y+y*16);bounds[0]=std::min(bounds[0],r.x);bounds[1]=std::min(bounds[1],r.y);bounds[2]=std::max(bounds[2],r.x+r.stamp.w*16);bounds[3]=std::max(bounds[3],r.y+r.stamp.h*16);}
}

#include "desktop-gunner-engine.inc"

#include "desktop-boss-arena-engine.inc"
#include "desktop-platform-engine.inc"

extern "C" __declspec(dllexport) void Desktop_RiderArenaComposite(int*bounds,uint32*rgba,uint16*packed,int alpha){
 bounds[0]=bounds[1]=100000;bounds[2]=bounds[3]=0;if(alpha<=0)return;Desktop_RiderArenaRender(bounds);if(alpha>=255||!rgba||!packed)return;
 for(auto&r:riderRamps)for(int y=std::max(0,r.y);y<std::min(currentScreen->size.y,r.y+r.stamp.h*16);y++)for(int x=std::max(0,r.x);x<std::min(currentScreen->size.x,r.x+r.stamp.w*16);x++){int n=y*currentScreen->pitch+x;uint16 src=currentScreen->frameBuffer[n];if(src==0xF81F)continue;int red=((src>>11)&31)*255/31*alpha/255,green=((src>>5)&63)*255/63*alpha/255,blue=(src&31)*255/31*alpha/255;uint16 c=(red>>3)<<11|(green>>2)<<5|(blue>>3);currentScreen->frameBuffer[n]=packed[n]=c;rgba[n]=(uint32)alpha<<24|red<<16|green<<8|blue;}
}

#include "desktop-woodrow-tree.inc"
#include "desktop-editor-water.inc"
#include "desktop-editor-overlap-tests.inc"

extern "C" __declspec(dllexport) int Desktop_EditorCPZNativeAudit(){
 int total=0;for(int act=2;act<=3;act++){if(!loadAct(act))return 0;int count=0;for(auto&f:acts[act].features)count+=f.type==5;PrintLog(PRINT_NORMAL,"CPZ native feature inventory act=%d count=%d",act-1,count);total+=count;}return total;
}

extern "C" __declspec(dllexport) int Desktop_EditorCPZNativeFixture(int kind){
 int act=kind==3?2:3;if(!loadAct(act))return 0;auto&a=acts[act];const char*name=kind==1?"StickyPlatform":kind==2||kind==4?"Syringe":kind==3?"TransportTube":kind==5?"TwistedTubes":"DNARiser";const EditorNativeObject*chosen=nullptr;loadEditorNativeObjects(act);
 for(auto&o:editorNativeObjects)if(o.act==act&&o.name==name){if(kind==4){bool tagged=false;for(auto&v:o.vars)if(editorHash(v.hash.data(),"tag")&&!v.bytes.empty()&&v.bytes[0]==3)tagged=true;if(!tagged)continue;}if(kind==3&&o.sourceSlot!=637)continue;chosen=&o;break;}if(!chosen)return 0;
 int x=(chosen->x>>16)/128*8,y=(chosen->y>>16)/128*8,w=8,h=8;if(kind==3){x=112;y=56;w=24;}if(kind==4){x=184;y=264;w=24;h=16;}if(kind==5){x=(chosen->x>>16)/16-8;y=(chosen->y>>16)/16-8;w=16;h=32;}
 auto layers=readScene(a);const SourceLayer*low=nullptr,*high=nullptr;for(auto&l:layers){if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}
 auto stamp=extract(low,high,x,y,w,h);stamp.sourceX=x;stamp.sourceY=y;stamp.name="CPZ native script fixture";a.stamps.push_back(std::move(stamp));int id=a.stamps.size()-1,old=currentAct;currentAct=act;Desktop_EditorPaint(id,16,16);currentAct=old;a.stamps.pop_back();return 1;
}


extern "C" __declspec(dllexport) int Desktop_EditorHasWater(int act){
 if(act<0||act>=ACTS)return 0;if(act==3)return 1;static int cached[ACTS];if(cached[act])return cached[act]>0;loadEditorNativeObjects(act);bool found=false;
 for(auto&o:editorNativeObjects)if(o.act==act&&o.name=="Water"){int type=0,w=0,h=0;for(auto&v:o.vars){if(editorHash(v.hash.data(),"type")&&!v.bytes.empty())type=v.bytes[0];if(editorHash(v.hash.data(),"size")&&v.bytes.size()==8){memcpy(&w,v.bytes.data(),4);memcpy(&h,v.bytes.data()+4,4);}}found|=type==0&&(o.y>>16)<editorNativeSceneHeight[act]||type==1&&w>0&&h>0;}
 cached[act]=found?1:-1;return found;
}

extern "C" __declspec(dllexport) int Desktop_EditorRetiredTubeChecks(){
 if(!loadAct(3))return 0;bool clean=true;for(auto&stamp:acts[3].stamps)clean&=stamp.name.find("Twisted tube section")==std::string::npos;
 static EditorWorld saved;saved=world;world.features[0]={1,6,3,400,300,637,0,0,0};int regions[384*8],count=Desktop_EditorNativeRegions(regions,384);for(int n=0;n<count;n++)clean&=regions[n*8+2]!=637||regions[n*8+1]!=3;Desktop_EditorRefresh();clean&=world.features[0].owner==0;world=saved;editorRevision++;rigsDirty=true;return clean;
}

// CPZSetup's native liquid palette cycle, applied only inside the ball's sprite scope.
extern "C" __declspec(dllexport) int Desktop_ApplyChemicalBallPalette(int ticks){
 static bool attempted,loaded;static uint32 colors[27];if(!attempted){attempted=true;FileInfo f;InitFileInfo(&f);if(LoadFile(&f,"Data/Stages/CPZ/StageConfig.bin",FMODE_RB)){if(ReadInt32(&f,false)==RSDK_SIGNATURE_CFG){ReadInt8(&f);int count=ReadInt8(&f);char name[256];for(int n=0;n<count;n++)ReadString(&f,name);for(int bank=0;bank<8;bank++){uint16 rows=ReadInt16(&f);for(int row=0;row<16;row++)if(rows&(1<<row))for(int n=0;n<16;n++){uint32 r=ReadInt8(&f),g=ReadInt8(&f),b=ReadInt8(&f);int index=row*16+n;if(bank==3&&index>=48&&index<75){colors[index-48]=(r<<16)|(g<<8)|b;loaded=true;}}}}CloseFile(&f);}}
 if(!loaded)return 0;int phase=((ticks/8+1)*3)%27;for(int bank=0;bank<PALETTE_BANK_COUNT;bank++)for(int n=0;n<3;n++)SetPaletteEntry(bank,141+n,colors[(phase+n)%27]);return 1;
}
extern "C" __declspec(dllexport) int Desktop_ChemicalBallCyclePixels(const void*value){const Animator*a=(const Animator*)value;if(!a||!a->frames)return 0;auto&f=a->frames[a->frameID];auto&sheet=gfxSurface[f.sheetID];int count=0;for(int y=0;y<f.height;y++)for(int x=0;x<f.width;x++){int index=sheet.pixels[(f.sprY+y)*sheet.width+f.sprX+x];count+=index>=141&&index<=143;}return count;}

extern "C" __declspec(dllexport) int Desktop_SpriteOpaqueBottom(const void*value){const Animator*a=(const Animator*)value;if(!a||!a->frames)return -999;auto&f=a->frames[a->frameID];auto&sheet=gfxSurface[f.sheetID];if(!sheet.pixels)return -999;for(int y=f.height-1;y>=0;y--)for(int x=0;x<f.width;x++)if(sheet.pixels[(f.sprY+y)*sheet.width+f.sprX+x])return f.pivotY+y+1;return f.pivotY+f.height;}

// Sparse, visible-cell masks; no stage-wide scan is performed while rendering.
struct ChemicalBallCoverCell{uint32 revision=0;uint16 rows[16]={};};
static ChemicalBallCoverCell chemicalBallCover[16384];
static bool chemicalBallTileCover(EditorBank&b,uint16 tile,int layer,int x,int y){
 int sx=tile&1024?15-x:x,sy=tile&2048?15-y:y;if(!b.pixels[(tile&1023)*256+sy*16+sx])return false;if(layer==1)return true;
 for(int plane=0;plane<2;plane++)if(tile&(plane?0xC000:0x3000)){auto&m=b.masks[plane][tile&4095];int floor=m.floorMasks[x],roof=m.roofMasks[x];if(floor!=255&&roof!=255&&y>=floor&&y<=roof)return true;}return false;
}
extern "C" __declspec(dllexport) int Desktop_EditorChemicalBallMask(int left,int top,int width,int height,uint8*out){
 if(!out||width<=0||height<=0||width*height>16384)return 0;rebuildRigs();uint32 rev=editorRevision+editorAnimationRevision;std::vector<const RampRig*>chemicalRigs;
 for(auto&r:rampRigs)if(left<r.r+r.ox&&left+width>r.l+r.ox&&top<r.b+r.oy&&top+height>r.t+r.oy)chemicalRigs.push_back(&r);
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){int wx=periodicX(left+x),wy=top+y;bool covered=false;if(wx>=0&&wx<4096&&wy>=0&&wy<1024){int cell=(wx>>4)+(wy>>4)*256;auto&cache=chemicalBallCover[cell];if(cache.revision!=rev){memset(cache.rows,0,sizeof(cache.rows));for(int layer=0;layer<2;layer++)eachCellTile(layer,cell,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(hidden||rigFor(owner))return true;auto*b=getBank(act);if(b)for(int yy=0;yy<16;yy++)for(int xx=0;xx<16;xx++)if(chemicalBallTileCover(*b,tile,layer,xx,yy))cache.rows[yy]|=1<<xx;return true;});cache.revision=rev;}covered=(cache.rows[wy&15]&(1<<(wx&15)))!=0;
 if(!covered)for(auto*r:chemicalRigs){int sx=wx-r->ox,sy=wy-r->oy;if(sx<r->l+(r->side<0)||sx>=r->r-(r->side>0)||sy<r->t||sy>=r->b||sx<0||sx>=4096||sy<0||sy>=1024)continue;int source=(sx>>4)+(sy>>4)*256;for(int layer=0;layer<2&&!covered;layer++)eachCellTile(layer,source,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(owner!=r->owner||hidden)return true;auto*b=getBank(act);covered=b&&chemicalBallTileCover(*b,tile,layer,sx&15,sy&15);return !covered;});if(covered)break;}}
 out[x+y*width]=covered;}
 return 1;
}

// Used only around the selected Debug factory, so native initial velocities and
// saved start directions see the facing before Create runs. Helper children use
// the unmodified engine factory.
extern "C" __declspec(dllexport) void*Desktop_CreateDebugFacing(uint16 classID,void*data,int x,int y,int facing){
 if(!classID||classID>=sceneInfo.classCount)return nullptr;int slot=sceneInfo.createSlot;if(slot<TEMPENTITY_START||slot>=ENTITY_COUNT)slot=TEMPENTITY_START;for(int n=0;n<TEMPENTITY_COUNT&&objectEntityList[slot].classID;n++)slot=TEMPENTITY_START+(slot-TEMPENTITY_START+1)%TEMPENTITY_COUNT;if(objectEntityList[slot].classID)return nullptr;sceneInfo.createSlot=slot;auto&cls=objectClassList[stageObjectIDs[classID]];Entity*e=&objectEntityList[slot];memset(e,0,cls.entityClassSize);e->position={x,y};e->interaction=true;e->direction=facing&1;Entity*saved=sceneInfo.entity;sceneInfo.entity=e;if(cls.create)cls.create(data);else{e->active=ACTIVE_NORMAL;e->visible=true;}e->classID=classID;sceneInfo.entity=saved;return e;
}
extern "C" __declspec(dllexport) int Desktop_EditorNativeObjectCreateFacing(const char*name,int variant,int classID,int slot,int x,int y,int facing){
 const auto&choices=editorNativeChoices(name);if(variant<0||variant>=(int)choices.size())return -1;EditorNativeObject source=editorNativeObjects[choices[variant]];
 if(facing&1)for(auto&v:source.vars){if(editorHash(v.hash.data(),"direction")&&!v.bytes.empty())v.bytes[0]^=1;if(source.name=="StickyPlatform"){if(editorHash(v.hash.data(),"type")&&v.bytes.size()>=4){int type;memcpy(&type,v.bytes.data(),4);if(type==2||type==3){type^=1;memcpy(v.bytes.data(),&type,4);}}if(editorHash(v.hash.data(),"amplitude")&&v.bytes.size()==8){int dx;memcpy(&dx,v.bytes.data(),4);dx=-dx;memcpy(v.bytes.data(),&dx,4);}}}
 return createEditorNativeSource(source,classID,slot,x,y);
}

extern "C" __declspec(dllexport) int Desktop_EditorChemicalMaskFixture(){return editorWaterMaskFixture()!=0;}
extern "C" __declspec(dllexport) int Desktop_EditorChemicalMaskChecks(){auto saved=std::make_unique<EditorWorld>(world);auto bank=cleanBank;int act=currentAct;editorWaterMaskFixture();auto before=std::make_unique<EditorWorld>(world);uint8 mask[4];int ok=1;Desktop_EditorChemicalBallMask(164,164,1,1,mask);ok&=mask[0];Desktop_EditorChemicalBallMask(180,164,1,1,mask);ok&=mask[0];Desktop_EditorChemicalBallMask(196,164,1,1,mask);ok&=!mask[0];Desktop_EditorChemicalBallMask(212,164,1,1,mask);ok&=!mask[0];ok&=!memcmp(&world,before.get(),sizeof(world));world=*saved;cleanBank=bank;currentAct=act;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;}

// Native destruction reads and hides the placed owner's original tiles only.
// Damage is transient; saved layouts and the two collision-plane flags stay intact.
extern "C" __declspec(dllexport) int Desktop_EditorRuntimeTile(int owner,int layer,int x,int y,int remove){
 if(owner<=0||layer<0||layer>1||x<0||x>=256||y<0||y>=64)return 65535;int cell=x+y*256;uint16 result=65535;
 eachCellTile(layer,cell,[&](uint16 tile,uint8 act,uint16 id,uint8 hidden){if(id==owner&&!hidden){result=tile;return false;}return true;});
 if(remove&&result!=65535){editorRuntimeMissing.insert(runtimeTileKey(layer,cell,owner));editorRevision++;overlapRevision=0;rigsDirty=true;}return result;
}
extern "C" __declspec(dllexport) int Desktop_EditorDrawRuntimeTile(int act,uint16 tile){
 if(act<0||act>=ACTS||tile==65535||!loadAct(act))return 0;auto&bank=*acts[act].bank;
 static std::vector<uint8>flipped[ACTS];auto&pixels=flipped[act];if(pixels.empty()){pixels.resize(TILESET_SIZE*4);for(int dir=0;dir<4;dir++)for(int t=0;t<1024;t++)for(int y=0;y<16;y++)for(int x=0;x<16;x++)pixels[(dir*1024+t)*256+y*16+x]=bank.pixels[t*256+(dir&2?15-y:y)*16+(dir&1?15-x:x)];}
 auto surface=gfxSurface[0];uint16 palettes[8][256];for(int b=0;b<8;b++){memcpy(palettes[b],fullPalette[b],512);memcpy(fullPalette[b],bank.palette,512);}gfxSurface[0].pixels=pixels.data();gfxSurface[0].width=16;gfxSurface[0].height=65536;gfxSurface[0].lineSize=4;DrawTile(&tile,1,1,nullptr,nullptr,false);gfxSurface[0]=surface;for(int b=0;b<8;b++)memcpy(fullPalette[b],palettes[b],512);return 1;
}

extern "C" __declspec(dllexport) int Desktop_EditorTerrainFixture(int act,int kind){
 const char*names[]={"BreakableWall","CollapsingPlatform","ForceUnstick","InvisibleBlock","SpinBooster","ForceSpin","SpikeLog"};if(act<0||act>=ACTS||kind<0||kind>=7||!loadAct(act))return 0;loadEditorNativeObjects(act);const EditorNativeObject*source=nullptr;for(auto&o:editorNativeObjects)if(o.act==act&&o.name==names[kind]){source=&o;break;}if(!source)return 0;
 auto layers=readScene(acts[act]);const SourceLayer*low=nullptr,*high=nullptr;for(auto&l:layers){if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}int x=(source->x>>20)-8,y=(source->y>>20)-8;auto stamp=extract(low,high,x,y,16,16);stamp.sourceX=x;stamp.sourceY=y;auto&a=acts[act];a.stamps.push_back(stamp);int id=a.stamps.size()-1;int saved=currentAct;currentAct=act;Desktop_EditorClear();a.stamps.pop_back();for(int row=0;row<2;row++)for(int col=0;col<2;col++){auto part=extract(low,high,x+col*8,y+row*8,8,8);part.sourceX=x+col*8;part.sourceY=y+row*8;a.stamps.push_back(part);Desktop_EditorPaint(a.stamps.size()-1,16+col*8,8+row*8);a.stamps.pop_back();}currentAct=saved;return source->sourceSlot;
}

extern "C" __declspec(dllexport) int Desktop_EditorZoneInventory(int act){
 if(act<0||act>=ACTS)return 0;loadEditorNativeObjects(act);std::vector<std::string>names;for(auto&o:editorNativeObjects)if(o.act==act&&std::find(names.begin(),names.end(),o.name)==names.end())names.push_back(o.name);std::sort(names.begin(),names.end());char path[64];snprintf(path,sizeof(path),"zone-%d-inventory.txt",act);FILE*f=fopen(path,"wb");if(!f)return 0;for(auto&name:names){int count=0;for(auto&o:editorNativeObjects)count+=o.act==act&&o.name==name;fprintf(f,"%s=%d\n",name.c_str(),count);}fclose(f);return names.size();}

extern "C" __declspec(dllexport) int Desktop_EditorTerrainStress(){
 int act=1;if(!loadAct(act))return 0;loadEditorNativeObjects(act);const EditorNativeObject*source=nullptr;for(auto&o:editorNativeObjects)if(o.act==act&&o.name=="CollapsingPlatform"){source=&o;break;}if(!source)return 0;auto layers=readScene(acts[act]);const SourceLayer*low=nullptr,*high=nullptr;for(auto&l:layers){if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}int x=(source->x>>20)-8,y=(source->y>>20)-8;auto stamp=extract(low,high,x,y,16,16);stamp.sourceX=x;stamp.sourceY=y;auto&a=acts[act];a.stamps.push_back(stamp);int id=a.stamps.size()-1,saved=currentAct;currentAct=act;Desktop_EditorClear();for(int row=0;row<2;row++)for(int col=0;col<6;col++)Desktop_EditorPaint(id,col*16,row*16);currentAct=saved;a.stamps.pop_back();int count=0;for(auto&f:world.features)count+=f.owner!=0;return count;
}

extern "C" __declspec(dllexport) int Desktop_EditorRuntimeSourceTile(int owner,int act,int dx,int dy,int layer,int x,int y,int remove){
 if(layer<0||layer>1||x<0||x>=256||y<0||y>=64)return 65535;int cell=x+y*256,result=65535;std::vector<int>group;group.push_back(owner);for(auto&f:world.features)if(f.owner&&f.type==7&&f.act==act&&f.x-f.a==dx&&f.y-f.b==dy&&x*16>=f.x&&x*16<f.x+f.c&&y*16>=f.y&&y*16<f.y+f.d&&std::find(group.begin(),group.end(),f.owner)==group.end())group.push_back(f.owner);
 std::vector<int>hit;eachCellTile(layer,cell,[&](uint16 tile,uint8 tileAct,uint16 id,uint8 hidden){if(!hidden&&tileAct==act&&std::find(group.begin(),group.end(),id)!=group.end()){if(result==65535)result=tile;hit.push_back(id);}return true;});
 if(remove&&!hit.empty()){for(int id:hit)editorRuntimeMissing.insert(runtimeTileKey(layer,cell,id));editorRevision++;overlapRevision=0;rigsDirty=true;}return result;
}

extern "C" __declspec(dllexport) int Desktop_EditorRuntimeIsolationChecks(){
 auto saved=std::make_unique<EditorWorld>(world);auto missing=editorRuntimeMissing;int old=currentAct;bool ok=Desktop_EditorTerrainFixture(2,0)!=0;EditorFeature*root=nullptr;for(auto&f:world.features)if(f.owner&&f.type==5){auto*s=findEditorNativeSource(f.act,f.a);if(s&&s->name=="BreakableWall"){root=&f;break;}}if(!root)ok=false;
 if(root){auto*s=findEditorNativeSource(root->act,root->a);int dx=root->x-(s->x>>16),dy=root->y-(s->y>>16),cell=-1,layer=0;uint16 tile=65535;for(int l=0;l<2&&cell<0;l++)for(int c=0;c<16384;c++)if(world.owner[l][c]==root->owner&&world.tiles[l][c]!=65535){cell=c;layer=l;tile=world.tiles[l][c];break;}if(cell<0)ok=false;else{int owner=++world.nextOwner,x=(cell&255)*16,y=(cell/256)*16;placeCellTile(layer,cell,tile,2,owner,0);for(auto&f:world.features)if(!f.owner){f={(uint16)owner,7,2,x,y,x-dx-16,y-dy,16,16};break;}editorRevision++;auto geometry=std::make_unique<EditorWorld>(world);int read=Desktop_EditorRuntimeSourceTile(root->owner,2,dx,dy,layer,cell&255,cell/256,1);ok&=read==tile&&Desktop_EditorRuntimeTile(owner,layer,cell&255,cell/256,0)==tile&&Desktop_EditorRuntimeSourceTile(root->owner,2,dx,dy,layer,cell&255,cell/256,0)==65535&&!memcmp(&world,geometry.get(),sizeof(world));}}
 world=*saved;editorRuntimeMissing=std::move(missing);currentAct=old;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}

extern "C" __declspec(dllexport) int Desktop_EditorRenderCacheChecks(){
 auto saved=std::make_unique<EditorWorld>(world);auto*screen=currentScreen;currentScreen=&screens[0];int oldAct=currentAct;bool water=editorWaterEnabled;int w=currentScreen->size.x,h=currentScreen->size.y,pitch=currentScreen->pitch;std::vector<uint16>fb(currentScreen->frameBuffer,currentScreen->frameBuffer+pitch*h),reference(pitch*h),previous;bool pixels=true,bounds=true,dirty=true,geometry=true;int cases=0;
 auto check=[&](int tick){auto geometryBefore=std::make_unique<EditorWorld>(world);Desktop_EditorAnimate(tick,-1);std::fill(currentScreen->frameBuffer,currentScreen->frameBuffer+pitch*h,0x35AC);int expected[4],actual[4];Desktop_EditorRenderReference(expected);memcpy(reference.data(),currentScreen->frameBuffer,pitch*h*2);std::fill(currentScreen->frameBuffer,currentScreen->frameBuffer+pitch*h,0x35AC);Desktop_EditorRender(actual);pixels&=!memcmp(reference.data(),currentScreen->frameBuffer,pitch*h*2);bounds&=!memcmp(expected,actual,16);int rects[256*4],count=Desktop_EditorRenderChanges(rects,256);bool coverage[16384]={};if(count>=0)for(int n=0;n<count;n++){int*r=rects+n*4;for(int y=r[1]/16;y<(r[3]+15)/16;y++)for(int x=r[0]/16;x<(r[2]+15)/16;x++)if(x<256&&y<64)coverage[x+y*256]=true;}
  std::fill(currentScreen->frameBuffer,currentScreen->frameBuffer+pitch*h,0xF81F);Desktop_EditorRenderReference(expected);for(int y=0;y<h;y++)for(int x=0;x<w;x++){uint16 value=currentScreen->frameBuffer[y*pitch+x];pixels&=editorRenderPixels[y*w+x]==value;if(count>=0&&previous.size()==(size_t)w*h&&previous[y*w+x]!=value)dirty&=x<4096&&y<1024&&coverage[(x>>4)+(y>>4)*256];}previous.resize(w*h);for(int y=0;y<h;y++)memcpy(previous.data()+y*w,currentScreen->frameBuffer+y*pitch,w*2);geometry&=!memcmp(&world,geometryBefore.get(),sizeof(world));cases++;
 };
 for(int tick:{0,1,7,31,62})check(tick);for(int act=0;act<4;act++){Desktop_EditorTerrainFixture(act,0);previous.clear();for(int tick:{0,1,31})check(tick);}editorWaterMaskFixture();previous.clear();check(0);Desktop_EditorWaterEnabled(0);check(1);Desktop_EditorWaterEnabled(1);check(2);
 world=*saved;currentAct=oldAct;editorWaterEnabled=water;editorRevision++;overlapRevision=0;rigsDirty=true;memcpy(currentScreen->frameBuffer,fb.data(),pitch*h*2);currentScreen=screen;PrintLog(PRINT_NORMAL,"RENDER CACHE passed=%d cases=%d exactPixels=%d exactBounds=%d dirtyCoverage=%d geometryUnchanged=%d",pixels&&bounds&&dirty&&geometry,cases,pixels,bounds,dirty,geometry);return pixels&&bounds&&dirty&&geometry;
}

// Deliberately dense native-animation fixture for private performance tests.
extern "C" __declspec(dllexport) int Desktop_EditorAnimatedStress(int layers){
 char flag[8];if(!GetEnvironmentVariableA("DESKTOP_MANIA_TEST",flag,sizeof(flag)))return 0;layers=std::max(1,std::min(4,layers));for(int act:{0,2,4})if(!loadAct(act))return 0;Desktop_EditorClear();int width=std::min(256,(screens[0].size.x+15)/16),height=std::min(64,(screens[0].size.y+15)/16),count=0;for(int layer=0;layer<layers;layer++){int act=layer==0?0:layer==1?2:4;for(int y=0;y<height;y++)for(int x=0;x<width;x++){int tile=act==0?427+(x+y)%4:act==2?762:613+(x+y)%7;count+=placeCellTile(layer&1,x+y*256,tile,act,layer+1,0);}}world.nextOwner=layers+1;editorRevision++;overlapRevision=0;rigsDirty=true;return count;
}

#include "desktop-editor-respawn.inc"

#include "desktop-editor-studiopolis.inc"
#include "desktop-editor-studiopolis-tests.inc"
#include "desktop-editor-spz2.inc"
#include "desktop-native-platforms.inc"
#include "desktop-editor-background-tv-tests.inc"
#include "desktop-editor-tv9-audit.inc"
#include "desktop-editor-tv9-tests.inc"
extern "C" __declspec(dllexport) int Desktop_EditorSilhouetteFixture(int*out){
 if(!getenv("DESKTOP_MANIA_TEST")||!loadAct(4))return 0;loadEditorNativeObjects(4);const EditorNativeObject*window=nullptr;int count=0;for(auto&o:editorNativeObjects)if(o.act==4&&o.name=="ShopWindow"&&editorNativeInt(o,"silhouette")){count++;if(!window)window=&o;}if(!window)return 0;
 int hw=editorNativeInt(*window,"size")>>16,hh=0;for(auto&v:window->vars)if(editorHash(v.hash.data(),"size")&&v.bytes.size()>=8){memcpy(&hh,v.bytes.data()+4,4);hh>>=16;}int left=((window->x>>16)-hw)/16*16,top=((window->y>>16)-hh)/16*16,w=std::min(256,hw*2),h=std::min(384,hh*2);w=w/16*16;h=h/16*16;if(w<32||h<32)return 0;
 Desktop_EditorClear();for(auto&layer:readScene(acts[4]))if(layer.name=="FG Low"||layer.name=="FG High"){int l=layer.name=="FG High";for(int y=0;y<h;y+=16)for(int x=0;x<w;x+=16){uint16 tile=sourceTile(&layer,(left+x)/16,(top+y)/16);if(tile!=65535)placeCellTile(l,(160+x)/16+(64+y)/16*256,tile,4,1,0);}}
 world.features[0]={(uint16)1,7,4,160,64,left,top,w,h};world.nextOwner=2;editorRevision++;overlapRevision=0;rigsDirty=true;editorSilhouettePrepare();int x=160+w/2,y=64+h/2;if(out){out[0]=x;out[1]=y;out[2]=count;out[3]=w;out[4]=h;}return Desktop_EditorSilhouettePixel(x,y);
}
extern "C" __declspec(dllexport) int Desktop_EditorSilhouetteChecks(){
 auto saved=std::make_unique<EditorWorld>(world);int data[5]={};int ok=Desktop_EditorSilhouetteFixture(data),x=data[0],y=data[1];auto before=std::make_unique<EditorWorld>(world);ok&=Desktop_EditorSilhouetteBounds(x-8,y-8,x+8,y+8)&&!Desktop_EditorSilhouettePixel(159,y)&&!Desktop_EditorSilhouettePixel(x,63);ok&=!memcmp(before.get(),&world,sizeof(world));
 world.features[0].x+=32;editorRevision++;ok&=!Desktop_EditorSilhouettePixel(161,y)&&Desktop_EditorSilhouettePixel(x+32,y);world.features[0].owner=0;editorRevision++;ok&=!Desktop_EditorSilhouettePixel(x+32,y);world=*saved;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}
extern "C" __declspec(dllexport) int Desktop_EditorOffscreenChecks(){
 auto saved=std::make_unique<EditorWorld>(world);int ok=1;Desktop_EditorClear();for(int l=0;l<2;l++)for(int y=10;y<12;y++)for(int x=10;x<12;x++)placeWorldTile(l,x,y,(uint16)(1+x+y*2),0,1,0);world.nextOwner=1;editorRevision++;overlapRevision=0;
 int owner=Desktop_EditorDragBegin(161,161);auto before=std::make_unique<EditorWorld>(world);Desktop_EditorDragMove(-31,161);int count=0;for(auto&n:world.overlaps)count+=n.owner==owner&&(n.flags&4);ok&=count==4&&Desktop_EditorHasOffscreenTiles();Desktop_EditorDragMove(161,161);ok&=!memcmp(before.get(),&world,sizeof(world));
 Desktop_EditorDragMove(-15,161);Desktop_EditorDragEnd();count=0;for(auto&n:world.overlaps)count+=n.owner&&(n.flags&4);ok&=count==4&&Desktop_EditorDragBegin(1,161);Desktop_EditorDragMove(177,161);Desktop_EditorDragEnd();for(int l=0;l<2;l++)for(int y=10;y<12;y++)for(int x=10;x<12;x++)ok&=world.tiles[l][x+y*256]==1+x+y*2;
 auto restored=std::make_unique<EditorWorld>(world);for(auto delta: {std::pair<int,int>{-400,0},{0,-400},{4300,0},{0,1200}}){Desktop_EditorDragBegin(161,161);Desktop_EditorDragMove(161+delta.first,161+delta.second);int bounds[5];Desktop_EditorDragInfo(bounds);ok&=std::min(bounds[2],screens[0].size.x)-std::max(bounds[0],0)>=16&&std::min(bounds[3],screens[0].size.y)-std::max(bounds[1],0)>=16;Desktop_EditorDragMove(161,161);Desktop_EditorDragEnd();for(int l=0;l<2;l++)for(int y=10;y<12;y++)for(int x=10;x<12;x++)ok&=world.tiles[l][x+y*256]==1+x+y*2;}
 auto data=std::make_unique<EditorWorld>(world);Desktop_EditorDragBegin(161,161);Desktop_EditorDragMove(-31,161);Desktop_EditorDragEnd();auto serialized=std::make_unique<EditorWorld>(world);Desktop_EditorClear();memcpy(&world,serialized.get(),sizeof(world));Desktop_EditorRefresh();ok&=Desktop_EditorHasOffscreenTiles();world=*saved;dragOwner=0;dragCells.clear();editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}
extern "C" __declspec(dllexport) int Desktop_EditorVisibilityChecks(){
 auto saved=std::make_unique<EditorWorld>(world);if(!loadAct(0))return 0;int ok=1;int width=wrapWidth>0?wrapWidth:screens[0].size.x,height=screens[0].size.y;
 Desktop_EditorClear();for(int y=10;y<12;y++)for(int x=10;x<12;x++)placeWorldTile(0,x,y,(uint16)(1+x+y*2),0,1,0);world.nextOwner=1;editorRevision++;overlapRevision=0;
 for(auto delta:{std::pair<int,int>{-8000,0},{8000,0},{0,-4000},{0,4000},{-8000,-4000},{8000,-4000},{-8000,4000},{8000,4000}}){int owner=Desktop_EditorDragBegin(161,161);ok&=owner!=0;Desktop_EditorDragMove(161+delta.first,161+delta.second);int bounds[5];ok&=Desktop_EditorDragInfo(bounds)!=0;ok&=std::min(bounds[2],width)-std::max(bounds[0],0)>=16&&std::min(bounds[3],height)-std::max(bounds[1],0)>=16;Desktop_EditorDragMove(161,161);Desktop_EditorDragEnd();for(int y=10;y<12;y++)for(int x=10;x<12;x++)ok&=world.tiles[0][x+y*256]==1+x+y*2;}
 world=*saved;dragOwner=0;dragCells.clear();editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}
