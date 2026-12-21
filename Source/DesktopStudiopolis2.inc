static int spz2Owns(Entity*e){return e&&cpzOwns(e)&&(cpzSourceAct[RSDK.GetEntitySlot(e)]==5||spzLiveSlot(RSDK.GetEntitySlot(e))&&!strncmp(cpzPresets[nativePresetKind[RSDK.GetEntitySlot(e)]].name,"SPZ2:",5));}
static uint16 spzReels[ENTITY_COUNT];static int spzReelCount;
static int spzCableOrigin[ENTITY_COUNT];
static uint16 spzLottoPlayerOwner[DESKTOP_ACTOR_COUNT],spzFunnelPlayerOwner[DESKTOP_ACTOR_COUNT];
static uint8 spzLottoNeedsReset[ENTITY_COUNT];
#include "DesktopSPZ2Corrections.inc"
int Desktop_SPZLottoCanCapture(void*value,void*actor){if(!ready||!spz2Owns(value))return 1;int root=RSDK.GetEntitySlot(value),f=spzLottoFunnelSlot[root]-1;if(spzLottoCycleCompleted[root])return 0;int n=RSDK.GetEntitySlot(actor);if(f>=0&&spzLiveSlot(f)&&RSDK_GET_ENTITY_GEN(f)->classID==Funnel->classID&&(((EntityFunnel*)RSDK_GET_ENTITY_GEN(f))->activePlayers&(1<<n)))return 0;if(n<0||n>=DESKTOP_ACTOR_COUNT)return 0;int owner=spzLottoPlayerOwner[n]-1;if(owner<0||owner==RSDK.GetEntitySlot(value)||!spzLiveSlot(owner)||!(LottoMachine->activePlayers&(1<<n)))return 1;return 0;}
int Desktop_SPZScriptOwns(EntityPlayer*p){if(!ready||!p||p->classID!=Player->classID||p->deathType)return 0;int id=RSDK.GetEntitySlot(p);if(id<0||id>=DESKTOP_ACTOR_COUNT)return 0;int owner=spzLottoPlayerOwner[id]-1;if(owner>=0&&spzLiveSlot(owner)&&RSDK_GET_ENTITY_GEN(owner)->classID==LottoMachine->classID&&(LottoMachine->activePlayers&(1<<id)))return 1;
 int f=spzFunnelPlayerOwner[id]-1;if(f>=0&&spzLiveSlot(f)&&RSDK_GET_ENTITY_GEN(f)->classID==Funnel->classID&&(((EntityFunnel*)RSDK_GET_ENTITY_GEN(f))->activePlayers&(1<<id)))return 1;return 0;}
static int Desktop_SPZLottoGrounded(EntityPlayer*p){int id=RSDK.GetEntitySlot(p);if(id<0||id>=DESKTOP_ACTOR_COUNT||!p->onGround||p->velocity.y<0)return 0;int root=spzLottoPlayerOwner[id]-1;if(root<0||!spzLiveSlot(root)||RSDK_GET_ENTITY_GEN(root)->classID!=LottoMachine->classID||!(LottoMachine->activePlayers&(1<<id)))return 0;EntityLottoMachine*m=RSDK_GET_ENTITY(root,LottoMachine);Hitbox*h=Player_GetHitbox(p);return h&&abs(p->position.x-m->position.x)<fixed(64)&&abs(p->position.y+fixed(h->bottom)-m->position.y-fixed(92))<=fixed(4);}
void Desktop_SPZFunnelCapture(void*value,EntityPlayer*p){if(!ready||!spz2Owns(value))return;int id=RSDK.GetEntitySlot(p);if(id<0||id>=DESKTOP_ACTOR_COUNT)return;spzFunnelPlayerOwner[id]=RSDK.GetEntitySlot(value)+1;p->onGround=false;p->nextAirState=p->nextGroundState=StateMachine_None;p->collisionFlagV=p->collisionFlagH=0;}
void Desktop_SPZLottoCapture(void*machine,EntityPlayer*p){if(!ready||!spz2Owns(machine))return;int id=RSDK.GetEntitySlot(p);if(id<0||id>=DESKTOP_ACTOR_COUNT)return;spzLottoPlayerOwner[id]=RSDK.GetEntitySlot(machine)+1;p->onGround=false;p->nextAirState=p->nextGroundState=StateMachine_None;p->collisionFlagV=p->collisionFlagH=0;p->angle=p->rotation=p->collisionMode=0;}
static void spzCableChild(void*parent,void*child){int p=RSDK.GetEntitySlot(parent),c=RSDK.GetEntitySlot(child);spzCableOrigin[c]=spzChildRoot[p]?spzCableOrigin[p]:p;cpzSourceAct[c]=cpzSourceAct[p];cpzSourceID[c]=cpzSourceID[p];cpzSourceX[c]=cpzSourceX[p];cpzSourceY[c]=cpzSourceY[p];}
void Desktop_SPZLineBounds(int x,int y,int x2,int y2){if(!ready||!cpzOwns(SceneInfo->entity))return;int l=(MIN(x,x2)>>16)-ScreenInfo->position.x-2,t=(MIN(y,y2)>>16)-ScreenInfo->position.y-2,r=(MAX(x,x2)>>16)-ScreenInfo->position.x+3,b=(MAX(y,y2)>>16)-ScreenInfo->position.y+3;markSpriteTiles(l,t,r,b);spriteBounds.left=MIN(spriteBounds.left,l);spriteBounds.top=MIN(spriteBounds.top,t);spriteBounds.right=MAX(spriteBounds.right,r);spriteBounds.bottom=MAX(spriteBounds.bottom,b);}
void*Desktop_SPZCableNode(void*value,int requested){
 Entity*e=value;if(!ready||!cpzOwns(e))return requested>=0&&requested<ENTITY_COUNT?RSDK_GET_ENTITY_GEN(requested):NULL;int slot=RSDK.GetEntitySlot(e),base=spzChildRoot[slot]?spzCableOrigin[slot]:slot,source=cpzSourceID[slot]+requested-base;
 if(!cpzSourceAct[slot])return NULL;
 for(int n=0;n<cpzAdvancedCount;n++){CPZAdvancedObject*r=&cpzAdvanced[n];if(r->act==5&&r->source==source&&cpzSameSourceGroup(slot,r->slot)&&cpzAdvancedLive(r)&&RSDK_GET_ENTITY_GEN(r->slot)->classID==CableWarp->classID)return RSDK_GET_ENTITY_GEN(r->slot);}return NULL;
}
static void spz2Release(EntityPlayer*);
void Desktop_SPZCableAbort(void*value){EntityCableWarp*c=value;if(!ready||!cpzOwns((Entity*)c))return;spz2Release(c->player);int slot=RSDK.GetEntitySlot(c);destroyEntity(c);cpzNativeClasses[slot]=0;spzPresetCreated(slot);}
static void spz2Release(EntityPlayer*p){spzReleasePlayer(p);if(!p||p->classID!=Player->classID||p->deathType)return;p->drawFX&=~FX_SCALE;p->scale.x=p->scale.y=512;p->direction&=FLIP_X;p->angle=p->rotation=p->collisionMode=0;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);}
static void spz2Detach(Entity*e){
 if(!spz2Owns(e))return;int slot=RSDK.GetEntitySlot(e);
 if(Funnel&&e->classID==Funnel->classID){EntityFunnel*f=(void*)e;for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)if(f->activePlayers&(1<<n))spz2Release(RSDK_GET_ENTITY(n,Player));f->activePlayers=0;RSDK.StopSfx(Funnel->sfxFunnel);}
 if(PathInverter&&e->classID==PathInverter->classID){EntityPathInverter*p=(void*)e;for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){if(p->playerPtrs[n])spz2Release(p->playerPtrs[n]);p->playerPtrs[n]=NULL;}}
 if(CableWarp&&e->classID==CableWarp->classID){EntityCableWarp*c=(void*)e;if(c->type==CABLEWARP_TRANSPORT){spz2Release(c->player);c->player=NULL;}else for(int s=TEMPENTITY_START;s<ENTITY_COUNT;s++){EntityCableWarp*child=RSDK_GET_ENTITY(s,CableWarp);if(child->classID==CableWarp->classID&&spzChildRoot[s]==slot+1&&spzLiveSlot(s)){spz2Release(child->player);destroyEntity(child);cpzNativeClasses[s]=0;spzPresetCreated(s);}}}
 if(LottoMachine&&e->classID==LottoMachine->classID){EntityLottoMachine*m=(void*)e;for(int n=0;n<m->playerCount;n++)if(m->playerPtrs[n]){LottoMachine->activePlayers&=~(1<<RSDK.GetEntitySlot(m->playerPtrs[n]));spz2Release(m->playerPtrs[n]);m->playerPtrs[n]=NULL;}spzLottoNeedsReset[slot]=1;spzLottoCycleCompleted[slot]=0;m->playerCount=m->timer=m->collectedBallCount=0;m->state=LottoMachine_State_Startup;for(int s=TEMPENTITY_START;s<ENTITY_COUNT;s++)if(spzChildRoot[s]==slot+1&&spzLiveSlot(s)){spz2Detach(RSDK_GET_ENTITY_GEN(s));destroyEntity(RSDK_GET_ENTITY_GEN(s));cpzNativeClasses[s]=0;spzPresetCreated(s);}}
}
static void spz2Translate(Entity*e,int dx,int dy){
 if(!spz2Owns(e))return;
#define SPZ2_MOVE(v) do{(v).x+=dx;(v).y+=dy;}while(0)
 if(PimPom&&e->classID==PimPom->classID)SPZ2_MOVE(((EntityPimPom*)e)->drawPos);
 if(LottoBall&&e->classID==LottoBall->classID)SPZ2_MOVE(((EntityLottoBall*)e)->startPos);
 if(FilmReel&&e->classID==FilmReel->classID){EntityFilmReel*r=(void*)e;SPZ2_MOVE(r->drawPos);SPZ2_MOVE(r->endPos);SPZ2_MOVE(r->lastPos);}
#undef SPZ2_MOVE
}
static int spz2AfterCreate(DesktopCPZPreset*p,int variant,int slot){
 if(!strcmp(p->name,"SPZ2:PathInverter")){int present=0;for(int n=0;n<spzInverterCount;)if(!spz2Owns(RSDK_GET_ENTITY_GEN(spzInverters[n]))||RSDK_GET_ENTITY_GEN(spzInverters[n])->classID!=PathInverter->classID)spzInverters[n]=spzInverters[--spzInverterCount];else{present|=spzInverters[n]==slot;n++;}if(!present)spzInverters[spzInverterCount++]=slot;}
 if(!strcmp(p->name,"SPZ2:FilmReel")){EntityFilmReel*r=RSDK_GET_ENTITY(slot,FilmReel);r->moveCamera=false;int present=0;for(int n=0;n<spzReelCount;)if(!spz2Owns(RSDK_GET_ENTITY_GEN(spzReels[n]))||RSDK_GET_ENTITY_GEN(spzReels[n])->classID!=FilmReel->classID)spzReels[n]=spzReels[--spzReelCount];else{present|=spzReels[n]==slot;n++;}if(!present)spzReels[spzReelCount++]=slot;}
 if(!strcmp(p->name,"SPZ2:LottoMachine")){
  int(*parts)(int,int*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorSPZ2LottoParts"),(*create)(int,int,int,int,int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorNativeSourceCreate");int data[128*3],count=parts?parts(variant,data,128):0;if(!count||!create)return 0;int live=0;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)live+=RSDK_GET_ENTITY_GEN(n)->classID!=0;int f=spzLottoFunnelSlot[slot]-1,needsFunnel=!(f>=0&&spzLiveSlot(f)&&spzChildRoot[f]==slot+1&&RSDK_GET_ENTITY_GEN(f)->classID==Funnel->classID);if(live+count+needsFunnel>DESKTOP_SPAWN_LIMIT)return 0;int original[4];int(*info)(const char*,int,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorNativeObjectInfo");info(p->name,variant,original);Entity*root=RSDK_GET_ENTITY_GEN(slot);int dx=root->position.x-original[2],dy=root->position.y-original[3];
  for(int n=0;n<count;n++){if(!desktopSpawnAllowed())return 0;int at=SceneInfo->createSlot;spzPresetCreated(at);if(create(5,data[n*3],LottoBall->classID,at,data[n*3+1]+dx,data[n*3+2]+dy)<0)return 0;Desktop_SPZChild(root,RSDK_GET_ENTITY_GEN(at));}
 }
 if(!strcmp(p->name,"SPZ2:LottoMachine")){spzLottoNeedsReset[slot]=0;spzLottoRetryAt[slot]=0;if(!spz2LottoFunnel(RSDK_GET_ENTITY(slot,LottoMachine),variant))return 0;}
 return 1;
}
static void spz2Tick(void){
 static void(*reels)(int*,int);if(!ready)return;if(!reels)reels=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorSPZ2Reels");if(!reels)return;static int data[ENTITY_COUNT*2],previous;
 int count=0;if(!nativeBossMode())for(int n=0;n<spzReelCount;){EntityFilmReel*r=RSDK_GET_ENTITY(spzReels[n],FilmReel);if(!spz2Owns((Entity*)r)||r->classID!=FilmReel->classID){spzReels[n]=spzReels[--spzReelCount];continue;}if(!Desktop_ItemHeld(r)){data[count*2]=r->position.x>>16;data[count*2+1]=r->position.y>>16;count++;}n++;}
 if(count||previous)reels(data,count);previous=count;
 static void(*inverters)(int*,int);static int oldInverters;if(!inverters)inverters=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorSPZ2Inverters");int blocks[ENTITY_COUNT*4],used=0;for(int n=0;n<spzInverterCount;){EntityPathInverter*p=RSDK_GET_ENTITY(spzInverters[n],PathInverter);if(!spz2Owns((Entity*)p)||p->classID!=PathInverter->classID){spzInverters[n]=spzInverters[--spzInverterCount];continue;}if(!Desktop_ItemHeld(p)){blocks[used*4]=p->position.x>>16;blocks[used*4+1]=p->position.y>>16;blocks[used*4+2]=p->size.x;blocks[used*4+3]=p->size.y;used++;}n++;}if(inverters&&(used||oldInverters))inverters(blocks,used);oldInverters=used;
}
int Desktop_SPZ2Update(void*value){
 static int running;if(running||!ready||!spz2Owns(value))return 0;Entity*e=value;int slot=RSDK.GetEntitySlot(e);if(Desktop_LevelObjectSuspended(e))return 1;if(spz2LottoFadeTick(e))return 1;
 if(spzChildRoot[slot]&&!spzLiveSlot(spzChildRoot[slot]-1)){if(CableWarp&&e->classID==CableWarp->classID)spz2Release(((EntityCableWarp*)e)->player);destroyEntity(e);cpzNativeClasses[slot]=0;spzPresetCreated(slot);return 1;}
 if(LottoMachine&&e->classID==LottoMachine->classID&&spzLottoNeedsReset[slot]&&!spz2AfterCreate(&cpzPresets[nativePresetKind[slot]],cpzNativeVariants[slot],slot)){spz2Detach(e);return 1;}
 if(CableWarp&&e->classID==CableWarp->classID){EntityCableWarp*c=(void*)e;if(c->type==CABLEWARP_TRANSPORT){int root=spzChildRoot[slot]-1;int needs=c->state==CableWarp_StateTransport_Enter||c->state==CableWarp_StateTransport_MoveToNextNode||c->state==CableWarp_StateTransport_EndNode;if(root<0||!cpzOwns(RSDK_GET_ENTITY_GEN(root))||frames-spzChildBorn[slot]>1200||needs&&!Desktop_SPZCableNode(c,c->nextSlot)){spz2Release(c->player);destroyEntity(c);cpzNativeClasses[slot]=0;spzPresetCreated(slot);return 1;}}}
 int bounds[DESKTOP_ACTOR_COUNT];EntityCamera*cameras[DESKTOP_ACTOR_COUNT];for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){bounds[n]=Zone->cameraBoundsB[n];EntityPlayer*p=RSDK_GET_ENTITY(n,Player);cameras[n]=p->camera;p->camera=NULL;}int cy=Camera->centerBounds.y;running=1;
#define SPZ2_UPDATE(n) if(n&&e->classID==n->classID)n##_Update();else
 SPZ2_UPDATE(PimPom) SPZ2_UPDATE(Funnel) SPZ2_UPDATE(PathInverter) SPZ2_UPDATE(LottoMachine) SPZ2_UPDATE(LottoBall) SPZ2_UPDATE(FilmReel) SPZ2_UPDATE(EggTV) SPZ2_UPDATE(CableWarp) {}
#undef SPZ2_UPDATE
 running=0;Camera->centerBounds.y=cy;for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){Zone->cameraBoundsB[n]=bounds[n];RSDK_GET_ENTITY(n,Player)->camera=cameras[n];}
 if(e->classID==LottoBall->classID&&((EntityLottoBall*)e)->isUIBall)((EntityLottoBall*)e)->isVisible[0]=true;
 if(e->classID==LottoMachine->classID){EntityLottoMachine*m=(void*)e;spz2LottoLifecycle(m);for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)if(spzLottoPlayerOwner[n]==slot+1&&!(LottoMachine->activePlayers&(1<<n)))spzLottoPlayerOwner[n]=0;for(int n=0;n<m->playerCount;n++)if(m->playerPtrs[n]){int id=RSDK.GetEntitySlot(m->playerPtrs[n]);if(id>=0&&id<DESKTOP_ACTOR_COUNT&&(LottoMachine->activePlayers&(1<<id)))spzLottoPlayerOwner[id]=slot+1;}}
 return 1;
}
int Desktop_SPZ2LottoStatic(void){
 if(!ready||!LottoMachine||SPZ2Setup)return 0;const int delays[]={30,9,6,6,6,9,30,9,6,6,6,9};int t=frames%132,frame=0;for(;frame<11&&t>=delays[frame];frame++)t-=delays[frame];LottoMachine->shineAnimator.frameID=frame;
 foreach_all(LottoMachine,m){if(spz2Owns((Entity*)m)){int slot=RSDK.GetEntitySlot(m);RSDK.AddDrawListRef(Zone->objectDrawGroup[0],slot);RSDK.AddDrawListRef(m->drawGroupHigh,slot);}}return 1;
}
static int spz2Preview(DesktopCPZPreset*p,int variant,Entity*preview){
 if(strncmp(p->name,"SPZ2:",5))return 0;Entity*saved=SceneInfo->entity;
#define SPZ2_PREVIEW(n,...) if(!strcmp(nativePresetClass(p),#n)){Entity##n object={0};object.classID=DebugMode->classID;object.position=preview->position;object.direction=preview->direction;SceneInfo->entity=(Entity*)&object;__VA_ARGS__;n##_Create(NULL);n##_Draw();SceneInfo->entity=saved;return 1;}
 SPZ2_PREVIEW(PimPom,object.type=cpzPresetValue(p,variant,"type",0);object.color=cpzPresetValue(p,variant,"color",0);object.moveType=cpzPresetValue(p,variant,"moveType",0);object.amplitude=(Vector2){cpzPresetValue(p,variant,"amplitude",0),cpzPresetValue(p,variant,"amplitude",1)};object.speed=cpzPresetValue(p,variant,"speed",0);object.angle=cpzPresetValue(p,variant,"angle",0);object.length=cpzPresetValue(p,variant,"length",0);object.gap=cpzPresetValue(p,variant,"gap",0);object.spinSpeed=cpzPresetValue(p,variant,"spinSpeed",0);)
 SPZ2_PREVIEW(PathInverter,object.type=0;)
 SPZ2_PREVIEW(LottoBall,object.type=cpzPresetValue(p,variant,"type",0);object.lottoNum=cpzPresetValue(p,variant,"lottoNum",0);)
 SPZ2_PREVIEW(FilmReel,object.pathSize=(Vector2){cpzPresetValue(p,variant,"pathSize",0),cpzPresetValue(p,variant,"pathSize",1)};object.spinDirection=cpzPresetValue(p,variant,"spinDirection",0);)
 SPZ2_PREVIEW(EggTV,object.size=(Vector2){cpzPresetValue(p,variant,"size",0),cpzPresetValue(p,variant,"size",1)};object.drawOverTV=cpzPresetValue(p,variant,"drawOverTV",0);)
 if(!strcmp(nativePresetClass(p),"Funnel")){EntityFunnel object={0};object.classID=DebugMode->classID;object.position=preview->position;SceneInfo->entity=(Entity*)&object;Funnel_Create(NULL);int group=SceneInfo->currentDrawGroup;SceneInfo->currentDrawGroup=Zone->objectDrawGroup[0];Funnel_Draw();SceneInfo->currentDrawGroup=object.drawGroup;Funnel_Draw();SceneInfo->currentDrawGroup=group;SceneInfo->entity=saved;return 1;}
 if(!strcmp(nativePresetClass(p),"LottoMachine")){EntityLottoMachine object={0};object.classID=DebugMode->classID;object.position=preview->position;SceneInfo->entity=(Entity*)&object;LottoMachine_Create(NULL);int group=SceneInfo->currentDrawGroup;SceneInfo->currentDrawGroup=Zone->objectDrawGroup[0];LottoMachine_Draw();SceneInfo->currentDrawGroup=object.drawGroup;LottoMachine_Draw();SceneInfo->currentDrawGroup=object.drawGroupHigh;LottoMachine_Draw();SceneInfo->currentDrawGroup=group;int(*fi)(int,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorSPZ2LottoFunnel"),fd[3];if(fi&&fi(variant,fd)){EntityFunnel f={0};f.classID=DebugMode->classID;f.position=(Vector2){preview->position.x+fd[1],preview->position.y+fd[2]};SceneInfo->entity=(Entity*)&f;Funnel_Create(NULL);SceneInfo->currentDrawGroup=Zone->objectDrawGroup[0];Funnel_Draw();SceneInfo->currentDrawGroup=f.drawGroup;Funnel_Draw();SceneInfo->currentDrawGroup=group;}SceneInfo->entity=saved;return 1;}
#undef SPZ2_PREVIEW
 return 0;
}
#include "DesktopSPZ2PlatformGroup.inc"

// A mode transition restores old actors into these same slots. Release script
// references first so the old roster cannot inherit a temporary CPU's capture.
static void autoReleaseNativeCaptures(void){unsigned mask=(1u<<autoCount)-1;for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);if(!cpzOwns(e))continue;if(LottoMachine&&e->classID==LottoMachine->classID){EntityLottoMachine*m=(void*)e;int captured=0;for(int n=0;n<m->playerCount;n++)if(m->playerPtrs[n]){int id=RSDK.GetEntitySlot(m->playerPtrs[n]);captured|=id>=0&&id<autoCount;}if(captured)spz2Detach(e);}else if(Funnel&&e->classID==Funnel->classID&&(((EntityFunnel*)e)->activePlayers&mask))spz2Detach(e);else if(StickyPlatform&&e->classID==StickyPlatform->classID){EntityStickyPlatform*s=(void*)e;desktopObjectReleasePlayers(s->activePlayers&mask);s->activePlayers&=~mask;}else if(DNARiser&&e->classID==DNARiser->classID){EntityDNARiser*d=(void*)e;desktopObjectReleasePlayers(d->activePlayers&mask);d->activePlayers&=~mask;}}for(int n=0;n<autoCount;n++)spzLottoPlayerOwner[n]=spzFunnelPlayerOwner[n]=0;}
