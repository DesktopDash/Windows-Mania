extern "C" __declspec(dllexport) int Desktop_TestSPZ2Inventory(){
 if(!getenv("DESKTOP_MANIA_TEST"))return 0;loadEditorNativeObjects(4);loadEditorNativeObjects(5);FILE*f=fopen("studiopolis-source-audit.tsv","wb");if(!f)return 0;fprintf(f,"act\tslot\tname\tx\ty\ttype\taniID\tattribute\theight\tsize\tchildCount\tnodeCount\tmoveType\tnumChildren\n");int count=0;
 for(auto&o:editorNativeObjects)if(o.act==4||o.act==5){fprintf(f,"%d\t%d\t%s\t%d\t%d",o.act,o.sourceSlot,o.name.c_str(),o.x>>16,o.y>>16);for(auto*field:{"type","aniID","attribute","height","size","childCount","nodeCount","moveType","numChildren"})fprintf(f,"\t%d",editorNativeInt(o,field));fprintf(f,"\n");count++;}fclose(f);return count;
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ2Reference(int tick){
 if(!loadAct(5))return 0;auto&b=*acts[5].bank;bool used[1024];std::fill(used,used+1024,true);
 if(tick<0){editorAniPalette(b,used,5,0);for(int bank=0;bank<8;bank++)memcpy(fullPalette[bank],editorAniPalettes[5].colors[bank],512);return 1;}
 Desktop_EditorAnimate(tick,5);for(int index=0;index<256;index++)if((index>=144&&index<=159)||(index>=192&&index<=197))if(b.palette[index]!=fullPalette[0][index])return index+1;return 0;
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ2TileReference(int sheet,int tile,int sx,int sy,int w,int h){
 if(!acts[5].bank||!editorAniLoad(sheet))return 0;auto&b=*acts[5].bank;auto&s=editorAniSheets[sheet];int id=tile;
 for(int y=0;y<h;y+=16)for(int x=0;x<w;x+=16,id++)for(int row=0;row<16;row++)if(memcmp(&b.pixels[id*256+row*16],&s.pixels[(sy+y+row)*s.w+sx+x],16))return 0;return 1;
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ2LottoParts(int variant,int*out,int capacity){
 const auto&choices=editorNativeChoices("SPZ2:LottoMachine");if(variant<0||variant>=(int)choices.size())return 0;auto&root=editorNativeObjects[choices[variant]];int count=0;
 for(auto&o:editorNativeObjects)if(o.act==5&&o.name=="LottoBall"&&abs(o.x-root.x)<0x900000&&abs(o.y-root.y)<0x900000&&count<capacity){out[count*3]=o.sourceSlot;out[count*3+1]=o.x;out[count*3+2]=o.y;count++;}return count;
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ2LottoFunnel(int variant,int*out){
 const auto&choices=editorNativeChoices("SPZ2:LottoMachine");if(!out||variant<0||variant>=(int)choices.size())return 0;static std::vector<std::array<int,3>>cache;
 if(cache.size()!=choices.size()){cache.assign(choices.size(),{-1,0,0});for(size_t v=0;v<choices.size();v++){auto&root=editorNativeObjects[choices[v]];int distance=INT_MAX;for(auto&o:editorNativeObjects)if(o.act==5&&o.name=="Funnel"){int dx=abs((o.x-root.x)>>16),dy=(root.y-o.y)>>16;if(dx<=32&&dy>=32&&dy<=256&&dx+dy<distance){cache[v]={o.sourceSlot,o.x-root.x,o.y-root.y};distance=dx+dy;}}}}
 if(cache[variant][0]<0)return 0;memcpy(out,cache[variant].data(),3*sizeof(int));return 1;
}

extern "C" __declspec(dllexport) int Desktop_TestSPZ2ReelMasks(){int count=0;for(int y=4;y<12;y++)for(int x=4;x<12;x++){uint16 tile=sourceTile(&spz2ReelLayer,x,y);count+=tile!=65535&&(tile&0xF000)!=0;}return count;}
extern "C" __declspec(dllexport) int Desktop_TestSPZ2CableFixture(){
 if(!loadAct(5))return 0;loadEditorNativeObjects(5);const EditorNativeObject*start=nullptr;for(auto&o:editorNativeObjects)if(o.act==5&&o.name=="CableWarp"&&editorNativeInt(o,"type")==0){start=&o;break;}if(!start)return 0;
 std::vector<const EditorNativeObject*>route;route.push_back(start);for(int n=1;n<128;n++){auto*next=findEditorNativeSource(5,start->sourceSlot+n);if(!next||next->name!="CableWarp")break;route.push_back(next);if(editorNativeInt(*next,"type")!=2)break;}
 if(route.size()<3)return 0;Desktop_EditorClear();int left=100000,top=100000,right=0,bottom=0;for(auto*o:route){left=std::min(left,(o->x>>16)-32);top=std::min(top,(o->y>>16)-32);right=std::max(right,(o->x>>16)+32);bottom=std::max(bottom,(o->y>>16)+32);}left=left/16*16;top=top/16*16;
 auto layers=readScene(acts[5]);const SourceLayer*low=nullptr,*high=nullptr;for(auto&layer:layers){if(layer.name=="FG Low")low=&layer;if(layer.name=="FG High")high=&layer;}
 auto stamp=extract(low,high,left/16,top/16,(right-left+15)/16,(bottom-top+15)/16);stamp.sourceX=left/16;stamp.sourceY=top/16;auto&a=acts[5];a.stamps.push_back(stamp);int previous=currentAct;currentAct=5;Desktop_EditorPaint(a.stamps.size()-1,8,8);a.stamps.pop_back();currentAct=previous;return route.size();
}
extern "C" __declspec(dllexport) int Desktop_TestSPZ2AnimationFixture(){
 if(!loadAct(5))return 0;auto layers=readScene(acts[5]);const SourceLayer*low=nullptr,*high=nullptr;for(auto&l:layers){if(l.name=="FG Low")low=&l;if(l.name=="FG High")high=&l;}if(!low)return 0;Desktop_EditorClear();int previous=currentAct;currentAct=5;int count=0;
 for(int target:{113,360,836}){int found=-1;const SourceLayer*chosen=nullptr;for(auto*layer:{low,high}){if(!layer)continue;for(int cell=0;cell<(int)layer->tiles.size();cell++)if((layer->tiles[cell]&1023)==target){found=cell;chosen=layer;break;}if(found>=0)break;}if(found<0)continue;int x=std::max(0,found%chosen->w-2),y=std::max(0,found/chosen->w-1);auto stamp=extract(low,high,x,y,8,8);stamp.sourceX=x;stamp.sourceY=y;acts[5].stamps.push_back(stamp);Desktop_EditorPaint(acts[5].stamps.size()-1,2+count*15,7);acts[5].stamps.pop_back();count++;}currentAct=previous;return count;
}
