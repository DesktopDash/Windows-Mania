// Cache the terrain layer independently of the moving-sprite framebuffer.
// Animation changes invalidate only cells whose final displayed pixels change.
struct EditorSourceImage{
 EditorBank*bank=nullptr;int tile=0,tv=-1,tvX=0,tvY=0;uint8 indices[256]={};uint16 colors[256]={};std::vector<uint8>used;uint64_t paletteHash=0;uint32 version=0;
 bool refresh(){if(tv>=0){uint8 pixels[256];uint16 palettePixels[256];auto&screen=editorBackgroundTVs[tv];for(int y=0;y<16;y++)for(int x=0;x<16;x++){int n=x+y*16;pixels[n]=editorBackgroundTVPixel(screen,tvX+x,tvY+y);palettePixels[n]=editorBackgroundTVCovers(screen,tvX+x,tvY+y)?editorBackgroundTVColor(screen,tvX+x,tvY+y,pixels[n]):0xF81F;}bool changed=!version||memcmp(indices,pixels,256)||memcmp(colors,palettePixels,512);if(changed){memcpy(indices,pixels,256);memcpy(colors,palettePixels,512);version++;}return changed;}auto*src=bank->pixels+tile*256;bool bitmap=!version||memcmp(src,indices,256);if(bitmap){memcpy(indices,src,256);used.clear();bool seen[256]={};for(uint8 c:indices)if(c&&!seen[c]){seen[c]=true;used.push_back(c);}}
  uint64_t hash=1469598103934665603ULL;for(uint8 c:used)hash=(hash^((uint32)bank->palette[c]|((uint32)c<<16)))*1099511628211ULL;
  if(!bitmap&&hash==paletteHash)return false;paletteHash=hash;for(int n=0;n<256;n++)colors[n]=indices[n]?bank->palette[indices[n]]:0xF81F;version++;return true;
 }
};
struct EditorRenderTile{int x,y,clipL,clipR,image;uint16 tile,owner;uint8 act,layer;uint32 version=0;};
static std::vector<EditorSourceImage>editorSourceImages;
static std::vector<EditorRenderTile>editorRenderTiles;
static std::vector<int>editorRenderCells[16384];
static std::vector<uint16>editorRenderPixels;
static std::vector<std::vector<std::pair<int,int>>>editorRenderSpans;
static uint16 editorRenderCoverage[16384][16];static uint8 editorRenderChangedCells[16384];
static int editorRenderW,editorRenderH,editorRenderBounds[4];static uint32 editorRenderGeometry,editorRenderSerial;
static bool editorRenderWaterState;static bool editorRenderFull;static std::vector<int>editorRenderDirty;
static void editorRenderCell(int cell){
 int left=(cell&255)*16,top=(cell/256)*16;if(left>=editorRenderW||top>=editorRenderH)return;int right=std::min(left+16,editorRenderW),bottom=std::min(top+16,editorRenderH);bool wet=editorWaterHasRegions&&editorWaterCellHasRegion(cell);memset(editorRenderCoverage[cell],0,sizeof(editorRenderCoverage[cell]));
 for(int y=top;y<bottom;y++)std::fill(editorRenderPixels.begin()+y*editorRenderW+left,editorRenderPixels.begin()+y*editorRenderW+right,0xF81F);
 uint8 pendingBlend[256]={};int uncovered=(right-left)*(bottom-top);for(auto it=editorRenderCells[cell].rbegin();it!=editorRenderCells[cell].rend()&&uncovered; ++it){int id=*it;auto&t=editorRenderTiles[id];auto&image=editorSourceImages[t.image];int l=std::max({left,t.x,t.clipL}),r=std::min({right,t.x+16,t.clipR}),u=std::max(top,t.y),b=std::min(bottom,t.y+16);if(l>=r||u>=b)continue;
  for(int y=u;y<b;y++){int sy=t.tile&2048?15-(y-t.y):y-t.y;auto*dst=editorRenderPixels.data()+y*editorRenderW;for(int x=l;x<r;x++){int sx=t.tile&1024?15-(x-t.x):x-t.x,n=sy*16+sx;int local=(y-top)*16+x-left;bool covered=image.indices[n]!=0,matte=false;if(image.tv>=0){auto&tv=editorBackgroundTVs[image.tv];bool inside=editorBackgroundTVCovers(tv,x,y);matte=t.layer==0;covered=inside&&(matte||image.indices[n]);if(inside&&!matte&&!image.indices[n]&&((y-tv.y)&1)==editorBackgroundTVScanline&&!(editorRenderCoverage[cell][y&15]&(1<<(x&15)))){pendingBlend[local]++;continue;}}if(covered&&!(editorRenderCoverage[cell][y&15]&(1<<(x&15)))){uncovered--;editorRenderCoverage[cell][y&15]|=1<<(x&15);uint16 c=matte?0:image.colors[n];if(wet)c=editorWaterTileColor(x,y,image.indices[n],c,image.bank);for(int blend=0;blend<pendingBlend[local];blend++)c=editorTVBlendLine(c);dst[x]=c;}}}
 }
}
static void editorRenderCached(int*r,bool copy){
 EditorProfileScope profile(1);editorWaterCache();rebuildRigs();int w=currentScreen->size.x,h=currentScreen->size.y;bool full=editorRenderGeometry!=editorRevision||editorRenderW!=w||editorRenderH!=h||editorRenderWaterState!=editorWaterEnabled;
 bool dirty[16384]={},rows[SCREEN_YSIZE]={};editorRenderDirty.clear();memset(editorRenderChangedCells,0,sizeof(editorRenderChangedCells));editorRenderFull=full;
 if(full){editorRenderGeometry=editorRevision;editorRenderW=w;editorRenderH=h;editorRenderWaterState=editorWaterEnabled;editorRenderPixels.assign((size_t)w*h,0xF81F);memset(editorRenderCoverage,0,sizeof(editorRenderCoverage));editorRenderSpans.clear();editorRenderSpans.resize(h);editorRenderTiles.clear();editorSourceImages.clear();editorBackgroundTVPrepare();for(auto&cell:editorRenderCells)cell.clear();editorRenderBounds[0]=w;editorRenderBounds[1]=h;editorRenderBounds[2]=editorRenderBounds[3]=0;
  for(int layer=0;layer<2;layer++)for(int c=0;c<16384;c++)eachCellTile(layer,c,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(hidden)return true;auto*b=getBank(act);if(!b)return true;auto*rig=rigFor(owner);int x=(c&255)*16+(rig?rig->ox:0),y=(c/256)*16+(rig?rig->oy:0);editorRenderBounds[0]=std::min(editorRenderBounds[0],x);editorRenderBounds[1]=std::min(editorRenderBounds[1],y);editorRenderBounds[2]=std::max(editorRenderBounds[2],x+16);editorRenderBounds[3]=std::max(editorRenderBounds[3],y+16);if(x>=w||x+16<=0||y>=h||y+16<=0)return true;editorRenderTiles.push_back({x,y,rig&&rig->side<0?rig->l+rig->ox+1:-99999,rig&&rig->side>0?rig->r+rig->ox-1:99999,-1,tile,owner,act,(uint8)(layer*2+1),0});return true;});
  for(int id=0;id<(int)editorBackgroundTVs.size();id++){auto&tv=editorBackgroundTVs[id];for(int y=std::max(0,tv.t)/16*16;y<std::min(h,tv.b);y+=16)for(int x=std::max(0,tv.l)/16*16;x<std::min(w,tv.r);x+=16){EditorSourceImage image;image.bank=acts[5].bank.get();image.tv=id;image.tvX=x;image.tvY=y;int source=editorSourceImages.size();editorSourceImages.push_back(std::move(image));editorRenderTiles.push_back({x,y,tv.l,tv.r,source,0,tv.owner,5,(uint8)(tv.layer+1),0});editorRenderTiles.push_back({x,y,tv.l,tv.r,source,0,tv.owner,5,0,0});editorRenderBounds[0]=std::min(editorRenderBounds[0],x);editorRenderBounds[1]=std::min(editorRenderBounds[1],y);editorRenderBounds[2]=std::max(editorRenderBounds[2],x+16);editorRenderBounds[3]=std::max(editorRenderBounds[3],y+16);}}
  std::stable_sort(editorRenderTiles.begin(),editorRenderTiles.end(),[](auto&a,auto&b){return a.owner!=b.owner?a.owner<b.owner:a.layer<b.layer;});std::unordered_map<uint64_t,int>images;
  for(int id=0;id<(int)editorRenderTiles.size();id++){auto&t=editorRenderTiles[id];auto*b=getBank(t.act);if(t.image<0){uint64_t key=(uint64_t)(uintptr_t)b^((uint64_t)(t.tile&1023)<<48);auto it=images.find(key);if(it==images.end()){t.image=editorSourceImages.size();images[key]=t.image;EditorSourceImage image;image.bank=b;image.tile=t.tile&1023;editorSourceImages.push_back(std::move(image));}else t.image=it->second;}
   int l=std::max(0,t.x)/16,u=std::max(0,t.y)/16,rr=std::min(w-1,t.x+15)/16,bb=std::min(h-1,t.y+15)/16;for(int y=u;y<=bb;y++)for(int x=l;x<=rr;x++)if(x<256&&y<64){int cell=x+y*256;editorRenderCells[cell].push_back(id);dirty[cell]=true;}
  }
 }
 for(auto&image:editorSourceImages)image.refresh();
 for(auto&t:editorRenderTiles){auto&image=editorSourceImages[t.image];if(t.version==image.version)continue;t.version=image.version;int l=std::max(0,t.x)/16,u=std::max(0,t.y)/16,rr=std::min(w-1,t.x+15)/16,bb=std::min(h-1,t.y+15)/16;for(int y=u;y<=bb;y++)for(int x=l;x<=rr;x++)if(x<256&&y<64)dirty[x+y*256]=true;}
 for(int cell=0;cell<16384;cell++)if(dirty[cell]){int l=(cell&255)*16,u=(cell/256)*16,rr=std::min(l+16,w),bb=std::min(u+16,h);uint16 before[256],oldCoverage[16];memcpy(oldCoverage,editorRenderCoverage[cell],32);if(!full)for(int y=u;y<bb;y++)memcpy(before+(y-u)*16,editorRenderPixels.data()+y*w+l,(rr-l)*2);editorRenderCell(cell);bool changed=full||memcmp(oldCoverage,editorRenderCoverage[cell],32);for(int y=u;y<bb&&!changed;y++)changed=memcmp(before+(y-u)*16,editorRenderPixels.data()+y*w+l,(rr-l)*2)!=0;if(changed){editorRenderDirty.push_back(cell);editorRenderChangedCells[cell]=1;for(int y=u;y<bb;y++)rows[y]=true;}}
 if(full||!editorRenderDirty.empty())editorRenderSerial++;
 for(int y=0;y<h;y++)if(rows[y]){auto&spans=editorRenderSpans[y];spans.clear();for(int x=0;x<w;){while(x<w&&!(x<4096&&(editorRenderCoverage[(x>>4)+(y>>4)*256][y&15]&(1<<(x&15)))))x++;int l=x;while(x<w&&(x<4096&&(editorRenderCoverage[(x>>4)+(y>>4)*256][y&15]&(1<<(x&15)))))x++;if(x>l)spans.push_back({l,x});}}
 if(copy)for(int y=0;y<h;y++)for(auto span:editorRenderSpans[y])memcpy(currentScreen->frameBuffer+y*currentScreen->pitch+span.first,editorRenderPixels.data()+y*w+span.first,(span.second-span.first)*2);
 memcpy(r,editorRenderBounds,16);
}
extern "C" __declspec(dllexport) void Desktop_EditorRender(int*r){editorRenderCached(r,true);}
extern "C" __declspec(dllexport) const uint16*Desktop_EditorRenderDetached(int*r,int*pitch){editorRenderCached(r,false);*pitch=editorRenderW;return editorRenderPixels.data();}
extern "C" __declspec(dllexport) uint32 Desktop_EditorRenderSerial(){return editorRenderSerial;}
extern "C" __declspec(dllexport) int Desktop_EditorRenderChanges(int*out,int capacity){if(editorRenderFull)return -1;int count=0;for(int y=0;y<64;y++)for(int x=0;x<256;){int cell=x+y*256;if(!editorRenderChangedCells[cell]){x++;continue;}int l=x++;while(x<256&&editorRenderChangedCells[x+y*256])x++;if(count>=capacity)return -1;int*p=out+count++*4;p[0]=l*16;p[1]=y*16;p[2]=std::min(x*16,editorRenderW);p[3]=std::min(y*16+16,editorRenderH);}return count;}

extern "C" __declspec(dllexport) int Desktop_EditorHiddenCacheChecks(){
 if(!getenv("DESKTOP_MANIA_TEST")||!loadAct(0))return 0;auto saved=std::make_unique<EditorWorld>(world);auto*screen=currentScreen;currentScreen=&screens[0];auto*b=acts[0].bank.get();uint8 pixels[512];memcpy(pixels,b->pixels+1022*256,512);uint16 colors[3]={b->palette[1],b->palette[2],b->palette[3]};int oldAct=currentAct;currentAct=0;Desktop_EditorClear();b->palette[1]=0xF800;b->palette[2]=0x07E0;b->palette[3]=0x001F;memset(b->pixels+1022*256,1,256);memset(b->pixels+1023*256,2,256);placeCellTile(0,2+2*256,1022,0,1,0);placeCellTile(1,2+2*256,1023,0,2,0);editorRevision++;int bounds[4];editorRenderCached(bounds,false);auto serial=editorRenderSerial;memset(b->pixels+1022*256,3,256);editorRenderCached(bounds,false);int hidden=serial==editorRenderSerial&&editorRenderPixels[32*editorRenderW+32]==0x07E0;
 memset(b->pixels+1023*256,0,256);editorRenderCached(bounds,false);int reveal=editorRenderSerial!=serial&&editorRenderPixels[32*editorRenderW+32]==0x001F;
 memcpy(b->pixels+1022*256,pixels,512);for(int n=0;n<3;n++)b->palette[n+1]=colors[n];world=*saved;currentAct=oldAct;currentScreen=screen;editorRevision++;overlapRevision=0;rigsDirty=true;return hidden&&reveal;
}
