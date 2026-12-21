// A continuous virtual strip preserves visible columns across native loop resets.
// Render, floor queries and the native collision solver use the same strip.
static std::vector<SourceLayer> gunnerLayers;
static std::shared_ptr<EditorBank> gunnerBank;
struct GunnerSpan {int64 begin,end;int source;bool reentry;};
static std::vector<GunnerSpan> gunnerSpans;
static bool gunnerTerrain,gunnerRunning,gunnerBranchPlanned,gunnerSawLoop;
static int64 gunnerDistance;
static int gunnerSourceFloor,gunnerCenter,gunnerDisplayFloor,gunnerPlane,gunnerReentries;
static int gunnerStartL,gunnerStartR,gunnerFade;
static void gunnerEnsure(int64 until,bool loop){
 while(gunnerSpans.empty()||gunnerSpans.back().end<=until){
  if(gunnerSpans.empty()){gunnerSpans.push_back({0,18816,0,false});continue;}
  auto last=gunnerSpans.back();
  if(!loop&&!gunnerBranchPlanned){gunnerSpans.push_back({last.end,last.end+2048,18816,false});gunnerBranchPlanned=true;}
  else gunnerSpans.push_back({last.end,last.end+2048,16768,last.source==18816});
 }
}
static int gunnerMap(int64 x){
 for(auto&s:gunnerSpans)if(x>=s.begin&&x<s.end)return s.source+(int)(x-s.begin);
 return (int)x;
}
static bool gunnerSolid(int x,int y,int plane){for(auto&l:gunnerLayers){uint16 t=sourceTile(&l,x>>4,y>>4);if(t==65535||!(t&(plane?0xC000:0x3000)))continue;auto&m=gunnerBank->masks[plane&1][t&4095];int f=m.floorMasks[x&15],r=m.roofMasks[x&15];if(f!=255&&r!=255&&(y&15)>=f&&(y&15)<=r)return true;}return false;}
static int gunnerNativeFloor(int x,int nearY,int plane,int*angle){
 int best=0x7FFFFFFF,height=-1;
 for(auto&l:gunnerLayers)for(int ty=std::max(0,nearY/16-24);ty<std::min(l.h,nearY/16+25);ty++){
  uint16 t=sourceTile(&l,x>>4,ty);if(t==65535||!(t&(plane?0x4000:0x1000)))continue;
  int m=gunnerBank->masks[plane&1][t&4095].floorMasks[x&15],a=gunnerBank->info[plane&1][t&4095].floorAngle;
  if(m==255||(a>=64&&a<=192))continue;int y=ty*16+m,d=abs(y-nearY);if(gunnerSolid(x,y-1,plane))continue;
  if(d<best){best=d;height=y;if(angle)*angle=a;}
 }return height;
}
extern "C" __declspec(dllexport) int Desktop_GunnerTerrain(int action,int*data){
 if(!action){gunnerTerrain=false;gunnerLayers.clear();gunnerSpans.clear();gunnerBank.reset();return 1;}
 if(action==1){auto&a=acts[4];gunnerBank=loadBank(a);if(!gunnerBank)return 0;gunnerLayers=readScene(a);if(gunnerLayers.empty())return 0;
  gunnerCenter=data[2];gunnerDistance=data[0]+gunnerCenter-data[8];gunnerDisplayFloor=data[3];gunnerPlane=0;
  gunnerSourceFloor=gunnerNativeFloor(data[0],data[1]+128,0,nullptr);if(gunnerSourceFloor<0)return 0;
  gunnerTerrain=true;gunnerRunning=false;gunnerBranchPlanned=false;gunnerSawLoop=true;gunnerReentries=0;gunnerFade=0;
  gunnerStartL=data[8]-data[9];gunnerStartR=data[8]+data[9];gunnerSpans.clear();gunnerEnsure(gunnerDistance+4096+512,true);
 }
 if(!gunnerTerrain)return 0;
 if(action==2){
  bool loop=data[3]!=0;if(loop&&!gunnerSawLoop)gunnerBranchPlanned=false;gunnerSawLoop=loop;
  int64 before=gunnerDistance;gunnerDistance+=data[0];gunnerPlane=data[1]&1;
  gunnerEnsure(gunnerDistance+std::max(4096,currentScreen->size.x)+512,loop);
  for(auto&s:gunnerSpans)if(s.reentry&&before<s.begin&&gunnerDistance>=s.begin)gunnerReentries++;
  while(gunnerSpans.size()>2&&gunnerSpans.front().end<gunnerDistance-gunnerCenter-32)gunnerSpans.erase(gunnerSpans.begin());
  // Follow the character on the native slopes/loops, rather than selecting a
  // different overlapping floor elsewhere in the act.
  if(data[8])gunnerSourceFloor+=std::clamp(data[8]-gunnerDisplayFloor,-8,8);
 }
 if(action==8){ // Stress visible-column retention with the primary display offset beyond one viewport.
  auto saved=gunnerSpans;int64 distance=gunnerDistance;int center=gunnerCenter,floor=gunnerSourceFloor,reentries=gunnerReentries;bool branch=gunnerBranchPlanned,saw=gunnerSawLoop;int width=data[1],errors=0,missing=0,samples=0;gunnerCenter=data[0];
  for(int tick=0;tick<1800;tick++){std::vector<int> previous;for(int x=0;x<width;x+=16)previous.push_back(gunnerMap(gunnerDistance+x+7-gunnerCenter));int d[12]={7,0,0,(tick/300)%2};Desktop_GunnerTerrain(2,d);int n=0;for(int x=0;x<width;x+=16){int64 point=gunnerDistance+x-gunnerCenter;bool covered=false;for(auto&span:gunnerSpans)if(point>=span.begin&&point<span.end){covered=true;break;}missing+=!covered;errors+=previous[n++]!=gunnerMap(point);samples++;}}
  gunnerSpans=saved;gunnerDistance=distance;gunnerCenter=center;gunnerSourceFloor=floor;gunnerReentries=reentries;gunnerBranchPlanned=branch;gunnerSawLoop=saw;data[0]=errors;data[1]=missing;data[2]=samples;
 }
 if(action==3){gunnerCenter+=data[0];gunnerDisplayFloor+=data[1];gunnerStartL+=data[0];gunnerStartR+=data[0];}
 if(action==6){gunnerRunning=data[0]!=0;gunnerFade=std::clamp(data[1],0,255);}
 if(action==7){ // Samples for continuity tests use the actual streaming lookup.
  int64 x=gunnerDistance+data[0]-gunnerCenter;data[2]=gunnerMap(x);data[3]=(int)gunnerDistance;
 }
 if(data){data[4]=gunnerMap(gunnerDistance);data[5]=gunnerSourceFloor-gunnerDisplayFloor;data[6]=gunnerSourceFloor;data[7]=gunnerReentries;}
 return 1;
}
extern "C" __declspec(dllexport) int Desktop_GunnerFloor(int x,int nearY,int plane,int*height,int*angle){
 if(!gunnerTerrain||(!gunnerRunning&&(x<gunnerStartL||x>=gunnerStartR)))return 0;
 if(!gunnerRunning){*height=gunnerDisplayFloor;if(angle)*angle=0;return 1;}
 int offsetY=gunnerSourceFloor-gunnerDisplayFloor;
 int y=gunnerNativeFloor(gunnerMap(gunnerDistance+x-gunnerCenter),nearY+offsetY,plane,angle);
 if(y<0)return 0;*height=y-offsetY;return 1;
}
static void gunnerDrawTile(uint16 tile,int x,int y,uint32*rgba,int alpha){
 if(tile==65535||alpha<=0)return;auto&b=*gunnerBank;auto*source=&b.pixels[(tile&1023)*256];
 for(int yy=0;yy<16;yy++){int sy=y+yy;if(sy<0||sy>=currentScreen->size.y)continue;for(int xx=0;xx<16;xx++){
  int sx=x+xx;if(sx<0||sx>=currentScreen->size.x)continue;int px=tile&1024?15-xx:xx,py=tile&2048?15-yy:yy;uint8 color=source[py*16+px];if(!color)continue;
  int n=sy*currentScreen->pitch+sx;uint16 packed=b.palette[color];currentScreen->frameBuffer[n]=packed;
  if(rgba&&alpha<255){int r=((packed>>11)&31)*255/31*alpha/255,g=((packed>>5)&63)*255/63*alpha/255,bl=(packed&31)*255/31*alpha/255;rgba[n]=((uint32)alpha<<24)|(r<<16)|(g<<8)|bl;}
 }}
}
extern "C" __declspec(dllexport) void Desktop_GunnerRender(int*bounds,uint32*rgba){
 bounds[0]=bounds[1]=100000;bounds[2]=bounds[3]=0;if(!gunnerTerrain||!gunnerRunning)return;
 int64 ox=gunnerDistance-gunnerCenter;int oy=gunnerSourceFloor-gunnerDisplayFloor;
 int l=gunnerRunning?0:gunnerStartL,r=gunnerRunning?currentScreen->size.x:gunnerStartR;
 for(auto&layer:gunnerLayers)for(int ty=std::max(0,oy>>4);ty<std::min(layer.h,((oy+currentScreen->size.y)>>4)+1);ty++)for(int64 tx=(ox+l)>>4;tx<=((ox+r-1)>>4);tx++){
  int x=(int)(tx*16-ox),y=ty*16-oy,alpha=!gunnerRunning||x>=gunnerStartL&&x<gunnerStartR?255:gunnerFade;
  uint16 tile=sourceTile(&layer,gunnerMap(tx*16)>>4,ty);if(tile==65535||alpha<=0)continue;gunnerDrawTile(tile,x,y,rgba,alpha);
  bounds[0]=std::min(bounds[0],x);bounds[1]=std::min(bounds[1],y);bounds[2]=std::max(bounds[2],x+16);bounds[3]=std::max(bounds[3],y+16);
 }
}
extern "C" __declspec(dllexport) int Desktop_GunnerMove(void*player,void*outer,void*inner){
 if(!gunnerTerrain)return 0;auto*e=(Entity*)player;
 int64 ox=gunnerDistance-gunnerCenter;int oy=gunnerSourceFloor-gunnerDisplayFloor;
 int64 tx=((ox+(e->position.x>>16))>>4)-7;int ty=((oy+(e->position.y>>16))>>4)-7;
 static uint16 layout[2][32*32];memset(layout,255,sizeof(layout));
 for(int l=0;l<std::min(2,(int)gunnerLayers.size());l++)for(int yy=0;yy<15;yy++)for(int xx=0;xx<15;xx++){
  int x=(int)((tx+xx)*16-ox);if(!gunnerRunning&&(x+16<=gunnerStartL||x>=gunnerStartR))continue;
  layout[l][xx+yy*32]=sourceTile(&gunnerLayers[l],gunnerMap((tx+xx)*16)>>4,ty+yy);
 }
 static CollisionMask savedMasks[2][4096];static TileInfo savedInfo[2][4096];
 memcpy(savedMasks,collisionMasks,sizeof(savedMasks));memcpy(savedInfo,tileInfo,sizeof(savedInfo));
 memcpy(collisionMasks,gunnerBank->masks,sizeof(savedMasks));memcpy(tileInfo,gunnerBank->info,sizeof(savedInfo));
 auto old0=tileLayers[0],old1=tileLayers[1];int oldLayers=e->collisionLayers;
 for(int l=0;l<2;l++){tileLayers[l].layout=layout[l];tileLayers[l].xsize=tileLayers[l].ysize=32;tileLayers[l].widthShift=5;tileLayers[l].position={(int)(tx*16-ox),ty*16-oy};}
 e->collisionLayers=3;ProcessObjectMovement(e,(Hitbox*)outer,(Hitbox*)inner);e->collisionLayers=oldLayers;tileLayers[0]=old0;tileLayers[1]=old1;
 memcpy(collisionMasks,savedMasks,sizeof(savedMasks));memcpy(tileInfo,savedInfo,sizeof(savedInfo));return 1;
}
