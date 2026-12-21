// Local native object collision view; refreshed from the existing incremental cache.
typedef struct{int l,r,t,b,slot,cls,kind,solid;}AutoGroundSurface;
static AutoGroundSurface autoGroundSurfaces[128];static int autoGroundCount;
static int autoEntitySurface(Entity*e,AutoGroundSurface*out){
 if(!e||!e->classID||!e->visible||e->active==ACTIVE_NEVER||Desktop_ItemHeld(e))return 0;
 Hitbox box={0};int kind=AUTO_SUPPORT,solid=0,base=0;
 if(Spikes&&e->classID==Spikes->classID){EntitySpikes*p=(void*)e;if(p->stateMove==SPIKES_MOVE_HIDDEN||p->stateMove==SPIKES_MOVE_HIDDEN_FOREVER)return 0;box=p->hitbox;kind=AUTO_HAZARD;solid=1;}
 else if(ChemicalPool&&e->classID==ChemicalPool->classID){EntityChemicalPool*p=(void*)e;box=p->hitbox;if(p->size.x<=0)return 0;kind=p->type==CHEMICALPOOL_BLUE?AUTO_HAZARD:AUTO_BOUNCE;}
 else{
#define BASE(n) if(n&&e->classID==n->classID)base=1;
 BASE(Platform) BASE(TippingPlatform) BASE(MagPlatform) BASE(FoldingPlatform) BASE(GasPlatform) BASE(VanishPlatform) BASE(Crate) BASE(PrintBlock) BASE(Launcher)
#undef BASE
  if(!base)return 0;EntityPlatform*p=(void*)e;if(!p->stateCollide||p->collision==PLATFORM_C_NONE||p->state==Platform_State_Falling2||p->state==Platform_State_Hold)return 0;
  if(p->collision==PLATFORM_C_HURT||p->collision==PLATFORM_C_SOLID_HURT_TOP)kind=AUTO_HAZARD;solid=p->stateCollide!=Platform_Collision_Platform;Hitbox*h=RSDK.GetHitbox(&p->animator,solid?1:0);box=h?*h:p->hitbox;if(box.right<=box.left||box.bottom<box.top)box=p->hitbox;
 }
 if(box.right-box.left<12)return 0;int l=box.left,r=box.right,t=box.top,b=box.bottom;if(e->direction&FLIP_X){l=-box.right;r=-box.left;}if(e->direction&FLIP_Y){t=-box.bottom;b=-box.top;}
 *out=(AutoGroundSurface){(e->position.x>>16)+l,(e->position.x>>16)+r,(e->position.y>>16)+t,(e->position.y>>16)+b,RSDK.GetEntitySlot(e),e->classID,kind,solid};return 1;
}
static void autoRefreshGround(void){autoGroundCount=0;for(int n=0;n<512&&autoGroundCount<128;n++){AutoObject*c=&autoObjects[n];if(c->kind!=AUTO_SUPPORT&&c->kind!=AUTO_BOUNCE&&c->kind!=AUTO_HAZARD)continue;Entity*e=RSDK_GET_ENTITY_GEN(c->slot);if(e->classID!=c->cls)continue;AutoGroundSurface g;if(!autoEntitySurface(e,&g))continue;int nearby=0;for(int s=0;s<autoCount;s++)nearby|=abs(Desktop_WrapDistance(e->position.x-RSDK_GET_ENTITY(s,Player)->position.x))<fixed(640);if(nearby)autoGroundSurfaces[autoGroundCount++]=g;}}
