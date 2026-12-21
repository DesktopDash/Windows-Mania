static std::vector<std::array<int,2>>spz2Reels;
static std::vector<std::array<int,4>>spz2Inverters;
extern "C" __declspec(dllexport) void Desktop_EditorSPZ2Inverters(int*data,int count){spz2Inverters.clear();for(int n=0;n<count;n++)spz2Inverters.push_back({data[n*4],data[n*4+1],data[n*4+2],data[n*4+3]});}
static SourceLayer spz2ReelLayer;static bool spz2ReelLayerLoaded;
extern "C" __declspec(dllexport) void Desktop_EditorSPZ2Reels(int*data,int count){
 spz2Reels.clear();for(int n=0;n<count;n++)spz2Reels.push_back({data[n*2],data[n*2+1]});
 if(count&&!spz2ReelLayerLoaded){spz2ReelLayerLoaded=true;if(loadAct(5))for(auto&layer:readScene(acts[5],3))if(layer.name.find("Move")!=std::string::npos){spz2ReelLayer=std::move(layer);break;}}
}
static bool spz2ReelPixel(int x,int y,int plane,const std::vector<int>&candidates,TileInfo*info){
 if(!acts[5].bank||spz2ReelLayer.tiles.empty())return false;auto&bank=*acts[5].bank;
 for(int id:candidates){auto&r=spz2Reels[id];int px=x-r[0]+128,py=y-r[1]+128;if(px<64||px>=192||py<64||py>=192)continue;uint16 tile=sourceTile(&spz2ReelLayer,px>>4,py>>4);if(tile==65535||!(tile&(plane?0xC000:0x3000)))continue;auto&m=bank.masks[plane][tile&4095];int floor=m.floorMasks[px&15],roof=m.roofMasks[px&15];if(floor!=255&&roof!=255&&(py&15)>=floor&&(py&15)<=roof){*info=bank.info[plane][tile&4095];return true;}}
 return false;
}
