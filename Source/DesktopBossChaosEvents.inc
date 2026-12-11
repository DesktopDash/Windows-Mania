// The engine only enters here for tagged extra entities, including native draw
// and child events. No snapshots or extra scans run with the option off.
static ChaosScope chaosEventScope;
static int chaosEventDepth;
static void chaosEvent(int begin,int slot){if(begin){if(!chaosEventDepth++)chaosEventScope=chaosEnter(RSDK_GET_ENTITY_GEN(slot));}else if(chaosEventDepth&&!--chaosEventDepth)chaosLeave(&chaosEventScope);}
static int chaosBind(int on){static void(*bind)(uint16*,void(*)(int,int));if(!bind)bind=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetBossContextHooks");if(!bind)return !on;bind(on?chaosOwner:NULL,on?chaosEvent:NULL);return 1;}
static int chaosBodyKind(Entity*e,int kind){if(!e||!e->classID)return 0;
 switch(kind){
 case 1:return SilverSonic&&e->classID==SilverSonic->classID;
 case 2:return DDWrecker&&e->classID==DDWrecker->classID;
 case 3:return MetalSonic&&e->classID==MetalSonic->classID&&e->active!=ACTIVE_NEVER;
 case 4:return HeavyShinobi&&e->classID==HeavyShinobi->classID&&((EntityHeavyShinobi*)e)->type==SHINOBI_MAIN;
 case 5:return Player&&e->classID==Player->classID;
 case 6:return HeavyMystic&&e->classID==HeavyMystic->classID&&((EntityHeavyMystic*)e)->type==MYSTIC_BOSS;
 case 7:return HeavyRider&&e->classID==HeavyRider->classID&&(((EntityHeavyRider*)e)->type==HEAVYRIDER_RIDER||((EntityHeavyRider*)e)->type==HEAVYRIDER_JIMMY);
 case 8:return Gachapandora&&e->classID==Gachapandora->classID&&((EntityGachapandora*)e)->type<=GACHAPANDORA_EGGMAN;
 case 9:return DERobot&&e->classID==DERobot->classID&&((EntityDERobot*)e)->aniID==DEROBOT_BODY;
 case 10:return HotaruHiWatt&&e->classID==HotaruHiWatt->classID&&((EntityHotaruHiWatt*)e)->type==HHW_BOSS;
 case 11:return WeatherMobile&&e->classID==WeatherMobile->classID&&((EntityWeatherMobile*)e)->type==WEATHERMOBILE_EGGMAN;
 case 12:return HeavyGunner&&e->classID==HeavyGunner->classID&&((EntityHeavyGunner*)e)->type==HEAVYGUNNER_HELI;
 case 13:return (PhantomKing&&e->classID==PhantomKing->classID&&((EntityPhantomKing*)e)->type==PHANTOMKING_KING)||(KleptoMobile&&e->classID==KleptoMobile->classID&&((EntityKleptoMobile*)e)->type==KLEPTOMOBILE_EGGMAN);
 case 14:return MeterDroid&&e->classID==MeterDroid->classID;
 case 15:return AmoebaDroid&&e->classID==AmoebaDroid->classID;
 case 16:return Shiversaw&&e->classID==Shiversaw->classID;
 case 17:return (GigaMetal&&e->classID==GigaMetal->classID&&((EntityGigaMetal*)e)->aniID==GIGAMETAL_BODY)||(MetalSonic&&e->classID==MetalSonic->classID);
 case 22:return DiveEggman&&e->classID==DiveEggman->classID;
 case 24:return DBTower&&e->classID==DBTower->classID;
 case 25:return HeavyKing&&e->classID==HeavyKing->classID;
 }return 0;}
static int chaosHasBody(int id){int kind=id?chaosBosses[id-1].state.kind:boss.kind;for(int s=2;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(chaosOwnerOf(e)==id&&chaosBodyKind(e,kind))return 1;}return 0;}
static void chaosWatchPrimary(void){if(!chaosBosses||!boss.kind||!chaosEligible(boss.kind)||boss.finish||boss.wait||frames%30)return;Entity*e=bossSlot>=2?RSDK_GET_ENTITY_GEN(bossSlot):NULL;if(e&&chaosOwnerOf(e)==0&&chaosBodyKind(e,boss.kind))return;if(!chaosHasBody(0)){logLine("MULTIBOSS primary no longer has a boss body; finishing encounter");bossFinish();}}
static void chaosExtraTick(void){
 if(boss.kind==3&&!boss.phase){EntityMSHologram*h=RSDK_GET_ENTITY(boss.root+1,MSHologram);if(h->classID==MSHologram->classID&&h->destroyed&&h->timer>=320)startMetalEntrance();}
 if(boss.kind==7)riderTick();if(boss.kind==12)gunnerTick();if(boss.kind==14)meterTick();if(boss.kind==15)amoebaTick();if(boss.kind==16)shiverTick();if(boss.kind==17&&gigaFlash>0)gigaFlash--;if(boss.kind==22)diveTick();if(boss.kind==24)dbTick();if(boss.kind==25)kingTick();
 if(boss.kind==8&&Gachapandora->eggman&&Gachapandora->eggman->classID==Gachapandora->classID)RSDK.AddDrawListRef(Zone->objectDrawGroup[0]+1,RSDK.GetEntitySlot(Gachapandora->eggman));
 // Extra Egg Reverie machines fight independently instead of replaying the
 // shared player-transformation cutscene on every spawn.
 if(boss.kind==13&&erzCompletedKing&&erzCompletedEggman&&!boss.finish)bossFinish();
}
