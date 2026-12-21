// Authored EggTV screens are separate native objects behind SPZ2's bezel
// tiles. Keep only the part inside each placed source section.
struct EditorBackgroundTV{uint16 owner;int x,y,w,h,l,t,r,b,layer;int raster=-1;};
static std::vector<EditorBackgroundTV>editorBackgroundTVs;
static Animator editorBackgroundTVAnimator;static uint32 editorBackgroundTVGeometry;static int editorBackgroundTVLastTick=-1,editorBackgroundTVScanline;
#include "desktop-editor-tv-native-raster.inc"
static int editorTVValue(const EditorNativeObject&o,const char*field,int component=0){for(auto&v:o.vars)if(editorHash(v.hash.data(),field)&&v.bytes.size()>=(size_t)(component+1)*4){int value;memcpy(&value,v.bytes.data()+component*4,4);return value;}return 0;}
static void editorBackgroundTVPrepare(){
 if(editorBackgroundTVGeometry==editorRevision)return;editorBackgroundTVGeometry=editorRevision;editorBackgroundTVs.clear();
 for(auto&f:world.features)if(f.owner&&f.type==7&&f.act==5){loadEditorNativeObjects(5);for(auto&o:editorNativeObjects)if(o.act==5&&o.name=="EggTV"&&(editorNativeInt(o,"filter")&1)){
  int w=editorTVValue(o,"size")>>16,h=editorTVValue(o,"size",1)>>16;if(w<=0||h<=0)continue;int x=(o.x>>16)-w/2,y=(o.y>>16)-h/2;
  int l=std::max(x,f.a),t=std::max(y,f.b),r=std::min(x+w,f.a+f.c),b=std::min(y+h,f.b+f.d);if(l>=r||t>=b)continue;int dx=f.x-f.a,dy=f.y-f.b;
  if(l+dx>=screens[0].size.x||t+dy>=screens[0].size.y||r+dx<=0||b+dy<=0)continue;
  editorBackgroundTVs.push_back({(uint16)f.owner,x+dx,y+dy,w,h,l+dx,t+dy,r+dx,b+dy,editorNativeInt(o,"drawOverTV")?3:1,editorTVRasterFor(w,h)});
 }}
 if(!editorBackgroundTVs.empty()&&!editorBackgroundTVAnimator.frames){uint16 file=LoadSpriteAnimation("SPZ2/EggTV.bin",SCOPE_STAGE);SetSpriteAnimation(file,0,&editorBackgroundTVAnimator,true,0);}
}
static bool editorBackgroundTVTick(int tick,int preview){editorBackgroundTVPrepare();if(preview==5&&!editorBackgroundTVAnimator.frames){uint16 file=LoadSpriteAnimation("SPZ2/EggTV.bin",SCOPE_STAGE);SetSpriteAnimation(file,0,&editorBackgroundTVAnimator,true,0);}if((editorBackgroundTVs.empty()&&preview!=5)||!editorBackgroundTVAnimator.frames||tick==editorBackgroundTVLastTick)return false;int before=editorBackgroundTVAnimator.frameID,oldLine=editorBackgroundTVScanline;editorBackgroundTVLastTick=tick;ProcessAnimation(&editorBackgroundTVAnimator);editorBackgroundTVScanline=(tick>>1)&1;return before!=editorBackgroundTVAnimator.frameID||oldLine!=editorBackgroundTVScanline;}
static bool editorBackgroundTVCovers(const EditorBackgroundTV&tv,int x,int y){return x>=tv.l&&x<tv.r&&y>=tv.t&&y<tv.b&&x>=tv.x&&x<tv.x+tv.w&&y>=tv.y&&y<tv.y+tv.h;}
static uint8 editorBackgroundTVPixel(const EditorBackgroundTV&tv,int x,int y){if(!editorBackgroundTVCovers(tv,x,y)||tv.raster<0)return 0;editorTVRasterRefresh(tv.raster);auto&r=editorTVRasters[tv.raster];return r.indices.empty()?0:r.indices[(y-tv.y)*r.w+x-tv.x];}
static uint16 editorBackgroundTVColor(const EditorBackgroundTV&tv,int x,int y,uint8 index){if(!editorBackgroundTVCovers(tv,x,y)||tv.raster<0)return 0xF81F;editorTVRasterRefresh(tv.raster);auto&r=editorTVRasters[tv.raster];return r.colors.empty()?0:r.colors[(y-tv.y)*r.w+x-tv.x];}
static uint16 editorTVBlendLine(uint16 c){uint16 line=rgb32To16_R[64]|rgb32To16_G[64]|rgb32To16_B[96];return ((c&0xF7DE)>>1)+((line&0xF7DE)>>1);}
static void editorBackgroundTVDraw(const EditorBackgroundTV&tv,bool matte=false){for(int y=std::max(0,tv.t);y<std::min(currentScreen->size.y,tv.b);y++)for(int x=std::max(0,tv.l);x<std::min(currentScreen->size.x,tv.r);x++)if(editorBackgroundTVCovers(tv,x,y)){auto&dst=currentScreen->frameBuffer[y*currentScreen->pitch+x];if(matte){dst=0;continue;}uint8 c=editorBackgroundTVPixel(tv,x,y);if(c)dst=editorBackgroundTVColor(tv,x,y,c);else if(((y-tv.y)&1)==editorBackgroundTVScanline)dst=editorTVBlendLine(dst==0xF81F?0:dst);}}
static void editorBackgroundTVDrawOwner(int owner,int layer){editorBackgroundTVPrepare();for(auto&tv:editorBackgroundTVs)if(tv.owner==owner&&(layer==0||tv.layer==layer))editorBackgroundTVDraw(tv,layer==0);}
static void editorBackgroundTVPreview(const EditorStamp&s,int px,int py,int layer){if(currentAct!=5||s.featureFlip||!editorBackgroundTVAnimator.frames)return;loadEditorNativeObjects(5);for(auto&o:editorNativeObjects)if(o.act==5&&o.name=="EggTV"&&(editorNativeInt(o,"filter")&1)){
 int order=editorNativeInt(o,"drawOverTV")?3:1;if(layer!=0&&order!=layer)continue;int w=editorTVValue(o,"size")>>16,h=editorTVValue(o,"size",1)>>16;if(w<=0||h<=0)continue;int x=(o.x>>16)-w/2,y=(o.y>>16)-h/2,left=s.sourceX*16,top=s.sourceY*16,dx=px-left,dy=py-top;
 EditorBackgroundTV tv={0,x+dx,y+dy,w,h,std::max(x,left)+dx,std::max(y,top)+dy,std::min(x+w,left+s.w*16)+dx,std::min(y+h,top+s.h*16)+dy,order,editorTVRasterFor(w,h)};if(tv.l<tv.r&&tv.t<tv.b)editorBackgroundTVDraw(tv,layer==0);
}}
