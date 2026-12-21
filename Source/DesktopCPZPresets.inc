// Parameter presets are read from both original CPZ scenes at runtime.
typedef struct{const char*name,*label,*path;int cls,count;uint16 frames;int animation,frame,mirrorable;}DesktopCPZPreset;
static DesktopCPZPreset cpzPresets[]={
 {"OneWayDoor","Chemical Plant - One-way door","CPZ/OneWayDoor.bin"},
 {"ChemicalBall","Chemical Plant - Chemical-ball hazard","CPZ/ChemicalBall.bin"},
 {"TubeSpring","Chemical Plant - Tube spring","CPZ/TubeSpring.bin"},
 {"Springboard","Chemical Plant - Springboard","CPZ/Springboard.bin",0,0,0,0,3},
 {"RotatingStair","Chemical Plant - Rotating stair","CPZ/Platform.bin",0,0,0,0,2},
 {"Staircase","Chemical Plant - Collapsing staircase","CPZ/Staircase.bin"},
 {"TippingPlatform","Chemical Plant - Tipping platform","CPZ/Platform.bin",0,0,0,2,6},
 {"Syringe","Chemical Plant - Chemical syringe","CPZ/Syringe.bin"},
 {"CaterkillerJr","Chemical Plant - Caterkiller Jr.","CPZ/CaterkillerJr.bin"},
 {"DNARiser","Chemical Plant - DNA bubble lift","CPZ/DNARiser.bin"},
 {"StickyPlatform","Chemical Plant - Sticky platform","CPZ/StickyPlatform.bin"},
 {"Platform","Chemical Plant - Moving / reactive platform","CPZ/Platform.bin"},
 {"ZipLine","Green Hill - Zip line","GHZ/ZipLine.bin"},
 {"GHZ:Platform","Green Hill - Moving platform","GHZ/Platform.bin"},
 {"SPZ1:Clapperboard","Studiopolis Act 1 - Clapperboard","SPZ1/Clapperboard.bin"},
 {"SPZ1:DirectorChair","Studiopolis Act 1 - Director chair","SPZ1/DirectorChair.bin"},
 {"SPZ1:RockemSockem","Studiopolis Act 1 - Rockem Sockem","SPZ1/RockemSockem.bin"},
 {"SPZ1:SpinSign","Studiopolis Act 1 - Spinning sign","SPZ1/SpinSign.bin"},
 {"SPZ1:FilmProjector","Studiopolis Act 1 - Film projector","SPZ1/FilmProjector.bin"},
 {"SPZ1:ShopWindow","Studiopolis Act 1 - Shop window","SPZ1/ShopWindow.bin"},
 {"SPZ1:Shutterbug","Studiopolis Act 1 - Shutterbug","SPZ1/Shutterbug.bin"},
 {"SPZ1:Tubinaut","Studiopolis Act 1 - Tubinaut","SPZ1/Tubinaut.bin"},
 {"SPZ1:PopcornMachine","Studiopolis Act 1 - Popcorn machine","SPZ1/PopcornMachine.bin"},
 {"SPZ1:TVVan","Studiopolis Act 1 - TV transport","SPZ1/TVVan.bin"},
 {"SPZ1:Platform","Studiopolis Act 1 - Moving platform","SPZ1/Platform.bin"},
 {"SPZ1:PathPlatform","Studiopolis Act 1 - Path platforms","SPZ1/Platform.bin"},
 {"SPZ2:PimPom","Studiopolis Act 2 - Pinball bumper","SPZ2/PimPom.bin"},
 {"SPZ2:Funnel","Studiopolis Act 2 - Funnel","SPZ2/Funnel.bin"},
 {"SPZ2:PathInverter","Studiopolis Act 2 - Path inverter","SPZ2/PathInverter.bin"},
 {"SPZ2:LottoBall","Studiopolis Act 2 - Lottery ball","SPZ2/LottoBall.bin"},
 {"SPZ2:LottoMachine","Studiopolis Act 2 - Lottery machine","SPZ2/LottoMachine.bin"},
 {"SPZ2:FilmReel","Studiopolis Act 2 - Film reel","SPZ2/FilmReel.bin"},
 {"SPZ2:EggTV","Studiopolis Act 2 - Egg TV","SPZ2/EggTV.bin"},
 {"SPZ2:Platform","Studiopolis Act 2 - Act 2 moving platform","SPZ2/Platform.bin"},
};
static int nativePresetForDebug[DEBUGMODE_OBJECT_COUNT],nativePresetKind[ENTITY_COUNT];
static const char*nativePresetClass(DesktopCPZPreset*p){const char*colon=strchr(p->name,':');return !strcmp(p->name,"SPZ1:PathPlatform")?"Platform":colon?colon+1:p->name;}
static uint16 cpzNativeClasses[ENTITY_COUNT];
static uint16 cpzTubeOwner[ENTITY_COUNT];
static int cpzNativeVariants[ENTITY_COUNT];
static uint16 cpzPlatformFrames;
static int(*cpzObjectCount)(const char*),(*cpzObjectValue)(const char*,int,const char*,int*),(*cpzObjectCreate)(const char*,int,int,int,int,int);
static void cpzPresetSpawn(void);
static int spzPresetPreview(DesktopCPZPreset*,int,Entity*);
static void spzPresetTranslate(Entity*,int,int);
static void spzPresetDetach(Entity*);
static void spzPresetCreated(int);
static void spzRemember(int);
static int spzPathCreate(DesktopCPZPreset*,int,int,int);
static int spzPathCountFor(Entity*);
static int spz2PlatformCreate(DesktopCPZPreset*,int,int,int);
static int spz2AfterCreate(DesktopCPZPreset*,int,int);
static int spz2Preview(DesktopCPZPreset*,int,Entity*);
static int spz2Owns(Entity*);
static void spzCableChild(void*,void*);
static void spz2Detach(Entity*);
static void spz2Translate(Entity*,int,int);
static DesktopCPZPreset*cpzPresetFor(int cls){for(int i=0;i<sizeof(cpzPresets)/sizeof(cpzPresets[0]);i++)if(cpzPresets[i].cls==cls)return &cpzPresets[i];return NULL;}
static DesktopCPZPreset*cpzPresetForIndex(int index){DesktopCPZPreset*p=nativePresetForDebug[index]?&cpzPresets[nativePresetForDebug[index]-1]:cpzPresetFor(DebugMode->classIDs[index]);if(p&&!strcmp(p->name,"Platform")&&DebugMode->spawn[index]!=cpzPresetSpawn)return NULL;return p;}
static int cpzPresetValue(DesktopCPZPreset*p,int variant,const char*field,int component){int value[2]={0};return cpzObjectValue&&cpzObjectValue(p->name,variant,field,value)?value[component]:0;}
static int cpzOwns(Entity*e){if(!e)return 0;int slot=RSDK.GetEntitySlot(e);return slot>=0&&slot<ENTITY_COUNT&&RSDK_GET_ENTITY_GEN(slot)==e&&cpzNativeClasses[slot]&&cpzNativeClasses[slot]==e->classID;}
#include "DesktopChemicalBalls.inc"
static int cpzPresetCreate(DesktopCPZPreset*p,int variant,int x,int y){
 if(!p||!p->count||!cpzObjectCreate||!desktopSpawnAllowed())return -1;if(!strcmp(p->name,"SPZ1:PathPlatform"))return spzPathCreate(p,variant%p->count,x,y);if(!strcmp(p->name,"SPZ2:Platform")&&cpzPresetValue(p,variant%p->count,"childCount",0)>0)return spz2PlatformCreate(p,variant%p->count,x,y);int slot=SceneInfo->createSlot;spzPresetCreated(slot);cpzNativeClasses[slot]=p->cls;cpzNativeVariants[slot]=variant%p->count;cpzTubeOwner[slot]=0;cpzAdvancedResetSlot(slot);
 uint16 saved=Platform->aniFrames;Platform->aniFrames=!strcmp(nativePresetClass(p),"Platform")?p->frames:cpzPlatformFrames;nativePresetKind[slot]=p-cpzPresets;
 int facing=desktopPlacementFacing();if(!strcmp(p->name,"StickyPlatform")){x-=(cpzPresetValue(p,variant%p->count,"amplitude",0)>>16)*(facing?-1:1);y-=cpzPresetValue(p,variant%p->count,"amplitude",1)>>16;}
 if(!strcmp(p->name,"ChemicalBall"))y=cpzChemicalPlacementY(x,y);
 if(!strcmp(p->name,"Springboard"))y=springboardFloorY(x,y-springboardBaseOffset());
 static int(*createFacing)(const char*,int,int,int,int,int,int);if(!createFacing)createFacing=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorNativeObjectCreateFacing");int result=createFacing?createFacing(p->name,variant%p->count,p->cls,slot,fixed(x),fixed(y),facing):cpzObjectCreate(p->name,variant%p->count,p->cls,slot,fixed(x),fixed(y));Platform->aniFrames=saved;
 if(result<0)cpzNativeClasses[slot]=0;else{cpzNativeClasses[slot]=p->cls;cpzNativeVariants[slot]=variant%p->count;if(!strcmp(p->name,"ChemicalBall")&&!cpzChemicalInit(RSDK_GET_ENTITY(slot,ChemicalBall),variant%p->count)){destroyEntity(RSDK_GET_ENTITY_GEN(slot));cpzNativeClasses[slot]=0;return -1;}if(!strcmp(p->name,"SPZ1:Shutterbug")){EntityShutterbug*enemy=RSDK_GET_ENTITY(slot,Shutterbug);enemy->direction=enemy->moveDir=facing;}else if(!strcmp(p->name,"SPZ1:Tubinaut"))RSDK_GET_ENTITY_GEN(slot)->direction=facing;
 if(!strncmp(p->name,"SPZ1:",5)||!strncmp(p->name,"SPZ2:",5))spzRemember(slot);if(!strncmp(p->name,"SPZ2:",5)&&!spz2AfterCreate(p,variant,slot)){spzPresetDetach(RSDK_GET_ENTITY_GEN(slot));cpzNativeClasses[slot]=0;destroyEntity(RSDK_GET_ENTITY_GEN(slot));return -1;}if(!strcmp(p->name,"Syringe")||!strcmp(p->name,"TippingPlatform"))cpzAdvancedDirty();}return result;
}
static void cpzPresetSpawn(void){RSDK_THIS(DebugMode);DesktopCPZPreset*p=cpzPresetForIndex(DebugMode->itemID);cpzPresetCreate(p,DebugMode->itemType,self->position.x>>16,self->position.y>>16);}
static int cpzPresetLabel(int index,int variant,char*out,size_t size){
 DesktopCPZPreset*p=cpzPresetForIndex(index);if(!p||!p->count)return 0;variant%=p->count;
 if(!strncmp(p->name,"SPZ1:",5)||!strncmp(p->name,"SPZ2:",5)){const char*kind=nativePresetClass(p);
 if(!strcmp(p->name,"SPZ1:PathPlatform"))snprintf(out,size,"Path platforms (%d platforms, %d path nodes)",cpzPresetValue(p,variant,"childCount",0),cpzPresetValue(p,variant,"nodeCount",0));
 else if(!strcmp(kind,"PimPom")){const char*colors[]={"cyan","purple","green"},*types[]={"single","horizontal","diagonal","vertical"},*moves[]={"fixed","moving","circular","track","path"};snprintf(out,size,"Pinball bumper (%s, %s, %s)",colors[CLAMP(cpzPresetValue(p,variant,"color",0),0,2)],types[CLAMP(cpzPresetValue(p,variant,"type",0),0,3)],moves[CLAMP(cpzPresetValue(p,variant,"moveType",0),0,4)]);}
 else if(!strcmp(kind,"LottoBall")){const char*types[]={"blue","yellow","multiplier","Eggman","bonus","total"};snprintf(out,size,"Lottery ball (%s, %d)",types[CLAMP(cpzPresetValue(p,variant,"type",0),0,5)],cpzPresetValue(p,variant,"lottoNum",0));}
 else if(!strcmp(kind,"EggTV"))snprintf(out,size,"Egg TV (%d x %d)",cpzPresetValue(p,variant,"size",0)>>16,cpzPresetValue(p,variant,"size",1)>>16);
 else if(!strcmp(kind,"FilmReel"))snprintf(out,size,"Film reel (%s, path %d x %d)",cpzPresetValue(p,variant,"spinDirection",0)?"right":"left",abs(cpzPresetValue(p,variant,"pathSize",0)>>16),abs(cpzPresetValue(p,variant,"pathSize",1)>>16));
 else if(!strcmp(kind,"TVVan")){const char*labels[]={"TV van (left)","TV van (right)","Satellite (NE / SW)","Satellite (NW / SE)","Satellite (NW / SW)","Satellite (NE / SE)","Satellite (NE / NW)","Satellite (SE / SW)","Satellite (SW / N)","Satellite (NW / S)","Satellite (SE / N)","Satellite (NE / S)","Unused","Unused","Exit television"};int type=cpzPresetValue(p,variant,"type",0);snprintf(out,size,"%s",labels[CLAMP(type,0,14)]);}
 else if(!strcmp(kind,"PopcornMachine")){const char*entry[]={"left entrance","right entrance","both entrances"};snprintf(out,size,"Popcorn machine (%s, %d extensions)",entry[CLAMP(cpzPresetValue(p,variant,"type",0),0,2)],cpzPresetValue(p,variant,"height",0));}
 else if(!strcmp(kind,"Tubinaut"))snprintf(out,size,"Tubinaut (%d px patrol)",cpzPresetValue(p,variant,"distance",0));
 else if(!strcmp(kind,"SpinSign")){const char*labels[]={"Sonic, horizontal","Sonic, vertical","Mania, horizontal","Mania, vertical"};snprintf(out,size,"Spinning sign (%s)",labels[cpzPresetValue(p,variant,"type",0)&3]);}else if(!strcmp(kind,"ShopWindow"))snprintf(out,size,"Shop window (%d x %d, %s%s)",cpzPresetValue(p,variant,"size",0)>>15,cpzPresetValue(p,variant,"size",1)>>15,cpzPresetValue(p,variant,"silhouette",0)?"silhouette":"glass",cpzPresetValue(p,variant,"shatter",0)?", breakable":"");else if(p->count>1)snprintf(out,size,"%s (%d/%d)",p->label,variant+1,p->count);else snprintf(out,size,"%s",p->label);}
 else if(!strcmp(p->name,"DNARiser"))snprintf(out,size,"DNA bubble lift (%d px rise)",cpzPresetValue(p,variant,"height",0));
 else if(!strcmp(p->name,"StickyPlatform")){const char*side[]={"Up","Down","Right","Left"};int type=(cpzPresetValue(p,variant,"type",0)&3),x=cpzPresetValue(p,variant,"amplitude",0)>>16,y=cpzPresetValue(p,variant,"amplitude",1)>>16;if((player()->direction&FLIP_X)&&type>=2)type^=1;snprintf(out,size,"Sticky platform (%s, %d px %s)",side[type],abs(x?x:y)*2,x?"horizontal travel":"vertical travel");}
 else if(!strcmp(p->name,"Syringe")){int type=cpzPresetValue(p,variant,"type",0),tag=cpzPresetValue(p,variant,"tag",0);if(tag)snprintf(out,size,"%s syringe (link %d)",type==CHEMICALPOOL_GREEN?"Green":"Cyan",tag);else snprintf(out,size,"%s syringe",type==CHEMICALPOOL_GREEN?"Green":"Cyan");}
 else if(!strcmp(p->name,"TippingPlatform")){int tag=cpzPresetValue(p,variant,"bossID",0),phase=cpzPresetValue(p,variant,"intervalOffset",0);if(tag>2)snprintf(out,size,"Tipping platform (syringe link %d, phase %d)",tag,phase);else snprintf(out,size,"Tipping platform (automatic, phase %d)",phase);}
 else if(!strcmp(p->name,"ChemicalBall"))snprintf(out,size,"Chemical balls (4, %s, %s, phase %d)",cpzPresetValue(p,variant,"type",0)?"vertical":"arc",(cpzPresetValue(p,variant,"direction",0)^(p->mirrorable?(player()->direction&FLIP_X):0))?"left":"right",cpzPresetValue(p,variant,"intervalOffset",0));
 else if(!strcmp(p->name,"TwistedTubes"))snprintf(out,size,"Twisted tube (%d middle sections)",cpzPresetValue(p,variant,"height",0));
 else if(!strcmp(p->name,"Springboard"))snprintf(out,size,"Springboard (%s, force %d)",(cpzPresetValue(p,variant,"direction",0)^(p->mirrorable?(player()->direction&FLIP_X):0))?"left":"right",cpzPresetValue(p,variant,"force",0));
 else if(!strcmp(p->name,"ZipLine"))snprintf(out,size,"Zip line (%d px, angle %d)",cpzPresetValue(p,variant,"length",0),cpzPresetValue(p,variant,"angle",0));
 else if(!strcmp(p->name,"GHZ:Platform"))snprintf(out,size,"Green Hill moving platform (%d/%d)",variant+1,p->count);
 else if(!strcmp(p->name,"Platform")){int type=cpzPresetValue(p,variant,"type",0);snprintf(out,size,"Chemical Plant platform (%s, %d/%d)",type==PLATFORM_HOVER_REACT?"hover reactive":type==PLATFORM_REACT?"reactive":"moving",variant+1,p->count);}
 else snprintf(out,size,"%s (%d/%d)",p->label,variant+1,p->count);
 if(!strncmp(p->name,"SPZ1:",5)||!strncmp(p->name,"SPZ2:",5)){char detail[220];strncpy(detail,out,sizeof(detail));detail[sizeof(detail)-1]=0;const char*split=strstr(detail," - ");const char*text=!strncmp(detail,"Studiopolis",11)&&split?split+3:detail;snprintf(out,size,"Studiopolis Act %d - %s",p->name[3]=='1'?1:2,text);}
 return 1;
}
static int cpzPresetMenu(HMENU menu,int index){
 DesktopCPZPreset*p=cpzPresetForIndex(index);if(!p)return 0;int kind=(int)(p-cpzPresets);HMENU choices=CreatePopupMenu();
 for(int v=0;v<p->count;v++){char label[180];cpzPresetLabel(index,v,label,sizeof(label));AppendMenuA(choices,MF_STRING,42000+kind*128+v,label);}
 AppendMenuA(menu,MF_POPUP,(UINT_PTR)choices,p->label);return 1;
}
static int cpzPresetPreviewBottom(int index,int variant){
 DesktopCPZPreset*p=cpzPresetForIndex(index);if(!p||!nativeSpriteFrame)return 0;Animator a={0};int bottom=0;
 if(!strcmp(p->name,"SPZ2:LottoMachine"))return 160;
 if(!strcmp(p->name,"TwistedTubes")){RSDK.SetSpriteAnimation(p->frames,0,&a,true,4);const SpriteFrame*f=nativeSpriteFrame(&a);if(f)bottom=144+32*cpzPresetValue(p,variant%p->count,"height",0);}
 if(!strcmp(p->name,"Syringe")){RSDK.SetSpriteAnimation(p->frames,0,&a,true,1);const SpriteFrame*f=nativeSpriteFrame(&a);if(f)bottom=f->pivotY+f->height;}
 return bottom;
}
static int cpzPresetCommand(int command,int x,int y){
 int code=command-42000;if(code<0||code>=128*(sizeof(cpzPresets)/sizeof(cpzPresets[0])))return 0;
 int kind=code/128,variant=code%128;if(variant<cpzPresets[kind].count)cpzPresetCreate(&cpzPresets[kind],variant,x,y);return 1;
}
static void cpzPresetPreview(void){
 RSDK_THIS(DebugMode);DesktopCPZPreset*p=cpzPresetForIndex(DebugMode->itemID);if(!p)return;DebugMode->itemTypeCount=p->count;int variant=DebugMode->itemType%p->count;
 Vector2 savedPreviewPosition=self->position;if(!strcmp(p->name,"Springboard"))self->position.y=fixed(springboardFloorY(self->position.x>>16,(self->position.y>>16)-springboardBaseOffset()));
 uint8 fx=self->drawFX,dir=self->direction;int facing=dir&FLIP_X;self->drawFX=FX_FLIP;self->direction=cpzPresetValue(p,variant,"direction",0)^(p->mirrorable?facing:0);
 RSDK.SetSpriteAnimation(p->frames,p->animation,&DebugMode->animator,true,!strcmp(nativePresetClass(p),"Platform")?cpzPresetValue(p,variant,"frameID",0):p->frame);
 if(spz2Preview(p,variant,(Entity*)self)||spzPresetPreview(p,variant,(Entity*)self)){}
 else if(!strcmp(p->name,"ChemicalBall"))cpzChemicalPreview(p,variant,(Entity*)self);
 else if(!strcmp(p->name,"ZipLine")){EntityZipLine z={0};z.classID=DebugMode->classID;z.drawFX=FX_FLIP;z.position=z.startPos=z.handlePos=self->position;z.length=cpzPresetValue(p,variant,"length",0);z.angle=cpzPresetValue(p,variant,"angle",0);z.endPos=(Vector2){z.position.x+(z.length<<8)*RSDK.Cos256(z.angle),z.position.y+(z.length<<8)*RSDK.Sin256(z.angle)};z.animator=DebugMode->animator;Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)&z;ZipLine_Draw();SceneInfo->entity=save;}
 else if(!strcmp(p->name,"DNARiser")){desktopDNAPreview();DebugMode->itemTypeCount=p->count;}
 else if(!strcmp(p->name,"StickyPlatform")){int savedType=DebugMode->itemType;DebugMode->itemType=cpzPresetValue(p,variant,"type",0);if(facing&&DebugMode->itemType>=2)DebugMode->itemType^=1;desktopStickyPreview();DebugMode->itemType=savedType;DebugMode->itemTypeCount=p->count;}
 else if(!strcmp(p->name,"OneWayDoor")){EntityOneWayDoor d={0};d.classID=DebugMode->classID;d.position=self->position;d.drawFX=FX_FLIP;d.direction=self->direction;d.animator=DebugMode->animator;Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)&d;OneWayDoor_Draw_CPZ();DebugMode->animator=d.animator;SceneInfo->entity=save;}
 else if(!strcmp(p->name,"Staircase")){Vector2 at=self->position;for(int n=0;n<4;n++){RSDK.DrawSprite(&DebugMode->animator,&at,false);at.x+=self->direction?-fixed(32):fixed(32);}}
 else if(!strcmp(p->name,"TwistedTubes")||!strcmp(p->name,"SPZ2:LottoBall")){
  EntityTwistedTubes t={0};t.classID=DebugMode->classID;t.position=self->position;t.drawFX=FX_FLIP;t.height=cpzPresetValue(p,variant,"height",0);
  Animator*anim[]={&t.entranceAnimator,&t.tubeAnimator,&t.topGlassAnimator,&t.sideAnimator,&t.bottomGlassAnimator};for(int n=0;n<5;n++)RSDK.SetSpriteAnimation(p->frames,0,anim[n],true,n);
  Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)&t;TwistedTubes_Draw();SceneInfo->entity=save;
 }else if(!strcmp(p->name,"Syringe")){
  EntitySyringe s={0};s.classID=DebugMode->classID;s.position=self->position;s.color=cpzPresetValue(p,variant,"type",0)==CHEMICALPOOL_GREEN?0x189000:0x0080B0;
  RSDK.SetSpriteAnimation(p->frames,0,&s.handleAnimator,true,0);RSDK.SetSpriteAnimation(p->frames,0,&s.containerAnimator,true,1);Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)&s;Syringe_Draw();SceneInfo->entity=save;
 }else if(!strcmp(p->name,"CaterkillerJr")){CaterkillerJr_DebugDraw();DebugMode->itemTypeCount=p->count;}
 else RSDK.DrawSprite(&DebugMode->animator,NULL,false);
 self->drawFX=fx;self->direction=dir;self->position=savedPreviewPosition;
}
static void cpzPresetsRegister(void){
 HMODULE module=GetModuleHandle(NULL);cpzObjectCount=(void*)GetProcAddress(module,"Desktop_EditorNativeObjectCount");cpzObjectValue=(void*)GetProcAddress(module,"Desktop_EditorNativeObjectValue");cpzObjectCreate=(void*)GetProcAddress(module,"Desktop_EditorNativeObjectCreate");if(!cpzObjectCount||!cpzObjectCreate)return;
 uint16(*ensure)(const char*)=(void*)GetProcAddress(module,"Desktop_EnsureItemSound");if(ensure){const char*paths[]={"CPZ/CPZ2HitBlocks.wav","CPZ/CPZ2HitBlocksStop.wav","Global/Spring.wav","Stage/Bloop.wav","Tube/Exit.wav","Tube/Travel.wav","Stage/Whack.wav","Stage/Unravel.wav","Stage/Extend.wav","Stage/Retract.wav","Stage/RockemSockem.wav","Stage/WindowShatter.wav","SPZ/Funnel.wav","Stage/PimPom.wav","Stage/Bumper2.wav","Stage/ElecCharge.wav","Stage/ElecPulse.wav","Stage/LedgeBreak.wav","Stage/Landing.wav","Stage/Fail.wav","Stage/LottoBounce.wav","Stage/SpewBall.wav","SPZ/ShBugSnap.wav","Stage/PowerDown.wav","Stage/Repel.wav","Stage/FanStart.wav","Stage/Shoot1.wav","Stage/PopcornLaunch.wav","Stage/Door.wav","Stage/Satellite1.wav","Stage/Satellite2.wav","Stage/Explosion3.wav"};for(int n=0;n<sizeof(paths)/sizeof(paths[0]);n++)ensure(paths[n]);}
 int cableClass=attachObject("CableWarp","SPZ2");if(cableClass>0&&cableClass<256)externalClass[cableClass]=1;
 cpzPlatformFrames=RSDK.LoadSpriteAnimation("CPZ/Platform.bin",SCOPE_STAGE);
 for(int i=0;i<sizeof(cpzPresets)/sizeof(cpzPresets[0]);i++){
  DesktopCPZPreset*p=&cpzPresets[i];p->count=!strcmp(p->name,"SPZ1:ShopWindow")?0:cpzObjectCount(p->name);if(!p->count)continue;int direction[2];p->mirrorable=cpzObjectValue&&cpzObjectValue(p->name,0,"direction",direction);if(!strcmp(p->name,"SPZ1:Shutterbug")||!strcmp(p->name,"SPZ1:Tubinaut"))p->mirrorable=1;p->cls=attachObject(nativePresetClass(p),!strncmp(p->path,"SPZ2/",5)?"SPZ2":!strncmp(p->path,"SPZ1/",5)?"SPZ1":!strncmp(p->path,"GHZ/",4)?"GHZ":"CPZ");p->frames=RSDK.LoadSpriteAnimation(p->path,SCOPE_STAGE);if(p->cls<=0||p->frames==(uint16)-1){p->cls=0;continue;}
  int found=0;for(int n=0;n<DebugMode->itemCount;n++)if(strcmp(nativePresetClass(p),"Platform")&&DebugMode->classIDs[n]==p->cls){DebugMode->draw[n]=cpzPresetPreview;DebugMode->spawn[n]=cpzPresetSpawn;extraItemNames[n]=p->label;nativePresetForDebug[n]=i+1;found=1;}
  if(!strcmp(p->name,"TwistedTubes")||!strcmp(p->name,"SPZ2:LottoBall")||!strcmp(p->name,"SPZ2:EggTV")){if(p->cls<256)externalClass[p->cls]=1;continue;}
  if(!strcmp(nativePresetClass(p),"Platform")&&strcmp(p->name,"SPZ1:PathPlatform"))continue;
  if(!found){int n=DebugMode->itemCount;DebugMode_AddObject(p->cls,cpzPresetPreview,cpzPresetSpawn);extraItemNames[n]=p->label;nativePresetForDebug[n]=i+1;}
  if(p->cls<256)externalClass[p->cls]=1;
 }
}
int Desktop_CPZPlatformBegin(void*value){
 Entity*e=value;if(!ready||!cpzOwns(e)||!((RotatingStair&&e->classID==RotatingStair->classID)||(TippingPlatform&&e->classID==TippingPlatform->classID)||(Platform&&e->classID==Platform->classID)))return -1;
 int old=Platform->aniFrames|((int)Platform->useClack<<16),frames=nativePlatformFrames(e),clack=nativePlatformClack(e);int slot=RSDK.GetEntitySlot(e);DesktopCPZPreset*p=&cpzPresets[nativePresetKind[slot]];Platform->aniFrames=frames>=0?frames:!strcmp(nativePresetClass(p),"Platform")?p->frames:cpzPlatformFrames;if(clack>=0)Platform->useClack=clack;return old;
}
void Desktop_CPZPlatformEnd(int saved){if(saved>=0){Platform->aniFrames=saved&65535;Platform->useClack=saved>>16;}}
void Desktop_TwistedTubeChild(void*root,void*child){
 if(!ready||!cpzOwns(root))return;if(testMode)logLine("CPZ TWISTED native entry");int slot=RSDK.GetEntitySlot(child);cpzTubeOwner[slot]=RSDK.GetEntitySlot(root)+1;cpzNativeClasses[slot]=TwistedTubes->classID;
}
void Desktop_CPZTwistedExit(void*value){
 EntityTwistedTubes*t=value;if(!ready||!cpzOwns((Entity*)t))return;int slot=RSDK.GetEntitySlot(t);if(!cpzTubeOwner[slot])return;
 EntityPlayer*p=t->player;if(p&&p->classID==Player->classID&&p->state==Player_State_TransportTube){p->state=Player_State_Air;p->interaction=true;p->tileCollisions=TILECOLLISION_DOWN;p->drawGroup=Zone->playerDrawGroup[0];p->onGround=false;int n=RSDK.GetEntitySlot(p);if(n>=0&&n<DESKTOP_ACTOR_COUNT)TwistedTubes->playerActive[n]=false;}
 cpzNativeClasses[slot]=cpzTubeOwner[slot]=0;
}
static void cpzTubeDetach(Entity*e){
 if(!cpzOwns(e)||!TwistedTubes||e->classID!=TwistedTubes->classID)return;int owner=RSDK.GetEntitySlot(e)+1;
 for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++)if(cpzTubeOwner[n]==owner){EntityTwistedTubes*t=RSDK_GET_ENTITY(n,TwistedTubes);if(t->classID==TwistedTubes->classID){EntityPlayer*p=t->player;if(p&&p->classID==Player->classID&&p->state==Player_State_TransportTube){int id=RSDK.GetEntitySlot(p);if(id>=0&&id<DESKTOP_ACTOR_COUNT)TwistedTubes->playerActive[id]=false;p->state=Player_State_Air;p->tileCollisions=TILECOLLISION_DOWN;p->drawGroup=Zone->playerDrawGroup[0];p->interaction=true;p->onGround=false;p->velocity=(Vector2){0,0};}destroyEntity(t);}cpzNativeClasses[n]=cpzTubeOwner[n]=0;}
}
static void cpzPresetTranslate(Entity*e,int dx,int dy){
 if(!cpzOwns(e))return;
 if(!spzPathCountFor(e))spzPresetDetach(e);spzPresetTranslate(e,dx,dy);cpzAdvancedTranslateSlot(RSDK.GetEntitySlot(e),dx,dy);if(Syringe&&e->classID==Syringe->classID||TippingPlatform&&e->classID==TippingPlatform->classID)cpzAdvancedDirty();cpzTubeDetach(e);
#define MOVE(v) do{(v).x+=dx;(v).y+=dy;}while(0)
 if(RotatingStair&&e->classID==RotatingStair->classID||TippingPlatform&&e->classID==TippingPlatform->classID){EntityPlatform*p=(void*)e;MOVE(p->centerPos);MOVE(p->drawPos);}
 if(ChemicalBall&&e->classID==ChemicalBall->classID){EntityChemicalBall*p=(void*)e;MOVE(p->startPos);MOVE(p->drawPos);cpzChemicalTranslate(p,dx,dy);}
 if(Staircase&&e->classID==Staircase->classID){EntityStaircase*p=(void*)e;for(int n=0;n<STAIRCASE_STAIR_COUNT;n++)MOVE(p->blockPos[n]);}
 if(CaterkillerJr&&e->classID==CaterkillerJr->classID){EntityCaterkillerJr*p=(void*)e;MOVE(p->startPos);p->boundsL+=dx;p->boundsR+=dx;for(int n=0;n<8;n++)MOVE(p->bodyPosition[n]);}
#undef MOVE
}
static void cpzPresetDelete(Entity*e){
 if(!e)return;spzPresetDetach(e);if(Syringe&&e->classID==Syringe->classID||TippingPlatform&&e->classID==TippingPlatform->classID)cpzAdvancedDirty();cpzTubeDetach(e);int slot=RSDK.GetEntitySlot(e);if(slot>=0&&slot<ENTITY_COUNT){spzPresetCreated(slot);cpzChemicalRelease(slot);cpzNativeClasses[slot]=cpzTubeOwner[slot]=0;}cpzAdvancedResetSlot(slot);
}

void Desktop_CPZObjectCreated(void*value){
 if(!ready)return;int slot=RSDK.GetEntitySlot(value);if(slot>=0&&slot<ENTITY_COUNT){spzPresetCreated(slot);cpzChemicalRelease(slot);cpzNativeClasses[slot]=cpzTubeOwner[slot]=0;}cpzAdvancedResetSlot(slot);
}
void Desktop_CPZReagentChild(void*parent,void*child){if(ready&&cpzOwns(parent)){int slot=RSDK.GetEntitySlot(child);cpzNativeClasses[slot]=Reagent->classID;}}
int Desktop_CPZReagentPoolAllowed(void*reagent,void*pool){
 if(!ready||nativeBossMode())return 1;return !!cpzOwns(reagent)==!!desktopChemicalOwned(pool);
}

static void cpzPresetSuspend(Entity*e){
 if(!cpzOwns(e))return;if(!spzPathCountFor(e))spzPresetDetach(e);if(ZipLine&&e->classID==ZipLine->classID){EntityZipLine*z=(void*)e;desktopObjectReleasePlayers(z->activePlayers);z->activePlayers=0;}int slot=RSDK.GetEntitySlot(e);if(cpzTubeOwner[slot]){Entity*root=RSDK_GET_ENTITY_GEN(cpzTubeOwner[slot]-1);cpzTubeDetach(root);}else cpzTubeDetach(e);
}

static int cpzDebugEntry(int index){DesktopCPZPreset*p=cpzPresetForIndex(index);return p&&!strncmp(p->path,"CPZ/",4);}

int Desktop_CPZSyringeLiquid(void*value){
 EntitySyringe*s=value;if(!ready||(!cpzOwns((Entity*)s)&&s->classID!=DebugMode->classID)||!compositePixels)return 0;
 int left=MAX(0,(s->position.x>>16)-16-ScreenInfo->position.x),right=MIN(ScreenInfo->size.x,(s->position.x>>16)+16-ScreenInfo->position.x);
 int top=MAX(0,((s->position.y+s->offsetY)>>16)-ScreenInfo->position.y),bottom=MIN(ScreenInfo->size.y,(s->position.y>>16)+78-ScreenInfo->position.y);
 for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){int n=y*ScreenInfo->pitch+x;uint16 before=ScreenInfo->frameBuffer[n];uint32 dst=before==0xF81F?0:compositePixel(n,before);int r=((s->color>>16)&255)*192/255+((dst>>16)&255)*63/255,g=((s->color>>8)&255)*192/255+((dst>>8)&255)*63/255,b=(s->color&255)*192/255+(dst&255)*63/255;uint16 packed=((r>>3)<<11)|((g>>2)<<5)|(b>>3);ScreenInfo->frameBuffer[n]=composite565[n]=packed;compositePixels[n]=((uint32)(192+(dst>>24)*63/255)<<24)|(r<<16)|(g<<8)|b;}
 if(right>left&&bottom>top){hasCompositePixels=1;spriteBounds.left=MIN(spriteBounds.left,left);spriteBounds.top=MIN(spriteBounds.top,top);spriteBounds.right=MAX(spriteBounds.right,right);spriteBounds.bottom=MAX(spriteBounds.bottom,bottom);markSpriteTiles(left,top,right,bottom);}return 1;
}



static int ghzDebugEntry(int index){DesktopCPZPreset*p=cpzPresetForIndex(index);return p&&!strncmp(p->path,"GHZ/",4);}

void*Desktop_ZipLinePrevious(void*value){Entity*e=value;int slot=RSDK.GetEntitySlot(e);Entity*prev=slot>0?RSDK_GET_ENTITY_GEN(slot-1):NULL;if(!ready||!cpzOwns(e))return prev;return prev&&prev->classID==ZipLine->classID&&cpzOwns(prev)?prev:NULL;}

// Register the cable's narrow bounds too; endpoint sprites alone do not cover
// the intermediate desktop overlay tiles.
void Desktop_ZipLineDrawBounds(void*value){
 EntityZipLine*z=value;if(!ready||!z||nativeBossMode()||!cpzOwns((Entity*)z)&&z->classID!=DebugMode->classID)return;int x0=(z->startPos.x>>16)-ScreenInfo->position.x,y0=(z->startPos.y>>16)-ScreenInfo->position.y,x1=(z->endPos.x>>16)-ScreenInfo->position.x,y1=(z->endPos.y>>16)-ScreenInfo->position.y,steps=MAX(abs(x1-x0),abs(y1-y0))/64+1;
 for(int n=0;n<steps;n++){int ax=x0+(int64_t)(x1-x0)*n/steps,ay=y0+(int64_t)(y1-y0)*n/steps,bx=x0+(int64_t)(x1-x0)*(n+1)/steps,by=y0+(int64_t)(y1-y0)*(n+1)/steps;markSpriteTiles(MIN(ax,bx)-2,MIN(ay,by)-2,MAX(ax,bx)+3,MAX(ay,by)+4);}spriteBounds.left=MIN(spriteBounds.left,MIN(x0,x1)-2);spriteBounds.top=MIN(spriteBounds.top,MIN(y0,y1)-2);spriteBounds.right=MAX(spriteBounds.right,MAX(x0,x1)+3);spriteBounds.bottom=MAX(spriteBounds.bottom,MAX(y0,y1)+4);
}
static int spz2DebugEntry(int index){return index>=0&&index<DebugMode->itemCount&&nativePresetForDebug[index]&&!strncmp(cpzPresets[nativePresetForDebug[index]-1].name,"SPZ2:",5);}
