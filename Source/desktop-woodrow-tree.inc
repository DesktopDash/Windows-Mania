// The original PSZ2 tree used by the Woodrow at (9033,2656), loaded from the
// player's own game data. Only the tree is drawn; the surrounding stage is omitted.
static EditorStamp woodrowTree,woodrowTrunk;static bool woodrowTreeLoaded;
static bool loadWoodrowTree(){
 if(woodrowTreeLoaded)return true;if(!loadAct(9))return false;auto layers=readScene(acts[9]);SourceLayer*low=nullptr,*high=nullptr;
 for(auto&l:layers){if(l.name=="FG Low")low=&l;else if(l.name=="FG High")high=&l;}if(!low)return false;
 woodrowTree=extract(low,high,561,157,7,10);woodrowTrunk=extract(low,high,564,165,1,1);
 // The bottom-right six tiles belong to the next tree in the retail scene.
 for(int l=0;l<2;l++)for(int yy=8;yy<10;yy++)for(int xx=4;xx<7;xx++)woodrowTree.tiles[l][xx+yy*7]=65535;
 woodrowTreeLoaded=true;return true;
}
// Blend individual tree pixels so transparent gaps never fade neighboring scenery.
static void woodrowTile(EditorBank&b,uint16 tile,int x,int y,uint32*rgba,uint16*packed,int alpha){
 if(tile==65535||alpha<=0)return;
 uint8*source=&b.pixels[(tile&1023)*256];
 for(int yy=0;yy<16;yy++){int sy=y+yy;if(sy<0||sy>=currentScreen->size.y)continue;
  for(int xx=0;xx<16;xx++){int sx=x+xx;if(sx<0||sx>=currentScreen->size.x)continue;
   int px=tile&1024?15-xx:xx,py=tile&2048?15-yy:yy;uint8 index=source[py*16+px];if(!index)continue;
   int n=sy*currentScreen->pitch+sx;uint16 src=b.palette[index];
   if(alpha>=255||!rgba||!packed){currentScreen->frameBuffer[n]=src;if(rgba)rgba[n]=0;continue;}
   uint16 before=currentScreen->frameBuffer[n];uint32 dst=0;
   if(before!=0xF81F){if(rgba[n]&&packed[n]==before)dst=rgba[n];else dst=0xFF000000|(((before>>11)&31)*255/31<<16)|(((before>>5)&63)*255/63<<8)|((before&31)*255/31);}
   int red=((src>>11)&31)*255/31*alpha/255+((dst>>16)&255)*(255-alpha)/255;
   int green=((src>>5)&63)*255/63*alpha/255+((dst>>8)&255)*(255-alpha)/255;
   int blue=(src&31)*255/31*alpha/255+(dst&255)*(255-alpha)/255;
   int a=alpha+(dst>>24)*(255-alpha)/255;uint16 color=(red>>3)<<11|(green>>2)<<5|(blue>>3);
   currentScreen->frameBuffer[n]=packed[n]=color;rgba[n]=(uint32)a<<24|red<<16|green<<8|blue;
  }
 }
}
static int drawWoodrowTree(int x,int y,int flipped,int floor,int*out,uint32*rgba,uint16*packed,int alpha){
 if(!loadWoodrowTree())return 0;auto&b=*acts[9].bank;int left=flipped?x-55:x-57,top=y-144,trunkX=flipped?x-7:x-9;
 for(int yy=y+16;yy<floor;yy+=16)for(int l=0;l<2;l++){uint16 t=woodrowTrunk.tiles[l][0];woodrowTile(b,flipped&&t!=65535?t^1024:t,trunkX,yy,rgba,packed,alpha);}
 for(int l=0;l<2;l++)for(int yy=0;yy<woodrowTree.h;yy++)for(int xx=0;xx<woodrowTree.w;xx++){uint16 t=woodrowTree.tiles[l][xx+yy*woodrowTree.w];woodrowTile(b,flipped&&t!=65535?t^1024:t,left+(flipped?woodrowTree.w-1-xx:xx)*16,top+yy*16,rgba,packed,alpha);}
 out[0]=left;out[1]=top;out[2]=left+112;out[3]=std::max(y+16,floor);return 1;
}

extern "C" __declspec(dllexport) int Desktop_WoodrowTreeDraw(int x,int y,int flipped,int floor,int*out){return drawWoodrowTree(x,y,flipped,floor,out,nullptr,nullptr,255);}
extern "C" __declspec(dllexport) int Desktop_WoodrowTreeComposite(int x,int y,int flipped,int floor,int*out,uint32*rgba,uint16*packed,int alpha){return drawWoodrowTree(x,y,flipped,floor,out,rgba,packed,alpha);}
