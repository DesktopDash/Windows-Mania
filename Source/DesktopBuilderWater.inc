#include "DesktopWaterColor.h"
static void builderWaterTintRect(int,int,int,int,int,int);
// Builder-owned native Water pools. No boss callbacks or native Water code are
// patched. Bounded pools feed the original Water_State_Water for all actors.
typedef struct{int owner,type,slot;int rect[8];}BuilderWaterNative;
static BuilderWaterNative builderWaterNative[384];static int builderWaterNativeCount,builderWaterDrawing,builderWaterSurfaceOwner;
static void builderWaterPoolDraw(void);
static void builderWaterActTop(int,int,int);
static Animator builderWaterSurface;static uint32 builderWaterLastRevision;
static int(*builderWaterRegions)(int*,int),(*builderWaterPoint)(int,int),(*builderWaterOwnerAt)(int,int),(*builderWaterOccluded)(int,int,int),(*builderWaterBodyColor)(void),(*builderWaterActSurface)(int,uint32*),(*builderWaterPaletteBegin)(int);
static void(*builderWaterEnabled)(int),(*builderWaterPaletteEnd)(void);
static int(*builderChemicalWaterColor)(void);
static void builderWaterBind(void){static int bound;if(bound)return;bound=1;HMODULE m=GetModuleHandle(NULL);builderChemicalWaterColor=(void*)GetProcAddress(m,"Desktop_EditorChemicalWaterColor");builderWaterOccluded=(void*)GetProcAddress(m,"Desktop_EditorWaterPixelOccluded");builderWaterActSurface=(void*)GetProcAddress(m,"Desktop_EditorWaterActSurface");builderWaterBodyColor=(void*)GetProcAddress(m,"Desktop_EditorWaterBodyColor");builderWaterOwnerAt=(void*)GetProcAddress(m,"Desktop_EditorWaterVisibleOwnerAt");builderWaterRegions=(void*)GetProcAddress(m,"Desktop_EditorWaterRegions");builderWaterPoint=(void*)GetProcAddress(m,"Desktop_EditorWaterVisiblePoint");builderWaterEnabled=(void*)GetProcAddress(m,"Desktop_EditorWaterEnabled");builderWaterPaletteBegin=(void*)GetProcAddress(m,"Desktop_EditorWaterPaletteBegin");builderWaterPaletteEnd=(void*)GetProcAddress(m,"Desktop_EditorWaterPaletteEnd");}
static int builderWaterOwns(Entity*e){if(!e||!Water||e->classID!=Water->classID)return 0;int slot=RSDK.GetEntitySlot(e);for(int n=0;n<builderWaterNativeCount;n++)if(builderWaterNative[n].slot==slot)return 1;return 0;}
static int builderWaterLive(BuilderWaterNative*n){EntityWater*w=RSDK_GET_ENTITY(n->slot,Water);return Water&&w->classID==Water->classID&&w->type==n->type;}
static void builderWaterRelease(void){for(int n=0;n<builderWaterNativeCount;n++){BuilderWaterNative*entry=&builderWaterNative[n];if(!builderWaterLive(entry))continue;for(int s=0;s<DESKTOP_ACTOR_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID==Player->classID&&p->underwater==entry->slot){p->underwater=0;Player_UpdatePhysicsState(p);}}destroyEntitySlot(entry->slot);}builderWaterNativeCount=0;builderWaterLastRevision=0;}
static void builderWaterTick(void){
 builderWaterBind();if(!builderWaterRegions||!Water)return;
 int enabled=!boss.kind&&!nativeBossMode()&&lifecycleMode!=1&&lifecycleMode!=3;
 if(builderWaterEnabled)builderWaterEnabled(enabled);if(!enabled){builderWaterRelease();return;}
 uint32 revision=editorGeometryRevision?editorGeometryRevision():0;static int regions[384*8],count;static uint32 regionRevision;if(regionRevision!=revision){count=builderWaterRegions(regions,384);regionRevision=revision;}
 if(!count&&!builderWaterNativeCount){if(editorMode&&DebugMode->debugActive&&editorCategory==8&&editorVariant>0&&builderWaterSurface.frames)RSDK.ProcessAnimation(&builderWaterSurface);return;}
 static int assets; if(!assets){Water->aniFrames=RSDK.LoadSpriteAnimation("Global/Water.bin",SCOPE_STAGE);RSDK.SetSpriteAnimation(Water->aniFrames,0,&builderWaterSurface,true,0);uint16(*sound)(const char*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EnsureItemSound");if(sound){Water->sfxSplash=sound("Stage/Splash.wav");Water->sfxBreathe=sound("Stage/Breathe.wav");Water->sfxWarning=sound("Stage/Warning.wav");Water->sfxDrown=sound("Stage/Drown.wav");Water->sfxDrownAlert=sound("Stage/DrownAlert.wav");}assets=1;}
 int stale=revision!=builderWaterLastRevision||count!=builderWaterNativeCount;for(int n=0;n<builderWaterNativeCount&&!stale;n++)stale=!builderWaterLive(&builderWaterNative[n]);
 int oldSlots[384],oldCount=0,wasUnderwater[DESKTOP_ACTOR_COUNT];for(int s=0;s<DESKTOP_ACTOR_COUNT;s++)wasUnderwater[s]=RSDK_GET_ENTITY(s,Player)->underwater;
 if(stale){BuilderWaterNative previous[384];int previousCount=builderWaterNativeCount;memcpy(previous,builderWaterNative,sizeof(previous));builderWaterNativeCount=0;
  for(int n=0;n<count;n++){int*f=regions+n*8,slot=-1,type=f[1]==4?WATER_BUBBLER:WATER_POOL;for(int i=0;i<previousCount;i++)if(previous[i].owner==f[0]&&previous[i].type==type&&builderWaterLive(&previous[i])){slot=previous[i].slot;previous[i].owner=0;break;}
   EntityWater*w;if(slot<0){if(!desktopSpawnAllowed())continue;w=CREATE_ENTITY(Water,INT_TO_VOID(type),fixed(f[2]),fixed(f[3]));slot=RSDK.GetEntitySlot(w);}else w=RSDK_GET_ENTITY(slot,Water);
   w->active=ACTIVE_BOUNDS;w->interaction=true;w->isPermanent=true;
   if(type==WATER_POOL){w->position=(Vector2){fixed(f[2]+f[4]/2),fixed(f[3]+f[5]/2)};w->size=(Vector2){fixed(f[4]),fixed(f[5])};w->updateRange=(Vector2){fixed(f[4]/2+16),fixed(f[5]/2+16)};w->hitbox=(Hitbox){-f[4]/2,-f[5]/2,(f[4]+1)/2,(f[5]+1)/2};w->state=Water_State_Pool;w->stateDraw=builderWaterPoolDraw;w->drawGroup=Zone->hudDrawGroup-1;w->visible=true;}
   else {w->position=(Vector2){fixed(f[2]),fixed(f[3])};w->updateRange=(Vector2){fixed(128),fixed(128)};}
   BuilderWaterNative*e=&builderWaterNative[builderWaterNativeCount++];e->owner=f[0];e->type=type;e->slot=slot;memcpy(e->rect,f,8*sizeof(int));
  }
  for(int n=0;n<previousCount;n++)if(previous[n].owner&&builderWaterLive(&previous[n])){RSDK_GET_ENTITY_GEN(previous[n].slot)->active=ACTIVE_NEVER;RSDK_GET_ENTITY(previous[n].slot,Water)->type=WATER_HEIGHT_TRIGGER;oldSlots[oldCount++]=previous[n].slot;}
  builderWaterLastRevision=revision;
 }
 // This call uses native bounded pools and never leaves a global water height.
 Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;int level=Water->waterLevel;
 EntityWater controller={0};controller.type=WATER_POOL;controller.state=Water_State_Water;SceneInfo->entity=(Entity*)&controller;
 Water->waterLevel=INT_MAX;Water_State_Water();Water->waterLevel=level;SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;
 // Freeze splash height to the actual source pool, not a later global level.
 int changed=stale;for(int s=0;s<DESKTOP_ACTOR_COUNT;s++)changed|=wasUnderwater[s]!=RSDK_GET_ENTITY(s,Player)->underwater;
 if(changed)for(int n=RESERVE_ENTITY_COUNT;n<ENTITY_COUNT;n++){EntityWater*w=RSDK_GET_ENTITY(n,Water);if(w->classID!=Water->classID||w->state!=Water_State_Splash||!w->childPtr||w->childPtr==(void*)1)continue;EntityWater*pool=w->childPtr;int ours=0;for(int i=0;i<builderWaterNativeCount;i++)ours|=pool==RSDK_GET_ENTITY(builderWaterNative[i].slot,Water);for(int i=0;i<oldCount;i++)ours|=pool==RSDK_GET_ENTITY(oldSlots[i],Water);if(ours){w->position.y=pool->position.y-(pool->size.y>>1);w->childPtr=(void*)1;}}
 // Invalid/transported player states can intentionally skip native water
 // processing. Never leave them referring to a pool that is being destroyed.
 for(int n=0;n<oldCount;n++){for(int slot=0;slot<DESKTOP_ACTOR_COUNT;slot++){EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);if(p->classID==Player->classID&&p->underwater==oldSlots[n]){p->underwater=0;p->drownTimer=0;Player_UpdatePhysicsState(p);}}destroyEntitySlot(oldSlots[n]);}
 RSDK.ProcessAnimation(&builderWaterSurface);
}
static int builderWaterSurfaceVisible(int x,int y){return !(builderWaterPoint&&builderWaterPoint(x,y-1))&&(!builderWaterSurfaceOwner||!builderWaterOwnerAt||builderWaterOwnerAt(x,y)==builderWaterSurfaceOwner);}
static void builderWaterDrawRect(int left,int top,int width,int height,int outline){
 if(width<1||height<1||left>=worldW||top>=worldH||left+width<=0||top+height<=0)return;
 EntityWater surface={0};surface.classID=Water->classID;surface.inkEffect=INK_ADD;surface.alpha=0xE0;surface.drawFX=FX_FLIP;surface.animator=builderWaterSurface;
 Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)&surface;builderWaterDrawing=1;
 int start=MAX(0,left),end=MIN(worldW,left+width),y=top;
 if(outline!=2&&y>=0&&y<worldH){for(int x=start;x<end;){if(!builderWaterSurfaceVisible(x,y)){x++;continue;}int right=x+1;while(right<end&&builderWaterSurfaceVisible(right,y))right++;
   int oldL=ScreenInfo->clipBound_X1,oldR=ScreenInfo->clipBound_X2;ScreenInfo->clipBound_X1=MAX(oldL,x);ScreenInfo->clipBound_X2=MIN(oldR,right);
   for(int tx=(x/64)*64;tx<right;tx+=64){Vector2 pos={fixed(tx+32),fixed(y)};RSDK.DrawSprite(&surface.animator,&pos,false);}ScreenInfo->clipBound_X1=oldL;ScreenInfo->clipBound_X2=oldR;x=right;
  }}
 builderWaterDrawing=0;SceneInfo->entity=saved;
 if(outline){RSDK.DrawRect(left,top,width,1,0xC8E8E8,160,INK_ALPHA,true);RSDK.DrawRect(left,top+height-1,width,1,0xC8E8E8,160,INK_ALPHA,true);RSDK.DrawRect(left,top,1,height,0xC8E8E8,160,INK_ALPHA,true);RSDK.DrawRect(left+width-1,top,1,height,0xC8E8E8,160,INK_ALPHA,true);}
}
static void builderWaterPoolDraw(void){if(boss.kind||!Water)return;int slot=SceneInfo->entitySlot;for(int n=0;n<builderWaterNativeCount;n++)if(builderWaterNative[n].slot==slot){int*f=builderWaterNative[n].rect;int color=(f[7]&0x10000000)?(builderChemicalWaterColor?builderChemicalWaterColor():0):(builderWaterBodyColor?builderWaterBodyColor():0);builderWaterTintRect(f[2],f[3],f[4],f[5],color?color:0x2068D0,f[0]);if(f[7]&0x8000000)builderWaterActTop(f[2],f[3],f[0]);else if(!(f[7]&(0x1000000|0x2000000))){builderWaterSurfaceOwner=f[0];builderWaterDrawRect(f[2],f[3],f[4],f[5],0);builderWaterSurfaceOwner=0;}break;}}
static void builderWaterDraw(void){}
static void builderWaterPreview(int x,int y,int variant){if(!Water)return;if(!builderWaterSurface.frames){Water->aniFrames=RSDK.LoadSpriteAnimation("Global/Water.bin",SCOPE_STAGE);RSDK.SetSpriteAnimation(Water->aniFrames,0,&builderWaterSurface,true,0);}int left=CLAMP(x-64,0,3968),top=CLAMP(y-64,0,896);builderWaterBind();int chemical=variant>=6,color=chemical?(builderChemicalWaterColor?builderChemicalWaterColor():0):(builderWaterBodyColor?builderWaterBodyColor():0);builderWaterTintRect(left,top,128,128,color?color:0x2068D0,0);int palette=chemical&&builderWaterPaletteBegin?builderWaterPaletteBegin(1):0;if(variant==2){builderWaterActTop(left,top,0);builderWaterDrawRect(left,top,128,128,2);}else builderWaterDrawRect(left,top,128,128,(chemical?variant==7:variant)?1:2);if(palette&&builderWaterPaletteEnd)builderWaterPaletteEnd();}


static int builderWaterStyles(int l,int t,int r,int b){int styles=0;if(boss.kind)return 0;for(int n=0;n<builderWaterNativeCount;n++){int*f=builderWaterNative[n].rect;if(f[1]==3&&!(f[7]&0x10000000)&&f[2]<r&&f[3]<b&&f[2]+f[4]>l&&f[3]+f[5]>t)styles|=(f[7]&0x1000000)?8:1<<f[6];}return styles;}
static uint16*builderWaterWetSource;static size_t builderWaterWetCapacity;

// Player stage setup supplies character-specific underwater ramps after the
// stage palette loads. Apply those same native tables to each scoped actor.
static const uint32*builderWaterCharacterColors(int character,int style){
 if(style>1)return opponentColors(character);
 switch(character){case ID_TAILS:return style?Player->superPalette_Tails_CPZ:Player->superPalette_Tails_HCZ;case ID_KNUCKLES:return style?Player->superPalette_Knux_CPZ:Player->superPalette_Knux_HCZ;case ID_MIGHTY:return style?Player->superPalette_Mighty_CPZ:Player->superPalette_Mighty_HCZ;case ID_RAY:return style?Player->superPalette_Ray_CPZ:Player->superPalette_Ray_HCZ;default:return style?Player->superPalette_Sonic_CPZ:Player->superPalette_Sonic_HCZ;}
}
static void builderWaterCharacterPalette(EntityPlayer*p,int style){if(!p)return;const uint32*colors=builderWaterCharacterColors(p->characterID,style);int index=opponentPalette(p->characterID),a=0,b=p->characterID==ID_SONIC?1:2,blend=CLAMP(p->superBlendAmount,0,256);if(p->characterID==ID_SONIC&&p->superBlendState>=2){a=1;b=2;}if(p->superState==SUPERSTATE_NONE&&!p->isTransforming){a=b=0;blend=0;}for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++){uint32 from=colors[a*PLAYER_PRIMARY_COLOR_COUNT+c],to=colors[b*PLAYER_PRIMARY_COLOR_COUNT+c];int r=(((from>>16)&255)*(256-blend)+((to>>16)&255)*blend)>>8,g=(((from>>8)&255)*(256-blend)+((to>>8)&255)*blend)>>8,blue=((from&255)*(256-blend)+(to&255)*blend)>>8;for(int bank=0;bank<8;bank++)RSDK.SetPaletteEntry(bank,index+c,(r<<16)|(g<<8)|blue);}}
