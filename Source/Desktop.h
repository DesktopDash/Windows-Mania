#ifndef DESKTOP_MANIA_H
#define DESKTOP_MANIA_H
int Desktop_Enabled(void);
int Desktop_WrapDistance(int distance);
void Desktop_InitAPI(void);
void Desktop_Tick(void);
void Desktop_Input(EntityPlayer *player);
int Desktop_BeforePlayer(EntityPlayer *player);
void Desktop_Move(EntityPlayer *player, Hitbox *outer, Hitbox *inner);
void Desktop_BallMove(EntityCheckerBall *ball);
void Desktop_RecordStageTrack(const char *path, uint32 loop);
int Desktop_SuperAllowed(void);
int Desktop_ItemHeld(void *entity);
int Desktop_EditorActive(void);
void Desktop_EditorInput(void);
void Desktop_EditorDraw(void);
int Desktop_IsInactive(EntityPlayer*);
int Desktop_IsControlled(EntityPlayer*);
EntityPlayer *Desktop_AttackTarget(Entity*);
int Desktop_IsOpponent(EntityPlayer*);
int Desktop_PlayerPhases(EntityPlayer*);
void Desktop_BeginPlayerPalette(EntityPlayer*);
void Desktop_EndPlayerPalette(EntityPlayer*);
int Desktop_OpponentLate(EntityPlayer*);
int Desktop_SpeedBoosterUpdate(EntitySpeedBooster*);
int Desktop_HandLauncherUpdate(EntityHandLauncher*);
int Desktop_PlayerInHand(EntityPlayer*);
void Desktop_MonitorBroken(EntityItemBox*);
int Desktop_SilverSonicUpdate(EntitySilverSonic*);
void Desktop_SilverDefeated(EntitySilverSonic*);
int Desktop_DDWUpdate(EntityDDWrecker*);
void Desktop_DDWDefeated(EntityDDWrecker*);
int Desktop_MetalUpdate(EntityMetalSonic*);
int Desktop_MetalDraw(EntityMetalSonic*);
int Desktop_OpponentCanTransform(EntityPlayer*);
int Desktop_OpponentSuperMonitor(EntityPlayer*);
int Desktop_OpponentRingTouch(EntityPlayer *player, EntityRing *ring);
int Desktop_ShinobiUpdate(EntityHeavyShinobi*);
void Desktop_ShinobiDefeated(void);
int Desktop_BSSMessageDraw(EntityBSS_Message*);
int Desktop_BossSuperMonitor(EntityPlayer*,EntityItemBox*);
void Desktop_BossMonitorBroken(EntityPlayer*,EntityItemBox*);
int Desktop_BossMonitorProtected(EntityPlayer*,EntityItemBox*);
void Desktop_AdditionalBossDefeated(int);
int Desktop_MysticUpdate(EntityHeavyMystic*);
int Desktop_RiderUpdate(EntityHeavyRider*);
void Desktop_RiderMove(EntityHeavyRider*);
int Desktop_GachaUpdate(EntityGachapandora*);
int Desktop_MeterDroidUpdate(EntityMeterDroid*);
int Desktop_AmoebaDroidUpdate(EntityAmoebaDroid*);
int Desktop_ShiversawUpdate(EntityShiversaw*);
int Desktop_ShiversawDraw(EntityShiversaw*);
int Desktop_GigaUpdate(EntityGigaMetal*);
int Desktop_GigaDefeat(EntityGigaMetal*);
int Desktop_PuyoActive(void);
int Desktop_PuyoBeanSlot(int);
void Desktop_PuyoClip(Entity*,int);
int Desktop_CPZBossUpdate(EntityCPZBoss*);
int Desktop_DiveActive(void);
EntityPlayer *Desktop_ScrewPlayer(EntityScrewMobile*);
int Desktop_ScrewUpdate(EntityScrewMobile*);
int Desktop_DiveUpdate(EntityDiveEggman*);
int Desktop_ScrewDraw(EntityScrewMobile*);
int Desktop_DiveWater(EntityWater*,int);
void Desktop_DivePoolDraw(void);
int Desktop_UberActive(void);
int Desktop_UberUpdate(EntityUberCaterkiller*);
int Desktop_UberMystic(EntityHeavyMystic*);
int Desktop_HatterUpdate(EntityHatterkiller*);
int Desktop_TornadoUpdate(EntityTornado*);
int Desktop_TornadoDraw(EntityTornado*);
EntityPlayer *Desktop_TornadoPilot(void);
int Desktop_UberClip(int);
Entity *Desktop_UberOwnFx(Entity*);
int Desktop_PhantomActive(void);
int Desktop_PhantomActor(Entity*,int);
int Desktop_PhantomMove(Entity*,Hitbox*,Hitbox*);
int Desktop_PhantomWarpFX(void);
int Desktop_PhantomPocket(int);
int Desktop_PhantomReturn(void);
void Desktop_PhantomClip(int);
int Desktop_PhantomY(int);
int Desktop_PhantomOwned(Entity*);
int Desktop_LaundroActive(void);
int Desktop_LaundroUpdate(EntityLaundroMobile*);
int Desktop_LaundroWater(EntityWater*,int);
int Desktop_LaundroBossMove(EntityLaundroMobile*,Hitbox*,Hitbox*);
int Desktop_MegaActive(void);
int Desktop_MegaUpdate(EntityMegaOctus*);
int Desktop_MegaPlatform(EntityTilePlatform*);
int Desktop_DrillerActive(void);
int Desktop_DrillerUpdate(EntityDrillerdroid*);
int Desktop_CrimsonUpdate(EntityCrimsonEye*);
int Desktop_CrimsonActive(void);
int Desktop_HeavyKingUpdate(EntityHeavyKing*);
int Desktop_HeavyKingActive(void);
int Desktop_DBTowerUpdate(EntityDBTower*);
int Desktop_PistonUpdate(EntityEggPistonsMKII*);
int Desktop_PistonDraw(EntityEggPistonsMKII*);
int Desktop_SqueezeUpdate(EntityBigSqueeze*);
int Desktop_SpiderUpdate(EntitySpiderMobile*);
int Desktop_SpiderPlatform(EntitySpiderMobile*);
void Desktop_SpiderClip(Entity*,int);
int Desktop_ChemicalPoolDraw(EntityChemicalPool*);
int Desktop_MeterDroidChooseValve(EntityMeterDroid*);
int Desktop_MeterDroidPopPlatforms(void);
int Desktop_MeterRoofTransition(EntitySpikes*);
int Desktop_GasLaunchVelocity(EntityGasPlatform*,int);
int Desktop_DERUpdate(EntityDERobot*);
int Desktop_HotaruCircle(int,int,int,uint32,int);
int Desktop_HotaruUpdate(EntityHotaruHiWatt*);
int Desktop_GunnerUpdate(EntityHeavyGunner*);
int Desktop_GunnerDraw(EntityHeavyGunner*);
void Desktop_BossPalette(int);
int Desktop_WeatherHeld(void);
int Desktop_WeatherDraw(EntityWeatherMobile*);
int Desktop_WeatherUpdate(EntityWeatherMobile*);
int Desktop_WeatherDefeated(EntityWeatherMobile*);
#endif

int Desktop_ERZActive(void);
int Desktop_ERZHeld(void);
int Desktop_ERZUpdate(Entity *e);
int Desktop_ERZHoverX(void);
int Desktop_ERZExitY(void);
void Desktop_ERZRingCreated(EntityRing *ring);

int Desktop_ERZRingSpawn(Vector2*);
void Desktop_ERZTeleport(Vector2,Vector2);
int Desktop_ERZCircle(int,int,int);

void Desktop_ERZAppear(Entity*);

void Desktop_CheckpointCreated(EntityStarPost*);
void Desktop_CheckpointActivated(EntityStarPost*,EntityPlayer*);

void Desktop_BossWindowClip(Entity*,int);
int Desktop_PuyoInput(EntityPuyoBean*);

void Desktop_BossWindowFX(Entity*,int);

int Desktop_PuyoCharacterFade(EntityCPZBoss*);

void Desktop_GigaHitSlow(void);

int Desktop_BackgroundPlayerTransported(void);

int Desktop_GigaHurt(EntityPlayer*);
int Desktop_GigaBombSpeed(void);

void Desktop_NativeBossChildTick(void);
int Desktop_NativeBossPlayerBefore(EntityPlayer *player);
int Desktop_NativeBossPlayerLate(EntityPlayer *player);
int Desktop_GigaHitRecoil(EntityPlayer *player);
int Desktop_PhantomEnd(void);
void Desktop_KingChain(EntityKingClaw *claw);

int Desktop_NativeLaundroEntry(void);
void Desktop_NativeLaundroPhase2(EntityPlayer*);

void Desktop_RaySfxDecay(void);
int Desktop_RaySfxLevel(int swoop);

int Desktop_PlayerAuxSlot(EntityPlayer*,int trail);

void Desktop_SqueezeRods(EntityBigSqueeze*);

int Desktop_NativeEncounter(void);
EntityPlayer* Desktop_BossLeader(void);
int Desktop_NativeOpeningBar(EntityBreakBar*,int);
int Desktop_NativeShiftParty(EntityPlayer*,int,int);

int Desktop_BossTargetAlive(EntityPlayer*);

int Desktop_LevelObjectSuspended(void*);

int Desktop_NativePlatformUpdate(void*);
int Desktop_CPZPlatformBegin(void*);
void Desktop_CPZPlatformEnd(int);

void Desktop_TwistedTubeChild(void*,void*);

int Desktop_ChemicalPoolUpdate(void*);
void Desktop_CPZObjectCreated(void*);
void Desktop_CPZReagentChild(void*,void*);
int Desktop_CPZReagentPoolAllowed(void*,void*);

int Desktop_CPZSyringeLinked(void*,void*);
void* Desktop_CPZTransportTarget(void*,int);
void Desktop_CPZTransportTouch(void*);

void Desktop_CPZTwistedExit(void*);

int Desktop_DebugInput(void);

int Desktop_CPZSyringeLiquid(void*);


int Desktop_ChemicalBallUpdate(void*);
int Desktop_ChemicalBallDraw(void*);

uint16 Desktop_TerrainGetTile(void*,uint16,int,int);
void Desktop_TerrainSetTile(void*,uint16,int,int,uint16);
void*Desktop_TerrainDebris(void*,void*,int,int);
int Desktop_TerrainDrawTile(void*,uint16);

void*Desktop_ZipLinePrevious(void*);

void Desktop_ZipLineDrawBounds(void*);

int Desktop_BossSameEncounter(Entity*);

int Desktop_SPZObjectUpdate(void*);
void Desktop_SPZChild(void*,void*);
int Desktop_SPZSameGroup(void*,void*);
void Desktop_SPZBackgroundAudit(void*);

int Desktop_SPZ2Update(void*);
int Desktop_SPZ2LottoStatic(void);
void*Desktop_SPZCableNode(void*,int);
void Desktop_SPZLineBounds(int,int,int,int);
void Desktop_SPZCableAbort(void*);
int Desktop_SPZLottoCanCapture(void*,void*);

void Desktop_SPZLottoUI(void*,void*,int);
void Desktop_SPZLottoUIEntry(void*);
int Desktop_SPZLottoUIKeep(void*);

int Desktop_PlatformPushLanding(void*);

int Desktop_SPZInverterAccept(void*,void*);
void Desktop_SPZInverterClaim(void*,void*);
int Desktop_SPZInverterOutside(void*,void*);

EntityPlayer *Desktop_FlightPassenger(EntityPlayer*);
EntityPlayer *Desktop_FlightCarrier(EntityPlayer*);

// Scoped dummy ice traction; ordinary Mania movement is unchanged.
int Desktop_PlayerSlippery(EntityPlayer *player);

int Desktop_StickyEscape(EntityPlayer *player);
int Desktop_RandomMonitor(EntityPlayer *owner);

int Desktop_SPZScriptOwns(EntityPlayer*);
void Desktop_SPZLottoCapture(void*,EntityPlayer*);

void Desktop_SPZFunnelCapture(void*,EntityPlayer*);

int Desktop_PlayfulHurt(EntityPlayer*);

void Desktop_SonicRunFrames(uint16 file);
void Desktop_ResetSonicRunFrames(void);
