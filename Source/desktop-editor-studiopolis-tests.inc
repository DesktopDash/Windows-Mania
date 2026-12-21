// Test-only exports: compare the editor's local bank with the unmodified
// SPZ1Setup_StaticUpdate, called by the game harness with DrawAniTiles captured.
extern "C" __declspec(dllexport) void Desktop_TestSPZRails(){
 if(!getenv("DESKTOP_MANIA_TEST")||!loadAct(4))return;auto layers=readScene(acts[4]);auto&b=*acts[4].bank;
 for(int v=0;v<3;v++){int d[8];if(!Desktop_EditorSPZ1PathInfo(v,d))continue;int l=100000,t=100000,r=0,bt=0;for(int n=1;n<=d[6];n++){auto*o=findEditorNativeSource(4,d[0]+n);l=std::min(l,o->x>>16);t=std::min(t,o->y>>16);r=std::max(r,o->x>>16);bt=std::max(bt,o->y>>16);}l-=32;t-=32;r+=32;bt+=32;char name[80];snprintf(name,sizeof(name),"spz-rail-source-%d.ppm",v);FILE*f=fopen(name,"wb");if(!f)continue;fprintf(f,"P6\n%d %d\n255\n",r-l,bt-t);
 for(int y=t;y<bt;y++)for(int x=l;x<r;x++){uint16 c=0x2104;for(auto&layer:layers){if(layer.name!="FG Low"&&layer.name!="FG High")continue;uint16 tile=sourceTile(&layer,x>>4,y>>4);if(tile==65535)continue;int px=x&15,py=y&15;if(tile&1024)px=15-px;if(tile&2048)py=15-py;int i=b.pixels[(tile&1023)*256+py*16+px];if(i)c=b.palette[i];}uint8 rgb[3]={(uint8)((c>>11)*255/31),(uint8)(((c>>5)&63)*255/63),(uint8)((c&31)*255/31)};fwrite(rgb,1,3,f);}fclose(f);
 }
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ1Reference(int tick){
 if(!loadAct(4))return 0;auto&b=*acts[4].bank;bool used[1024];std::fill(used,used+1024,true);
 if(tick<0){editorAniPalette(b,used,4,0);for(int bank=0;bank<8;bank++)memcpy(fullPalette[bank],editorAniPalettes[4].colors[bank],512);return 1;}
 Desktop_EditorAnimate(tick,4);
 for(int index=0;index<256;index++)if((index>=128&&index<=135)||(index>=152&&index<=159)||(index>=240&&index<=243))if(b.palette[index]!=fullPalette[0][index])return index+1;
 return 0;
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ1TileReference(int tile,int sx,int sy,int w,int h){
 if(!acts[4].bank||!editorAniLoad(5))return 0;auto&b=*acts[4].bank;auto&s=editorAniSheets[5];int id=tile;
 for(int y=0;y<h;y+=16)for(int x=0;x<w;x+=16,id++)for(int row=0;row<16;row++)if(memcmp(&b.pixels[id*256+row*16],&s.pixels[(sy+y+row)*s.w+sx+x],16))return 0;return 1;
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ1Fixture(){
 if(!loadAct(4))return 0;auto layers=readScene(acts[4]);const SourceLayer*low=nullptr,*high=nullptr;for(auto&l:layers){if(!low)low=&l;else if(!high)high=&l;if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}if(!low)return 0;
 Desktop_EditorClear();int saved=currentAct;currentAct=4;int count=0;
 for(int target:{613,221,64}){int found=-1;const SourceLayer*chosen=low;for(auto*layer:{low,high}){if(!layer||found>=0)continue;for(int cell=0;cell<(int)layer->tiles.size();cell++)if((layer->tiles[cell]&1023)==target){found=cell;chosen=layer;break;}}if(found<0)continue;int x=std::max(0,found%chosen->w-3),y=std::max(0,found/chosen->w-2);auto stamp=extract(low,high,x,y,8,8);stamp.sourceX=x;stamp.sourceY=y;acts[4].stamps.push_back(stamp);Desktop_EditorPaint(acts[4].stamps.size()-1,2+count*16,8);acts[4].stamps.pop_back();count++;}
 currentAct=saved;return count;
}
extern "C" __declspec(dllexport) int Desktop_EditorScreenWallFixture(int side,int floor){
 if(!loadAct(0)||wrapWidth<=0)return 0;int id=-1;for(int n:acts[0].categories[3]){auto&s=acts[0].stamps[n];if(s.w==5&&s.h==4&&s.ramp==(side>0?1:-1)){id=n;break;}}if(id<0)return 0;
 Desktop_EditorClear();int old=currentAct;currentAct=0;int x=side>0?wrapWidth-79:-1,y=floor-64,tx=std::max(0,x/16),ty=std::max(0,y/16);Desktop_EditorPaint(id,tx,ty);Desktop_EditorAlignLast(x-tx*16,y-ty*16);Desktop_EditorWindows(nullptr,0,floor,0);currentAct=old;return 1;
}
