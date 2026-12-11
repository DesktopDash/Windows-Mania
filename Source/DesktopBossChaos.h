// Extra free-desktop encounters. Stage/transport encounters retain their single
// owner; this opt-in mode does not remove the engine's entity allocation limits.
static int multipleBosses,chaosCount;
static void settingsCommand(int,POINT);
static int chaosEligible(int k){return (k>=1&&k<=17)||k==22||k==24||k==25;}
static void chaosClear(void),chaosSpawn(int),chaosTick(void);
static void chaosWatchPrimary(void);
static int chaosSame(Entity*),chaosOwnerOf(Entity*),chaosHasBody(int),chaosActor(EntityPlayer*),chaosTestCommand(const char*);
static int bossBlockFreeSilver(void){for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++)if(!RSDK_GET_ENTITY_GEN(s)->classID)return 1;return 0;}
