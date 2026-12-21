// Retain covered tiles independently of the two original Mania collision planes.
// The records live in EditorWorld so dragging, undo and layout saves preserve them.
static uint16 overlapHeads[2][16384];static uint32 overlapRevision;
static void rebuildOverlapHeads(){
 if(overlapRevision==editorRevision)return;overlapRevision=editorRevision;
 memset(overlapHeads,0,sizeof(overlapHeads));bool linked[4097]={};
 for(auto&n:world.overlaps)if(n.owner&&!(n.flags&4)&&n.next<=4096)linked[n.next]=true;
 for(int i=0;i<4096;i++){auto&n=world.overlaps[i];if(n.owner&&!(n.flags&4)&&n.cell<16384&&!linked[i+1])overlapHeads[n.flags&1][n.cell]=i+1;}
}
template<class F>static void eachCellTile(int layer,int cell,F f){
 rebuildOverlapHeads();if(world.tiles[layer][cell]!=65535&&!editorRuntimeMissing.count(runtimeTileKey(layer,cell,world.owner[layer][cell]))&&!f(world.tiles[layer][cell],world.act[layer][cell],world.owner[layer][cell],world.hidden[layer][cell]))return;
 for(int i=overlapHeads[layer][cell],steps=0;i&&i<=4096&&steps++<4096;){auto&n=world.overlaps[i-1];if(!n.owner||n.cell!=cell||(n.flags&1)!=layer)break;if(!editorRuntimeMissing.count(runtimeTileKey(layer,cell,n.owner))&&!f(n.tile,n.act,n.owner,(n.flags>>1)&1))return;i=n.next;}
}
static bool placeCellTile(int layer,int cell,uint16 tile,uint8 act,uint16 owner,uint8 hidden){
 rebuildOverlapHeads();if(world.tiles[layer][cell]!=65535){int free=-1;for(int i=0;i<4096;i++)if(!world.overlaps[i].owner){free=i;break;}if(free<0)return false;
  auto&n=world.overlaps[free];n={world.tiles[layer][cell],world.owner[layer][cell],(uint16)cell,overlapHeads[layer][cell],world.act[layer][cell],(uint8)(layer|(world.hidden[layer][cell]<<1))};overlapHeads[layer][cell]=free+1;
 }
 world.tiles[layer][cell]=tile;world.act[layer][cell]=act;world.owner[layer][cell]=owner;world.hidden[layer][cell]=hidden;return true;
}
// Off-grid tiles share the existing saved overflow pool, but never its cell links.
static int offGridX(const EditorOverlap&n){return ((n.cell|((uint32)(n.flags>>3)<<16))&2047)-512;}
static int offGridY(const EditorOverlap&n){return ((n.cell|((uint32)(n.flags>>3)<<16))>>11)-256;}
static bool gridTile(int x,int y){return x>=0&&x<256&&y>=0&&y<64;}
static bool worldTileRange(int x,int y){return x>=-512&&x<1536&&y>=-256&&y<768;}
static bool placeWorldTile(int layer,int x,int y,uint16 tile,uint8 act,uint16 owner,uint8 hidden){
 if(gridTile(x,y))return placeCellTile(layer,x+y*256,tile,act,owner,hidden);if(!worldTileRange(x,y))return false;
 uint32 cell=(uint32)(x+512)|((uint32)(y+256)<<11);for(auto&n:world.overlaps)if(!n.owner){n={tile,owner,(uint16)cell,0,act,(uint8)(layer|(hidden<<1)|4|((cell>>16)<<3))};return true;}return false;
}
extern "C" __declspec(dllexport) int Desktop_EditorHasOffscreenTiles(){int flags=0;for(auto&n:world.overlaps)if(n.owner&&(n.flags&4)){flags|=1;if(offGridY(n)<0)flags|=2;}return flags;}
static void removeTerrainOwner(uint16 owner){
 for(auto&n:world.overlaps)if(n.owner==owner&&(n.flags&4))n.owner=0;
 rebuildOverlapHeads();for(int l=0;l<2;l++)for(int c=0;c<16384;c++){
  uint16*link=&overlapHeads[l][c];int steps=0;while(*link&&*link<=4096&&steps++<4096){auto&n=world.overlaps[*link-1];if(n.owner==owner){*link=n.next;n.owner=0;}else link=&n.next;}
  if(world.owner[l][c]==owner){int i=overlapHeads[l][c];if(i){auto&n=world.overlaps[i-1];world.tiles[l][c]=n.tile;world.act[l][c]=n.act;world.owner[l][c]=n.owner;world.hidden[l][c]=(n.flags>>1)&1;overlapHeads[l][c]=n.next;n.owner=0;}else{world.tiles[l][c]=65535;world.owner[l][c]=0;world.hidden[l][c]=0;}}
 }
}
