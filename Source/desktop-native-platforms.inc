static const char*nativePlatformBankForAct(int act){const char*f=acts[act].folder;return !strcmp(f,"OOZ1")||!strcmp(f,"OOZ2")?"OOZ":!strcmp(f,"LRZ3")?"LRZ2":!strcmp(f,"TMZ2")?"TMZ1":f;}
extern "C" __declspec(dllexport) void Desktop_ApplyNativePlatformPalette(const char*folder,int tick){
 static int last[ACTS];static bool valid[ACTS];static uint16 colors[ACTS][256];
 int act=-1;for(int n=0;n<ACTS;n++)if(!strcmp(nativePlatformBankForAct(n),folder)){act=n;break;}if(act<0)return;auto&a=acts[act];if(!a.bank)a.bank=loadBank(a);if(!a.bank)return;
 if(!valid[act]||last[act]!=tick){uint16 saved[256];memcpy(saved,a.bank->palette,512);bool used[1024]={};editorAniPalette(*a.bank,used,act,tick);memcpy(colors[act],a.bank->palette,512);memcpy(a.bank->palette,saved,512);last[act]=tick;valid[act]=true;}
 for(int bank=0;bank<PALETTE_BANK_COUNT;bank++){memcpy(fullPalette[bank],colors[act],512);for(int row=0;row<8;row++)if(activeGlobalRows[0]&(1<<row))memcpy(&fullPalette[bank][row*16],&globalPalette[0][row*16],32);}
}
static bool nativePlatformSourceSafe(const EditorNativeObject&o){
 int type=editorNativeInt(o,"type"),frame=editorNativeInt(o,"frameID"),collision=editorNativeInt(o,"collision"),children=editorNativeInt(o,"childCount");
 if(frame<0||collision==2||collision==4||type==5||type==11||type==15||children<0||children>16)return false;
 for(int n=1;n<=children;n++){auto*child=findEditorNativeSource(o.act,o.sourceSlot+n);if(!child)return false;if(child->name=="Platform"){if(editorNativeInt(*child,"type")!=15||editorNativeInt(*child,"childCount"))return false;}else if(child->name!="Ring"&&child->name!="Spring"&&child->name!="ItemBox"&&child->name!="Spikes")return false;}
 return true;
}
static const std::vector<int>&nativePlatformChoices(const char*folder){
 struct Cache{std::string folder;std::vector<int>choices;};static std::vector<Cache>cache;
 for(auto&c:cache)if(c.folder==folder)return c.choices;
 for(int act=0;act<ACTS;act++)if(!strcmp(nativePlatformBankForAct(act),folder)&&!strstr(acts[act].label,"Encore"))loadEditorNativeObjects(act);
 std::vector<int>choices;for(int n=0;n<(int)editorNativeObjects.size();n++){auto&o=editorNativeObjects[n];if(o.name!="Platform"||strcmp(nativePlatformBankForAct(o.act),folder)||strstr(acts[o.act].label,"Encore")||!nativePlatformSourceSafe(o))continue;bool duplicate=false;
 for(int index:choices){auto&old=editorNativeObjects[index];if(!editorNativeSame(o,old))continue;bool same=true;for(int k=1;k<=editorNativeInt(o,"childCount");k++){auto*a=findEditorNativeSource(o.act,o.sourceSlot+k),*b=findEditorNativeSource(old.act,old.sourceSlot+k);if(!a||!b||!editorNativeSame(*a,*b)||a->x-o.x!=b->x-old.x||a->y-o.y!=b->y-old.y){same=false;break;}}if(same){duplicate=true;break;}}
 if(!duplicate)choices.push_back(n);
 }std::stable_sort(choices.begin(),choices.end(),[&](int a,int b){auto&l=editorNativeObjects[a];auto&r=editorNativeObjects[b];for(auto*field:{"frameID","type","collision","childCount","speed","hasTension","direction","angle"}){int x=editorNativeInt(l,field),y=editorNativeInt(r,field);if(x!=y)return x<y;}return false;});cache.push_back({folder,std::move(choices)});return cache.back().choices;
}
extern "C" __declspec(dllexport) int Desktop_NativePlatformCount(const char*folder){return nativePlatformChoices(folder).size();}
extern "C" __declspec(dllexport) int Desktop_NativePlatformInfo(const char*folder,int variant,int*out){
 const auto&choices=nativePlatformChoices(folder);if(variant<0||variant>=(int)choices.size()||!out)return 0;auto&o=editorNativeObjects[choices[variant]];out[0]=o.act;out[1]=o.sourceSlot;out[2]=o.x;out[3]=o.y;
 const char*fields[]={"type","frameID","collision","speed","angle","childCount","hasTension"};for(int n=0;n<7;n++)out[4+n]=editorNativeInt(o,fields[n]);
 out[11]=out[12]=0;for(auto&v:o.vars)if(editorHash(v.hash.data(),"amplitude")&&v.bytes.size()==8){memcpy(&out[11],v.bytes.data(),8);break;}return 1;
}
extern "C" __declspec(dllexport) int Desktop_NativeOrbitRingInfo(int*out){
 loadEditorNativeObjects(5);for(auto&o:editorNativeObjects){if(o.act!=5||o.name!="Platform"||editorNativeInt(o,"type")!=3||editorNativeInt(o,"collision")!=4||editorNativeInt(o,"childCount")!=1)continue;auto*child=findEditorNativeSource(5,o.sourceSlot+1);if(!child||child->name!="Ring")continue;out[0]=o.act;out[1]=o.sourceSlot;out[2]=o.x;out[3]=o.y;out[4]=child->x;out[5]=child->y;return 1;}return 0;
}
extern "C" __declspec(dllexport) void Desktop_TestEggTVArt(){
 if(!getenv("DESKTOP_MANIA_TEST")||!loadAct(5))return;loadEditorNativeObjects(5);const EditorNativeObject*o=nullptr;for(auto&item:editorNativeObjects)if(item.act==5&&item.name=="EggTV"){o=&item;break;}if(!o)return;int size[2]={96<<16,96<<16};for(auto&v:o->vars)if(editorHash(v.hash.data(),"size")&&v.bytes.size()==8)memcpy(size,v.bytes.data(),8);
 int w=std::min(1024,(size[0]>>16)+96),h=std::min(1024,(size[1]>>16)+96),left=(o->x>>16)-w/2,top=(o->y>>16)-h/2;auto layers=readScene(acts[5]);auto&bank=*acts[5].bank;FILE*f=fopen("egg-tv-stage-art.ppm","wb");if(!f)return;fprintf(f,"P6\n%d %d\n255\n",w,h);
 for(int y=top;y<top+h;y++)for(int x=left;x<left+w;x++){uint16 c=0x2104;for(auto&layer:layers){uint16 tile=sourceTile(&layer,x>>4,y>>4);if(tile==65535)continue;int px=tile&1024?15-(x&15):x&15,py=tile&2048?15-(y&15):y&15,index=bank.pixels[(tile&1023)*256+py*16+px];if(index)c=bank.palette[index];}uint8 rgb[3]={(uint8)((c>>11)*255/31),(uint8)(((c>>5)&63)*255/63),(uint8)((c&31)*255/31)};fwrite(rgb,1,3,f);}fclose(f);
}
