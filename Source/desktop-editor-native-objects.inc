extern "C" void Desktop_MarkEntityGeneration(int);
// Read authored object parameters from the user's retail scenes. No encoded
// replacement layouts or default approximations are needed for object variants.
struct EditorNativeVar{std::array<uint32,4>hash;int type;std::vector<uint8>bytes;};
struct EditorNativeObject{std::string name;int act,sourceSlot,x,y;std::vector<EditorNativeVar>vars;};
static std::vector<EditorNativeObject>editorNativeObjects;
static bool editorNativeLoaded[ACTS];
static int editorNativeSceneHeight[ACTS];
static void loadEditorNativeObjects(int act){
 if(act<0||act>=ACTS||editorNativeLoaded[act])return;editorNativeLoaded[act]=true;
 auto&a=acts[act];char path[160];snprintf(path,sizeof(path),"Data/Stages/%s/Scene%s.bin",a.folder,a.scene);FileInfo f;InitFileInfo(&f);if(!LoadFile(&f,path,FMODE_RB))return;
 if(ReadInt32(&f,false)!=RSDK_SIGNATURE_SCN){CloseFile(&f);return;}
 Seek_Cur(&f,16);char text[256];ReadString(&f,text);ReadInt8(&f);int layers=ReadInt8(&f);
 for(int l=0;l<layers;l++){ReadInt8(&f);ReadString(&f,text);Seek_Cur(&f,2);ReadInt16(&f);int height=(uint16)ReadInt16(&f);if(strstr(text,"FG"))editorNativeSceneHeight[act]=std::max(editorNativeSceneHeight[act],height*16);Seek_Cur(&f,4);int bands=(uint16)ReadInt16(&f);Seek_Cur(&f,bands*6);for(int b=0;b<2;b++){uint32 length=ReadInt32(&f,false);Seek_Cur(&f,length);}}
 const int sizes[]={1,2,4,1,2,4,4,4,0,8,4,4};int objects=ReadInt8(&f);
 for(int o=0;o<objects;o++){
  uint32 hash[4];ReadBytes(&f,hash,16);std::string name;
  for(int k=0;k<objectClassCount;k++)if(!memcmp(hash,objectClassList[k].hash,16)){if(objectClassList[k].name)name=objectClassList[k].name;break;}
  int count=ReadInt8(&f);std::vector<EditorNativeVar>vars;
  for(int v=1;v<count;v++){EditorNativeVar var;ReadBytes(&f,var.hash.data(),16);var.type=ReadInt8(&f);if(var.type>=12){CloseFile(&f);return;}vars.push_back(var);}
  int entities=(uint16)ReadInt16(&f);
  for(int e=0;e<entities;e++){
   EditorNativeObject item;item.name=name;item.act=act;item.sourceSlot=(uint16)ReadInt16(&f);item.x=(int32)ReadInt32(&f,false);item.y=(int32)ReadInt32(&f,false);item.vars=vars;int filter=255;
   for(auto&v:item.vars){int size=v.type==8?(uint16)ReadInt16(&f)*2:sizes[v.type];v.bytes.resize(size);if(size)ReadBytes(&f,v.bytes.data(),size);if(editorHash(v.hash.data(),"filter")&&size)filter=v.bytes[0];}
   if(!name.empty()&&(filter&1))editorNativeObjects.push_back(std::move(item));
  }
 }CloseFile(&f);
}
static int editorNativeInt(const EditorNativeObject&o,const char*field){int result=0;for(auto&v:o.vars)if(editorHash(v.hash.data(),field)){memcpy(&result,v.bytes.data(),std::min(size_t(4),v.bytes.size()));break;}return result;}
static std::vector<int>editorChemicalPeers(const EditorNativeObject&source){std::vector<int>result;for(int n=0;n<(int)editorNativeObjects.size();n++){auto&o=editorNativeObjects[n];if(o.name!=source.name||o.act!=source.act||o.x!=source.x||o.y!=source.y)continue;if(editorNativeInt(o,"type")!=editorNativeInt(source,"type")||editorNativeInt(o,"direction")!=editorNativeInt(source,"direction"))continue;int a=editorNativeInt(o,"interval"),b=editorNativeInt(source,"interval");if((a?a:128)!=(b?b:128))continue;result.push_back(n);}std::stable_sort(result.begin(),result.end(),[](int a,int b){return editorNativeInt(editorNativeObjects[a],"intervalOffset")<editorNativeInt(editorNativeObjects[b],"intervalOffset");});return result;}
static bool editorNativeSame(const EditorNativeObject&a,const EditorNativeObject&b){
 if(a.name!=b.name||a.vars.size()!=b.vars.size())return false;
 if(a.name=="ChemicalBall"){auto left=editorChemicalPeers(a),right=editorChemicalPeers(b);if(left.size()!=right.size())return false;for(size_t i=0;i<left.size();i++)if(editorNativeInt(editorNativeObjects[left[i]],"intervalOffset")!=editorNativeInt(editorNativeObjects[right[i]],"intervalOffset"))return false;}
 for(size_t i=0;i<a.vars.size();i++){auto&x=a.vars[i];auto&y=b.vars[i];if(x.hash!=y.hash||x.type!=y.type)return false;
  if(editorHash(x.hash.data(),"filter"))continue;
  // ChemicalBall's master property is unused. Zero interval means the native
  // default of 128, so those records do not create duplicate menu variants.
  if(a.name=="ChemicalBall"&&editorHash(x.hash.data(),"master"))continue;
  if(a.name=="ChemicalBall"&&editorHash(x.hash.data(),"interval")){int left=0,right=0;memcpy(&left,x.bytes.data(),std::min(size_t(4),x.bytes.size()));memcpy(&right,y.bytes.data(),std::min(size_t(4),y.bytes.size()));if((left?left:128)==(right?right:128))continue;}
  if(x.bytes!=y.bytes)return false;
 }
 return true;
}
static const std::vector<int>&editorNativeChoices(const char*name){
 struct Cached{std::string name;std::vector<int>choices;};static std::vector<Cached>cache;
 bool ghz=!strncmp(name,"GHZ:",4)||!strcmp(name,"ZipLine"),spz=!strncmp(name,"SPZ1:",5)||!strncmp(name,"SPZ2:",5);int first=spz?(!strncmp(name,"SPZ2:",5)?5:4):ghz?0:2,last=first==5?5:spz?4:ghz?1:3;bool path=!strcmp(name,"SPZ1:PathPlatform");const char*colon=strchr(name,':'),*kind=path?"PlatformControl":colon?colon+1:name;for(int act=first;act<=last;act++)loadEditorNativeObjects(act);for(auto&item:cache)if(item.name==name)return item.choices;std::vector<int>choices;
 for(int n=0;n<(int)editorNativeObjects.size();n++)if(editorNativeObjects[n].act>=first&&editorNativeObjects[n].act<=last&&editorNativeObjects[n].name==kind){
  if(spz&&kind==std::string("Platform")){int type=editorNativeInt(editorNativeObjects[n],"type");if(type==5||type==11||editorNativeInt(editorNativeObjects[n],"collision")==2||editorNativeInt(editorNativeObjects[n],"childCount")>0&&first!=5)continue;}
  if(!strcmp(name,"SPZ2:PathInverter")&&editorNativeInt(editorNativeObjects[n],"type")!=0)continue;
  if(!strcmp(name,"SPZ2:PimPom")&&(editorNativeInt(editorNativeObjects[n],"moveType")==4||editorNativeInt(editorNativeObjects[n],"numChildren")>0))continue;
  if(!strcmp(name,"ChemicalBall")){auto peers=editorChemicalPeers(editorNativeObjects[n]);if(peers.empty()||peers.front()!=n)continue;}
  if(!strcmp(name,"TippingPlatform")){bool linked=false;for(auto&v:editorNativeObjects[n].vars)if(editorHash(v.hash.data(),"bossID")){int id=0;memcpy(&id,v.bytes.data(),std::min(size_t(4),v.bytes.size()));linked=id==1||id==2;}if(linked)continue;}
  bool duplicate=false;for(int i:choices)if(!path&&editorNativeSame(editorNativeObjects[n],editorNativeObjects[i])){duplicate=true;break;}if(!duplicate)choices.push_back(n);
 }
 // Artwork first, then behavior. Mirrored/direction variants remain beside
 // their matching appearance rather than following scene traversal order.
 std::stable_sort(choices.begin(),choices.end(),[&](int a,int b){auto&l=editorNativeObjects[a];auto&r=editorNativeObjects[b];for(auto*field:{"aniID","frameID","type","color","silhouette","moveType","speed","height","length","direction","angle"}){int x=editorNativeInt(l,field),y=editorNativeInt(r,field);if(x!=y)return x<y;}return false;});
 cache.push_back({name,std::move(choices)});return cache.back().choices;
}
extern "C" __declspec(dllexport) int Desktop_EditorNativeObjectCount(const char*name){return name?editorNativeChoices(name).size():0;}
extern "C" __declspec(dllexport) int Desktop_EditorNativeObjectInfo(const char*name,int variant,int*out){
 const auto&choices=editorNativeChoices(name);if(variant<0||variant>=(int)choices.size()||!out)return 0;auto&o=editorNativeObjects[choices[variant]];out[0]=o.act;out[1]=o.sourceSlot;out[2]=o.x;out[3]=o.y;return 1;
}
extern "C" __declspec(dllexport) int Desktop_EditorNativeObjectValue(const char*name,int variant,const char*field,int*out){
 const auto&choices=editorNativeChoices(name);if(variant<0||variant>=(int)choices.size()||!out)return 0;
 for(auto&v:editorNativeObjects[choices[variant]].vars)if(editorHash(v.hash.data(),field)&&v.bytes.size()<=8){out[0]=out[1]=0;memcpy(out,v.bytes.data(),v.bytes.size());return 1;}return 0;
}
static int createEditorNativeSource(const EditorNativeObject&source,int classID,int slot,int x,int y){
 if(classID<=0||classID>=sceneInfo.classCount||slot<TEMPENTITY_START||slot>=ENTITY_COUNT||objectEntityList[slot].classID)return -1;
 auto&cls=objectClassList[stageObjectIDs[classID]];
 if(!cls.name||source.name!=cls.name||cls.entityClassSize>(int)sizeof(EntityBase))return -1;
 EditableVarInfo*savedVars=editableVarList;int savedCount=editableVarCount;std::vector<EditableVarInfo>vars(EDITABLEVAR_COUNT);editableVarList=vars.data();editableVarCount=0;
 SetEditableVar(VAR_UINT8,"filter",classID,offsetof(Entity,filter));if(cls.serialize)cls.serialize();int count=editableVarCount;editableVarList=savedVars;editableVarCount=savedCount;
 Desktop_MarkEntityGeneration(slot);Entity*entity=&objectEntityList[slot];memset(entity,0,cls.entityClassSize);entity->position={x,y};entity->interaction=true;entity->classID=classID;
 for(auto&value:source.vars)if(value.type!=8)for(int n=0;n<count;n++)if(!memcmp(value.hash.data(),vars[n].hash,16)){
  int offset=vars[n].offset;if(offset>=(int)sizeof(Entity)&&offset+(int)value.bytes.size()<=cls.entityClassSize||offset==(int)offsetof(Entity,direction)||offset==(int)offsetof(Entity,angle)||offset==(int)offsetof(Entity,filter))memcpy((uint8*)entity+offset,value.bytes.data(),value.bytes.size());break;
 }
 entity->filter=1;Entity*saved=sceneInfo.entity;int savedSlot=sceneInfo.entitySlot;sceneInfo.entity=entity;sceneInfo.entitySlot=slot;
 char savedFolder[sizeof(sceneInfo.listData[sceneInfo.listPos].folder)];memcpy(savedFolder,sceneInfo.listData[sceneInfo.listPos].folder,sizeof(savedFolder));snprintf(sceneInfo.listData[sceneInfo.listPos].folder,sizeof(savedFolder),"%s",acts[source.act].folder);
 if(cls.create)cls.create(nullptr);entity->classID=classID;
 memcpy(sceneInfo.listData[sceneInfo.listPos].folder,savedFolder,sizeof(savedFolder));sceneInfo.entity=saved;sceneInfo.entitySlot=savedSlot;return slot;
}
extern "C" __declspec(dllexport) int Desktop_EditorNativeObjectCreate(const char*name,int variant,int classID,int slot,int x,int y){
 const auto&choices=editorNativeChoices(name);if(variant<0||variant>=(int)choices.size())return -1;return createEditorNativeSource(editorNativeObjects[choices[variant]],classID,slot,x,y);
}
static const EditorNativeObject*findEditorNativeSource(int act,int sourceSlot){loadEditorNativeObjects(act);for(auto&o:editorNativeObjects)if(o.act==act&&o.sourceSlot==sourceSlot)return &o;return nullptr;}
extern "C" __declspec(dllexport) const char*Desktop_EditorNativeSourceInfo(int act,int sourceSlot,int*out){auto*o=findEditorNativeSource(act,sourceSlot);if(!o)return nullptr;if(out){out[0]=o->x;out[1]=o->y;}return o->name.c_str();}
extern "C" __declspec(dllexport) int Desktop_EditorNativeSourceCreate(int act,int sourceSlot,int classID,int slot,int x,int y){auto*o=findEditorNativeSource(act,sourceSlot);return o?createEditorNativeSource(*o,classID,slot,x,y):-1;}
extern "C" __declspec(dllexport) int Desktop_EditorNativeRegions(int*out,int capacity){int n=0;for(auto&f:world.features)if(f.owner&&f.type==5&&n<capacity){int*p=out+n++*8;p[0]=f.owner;p[1]=f.act;p[2]=f.a;p[3]=f.x;p[4]=f.y;p[5]=f.b;p[6]=f.c;p[7]=f.d;}return n;}

extern "C" __declspec(dllexport) int Desktop_EditorChemicalBallGroup(int variant,int*out,int capacity){const auto&choices=editorNativeChoices("ChemicalBall");if(variant<0||variant>=(int)choices.size())return 0;auto peers=editorChemicalPeers(editorNativeObjects[choices[variant]]);if((int)peers.size()>capacity)return 0;for(int n=0;n<(int)peers.size();n++)out[n]=editorNativeInt(editorNativeObjects[peers[n]],"intervalOffset");return peers.size();}
