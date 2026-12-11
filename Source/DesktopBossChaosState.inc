// Native class state is shared in the original game. Save it only while an
// extra boss runs, so capsules, linked machines and draw state stay independent.
static unsigned char *chaosScratch;
static size_t chaosScratchBytes;
static int chaosBind(int),chaosPrepare(int),chaosHasBody(int);
static void chaosExtraTick(void),chaosEvent(int,int);
static int chaosReserve(size_t bytes){if(bytes<=chaosScratchBytes)return 1;void*p=realloc(chaosScratch,bytes);if(!p)return 0;chaosScratch=p;chaosScratchBytes=bytes;return 1;}
static size_t chaosState(int kind,unsigned char*data,int load){size_t bytes=0;
#define REGION(v) do{size_t n=sizeof(v);if(data){if(load)memcpy(&(v),data+bytes,n);else memcpy(data+bytes,&(v),n);}bytes+=n;}while(0)
 REGION(arenaLockLeft);REGION(arenaLockRight);REGION(arenaLockTop);REGION(arenaLockBottom);REGION(bossSuperOverride);REGION(multiplayerCoopArena);REGION(buddyPhaseTarget);REGION(Zone->autoScrollSpeed);
 switch(kind){
 case 1:
  if(SilverSonic)REGION(*SilverSonic);
  if(MSBomb)REGION(*MSBomb);
  break;
 case 2:
  if(DDWrecker)REGION(*DDWrecker);
  break;
 case 3:
  REGION(metalOpeningAge);
  REGION(metalOpeningStep);
  REGION(metalOpeningTimer);
  REGION(metalOpeningAttack);
  REGION(metalOpeningSeen);
  REGION(metalOpeningDeck);
  REGION(metalOpeningOffset);
  REGION(metalWallAnimator);
  REGION(metalWallCount);
  REGION(metalWallAge);
  REGION(metalWallReady);
  REGION(metalWallY);
  REGION(metalWallV);
  REGION(metalWallLanded);
  if(MetalSonic)REGION(*MetalSonic);
  if(MSHologram)REGION(*MSHologram);
  if(MSOrb)REGION(*MSOrb);
  break;
 case 4:
  if(HeavyShinobi)REGION(*HeavyShinobi);
  if(Ice)REGION(*Ice);
  break;
 case 5:
  break;
 case 6:
  if(HeavyMystic)REGION(*HeavyMystic);
  break;
 case 7:
  REGION(riderOutro);
  REGION(riderArenaRects);
  REGION(riderArenaCount);
  REGION(riderFx);
  if(HeavyRider)REGION(*HeavyRider);
  if(Flamethrower)REGION(*Flamethrower);
  break;
 case 8:
  if(Gachapandora)REGION(*Gachapandora);
  break;
 case 9:
  if(DERobot)REGION(*DERobot);
  if(Eggman)REGION(*Eggman);
  break;
 case 10:
  if(HotaruHiWatt)REGION(*HotaruHiWatt);
  break;
 case 11:
  REGION(weatherCeilingSlots);
  REGION(weatherCeilingCount);
  REGION(weatherMonitorRects);
  REGION(weatherMonitorCount);
  if(WeatherMobile)REGION(*WeatherMobile);
  if(WeatherTV)REGION(*WeatherTV);
  if(TVPole)REGION(*TVPole);
  break;
 case 12:
  REGION(gunnerPathChanges);
  REGION(gunnerOutroCovered);
  REGION(gunnerActorSeen);
  REGION(gunnerActorBorn);
  if(HeavyGunner)REGION(*HeavyGunner);
  break;
 case 13:
  REGION(erzSequence);
  REGION(erzIntroStage);
  REGION(erzFlashFrames);
  REGION(erzIntroFX);
  REGION(erzTicks);
  REGION(erzHoverX);
  REGION(erzHoverY);
  REGION(erzOldSuperOverride);
  REGION(erzCompletedKing);
  REGION(erzCompletedEggman);
  REGION(erzEntry);
  REGION(erzEntryPrevious);
  REGION(erzEntrySampled);
  REGION(erzEntryMaxStep);
  REGION(erzTeam);
  REGION(erzTeamTransform);
  REGION(erzTeamFlightTicks);
  REGION(erzSpinSpeed);
  REGION(erzSpinSeen);
  REGION(erzTeamAbility);
  REGION(erzSavedAbility);
  REGION(erzMachineBorn);
  REGION(erzEndingTicks);
  if(ERZStart)REGION(*ERZStart);
  if(PhantomKing)REGION(*PhantomKing);
  if(KleptoMobile)REGION(*KleptoMobile);
  if(PKingAttack)REGION(*PKingAttack);
  if(PhantomRuby)REGION(*PhantomRuby);
  if(RingField)REGION(*RingField);
  if(ChaosEmerald)REGION(*ChaosEmerald);
  break;
 case 14:
  REGION(meterCount);
  REGION(meterSlots);
  REGION(meterLeft);
  REGION(meterRight);
  REGION(meterTop);
  REGION(meterFloor);
  REGION(meterLastValve);
  REGION(meterGapCenter);
  REGION(meterNextGap);
  REGION(meterRoofFade);
  if(MeterDroid)REGION(*MeterDroid);
  if(Valve)REGION(*Valve);
  if(GasPlatform)REGION(*GasPlatform);
  break;
 case 15:
  REGION(amoebaPoolSlot);
  REGION(amoebaPoolCount);
  REGION(amoebaCenter);
  REGION(amoebaJumpSeen);
  REGION(amoebaGround);
  REGION(amoebaEntryAge);
  REGION(amoebaLiftTarget);
  REGION(amoebaEntry);
  REGION(amoebaEntryTarget);
  REGION(amoebaEntryCrew);
  REGION(amoebaTravelScale);
  if(AmoebaDroid)REGION(*AmoebaDroid);
  if(ChemicalPool)REGION(*ChemicalPool);
  if(ChemBubble)REGION(*ChemBubble);
  break;
 case 16:
  REGION(shiverSlots);
  REGION(shiverJump);
  REGION(shiverCenter);
  REGION(shiverFloor);
  REGION(shiverEntryX);
  REGION(shiverRestY);
  REGION(shiverStarter);
  REGION(shiverCratePlan);
  REGION(shiverCrateCount);
  REGION(riderArenaRects);
  REGION(riderArenaCount);
  if(Shiversaw)REGION(*Shiversaw);
  if(Crate)REGION(*Crate);
  if(InvisibleBlock)REGION(*InvisibleBlock);
  break;
 case 17:
  REGION(gigaRecover);
  REGION(gigaMetalSlot);
  REGION(gigaFlash);
  REGION(gigaSlow);
  REGION(gigaWallReady);
  REGION(gigaWallPrevious);
  REGION(gigaArenaWidth);
  REGION(gigaTransformStartY);
  REGION(gigaWall);
  REGION(gigaVirtual);
  if(GigaMetal)REGION(*GigaMetal);
  if(MetalSonic)REGION(*MetalSonic);
  if(MSBomb)REGION(*MSBomb);
  if(PhantomRuby)REGION(*PhantomRuby);
  break;
 case 22:
  REGION(diveCenter);
  REGION(diveFloor);
  REGION(diveWaterY);
  REGION(diveSurface);
  REGION(diveStarter);
  REGION(diveAge);
  REGION(diveExit);
  REGION(diveShips);
  REGION(diveJump);
  REGION(diveBombTarget);
  REGION(diveCrew);
  if(DiveEggman)REGION(*DiveEggman);
  if(ScrewMobile)REGION(*ScrewMobile);
  if(Whirlpool)REGION(*Whirlpool);
  if(Water)REGION(*Water);
  break;
 case 24:
  REGION(dbCenter);
  REGION(dbFloor);
  REGION(dbStarter);
  REGION(dbJump);
  REGION(dbBallFade);
  if(DBTower)REGION(*DBTower);
  break;
 case 25:
  REGION(kingCenter);
  REGION(kingFloor);
  REGION(kingStarter);
  REGION(kingCount);
  REGION(kingAge);
  REGION(kingJump);
  if(HeavyKing)REGION(*HeavyKing);
  if(KingClaw)REGION(*KingClaw);
  if(HPZEmerald)REGION(*HPZEmerald);
  if(KingAttack)REGION(*KingAttack);
  break;
 }
#undef REGION
 return bytes;}
static int chaosPrepare(int kind){switch(kind){
 case 1:return bossLoad("SilverSonic","SSZ2")&&bossLoad("MSBomb","SSZ2");
 case 2:return bossLoad("DDWrecker","GHZ");
 case 3:return bossLoad("MetalSonic","SSZ2")&&bossLoad("MSHologram","SSZ2")&&bossLoad("MSOrb","SSZ2");
 case 4:return bossLoad("HeavyShinobi","PSZ2")&&bossLoad("Ice","PSZ2");
 case 6:return bossLoad("HeavyMystic","MSZ2");
 case 7:return bossLoad("HeavyRider","LRZ3")&&bossLoad("Flamethrower","LRZ3");
 case 8:return bossLoad("Gachapandora","MMZ2");
 case 9:return bossLoad("DERobot","GHZ")&&bossLoad("Eggman","GHZ");
 case 10:return bossLoad("HotaruHiWatt","SSZ1");
 case 11:return bossLoad("WeatherMobile","SPZ2")&&bossLoad("WeatherTV","SPZ2")&&bossLoad("TVPole","SPZ2");
 case 12:return bossLoad("HeavyGunner","SPZ1");
 case 13:return bossLoad("ERZStart","ERZ")&&bossLoad("PhantomKing","ERZ")&&bossLoad("KleptoMobile","ERZ")&&bossLoad("PKingAttack","ERZ")&&bossLoad("PhantomRuby","ERZ")&&bossLoad("RingField","ERZ")&&bossLoad("ChaosEmerald","ERZ");
 case 14:return bossLoad("MeterDroid","OOZ1")&&bossLoad("Valve","OOZ1")&&bossLoad("GasPlatform","OOZ1");
 case 15:return bossLoad("AmoebaDroid","CPZ")&&bossLoad("ChemicalPool","CPZ")&&bossLoad("ChemBubble","CPZ");
 case 16:return bossLoad("Shiversaw","PSZ1")&&bossLoad("Crate","PSZ1")&&bossLoad("InvisibleBlock","PSZ1");
 case 17:return bossLoad("GigaMetal","SSZ2")&&bossLoad("MetalSonic","SSZ2")&&bossLoad("MSBomb","SSZ2")&&bossLoad("PhantomRuby","SSZ2");
 case 22:return bossLoad("DiveEggman","HCZ")&&bossLoad("ScrewMobile","HCZ")&&bossLoad("Whirlpool","HCZ")&&bossLoad("Water","HCZ");
 case 24:return bossLoad("DBTower","MSZ");
 case 25:return bossLoad("HeavyKing","LRZ3")&&bossLoad("KingClaw","LRZ3")&&bossLoad("HPZEmerald","LRZ3")&&bossLoad("KingAttack","LRZ3");
default:return kind==5;}}
