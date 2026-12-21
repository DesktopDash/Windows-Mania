// Character effects live independently of the playable slots. Native fixed
// offsets overlap player five and the stage helpers when more actors are present.
static int desktopAuxSlots[DESKTOP_ACTOR_COUNT][2];
static int desktopAuxOwned(Entity*e,EntityPlayer*p,int trail){
 if(!e->classID)return 0;
 if(trail)return ImageTrail&&e->classID==ImageTrail->classID&&((EntityImageTrail*)e)->player==p;
 return (Shield&&e->classID==Shield->classID&&((EntityShield*)e)->player==p)
  ||(SuperSparkle&&e->classID==SuperSparkle->classID&&((EntitySuperSparkle*)e)->player==p)
  ||(InvincibleStars&&e->classID==InvincibleStars->classID&&((EntityInvincibleStars*)e)->player==p);
}
int Desktop_PlayerAuxSlot(EntityPlayer*p,int trail){
 int id=RSDK.GetEntitySlot(p);trail=!!trail;
 if((!ready&&!nativeBossMode())||id<0||id>=DESKTOP_ACTOR_COUNT)return (trail?2:1)*Player->playerCount+id;
 int cached=desktopAuxSlots[id][trail];
 if(cached>=RESERVE_ENTITY_COUNT){Entity*e=RSDK_GET_ENTITY_GEN(cached);if(!e->classID||desktopAuxOwned(e,p,trail))return cached;}
 int old=-1;for(int n=0;n<ENTITY_COUNT;n++)if(desktopAuxOwned(RSDK_GET_ENTITY_GEN(n),p,trail)){old=n;break;}
 if(old>=RESERVE_ENTITY_COUNT){desktopAuxSlots[id][trail]=old;return old;}
 for(int n=ENTITY_COUNT-1;n>=RESERVE_ENTITY_COUNT;n--){if(RSDK_GET_ENTITY_GEN(n)->classID)continue;int used=0;for(int i=0;i<DESKTOP_ACTOR_COUNT;i++)for(int j=0;j<2;j++)used|=desktopAuxSlots[i][j]==n;if(used)continue;desktopAuxSlots[id][trail]=n;if(old>=0){RSDK.CopyEntity(RSDK_GET_ENTITY_GEN(n),RSDK_GET_ENTITY_GEN(old),false);destroyEntitySlot(old);}return n;}
 // The ordinary object pool is kept well below this capacity by spawn limits.
 logLine("FAILED character effect pool exhausted");return ENTITY_COUNT-1;
}
