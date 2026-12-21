static uint32 spzEpoch[ENTITY_COUNT];
static uint32 spzCurrentEpoch(int slot){static uint32(*epoch)(int);if(!epoch)epoch=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EntityGeneration");return epoch?epoch(slot):0;}
static void spzRemember(int slot){spzEpoch[slot]=spzCurrentEpoch(slot);}
static int spzLiveSlot(int slot){return slot>=0&&slot<ENTITY_COUNT&&spzEpoch[slot]&&spzEpoch[slot]==spzCurrentEpoch(slot)&&cpzOwns(RSDK_GET_ENTITY_GEN(slot));}
static uint16 spzChildRoot[ENTITY_COUNT],spzPathBase[ENTITY_COUNT],spzPathSize[ENTITY_COUNT];static int spzChildBorn[ENTITY_COUNT];
static uint16 spzPathDrawRoots[ENTITY_COUNT];static int spzPathDrawCount;
static int spzPathCountFor(Entity*e){int slot=RSDK.GetEntitySlot(e);return slot>=0&&slot<ENTITY_COUNT&&spzLiveSlot(slot)?spzPathSize[slot]:0;}
static void drawSPZPaths(void){
 static int(*render)(int,int,int,int*,uint32*,uint16*,int,int);if(!spzPathDrawCount)return;if(!render)render=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorSPZ1RailComposite");if(!render)return;
 for(int n=0;n<spzPathDrawCount;){int slot=spzPathDrawRoots[n];Entity*root=RSDK_GET_ENTITY_GEN(slot);if(!spzPathCountFor(root)||strcmp(cpzPresets[nativePresetKind[slot]].name,"SPZ1:PathPlatform")){spzPathDrawRoots[n]=spzPathDrawRoots[--spzPathDrawCount];continue;}int r[4];if(render(cpzNativeVariants[slot],root->position.x>>16,root->position.y>>16,r,compositePixels,composite565,255,frames)){hasCompositePixels=1;markSpriteTiles(r[0],r[1],r[2],r[3]);spriteBounds.left=MIN(spriteBounds.left,r[0]);spriteBounds.top=MIN(spriteBounds.top,r[1]);spriteBounds.right=MAX(spriteBounds.right,r[2]);spriteBounds.bottom=MAX(spriteBounds.bottom,r[3]);}n++;}
}
static void spzPresetCreated(int slot){if(slot>=0&&slot<ENTITY_COUNT){spzChildRoot[slot]=spzChildBorn[slot]=spzPathBase[slot]=spzPathSize[slot]=0;spzEpoch[slot]=0;}}
static int spzChildItem(Entity*e){if(!e||!ready)return 0;int slot=RSDK.GetEntitySlot(e);return slot>=0&&slot<ENTITY_COUNT&&spzChildRoot[slot]&&spzLiveSlot(slot);}
static int spzChildHeld(Entity*e){return spzChildItem(e)&&Desktop_ItemHeld(RSDK_GET_ENTITY_GEN(spzChildRoot[RSDK.GetEntitySlot(e)]-1));}
static Entity*spzPickAnchor(Entity*e){if(!e||!spzChildItem(e))return NULL;Entity*root=RSDK_GET_ENTITY_GEN(spzChildRoot[RSDK.GetEntitySlot(e)]-1);if(Funnel&&e->classID==Funnel->classID&&LottoMachine&&root->classID==LottoMachine->classID&&spzLiveSlot(RSDK.GetEntitySlot(root)))return root;return ((Platform&&e->classID==Platform->classID)||nativePlatformOrbitRoot(root))&&spzPathCountFor(root)?root:NULL;}
static int spzSpriteEntity(Entity*e){if(!e)return 0;if(spz2Owns(e))return 2;if(e->classID==DebugMode->classID){DesktopCPZPreset*p=cpzPresetForIndex(DebugMode->itemID);return p?(!strncmp(p->name,"SPZ2:",5)?2:!strncmp(p->name,"SPZ1:",5)):0;}int slot=RSDK.GetEntitySlot(e);if(!spzLiveSlot(slot))return 0;return !strncmp(cpzPresets[nativePresetKind[slot]].name,"SPZ2:",5)?2:spzChildRoot[slot]||!strncmp(cpzPresets[nativePresetKind[slot]].name,"SPZ1:",5);}
void Desktop_SPZChild(void*parent,void*child){if(!ready||!cpzOwns(parent)||!child)return;Entity*e=child;int slot=RSDK.GetEntitySlot(e),root=RSDK.GetEntitySlot(parent);if(slot<0||slot>=ENTITY_COUNT)return;cpzNativeClasses[slot]=e->classID;spzChildRoot[slot]=spzChildRoot[root]?spzChildRoot[root]:root+1;spzChildBorn[slot]=frames;if(CableWarp&&e->classID==CableWarp->classID){spzCableChild(parent,child);}nativePresetKind[slot]=nativePresetKind[root];cpzNativeVariants[slot]=cpzNativeVariants[root];spzRemember(slot);}
int Desktop_SPZSameGroup(void*a,void*b){if(!ready)return 1;int ownedA=spzLiveSlot(RSDK.GetEntitySlot(a)),ownedB=spzLiveSlot(RSDK.GetEntitySlot(b));if(ownedA!=ownedB)return 0;if(!ownedA)return 1;Entity*left=a,*right=b;int x=RSDK.GetEntitySlot(a),y=RSDK.GetEntitySlot(b);if(TVVan&&left->classID==TVVan->classID&&right->classID==TVVan->classID)return 1;return (spzChildRoot[x]?spzChildRoot[x]:x+1)==(spzChildRoot[y]?spzChildRoot[y]:y+1);}
static void spzReleasePlayer(EntityPlayer*p){if(!p||p->classID!=Player->classID||p->deathType)return;p->state=Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->interaction=p->visible=true;p->tileCollisions=TILECOLLISION_DOWN;p->onGround=false;p->drawGroup=Zone->playerDrawGroup[0];p->velocity=(Vector2){0,0};Player_UpdatePhysicsState(p);}
static int spzTVEdgeRelease(EntityTVVan*wave){
 if(wave->type!=TVVAN_RADIO||!wave->player||wave->state!=TVVan_StateRadio_HandleMovement)return 0;
 int l=fixed(ScreenInfo->position.x),t=fixed(ScreenInfo->position.y),r=l+fixed(worldW),b=t+fixed(worldH);
 if(wave->position.x>l&&wave->position.x<r&&wave->position.y>t&&wave->position.y<b)return 0;
 EntityPlayer*p=wave->player;spzReleasePlayer(p);p->position.x=CLAMP(wave->position.x,l+fixed(16),r-fixed(16));p->position.y=CLAMP(wave->position.y,t+fixed(24),b-fixed(24));wave->player=NULL;
 int slot=RSDK.GetEntitySlot(wave);destroyEntity(wave);spzPresetCreated(slot);cpzNativeClasses[slot]=0;return 1;
}
// Preview-only guides use the same angles as native TV routing. No route scan
// or line rendering runs during ordinary gameplay.
static void spzGuideRay(Vector2 at,int angle){
 int x=(at.x>>16)-ScreenInfo->position.x,y=(at.y>>16)-ScreenInfo->position.y;
 int dx=RSDK.Cos256(angle),dy=RSDK.Sin256(angle),length=MAX(abs(dx),abs(dy));if(!length)return;
 int l=worldW,t=worldH,r=0,b=0;
 for(int n=0;n<worldW+worldH;n++){int px=x+(long long)dx*n/length,py=y+(long long)dy*n/length;if(px<0||py<0||px>=worldW||py>=worldH){if(n)break;continue;}if(n%8>=5)continue;int i=py*ScreenInfo->pitch+px;ScreenInfo->frameBuffer[i]=0x07FF;if(compositePixels){compositePixels[i]=0xFF00FFFF;composite565[i]=0x07FF;}l=MIN(l,px);t=MIN(t,py);r=MAX(r,px+1);b=MAX(b,py+1);}
 if(r>l&&b>t){markSpriteTiles(l,t,r,b);spriteBounds.left=MIN(spriteBounds.left,l);spriteBounds.top=MIN(spriteBounds.top,t);spriteBounds.right=MAX(spriteBounds.right,r);spriteBounds.bottom=MAX(spriteBounds.bottom,b);if(compositePixels)hasCompositePixels=1;}
}
static void spzTVGuides(EntityTVVan*object){
 if(object->type<=TVVAN_VAN_RIGHT){Vector2 at=object->position;at.x+=object->direction?fixed(8):-fixed(8);at.y-=fixed(66);spzGuideRay(at,object->direction?0xA0:0xE0);}
 else if(object->type<TVVAN_UNUSED1){int a[4]={object->targetAngles1[0],object->targetAngles1[1],object->targetAngles2[0],object->targetAngles2[1]};for(int n=0;n<4;n++){int duplicate=0;for(int j=0;j<n;j++)duplicate|=a[n]==a[j];if(!duplicate)spzGuideRay(object->position,(a[n]+0x80)&255);}}
}
static void spzPresetDetach(Entity*root){
 spz2Detach(root);
 if(spzChildItem(root)&&((PopcornMachine&&root->classID==PopcornMachine->classID)||(TVVan&&root->classID==TVVan->classID))){int slot=RSDK.GetEntitySlot(root);spzReleasePlayer(PopcornMachine&&root->classID==PopcornMachine->classID?((EntityPopcornMachine*)root)->player:((EntityTVVan*)root)->player);cpzNativeClasses[slot]=0;spzPresetCreated(slot);destroyEntity(root);return;}
 int pathCount=spzPathCountFor(root);if(pathCount){int master=RSDK.GetEntitySlot(root),base=spzPathBase[master];for(int slot=base;slot<base+pathCount;slot++)if(slot!=master&&spzLiveSlot(slot)&&spzChildRoot[slot]==master+1){cpzNativeClasses[slot]=0;spzPresetCreated(slot);destroyEntity(RSDK_GET_ENTITY_GEN(slot));}spzPathBase[master]=spzPathSize[master]=0;return;}
 if(!ready||!spzLiveSlot(RSDK.GetEntitySlot(root))||!((PopcornMachine&&root->classID==PopcornMachine->classID)||(TVVan&&root->classID==TVVan->classID)))return;
 int owner=RSDK.GetEntitySlot(root)+1;
 if(TVVan&&root->classID==TVVan->classID){spzReleasePlayer(((EntityTVVan*)root)->player);((EntityTVVan*)root)->player=NULL;}
 for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++)if(spzChildRoot[slot]==owner||(TVVan&&root->classID==TVVan->classID&&spzChildRoot[slot]&&RSDK_GET_ENTITY_GEN(slot)->classID==TVVan->classID&&((EntityTVVan*)RSDK_GET_ENTITY_GEN(slot))->nextNode==(EntityTVVan*)root)){Entity*child=RSDK_GET_ENTITY_GEN(slot);if(spzLiveSlot(slot)){if(PopcornMachine&&child->classID==PopcornMachine->classID)spzReleasePlayer(((EntityPopcornMachine*)child)->player);if(TVVan&&child->classID==TVVan->classID)spzReleasePlayer(((EntityTVVan*)child)->player);cpzNativeClasses[slot]=0;destroyEntity(child);}spzPresetCreated(slot);}
 if(!spzChildItem(root)){int slot=RSDK.GetEntitySlot(root),cls=root->classID,kind=nativePresetKind[slot],variant=cpzNativeVariants[slot];Entity*saved=SceneInfo->entity;SceneInfo->entity=root;if(PopcornMachine&&cls==PopcornMachine->classID){((EntityPopcornMachine*)root)->timer=0;PopcornMachine_Create(NULL);}else{((EntityTVVan*)root)->timer=0;TVVan_Create(NULL);}SceneInfo->entity=saved;cpzNativeClasses[slot]=cls;nativePresetKind[slot]=kind;cpzNativeVariants[slot]=variant;spzRemember(slot);}
}
int Desktop_SPZObjectUpdate(void*value){
 static int running;if(running||!ready||!cpzOwns(value))return 0;Entity*e=value;int slot=RSDK.GetEntitySlot(e),popcorn=PopcornMachine&&e->classID==PopcornMachine->classID;
 if(!spzLiveSlot(slot)||!popcorn&&!(TVVan&&e->classID==TVVan->classID))return 0;if(Desktop_LevelObjectSuspended(e))return 1;
 if(spzChildRoot[slot]){Entity*root=RSDK_GET_ENTITY_GEN(spzChildRoot[slot]-1);if(!spzLiveSlot(spzChildRoot[slot]-1)||frames-spzChildBorn[slot]>1200){spzReleasePlayer(popcorn?((EntityPopcornMachine*)e)->player:((EntityTVVan*)e)->player);destroyEntity(e);spzPresetCreated(slot);cpzNativeClasses[slot]=0;return 1;}}
 // The original machine changes stage-camera bounds while loading players.
 // Its choreography runs unchanged; the desktop camera bounds remain local.
 int bounds[DESKTOP_ACTOR_COUNT];for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)bounds[n]=Zone->cameraBoundsB[n];
 running=1;if(popcorn)PopcornMachine_Update();else TVVan_Update();running=0;
 if(!popcorn&&e->classID==TVVan->classID)spzTVEdgeRelease((EntityTVVan*)e);
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)Zone->cameraBoundsB[n]=bounds[n];return 1;
}
// Standalone SPZ1 objects keep native Create/Update/Draw routines and scene presets.
// Previews use temporary entities and never advance or register a live object.
static int spzPresetPreview(DesktopCPZPreset*p,int variant,Entity*preview){
 if(strncmp(p->name,"SPZ1:",5))return 0;
 if(!strcmp(p->name,"SPZ1:PathPlatform")){int(*info)(int,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorSPZ1PathInfo"),data[8];if(info&&info(variant,data)){RSDK.SetSpriteAnimation(p->frames,0,&DebugMode->animator,true,data[5]);RSDK.DrawSprite(&DebugMode->animator,NULL,false);}return 1;}
 const char*name=nativePresetClass(p);Entity*saved=SceneInfo->entity;
#define SPZ_PREVIEW(n,setup) if(!strcmp(name,#n)){Entity##n object={0};object.classID=DebugMode->classID;object.position=preview->position;object.direction=preview->direction;SceneInfo->entity=(Entity*)&object;setup;n##_Create(NULL);if(!strcmp(name,"RockemSockem"))RockemSockem_HandleJointPositions();if(!strcmp(name,"DirectorChair"))DirectorChair_State_Idle();n##_Draw();SceneInfo->entity=saved;return 1;}
 SPZ_PREVIEW(Clapperboard,;)
 SPZ_PREVIEW(DirectorChair,object.type=cpzPresetValue(p,variant,"type",0);object.size=cpzPresetValue(p,variant,"size",0);object.speed=cpzPresetValue(p,variant,"speed",0);)
 SPZ_PREVIEW(RockemSockem,;)
 SPZ_PREVIEW(SpinSign,object.type=cpzPresetValue(p,variant,"type",0);)
 // Projectors use a second draw-list reference. A still preview draws that
 // second layer immediately instead of queuing the real Debug entity.
 if(!strcmp(name,"FilmProjector")){EntityFilmProjector object={0};object.classID=DebugMode->classID;object.position=preview->position;object.direction=preview->direction;SceneInfo->entity=(Entity*)&object;FilmProjector_Create(NULL);int group=SceneInfo->currentDrawGroup;SceneInfo->currentDrawGroup=Zone->objectDrawGroup[1];FilmProjector_Draw();SceneInfo->currentDrawGroup=group;SceneInfo->entity=saved;return 1;}
 if(!strcmp(name,"ShopWindow")){EntityShopWindow object={0};object.classID=DebugMode->classID;object.position=preview->position;object.size=(Vector2){cpzPresetValue(p,variant,"size",0)>>16,cpzPresetValue(p,variant,"size",1)>>16};object.shatter=cpzPresetValue(p,variant,"shatter",0);object.silhouette=cpzPresetValue(p,variant,"silhouette",0);object.inkEffect=INK_ADD;object.alpha=0x80;SceneInfo->entity=(Entity*)&object;RSDK.SetSpriteAnimation(p->frames,0,&object.animator,true,0);ShopWindow_Draw_Normal();SceneInfo->entity=saved;return 1;}
 if(!strcmp(name,"Shutterbug")){Shutterbug_DebugDraw();return 1;}
 if(!strcmp(name,"Tubinaut")){EntityTubinaut object={0};object.classID=DebugMode->classID;object.position=preview->position;object.direction=preview->direction;SceneInfo->entity=(Entity*)&object;Tubinaut_Create(NULL);Tubinaut_HandleOrbs();Tubinaut_Draw();SceneInfo->entity=saved;return 1;}
 SPZ_PREVIEW(PopcornMachine,object.type=cpzPresetValue(p,variant,"type",0);object.height=cpzPresetValue(p,variant,"height",0);)
 if(!strcmp(name,"TVVan")){EntityTVVan object={0};object.classID=DebugMode->classID;object.position=preview->position;object.type=cpzPresetValue(p,variant,"type",0);SceneInfo->entity=(Entity*)&object;TVVan_Create(NULL);spzTVGuides(&object);int group=SceneInfo->currentDrawGroup;SceneInfo->currentDrawGroup=object.drawGroup;TVVan_Draw();if(object.type<=TVVAN_VAN_RIGHT){SceneInfo->currentDrawGroup=Zone->objectDrawGroup[1];TVVan_Draw();}SceneInfo->currentDrawGroup=group;SceneInfo->entity=saved;return 1;}
#undef SPZ_PREVIEW
 return 0;
}
static void spzPresetTranslate(Entity*e,int dx,int dy){
 spz2Translate(e,dx,dy);
 int pathCount=spzPathCountFor(e);if(pathCount){int master=RSDK.GetEntitySlot(e),base=spzPathBase[master];for(int slot=base;slot<base+pathCount;slot++)if(slot!=master&&spzLiveSlot(slot)&&spzChildRoot[slot]==master+1)translateItem(RSDK_GET_ENTITY_GEN(slot),dx,dy);}
#define SPZ_MOVE(v) do{(v).x+=dx;(v).y+=dy;}while(0)
 if(DirectorChair&&e->classID==DirectorChair->classID){EntityDirectorChair*p=(void*)e;SPZ_MOVE(p->centerPos);SPZ_MOVE(p->drawPos);}
 if(RockemSockem&&e->classID==RockemSockem->classID){EntityRockemSockem*p=(void*)e;SPZ_MOVE(p->startPos);SPZ_MOVE(p->drawPos);for(int n=0;n<ROCKEMSOCKEM_COIL_COUNT;n++)SPZ_MOVE(p->jointPositions[n]);}
 if(FilmProjector&&e->classID==FilmProjector->classID)SPZ_MOVE(((EntityFilmProjector*)e)->filmPos);
 if(TVVan&&e->classID==TVVan->classID){EntityTVVan*p=(void*)e;SPZ_MOVE(p->vanPos);SPZ_MOVE(p->movePos);}
 if(Shutterbug&&e->classID==Shutterbug->classID)SPZ_MOVE(((EntityShutterbug*)e)->startPos);
 if(Tubinaut&&e->classID==Tubinaut->classID){EntityTubinaut*p=(void*)e;SPZ_MOVE(p->startPos);for(int n=0;n<TUBINAUT_ORB_COUNT;n++)SPZ_MOVE(p->orbPositions[n]);}
#undef SPZ_MOVE
}
static int spzPathCreate(DesktopCPZPreset*p,int variant,int x,int y){
 static int(*info)(int,int*),(*create)(int,int,int,int,int,int);static const char*(*source)(int,int,int*);if(!info){HMODULE module=GetModuleHandle(NULL);info=(void*)GetProcAddress(module,"Desktop_EditorSPZ1PathInfo");create=(void*)GetProcAddress(module,"Desktop_EditorNativeSourceCreate");source=(void*)GetProcAddress(module,"Desktop_EditorNativeSourceInfo");}int data[8];if(!info||!create||!source||!info(variant,data))return -1;
 int live=0;for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++)live+=RSDK_GET_ENTITY_GEN(slot)->classID!=0;if(live+data[1]>DESKTOP_SPAWN_LIMIT)return -1;
 int base=-1;for(int slot=TEMPENTITY_START,empty=0;slot<ENTITY_COUNT;slot++){empty=RSDK_GET_ENTITY_GEN(slot)->classID?0:empty+1;if(empty==data[1]){base=slot-empty+1;break;}}if(base<0)return -1;
 int master=base+data[2],dx=fixed(x)-data[3],dy=fixed(y)-data[4],ok=1;uint16 frames=Platform->aniFrames;Platform->aniFrames=p->frames;
 // Nodes and platforms must exist before the controller's native Create reads them.
 for(int n=1;n<=data[1];n++){int offset=n%data[1],position[2];const char*name=source(4,data[0]+offset,position);int cls=name&&!strcmp(name,"PlatformNode")?PlatformNode->classID:name&&!strcmp(name,"PlatformControl")?PlatformControl->classID:name&&!strcmp(name,"Platform")?Platform->classID:name&&!strcmp(name,"Spring")?Spring->classID:name&&!strcmp(name,"Ring")?Ring->classID:name&&!strcmp(name,"ItemBox")?ItemBox->classID:name&&!strcmp(name,"Spikes")?Spikes->classID:name&&!strcmp(name,"Decoration")?Decoration->classID:0;spzPresetCreated(base+offset);int result=cls?create(4,data[0]+offset,cls,base+offset,position[0]+dx,position[1]+dy):-1;if(result<0){if(testMode){char line[180];snprintf(line,sizeof(line),"SPZ1 PATH CREATE failed variant=%d offset=%d name=%s cls=%d slot=%d",variant,offset,name?name:"missing",cls,base+offset);logLine(line);}ok=0;break;}cpzNativeClasses[base+offset]=cls;cpzTubeOwner[base+offset]=0;nativePresetKind[base+offset]=p-cpzPresets;cpzNativeVariants[base+offset]=variant;spzRemember(base+offset);if(base+offset!=master)spzChildRoot[base+offset]=master+1;}
 Platform->aniFrames=frames;
 if(!ok){for(int slot=base;slot<base+data[1];slot++){destroyEntity(RSDK_GET_ENTITY_GEN(slot));cpzNativeClasses[slot]=0;spzPresetCreated(slot);}return -1;}
 spzPathBase[master]=base;spzPathSize[master]=data[1];for(int n=0;n<spzPathDrawCount;)if(spzPathDrawRoots[n]==master||!spzPathCountFor(RSDK_GET_ENTITY_GEN(spzPathDrawRoots[n])))spzPathDrawRoots[n]=spzPathDrawRoots[--spzPathDrawCount];else n++;spzPathDrawRoots[spzPathDrawCount++]=master;return master;
}


