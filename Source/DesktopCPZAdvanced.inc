// Advanced chunks retain native object identity separately from runtime slots.
// This lets sequential transport nodes link across adjacent source chunks.
typedef struct{int owner,act,source,slot,cls,x,y,seen;}CPZAdvancedObject;
static CPZAdvancedObject cpzAdvanced[384];static int cpzAdvancedCount,cpzAdvancedLinksDirty;
static uint32 cpzAdvancedRevision;
static int cpzSourceAct[ENTITY_COUNT],cpzSourceID[ENTITY_COUNT],cpzSourceX[ENTITY_COUNT],cpzSourceY[ENTITY_COUNT];
static int cpzTubeActorTouch[DESKTOP_ACTOR_COUNT],cpzTubeActorAct[DESKTOP_ACTOR_COUNT],cpzTubeActorX[DESKTOP_ACTOR_COUNT],cpzTubeActorY[DESKTOP_ACTOR_COUNT];
static int cpzAdvancedLive(CPZAdvancedObject*r){Entity*e=RSDK_GET_ENTITY_GEN(r->slot);return e->classID==r->cls&&cpzOwns(e)&&cpzSourceAct[r->slot]==r->act&&cpzSourceID[r->slot]==r->source;}
static void cpzAdvancedResetSlot(int slot){if(slot>=0&&slot<ENTITY_COUNT){if(cpzSourceAct[slot])cpzAdvancedLinksDirty=1;cpzSourceAct[slot]=cpzSourceID[slot]=0;}}
static void cpzAdvancedTranslateSlot(int slot,int dx,int dy){if(slot>=0&&slot<ENTITY_COUNT&&cpzSourceAct[slot]){cpzSourceX[slot]+=dx;cpzSourceY[slot]+=dy;cpzAdvancedLinksDirty=1;}}
static void cpzTransportRelease(EntityPlayer*p){if(p&&p->classID==Player->classID&&p->state==Player_State_TransportTube){p->state=Player_State_Air;p->interaction=true;p->tileCollisions=TILECOLLISION_DOWN;p->drawGroup=Zone->playerDrawGroup[0];p->onGround=false;p->velocity=(Vector2){0,0};int n=RSDK.GetEntitySlot(p);if(TransportTube&&n>=0&&n<DESKTOP_ACTOR_COUNT)TransportTube->nextSlot[n]=0;}}
static void cpzAdvancedRelease(void){
 terrainNativeClearDebris();
 for(int n=0;n<cpzAdvancedCount;n++){CPZAdvancedObject*r=&cpzAdvanced[n];Entity*e=RSDK_GET_ENTITY_GEN(r->slot);if(cpzAdvancedLive(r)){desktopLevelObjectDelete(e);destroyEntity(e);}cpzSourceAct[r->slot]=cpzSourceID[r->slot]=0;}
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)if(cpzTubeActorAct[n]){cpzTransportRelease(RSDK_GET_ENTITY(n,Player));cpzTubeActorAct[n]=0;}
 cpzAdvancedCount=0;cpzAdvancedRevision=0;
}
static int cpzSameSourceGroup(int a,int b){return cpzSourceAct[a]&&cpzSourceAct[a]==cpzSourceAct[b]&&cpzSourceX[a]==cpzSourceX[b]&&cpzSourceY[a]==cpzSourceY[b];}
int Desktop_CPZSyringeLinked(void*platform,void*syringe){
 if(!ready||nativeBossMode())return 1;int a=RSDK.GetEntitySlot(platform),b=RSDK.GetEntitySlot(syringe);
 if(cpzOwns(platform)!=cpzOwns(syringe))return 0;if(!cpzOwns(platform))return 1;
 return cpzSameSourceGroup(a,b)||!cpzSourceAct[a]&&!cpzSourceAct[b];
}
static void cpzAdvancedDirty(void){cpzAdvancedLinksDirty=1;}
static void cpzAdvancedBind(void){
 static int syringes[ENTITY_COUNT];int count=0;
 for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++){EntitySyringe*s=RSDK_GET_ENTITY(slot,Syringe);if(Syringe&&s->classID==Syringe->classID&&cpzOwns((Entity*)s)&&s->tag)syringes[count++]=slot;}
 for(int slot=TEMPENTITY_START;slot<ENTITY_COUNT;slot++){
  EntityTippingPlatform*t=RSDK_GET_ENTITY(slot,TippingPlatform);if(!TippingPlatform||t->classID!=TippingPlatform->classID||!cpzOwns((Entity*)t)||t->bossID<=2)continue;
  t->syringe=NULL;int nearest=INT_MAX;
  for(int j=0;j<count;j++){EntitySyringe*s=RSDK_GET_ENTITY(syringes[j],Syringe);if(s->tag!=t->bossID||!Desktop_CPZSyringeLinked(t,s))continue;int x=(t->position.x-s->position.x)>>16,y=(t->position.y-s->position.y)>>16,d=x*x+y*y;if(d>=nearest)continue;nearest=d;t->syringe=s;}
  if(t->syringe){t->stateCollide=Platform_Collision_Solid;t->collision=PLATFORM_C_SOLID;t->updateRange.x=abs(t->position.x-t->syringe->position.x)+fixed(64);t->updateRange.y=abs(t->position.y-t->syringe->position.y)+fixed(64);}
 }
 cpzAdvancedLinksDirty=0;
}
static int cpzAdvancedClass(const char*name){
#define TERRAIN_CLASS(n) if(!strcmp(name,#n)&&n)return n->classID;
 TERRAIN_CLASS(TransportTube) TERRAIN_CLASS(BreakableWall) TERRAIN_CLASS(CollapsingPlatform) TERRAIN_CLASS(ForceUnstick) TERRAIN_CLASS(InvisibleBlock) TERRAIN_CLASS(SpinBooster) TERRAIN_CLASS(ForceSpin) TERRAIN_CLASS(SpikeLog) TERRAIN_CLASS(CableWarp) TERRAIN_CLASS(PathInverter)
#undef TERRAIN_CLASS
 return 0;
}
static void cpzAdvancedTick(void){
 if(!ready||nativeBossMode()||!editorGeometryRevision||!editorFeatures)return;
 static int(*regions)(int*,int),(*create)(int,int,int,int,int,int);static const char*(*info)(int,int,int*);static int bound;
 if(!bound){bound=1;HMODULE m=GetModuleHandle(NULL);regions=(void*)GetProcAddress(m,"Desktop_EditorNativeRegions");create=(void*)GetProcAddress(m,"Desktop_EditorNativeSourceCreate");info=(void*)GetProcAddress(m,"Desktop_EditorNativeSourceInfo");}
 if(!regions||!create||!info)return;
 uint32 revision=editorGeometryRevision();
 if(revision!=cpzAdvancedRevision){
  int data[384*8],count=regions(data,384);for(int n=0;n<cpzAdvancedCount;n++)cpzAdvanced[n].seen=0;
  for(int n=0;n<count;n++){
   int*f=data+n*8,found=-1;for(int j=0;j<cpzAdvancedCount;j++)if(!cpzAdvanced[j].seen&&cpzAdvanced[j].owner==f[0]&&cpzAdvanced[j].act==f[1]&&cpzAdvanced[j].source==f[2]){found=j;break;}
   // Owner promotion is a presentation change. Preserve an existing instance
   // when moving a chunk promotes its owner, rather than resetting its script.
   if(found<0){int nearest=INT_MAX;for(int j=0;j<cpzAdvancedCount;j++){CPZAdvancedObject*r=&cpzAdvanced[j];if(r->seen||r->act!=f[1]||r->source!=f[2])continue;int present=0;for(int k=0;k<count;k++)present|=data[k*8]==r->owner;if(present)continue;int d=abs(r->x-f[3])+abs(r->y-f[4]);if(d<nearest){nearest=d;found=j;}}}
   if(found>=0){CPZAdvancedObject*r=&cpzAdvanced[found];Entity*e=RSDK_GET_ENTITY_GEN(r->slot);int dx=fixed(f[3]-r->x),dy=fixed(f[4]-r->y);if((dx||dy)&&cpzAdvancedLive(r)){translateItem(e,dx,dy);}terrainContext[r->slot].dx+=dx>>16;terrainContext[r->slot].dy+=dy>>16;terrainContext[r->slot].owner=f[0];r->owner=f[0];r->x=f[3];r->y=f[4];r->seen=1;continue;}
   if(cpzAdvancedCount>=384||!desktopSpawnAllowed())continue;
   int original[2];const char*name=info(f[1],f[2],original);if(!name)continue;int cls=cpzAdvancedClass(name);if(!cls)continue;
   int slot=SceneInfo->createSlot;uint16 frames=Platform->aniFrames;Platform->aniFrames=cpzPlatformFrames;
   terrainContext[slot]=(DesktopTerrainContext){cls,f[0],f[1],f[3]-(original[0]>>16),f[4]-(original[1]>>16)};
   int created=create(f[1],f[2],cls,slot,fixed(f[3]),fixed(f[4]));Platform->aniFrames=frames;if(created<0)continue;
   cpzNativeClasses[slot]=cls;cpzTubeOwner[slot]=0;cpzSourceAct[slot]=f[1];cpzSourceID[slot]=f[2];cpzSourceX[slot]=fixed(f[3])-original[0];cpzSourceY[slot]=fixed(f[4])-original[1];if(f[1]==5)spzRemember(slot);
   cpzAdvanced[cpzAdvancedCount++]=(CPZAdvancedObject){f[0],f[1],f[2],slot,cls,f[3],f[4],1};
  }
  for(int n=0;n<cpzAdvancedCount;){CPZAdvancedObject*r=&cpzAdvanced[n];if(r->seen){n++;continue;}Entity*e=RSDK_GET_ENTITY_GEN(r->slot);if(cpzAdvancedLive(r)){desktopLevelObjectDelete(e);destroyEntity(e);}cpzSourceAct[r->slot]=cpzSourceID[r->slot]=0;cpzAdvanced[n]=cpzAdvanced[--cpzAdvancedCount];}
  cpzAdvancedRevision=revision;cpzAdvancedLinksDirty=1;
 }
 if(cpzAdvancedLinksDirty)cpzAdvancedBind();
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)if(cpzTubeActorAct[n]&&frames-cpzTubeActorTouch[n]>300){cpzTransportRelease(RSDK_GET_ENTITY(n,Player));cpzTubeActorAct[n]=0;}
}
void*Desktop_CPZTransportTarget(void*value,int delta){
 Entity*e=value;int slot=RSDK.GetEntitySlot(e);if(!ready||!cpzOwns(e)||!cpzSourceAct[slot])return RSDK_GET_ENTITY_GEN(slot+delta);
 for(int n=0;n<cpzAdvancedCount;n++){int target=cpzAdvanced[n].slot;Entity*t=RSDK_GET_ENTITY_GEN(target);if(cpzSourceID[target]==cpzSourceID[slot]+delta&&cpzSameSourceGroup(slot,target)&&t->classID==TransportTube->classID&&cpzOwns(t))return t;}return NULL;
}
void Desktop_CPZTransportTouch(void*value){
 Entity*e=value;if(!ready||!cpzOwns(e))return;int slot=RSDK.GetEntitySlot(e);if(!cpzSourceAct[slot])return;
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);int x=(p->position.x-e->position.x)>>16,y=(p->position.y-e->position.y)>>16;if(p->classID==Player->classID&&p->state==Player_State_TransportTube&&x*x+y*y<0xC0){cpzTubeActorTouch[n]=frames;cpzTubeActorAct[n]=cpzSourceAct[slot];cpzTubeActorX[n]=cpzSourceX[slot];cpzTubeActorY[n]=cpzSourceY[slot];}}
}

