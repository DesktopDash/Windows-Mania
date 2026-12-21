extern "C" __declspec(dllexport) int Desktop_TestTV9Opacity(){
 if(!getenv("DESKTOP_MANIA_TEST"))return 0;auto*screen=currentScreen;currentScreen=&screens[0];int sources=0,opaque=1,blackPixels=0,small=0;
 for(int n=0;editorTestTVFixture(n);n++){editorBackgroundTVPrepare();sources++;for(auto&tv:editorBackgroundTVs){int id=tv.raster;editorTVRasterRefresh(id);auto&r=editorTVRasters[id];opaque&=r.w==tv.w&&r.h==tv.h&&r.colors.size()==(size_t)tv.w*tv.h;small+=tv.w==42&&tv.h==36;for(int y=0;y<r.h;y++)for(int x=0;x<r.w;x++){int at=x+y*r.w;opaque&=r.colors[at]!=0xF81F;if((r.colors[at]>>11)<8&&((r.colors[at]>>5)&63)<16&&(r.colors[at]&31)<8)blackPixels++;if(!r.indices[at]){opaque&=r.colors[at]==(((y&1)==editorBackgroundTVScanline)?editorTVBlendLine(0):0);}}}}
 FILE*f=fopen("tv9-opacity-checks.txt","wb");if(f){fprintf(f,"passed=%d authoredSizes=%d smallScreens=%d blackScreenPixelsOpaque=%d opaque=%d\n",sources==9&&small==4&&opaque,sources,small,blackPixels,opaque);fclose(f);}currentScreen=screen;return sources==9&&small==4&&opaque;
}
extern "C" __declspec(dllexport) int Desktop_TestTV9Picture(){
 if(!editorTestTVFixture(0))return 0;const EditorNativeObject*small=nullptr;for(auto&o:editorNativeObjects)if(o.act==5&&o.name=="EggTV"&&(editorTVValue(o,"size")>>16)==42){small=&o;break;}if(!small)return 0;
 int left=((small->x>>16)-32)/16*16,top=((small->y>>16)-32)/16*16;for(auto&layer:readScene(acts[5]))if(layer.name=="FG Low"||layer.name=="FG High"){int l=layer.name=="FG High";for(int y=0;y<64;y+=16)for(int x=0;x<64;x+=16){uint16 tile=sourceTile(&layer,(left+x)/16,(top+y)/16);if(tile!=65535)placeCellTile(l,(512+x)/16+(160+y)/16*256,tile,5,2,0);}}
 auto&f=world.features[1];f={};f.owner=2;f.type=7;f.act=5;f.x=512;f.y=160;f.a=left;f.b=top;f.c=f.d=64;world.nextOwner=3;editorRevision++;overlapRevision=0;rigsDirty=true;Desktop_EditorAnimate(0,5);return 1;
}
