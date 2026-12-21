#define NATIVE_PLATFORM_ZONES 17
#define NATIVE_PLATFORM_VARIANTS 255
typedef struct{int source,frame,collision,info[13],frozen;}NativePlatformVariant;
typedef struct{const char*folder,*label;uint16 frames;int count,index;NativePlatformVariant variants[NATIVE_PLATFORM_VARIANTS];}NativePlatformZone;
static NativePlatformZone nativePlatformZones[]={
 {"GHZ","Green Hill - Platforms"},{"CPZ","Chemical Plant - Platforms"},{"SPZ1","Studiopolis Act 1 - Platforms"},{"SPZ2","Studiopolis Act 2 - Platforms"},
 {"FBZ","Flying Battery - Platforms"},{"PSZ1","Press Garden Act 1 - Platforms"},{"PSZ2","Press Garden Act 2 - Platforms"},{"SSZ1","Stardust Speedway Act 1 - Platforms"},{"SSZ2","Stardust Speedway Act 2 - Platforms"},
 {"HCZ","Hydrocity - Platforms"},{"MSZ","Mirage Saloon - Platforms"},{"OOZ","Oil Ocean - Platforms"},{"LRZ1","Lava Reef Act 1 - Platforms"},{"LRZ2","Lava Reef Act 2 - Platforms"},{"MMZ","Metallic Madness - Platforms"},{"TMZ1","Titanic Monarch - Platforms"},{"AIZ","Angel Island - Platforms"}
};
static uint8 nativePlatformDebugZone[DEBUGMODE_OBJECT_COUNT],nativePlatformSlotZone[ENTITY_COUNT],nativePlatformOrbit[ENTITY_COUNT];
static uint32 nativePlatformEpoch[ENTITY_COUNT];
static int nativePlatformOverflow;
static PlatformStyle miscOriginalStyles[192];static int miscOriginalStyleCount,miscDuplicatesRemoved;
static int(*nativePlatformInfo)(const char*,int,int*);
static uint16 nativePlatformDebugKind[DEBUGMODE_OBJECT_COUNT];static char nativePlatformEntryNames[DEBUGMODE_OBJECT_COUNT][96];
static int nativePlatformKind(int zone,int v){NativePlatformVariant*p=&nativePlatformZones[zone].variants[v];if(zone==0&&p->info[4]==PLATFORM_FIXED)for(int n=0;n<nativePlatformZones[zone].count;n++){NativePlatformVariant*q=&nativePlatformZones[zone].variants[n];if(q->frame==p->frame&&q->info[4]==PLATFORM_PUSH)return p->frame*32+PLATFORM_PUSH;}return p->frame*32+(p->info[4]==PLATFORM_PUSH?PLATFORM_PUSH:p->info[4]==PLATFORM_DIPROCK?PLATFORM_DIPROCK:p->info[4]==PLATFORM_SWING||p->info[4]==PLATFORM_SWING_REACT?PLATFORM_SWING:0);}

static int nativePlatformSelection(int zone,int kind,int local){int at=0;for(int n=0;n<nativePlatformZones[zone].count;n++)if(nativePlatformKind(zone,n)==kind&&at++==local)return n;return -1;}
static int nativePlatformSelectionCount(int zone,int kind){int n=0;for(int v=0;v<nativePlatformZones[zone].count;v++)n+=nativePlatformKind(zone,v)==kind;return n;}

// Distance labels describe only visually matching movement variants. Native
// swing Y is a visible chain length, not pixels of travel. Falling amplitudes
// are reset bounds, not a limited travel range, so neither receives a label.
static char nativePlatformTravelLabels[NATIVE_PLATFORM_ZONES][NATIVE_PLATFORM_VARIANTS][32];
static int nativePlatformTravelPeer(NativePlatformVariant*a,NativePlatformVariant*b){
 int type=a->info[4];if(type!=PLATFORM_LINEAR&&type!=PLATFORM_TRACK&&type!=PLATFORM_TRACK_REACT&&type!=PLATFORM_CIRCULAR&&type!=PLATFORM_SWING&&type!=PLATFORM_SWING_REACT)return 0;
 if(a->frame!=b->frame||a->collision!=b->collision||type!=b->info[4]||a->info[9]!=b->info[9]||a->info[10]!=b->info[10])return 0;
 if(type==PLATFORM_SWING||type==PLATFORM_SWING_REACT)return a->info[12]==b->info[12];
 return (!!a->info[11]==!!b->info[11])&&(!!a->info[12]==!!b->info[12]);
}
static long long nativePlatformTravel(NativePlatformVariant*v){long long x=v->info[11]>>16,y=v->info[12]>>16;return v->info[4]==PLATFORM_SWING||v->info[4]==PLATFORM_SWING_REACT?x*x:x*x+y*y;}
static void nativePlatformTravelLabelsBuild(int zone){
 NativePlatformZone*z=&nativePlatformZones[zone];for(int n=0;n<z->count;n++){NativePlatformVariant*v=&z->variants[n];long long values[NATIVE_PLATFORM_VARIANTS],own=nativePlatformTravel(v);int count=0,rank=0;
  for(int k=0;k<z->count;k++)if(nativePlatformTravelPeer(v,&z->variants[k])){long long distance=nativePlatformTravel(&z->variants[k]);int seen=0;for(int j=0;j<count;j++)seen|=values[j]==distance;if(!seen)values[count++]=distance;}
  if(count<2)continue;for(int j=0;j<count;j++)rank+=values[j]<own;
  if(count<=3)snprintf(nativePlatformTravelLabels[zone][n],32," - %s",rank==0?"Short":rank==count-1?"Long":"Medium");
  else if(v->info[4]==PLATFORM_SWING||v->info[4]==PLATFORM_SWING_REACT)snprintf(nativePlatformTravelLabels[zone][n],32," - %d deg arc",abs(v->info[11]>>16)*720/256);
  else {double span=sqrt((double)own)*(v->info[4]==PLATFORM_LINEAR||v->info[4]==PLATFORM_CIRCULAR?2:1);snprintf(nativePlatformTravelLabels[zone][n],32," - %.0f px travel",span);}
 }
}

static void nativePlatformPreview(void),nativePlatformSpawn(void);
static int nativePlatformLive(Entity*e){if(!e||!ready||!cpzOwns(e))return 0;int s=RSDK.GetEntitySlot(e);return nativePlatformSlotZone[s]&&nativePlatformEpoch[s]==spzCurrentEpoch(s);}
static int nativePlatformOrbitRoot(Entity*e){return nativePlatformLive(e)&&nativePlatformOrbit[RSDK.GetEntitySlot(e)];}
static int nativePlatformFrames(Entity*e){return nativePlatformLive(e)?nativePlatformZones[nativePlatformSlotZone[RSDK.GetEntitySlot(e)]-1].frames:-1;}
static int nativePlatformClack(Entity*e){if(!nativePlatformLive(e))return -1;const char*f=nativePlatformZones[nativePlatformSlotZone[RSDK.GetEntitySlot(e)]-1].folder;return !strcmp(f,"FBZ")||!strcmp(f,"HCZ");}
static const char*nativePlatformFolderFor(Entity*e){if(!e||!Platform||(e->classID!=Platform->classID&&e->classID!=DebugMode->classID))return NULL;if(e->classID==DebugMode->classID){int z=nativePlatformDebugZone[DebugMode->itemID];return z?nativePlatformZones[z-1].folder:NULL;}return nativePlatformLive(e)?nativePlatformZones[nativePlatformSlotZone[RSDK.GetEntitySlot(e)]-1].folder:NULL;}
static void nativePlatformRemember(int slot,int zone,int root,int orbit){cpzNativeClasses[slot]=RSDK_GET_ENTITY_GEN(slot)->classID;nativePresetKind[slot]=0;cpzNativeVariants[slot]=0;spzRemember(slot);nativePlatformSlotZone[slot]=zone+1;nativePlatformEpoch[slot]=spzCurrentEpoch(slot);nativePlatformOrbit[slot]=orbit;if(root!=slot)spzChildRoot[slot]=root+1;}
static int nativePlatformGroupCreate(int zone,int act,int source,int x,int y,int count,int anchorX,int anchorY,int orbit){
 static int(*create)(int,int,int,int,int,int);static const char*(*info)(int,int,int*);if(!create){HMODULE m=GetModuleHandle(NULL);create=(void*)GetProcAddress(m,"Desktop_EditorNativeSourceCreate");info=(void*)GetProcAddress(m,"Desktop_EditorNativeSourceInfo");}if(!create||!info||count<1||count>17)return -1;
 int live=0,base=-1,empty=0;for(int s=TEMPENTITY_START;s<ENTITY_COUNT;s++){if(RSDK_GET_ENTITY_GEN(s)->classID){live++;empty=0;}else empty++;if(base<0&&empty==count)base=s-count+1;}if(base<0||live+count>DESKTOP_SPAWN_LIMIT)return -1;
 int dx=fixed(x)-anchorX,dy=fixed(y)-anchorY,ok=1;uint16 old=Platform->aniFrames;Platform->aniFrames=nativePlatformZones[zone].frames;
 for(int n=1;n<=count;n++){int offset=n%count,pos[2],slot=base+offset;const char*name=info(act,source+offset,pos);int cls=!offset?Platform->classID:name&&!strcmp(name,"Ring")?Ring->classID:name&&!strcmp(name,"Spring")?Spring->classID:name&&!strcmp(name,"ItemBox")?ItemBox->classID:name&&!strcmp(name,"Spikes")?Spikes->classID:name&&!strcmp(name,"Platform")?Platform->classID:0;spzPresetCreated(slot);if(!cls||create(act,source+offset,cls,slot,pos[0]+dx,pos[1]+dy)<0){ok=0;break;}nativePlatformRemember(slot,zone,base,orbit&&!offset);}
 Platform->aniFrames=old;if(!ok){for(int s=base;s<base+count;s++){destroyEntity(RSDK_GET_ENTITY_GEN(s));cpzNativeClasses[s]=0;spzPresetCreated(s);}return -1;}if(count>1){spzPathBase[base]=base;spzPathSize[base]=count;}return base;
}
int Desktop_NativePlatformUpdate(void*value){Entity*e=value;if(!nativePlatformLive(e)||!nativePlatformOrbit[RSDK.GetEntitySlot(e)])return 0;int slot=RSDK.GetEntitySlot(e),base=spzPathBase[slot],count=spzPathSize[slot];for(int n=base;n<base+count;n++)if(n!=slot&&spzLiveSlot(n)&&RSDK_GET_ENTITY_GEN(n)->classID==Ring->classID)return 0;desktopLevelObjectDelete(e);destroyEntity(e);return 1;}
static int nativePlatformCreate(int zone,int variant,int x,int y){
 if(zone<0||zone>=NATIVE_PLATFORM_ZONES||variant<0||variant>=nativePlatformZones[zone].count||!desktopSpawnAllowed())return -1;NativePlatformZone*z=&nativePlatformZones[zone];NativePlatformVariant*v=&z->variants[variant];
 if(v->source>=0){int slot=nativePlatformGroupCreate(zone,v->info[0],v->info[1],x,y,v->info[9]+1,v->info[2],v->info[3],0);if(slot>=0&&v->frozen){EntityPlatform*p=RSDK_GET_ENTITY(slot,Platform);p->state=StateMachine_None;p->velocity=(Vector2){0,0};if(p->type!=PLATFORM_SWING&&p->type!=PLATFORM_SWING_REACT)p->type=PLATFORM_FIXED;}return slot;}
 return -1;
}
static void nativePlatformSpawn(void){Entity*e=SceneInfo->entity;int zone=nativePlatformDebugZone[DebugMode->itemID]-1;nativePlatformCreate(zone,nativePlatformSelection(zone,nativePlatformDebugKind[DebugMode->itemID],DebugMode->itemType),e->position.x>>16,e->position.y>>16);}
static void nativePlatformPreview(void){
 Entity*preview=SceneInfo->entity;int zone=nativePlatformDebugZone[DebugMode->itemID]-1;if(zone<0)return;NativePlatformZone*z=&nativePlatformZones[zone];DebugMode->itemTypeCount=nativePlatformSelectionCount(zone,nativePlatformDebugKind[DebugMode->itemID]);int selected=nativePlatformSelection(zone,nativePlatformDebugKind[DebugMode->itemID],DebugMode->itemType%MAX(1,DebugMode->itemTypeCount));if(selected<0)return;NativePlatformVariant*v=&z->variants[selected];EntityPlatform p={0};p.classID=DebugMode->classID;p.position=preview->position;p.frameID=v->frame;p.collision=v->collision==PLATFORM_C_TILED||v->collision==PLATFORM_C_NONE?PLATFORM_C_PLATFORM:v->collision;
 if(v->source>=0){p.type=v->info[4];p.speed=v->info[7];p.angle=v->info[8];p.hasTension=v->info[10];p.amplitude=(Vector2){v->info[11],v->info[12]};}uint16 old=Platform->aniFrames;Platform->aniFrames=z->frames;SceneInfo->entity=(Entity*)&p;Platform_Create(NULL);if(v->frozen)p.state=StateMachine_None;DebugMode->animator=p.animator;Platform_Draw();SceneInfo->entity=preview;Platform->aniFrames=old;
}
static void nativeOrbitRingPreview(void){DebugMode->itemTypeCount=2;Ring_DebugDraw();}
static void nativeOrbitRingSpawn(void){
 if(!DebugMode->itemType){Ring_DebugSpawn();return;}int(*info)(int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_NativeOrbitRingInfo"),d[6];Entity*e=SceneInfo->entity;if(info&&info(d))nativePlatformGroupCreate(3,d[0],d[1],e->position.x>>16,e->position.y>>16,2,d[4],d[5],1);
}
static int nativePlatformLabel(int index,int variant,char*out,size_t size){
 if(index<0||index>=DebugMode->itemCount)return 0;if(DebugMode->spawn[index]==nativeOrbitRingSpawn){snprintf(out,size,variant?"Ring (circular movement)":"Ring");return 1;}int zone=nativePlatformDebugZone[index]-1;if(zone<0)return 0;NativePlatformZone*z=&nativePlatformZones[zone];if(!z->count)return 0;int selected=nativePlatformSelection(zone,nativePlatformDebugKind[index],variant%MAX(1,nativePlatformSelectionCount(zone,nativePlatformDebugKind[index])));if(selected<0)return 0;NativePlatformVariant*v=&z->variants[selected];
 int type=v->info[4],ax=abs(v->info[11]>>16),ay=abs(v->info[12]>>16);
 const char*types[]={"Platform (static)","Falling platform","Platform","Platform (circular)","Swinging platform","Path platform","Pushable rock","Platform","Reactive platform","Hover platform","Sliding door","Reactive path platform","Swinging platform (on contact)","Reactive platform","Clacker platform","Platform","Dipping rock"};
 const char*action=type==PLATFORM_LINEAR||type==PLATFORM_TRACK||type==PLATFORM_TRACK_REACT?(ax&&!ay?"Platform (left / right)":ay&&!ax?"Platform (up / down)":"Platform (diagonal)"):type>=0&&type<17?types[type]:"Moving platform";
 if(v->frozen)action=type==PLATFORM_SWING||type==PLATFORM_SWING_REACT?"Swinging platform (static)":"Platform (static)";
 if(nativePlatformKind(zone,selected)%32==PLATFORM_PUSH&&(v->frozen||type==PLATFORM_FIXED))action="Static rock";
 const char*zoneName=zone==0?"Green Hill":zone==1?"Chemical Plant":"Studiopolis";int act=zone==0?v->info[0]+1:zone==1?v->info[0]-1:zone-1;
 snprintf(out,size,"%s Act %d - %s%s%s",zoneName,act,action,v->info[9]?" (attached item)":"",v->frozen?"":nativePlatformTravelLabels[zone][selected]);return 1;
}
static int nativePlatformMenu(HMENU menu,int index){
 int zone=nativePlatformDebugZone[index]-1;if(DebugMode->spawn[index]==nativeOrbitRingSpawn){HMENU sub=CreatePopupMenu();AppendMenuA(sub,MF_STRING,59000,"Ring");AppendMenuA(sub,MF_STRING,59001,"Ring (circular movement)");AppendMenuA(menu,MF_POPUP,(UINT_PTR)sub,"Ring");return 1;}if(zone<0)return 0;NativePlatformZone*z=&nativePlatformZones[zone];HMENU sub=CreatePopupMenu();for(int v=0;v<nativePlatformSelectionCount(zone,nativePlatformDebugKind[index]);v++){char text[160];nativePlatformLabel(index,v,text,sizeof(text));AppendMenuA(sub,MF_STRING,50000+zone*256+nativePlatformSelection(zone,nativePlatformDebugKind[index],v),text);}AppendMenuA(menu,MF_POPUP,(UINT_PTR)sub,extraItemNames[index]);return 1;
}
static int nativePlatformCommand(int command,int x,int y){if(command==59000||command==59001){for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->spawn[n]==nativeOrbitRingSpawn){spawnVariant(n,command-59000,x,y);break;}return 1;}int code=command-50000;if(code<0||code>=NATIVE_PLATFORM_ZONES*256)return 0;nativePlatformCreate(code/256,code%256,x,y);return 1;}

static void nativePlatformsRegister(void){
 HMODULE m=GetModuleHandle(NULL);int(*count)(const char*)=(void*)GetProcAddress(m,"Desktop_NativePlatformCount");nativePlatformInfo=(void*)GetProcAddress(m,"Desktop_NativePlatformInfo");
 for(int zone=0;zone<NATIVE_PLATFORM_ZONES;zone++){NativePlatformZone*z=&nativePlatformZones[zone];char path[80];snprintf(path,sizeof(path),"%s/Platform.bin",z->folder);z->frames=RSDK.LoadSpriteAnimation(path,SCOPE_STAGE);Animator a={0};RSDK.SetSpriteAnimation(z->frames,0,&a,true,0);if(!a.frames)continue;
 int presets=zone<4&&count?count(z->folder):0;for(int v=0;v<presets;v++){int data[13];if(!nativePlatformInfo||!nativePlatformInfo(z->folder,v,data))continue;if(z->count>=NATIVE_PLATFORM_VARIANTS){nativePlatformOverflow=1;break;}NativePlatformVariant*p=&z->variants[z->count++];p->source=v;p->frame=data[5];p->collision=data[6];memcpy(p->info,data,sizeof(data));}
 // Every audited artwork/script group starts with a static choice. Retain
 // authored fixed variants and freeze native source assemblies where needed.
 int original=z->count;for(int n=0;n<original;n++){int kind=nativePlatformKind(zone,n),has=0;if(kind%32==PLATFORM_PUSH||kind%32==PLATFORM_DIPROCK)continue;for(int v=0;v<z->count;v++)has|=nativePlatformKind(zone,v)==kind&&(z->variants[v].frozen||z->variants[v].info[4]==PLATFORM_FIXED);if(has)continue;if(z->count>=NATIVE_PLATFORM_VARIANTS){nativePlatformOverflow=1;break;}NativePlatformVariant copy=z->variants[n];copy.frozen=1;z->variants[z->count++]=copy;}
 // Keep visually matching variants together, with static first.
 for(int n=1;n<z->count;n++){int at=n;while(at>0){NativePlatformVariant*a=&z->variants[at],*b=&z->variants[at-1];int ka=nativePlatformKind(zone,at),kb=nativePlatformKind(zone,at-1),ra=ka%32==PLATFORM_PUSH?(a->info[4]==PLATFORM_PUSH&&!a->frozen?0:1):ka%32==PLATFORM_SWING?a->frozen:!(a->frozen||a->info[4]==PLATFORM_FIXED),rb=kb%32==PLATFORM_PUSH?(b->info[4]==PLATFORM_PUSH&&!b->frozen?0:1):kb%32==PLATFORM_SWING?b->frozen:!(b->frozen||b->info[4]==PLATFORM_FIXED);if(a->frame>b->frame||a->frame==b->frame&&(ka>kb||ka==kb&&ra>=rb))break;NativePlatformVariant tmp=*a;*a=*b;*b=tmp;at--;}}

 nativePlatformTravelLabelsBuild(zone);
 for(int v=0;v<z->count;v++){int kind=nativePlatformKind(zone,v),seen=0;for(int d=0;d<v;d++)seen|=nativePlatformKind(zone,d)==kind;if(seen)continue;int n=DebugMode->itemCount;DebugMode_AddObject(Platform->classID,nativePlatformPreview,nativePlatformSpawn);if(v==0)z->index=n;nativePlatformDebugZone[n]=zone+1;nativePlatformDebugKind[n]=kind;const char*name=(kind%32)==PLATFORM_PUSH?"Pushable rock":(kind%32)==PLATFORM_DIPROCK?"Dipping rock":(kind%32)==PLATFORM_SWING?"Swinging platform":"Platform";if(kind%32)snprintf(nativePlatformEntryNames[n],sizeof(nativePlatformEntryNames[n]),"%.*s - %s",(int)(strstr(z->label," - ")-z->label),z->label,name);else snprintf(nativePlatformEntryNames[n],sizeof(nativePlatformEntryNames[n]),"%.*s - %s %d",(int)(strstr(z->label," - ")-z->label),z->label,name,z->variants[v].frame+1);extraItemNames[n]=nativePlatformEntryNames[n];}

 if(testMode){char line[180];snprintf(line,sizeof(line),"NATIVE PLATFORM CATALOG zone=%s variants=%d sourcePresets=%d",z->folder,z->count,presets);logLine(line);}
 }
 // A newly audited, dedicated platform automatically replaces its generic copy.
 miscOriginalStyleCount=platformStyleCount;memcpy(miscOriginalStyles,platformStyles,sizeof(platformStyles));int keep=0;for(int n=0;n<platformStyleCount;n++){int duplicate=!strcmp(platformStyles[n].zone,"Chemical Plant");for(int z=0;z<NATIVE_PLATFORM_ZONES;z++)for(int v=0;v<nativePlatformZones[z].count;v++)if(nativePlatformZones[z].frames==platformStyles[n].frames&&nativePlatformZones[z].variants[v].frame==platformStyles[n].frame)duplicate=1;if(!duplicate)platformStyles[keep++]=platformStyles[n];else miscDuplicatesRemoved++;}platformStyleCount=keep;
 legacyPlatformsRegister();
 for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Ring->classID){DebugMode->draw[n]=nativeOrbitRingPreview;DebugMode->spawn[n]=nativeOrbitRingSpawn;}
}

int Desktop_PlatformPushLanding(void*value){return ready&&nativePlatformLive(value)&&((EntityPlatform*)value)->type==PLATFORM_PUSH;}

static int platformArtworkOrder(int index){if(legacyPlatformStyle[index])return platformStyles[legacyPlatformStyle[index]-1].frame;return nativePlatformDebugZone[index]?nativePlatformDebugKind[index]/32:0;}
