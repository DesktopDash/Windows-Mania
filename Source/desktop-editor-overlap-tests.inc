static int editorOverlapCheckFlags;static uint32 editorOverlapCheckPixels;static uint32 editorOverlapScreen;
extern "C" __declspec(dllexport) uint32 Desktop_EditorOverlapScreen(){return editorOverlapScreen;}
extern "C" __declspec(dllexport) uint32 Desktop_EditorOverlapCheckPixels(){return editorOverlapCheckPixels;}
extern "C" __declspec(dllexport) int Desktop_EditorOverlapCheckFlags(){return editorOverlapCheckFlags;}
extern "C" __declspec(dllexport) int Desktop_EditorOverlapChecks(){
 auto*savedScreen=currentScreen;currentScreen=&screens[0];auto saved=std::make_unique<EditorWorld>(world);int act=currentAct;auto savedClean=cleanBank;bool ok=loadAct(0);if(!ok){currentScreen=savedScreen;return 0;}currentAct=0;
 cleanBank=std::make_shared<EditorBank>(*acts[0].bank);auto&b=*cleanBank;
 for(int y=0;y<16;y++)for(int x=0;x<16;x++){b.pixels[900*256+y*16+x]=2;b.pixels[901*256+y*16+x]=x>=8?3:0;}
 b.palette[2]=0xF800;b.palette[3]=0x001F;
 for(int p=0;p<2;p++)for(int flip=0;flip<4;flip++)for(int t=900;t<=901;t++){auto&m=b.masks[p][t+flip*1024];for(int x=0;x<16;x++){m.floorMasks[x]=t==900?0:8;m.roofMasks[x]=15;m.lWallMasks[x]=0;m.rWallMasks[x]=15;}b.info[p][t+flip*1024]={0,192,64,128,0};}
 EditorStamp lower;lower.w=lower.h=2;lower.bankCode=128;lower.name="Overlap test lower";lower.tiles[0].assign(4,0xF000|900);lower.tiles[1].assign(4,65535);
 EditorStamp upper=lower;upper.name="Overlap test upper";upper.tiles[0].assign(4,65535);upper.tiles[0][0]=0xF000|901;
 int n=acts[0].stamps.size();acts[0].stamps.push_back(lower);acts[0].stamps.push_back(upper);
 auto countOwner=[&](int owner){int count=0;for(int l=0;l<2;l++)for(int c=0;c<16384;c++)eachCellTile(l,c,[&](uint16 t,uint8 a,uint16 o,uint8 h){count+=o==owner;return true;});return count;};
 auto occupied=[&](){int count=0;for(auto&x:world.overlaps)count+=x.owner!=0;return count;};
 Desktop_EditorClear();Desktop_EditorPaint(n,10,10);int first=world.nextOwner;Desktop_EditorPaint(n+1,10,10);int second=world.nextOwner;
 bool retained=countOwner(first)==4&&countOwner(second)==1&&occupied()==1&&Desktop_EditorOwnerAt(169,161)==second&&Desktop_EditorOwnerAt(161,161)==first;
 int bounds[4];Desktop_EditorRender(bounds);editorOverlapScreen=(currentScreen->size.x<<16)|currentScreen->size.y;editorOverlapCheckPixels=((uint32)currentScreen->frameBuffer[161*currentScreen->pitch+161]<<16)|currentScreen->frameBuffer[161*currentScreen->pitch+169];bool render=currentScreen->frameBuffer[161*currentScreen->pitch+161]==0xF800&&currentScreen->frameBuffer[161*currentScreen->pitch+169]==0x001F;
 int floor=0,angle=0,flags=0;TileInfo info;bool collision=Desktop_EditorFloor(169,159,175,0,&floor,&angle)&&floor==160&&classicPixel(0,169,161,0,&info,&flags);
 auto snapshot=std::make_unique<EditorWorld>(world);Desktop_EditorClear();world=*snapshot;Desktop_EditorRefresh();bool reload=countOwner(first)==4&&countOwner(second)==1&&occupied()==1;
 bool drag=Desktop_EditorDragBegin(169,161)==second;Desktop_EditorDragMove(185,161);Desktop_EditorDragEnd();drag&=countOwner(first)==4&&countOwner(second)==1&&Desktop_EditorOwnerAt(185,161)==second&&occupied()==1;
 bool erase=Desktop_EditorEraseAt(185,161)&&countOwner(second)==0&&countOwner(first)==4&&occupied()==0&&Desktop_EditorOwnerAt(185,161)==first;
 world=*snapshot;editorRevision++;rigsDirty=true;overlapRevision=0;for(int i=0;i<50;i++){ok&=Desktop_EditorDragBegin(169,161)==second;Desktop_EditorDragMove(185,161);Desktop_EditorDragMove(169,161);Desktop_EditorDragEnd();}bool repeat=countOwner(first)==4&&countOwner(second)==1&&occupied()==1;
 // Undo uses the same raw snapshot as layout persistence.
 world=*snapshot;editorRevision++;rigsDirty=true;overlapRevision=0;bool undo=Desktop_EditorOwnerAt(169,161)==second&&countOwner(first)==4;
 world=*snapshot;editorRevision++;rigsDirty=true;overlapRevision=0;
 bool touched=Desktop_EditorDragBegin(161,161)==second;Desktop_EditorDragEnd();Desktop_EditorRender(bounds);
 touched&=countOwner(second)==4&&countOwner(first)==1&&world.nextOwner==second&&Desktop_EditorOwnerAt(169,161)==second&&currentScreen->frameBuffer[161*currentScreen->pitch+169]==0xF800;
 auto raised=std::make_unique<EditorWorld>(world);Desktop_EditorClear();world=*raised;Desktop_EditorRefresh();
 touched&=Desktop_EditorOwnerAt(169,161)==second&&Desktop_EditorEraseAt(169,161)&&Desktop_EditorOwnerAt(169,161)==first;
 ok&=touched;
 acts[0].stamps.resize(n);cleanBank=savedClean;world=*saved;currentAct=act;editorRevision++;rigsDirty=true;overlapRevision=0;rampRigs.clear();
 currentScreen=savedScreen;editorOverlapCheckFlags=ok|(retained<<1)|(render<<2)|(collision<<3)|(reload<<4)|(drag<<5)|(erase<<6)|(repeat<<7)|(undo<<8);return editorOverlapCheckFlags==511;
}

static int editorAllActChecks,editorAllSectionChecks,editorAllRepeatChecks;
extern "C" __declspec(dllexport) int Desktop_EditorSpecialChecks(){
 auto saved=std::make_unique<EditorWorld>(world);int oldAct=currentAct;bool ok=loadAct(0);currentAct=0;int id=-1;
 for(int stamp:acts[0].categories[4])if(acts[0].stamps[stamp].sourceX==568&&acts[0].stamps[stamp].sourceY==16){id=stamp;break;}
 if(id<0)return 0;Desktop_EditorClear();Desktop_EditorPaint(id,20,20);int owner=world.nextOwner,features=0,x=0,y=0;
 for(auto&f:world.features)if(f.owner==owner&&f.type==1){features++;x=f.x;y=f.y;}ok&=features>0;
 memset(world.features,0,sizeof(world.features));Desktop_EditorRefresh();int recovered=0;for(auto&f:world.features)recovered+=f.owner==owner&&f.type==1;ok&=recovered==features;
 int grabX=-1,grabY=-1;for(int py=320;py<448&&grabX<0;py++)for(int px=320;px<448;px++)if(Desktop_EditorOwnerAt(px,py)==owner){grabX=px;grabY=py;break;}
 ok&=grabX>=0&&Desktop_EditorDragBegin(grabX,grabY)==owner;Desktop_EditorDragMove(grabX+16,grabY+16);Desktop_EditorDragEnd();
 for(auto&f:world.features)if(f.owner==owner&&f.type==1)ok&=f.x==x+16&&f.y==y+16;
 ok&=Desktop_EditorEraseAt(grabX+16,grabY+16)!=0;for(auto&f:world.features)ok&=f.owner!=owner;
 world=*saved;currentAct=oldAct;editorRevision++;rigsDirty=true;overlapRevision=0;return ok;
}
extern "C" __declspec(dllexport) int Desktop_EditorAllActChecks(){return editorAllActChecks;}
extern "C" __declspec(dllexport) int Desktop_EditorAllSectionChecks(){return editorAllSectionChecks;}
extern "C" __declspec(dllexport) int Desktop_EditorAllRepeatChecks(){return editorAllRepeatChecks;}
extern "C" __declspec(dllexport) int Desktop_EditorAllChecks(){
 auto saved=std::make_unique<EditorWorld>(world);int oldAct=currentAct;bool ok=true;editorAllActChecks=editorAllSectionChecks=editorAllRepeatChecks=0;
 for(int act=0;act<ACTS;act++){
  if(!loadAct(act))continue;currentAct=act;auto&a=acts[act];auto layers=readScene(a);SourceLayer*low=nullptr,*high=nullptr;
  for(auto&l:layers){if(!low)low=&l;else if(!high)high=&l;if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}if(!low){ok=false;continue;}
  int width=std::max(low->w,high?high->w:0),height=std::max(low->h,high?high->h:0),entry=0;
  for(int x=0;x<width;x+=8)for(int y=0;y<height;y+=8){auto expected=extract(low,high,x,y,8,8);bool any=false;for(int l=0;l<2;l++)for(auto t:expected.tiles[l])any|=t!=65535;if(!any)continue;
   if(entry>=(int)a.categories[4].size()){ok=false;continue;}int id=Desktop_EditorStamp(4,entry++);auto&s=a.stamps[id];
   ok&=s.w==8&&s.h==8&&s.sourceX==x&&s.sourceY==y&&s.tiles[0]==expected.tiles[0]&&s.tiles[1]==expected.tiles[1];
  }
  ok&=entry==Desktop_EditorCount(4)&&entry>0;editorAllActChecks++;editorAllSectionChecks+=entry;
  int unique=a.categories[0].size()+a.categories[1].size()+a.categories[2].size();editorAllRepeatChecks+=entry-unique;
  if(act==0&&entry>=2){
   Desktop_EditorClear();int ids[]={Desktop_EditorStamp(4,0),Desktop_EditorStamp(4,1)};
   for(int n=0;n<2;n++){Desktop_EditorPaint(ids[n],10+n*8,10);auto&s=a.stamps[ids[n]];for(int l=0;l<2;l++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)ok&=world.tiles[l][10+n*8+x+(10+y)*256]==s.tiles[l][x+y*8];}
  }
 }
 world=*saved;currentAct=oldAct;editorRevision++;rigsDirty=true;overlapRevision=0;
 return ok&&editorAllActChecks>0&&editorAllRepeatChecks>0;
}
extern "C" __declspec(dllexport) int Desktop_EditorAnimationChecks(){
 auto saved=std::make_unique<EditorWorld>(world);int act=currentAct;bool ok=loadAct(0);currentAct=0;auto bank=std::make_shared<EditorBank>(*acts[0].bank);Desktop_EditorClear();world.tiles[0][10+10*256]=427;world.act[0][10+10*256]=0;world.owner[0][10+10*256]=1;world.nextOwner=1;editorRevision++;
 auto geometry=std::make_unique<EditorWorld>(world);Desktop_EditorAnimate(0,-1);uint8 before[1024];memcpy(before,&acts[0].bank->pixels[427*256],1024);Desktop_EditorAnimate(31,-1);ok&=memcmp(before,&acts[0].bank->pixels[427*256],1024)!=0;ok&=!memcmp(geometry.get(),&world,sizeof(world));
 *acts[0].bank=*bank;world=*saved;currentAct=act;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}

extern "C" __declspec(dllexport) int Desktop_EditorTileAnimationChecks(){
 auto saved=std::make_unique<EditorWorld>(world);int previous=currentAct;bool ok=true;const int actIDs[]={0,2,4,8,9,13,15,24},tiles[]={427,762,613,985,260,820,74,330};
 for(int n=0;n<8;n++){int act=actIDs[n],tile=tiles[n];if(!loadAct(act)){ok=false;continue;}auto bank=std::make_shared<EditorBank>(*acts[act].bank);Desktop_EditorClear();world.tiles[0][10+10*256]=tile;world.act[0][10+10*256]=act;world.owner[0][10+10*256]=1;world.nextOwner=1;editorRevision++;auto geometry=std::make_unique<EditorWorld>(world);Desktop_EditorAnimate(0,-1);uint8 first[256],stationary[256];memcpy(first,&acts[act].bank->pixels[tile*256],256);memcpy(stationary,acts[act].bank->pixels,256);bool moved=false;
  for(int tick=1;tick<90;tick++){Desktop_EditorAnimate(tick,-1);moved|=memcmp(first,&acts[act].bank->pixels[tile*256],256)!=0;}
  ok&=moved&&!memcmp(stationary,acts[act].bank->pixels,256)&&!memcmp(geometry.get(),&world,sizeof(world));*acts[act].bank=*bank;
 }
 world=*saved;currentAct=previous;editorRevision++;overlapRevision=0;rigsDirty=true;return ok;
}

extern "C" __declspec(dllexport) int Desktop_EditorNativeAnimationChecks(){
 std::vector<uint8>saved(tilesetPixels,tilesetPixels+TILESET_SIZE*4);auto temporary=std::make_unique<EditorBank>();bool used[1024];std::fill(used,used+1024,true);int slot=SURFACE_COUNT-1;auto original=gfxSurface[slot];bool ok=true;int plans[][7]={{0,427,0,96,32,32,0},{0,431,0,736,32,48,0},{1,762,109,53,16,16,0},{2,386,0,32,64,16,0},{3,820,192,0,32,96,0},{3,857,192,96,32,128,0},{4,874,0,96,32,16,0},{5,613,144,192,112,16,0},{6,260,0,96,64,32,0},{7,159,0,96,16,32,0},{8,336,96,96,16,32,0},{9,720,128,32,64,32,0},{10,552,48,0,16,128,0},{11,985,0,24,48,80,0},{12,716,32,0,64,48,0}};
 for(auto&plan:plans){int sheet=plan[0],tile=plan[1],x=plan[2],y=plan[3],w=plan[4],h=plan[5];if(!editorAniLoad(sheet)){ok=false;continue;}auto&a=editorAniSheets[sheet];gfxSurface[slot].pixels=a.pixels.data();gfxSurface[slot].width=a.w;gfxSurface[slot].height=a.h;gfxSurface[slot].lineSize=0;while((1<<gfxSurface[slot].lineSize)<a.w)gfxSurface[slot].lineSize++;DrawAniTile(slot,tile,x,y,w,h);editorAniCopy(*temporary,used,sheet,tile,x,y,w,h);ok&=!memcmp(tilesetPixels+tile*256,temporary->pixels+tile*256,w*h);}
 gfxSurface[slot]=original;memcpy(tilesetPixels,saved.data(),saved.size());return ok;
}

extern "C" __declspec(dllexport) int Desktop_EditorWaterPaletteChecks(){if(!loadAct(0))return 0;auto&b=*acts[0].bank;auto saved=std::make_unique<EditorBank>(b);uint16 savedPalettes[8][256];memcpy(savedPalettes,fullPalette,sizeof(savedPalettes));bool used[1024]={};editorAniPalette(b,used,0,0);auto&p=editorAniPalettes[0];memcpy(fullPalette,p.colors,sizeof(fullPalette));int timer=0;bool ok=true;for(int tick=1;tick<=600;tick++){timer+=42;if(timer>=256){timer-=256;for(int start:{181,197}){RotatePalette(1,start,start+3,true);RotatePalette(2,start,start+3,true);}}SetPaletteFade(0,1,2,timer,181,184);SetPaletteFade(0,1,2,timer,197,200);editorAniPalette(b,used,0,tick);for(int start:{181,197})for(int c=0;c<4;c++)ok&=b.palette[start+c]==fullPalette[0][start+c];}b=*saved;memcpy(fullPalette,savedPalettes,sizeof(fullPalette));return ok;}
extern "C" __declspec(dllexport) int Desktop_EditorWaterArtworkAudit(){struct Sample{int act,x,y;};std::vector<Sample>samples;for(int act=0;act<2;act++){if(!loadAct(act))continue;for(auto&f:acts[act].water)if(f.type==3&&(f.d&0x1000000))samples.push_back({act,((f.x+f.a/2)/128)*128,(f.y/128)*128});}int width=6*128,height=((samples.size()+5)/6)*256;std::vector<uint8>image(width*height*3,40);FILE*labels=fopen("native-water-artwork.txt","w");for(int n=0;n<(int)samples.size();n++){auto sample=samples[n];auto&a=acts[sample.act];auto layers=readScene(a);bool used[1024]={};editorAniPalette(*a.bank,used,sample.act,0);auto&palette=editorAniPalettes[sample.act];if(labels)fprintf(labels,"sample=%d act=%d source=%d,%d\n",n,sample.act,sample.x,sample.y);for(int y=0;y<256;y++)for(int x=0;x<128;x++){int index=0,sx=x+sample.x,sy=y+sample.y;for(auto&layer:layers){if(layer.name!="FG Low"&&layer.name!="FG High")continue;uint16 tile=sourceTile(&layer,sx/16,sy/16);if(tile==65535)continue;int px=tile&1024?15-(sx&15):sx&15,py=tile&2048?15-(sy&15):sy&15;int value=a.bank->pixels[(tile&1023)*256+py*16+px];if(value)index=value;}if(index){uint16 c=palette.colors[0][index];int target=(((n/6)*256+y)*width+(n%6)*128+x)*3;image[target]=(c>>11)<<3;image[target+1]=((c>>5)&63)<<2;image[target+2]=(c&31)<<3;}}}if(labels)fclose(labels);FILE*f=fopen("native-water-artwork.ppm","wb");if(f){fprintf(f,"P6\n%d %d\n255\n",width,height);fwrite(image.data(),1,image.size(),f);fclose(f);}return samples.size();}
