// A cropped retail foreground, kept separate from saved level-builder terrain.
static std::vector<SourceLayer> bossArenaLayers;
static std::shared_ptr<EditorBank> bossArenaBank;
static int bossArenaSX,bossArenaSY,bossArenaDX,bossArenaDY,bossArenaHalf,bossArenaTop,bossArenaBottom;
static bool bossArenaRepeat;static int bossArenaRepeatL,bossArenaRepeatR,bossArenaRepeatSource,bossArenaRepeatWidth;
static int bossArenaFloorMinY=-0x7FFFFFFF;static bool bossArenaEnabled=true;static int bossArenaFrame;
static std::vector<uint8>bossArenaShaftFrames;
static int bossArenaLowOffset,bossArenaLiftScroll,bossArenaAct,bossArenaPocket,bossArenaTick;
extern "C" __declspec(dllexport) void Desktop_KingFloor(int width,int floor,int*bounds,uint32*rgba,uint16*packed,int alpha);
struct BossArenaPatch{int x=0,y=0,w=0,h=0;std::vector<uint16>tiles;};static BossArenaPatch bossArenaPatches[4];
struct ArenaFallingTile{uint16 tile;int layer,tx,ty,delay,x,y,velocity;};
static std::vector<ArenaFallingTile> bossArenaDebris;
static uint32*bossArenaRGBA;static uint16*bossArena565;static int bossArenaAlpha=255;
static void bossArenaTile(const EditorBank&b,uint16 tile,int x,int y){
 if(tile==65535)return;
 for(int yy=0;yy<16;yy++){int sy=y+yy;if(sy<0||sy>=currentScreen->size.y||sy<bossArenaDY+bossArenaTop||sy>=bossArenaDY+bossArenaBottom)continue;for(int xx=0;xx<16;xx++){int sx=x+xx;if(sx<0||sx>=currentScreen->size.x||sx<bossArenaDX-bossArenaHalf||sx>=bossArenaDX+bossArenaHalf)continue;
  int px=tile&1024?15-xx:xx,py=tile&2048?15-yy:yy;uint8 c=b.pixels[(tile&1023)*256+py*16+px];if(!c)continue;int index=sy*currentScreen->pitch+sx;uint16 color=b.palette[c];
  if(bossArenaAlpha<255&&bossArenaRGBA&&bossArena565){
   uint16 before=currentScreen->frameBuffer[index];uint32 dst=0;
   if(before!=0xF81F){if(bossArenaRGBA[index]&&bossArena565[index]==before)dst=bossArenaRGBA[index];else dst=0xFF000000|(((before>>11)&31)*255/31<<16)|(((before>>5)&63)*255/63<<8)|(before&31)*255/31;}
   int a=bossArenaAlpha,remain=255-a,r=((color>>11)&31)*a/31+((dst>>16)&255)*remain/255,g=((color>>5)&63)*a/63+((dst>>8)&255)*remain/255,blue=(color&31)*a/31+(dst&255)*remain/255;
   color=((r>>3)<<11)|((g>>2)<<5)|(blue>>3);bossArenaRGBA[index]=((uint32)(a+(dst>>24)*remain/255)<<24)|(r<<16)|(g<<8)|blue;bossArena565[index]=color;
  }
  currentScreen->frameBuffer[index]=color;
 }}
}
extern "C" __declspec(dllexport) int Desktop_BossArena(int action,int*data){
 if(!action){bossArenaShaftFrames.clear();bossArenaLayers.clear();bossArenaDebris.clear();bossArenaBank.reset();bossArenaPocket=0;bossArenaFrame=0;bossArenaRepeat=false;for(auto&p:bossArenaPatches)p=BossArenaPatch{};return 1;}
 if(action==1){
  if(!data||data[0]<0||data[0]>=ACTS)return 0;
  bossArenaShaftFrames.clear();if(data[0]==7){ImageGIF gif;if(gif.Load("Data/Sprites/FBZ/AniTiles.gif",true)){std::vector<uint8>pixels(gif.width*gif.height);gif.pixels=pixels.data();gif.Load(nullptr,false);gif.pixels=nullptr;if(gif.width>=512&&gif.height>=32){bossArenaShaftFrames.resize(8*512);for(int f=0;f<8;f++)for(int y=0;y<32;y++)memcpy(bossArenaShaftFrames.data()+f*512+y*16,pixels.data()+y*gif.width+384+f*16,16);}}}
  bossArenaAct=data[0];bossArenaPocket=0;bossArenaFrame=0;auto&a=acts[data[0]];bossArenaBank=loadBank(a);if(!bossArenaBank)return 0;
  bossArenaDebris.clear();for(auto&p:bossArenaPatches)p=BossArenaPatch{};bossArenaLayers=readScene(a,true);if(bossArenaLayers.empty()){bossArenaBank.reset();return 0;}
  bossArenaSX=data[1];bossArenaSY=data[2];bossArenaDX=data[3];bossArenaDY=data[4];
  bossArenaHalf=data[5];bossArenaTop=data[6];bossArenaBottom=data[7];
  bossArenaFloorMinY=-0x7FFFFFFF;bossArenaRepeat=false;bossArenaEnabled=true;bossArenaLowOffset=bossArenaLiftScroll=0;
 }
 if(action==22&&data)bossArenaFloorMinY=data[0];
 if(action==2&&data){bossArenaDX+=data[0];bossArenaDY+=data[1];if(bossArenaRepeat){bossArenaRepeatL+=data[0];bossArenaRepeatR+=data[0];}}
 if(action==3&&data){bossArenaRepeat=true;bossArenaRepeatL=data[0];bossArenaRepeatR=data[1];bossArenaRepeatSource=data[2];bossArenaRepeatWidth=data[3];}
 if(action==4&&data)bossArenaEnabled=data[0]!=0;
 if(action==11&&data&&data[0]>=0&&data[0]<4){auto&p=bossArenaPatches[data[0]];p.w=data[3];p.h=data[4];p.x=data[5];p.y=data[6];p.tiles.assign(p.w*p.h,65535);for(auto&l:bossArenaLayers)if(l.name=="FG Low"){for(int y=0;y<p.h;y++)for(int x=0;x<p.w;x++){int tx=data[1]/16+x,ty=data[2]/16+y;p.tiles[y*p.w+x]=sourceTile(&l,tx,ty);if(tx>=0&&tx<l.w&&ty>=0&&ty<l.h)l.tiles[ty*l.w+tx]=65535;}}}
 if(action==12&&data&&data[0]>=0&&data[0]<4){auto&p=bossArenaPatches[data[0]];p.x=data[1];p.y=data[2];}
 if(action==20&&data){static ScreenInfo*saved;if(data[0]){saved=currentScreen;currentScreen=&screens[0];}else if(saved)currentScreen=saved;return 1;}
 if(action==21&&data){data[0]=(int)bossArenaShaftFrames.size();uint32 h=2166136261u;if(bossArenaBank)for(int i=0;i<512;i++)h=(h^bossArenaBank->pixels[379*256+i])*16777619u;data[1]=(int)h;return bossArenaBank!=nullptr;}
 if(action==19&&data){data[0]=bossArenaDX-bossArenaHalf;data[1]=bossArenaDY+bossArenaTop;data[2]=bossArenaDX+bossArenaHalf;data[3]=bossArenaDY+bossArenaBottom;data[4]=currentScreen->pitch;data[5]=currentScreen->size.x;data[6]=currentScreen->size.y;data[7]=bossArenaEnabled;return bossArenaFrame;}
 if(action==18){bossArenaFrame=data?data[0]:0;}
 if(action==16){bossArenaLayers=readScene(acts[bossArenaAct],2);bossArenaPocket=1;bossArenaTick=0;}
 if(action==17&&data){bossArenaTick=data[0];if(bossArenaBank&&!bossArenaShaftFrames.empty()){int f=(bossArenaTick/4)&7;for(int y=0;y<32;y++)memcpy(bossArenaBank->pixels+379*256+(y/16)*256+(y%16)*16,bossArenaShaftFrames.data()+f*512+y*16,16);}}
 if(action==14&&data){bossArenaSX=data[0];bossArenaSY=data[1];}
 if(action==10&&data)bossArenaLiftScroll=data[0];
 if(action==6&&data)bossArenaLowOffset=data[0];
 // Collapse only the copied foreground. Keep the host stage and builder intact.
 if(action==7&&data&&bossArenaBank){
  int layer=0;for(auto&l:bossArenaLayers){if(l.name==(data[4]?"FG High":"FG Low")){
   int ltx=data[0]>>4,r=(data[2]+15)>>4,t=data[1]>>4,b=(data[3]+15)>>4;
   for(int ty=t;ty<b;ty++)for(int tx=ltx;tx<r;tx++){uint16 tile=sourceTile(&l,tx,ty);if(tile!=65535){int delay=3*((b-t)+2*abs((r-ltx)/2-(tx-ltx))-(ty-t));bossArenaDebris.push_back({tile,layer,tx,ty,delay,tx*16,ty*65536*16,0});}}
  }layer++;}
 }
 if(action==8&&bossArenaBank){
  for(auto&d:bossArenaDebris){if(d.delay>0){if(!--d.delay){auto&l=bossArenaLayers[d.layer];if(d.tx>=0&&d.tx<l.w&&d.ty>=0&&d.ty<l.h)l.tiles[d.ty*l.w+d.tx]=65535;}}else{d.y+=d.velocity;d.velocity+=0x3800;}}
  bossArenaDebris.erase(std::remove_if(bossArenaDebris.begin(),bossArenaDebris.end(),[](const ArenaFallingTile&d){return !d.delay&&(d.y>>16)-bossArenaSY+bossArenaDY>currentScreen->size.y+32;}),bossArenaDebris.end());
 }
 return bossArenaBank!=nullptr;
}
static int bossArenaFloorQuery(int x,int from,int to,int plane,int*height,int*angle,bool visual){
 if(!bossArenaBank||!bossArenaEnabled||(!bossArenaPocket&&(x<bossArenaDX-bossArenaHalf||x>=bossArenaDX+bossArenaHalf)))return 0;
 int ox=bossArenaSX-bossArenaDX,oy=bossArenaSY-bossArenaDY,sx=x+ox,best=0x7FFFFFFF,bestAngle=0;
 if(bossArenaRepeat){if(x<bossArenaRepeatL||x>=bossArenaRepeatR)return 0;sx=bossArenaRepeatSource+(x-bossArenaRepeatL)%bossArenaRepeatWidth;}
 for(auto&l:bossArenaLayers)if(strstr(l.name.c_str(),"FG"))for(int ty=std::max(0,(from+oy)/16-1);ty<std::min(l.h,(to+oy)/16+2);ty++){
  if(!visual&&ty*16<bossArenaFloorMinY)continue;uint16 t=sourceTile(&l,sx>>4,ty);if(t==65535||!(t&(plane?0x4000:0x1000)))continue;
  int f=bossArenaBank->masks[plane&1][t&4095].floorMasks[sx&15],a=bossArenaBank->info[plane&1][t&4095].floorAngle;
  if(f==255||(a>=64&&a<=192))continue;int y=ty*16+f-oy;
  if(y>=from&&y<=to&&y>=bossArenaDY+bossArenaTop&&y<bossArenaDY+bossArenaBottom&&y<best){best=y;bestAngle=a;}
 }
 if(best==0x7FFFFFFF)return 0;*height=best;if(angle)*angle=bestAngle;return 1;
}
extern "C" __declspec(dllexport) int Desktop_BossArenaFloor(int x,int from,int to,int plane,int*height,int*angle){return bossArenaFloorQuery(x,from,to,plane,height,angle,false);}
// Decorative balcony masking must not inherit player collision exclusions.
extern "C" __declspec(dllexport) int Desktop_BossArenaVisualFloor(int x,int from,int to,int plane,int*height,int*angle){return bossArenaFloorQuery(x,from,to,plane,height,angle,true);}
extern "C" __declspec(dllexport) void Desktop_BossArenaRender(int*bounds){
 bounds[0]=bounds[1]=100000;bounds[2]=bounds[3]=0;if(!bossArenaBank||!bossArenaEnabled)return;
 int ox=bossArenaSX-bossArenaDX,oy=bossArenaSY-bossArenaDY;
 if(bossArenaPocket){
  int l=std::max(0,bossArenaDX-bossArenaHalf),r=std::min(currentScreen->size.x,bossArenaDX+bossArenaHalf),t=std::max(0,bossArenaDY+bossArenaTop),b=std::min(currentScreen->size.y,bossArenaDY+bossArenaBottom);
  for(int y=t;y<b;y++)for(int x=l;x<r;x++)currentScreen->frameBuffer[y*currentScreen->pitch+x]=0;
  for(auto&layer:bossArenaLayers){if(strstr(layer.name.c_str(),"FG")||layer.name=="Lift Background"||layer.group>=DRAWGROUP_COUNT||layer.bands.empty()||layer.lines.empty())continue;int h=layer.h*16,w=layer.w*16;
   for(int y=t;y<b;y++){int row=(y-(bossArenaDY+bossArenaTop)+(int64)(bossArenaSY+bossArenaTop)*layer.factor/256+(int64)bossArenaTick*layer.speed/256)%h;if(row<0)row+=h;int band=row<(int)layer.lines.size()?layer.lines[row]:0;if(band>=(int)layer.bands.size())continue;auto&scroll=layer.bands[band];
    for(int x=l;x<r;x++){int col=(x-(bossArenaDX-bossArenaHalf)+(int64)(bossArenaSX-bossArenaHalf)*scroll.factor/256+(int64)bossArenaTick*scroll.speed/256)%w;if(col<0)col+=w;uint16 tile=sourceTile(&layer,col/16,row/16);if(tile==65535)continue;int px=tile&1024?15-(col&15):col&15,py=tile&2048?15-(row&15):row&15;uint8 c=bossArenaBank->pixels[(tile&1023)*256+py*16+px];if(c)currentScreen->frameBuffer[y*currentScreen->pitch+x]=bossArenaBank->palette[c];}
   }
  }bounds[0]=l;bounds[1]=t;bounds[2]=r;bounds[3]=b;
 }
 if(bossArenaFrame){int l=bossArenaDX-bossArenaHalf,t=bossArenaDY+bossArenaTop,r=bossArenaDX+bossArenaHalf,b=bossArenaDY+bossArenaBottom;
  for(int y=std::max(0,t-4);y<std::min(currentScreen->size.y,b+4);y++)for(int x=std::max(0,l-4);x<std::min(currentScreen->size.x,r+4);x++){if(x>=l&&x<r&&y>=t&&y<b)continue;bool outer=x<l-2||x>=r+2||y<t-2||y>=b+2;currentScreen->frameBuffer[y*currentScreen->pitch+x]=outer?0x1082:0x52AA;}
  bounds[0]=std::min(bounds[0],l-4);bounds[1]=std::min(bounds[1],t-4);bounds[2]=std::max(bounds[2],r+4);bounds[3]=std::max(bounds[3],b+4);
 }
 if(bossArenaRepeat){
  for(auto&l:bossArenaLayers)for(int ty=(bossArenaSY+bossArenaTop)>>4;ty<(bossArenaSY+bossArenaBottom+15)>>4;ty++)for(int x=bossArenaRepeatL;x<bossArenaRepeatR;x+=16){
   uint16 tile=sourceTile(&l,(bossArenaRepeatSource+(x-bossArenaRepeatL)%bossArenaRepeatWidth)>>4,ty);if(tile==65535)continue;
   auto&b=*bossArenaBank;int y=ty*16-oy;
   for(int yy=0;yy<16;yy++){int sy=y+yy;if(sy<0||sy>=currentScreen->size.y)continue;for(int xx=0;xx<16;xx++){int sx=x+xx;if(sx<0||sx>=bossArenaRepeatR||sx>=currentScreen->size.x)continue;int px=tile&1024?15-xx:xx,py=tile&2048?15-yy:yy;uint8 c=b.pixels[(tile&1023)*256+py*16+px];if(c)currentScreen->frameBuffer[sy*currentScreen->pitch+sx]=b.palette[c];}}
   bounds[0]=std::min(bounds[0],x);bounds[1]=std::min(bounds[1],y);bounds[2]=std::max(bounds[2],std::min(x+16,bossArenaRepeatR));bounds[3]=std::max(bounds[3],y+16);
  }return;
 }
 for(auto&l:bossArenaLayers)if(l.name=="Lift Background"){
  int scroll=((bossArenaLiftScroll%(l.h*16))+l.h*16)%(l.h*16);
  for(int y=bossArenaDY+bossArenaTop-(scroll&15);y<bossArenaDY+bossArenaBottom;y+=16)for(int x=bossArenaDX-bossArenaHalf;x<bossArenaDX+bossArenaHalf;x+=16){int tx=((x-bossArenaDX)/16+l.w/2+l.w*4)%l.w,ty=((y-bossArenaDY-bossArenaTop+scroll)/16+l.h*4)%l.h;bossArenaTile(*bossArenaBank,sourceTile(&l,tx,ty),x,y);}
  bounds[0]=std::min(bounds[0],bossArenaDX-bossArenaHalf);bounds[1]=std::min(bounds[1],bossArenaDY+bossArenaTop);bounds[2]=std::max(bounds[2],bossArenaDX+bossArenaHalf);bounds[3]=std::max(bounds[3],bossArenaDY+bossArenaBottom);
 }
 for(auto&l:bossArenaLayers){if(l.name=="Lift Background"||!strstr(l.name.c_str(),"FG"))continue;int sourceY=bossArenaSY+(l.name=="FG Low"?bossArenaLowOffset:0),layerOY=sourceY-bossArenaDY;for(int ty=(sourceY+bossArenaTop)>>4;ty<(sourceY+bossArenaBottom+15)>>4;ty++)for(int tx=(bossArenaSX-bossArenaHalf)>>4;tx<(bossArenaSX+bossArenaHalf+15)>>4;tx++){
  int x=tx*16-ox,y=ty*16-layerOY;uint16 tile=sourceTile(&l,tx,ty);if(tile==65535)continue;
  bossArenaTile(*bossArenaBank,tile,x,y);bounds[0]=std::min(bounds[0],x);bounds[1]=std::min(bounds[1],y);bounds[2]=std::max(bounds[2],x+16);bounds[3]=std::max(bounds[3],y+16);
 }}
 for(auto&p:bossArenaPatches)for(int y=0;y<p.h;y++)for(int x=0;x<p.w;x++){int dx=p.x+x*16,dy=p.y+y*16;bossArenaTile(*bossArenaBank,p.tiles[y*p.w+x],dx,dy);bounds[0]=std::min(bounds[0],dx);bounds[1]=std::min(bounds[1],dy);bounds[2]=std::max(bounds[2],dx+16);bounds[3]=std::max(bounds[3],dy+16);}
 int oldBottom=bossArenaBottom;if(!bossArenaFrame)bossArenaBottom=currentScreen->size.y-bossArenaDY+32;
 for(auto&d:bossArenaDebris)if(d.delay<=0){int x=d.x-ox,y=(d.y>>16)-oy;bossArenaTile(*bossArenaBank,d.tile,x,y);bounds[0]=std::min(bounds[0],x);bounds[1]=std::min(bounds[1],y);bounds[2]=std::max(bounds[2],x+16);bounds[3]=std::max(bounds[3],y+16);}
 bossArenaBottom=oldBottom;
}
extern "C" __declspec(dllexport) void Desktop_BossArenaComposite(int*bounds,uint32*rgba,uint16*packed,int alpha){
 if(bossArenaFrame&&bossArenaBank){int l=std::max(0,bossArenaDX-bossArenaHalf-4),r=std::min(currentScreen->size.x,bossArenaDX+bossArenaHalf+4),t=std::max(0,bossArenaDY+bossArenaTop-4),b=std::min(currentScreen->size.y,bossArenaDY+bossArenaBottom+4),w=r-l;static std::vector<uint16>before;before.resize(w*(b-t));for(int y=t;y<b;y++)memcpy(before.data()+(y-t)*w,currentScreen->frameBuffer+y*currentScreen->pitch+l,w*2);Desktop_BossArenaRender(bounds);
 for(int y=t;y<b;y++)for(int x=l;x<r;x++){int index=y*currentScreen->pitch+x;uint16 bg=before[(y-t)*w+x-l],src=currentScreen->frameBuffer[index];if(src==0xF81F)continue;uint32 dst=bg==0xF81F?0:rgba[index]&&packed[index]==bg?rgba[index]:0xFF000000|(((bg>>11)&31)*255/31<<16)|(((bg>>5)&63)*255/63<<8)|(bg&31)*255/31;int red=((src>>11)&31)*alpha/31+((dst>>16)&255)*(255-alpha)/255,green=((src>>5)&63)*alpha/63+((dst>>8)&255)*(255-alpha)/255,blue=(src&31)*alpha/31+(dst&255)*(255-alpha)/255;uint16 rgb=((red>>3)<<11)|((green>>2)<<5)|(blue>>3);rgba[index]=((uint32)(alpha+(dst>>24)*(255-alpha)/255)<<24)|(red<<16)|(green<<8)|blue;packed[index]=rgb;currentScreen->frameBuffer[index]=rgb;}return;}
 bossArenaRGBA=rgba;bossArena565=packed;bossArenaAlpha=alpha;Desktop_BossArenaRender(bounds);bossArenaAlpha=255;bossArenaRGBA=nullptr;bossArena565=nullptr;
}
// Oil Ocean's fixed foreground pipework, independent of its scrolling backdrop.
static std::vector<SourceLayer> meterSceneryLayers;
static std::shared_ptr<EditorBank> meterSceneryBank;
static int meterSceneryL,meterSceneryR,meterSceneryFloor,meterSceneryCount;
static uint32*meterSceneryRGBA;static uint16*meterScenery565;static int meterSceneryAlpha;
extern "C" __declspec(dllexport) int Desktop_MeterScenery(int action,int*data){
 if(!action){meterSceneryLayers.clear();meterSceneryBank.reset();return 1;}
 if(action==1){meterSceneryBank=loadBank(acts[19]);if(!meterSceneryBank)return 0;meterSceneryLayers=readScene(acts[19]);meterSceneryL=data[0];meterSceneryR=data[1];meterSceneryFloor=data[2];meterSceneryCount=data[3];}
 if(action==22&&data)bossArenaFloorMinY=data[0];
 if(action==2&&data){meterSceneryL+=data[0];meterSceneryR+=data[0];meterSceneryFloor+=data[1];}
 return meterSceneryBank!=nullptr;
}
static void meterSceneryTile(uint16 tile,int x,int y,int*bounds){
 if(tile==65535)return;auto&b=*meterSceneryBank;
 for(int yy=0;yy<16;yy++){int sy=y+yy;if(sy<0||sy>=currentScreen->size.y||sy>=meterSceneryFloor)continue;
  for(int xx=0;xx<16;xx++){int sx=x+xx;if(sx<meterSceneryL||sx>=meterSceneryR||sx<0||sx>=currentScreen->size.x)continue;
   int px=tile&1024?15-xx:xx,py=tile&2048?15-yy:yy;uint8 c=b.pixels[(tile&1023)*256+py*16+px];if(c){int index=sy*currentScreen->pitch+sx;uint16 packed=b.palette[c];if(meterSceneryAlpha<255&&meterSceneryRGBA&&meterScenery565){int r=((packed>>11)&31)*255/31*meterSceneryAlpha/255,g=((packed>>5)&63)*255/63*meterSceneryAlpha/255,blue=(packed&31)*255/31*meterSceneryAlpha/255;packed=((r>>3)<<11)|((g>>2)<<5)|(blue>>3);meterSceneryRGBA[index]=((uint32)meterSceneryAlpha<<24)|(r<<16)|(g<<8)|blue;meterScenery565[index]=packed;}currentScreen->frameBuffer[index]=packed;}
  }
 }
 bounds[0]=std::min(bounds[0],std::max(x,meterSceneryL));bounds[1]=std::min(bounds[1],y);bounds[2]=std::max(bounds[2],std::min(x+16,meterSceneryR));bounds[3]=std::max(bounds[3],std::min(y+16,meterSceneryFloor));
}
static void meterSceneryRect(int sl,int st,int sr,int sb,int dx,int dy,int*bounds){
 for(auto&l:meterSceneryLayers)for(int ty=st/16;ty<(sb+15)/16;ty++)for(int tx=sl/16;tx<(sr+15)/16;tx++)meterSceneryTile(sourceTile(&l,tx,ty),tx*16+dx,ty*16+dy,bounds);
}
extern "C" __declspec(dllexport) void Desktop_MeterSceneryRender(int*bounds,uint32*rgba,uint16*packed,int alpha){
 bounds[0]=bounds[1]=100000;bounds[2]=bounds[3]=0;if(!meterSceneryBank||alpha<=0)return;
 meterSceneryRGBA=rgba;meterScenery565=packed;meterSceneryAlpha=alpha;
 int dy=meterSceneryFloor-4-1552;
 // Keep complete pipe assemblies at both sides; their native valve sockets
 // align with the two relocated valves. No scrolling/background layers load.
 meterSceneryRect(15936,1312,16192,1552,meterSceneryL+8-15936,dy,bounds);
 meterSceneryRect(15936,1312,16192,1552,meterSceneryR-280-15936,dy,bounds);
 for(int n=0;n<meterSceneryCount;n++){
  int x=meterSceneryL+24+n*(meterSceneryR-meterSceneryL-48)/(meterSceneryCount-1);
  meterSceneryRect(15872,1536,15936,1568,x-15904,dy,bounds);
 }
}

extern "C" __declspec(dllexport) void Desktop_GetClipBounds(int*out){out[0]=currentScreen->clipBound_X1;out[1]=currentScreen->clipBound_Y1;out[2]=currentScreen->clipBound_X2;out[3]=currentScreen->clipBound_Y2;}

// Native collision solver against the copied arena, with every host mask/layer restored.
// Run even through empty cells: Mania updates airborne groundVel and floor/wall
// transitions here, and encounter attacks rely on those updates between landings.
extern "C" __declspec(dllexport) int Desktop_BossArenaMove(void*entity,void*outer,void*inner){
 auto*e=(Entity*)entity;auto*box=(Hitbox*)outer;if(!bossArenaBank||!bossArenaEnabled||!e||!box||!inner)return 0;
 int ox=bossArenaSX-bossArenaDX,oy=bossArenaSY-bossArenaDY,x=e->position.x>>16,y=e->position.y>>16,originX=(((x+ox)>>4)-7)*16-ox,originY=(((y+oy)>>4)-7)*16-oy;
 struct Saved{CollisionMask masks[2];TileInfo info[2];};static Saved saved[512];static uint16 layouts[2][1024];memset(layouts,255,sizeof(layouts));int count=0,layer=0;bool nearTerrain=false;
 for(auto&l:bossArenaLayers){if(!strstr(l.name.c_str(),"FG"))continue;if(layer>=2)break;for(int cy=0;cy<15;cy++)for(int cx=0;cx<15;cx++){int px=originX+cx*16,py=originY+cy*16;if(!bossArenaPocket&&(px<bossArenaDX-bossArenaHalf||px>=bossArenaDX+bossArenaHalf||py<bossArenaDY+bossArenaTop||py>=bossArenaDY+bossArenaBottom))continue;uint16 tile=sourceTile(&l,(px+ox)>>4,(py+oy)>>4);if(tile==65535||!(tile&0xF000)||count>=512)continue;
  for(int p=0;p<2;p++){saved[count].masks[p]=collisionMasks[p][count];saved[count].info[p]=tileInfo[p][count];collisionMasks[p][count]=bossArenaBank->masks[p][tile&4095];tileInfo[p][count]=bossArenaBank->info[p][tile&4095];}layouts[layer][cx+cy*32]=(tile&0xF000)|count++;
  if(abs(px-x)<=64+abs(e->velocity.x>>16)&&py>=y+box->top-48&&py<=y+box->bottom+48+abs(e->velocity.y>>16))nearTerrain=true;
 }layer++;}
 {auto old0=tileLayers[0],old1=tileLayers[1];int oldLayers=e->collisionLayers;for(int n=0;n<2;n++){tileLayers[n].layout=layouts[n];tileLayers[n].xsize=tileLayers[n].ysize=32;tileLayers[n].widthShift=5;tileLayers[n].position={originX,originY};}e->collisionLayers=3;ProcessObjectMovement(e,box,(Hitbox*)inner);e->collisionLayers=oldLayers;tileLayers[0]=old0;tileLayers[1]=old1;}
 for(int n=0;n<count;n++)for(int p=0;p<2;p++){collisionMasks[p][n]=saved[n].masks[p];tileInfo[p][n]=saved[n].info[p];}return 1;
}
extern "C" __declspec(dllexport) int Desktop_BossArenaProbe(int x,int y,int mode,int plane,int*out){
 if(!bossArenaBank||!bossArenaEnabled||(!bossArenaPocket&&(x<bossArenaDX-bossArenaHalf||x>=bossArenaDX+bossArenaHalf)))return 0;int ox=bossArenaSX-bossArenaDX,oy=bossArenaSY-bossArenaDY,sx=x+ox,sy=y+oy;plane&=1;
 for(auto&l:bossArenaLayers){if(!strstr(l.name.c_str(),"FG"))continue;uint16 tile=sourceTile(&l,sx>>4,sy>>4);int flags=(tile>>(12+plane*2))&3;if(tile==65535||!(flags&(mode==0?1:2)))continue;auto&m=bossArenaBank->masks[plane][tile&4095];int a=sx&15,b=sy&15,f=m.floorMasks[a],r=m.roofMasks[a];if(f==255||r==255||b<f||b>r)continue;
 if(out)*out=mode==0?(sy&~15)+f-oy:mode==CMODE_ROOF?(sy&~15)+r+1-oy:mode==1?(sx&~15)+m.lWallMasks[b]-ox:(sx&~15)+m.rWallMasks[b]+1-ox;return 1;
 }return 0;
}

extern "C" __declspec(dllexport) void Desktop_SetClipBounds(int l,int t,int r,int b){currentScreen->clipBound_X1=l;currentScreen->clipBound_Y1=t;currentScreen->clipBound_X2=r;currentScreen->clipBound_Y2=b;}

extern "C" __declspec(dllexport) void Desktop_BossArenaSpriteColours(){if(bossArenaBank)for(int bank=0;bank<PALETTE_BANK_COUNT;bank++)memcpy(fullPalette[bank],bossArenaBank->palette,128*sizeof(uint16));}
extern "C" __declspec(dllexport) void Desktop_KingFloor(int width,int floor,int*bounds,uint32*rgba,uint16*packed,int alpha){bounds[0]=bounds[1]=100000;bounds[2]=bounds[3]=0;if(!bossArenaBank||!bossArenaEnabled||alpha<=0)return;int half=bossArenaHalf;bossArenaHalf=width*2;bossArenaRGBA=rgba;bossArena565=packed;bossArenaAlpha=alpha;for(auto&layer:bossArenaLayers){if(!strstr(layer.name.c_str(),"FG"))continue;int start=(bossArenaDX-bossArenaSX)%16;if(start>0)start-=16;for(int x=start;x<width;x+=16){if(x>=bossArenaDX-half&&x+16<=bossArenaDX+half)continue;uint16 tile=sourceTile(&layer,2880/16,2240/16);bossArenaTile(*bossArenaBank,tile,x,floor);}}bossArenaHalf=half;bossArenaRGBA=nullptr;bossArena565=nullptr;bossArenaAlpha=255;bounds[0]=0;bounds[1]=floor;bounds[2]=width;bounds[3]=floor+16;}
