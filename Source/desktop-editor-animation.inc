// Original stage setup tile strips, copied into each editor bank rather than
// the live stage tileset. Geometry, collision and boss stage globals are untouched.
struct EditorAniSheet{bool attempted=false;int w=0,h=0;std::vector<uint8>pixels;};
static EditorAniSheet editorAniSheets[15];
static const char*editorAniPaths[]={"GHZ/AniTiles.gif","CPZ/Objects.gif","HCZ/AniTiles.gif","HCZ/AniTiles2.gif","HCZ/AniTiles3.gif","SPZ1/AniTiles.gif","PSZ2/AniTiles.gif","PSZ2/AniTiles2.gif","MMZ/AniTiles.gif","MSZ/AniTiles.gif","PSZ1/AniTiles.gif","PSZ1/AniTiles2.gif","PSZ1/AniTiles3.gif","SPZ2/AniTiles1.gif","SPZ2/AniTiles2.gif"};
static bool editorAniLoad(int id){auto&s=editorAniSheets[id];if(s.attempted)return !s.pixels.empty();s.attempted=true;char path[128];snprintf(path,sizeof(path),"Data/Sprites/%s",editorAniPaths[id]);ImageGIF gif;if(!gif.Load(path,true))return false;s.w=gif.width;s.h=gif.height;if(s.w<16||s.h<16||s.w*s.h>4194304){gif.Close();return false;}s.pixels.resize(s.w*s.h);gif.pixels=s.pixels.data();bool ok=gif.Load(nullptr,false);gif.pixels=nullptr;return ok;}
static int editorAniFrame(int tick,const int*durations,int count){int total=0;for(int n=0;n<count;n++)total+=durations[n];tick%=total;for(int n=0;n<count;n++){if(tick<durations[n])return n;tick-=durations[n];}return 0;}
static bool editorAniCopy(EditorBank&bank,const bool*used,int sheet,int tile,int sx,int sy,int w,int h){
 bool any=false;for(int i=0;i<w*h/256;i++)any|=used[tile+i];if(!any||!editorAniLoad(sheet))return false;auto&s=editorAniSheets[sheet];if(sx<0||sy<0||sx+w>s.w||sy+h>s.h)return false;bool changed=false;int id=tile;
 for(int y=0;y<h;y+=16)for(int x=0;x<w;x+=16,id++){if(!used[id])continue;for(int yy=0;yy<16;yy++){auto*src=&s.pixels[(sy+y+yy)*s.w+sx+x];auto*dst=&bank.pixels[id*256+yy*16];if(memcmp(src,dst,16)){memcpy(dst,src,16);changed=true;}}}return changed;
}
// Original stage palette cycles stay local to editor terrain banks.
struct EditorAniPalette{bool loaded=false;uint16 rows[8]={};uint16 colors[8][256]={};};static EditorAniPalette editorAniPalettes[ACTS];
static bool editorAniPalette(EditorBank&b,const bool*used,int act,int ticks){auto&p=editorAniPalettes[act];if(!p.loaded){p.loaded=true;for(auto&row:p.colors)memcpy(row,b.palette,sizeof(b.palette));char path[128];snprintf(path,sizeof(path),"Data/Stages/%s/StageConfig.bin",acts[act].folder);FileInfo f;InitFileInfo(&f);if(LoadFile(&f,path,FMODE_RB)){if(ReadInt32(&f,false)==RSDK_SIGNATURE_CFG){ReadInt8(&f);int objects=ReadInt8(&f);char name[256];for(int n=0;n<objects;n++)ReadString(&f,name);for(int bank=0;bank<8;bank++){uint16 rows=ReadInt16(&f);p.rows[bank]=rows;for(int row=0;row<16;row++)if(rows&(1<<row))for(int c=0;c<16;c++){int r=ReadInt8(&f),g=ReadInt8(&f),blue=ReadInt8(&f);p.colors[bank][row*16+c]=rgb32To16_R[r]|rgb32To16_G[g]|rgb32To16_B[blue];}}}CloseFile(&f);}}
 const char*folder=acts[act].folder;bool changed=false;auto set=[&](int index,uint16 color){if(b.palette[index]!=color){b.palette[index]=color;changed=true;}};
 if(!strcmp(folder,"GHZ")){int turns=(ticks*42)/256,blend=(ticks*42)&255;for(int start:{181,197})for(int i=0;i<4;i++){int index=start+((i-turns)%4+4)%4;uint16 a=p.colors[1][index],c=p.colors[2][index];int inverse=255-blend,r=((((a>>11)<<3)*inverse+((c>>11)<<3)*blend)>>8),g=(((((a>>5)&63)<<2)*inverse+(((c>>5)&63)<<2)*blend)>>8),bv=((((a&31)<<3)*inverse+((c&31)<<3)*blend)>>8);set(start+i,rgb32To16_R[r]|rgb32To16_G[g]|rgb32To16_B[bv]);}}
 else if(!strcmp(folder,"SPZ1")){
  // SPZ1Setup_StaticUpdate: 6/256 crossfade with left rotation, a six-tick
  // background-light cycle and a Sin512 pulse. Never touch live stage banks.
  int step=std::max(0,ticks)+1,turns=step*6/256,blend=step*6&255;
  auto fade=[&](uint16 a,uint16 c,int amount){int inv=255-amount,r=((((a>>11)<<3)*inv+((c>>11)<<3)*amount)>>8),g=(((((a>>5)&63)<<2)*inv+(((c>>5)&63)<<2)*amount)>>8),v=((((a&31)<<3)*inv+((c&31)<<3)*amount)>>8);return uint16(rgb32To16_R[r]|rgb32To16_G[g]|rgb32To16_B[v]);};
  for(int i=0;i<8;i++){int source=128+(i+turns)%8;set(128+i,fade(p.colors[1][source],p.colors[2][source],blend));}
  for(int i=0;i<4;i++)set(240+i,p.colors[0][240+((i-step/6)%4+4)%4]);
  int amount=abs(Sin512((step*3)&511)>>1);for(int i=152;i<=159;i++)set(i,fade(p.colors[1][i],p.colors[3][i],std::min(255,amount)));
 }
 else if(!strcmp(folder,"SPZ2")){
  int step=std::max(0,ticks)+1;
  for(int i=0;i<8;i++)set(152+i,p.colors[0][152+((i-step/3)%8+8)%8]);
  auto fade=[&](int index,int bank,int amount){amount=std::clamp(amount,0,255);uint16 a=p.colors[1][index],c=p.colors[bank][index];int inv=255-amount,r=((((a>>11)<<3)*inv+((c>>11)<<3)*amount)>>8),g=(((((a>>5)&63)<<2)*inv+(((c>>5)&63)<<2)*amount)>>8),v=((((a&31)<<3)*inv+((c&31)<<3)*amount)>>8);set(index,rgb32To16_R[r]|rgb32To16_G[g]|rgb32To16_B[v]);};
  for(int i=144;i<=151;i++)fade(i,3,abs(Sin512(step*3&511)>>1));
  for(int i=192;i<=197;i++)fade(i,2,Sin512(4*ticks&511));
 }
 else if(!strcmp(folder,"HCZ")){for(int i=0;i<7;i++)set(176+i,p.colors[0][176+((i-(ticks/4+1))%7+7)%7]);}
 else if(!strcmp(folder,"PSZ1")){for(int i=0;i<4;i++)set(236+i,p.colors[0][236+(i+ticks/2+1)%4]);}
 else if(!strcmp(folder,"MMZ")){for(int i=0;i<3;i++)set(140+i,p.colors[0][140+((i-ticks/5)%3+3)%3]);}
 return changed;
}
static void applyStudiopolisPalette(int act,int tick){
 auto&a=acts[act];if(!a.bank)a.bank=loadBank(a);if(!a.bank)return;static int lastTick[2]={-1,-1};static uint16 colors[2][256];int index=act-4;
 if(lastTick[index]!=tick){uint16 saved[256];memcpy(saved,a.bank->palette,512);bool used[1024]={};editorAniPalette(*a.bank,used,act,tick);memcpy(colors[index],a.bank->palette,512);memcpy(a.bank->palette,saved,512);lastTick[index]=tick;}
 for(int bank=0;bank<PALETTE_BANK_COUNT;bank++){for(int c=0;c<256;c++)if(editorAniPalettes[act].rows[0]&(1<<(c/16)))fullPalette[bank][c]=colors[index][c];for(int row=0;row<8;row++)if(activeGlobalRows[0]&(1<<row))memcpy(&fullPalette[bank][row*16],&globalPalette[0][row*16],32);}
}
extern "C" __declspec(dllexport) void Desktop_ApplyStudiopolisPalette(int tick){applyStudiopolisPalette(4,tick);}
extern "C" __declspec(dllexport) void Desktop_ApplyStudiopolis2Palette(int tick){applyStudiopolisPalette(5,tick);}
extern "C" __declspec(dllexport) void Desktop_EditorAnimate(int ticks,int preview){EditorProfileScope profile(2);
 static bool used[ACTS][1024];static uint32 revision;static int oldPreview=-2,visibleW,visibleH;
 if(revision!=editorRevision||preview!=oldPreview||visibleW!=screens[0].size.x||visibleH!=screens[0].size.y){visibleW=screens[0].size.x;visibleH=screens[0].size.y;revision=editorRevision;oldPreview=preview;memset(used,0,sizeof(used));for(int l=0;l<2;l++)for(int cell=0;cell<16384;cell++){if((visibleH>0&&(cell/256)*16>=visibleH)||(!wrapEnabled&&visibleW>0&&(cell%256)*16>=visibleW))continue;eachCellTile(l,cell,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(act<ACTS&&!hidden)used[act][tile&1023]=true;return true;});}if(preview>=0&&preview<ACTS)std::fill(used[preview],used[preview]+1024,true);}
 bool changed=editorBackgroundTVTick(ticks,preview);for(int act=0;act<ACTS;act++){auto*b=acts[act].bank.get();if(!b)continue;auto*u=used[act];if(std::none_of(u,u+1024,[](bool used){return used;}))continue;const char*folder=acts[act].folder;changed|=editorAniPalette(*b,u,act,ticks);
  if(!strcmp(folder,"GHZ")){const int sunflower[]={30,2,2,2,30,2,2,2},flower[]={120,2,2,2,8,2,2,2,120,2,2,2,8,2,2,2};changed|=editorAniCopy(*b,u,0,427,0,32*editorAniFrame(ticks,sunflower,8),32,32);changed|=editorAniCopy(*b,u,0,431,0,256+48*editorAniFrame(ticks+60,flower,16),32,48);}
  else if(!strcmp(folder,"CPZ"))changed|=editorAniCopy(*b,u,1,762,109,48+((-((ticks/4)+1))&15),16,16);
  else if(!strcmp(folder,"HCZ")){const int duration[]={4,3,2,2,2,3,3,4,3,2,2,2,3,3};int water=((ticks/4+1)*32)&511;changed|=editorAniCopy(*b,u,2,386,0,((ticks/4+1)*16)&63,64,16);changed|=editorAniCopy(*b,u,3,820,water,0,32,96);changed|=editorAniCopy(*b,u,3,857,water,96,32,128);changed|=editorAniCopy(*b,u,4,874,0,16*editorAniFrame(ticks,duration,14),32,16);}
  else if(!strcmp(folder,"SPZ1")){int cycles=(ticks+1)/3,light=(cycles*17)&15;changed|=editorAniCopy(*b,u,5,613,144,((ticks+1)*16&63)+160,112,16);if(cycles){int first=(light+8)&15;changed|=editorAniCopy(*b,u,5,221,8*(first&12),32*((first&3)+4),32,32);changed|=editorAniCopy(*b,u,5,225,8*(light&12),32*((light&3)+4),32,32);}changed|=editorAniCopy(*b,u,5,64,128,((ticks/16+1)*16&31)+128,128,16);}
  else if(!strcmp(folder,"SPZ2")){
   int step=ticks+1,v=((ticks/16+1)&1)*16,h=(ticks/2+1)&15;
   const int music[]={0,0,0,16,32,48,32,32,48,32,32,16,0,0,0,0},bx[]={96,96,112,96,112,112,112,112,112,112,112,112,112,96,112,96},by[]={0,0,0,32,32,32,32,32,32,32,32,32,32,32,0,0};
   changed|=editorAniCopy(*b,u,14,1021,v+96,64,16,32);changed|=editorAniCopy(*b,u,14,192,v+96,96,16,32);changed|=editorAniCopy(*b,u,14,194,v+64,112,16,16);
   changed|=editorAniCopy(*b,u,14,975,music[h],112,16,16);changed|=editorAniCopy(*b,u,14,976,bx[h],by[h],16,32);
   changed|=editorAniCopy(*b,u,13,360,16*(ticks&7),0,16,128);
   if(step>=12){int phase=(step-12)%25,speaker=phase<14?1+phase/2:0;changed|=editorAniCopy(*b,u,13,113,16*(speaker+8),0,16,128);}
   if(step>=30){const int delays[]={30,9,6,6,6,9,30,9,6,6,6,9},pos[]={0,1,2,3,4,5,6,5,4,3,2,1};int frame=editorAniFrame(step,delays,12);changed|=editorAniCopy(*b,u,14,836,0,16*pos[frame],96,16);}
  }
  else if(!strcmp(folder,"PSZ2")){const int duration[]={9,7,6,7,9,7,6,7};int y=32*editorAniFrame(ticks,duration,8);changed|=editorAniCopy(*b,u,6,260,0,y,64,32);changed|=editorAniCopy(*b,u,6,268,80,y,48,16);changed|=editorAniCopy(*b,u,6,271,64,y+16,64,16);changed|=editorAniCopy(*b,u,7,159,0,y,16,32);for(int n=0;n<3;n++){changed|=editorAniCopy(*b,u,7,(n==0?276:n==1?279:284),16+n*32,y,32,16);changed|=editorAniCopy(*b,u,7,(n==0?281:n==1?286:289),16+n*32,y+16,32,16);}}
  else if(!strcmp(folder,"MMZ")){const int duration[]={9,4,4,2,2,2,9,4,4,2,2,2};int piston=ticks<60?0:32*editorAniFrame(ticks-60,duration,12),spin=(ticks/2*16)%384,generator=ticks/2*32&255;changed|=editorAniCopy(*b,u,8,336,96+((piston>>4)&0xFFF0),piston&255,16,32);changed|=editorAniCopy(*b,u,8,338,16+((spin>>4)&0xFFF0),spin&255,16,16);changed|=editorAniCopy(*b,u,8,330,48,generator,16,32);changed|=editorAniCopy(*b,u,8,332,64,generator,32,32);}
  else if(!strcmp(folder,"MSZ")){const int duration[]={16,2,3,3,2,2,2,2,2,3,3,3,2},positions[]={0,1,2,3,4,5,2,3,4,5,2,1,6},bob[]={16,2,4,5,16,2,4,5};int f=positions[editorAniFrame(ticks,duration,13)];changed|=editorAniCopy(*b,u,9,720,16*((f&~3)+8),32*(f&3),64,32);changed|=editorAniCopy(*b,u,9,74,0,16*(editorAniFrame(ticks+16,bob,8)+8),80,16);changed|=editorAniCopy(*b,u,9,89,((ticks/4+1)*16)&127,96,16,32);}
  else if(!strcmp(folder,"PSZ1")){const int side[]={64,2,1,2,2,6,2},back[]={37,2,1,2,2,6,2,12,2,1,2,2,6,2};int f=editorAniFrame(ticks,side,7),g=editorAniFrame(ticks,back,14);changed|=editorAniCopy(*b,u,11,985,0,((ticks+1)*4)%80,48,80);changed|=editorAniCopy(*b,u,12,716,(-8*(ticks+1))&63,0,64,48);changed|=editorAniCopy(*b,u,10,552,((ticks/3)&15)*16,0,16,128);changed|=editorAniCopy(*b,u,10,216,f*16,128,16,16);changed|=editorAniCopy(*b,u,10,217,(f+7)*16,128,16,16);changed|=editorAniCopy(*b,u,10,218,g*16,144,16,32);changed|=editorAniCopy(*b,u,10,220,g*16,176,16,48);changed|=editorAniCopy(*b,u,10,223,f*16,224,16,32);changed|=editorAniCopy(*b,u,10,227,112+48*((ticks/2+1)%3),224,48,32);}

 }
 if(changed)editorAnimationRevision++;
}
