// Native stage loaders can add Debug entries while a boss is being attached.
// These remain manually selectable, but never enter the random-spawn pool.
static const char*bossDebugLabel(int cls){
#define BOSS_LABEL(name,label) if(name&&cls==name->classID)return label;
 BOSS_LABEL(SilverSonic,"Silver Sonic boss") BOSS_LABEL(DDWrecker,"DD Wrecker boss") BOSS_LABEL(MetalSonic,"Metal Sonic boss") BOSS_LABEL(GigaMetal,"Giant Metal Sonic boss")
 BOSS_LABEL(HeavyShinobi,"Heavy Shinobi boss") BOSS_LABEL(HeavyMystic,"Heavy Magician boss") BOSS_LABEL(HeavyRider,"Heavy Rider boss") BOSS_LABEL(Gachapandora,"Gachapandora boss") BOSS_LABEL(DERobot,"Death Egg Robot boss") BOSS_LABEL(HotaruHiWatt,"Hotaru Hi-Watt boss") BOSS_LABEL(WeatherMobile,"Weather Globe boss") BOSS_LABEL(HeavyGunner,"Heavy Gunner boss")
 BOSS_LABEL(PhantomKing,"Phantom King boss") BOSS_LABEL(KleptoMobile,"Klepto Mobile boss") BOSS_LABEL(MeterDroid,"Meter Droid boss") BOSS_LABEL(AmoebaDroid,"Amoeba Droid boss") BOSS_LABEL(Shiversaw,"Shiversaw boss") BOSS_LABEL(BigSqueeze,"Big Squeeze boss") BOSS_LABEL(SpiderMobile,"Spider Mobile boss") BOSS_LABEL(EggPistonsMKII,"Egg Pistons boss") BOSS_LABEL(CPZBoss,"Mean Bean Machine boss")
 BOSS_LABEL(UberCaterkiller,"Mirage Saloon - Uber Caterkiller boss") BOSS_LABEL(Hatterkiller,"Mirage Saloon - Uber Caterkiller starter") BOSS_LABEL(DBTower,"Mirage Saloon - Uber Caterkiller tower") BOSS_LABEL(DiveEggman,"Dive Eggman boss") BOSS_LABEL(ScrewMobile,"Dive Eggman boss machinery") BOSS_LABEL(HeavyKing,"Heavy King boss") BOSS_LABEL(CrimsonEye,"Crimson Eye boss") BOSS_LABEL(Drillerdroid,"Drillerdroid boss") BOSS_LABEL(MegaOctus,"Mega Octus boss") BOSS_LABEL(LaundroMobile,"Laundro-Mobile boss") BOSS_LABEL(PhantomEgg,"Phantom Egg boss")
#undef BOSS_LABEL
 return NULL;
}
static int randomItemAllowed(int index){return index>=0&&index<DebugMode->itemCount&&!bossDebugLabel(DebugMode->classIDs[index]);}
static uint8 badnikPaletteClass[1024];
static void bindBadnikPalettes(void){
#define BADNIK_PALETTE(name) if(name&&name->classID>0&&name->classID<1024)badnikPaletteClass[name->classID]=1;
 BADNIK_PALETTE(ItemBox) BADNIK_PALETTE(CheckerBall) BADNIK_PALETTE(Motobug) BADNIK_PALETTE(BuzzBomber) BADNIK_PALETTE(Crabmeat) BADNIK_PALETTE(Newtron) BADNIK_PALETTE(Splats) BADNIK_PALETTE(Chopper) BADNIK_PALETTE(Batbrain) BADNIK_PALETTE(Rhinobot) BADNIK_PALETTE(Caterkiller) BADNIK_PALETTE(CaterkillerJr)
#undef BADNIK_PALETTE
}
