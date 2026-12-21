// Native path controllers depend on consecutive source slots. Preserve that
// arrangement in a separately allocated runtime block, rather than spawning
// incomplete individual nodes from general terrain chunks.
extern "C" __declspec(dllexport) int Desktop_EditorSPZ1PathInfo(int variant,int*out){
 const auto&choices=editorNativeChoices("SPZ1:PathPlatform");if(variant<0||variant>=(int)choices.size()||!out)return 0;auto&control=editorNativeObjects[choices[variant]];auto fail=[&](int offset,const EditorNativeObject*o){if(getenv("DESKTOP_MANIA_TEST")){FILE*f=fopen("spz1-path-audit.txt","ab");if(f){fprintf(f,"variant=%d control=%d offset=%d object=%s collision=%d children=%d\n",variant,control.sourceSlot,offset,o?o->name.c_str():"missing",o?editorNativeInt(*o,"collision"):-1,o?editorNativeInt(*o,"childCount"):-1);fclose(f);}}return 0;};int nodes=editorNativeInt(control,"nodeCount"),children=editorNativeInt(control,"childCount"),offset=nodes+1,first=offset;if(nodes<2||nodes>64||children<1||children>16||editorNativeInt(control,"buttonTag"))return 0;
 for(int n=1;n<=nodes;n++){auto*node=findEditorNativeSource(4,control.sourceSlot+n);if(!node||node->name!="PlatformNode")return fail(n,node);}
 for(int n=0;n<children;n++){auto*platform=findEditorNativeSource(4,control.sourceSlot+offset);if(!platform||platform->name!="Platform"||editorNativeInt(*platform,"collision")==2)return fail(offset,platform);int attached=editorNativeInt(*platform,"childCount");if(attached<0||attached>16)return fail(offset,platform);for(int child=1;child<=attached;child++){auto*item=findEditorNativeSource(4,control.sourceSlot+offset+child);if(!item||(item->name!="Spring"&&item->name!="Ring"&&item->name!="ItemBox"&&item->name!="Spikes"&&item->name!="Decoration"))return fail(offset+child,item);}offset+=attached+1;}
 auto*root=findEditorNativeSource(4,control.sourceSlot+first);out[0]=control.sourceSlot;out[1]=offset;out[2]=first;out[3]=root->x;out[4]=root->y;out[5]=editorNativeInt(*root,"frameID");out[6]=nodes;out[7]=children;return 1;
}
struct SPZRailPixel{int x,y;uint16 color;};
struct SPZRailSample{int x,y;uint16 tile,offset;};
struct SPZRailArt{bool loaded=false;std::vector<SPZRailPixel>pixels;std::vector<SPZRailSample>samples;bool used[1024]={},colors[256]={};int phase=-1,l=100000,t=100000,r=-100000,b=-100000;uint64_t palette=0;};
static SPZRailArt spzRailArt[3];
static SPZRailArt*loadSPZRailArt(int variant){
 if(variant<0||variant>=3)return nullptr;auto&art=spzRailArt[variant];if(art.loaded)return &art;int d[8];if(!Desktop_EditorSPZ1PathInfo(variant,d)||!loadAct(4))return nullptr;
 auto layers=readScene(acts[4]);auto&bank=*acts[4].bank;int l=100000,t=100000,r=0,b=0;
 for(int n=1;n<=d[6];n++){auto*node=findEditorNativeSource(4,d[0]+n);int x=node->x>>16,y=node->y>>16;l=std::min(l,x);t=std::min(t,y);r=std::max(r,x);b=std::max(b,y);}
 // These four colors are the original rail artwork's dark blue palette ramp.
 // Keep only tiles made entirely of rail pixels and transparency; surrounding
 // stage structures are not part of the standalone platform route.
 for(auto&layer:layers){if(layer.name!="FG Low"&&layer.name!="FG High")continue;
 for(int ty=(t-16)/16;ty<=(b+16)/16;ty++)for(int tx=(l-16)/16;tx<=(r+16)/16;tx++){
 uint16 tile=sourceTile(&layer,tx,ty);if(tile==65535)continue;int id=tile&1023,count=0;bool rail=true;
 for(int n=0;n<256;n++){int index=bank.pixels[id*256+n];if(!index)continue;uint16 c=bank.palette[index];if(c!=0x220F&&c!=0x3B55&&c!=0x194A&&c!=0x08C5){rail=false;break;}count++;}
 if(!rail||!count||count>96)continue;
 for(int y=0;y<16;y++)for(int x=0;x<16;x++){int index=bank.pixels[id*256+(tile&2048?15-y:y)*16+(tile&1024?15-x:x)];if(index||(id>=613&&id<620)){int px=tx*16+x-(d[3]>>16),py=ty*16+y-(d[4]>>16);art.samples.push_back({px,py,(uint16)id,(uint16)((tile&2048?15-y:y)*16+(tile&1024?15-x:x))});art.used[id]=true;art.colors[index]=index!=0;art.l=std::min(art.l,px);art.t=std::min(art.t,py);art.r=std::max(art.r,px+1);art.b=std::max(art.b,py+1);if(index)art.pixels.push_back({px,py,bank.palette[index]});}}
 }}art.loaded=true;return &art;
}
static void refreshSPZRail(SPZRailArt&art,int ticks){
 auto&bank=*acts[4].bank;int phase=(ticks+1)&3;editorAniCopy(bank,art.used,5,613,144,phase*16+160,112,16);editorAniPalette(bank,art.used,4,ticks);uint64_t hash=0;for(int n=1;n<256;n++)if(art.colors[n])hash=hash*257+bank.palette[n];if(art.phase==phase&&art.palette==hash)return;
 art.phase=phase;art.pixels.clear();for(auto&s:art.samples){int index=bank.pixels[s.tile*256+s.offset];if(index){art.colors[index]=true;art.pixels.push_back({s.x,s.y,bank.palette[index]});}}hash=0;for(int n=1;n<256;n++)if(art.colors[n])hash=hash*257+bank.palette[n];art.palette=hash;
}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ1RailPixels(int variant){auto*art=loadSPZRailArt(variant);return art?art->pixels.size():0;}
extern "C" __declspec(dllexport) int Desktop_EditorSPZ1RailComposite(int variant,int x,int y,int*rect,uint32*rgba,uint16*packed,int alpha,int ticks){
 auto*art=loadSPZRailArt(variant);if(!art||art->samples.empty())return 0;if(x+art->r<=currentScreen->position.x||x+art->l>=currentScreen->position.x+currentScreen->size.x||y+art->b<=currentScreen->position.y||y+art->t>=currentScreen->position.y+currentScreen->size.y)return 0;refreshSPZRail(*art,ticks);int l=currentScreen->size.x,t=currentScreen->size.y,r=0,b=0;alpha=std::clamp(alpha,0,255);
 for(auto&p:art->pixels){int px=x+p.x-currentScreen->position.x,py=y+p.y-currentScreen->position.y;if(px<0||py<0||px>=currentScreen->size.x||py>=currentScreen->size.y)continue;int at=py*currentScreen->pitch+px;uint16 c=p.color;uint32 rgb=0xFF000000|((c>>11)*255/31<<16)|(((c>>5)&63)*255/63<<8)|((c&31)*255/31);
 if(alpha<255){int rr=((rgb>>16)&255)*alpha/255,gg=((rgb>>8)&255)*alpha/255,bb=(rgb&255)*alpha/255;rgb=(alpha<<24)|(rr<<16)|(gg<<8)|bb;c=(rr>>3)<<11|(gg>>2)<<5|(bb>>3);}
 currentScreen->frameBuffer[at]=c;if(rgba)rgba[at]=rgb;if(packed)packed[at]=c;l=std::min(l,px);t=std::min(t,py);r=std::max(r,px+1);b=std::max(b,py+1);
 }rect[0]=l;rect[1]=t;rect[2]=r;rect[3]=b;return r>l&&b>t;
}

extern "C" __declspec(dllexport) int Desktop_EditorSPZ1RailAnimationChecks(){if(!getenv("DESKTOP_MANIA_TEST"))return 0;auto saved=std::make_unique<EditorWorld>(world);int animated=0;for(int v=0;v<3;v++){auto*art=loadSPZRailArt(v);if(!art)return 0;uint64_t first=0;bool different=false;for(int tick=0;tick<64;tick++){refreshSPZRail(*art,tick);uint64_t hash=0;for(auto&p:art->pixels)hash=hash*131+(uint64_t)(p.x+4096)*65537+(uint64_t)(p.y+4096)*257+p.color;if(!tick)first=hash;else different|=hash!=first;}animated+=different;}return animated==3&&!memcmp(saved.get(),&world,sizeof(world));}
