// Reuse Mania's software sprite scaler. Cache one raster per authored size;
// do not rescale art with a second approximate sampling formula.
struct EditorTVRaster{int w,h,frame=-1,line=-1,tick=-2;uint64_t paletteHash=0;std::vector<uint8>indices;std::vector<uint16>colors;};
static std::vector<EditorTVRaster>editorTVRasters;
static int editorTVRasterFor(int w,int h){for(int n=0;n<(int)editorTVRasters.size();n++)if(editorTVRasters[n].w==w&&editorTVRasters[n].h==h)return n;EditorTVRaster r;r.w=w;r.h=h;editorTVRasters.push_back(std::move(r));return editorTVRasters.size()-1;}
static void editorTVRasterRefresh(int id){
 auto&r=editorTVRasters[id];if(r.tick==editorBackgroundTVLastTick)return;r.tick=editorBackgroundTVLastTick;if(!editorBackgroundTVAnimator.frames)return;
 uint16 sourcePalette[256];memcpy(sourcePalette,acts[5].bank->palette,512);for(int row=0;row<8;row++)if(activeGlobalRows[0]&(1<<row))memcpy(sourcePalette+row*16,globalPalette[0]+row*16,32);
 uint64_t hash=1469598103934665603ULL;for(uint16 color:sourcePalette)hash=(hash^color)*1099511628211ULL;
 if(r.frame==editorBackgroundTVAnimator.frameID&&r.line==editorBackgroundTVScanline&&hash==r.paletteHash&&!r.colors.empty())return;
 r.frame=editorBackgroundTVAnimator.frameID;r.line=editorBackgroundTVScanline;r.paletteHash=hash;
 auto*s=currentScreen;Vector2 position=s->position,size=s->size,center=s->center;int pitch=s->pitch,clip[]={s->clipBound_X1,s->clipBound_Y1,s->clipBound_X2,s->clipBound_Y2},water=s->waterDrawPos;Entity*entity=sceneInfo.entity;
 static std::vector<uint16>savedPixels;savedPixels.assign(s->frameBuffer,s->frameBuffer+r.w*r.h);uint16 palette[256];memcpy(palette,fullPalette[0],512);uint8 lines[SCREEN_YSIZE];memcpy(lines,gfxLineBuffer,SCREEN_YSIZE);
 s->position={0,0};s->size={r.w,r.h};s->center={r.w/2,r.h/2};s->pitch=r.w;s->clipBound_X1=s->clipBound_Y1=0;s->clipBound_X2=r.w;s->clipBound_Y2=r.h;s->waterDrawPos=r.h;
 std::fill(s->frameBuffer,s->frameBuffer+r.w*r.h,0);memset(gfxLineBuffer,0,SCREEN_YSIZE);for(int n=0;n<256;n++)fullPalette[0][n]=n;
 Entity tv={};tv.position={r.w<<15,r.h<<15};tv.scale={(r.w<<9)/96,(r.h<<9)/96};tv.drawFX=FX_SCALE;tv.inkEffect=INK_NONE;tv.alpha=255;sceneInfo.entity=&tv;
 DrawSprite(&editorBackgroundTVAnimator,nullptr,false);
 r.indices.resize(r.w*r.h);for(int n=0;n<r.w*r.h;n++){int index=s->frameBuffer[n];r.indices[n]=index;s->frameBuffer[n]=index?sourcePalette[index]:0;}
 // In the native level the CRT has an opaque black backing. Keep that backing
 // local to the screen, including artwork's index-zero pixels; outside stays clear.
 for(int y=r.line;y<r.h;y+=2)DrawLine(0,y,r.w-1,y,0x404060,96,INK_BLEND,true);
 r.colors.assign(s->frameBuffer,s->frameBuffer+r.w*r.h);
 memcpy(s->frameBuffer,savedPixels.data(),savedPixels.size()*2);memcpy(fullPalette[0],palette,512);memcpy(gfxLineBuffer,lines,SCREEN_YSIZE);sceneInfo.entity=entity;
 s->position=position;s->size=size;s->center=center;s->pitch=pitch;s->clipBound_X1=clip[0];s->clipBound_Y1=clip[1];s->clipBound_X2=clip[2];s->clipBound_Y2=clip[3];s->waterDrawPos=water;
}
