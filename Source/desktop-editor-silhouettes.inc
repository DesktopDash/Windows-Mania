// Authored SPZ1 ShopWindow silhouettes follow placed source chunks.
// Cache geometry by editor revision; never tint unrelated desktop pixels.
struct EditorSilhouette{uint16 owner;int l,t,r,b;};
static std::vector<EditorSilhouette>editorSilhouettes;
static std::vector<uint16>editorSilhouetteCells[16384];
static uint32 editorSilhouetteRevision=~0u;
static void editorSilhouettePrepare(){
 if(editorSilhouetteRevision==editorRevision)return;editorSilhouetteRevision=editorRevision;editorSilhouettes.clear();for(auto&c:editorSilhouetteCells)c.clear();
 for(auto&f:world.features)if(f.owner&&f.type==7&&(f.act==4||f.act==5)){loadEditorNativeObjects(f.act);for(auto&o:editorNativeObjects)if(o.act==f.act&&o.name=="ShopWindow"&&editorNativeInt(o,"silhouette")){
  int hw=editorNativeInt(o,"size")>>16,hh=0;for(auto&v:o.vars)if(editorHash(v.hash.data(),"size")&&v.bytes.size()>=8){memcpy(&hh,v.bytes.data()+4,4);hh>>=16;}
  int x=o.x>>16,y=o.y>>16,dx=f.x-f.a,dy=f.y-f.b;
  int l=std::max(x-hw,f.a)+dx,t=std::max(y-hh,f.b)+dy,r=std::min(x+hw,f.a+f.c)+dx,b=std::min(y+hh,f.b+f.d)+dy;
  l=std::max(0,l);t=std::max(0,t);r=std::min(4096,r);b=std::min(1024,b);if(l>=r||t>=b)continue;uint16 index=(uint16)editorSilhouettes.size();editorSilhouettes.push_back({(uint16)f.owner,l,t,r,b});
  for(int cy=t/16;cy<=(b-1)/16;cy++)for(int cx=l/16;cx<=(r-1)/16;cx++)editorSilhouetteCells[cx+cy*256].push_back(index);
 }}
}
extern "C" __declspec(dllexport) int Desktop_EditorSilhouetteBounds(int l,int t,int r,int b){editorSilhouettePrepare();if(editorSilhouettes.empty())return 0;for(auto&s:editorSilhouettes)if(l<s.r&&r>s.l&&t<s.b&&b>s.t)return 1;return 0;}
extern "C" __declspec(dllexport) int Desktop_EditorSilhouettePixel(int x,int y){
 editorSilhouettePrepare();x=periodicX(x);if(editorSilhouettes.empty()||x<0||x>=4096||y<0||y>=1024)return 0;int cell=(x>>4)+(y>>4)*256;uint16 owner=0;
 for(uint16 i:editorSilhouetteCells[cell]){auto&s=editorSilhouettes[i];if(x>=s.l&&x<s.r&&y>=s.t&&y<s.b)owner=std::max(owner,s.owner);}if(!owner)return 0;
 // A newer opaque piece covering the pane must not inherit its shadow effect.
 bool obscured=false;for(int l=0;l<2;l++)eachCellTile(l,cell,[&](uint16 tile,uint8 act,uint16 id,uint8 hidden){if(hidden||id<=owner)return true;auto*bank=getBank(act);if(!bank||tile==65535)return true;int px=x&15,py=y&15;if(tile&1024)px=15-px;if(tile&2048)py=15-py;if(bank->pixels[(tile&1023)*256+py*16+px])obscured=true;return true;});return !obscured;
}
