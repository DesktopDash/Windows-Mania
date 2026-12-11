// Search only at respawn time. Cached final pixels include overlapping foreground art.
extern "C" __declspec(dllexport) int Desktop_EditorFindSpawn(int*x,int*y,int left,int top,int right,int bottom,int plane,const int*surfaces,int count,int force){
 auto*previous=currentScreen;currentScreen=&screens[0];int bounds[4];editorRenderCached(bounds,false);
 auto clear=[&](int cx,int cy){if(cx+left<0||cx+right>=editorRenderW||cy+top<0||cy+bottom>editorRenderH)return false;
  for(int n=0;n<count;n++){const int*r=surfaces+n*4;if(r[3]-r[1]>1&&cx+right>r[0]&&cx+left<r[2]&&cy+bottom>r[1]&&cy+top<r[3])return false;}
  for(int py=cy+top;py<cy+bottom;py++)for(int px=cx+left;px<=cx+right;px++)if(editorRenderPixels[py*editorRenderW+px]!=0xF81F)return false;return true;};
 if(!force&&clear(*x,*y)){currentScreen=previous;return 0;}
 int ox=*x,oy=*y,bestX=ox,bestY=oy;long long best=0x7fffffffffffffffLL;
 auto candidate=[&](int cx,int ground){int cy=ground-bottom;if(!clear(cx,cy))return;long long dx=cx-ox,dy=cy-oy,score=dx*dx+dy*dy;if(score<best){best=score;bestX=cx;bestY=cy;}};
 for(int distance=0;distance<editorRenderW;distance+=4){if((long long)distance*distance>best)break;for(int side=0;side<(distance?2:1);side++){int cx=ox+(side?-distance:distance);if(cx+left<0||cx+right>=editorRenderW)continue;
   for(int n=0;n<count;n++){const int*r=surfaces+n*4;if(cx+left>=r[0]&&cx+right<r[2])candidate(cx,r[1]);}
   int from=std::max(0,bottom-top),height,angle;
   while(from<=std::min(editorRenderH,1023)&&Desktop_EditorFloor(cx,from,std::min(editorRenderH,1023),plane,&height,&angle)){if(angle<48||angle>208)candidate(cx,height);from=height+1;}
  }}
 currentScreen=previous;if(best==0x7fffffffffffffffLL)return 0;*x=bestX;*y=bestY;return 1;
}
extern "C" __declspec(dllexport) int Desktop_EditorSafeSpawn(int*x,int*y,int left,int top,int right,int bottom,int floor,int plane){int surface[4]={0,floor,screens[0].size.x,floor+1};return Desktop_EditorFindSpawn(x,y,left,top,right,bottom,plane,surface,floor>=0?1:0,0);}
extern "C" __declspec(dllexport) int Desktop_EditorSafeSpawnChecks(){
 if(!getenv("DESKTOP_MANIA_TEST")||!loadAct(0))return 0;auto*previous=currentScreen;currentScreen=&screens[0];auto original=std::make_unique<EditorWorld>(world);auto*b=acts[0].bank.get();uint8 pixels[256];memcpy(pixels,b->pixels+1023*256,256);CollisionMask mask=b->masks[0][1023];TileInfo info=b->info[0][1023];uint16 color=b->palette[1];b->palette[1]=0x07E0;
 Desktop_EditorClear();memset(b->pixels+1023*256,1,256);memset(b->masks[0][1023].floorMasks,0,16);memset(b->masks[0][1023].roofMasks,15,16);b->info[0][1023].floorAngle=0;
 for(int y=10;y<15;y++)for(int x=2;x<7;x++)placeCellTile(1,x+y*256,1023|0x3000,0,1,0);editorRevision++;
 int x=64,y=220,moved=Desktop_EditorSafeSpawn(&x,&y,-8,-20,8,20,240,0),bounds[4];editorRenderCached(bounds,false);int clear=1;for(int py=y-20;py<y+20;py++)for(int px=x-8;px<=x+8;px++)clear&=editorRenderPixels[py*editorRenderW+px]==0xF81F;
 int h=0,a=0,supported=y+20==240||Desktop_EditorFloor(x,y+20,y+20,0,&h,&a);int ux=180,uy=220;int unchanged=!Desktop_EditorSafeSpawn(&ux,&uy,-8,-20,8,20,240,0)&&ux==180&&uy==220;
 FILE*report=fopen("respawn21-check.log","w");if(report){fprintf(report,"moved=%d clear=%d supported=%d unchanged=%d pos=%d,%d palette=%04x\n",moved,clear,supported,unchanged,x,y,b->palette[1]);fclose(report);}
 memcpy(b->pixels+1023*256,pixels,256);b->masks[0][1023]=mask;b->info[0][1023]=info;b->palette[1]=color;world=*original;editorRevision++;overlapRevision=0;rigsDirty=true;currentScreen=previous;return moved&&clear&&supported&&unchanged;
}
