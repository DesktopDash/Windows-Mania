// Native stage objects with desktop-safe entry/exit handling. No stage transitions.
static void desktopSignState(void);
static void desktopSignSpin(void);
static void desktopSignFalling(void);
static void desktopSignLaunched(void);
static void desktopSignWaitGround(void);
static void desktopSignDone(void){RSDK_THIS(SignPost);RSDK.ProcessAnimation(&self->facePlateAnimator);}
static void desktopSignRemember(EntitySignPost*s){
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)s->playerPosStore[n]=RSDK_GET_ENTITY(n,Player)->position;
 s->vsBoundsOffset=s->position;
}
static EntitySignPost*desktopSignCreate(int x,int y){
 EntitySignPost*s=CREATE_ENTITY(SignPost,NULL,fixed(x),fixed(y));
 s->state=desktopSignState;s->active=ACTIVE_NORMAL;s->spawnedByDebugMode=false;
 s->rotation=s->angle=0;s->spinCount=8;s->spinSpeed=0x3000;s->maxAngle=0x10000;
 desktopSignRemember(s);return s;
}
static void desktopSignPreview(void){DebugMode->itemTypeCount=4;SignPost_DebugDraw();}
static void desktopSignSpawn(void){RSDK_THIS(DebugMode);EntitySignPost*s=desktopSignCreate(self->position.x>>16,self->position.y>>16);s->unused1=DebugMode->itemType%4;}
static void desktopSignRegister(void){
 int id=attachObject?attachObject("SignPost","GHZ1"):0;
 if(id>0&&SignPost&&SignPost->aniFrames!=(uint16)-1){
  externalClass[id]=1;int found=0;
  for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==id){DebugMode->draw[n]=desktopSignPreview;DebugMode->spawn[n]=desktopSignSpawn;extraItemNames[n]="End-of-level signpost";found=1;}
  if(!found){int n=DebugMode->itemCount;DebugMode_AddObject(id,desktopSignPreview,desktopSignSpawn);extraItemNames[n]="End-of-level signpost";}
 }
}
static void desktopSignState(void){
 RSDK_THIS(SignPost);
 if(Desktop_ItemHeld(self)||self->vsBoundsOffset.x!=self->position.x||self->vsBoundsOffset.y!=self->position.y||DebugMode->debugActive||editorMode||lifecycleMode||boss.kind||bossRush||bossCelebration||nativeBossParentActive()){
  desktopSignRemember(self);return;
 }
 int winner=-1;
 for(int n=0;n<DESKTOP_PARTY_COUNT;n++){
  EntityPlayer*p=RSDK_GET_ENTITY(n,Player);
  if(combatAlive(p)&&p->interaction&&(n==0||Desktop_IsControlled(p)||(n==1&&buddyCharacter&&!Desktop_IsOpponent(p)))&&((self->playerPosStore[n].x<=self->position.x&&p->position.x>self->position.x)||(self->playerPosStore[n].x>=self->position.x&&p->position.x<self->position.x))&&abs(p->position.x-self->playerPosStore[n].x)<fixed(worldW/2)&&abs(p->position.y-self->position.y)<fixed(80)){winner=n;break;}
 }
 desktopSignRemember(self);
 if(winner<0)return;
 EntityPlayer*p=RSDK_GET_ENTITY(winner,Player);int face=0;
 switch(p->characterID){case ID_TAILS:face=SIGNPOSTANI_TAILS;break;case ID_KNUCKLES:face=SIGNPOSTANI_KNUX;break;case ID_MIGHTY:face=SIGNPOSTANI_MIGHTY;break;case ID_RAY:face=SIGNPOSTANI_RAY;break;}
 RSDK.SetSpriteAnimation(SignPost->aniFrames,face,&self->facePlateAnimator,true,0);
 self->activePlayers=1<<winner;RSDK.PlaySfx(SignPost->sfxSignPost,false,255);self->state=desktopSignSpin;
 if(self->unused1&2){int speed=MAX(fixed(4),abs(p->onGround?p->groundVel:p->velocity.x));self->velocity.x=0;self->velocity.y=-(speed>>1);self->gravityStrength=MAX(1,speed/96);self->state=desktopSignLaunched;}
 logLine("SIGNPOST crossed; native spin started");
}
static void desktopSignSpin(void){
 RSDK_THIS(SignPost);if(Desktop_ItemHeld(self))return;
 SignPost_HandleSpin();if(desktopSpawnAllowed())SignPost_HandleSparkles();RSDK.ProcessAnimation(&self->facePlateAnimator);
 if(!self->spinCount){
  self->type=SIGNPOST_DECOR;self->state=(self->unused1&1)?desktopSignDone:desktopSignWaitGround;
  if(self->state==desktopSignWaitGround)desktopSignWaitGround();
 }
}
static void desktopSignWaitGround(void){
 RSDK_THIS(SignPost);RSDK.ProcessAnimation(&self->facePlateAnimator);
 if(Desktop_ItemHeld(self)||DebugMode->debugActive||editorMode||boss.kind||bossRush||bossCelebration||nativeBossParentActive()||lifecycleMode)return;
 int landed=0,living=0;for(int n=0;n<DESKTOP_PARTY_COUNT;n++)if(self->activePlayers&(1<<n)){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(combatAlive(p)){living=1;landed|=p->onGround&&p->collisionMode==CMODE_FLOOR;}}
 if(!living){self->state=desktopSignDone;return;}if(!landed)return;
   self->state=desktopSignDone;bossCelebration=1;bossVictoryBeginMode(1);musicFadeTicks=musicFadeIn=0;
   Music_ClearMusicStack();destroyEntitySlot(SLOT_MUSIC);originalStopChannel(0);Music->activeTrack=TRACK_ACTCLEAR;Music->channelID=0;globals->suppressAutoMusic=true;musicPlayingKind=2;
   originalPlayStream("ActClear.ogg",0,0,0,true);RSDK.SetChannelAttributes(0,musicEnabled?1.0f:effectsEnabled?0.5f:0,0,1);
   logLine("SIGNPOST grounded finish; shared victory, super forms removed, release after jingle");
}
static void desktopSignLaunched(void){
 RSDK_THIS(SignPost);if(Desktop_ItemHeld(self)||DebugMode->debugActive||editorMode||lifecycleMode)return;
 SignPost_HandleSpin();if(desktopSpawnAllowed())SignPost_HandleSparkles();RSDK.ProcessAnimation(&self->facePlateAnimator);self->spinCount=16;self->position.y+=self->velocity.y;self->velocity.y+=self->gravityStrength;if(self->velocity.y>=0)self->state=desktopSignFalling;
}
// Native falling-signpost bounce, score and gravity without stage camera/ActClear transitions.
static void desktopSignFalling(void){
 RSDK_THIS(SignPost);if(Desktop_ItemHeld(self)||DebugMode->debugActive||editorMode||lifecycleMode)return;
 for(int n=0;n<DESKTOP_PARTY_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(combatAlive(p)&&p->interaction&&self->velocity.y>=0&&p->velocity.y<0&&p->animator.animationID==ANI_JUMP&&!p->onGround&&Player_CheckCollisionTouch(p,self,&SignPost->hitboxSignPost)){
  self->velocity.x=(self->position.x-p->position.x)>>4;self->velocity.y=-fixed(2);self->activePlayers=1<<n;RSDK.PlaySfx(SignPost->sfxTwinkle,false,255);Player_GiveScore(p,100);
  if(desktopSpawnAllowed()){EntityScoreBonus*score=CREATE_ENTITY(ScoreBonus,NULL,self->position.x,self->position.y);score->drawGroup=Zone->objectDrawGroup[1];score->animator.frameID=0;}
 }}
 SignPost_HandleSpin();if(desktopSpawnAllowed())SignPost_HandleSparkles();RSDK.ProcessAnimation(&self->facePlateAnimator);self->position.x+=self->velocity.x;self->position.y+=self->velocity.y;self->spinCount=16;
 if((self->velocity.x>=0&&(self->position.x>fixed(worldW-32)||RSDK.ObjectTileCollision(self,Zone->collisionLayers,CMODE_LWALL,0,fixed(24),0,true)))||(self->velocity.x<0&&(self->position.x<fixed(32)||RSDK.ObjectTileCollision(self,Zone->collisionLayers,CMODE_RWALL,0,-fixed(24),0,true))))self->velocity.x=-self->velocity.x;
 self->velocity.y+=0xC00;
 if(self->velocity.y>=0&&RSDK.ObjectTileCollision(self,Zone->collisionLayers,CMODE_FLOOR,0,0,fixed(24),true)){
  foreach_active(ItemBox,box){if(box->hidden&&RSDK.CheckObjectCollisionTouchBox(box,&ItemBox->hitboxHidden,self,&SignPost->hitboxItemBox)){RSDK.PlaySfx(SignPost->sfxBubbleBounce,false,255);box->velocity.y=-fixed(5);box->hidden=false;box->state=ItemBox_State_Falling;self->itemBounceCount++;self->velocity.y=-fixed(2);}}
  if(self->velocity.y>=0){RSDK.PlaySfx(SignPost->sfxSlide,false,255);self->spinCount=4;self->velocity.y=0;self->state=desktopSignSpin;}
 }
}

static void desktopChemState(void);
typedef struct{int32 deform[3][34];}DesktopChemicalDeform;
static DesktopChemicalDeform*desktopChemicalDeform[ENTITY_COUNT];
static int desktopChemicalOwned(EntityChemicalPool*p){if(!p)return 0;if(p->state==desktopChemState)return 1;int slot=RSDK.GetEntitySlot(p);return slot>=0&&slot<ENTITY_COUNT&&(Entity*)RSDK_GET_ENTITY_GEN(slot)==(Entity*)p&&p->classID==ChemicalPool->classID&&desktopChemicalDeform[slot]!=NULL;}
static void desktopObjectReleasePlayers(int mask){
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++)if(mask&(1<<n)){
  EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(p->classID!=Player->classID||p->state!=Player_State_Static)continue;
  p->state=Player_State_Air;p->tileCollisions=TILECOLLISION_DOWN;p->drawGroup=Zone->playerDrawGroup[0];p->interaction=true;
  p->nextAirState=p->nextGroundState=StateMachine_None;p->velocity=(Vector2){0,0};p->onGround=false;
 }
}
static void desktopLevelObjectDetach(Entity*e){
 if(!e)return;
 if(StickyPlatform&&e->classID==StickyPlatform->classID){EntityStickyPlatform*s=(void*)e;desktopObjectReleasePlayers(s->activePlayers);s->activePlayers=0;}
 if(DNARiser&&e->classID==DNARiser->classID){
  EntityDNARiser*d=(void*)e;if(d->parent)return;desktopObjectReleasePlayers(d->activePlayers);d->activePlayers=0;
  // Walk the native child chain before the root's entity slot can be reused.
  for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){EntityDNARiser*c=RSDK_GET_ENTITY(slot,DNARiser);if(c!=d&&c->classID==DNARiser->classID&&c->parent==d)destroyEntity(c);}
  d->firstChild=d->child=d->lastChild=d->sibling=NULL;d->position=d->startPos;d->risePos=0;d->state=DNARiser_State_Init;
 }
}
static void desktopLevelObjectDelete(Entity*e){
 if(ChemicalPool&&e->classID==ChemicalPool->classID&&desktopChemicalOwned((void*)e)&&ChemBubble)for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){EntityChemBubble*b=RSDK_GET_ENTITY(n,ChemBubble);if(b->classID==ChemBubble->classID&&b->parent==(EntityChemicalPool*)e)destroyEntity(b);}
 if(ZipLine&&e->classID==ZipLine->classID){desktopObjectReleasePlayers(((EntityZipLine*)e)->activePlayers);((EntityZipLine*)e)->activePlayers=0;}
 cpzPresetDelete(e);desktopLevelObjectDetach(e);int slot=RSDK.GetEntitySlot(e);
 if(slot>=0&&slot<ENTITY_COUNT&&desktopChemicalDeform[slot]){free(desktopChemicalDeform[slot]);desktopChemicalDeform[slot]=NULL;}
}
static void desktopLevelObjectTranslate(Entity*e,int dx,int dy){
 cpzPresetTranslate(e,dx,dy);
 if(ZipLine&&e->classID==ZipLine->classID){EntityZipLine*z=(void*)e;desktopObjectReleasePlayers(z->activePlayers);z->activePlayers=0;z->handlePos.x+=dx;z->handlePos.y+=dy;z->startPos.x+=dx;z->startPos.y+=dy;z->endPos.x+=dx;z->endPos.y+=dy;z->joinPos=(Vector2){0,0};}
 if(StickyPlatform&&e->classID==StickyPlatform->classID){EntityStickyPlatform*s=(void*)e;desktopObjectReleasePlayers(s->activePlayers);s->activePlayers=0;s->centerPos.x+=dx;s->centerPos.y+=dy;}
 if(DNARiser&&e->classID==DNARiser->classID){EntityDNARiser*d=(void*)e;if(!d->parent){desktopObjectReleasePlayers(d->activePlayers);d->activePlayers=0;d->startPos.x+=dx;d->startPos.y+=dy;d->popPos.x+=dx;d->popPos.y+=dy;for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){EntityDNARiser*c=RSDK_GET_ENTITY(slot,DNARiser);if(c->classID==DNARiser->classID&&c->parent==d){c->position.x+=dx;c->position.y+=dy;c->startPos.x+=dx;c->startPos.y+=dy;}}}}
 if(ChemicalPool&&e->classID==ChemicalPool->classID&&desktopChemicalOwned((void*)e)){
  if(ChemBubble)for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){EntityChemBubble*b=RSDK_GET_ENTITY(n,ChemBubble);if(b->classID==ChemBubble->classID&&b->parent==(EntityChemicalPool*)e){b->position.x+=dx;b->position.y+=dy;b->startPos.x+=dx;b->startPos.y+=dy;}}
  EntityChemicalPool*p=(void*)e;p->leftEdge=CLAMP((p->position.x-p->updateRange.x)>>20,0,4094-p->tileSizeX);p->rightEdge=p->leftEdge+p->tileSizeX;p->offsetY+=dy;
  for(int n=0;n<=p->tileSizeX;n++){p->vertices[n*2].y+=dy;p->vertices[n*2+1].y+=dy;}
 }
}
static EntityChemicalPool*desktopChemCreate(int x,int y,int type){
 EntityChemicalPool*p=CREATE_ENTITY(ChemicalPool,NULL,fixed(x),fixed(y));Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)p;
 p->size=(Vector2){fixed(256),fixed(64)};p->type=type;ChemicalPool_Create(NULL);p->hitbox.bottom=32;
 p->leftEdge=CLAMP((p->position.x-p->updateRange.x)>>20,0,4094-p->tileSizeX);p->rightEdge=p->leftEdge+p->tileSizeX;
 int slot=RSDK.GetEntitySlot(p);if(desktopChemicalDeform[slot])free(desktopChemicalDeform[slot]);desktopChemicalDeform[slot]=calloc(1,sizeof(DesktopChemicalDeform));p->active=ACTIVE_BOUNDS;p->offsetY=p->position.y-p->updateRange.y;SceneInfo->entity=save;return p;
}
static void desktopChemState(void){
 RSDK_THIS(ChemicalPool);if(Desktop_ItemHeld(self)||boss.kind||nativeBossParentActive()||lifecycleMode||DebugMode->debugActive||editorMode)return;
 // Each placed pool has independent deformation. Native CPZ shares a stage-wide
 // horizontal table; scope that table so vertically stacked pools do not interact.
 int slot=RSDK.GetEntitySlot(self);DesktopChemicalDeform*d=desktopChemicalDeform[slot];if(!d)d=desktopChemicalDeform[slot]=calloc(1,sizeof(*d));if(!d)return;
 int32 saved[3][34];int count=self->tileSizeX+2;
 for(int i=0;i<count;i++){int at=self->leftEdge+i;saved[0][i]=ChemicalPool->surfaceDeformation[at];saved[1][i]=ChemicalPool->deformTable[at];saved[2][i]=ChemicalPool->impactTable[at];ChemicalPool->surfaceDeformation[at]=d->deform[0][i];ChemicalPool->deformTable[at]=d->deform[1][i];ChemicalPool->impactTable[at]=d->deform[2][i];}
 StateMachine_Run(self->state);
 for(int i=0;i<count;i++){int at=self->leftEdge+i;d->deform[0][i]=ChemicalPool->surfaceDeformation[at];d->deform[1][i]=ChemicalPool->deformTable[at];d->deform[2][i]=ChemicalPool->impactTable[at];ChemicalPool->surfaceDeformation[at]=saved[0][i];ChemicalPool->deformTable[at]=saved[1][i];ChemicalPool->impactTable[at]=saved[2][i];}
}
static int desktopChemicalDraw(EntityChemicalPool*p){
 if(!ready||!desktopChemicalOwned(p)||!compositePixels)return 0;
 int ox=(p->position.x>>16)-ScreenInfo->position.x,oy=ScreenInfo->position.y;
 int left=MAX(0,ox-(p->updateRange.x>>16)),right=MIN(ScreenInfo->size.x,ox+(p->updateRange.x>>16));
 int bottom=MIN(ScreenInfo->size.y,((p->position.y+p->updateRange.y)>>16)-oy),top=bottom;
 if(left>=right||bottom<=0||((p->position.y-p->updateRange.y)>>16)-oy>=ScreenInfo->size.y)return 1;
 for(int x=left;x<right;x++){
  int local=x-ox+(p->updateRange.x>>16),segment=CLAMP(local/16,0,p->tileSizeX-1),fraction=local&15;
  Vector2*a=&p->vertices[segment*2],*b=&p->vertices[(segment+1)*2];
  int y0=((a[0].y+(int64_t)(b[0].y-a[0].y)*fraction/16)>>16)-oy;
  int y1=((a[1].y+(int64_t)(b[1].y-a[1].y)*fraction/16)>>16)-oy;y1=MAX(y0+1,y1);top=MIN(top,y0);
  for(int y=MAX(0,y0);y<bottom;y++){
   int blend=CLAMP((y-y0)*256/(y1-y0),0,256);uint32 c0=p->timer>=1?0xF0F0F0:p->surfaceColors[0],c1=p->timer>=1?0xE0E0E0:p->surfaceColors[2];
   int r=((((c0>>16)&255)*(256-blend)+((c1>>16)&255)*blend)>>8)*192/255;
   int g=((((c0>>8)&255)*(256-blend)+((c1>>8)&255)*blend)>>8)*192/255;
   int blue=(((c0&255)*(256-blend)+(c1&255)*blend)>>8)*192/255;
   int n=y*ScreenInfo->pitch+x;uint16 before=ScreenInfo->frameBuffer[n];uint32 dst=before==0xF81F?0:compositePixel(n,before);
   r+=((dst>>16)&255)*63/255;g+=((dst>>8)&255)*63/255;blue+=(dst&255)*63/255;
   uint16 packed=((r>>3)<<11)|((g>>2)<<5)|(blue>>3);ScreenInfo->frameBuffer[n]=composite565[n]=packed;compositePixels[n]=((uint32)(192+(dst>>24)*63/255)<<24)|(r<<16)|(g<<8)|blue;
  }
 }
 hasCompositePixels=1;top=MAX(0,top);spriteBounds.left=MIN(spriteBounds.left,left);spriteBounds.top=MIN(spriteBounds.top,top);spriteBounds.right=MAX(spriteBounds.right,right);spriteBounds.bottom=MAX(spriteBounds.bottom,bottom);markSpriteTiles(left,top,right,bottom);
 if(p->classID==ChemicalPool->classID&&p->size.x)recordItemBounds((Entity*)p,left,top,right,bottom);return 1;
}
static EntityDNARiser*desktopDNACreate(int x,int y){
 EntityDNARiser*d=CREATE_ENTITY(DNARiser,NULL,fixed(x),fixed(y));d->height=256;d->speed.y=-fixed(6);return d;
}
static void desktopDNAPreview(void){
 RSDK_THIS(DebugMode);DebugMode->itemTypeCount=1;EntityDNARiser d={0};Entity*save=SceneInfo->entity;int group=SceneInfo->currentDrawGroup;
 d.classID=DebugMode->classID;d.position=self->position;d.amplitude=fixed(46);d.bubbleScale=512;RSDK.SetSpriteAnimation(DNARiser->aniFrames,0,&d.bubbleAnimator,true,0);
 SceneInfo->entity=(Entity*)&d;SceneInfo->currentDrawGroup=Zone->objectDrawGroup[0];DNARiser_Draw_Main();SceneInfo->currentDrawGroup=Zone->objectDrawGroup[1];DNARiser_Draw_Main();SceneInfo->currentDrawGroup=group;SceneInfo->entity=save;DebugMode->animator=d.bubbleAnimator;
}
static void desktopDNASpawn(void){RSDK_THIS(DebugMode);desktopDNACreate(self->position.x>>16,self->position.y>>16);}
static EntityStickyPlatform*desktopStickyCreate(int x,int y,int variant){
 EntityStickyPlatform*s=CREATE_ENTITY(StickyPlatform,NULL,fixed(x),fixed(y));Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)s;
 s->type=variant%4;s->amplitude=(Vector2){0,fixed(64)};s->oscillate=variant>=4;s->speed=4;StickyPlatform_Create(NULL);s->centerPos.y-=fixed(64);s->position.y-=fixed(64);SceneInfo->entity=save;return s;
}
static void desktopStickyPreview(void){
 RSDK_THIS(DebugMode);DebugMode->itemTypeCount=8;int type=DebugMode->itemType%4;uint8 fx=self->drawFX,dir=self->direction;
 self->drawFX=FX_FLIP;self->direction=type==STICKYPLATFORM_DOWN?FLIP_Y:type==STICKYPLATFORM_LEFT?FLIP_X:FLIP_NONE;
 RSDK.SetSpriteAnimation(StickyPlatform->aniFrames,type>STICKYPLATFORM_DOWN?3:0,&DebugMode->animator,true,0);RSDK.DrawSprite(&DebugMode->animator,NULL,false);self->drawFX=fx;self->direction=dir;
}
static void desktopStickySpawn(void){RSDK_THIS(DebugMode);desktopStickyCreate(self->position.x>>16,self->position.y>>16,DebugMode->itemType%8);}
static void desktopCPZRegister(void){
 if(!attachObject)return;
 uint16(*ensure)(const char*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EnsureItemSound");
 if(ensure){const char*paths[]={"CPZ/ChemYellow.wav","CPZ/ChemRed.wav","CPZ/ChemChange.wav","Puyo/Land.wav","CPZ/DNABurst.wav","CPZ/DNAGrab.wav","CPZ/DNAScan.wav","CPZ/DNATiny0.wav","CPZ/DNATiny1.wav","CPZ/DNATiny2.wav","CPZ/DNATiny3.wav","CPZ/DNATiny4.wav","CPZ/DNATiny5.wav"};for(int n=0;n<sizeof(paths)/sizeof(paths[0]);n++)ensure(paths[n]);}
 attachObject("Reagent","CPZ");attachObject("ChemBubble","CPZ");
#define SCRIPTED(name,preview,spawn,label) do{int id=attachObject(#name,"CPZ");if(id>0&&name&&name->aniFrames!=(uint16)-1){externalClass[id]=1;int n=DebugMode->itemCount;DebugMode_AddObject(id,preview,spawn);extraItemNames[n]=label;}}while(0)
 int chemID=attachObject("ChemicalPool","CPZ");if(chemID>0)externalClass[chemID]=1;
 SCRIPTED(DNARiser,desktopDNAPreview,desktopDNASpawn,"Chemical Plant - DNA bubble lift");
 SCRIPTED(StickyPlatform,desktopStickyPreview,desktopStickySpawn,"Chemical Plant - Sticky platform");
 attachObject("TransportTube","CPZ");
 attachObject("PopcornKernel","SPZ1");attachObject("PlatformNode","SPZ1");attachObject("PlatformControl","SPZ1");cpzPresetsRegister();terrainNativeRegister();
#undef SCRIPTED
}

int Desktop_LevelObjectSuspended(void*value){
 if(!ready||nativeBossMode())return 0;Entity*e=value;
 if(Desktop_ItemHeld(e)||spzChildHeld(e))return 1;
 if(DNARiser&&e->classID==DNARiser->classID){EntityDNARiser*d=value;if(d->parent&&Desktop_ItemHeld(d->parent))return 1;}
 if(!cpzOwns(e)&&!(DNARiser&&e->classID==DNARiser->classID)&&!(StickyPlatform&&e->classID==StickyPlatform->classID))return 0;
 if(boss.kind||nativeBossParentActive()||bossCelebration){
  cpzPresetSuspend(e);
  if(DNARiser&&e->classID==DNARiser->classID){EntityDNARiser*d=value;desktopObjectReleasePlayers(d->activePlayers);d->activePlayers=0;}
  if(StickyPlatform&&e->classID==StickyPlatform->classID){EntityStickyPlatform*s=value;desktopObjectReleasePlayers(s->activePlayers);s->activePlayers=0;}
  return 1;
 }
 if(cpzOwns(e)&&TippingPlatform&&e->classID==TippingPlatform->classID&&((EntityTippingPlatform*)e)->bossID>2&&!((EntityTippingPlatform*)e)->syringe){Platform_Collision_Solid();return 1;}
 return 0;
}

static void desktopChemEditorPreview(int x,int y,int variant){
 EntityChemicalPool p={0};p.classID=ChemicalPool->classID;p.position=(Vector2){fixed(x),fixed(y)};p.state=desktopChemState;p.updateRange=(Vector2){fixed(128),fixed(32)};p.tileSizeX=16;p.type=variant==2?CHEMICALPOOL_BLUE:variant?CHEMICALPOOL_GREEN:CHEMICALPOOL_CYAN;
 p.surfaceColors[0]=p.type==CHEMICALPOOL_BLUE?0x0060E0:p.type==CHEMICALPOOL_GREEN?0x20E020:0x00B8F0;p.surfaceColors[2]=p.type==CHEMICALPOOL_BLUE?0x0008C0:p.type==CHEMICALPOOL_GREEN?0x189000:0x0080B0;
 for(int i=0;i<=16;i++){p.vertices[i*2].y=fixed(y-32);p.vertices[i*2+1].y=fixed(y-24);}desktopChemicalDraw(&p);
}

int Desktop_ChemicalPoolUpdate(void*value){
 EntityChemicalPool*p=value;if(!ready||!desktopChemicalOwned(p))return 0;
 if(p->timer>0)p->timer--;p->offsetY=p->position.y-p->updateRange.y;desktopChemState();return 1;
}
