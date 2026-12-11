#include "DesktopWaterColor.h"
// Bounded editor water. Authored Water objects define advanced regions; colors
// in tile artwork never create physics. No live-stage water height is changed.
static std::vector<EditorFeature>editorWaterRects;
static std::vector<uint16>editorWaterBuckets[256*64];static uint32 editorWaterRevision;
static void editorWaterBuildOcclusion();static bool editorWaterOccluded(int,int,int);
static void editorWaterCache(){if(editorWaterRevision==editorRevision)return;editorWaterRevision=editorRevision;editorWaterRects.clear();for(auto&bucket:editorWaterBuckets)bucket.clear();editorWaterHasRegions=false;
 for(auto f:world.features)if(f.owner&&f.type==3&&f.a>0&&f.b>0){editorWaterHasRegions=true;int id=editorWaterRects.size();editorWaterRects.push_back(f);int l=std::max(0,f.x/16),t=std::max(0,f.y/16),r=std::min(255,(f.x+f.a-1)/16),b=std::min(63,(f.y+f.b-1)/16);for(int y=t;y<=b;y++)for(int x=l;x<=r;x++)editorWaterBuckets[x+y*256].push_back(id);}editorWaterBuildOcclusion();}
extern "C" __declspec(dllexport) void Desktop_EditorWaterEnabled(int enabled){if(editorWaterEnabled!=(enabled!=0)){editorWaterEnabled=enabled!=0;editorAnimationRevision++;}}
extern "C" __declspec(dllexport) unsigned Desktop_EditorWaterStateRevision(){return editorRevision^(editorWaterEnabled?0x80000000u:0);}
static const EditorFeature*editorWaterAt(int x,int y){if(!editorWaterEnabled||x<0||y<0||x>=4096||y>=1024)return nullptr;editorWaterCache();const EditorFeature*best=nullptr;for(int n:editorWaterBuckets[x/16+y/16*256]){auto&f=editorWaterRects[n];if(x>=f.x&&x<f.x+f.a&&y>=f.y&&y<f.y+f.b&&(!best||f.owner>best->owner))best=&f;}return best;}
static bool editorWaterCellHasRegion(int cell){return editorWaterEnabled&&!editorWaterBuckets[cell].empty();}
extern "C" __declspec(dllexport) int Desktop_EditorWaterPoint(int x,int y){auto*f=editorWaterAt(x,y);return !f?0:(f->d&0x10000000)?4:(f->d&0x1000000)?(int)(0x80000000u|(f->d&0xFFFFFF)):f->c+1;}
extern "C" __declspec(dllexport) int Desktop_EditorWaterRegions(int*out,int capacity){int count=0;for(auto&f:world.features)if(f.owner&&(f.type==3||f.type==4)&&count<capacity){int*p=out+count++*8;p[0]=f.owner;p[1]=f.type;p[2]=f.x;p[3]=f.y;p[4]=f.a;p[5]=f.b;p[6]=f.c;p[7]=f.d;}return count;}
extern "C" __declspec(dllexport) int Desktop_EditorWaterCreate(int x,int y,int width,int height,int style){
 int sourceColor=0;if(style>=6){if(!loadAct(2)||x>3968||y>896)return 0;width=height=128;}else if(style>=3){if(!loadAct(0))return 0;for(auto&pool:acts[0].water)if(pool.type==3&&(pool.d&0x1000000)){sourceColor=pool.d&0x1FFFFFF;break;}if(!sourceColor)return 0;if(x>3968||y>896)return 0;width=height=128;}
 if(world.nextOwner>=65535||x<0||y<0||x>4080||y>1008||style<0||style>7)return 0;for(auto&f:world.features)if(!f.owner){f={};f.owner=++world.nextOwner;f.type=style==2?4:3;f.act=255;f.x=x;f.y=y;f.a=std::max(16,std::min(width,4096-x));f.b=std::max(16,std::min(height,1024-y));f.c=style==1||style>=6?1:0;f.d=style>=6?(0x10000000|(style==6?0x2000000:0x4000000)):style==5?0x8000000:style==4?0x4000000:sourceColor;editorRevision++;return f.owner;}return 0;
}
extern "C" __declspec(dllexport) int Desktop_EditorWaterHit(int x,int y,int*out){editorWaterCache();const EditorFeature*best=nullptr;for(auto&f:world.features){if(!f.owner||f.act!=255||(f.type!=3&&f.type!=4))continue;bool inside=f.type==4?abs(x-f.x)<16&&abs(y-f.y)<16:x>=f.x-6&&x<=f.x+f.a+6&&y>=f.y-6&&y<=f.y+f.b+6;if(inside&&!editorWaterOccluded(x,y,f.owner)&&(!best||f.owner>best->owner))best=&f;}if(!best)return 0;out[0]=best->x;out[1]=best->y;out[2]=best->a;out[3]=best->b;out[4]=best->type;return best->owner;}
extern "C" __declspec(dllexport) int Desktop_EditorWaterEdit(int owner,int x,int y,int w,int h,int snap){
 for(auto&f:world.features)if(f.owner==owner&&f.act==255&&(f.type==3||f.type==4)){
  x=std::clamp(x,0,4080);y=std::clamp(y,0,1008);w=std::clamp(w,16,4096-x);h=std::clamp(h,16,1024-y);
  if(snap&&f.type==3){int bestX=9,bestY=9,dx=0,dy=0;
   for(auto&other:world.features)if(other.owner&&other.owner!=owner&&other.type==3&&other.c==f.c&&(other.d&0x1FFFFFF)==(f.d&0x1FFFFFF)){
    if(y<other.y+other.b&&y+h>other.y){int shifts[]={other.x-x-w,snap==2?other.x+other.a-x-w:other.x+other.a-x};for(int d:shifts)if(abs(d)<bestX){bestX=abs(d);dx=d;}}
    if(x<other.x+other.a&&x+w>other.x){int shifts[]={other.y-y-h,snap==2?other.y+other.b-y-h:other.y+other.b-y};for(int d:shifts)if(abs(d)<bestY){bestY=abs(d);dy=d;}}
   }
   if(snap==2){w=std::clamp(w+dx,16,4096-x);h=std::clamp(h+dy,16,1024-y);}
   else{x=std::clamp(x+dx,0,4096-w);y=std::clamp(y+dy,0,1024-h);}
  }
  if(f.x!=x||f.y!=y||f.a!=w||f.b!=h){f.x=x;f.y=y;f.a=w;f.b=h;editorRevision++;}return 1;
 }return 0;
}
extern "C" __declspec(dllexport) int Desktop_EditorWaterErase(int owner){for(auto&f:world.features)if(f.owner==owner&&f.act==255){f.owner=0;editorRevision++;return 1;}return 0;}
struct EditorWaterPalette{bool loaded=false;uint16 rows=0;uint16 colors[256]={};};static EditorWaterPalette editorWaterPalettes[3];static uint16 editorWaterSavedPalette[PALETTE_BANK_COUNT][256];
static EditorWaterPalette&editorWaterPalette(int style){style=std::max(0,std::min(2,style));auto&p=editorWaterPalettes[style];if(p.loaded)return p;p.loaded=true;const char*folders[]={"HCZ","CPZ","AIZ"};char path[128];snprintf(path,sizeof(path),"Data/Stages/%s/StageConfig.bin",folders[style]);FileInfo f;InitFileInfo(&f);if(!LoadFile(&f,path,FMODE_RB))return p;if(ReadInt32(&f,false)==RSDK_SIGNATURE_CFG){ReadInt8(&f);int objects=ReadInt8(&f);char name[256];for(int n=0;n<objects;n++)ReadString(&f,name);for(int bank=0;bank<8;bank++){uint16 rows=ReadInt16(&f);for(int row=0;row<16;row++)if(rows&(1<<row))for(int c=0;c<16;c++){int r=ReadInt8(&f),g=ReadInt8(&f),b=ReadInt8(&f);if(bank==(style==1?2:1)){p.rows=rows;p.colors[row*16+c]=rgb32To16_R[r]|rgb32To16_G[g]|rgb32To16_B[b];}}}}CloseFile(&f);return p;}
extern "C" __declspec(dllexport) int Desktop_EditorWaterPaletteBegin(int style){auto&p=editorWaterPalette(style);if(!p.rows)return 0;memcpy(editorWaterSavedPalette,fullPalette,sizeof(fullPalette));for(int bank=0;bank<PALETTE_BANK_COUNT;bank++)for(int row=0;row<16;row++)if(p.rows&(1<<row))memcpy(&fullPalette[bank][row*16],&p.colors[row*16],32);return 1;}
extern "C" __declspec(dllexport) int Desktop_EditorChemicalWaterColor(){
 // A single transparent hue, sampled from the original CPZ underwater bank.
 // No wallpaper capture or palette replacement is used for standalone blocks.
 static int color;if(color)return color;auto&p=editorWaterPalette(1);int distance=INT_MAX;
 for(int i=128;i<192;i++)if(p.rows&(1<<(i/16))){uint16 c=p.colors[i];int r=(c>>11)*255/31,g=((c>>5)&63)*255/63,b=(c&31)*255/31;int d=(r-136)*(r-136)+g*g+(b-204)*(b-204);if(d<distance){distance=d;color=(r<<16)|(g<<8)|b;}}
 return color;
}
extern "C" __declspec(dllexport) void Desktop_EditorWaterPaletteEnd(){memcpy(fullPalette,editorWaterSavedPalette,sizeof(fullPalette));}
static uint16 editorChemicalWaterPixel(uint16 dry){
 static uint16 mapped[65536];static uint8 ready[65536];if(ready[dry])return mapped[dry];
 if(!loadAct(2))return dry;auto&p=editorWaterPalette(1);if(!p.rows)return dry;
 auto&base=acts[2].bank->palette;int best=128,distance=INT_MAX;
 for(int i=128;i<192;i++){if(!(p.rows&(1<<(i/16))))continue;int r=(dry>>11)-(base[i]>>11),g=(((dry>>5)&63)-((base[i]>>5)&63))/2,b=(dry&31)-(base[i]&31),d=r*r+g*g+b*b;if(d<distance){distance=d;best=i;}}
 ready[dry]=1;return mapped[dry]=p.colors[best];
}
// Native CPZ uses palette bank 2 rather than a translucent filled rectangle.
// Apply the original dry/underwater ramps to the native wallpaper surface too.
extern "C" __declspec(dllexport) unsigned Desktop_EditorChemicalWaterRGB(unsigned rgb){
 uint16 dry=rgb32To16_R[(rgb>>16)&255]|rgb32To16_G[(rgb>>8)&255]|rgb32To16_B[rgb&255];
 static uint16 mapped[65536];static uint8 ready[65536];uint16 wet;
 if(ready[dry])wet=mapped[dry];else{
  if(!loadAct(2))return rgb;auto&p=editorWaterPalette(1);int best=1,distance=INT_MAX;
  for(int at=0;at<255;at++){int i=at<128?at+128:at-127;uint16 c=acts[2].bank->palette[i];int r=(dry>>11)-(c>>11),g=(((dry>>5)&63)-((c>>5)&63))/2,b=(dry&31)-(c&31),d=r*r+g*g+b*b;if(d<distance){distance=d;best=i;}}
  wet=(p.rows&(1<<(best/16)))?p.colors[best]:dry;mapped[dry]=wet;ready[dry]=1;
 }
 return 0xFF000000u|((wet>>11)*255/31)<<16|(((wet>>5)&63)*255/63)<<8|(wet&31)*255/31;
}
extern "C" __declspec(dllexport) int Desktop_EditorCPZWaterReference(){
 if(!getenv("DESKTOP_MANIA_TEST")||!loadAct(2))return 0;auto&a=acts[2];auto&wet=editorWaterPalette(1);auto layers=readScene(a,2);FILE*out=fopen("cpz-water-reference.ppm","wb");if(!out)return 0;fprintf(out,"P6\n768 256\n255\n");int compared=0,matches=0;
 for(int y=0;y<256;y++){uint32 row[768];for(int x=0;x<256;x++){int index=128;for(auto&layer:layers){int sx=5888+x,sy=1008+y;bool fg=strstr(layer.name.c_str(),"FG")!=nullptr;if(!fg){sx%=layer.w*16;sy%=layer.h*16;}uint16 tile=sourceTile(&layer,sx/16,sy/16);if(tile==65535)continue;int px=sx&15,py=sy&15;if(tile&1024)px=15-px;if(tile&2048)py=15-py;int value=a.bank->pixels[(tile&1023)*256+py*16+px];if(value)index=value;}
  uint16 dry=a.bank->palette[index],native=(wet.rows&(1<<(index/16)))?wet.colors[index]:dry;auto rgb=[](uint16 c){return ((c>>11)*255/31)<<16|(((c>>5)&63)*255/63)<<8|(c&31)*255/31;};row[x]=rgb(dry);row[x+256]=rgb(native);row[x+512]=Desktop_EditorChemicalWaterRGB(row[x]);compared++;matches+=(row[x+256]&0xFFFFFF)==(row[x+512]&0xFFFFFF);}
  for(uint32 c:row){uint8 bytes[3]={(uint8)(c>>16),(uint8)(c>>8),(uint8)c};fwrite(bytes,1,3,out);}}
 fclose(out);FILE*report=fopen("cpz-water-reference.txt","w");if(report){fprintf(report,"Dry source / native bank 2 / wallpaper RGB conversion\nsource=CPZ Act 1 5888,1008 nativePixels=%d exactRGBMatches=%d\nThe original game retains palette indices. RGB-only wallpaper conversion can have ambiguous colors.\n",compared,matches);fclose(report);}return matches;
}
static uint16 editorWaterTileColor(int x,int y,int index,uint16 dry,EditorBank*bank){int code=Desktop_EditorWaterPoint(x,y);auto*f=editorWaterAt(x,y);if(!f||editorWaterOccluded(x,y,f->owner)||(f->d&0x10000000))return dry;if(code<0)return desktopWaterPoolColor(dry,code);if(code>0){
 // Stage palette indices are not interchangeable. A Hydrocity volume must not
 // reinterpret Green Hill's brick/reflection artwork as Hydrocity colors.
 if(bank==cleanBank.get()||bank==acts[0].bank.get()||bank==acts[1].bank.get())return f->c==1?editorChemicalWaterPixel(dry):desktopWaterPoolColor(dry,0xA0E8F0);
 int source=bank==acts[13].bank.get()?0:bank==acts[2].bank.get()?1:bank==acts[30].bank.get()?2:-1;
 if(f->c==1&&source!=1)return editorChemicalWaterPixel(dry);
 if(source>=0){auto&p=editorWaterPalette(source);if(p.rows&(1<<(index/16)))return p.colors[index];}
 }return dry;}
extern "C" __declspec(dllexport) int Desktop_EditorSourceWaterAudit(){FILE*out=fopen("builder-source-water.txt","w");int regions=0;for(int act=0;act<ACTS;act++){if(!loadAct(act))continue;for(auto&f:acts[act].water){regions+=f.type==3;if(out)fprintf(out,"%d %s/%s type=%d rect=%d,%d,%d,%d material=%d flags=%x\n",act,acts[act].folder,acts[act].scene,f.type,f.x,f.y,f.a,f.b,f.c,f.d);}}if(out)fclose(out);return regions;}

extern "C" __declspec(dllexport) int Desktop_EditorWaterGeometryChecks(){
 auto saved=std::make_unique<EditorWorld>(world);int act=currentAct;bool ok=loadAct(13);currentAct=13;Desktop_EditorClear();Desktop_EditorWaterEnabled(1);int id=-1;for(int candidate:acts[13].categories[4]){auto&s=acts[13].stamps[candidate];if(s.sourceY*16<=1472&&(s.sourceY+s.h)*16>1472){id=candidate;break;}}
 if(id>=0){auto&s=acts[13].stamps[id];Desktop_EditorPaint(id,10,10);int waterCount=0;for(auto&f:world.features)if(f.owner&&f.type==3){waterCount++;ok&=f.x>=160&&f.x+f.a<=288&&f.y>=160&&f.y+f.b<=288&&f.c==0;}
  ok&=waterCount>0;auto before=std::make_unique<EditorWorld>(world);Desktop_EditorClear();world=*before;Desktop_EditorRefresh();ok&=!memcmp(&world,before.get(),sizeof(world));
 }else ok=false;
 // Palette changes are scoped and leave every original bank intact.
 uint16 original[PALETTE_BANK_COUNT][256];memcpy(original,fullPalette,sizeof(original));for(int style=0;style<3;style++){ok&=Desktop_EditorWaterPaletteBegin(style)!=0;Desktop_EditorWaterPaletteEnd();ok&=!memcmp(original,fullPalette,sizeof(original));}
 Desktop_EditorClear();for(int n=0;n<384;n++)ok&=Desktop_EditorWaterCreate((n%32)*32,(n/32)*32,16,16,0)!=0;ok&=!Desktop_EditorWaterCreate(0,0,16,16,0);if(id>=0){uint32 owner=world.nextOwner;Desktop_EditorPaint(id,0,0);ok&=world.nextOwner==owner;}
 world=*saved;currentAct=act;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}

// Manual rendering fixtures run during update, before the engine selects the
// drawing screen. Scope that selection explicitly rather than relying on the
// previous frame's screen-loop cursor.
extern "C" __declspec(dllexport) void Desktop_EditorRenderTestScope(int begin){static ScreenInfo*saved;char flag[8];if(!GetEnvironmentVariableA("DESKTOP_MANIA_TEST",flag,sizeof(flag)))return;if(begin){saved=currentScreen;currentScreen=&screens[0];}else currentScreen=saved;}

extern "C" __declspec(dllexport) int Desktop_EditorWaterOwnerAt(int x,int y){auto*f=editorWaterAt(x,y);return f?f->owner:0;}

extern "C" __declspec(dllexport) int Desktop_EditorPoolTintChecks(){auto*saved=currentScreen;currentScreen=&screens[0];uint16 old=currentScreen->frameBuffer[0];int colors[]={0xA0E8F0,0x00E020,0x4C0E51,0xFFFFFF,0x000000};uint16 pixels[]={0xFFFF,0xF800,0x07E0,0x001F,0x39E7};bool ok=true;for(int color:colors)for(uint16 pixel:pixels){currentScreen->frameBuffer[0]=pixel;DrawRectangle(0,0,1,1,color,256,INK_SUB,true);ok&=currentScreen->frameBuffer[0]==desktopWaterPoolColor(pixel,color);}currentScreen->frameBuffer[0]=old;currentScreen=saved;return ok;}

extern "C" __declspec(dllexport) int Desktop_EditorPoolTileFixture(){if(!loadAct(0))return 0;currentAct=0;auto&a=acts[0];for(auto&pool:a.water)if(pool.type==3&&(pool.d&0x1000000)){int sx=((pool.x+pool.a/2)/128)*8,sy=(pool.y/128)*8;for(int id:a.categories[4])if(a.stamps[id].sourceX==sx&&a.stamps[id].sourceY==sy){Desktop_EditorClear();Desktop_EditorPaint(id,10,10);Desktop_EditorPaint(id,22,10);Desktop_EditorWaterCreate(352,160,128,128,3);Desktop_EditorWaterCreate(520,160,128,128,3);return 1;} }return 0;}
extern "C" __declspec(dllexport) int Desktop_EditorPoolTileChecks(){auto saved=std::make_unique<EditorWorld>(world);int oldAct=currentAct;auto*screen=currentScreen;currentScreen=&screens[0];uint16 old[128*128],dry[128*128];for(int y=0;y<128;y++)for(int x=0;x<128;x++)old[y*128+x]=currentScreen->frameBuffer[(y+160)*currentScreen->pitch+x+160];int ok=Desktop_EditorPoolTileFixture(),bounds[4],compared=0;Desktop_EditorWaterEnabled(0);Desktop_EditorRender(bounds);for(int y=0;y<128;y++)for(int x=0;x<128;x++)dry[y*128+x]=currentScreen->frameBuffer[(y+160)*currentScreen->pitch+x+160];Desktop_EditorWaterEnabled(1);Desktop_EditorRender(bounds);for(int y=0;y<128;y++)for(int x=0;x<128;x++){int code=Desktop_EditorWaterPoint(x+160,y+160),n=(y+160)*currentScreen->pitch+x+160;uint16 before=dry[y*128+x];if(code<0&&before!=0xF81F){compared++;ok&=currentScreen->frameBuffer[n]==(editorWaterOccluded(x+160,y+160,Desktop_EditorWaterOwnerAt(x+160,y+160))?before:desktopWaterPoolColor(before,code));}currentScreen->frameBuffer[n]=old[y*128+x];}world=*saved;currentAct=oldAct;currentScreen=screen;editorRevision++;overlapRevision=0;rigsDirty=true;return ok&&compared>0;}

struct EditorWaterOccluder{uint16 owner,opaque[16],solid[16];uint8 foreground;};static std::vector<EditorWaterOccluder>editorWaterCover[16384];
static void editorWaterBuildOcclusion(){for(int cell=0;cell<16384;cell++){auto&out=editorWaterCover[cell];out.clear();if(editorWaterBuckets[cell].empty()&&(cell<256||editorWaterBuckets[cell-256].empty())&&(cell>=16128||editorWaterBuckets[cell+256].empty()))continue;
 for(int layer=0;layer<2;layer++)eachCellTile(layer,cell,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(hidden)return true;auto*b=getBank(act);if(!b)return true;EditorWaterOccluder cover={};cover.owner=owner;cover.foreground=layer==1;auto&m=b->masks[0][tile&4095];for(int y=0;y<16;y++)for(int x=0;x<16;x++){int px=tile&1024?15-x:x,py=tile&2048?15-y:y;if(!b->pixels[(tile&1023)*256+py*16+px])continue;cover.opaque[y]|=1<<x;int floor=m.floorMasks[x],roof=m.roofMasks[x];if((tile&0x3000)&&floor!=255&&roof!=255&&y>=floor&&y<=roof)cover.solid[y]|=1<<x;}out.push_back(cover);return true;});}}
static bool editorWaterOccluded(int x,int y,int owner){if(x<0||y<0||x>=4096||y>=1024)return false;const EditorWaterOccluder*top=nullptr;int bit=1<<(x&15),row=y&15;for(auto&tile:editorWaterCover[(x/16)+(y/16)*256])if((tile.opaque[row]&bit)&&(!top||tile.owner>top->owner||tile.owner==top->owner&&tile.foreground))top=&tile;return top&&(top->owner>owner||top->foreground||(top->solid[row]&bit));}
extern "C" __declspec(dllexport) int Desktop_EditorWaterVisiblePoint(int x,int y){auto*f=editorWaterAt(x,y);return !f||editorWaterOccluded(x,y,f->owner)?0:Desktop_EditorWaterPoint(x,y);}
extern "C" __declspec(dllexport) int Desktop_EditorWaterVisibleOwnerAt(int x,int y){auto*f=editorWaterAt(x,y);return !f||editorWaterOccluded(x,y,f->owner)?0:f->owner;}
extern "C" __declspec(dllexport) int Desktop_EditorWaterPixelOccluded(int x,int y,int owner){editorWaterCache();return editorWaterOccluded(x,y,owner);}
extern "C" __declspec(dllexport) int Desktop_EditorWaterBodyColor(){static int color;if(color)return color;if(!loadAct(0))return 0;auto&a=acts[0];auto layers=readScene(a);int counts[256]={};for(auto&pool:a.water)if(pool.type==3&&(pool.d&0x1000000))for(int y=std::max(0,pool.y);y<pool.y+pool.b;y+=4)for(int x=std::max(0,pool.x);x<pool.x+pool.a;x+=4)for(auto&layer:layers){if(layer.name!="FG Low"&&layer.name!="FG High")continue;uint16 tile=sourceTile(&layer,x/16,y/16);if(tile==65535)continue;int px=tile&1024?15-(x&15):x&15,py=tile&2048?15-(y&15):y&15;counts[a.bank->pixels[(tile&1023)*256+py*16+px]]++;}int best=-1;for(int i=1;i<256;i++){uint16 c=a.bank->palette[i];int r=(c>>11)*255/31,g=((c>>5)&63)*255/63,b=(c&31)*255/31;if(counts[i]>0&&b>r+32&&b>g+16&&b>96&&(best<0||counts[i]>counts[best]))best=i;}if(best>=0){uint16 c=a.bank->palette[best];color=((c>>11)*255/31)<<16|(((c>>5)&63)*255/63)<<8|(c&31)*255/31;}return color;}

static int editorWaterMaskFixture(){if(!loadAct(0))return 0;Desktop_EditorClear();cleanBank=std::make_shared<EditorBank>(*acts[0].bank);memset(cleanBank->pixels,1,256);for(int x=0;x<16;x++){cleanBank->masks[0][0].floorMasks[x]=0;cleanBank->masks[0][0].roofMasks[x]=15;}cleanBank->palette[1]=0xFC00;
 for(int x=10;x<14;x++){int layer=x==10?1:0,cell=x+10*256;world.tiles[layer][cell]=x==11?0x3000:0;world.act[layer][cell]=128;world.owner[layer][cell]=1;}
 world.nextOwner=1;int owner=Desktop_EditorWaterCreate(160,160,128,128,3);world.owner[0][13+10*256]=++world.nextOwner;editorRevision++;overlapRevision=0;rigsDirty=true;return owner;}
extern "C" __declspec(dllexport) int Desktop_EditorWaterMaskChecks(){auto saved=std::make_unique<EditorWorld>(world);auto oldClean=cleanBank;int act=currentAct,owner=editorWaterMaskFixture(),hit[5];bool ok=owner;
 ok&=Desktop_EditorWaterPoint(164,164)!=0&&!Desktop_EditorWaterVisiblePoint(164,164)&&!Desktop_EditorWaterHit(164,164,hit);
 ok&=!Desktop_EditorWaterVisiblePoint(180,164)&&!Desktop_EditorWaterHit(180,164,hit);
 ok&=Desktop_EditorWaterVisiblePoint(196,164)!=0&&Desktop_EditorWaterHit(196,164,hit)==owner;
 ok&=!Desktop_EditorWaterVisiblePoint(212,164)&&!Desktop_EditorWaterHit(212,164,hit);
 ok&=Desktop_EditorWaterVisiblePoint(240,200)!=0&&Desktop_EditorWaterHit(240,200,hit)==owner;
 auto geometry=std::make_unique<EditorWorld>(world);editorWaterCache();for(int n=0;n<100;n++)Desktop_EditorWaterVisiblePoint(164+n,164);ok&=!memcmp(&world,geometry.get(),sizeof(world));
 world=*saved;cleanBank=oldClean;currentAct=act;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}

extern "C" __declspec(dllexport) int Desktop_EditorWaterActSurface(int tick,uint32*out){
 static bool loaded=false;static uint8 pixels[128*8],mask[128*8];if(!loadAct(0))return 0;auto&a=acts[0];if(!loaded){auto layers=readScene(a);bool found=false;for(auto&pool:a.water)if(pool.type==3&&(pool.d&0x1000000)){int left=((pool.x+pool.a/2)/128)*128;int visible=0;for(int y=0;y<8;y++)for(int x=0;x<128;x++){int index=0;for(auto&layer:layers){if(layer.name!="FG Low"&&layer.name!="FG High")continue;uint16 tile=sourceTile(&layer,(left+x)/16,(pool.y+y)/16);if(tile==65535)continue;int px=(left+x)&15,py=(pool.y+y)&15;if(tile&1024)px=15-px;if(tile&2048)py=15-py;int value=a.bank->pixels[(tile&1023)*256+py*16+px];if(value)index=value;}pixels[y*128+x]=index;uint16 c=a.bank->palette[index];int r=(c>>11)<<3,g=((c>>5)&63)<<2,b=(c&31)<<3;mask[y*128+x]=index&&r>=64&&g>=120&&b>=160;visible+=mask[y*128+x];}if(visible>16){found=true;break;}}if(!found)return 0;loaded=true;}
 bool used[1024]={};if(editorAniPalette(*a.bank,used,0,tick))editorAnimationRevision++;int count=0;for(int n=0;n<128*8;n++){uint16 c=a.bank->palette[pixels[n]];out[n]=mask[n]?0xFF000000u|((c>>11)<<19)|(((c>>5)&63)<<10)|((c&31)<<3):0;count+=mask[n];}return count;
}

extern "C" __declspec(dllexport) int Desktop_EditorWaterTerrainPaletteChecks(){auto saved=std::make_unique<EditorWorld>(world);int oldAct=currentAct;auto*screen=currentScreen;currentScreen=&screens[0];std::vector<uint16>old(128*128),before(128*128);for(int y=0;y<128;y++)for(int x=0;x<128;x++)old[y*128+x]=currentScreen->frameBuffer[(y+160)*currentScreen->pitch+x+160];int ok=Desktop_EditorPoolTileFixture(),bounds[4];Desktop_EditorWaterEnabled(1);Desktop_EditorRender(bounds);for(int y=0;y<128;y++)for(int x=0;x<128;x++)before[y*128+x]=currentScreen->frameBuffer[(y+160)*currentScreen->pitch+x+160];Desktop_EditorWaterCreate(160,160,128,128,4);Desktop_EditorRender(bounds);for(int y=0;y<128;y++)for(int x=0;x<128;x++){int n=(y+160)*currentScreen->pitch+x+160;ok&=before[y*128+x]==currentScreen->frameBuffer[n];currentScreen->frameBuffer[n]=old[y*128+x];}world=*saved;currentAct=oldAct;currentScreen=screen;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;}
