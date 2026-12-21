// Desktop shell for the real Mania game logic. Retail assets remain local.
#include "Game.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <dwmapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <mmsystem.h>
#include <commctrl.h>
#include <psapi.h>
#include <stdio.h>
#include <math.h>
#include <ctype.h>
#include <stdint.h>
#include "DesktopInfinity.h"
#include "DesktopStability.inc"

static int autoCount;
int Desktop_SPZScriptOwns(EntityPlayer*);static int Desktop_SPZLottoGrounded(EntityPlayer*);
static void autoReleaseNativeCaptures(void);
static int autoOwned(EntityPlayer*),autoManual(EntityPlayer*),autoActive(void),autoBefore(EntityPlayer*),autoMayPush(EntityPlayer*,HWND);
static void autoSet(int),autoSpawn(int),autoStateInput(void),autoTick(int);
static void menuClockStop(void);
static void menu31Run(void);
static int performanceReportActive;
static void performanceReportToggle(void),performanceReportStop(void),performanceReportBeginFrame(void),performanceReportDrawBegin(void),performanceReportEndFrame(double);
static void removeOneOpponent(EntityPlayer*);
static void spawnVariant(int,int,int,int);
#define DESKTOP_SPAWN_LIMIT (TEMPENTITY_COUNT-512)
static int desktopSpawnAllowed(void);
static int characterGrabTarget(int,int);
static int randomVariantCount(int);
static void desktopDebugSpawn(int);
static int desktopPlacementFacing(void);
static int cpzChemicalPointHidden(Entity*,int,int);
static void desktopSignRegister(void),desktopSignPreview(void),desktopSignSpawn(void),desktopCPZRegister(void);
static void desktopLevelObjectDetach(Entity*),desktopLevelObjectDelete(Entity*),desktopLevelObjectTranslate(Entity*,int,int);
static int desktopChemicalDraw(EntityChemicalPool*),desktopChemicalOwned(EntityChemicalPool*);
static EntityChemicalPool*desktopChemCreate(int,int,int);
static void desktopChemEditorPreview(int,int,int);
static uint32 compositePixel(int,uint16);
static void cpzPresetsRegister(void),cpzPresetTranslate(Entity*,int,int),cpzPresetDelete(Entity*),cpzPresetSuspend(Entity*);
static int cpzOwns(Entity*),cpzDebugEntry(int);
static int cpzPresetLabel(int,int,char*,size_t),cpzPresetPreviewBottom(int,int),cpzPresetMenu(HMENU,int),cpzPresetCommand(int,int,int);
static void terrainNativeRegister(void);
static int nativePlatformFrames(Entity*),nativePlatformClack(Entity*),nativePlatformOrbitRoot(Entity*);
static const char*nativePlatformFolderFor(Entity*);
static int nativePlatformLabel(int,int,char*,size_t),nativePlatformMenu(HMENU,int),nativePlatformCommand(int,int,int);
static void nativePlatformsRegister(void),legacyPlatformsRegister(void);
static int legacyPlatformMenu(HMENU,int),legacyPlatformCommand(int,int,int),legacyPlatformLabel(int,int,char*,size_t);
static int platformArtworkOrder(int);
static int ghzDebugEntry(int);
static void cpzAdvancedTick(void),cpzAdvancedRelease(void),cpzAdvancedResetSlot(int),cpzAdvancedTranslateSlot(int,int,int),cpzAdvancedDirty(void);
static void randomDisplayPoint(int*,int*),randomItemSpawnsTick(int),desktopObjectFeatures(void);
static int buddyPhaseAlpha=255,buddyPhaseTarget=255;
static int gunnerBackgroundTravel(void);
int Desktop_BackgroundPlayerTransported(void);
static int sceneOpacity=255,behindFocusedWindow,presentationOrderDirty=1;static int lifecycleMode;static int introAudioEnabled=1,exitAudioEnabled=1,lifeDropFade;static char lifecycleTitleTrack[64];static void setGameplayPaused(int);
static int chaosCurrent;
static int nativeBossMode(void){static int mode=-1;if(mode<0)mode=getenv("DESKTOP_MANIA_NATIVE_BOSS")!=NULL;return mode;}
int Desktop_NativeEncounter(void);
static EntityPlayer*nativeBossTarget(Entity*,int);
static int bossWindowOwn(Entity*);
static EntityPlayer*nativeBossPlanePilot(EntityTornado*);static int nativeBossControlled(EntityPlayer*);static void nativeBossDraw(void);static int nativeBossParentActive(void);static int nativeBossStart(int);static void nativeBossTick(void);static int nativeBossParentBefore(EntityPlayer*);static void nativeBossClose(void);
static int backgroundMode(void);
static void backgroundChildTick(void);
static int backgroundMusicMatching(void);
static HWND overlay, engineWindow, terrainWindow, focusWindow;
static void backgroundTrackMovement(void);
static HWND spriteWindows[129];static int spriteWindowCount=1,spriteWindowVisible=-1;
static unsigned char spriteTiles[128],visibleSpriteTiles[128];
static RECT spriteTileBounds[128];
static void markSpriteTiles(int,int,int,int);
static int performance91Test(void);
static int presentationWindow(HWND h){if(!h)return 0;if(h==overlay||h==terrainWindow||h==focusWindow)return 1;for(int n=1;n<spriteWindowCount;n++)if(spriteWindows[n]==h)return 1;return 0;}


static HDC terrainDC;static HBITMAP terrainDIB;static uint32 *terrainPixels;
static uint16 *terrainFrame;static RECT terrainBounds;static int terrainVisible,terrainUpdates;
static HDC memoryDC;
static HBITMAP dib;
static HGDIOBJ oldBitmap;
static uint32_t *pixels;
static uint32_t colors565[65536];
static uint32_t *compositePixels;
static uint16 *composite565,*spriteBefore,*spriteSource;
static size_t spriteScratchCapacity;
static int hasCompositePixels;
static int *xSamples,*xSampleEnds;
static int physicalW, physicalH, originX, originY, testDisplayOffsetX, worldW, worldH=600, frames;
static double scaleX, scaleY;
static int gameScalePercent=100,gameScaleMinimum=60,gameScalePending=100;
static void showGameScale(void);
static ULONGLONG selectionStart[256],selectionLast[256];static int selectionRepeatActive,testSelectionKey,testSelectionFrames;
static int gameplayPaused;static ULONGLONG pauseStarted;
static int ready, controls = 1, windowCollision = 1, pushWindows = 1, dragging, menuOpen;
// Gameplay cleanup must never release the native menu's mouse capture.
static void releaseGameCapture(void){if(!menuOpen&&GetCapture()==overlay)ReleaseCapture();}
static int focusOnClick=1,testNativePresentation;
static int oldKeys[256], dragDX, dragDY, tossX, tossY, spawned, selection;
static int dragPlayerSlot;
static int dragItemSlot=-1,itemDragDX,itemDragDY,pickSerial;
static uint16 dragItemClass;
static RECT itemBounds[ENTITY_COUNT];
static int itemDrawOrder[ENTITY_COUNT];
static int debugPreviewCapture;
static int woodrowRecordRemaining,woodrowRecordIndex,woodrowRecordVariant,spzRecordMode,spzPictureDelay;
typedef struct{RECT rect;int slot,classID;SpriteFrame frame;int hasFrame,x,y,fx,flip,rotation,scaleX,scaleY;}ItemPickRegion;
static ItemPickRegion itemPickRects[ENTITY_COUNT*8];static int itemPickCount;
static HWND spawnDummyTab(POINT);static BOOL CALLBACK enumWindows(HWND,LPARAM);
static void desktopCarryBefore(EntityPlayer*);
static void desktopCarrySurface(EntityPlayer*,int,int);
static HWND standingWindow;
#define DESKTOP_SELECTION_HANDLE ((HWND)(INT_PTR)-86)
static HWND supportWindows[DESKTOP_ACTOR_COUNT];static RECT supportRects[DESKTOP_ACTOR_COUNT];
static int supportYs[DESKTOP_ACTOR_COUNT]={-1,-1,-1,-1,-1,-1},supportLs[DESKTOP_ACTOR_COUNT],supportRs[DESKTOP_ACTOR_COUNT];
static RECT standingRect;
static int supportY=-1,supportLeft,supportRight;
static Vector2 desktopCamera;
static POINT lastMouse;static ULONGLONG tossSampleAt;
static NOTIFYICONDATAA tray;
static FILE *trace;
static unsigned long presented;
static RECT spriteBounds;
static void (*originalDrawSprite)(Animator*,Vector2*,bool32);
static const SpriteFrame *(*nativeSpriteFrame)(const void*);
static int (*attachObject)(const char*,const char*);
static int (*beginSpritePalette)(const void*);
static void (*endSpritePalette)(void);
static uint8 externalClass[256];
static int spzChildItem(Entity*);
static int spzChildHeld(Entity*);
static Entity*spzPickAnchor(Entity*);
static int spzPathCountFor(Entity*);
static int spzSpriteEntity(Entity*);
static const char *extraItemNames[256];
typedef struct {uint16 frames,frame;int collision;char label[80];const char*zone;} PlatformStyle;
static PlatformStyle platformStyles[192];static int platformStyleCount;
static uint16 legacyPlatformStyle[DEBUGMODE_OBJECT_COUNT];static char legacyPlatformNames[DEBUGMODE_OBJECT_COUNT][96];
static void platformPreview(void);
static void platformLRPreview(void);
static void platformUDPreview(void);
static void platformLRSpawn(void);
static void platformUDSpawn(void);
static int platformModeAt(int index){return DebugMode->spawn[index]==platformLRSpawn?1:DebugMode->spawn[index]==platformUDSpawn?2:0;}
static LARGE_INTEGER perfFrequency,perfStart;
static double presentTotalMs,presentMaxMs;
static int perfFrames;
static int presentationFPS=60;
static int testMode,testControlFocus=1,spawnStressSilent;
static int testDeathStress,testDeathStressDone,testDeathStressStart;
static void (*effectsToggle)(int);static int effectsEnabled=1;
static void (*soundToggle)(int);static float (*audioPeak)(void);static int soundEnabled=1;
static int bossMusicTrack,bossMusicEnabled=1,musicPlayingKind,bossMusicSilence,musicFadeTicks,musicFadeIn;
static const char*bossSong(int track){return track==1?"BossMini.ogg":track==3?"BossHBH.ogg":track==4?"BossEggman1.ogg":track==5?"BossEggman2.ogg":track==6?"BossFinal.ogg":track==7?"EggReverie.ogg":track==8?"BossPuyo.ogg":"MetalSonic.ogg";}
static uint32 bossLoop(int track){return track==1?276105:track==3?70560:track==4?282240:track==5?264600:track==6?302400:track==7?176400:track==8?846720:1;}
static uint32 stageResumePos;static int stageResumeTrack;
static int musicEnabled=0,infiniteLives=1,wrapScreen=1,showStats=1,respawnTimer,gameOver,deaths;
static int keepBossesAfterDeath,bossRetainedDeath;
static int draggedWindowsPushPlayers=1;
static unsigned long long elapsedTicks;
static char settingsFile[MAX_PATH];
static void (*originalStopChannel)(uint32);
static int32 (*originalPlayStream)(const char*,uint32,uint32,uint32,bool32);
static HWND hudWindow;
static HDC hudDC;
static HBITMAP hudBitmap;
static uint32 *hudPixels;
static EntityHUD desktopHUD;
static int drawingHUD,hudPixelW,hudPixelH,hudRow;
static double hudScale;
static int knucklesClimb=1,knucklesEdgeClimb=0,climbing,climbSide,climbEdge;
static HWND climbWindow;
typedef struct{int active,side;HWND window;int edge;}DesktopClimbContext;
static DesktopClimbContext characterClimbs[DESKTOP_ACTOR_COUNT];
static DesktopClimbContext climbRead(void){return (DesktopClimbContext){climbing,climbSide,climbWindow,climbEdge};}
static void climbWrite(DesktopClimbContext c){climbing=c.active;climbSide=c.side;climbWindow=c.window;climbEdge=c.edge;}
typedef struct {const char *label,*file;uint32 loop;} DesktopTrack;
static const DesktopTrack tracks[]={
    {"Green Hill - Act 1","GreenHill1.ogg",776160},{"Green Hill - Act 2","GreenHill2.ogg",775552},
    {"Chemical Plant - Act 1","ChemicalPlant1.ogg",680400},{"Chemical Plant - Act 2","ChemicalPlant2.ogg",680400},
    {"Studiopolis - Act 1","Studiopolis1.ogg",1146600},{"Studiopolis - Act 2","Studiopolis2.ogg",311142},
    {"Flying Battery - Act 1","FlyingBattery1.ogg",158760},{"Flying Battery - Act 2","FlyingBattery2.ogg",70560},
    {"Press Garden - Act 1","PulpSolstice1.ogg",318316},{"Press Garden - Act 2","PulpSolstice2.ogg",226625},
    {"Stardust Speedway - Act 1","StardustSpeedway1.ogg",432894},{"Stardust Speedway - Act 2","StardustSpeedway2.ogg",1},
    {"Hydrocity - Act 1","Hydrocity1.ogg",1},{"Hydrocity - Act 2","Hydrocity2.ogg",329797},
    {"Mirage Saloon - Act 1 (Sonic / Tails)","MirageSaloon1.ogg",48510},
    {"Mirage Saloon - Act 1 (Knuckles)","MirageSaloon1k.ogg",1007820},
    {"Mirage Saloon - Act 2","MirageSaloon2.ogg",179390},
    {"Oil Ocean - Act 1","OilOcean1.ogg",358389},{"Oil Ocean - Act 2","OilOcean2.ogg",176400},
    {"Lava Reef - Act 1","LavaReef1.ogg",497329},{"Lava Reef - Act 2","LavaReef2.ogg",769745},
    {"Metallic Madness - Act 1","MetallicMadness1.ogg",470400},{"Metallic Madness - Act 2","MetallicMadness2.ogg",296056},
    {"Titanic Monarch - Act 1","TitanicMonarch1.ogg",184069},{"Titanic Monarch - Act 2","TitanicMonarch2.ogg",384873}
};
#define TRACK_COUNT ((int)(sizeof(tracks)/sizeof(tracks[0])))
static void logLine(const char*);
static int selectedTrack,musicRotationMode,musicRotationMinutes=5,musicRotationBag[TRACK_COUNT],musicRotationIndex=TRACK_COUNT;
static ULONGLONG musicRotationDeadline;
static int bossSuperOverride;
static int superForms=1,dropDash=1,instaShield,peelout,buddyCharacter;
int Desktop_IsOpponent(EntityPlayer*);int Desktop_PlayerPhases(EntityPlayer*);
static ULONGLONG randomItemDeadline;
static double randomSpawnSeconds;
static int randomBatchCount[3]={1,1,1},randomPending[3];
static uint8 randomExcluded[DEBUGMODE_OBJECT_COUNT];
#define RANDOM_VARIANT_BYTES 32
static uint8 randomVariantExcluded[DEBUGMODE_OBJECT_COUNT][RANDOM_VARIANT_BYTES];
static void debugItemLabel(int,int,char*,size_t);
static int randomMonitorExcluded[ITEMBOX_COUNT];
static int autoRunMode,wrapObjects=1,hostileCPU,itemsFollowTaskbar;static uint8 wrappedClasses[1024];static uint16 freedAnimalAge[ENTITY_COUNT];
typedef struct {
    int kind,dying,waitingRespawn,respawnAge,charge,dash,cooldown,jump,clash,stuck,recoveries,target,targetType,bestDistance,flightJump,dropActive,age,monitorRolls,monitors,monitorDue[2],paletteIndex,allowTransform,flightContact,tailsHigh,progressTarget,blockedNext,blockedMonitors[8],blockedUntil[8],rayDive,raySwoop,savedRayDive,savedRaySwoop,climbSide,instaTried,instaTicks,instaSlot,peelReleased;
    HWND climbWindow;
    Vector2 lastProgress,previousPosition,blockedPosition[8],flightTarget,flightTargetVelocity,flightAim;
    int spawnPending,fullPower;
    int superHitCooldown;
    int flightAimFrames,closeGainFrames,wrongWayFrames,dodgeFrames,dodgeVX,lastPlayerRising,flightRemaining,flightCooldown,wasFlying;
    uint32 colors[PLAYER_PRIMARY_COLOR_COUNT],savedColors[PLAYER_PRIMARY_COLOR_COUNT];
    int active,manual,controllerEnabled,controllerPrime,controllerDevice,jumpOld;
    RSDKControllerState input;
} DesktopOpponentState;
#define DESKTOP_OPPONENT_CAPACITY 5
#define DESKTOP_REGULAR_OPPONENTS 4
static int spawningBossOpponent;
// Native callbacks select one state, then restore the caller before another actor runs.
static DesktopOpponentState opponents[DESKTOP_OPPONENT_CAPACITY];
static int opponentIndex;
static const int opponentSlots[DESKTOP_OPPONENT_CAPACITY]={SLOT_PLAYER3,SLOT_PLAYER4,4,SLOT_PLAYER2,5};
#define opponent (opponents[opponentIndex])
#define opponentManual (opponent.manual)
#define opponentControllerEnabled (opponent.controllerEnabled)
#define opponentControllerPrime (opponent.controllerPrime)

static int buddyDying,buddyAwayTicks,multiplayerCoopArena;
static int opponentDeathBehavior;
static int controlledOpponentCoop,controlledOpponentMonitors=1,controlledOpponentRespawn=1;
static void desktopControllerTransform(EntityPlayer*,RSDKControllerState*);static void opponentRespawnTick(void);static void opponentFinishEncounter(void);static void opponentQueueRespawn(EntityPlayer*);static int opponentWaitingBefore(EntityPlayer*);
static int rivalWaiting,rivalDeathAge,rivalRespawnRequested;
static void coopRestore(EntityPlayer*,EntityPlayer*);
static int bossEncounterRunning(void);
void Desktop_Move(EntityPlayer*,Hitbox*,Hitbox*);
static int bossVictoryBefore(EntityPlayer*);
static void bossVictoryEnd(void);
static int bossOpponentActor(EntityPlayer*);
static int bossOpponentMonitorsAllowed(void);
static int coopRoster[DESKTOP_ACTOR_COUNT],coopDead[DESKTOP_ACTOR_COUNT],coopDeathAge[DESKTOP_ACTOR_COUNT],coopActive,coopDeathPaid;
static int controllerManual;
static void Desktop_OpponentManualInput(void);static void opponentTookControl(void);
static int superMusicActive,superMusicEnabled=0,superFlight;static int buddyControllerEnabled,buddyManual,buddyDevice=-1,buddyJumpOld,buddyTestFrames,buddyTestRight;
static RECT mainMonitor;
#include "DesktopRunAnimation.inc"
static void applyAbilities(void){
    globals->medalMods&=~(MEDAL_NODROPDASH|MEDAL_INSTASHIELD|MEDAL_PEELOUT);
    if(!dropDash)globals->medalMods|=MEDAL_NODROPDASH;
    if(instaShield)globals->medalMods|=MEDAL_INSTASHIELD;
    if(peelout)globals->medalMods|=MEDAL_PEELOUT;
    desktopRunSettingChanged();
}
int Desktop_SuperAllowed(void){return superForms||bossSuperOverride;}
void Desktop_RecordStageTrack(const char *path,uint32 loop)
{
    if(getenv("DESKTOP_MUSIC_PROBE")){
        FILE*f=fopen("probe-track.txt","w");if(f){fprintf(f,"%s %u\n",path,loop);fclose(f);}ExitProcess(0);
    }
}
static int32 playStream(const char *name,uint32 channel,uint32 start,uint32 loop,bool32 async)
{
    if(nativeBossMode())return channel;
    if(lifecycleMode==1&&channel==0&&(!introAudioEnabled||strcmp(name,lifecycleTitleTrack))){if(testMode){char note[160];snprintf(note,sizeof(note),"INTRO blocked gameplay stream=%s",name);logLine(note);}return channel;}
    if(!musicEnabled&&lifecycleMode!=1){RSDK.StopChannel(channel);return channel;}
    if(channel==0&&bossMusicSilence)return channel;
    if(bossMusicTrack&&bossMusicEnabled&&channel==0&&musicPlayingKind==3&&RSDK.ChannelActive(0))return channel;
    if(bossMusicTrack&&bossMusicEnabled&&channel==0){name=bossSong(bossMusicTrack);loop=bossLoop(bossMusicTrack);}
    if(channel==0){
        int kind=(bossMusicTrack&&bossMusicEnabled)?3:!strcmp(name,tracks[selectedTrack].file)?1:2;
        if(musicPlayingKind==1&&kind!=1&&RSDK.ChannelActive(0)){stageResumePos=RSDK.GetChannelPos(0);stageResumeTrack=selectedTrack;}
        if(kind==1&&musicPlayingKind!=1&&stageResumeTrack==selectedTrack)start=stageResumePos;
        musicPlayingKind=kind;
        if(testMode){char line[200];snprintf(line,sizeof(line),"STREAM kind=%d file=%s start=%u",kind,name,start);logLine(line);}
    }
    return originalPlayStream(name,channel,start,loop,async);
}
static void stopChannel(uint32 channel){if(lifecycleMode==1&&channel==0)return;if(channel==0&&musicEnabled&&bossMusicTrack&&bossMusicEnabled&&musicPlayingKind==3&&RSDK.ChannelActive(0))return;if(channel==0&&musicPlayingKind==1&&RSDK.ChannelActive(channel)){stageResumePos=RSDK.GetChannelPos(channel);stageResumeTrack=selectedTrack;}originalStopChannel(channel);}
void Desktop_InitAPI(void){stabilityInit();if(nativeBossMode()){originalPlayStream=RSDK.PlayStream;RSDK.PlayStream=playStream;return;}if(backgroundMode())return;originalPlayStream=RSDK.PlayStream;RSDK.PlayStream=playStream;originalStopChannel=RSDK.StopChannel;RSDK.StopChannel=stopChannel;}
static void saveOption(const char *key,int value){if(!testMode)WritePrivateProfileStringA("Desktop",key,value?"1":"0",settingsFile);}
static void saveInteger(const char*key,int value){if(!testMode){char text[16];snprintf(text,sizeof(text),"%d",value);WritePrivateProfileStringA("Desktop",key,text,settingsFile);}}
#include "DesktopMasterVolume.inc"
static void setFocusMode(int enabled){
    focusOnClick=enabled;
    for(int n=0;n<spriteWindowCount+1;n++){HWND target=n==0?terrainWindow:n==1?overlay:spriteWindows[n-1];if(!target)continue;LONG_PTR style=GetWindowLongPtr(target,GWL_EXSTYLE);
        if(enabled)style&=~WS_EX_NOACTIVATE;else style|=WS_EX_NOACTIVATE;
        SetWindowLongPtr(target,GWL_EXSTYLE,style);
        SetWindowPos(target,NULL,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}
    saveOption("ClickToFocus",enabled);
}
static void setEffects(int enabled){effectsEnabled=enabled!=0;if(!effectsEnabled&&!musicEnabled&&musicPlayingKind==2)RSDK.StopChannel(0);if(effectsToggle)effectsToggle(effectsEnabled);saveOption("SoundEffects",effectsEnabled);}
static void dummyMediaGlobalSound(int);
static void setSound(int enabled){dummyMediaGlobalSound(enabled);soundEnabled=enabled!=0;if(soundToggle)soundToggle(soundEnabled);saveOption("Sound",soundEnabled);}
static void setMusic(int enabled){musicEnabled=enabled;if(enabled&&!bossMusicSilence&&!(bossMusicTrack&&bossMusicEnabled&&musicPlayingKind==3&&RSDK.ChannelActive(0))){Music_SetMusicTrack(tracks[selectedTrack].file,TRACK_STAGE,tracks[selectedTrack].loop);Music_PlayTrack(TRACK_STAGE);}else if(!enabled){Music_Stop();musicPlayingKind=0;}saveOption("Music",enabled);}
static void restoreDesktopMusic(void){if(chaosCurrent)return;
    superMusicActive=0;
    if(bossMusicSilence||(bossMusicTrack&&bossMusicEnabled))return;
    if(musicPlayingKind==1)return;
    Music_ClearMusicStack();destroyEntitySlot(SLOT_MUSIC);
    Music->activeTrack=Music->nextTrack=TRACK_STAGE;Music->restartTrackID=TRACK_STAGE;
    globals->suppressAutoMusic=false;superMusicActive=0;
    if(musicEnabled){Music_SetMusicTrack(tracks[selectedTrack].file,TRACK_STAGE,tracks[selectedTrack].loop);Music_PlayTrack(TRACK_STAGE);}
}
static EntityPlayer*player(void);
static void setSuperMusic(int enabled){superMusicEnabled=enabled;globals->superMusicEnabled=enabled;saveOption("SuperMusic",enabled);
    if(!enabled)restoreDesktopMusic();else if(musicEnabled && player()->superState==SUPERSTATE_SUPER){Music_PlayTrack(TRACK_SUPER);superMusicActive=1;}}
static void setBossMusic(int enabled){bossMusicEnabled=enabled!=0;saveOption("BossMusic",bossMusicEnabled);if(!musicEnabled)return;if(bossMusicTrack&&bossMusicEnabled){Music_SetMusicTrack(bossSong(bossMusicTrack),TRACK_MINIBOSS,bossLoop(bossMusicTrack));Music_PlayTrack(TRACK_MINIBOSS);}else restoreDesktopMusic();}
static void setSuperFlight(int enabled){superFlight=enabled;saveOption("SuperFlight",enabled);EntityPlayer*p=player();if(!enabled&&p->state==ERZStart_State_PlayerSuperFly){p->state=Player_State_Air;p->onGround=false;p->stateAbility=Player_JumpAbility_Sonic;}}
static void musicFadeTick(void){
    if(!musicFadeTicks)return;if(!musicEnabled||bossMusicSilence||bossMusicTrack){musicFadeTicks=0;return;}
    --musicFadeTicks;RSDK.SetChannelAttributes(0,musicFadeIn?(12-musicFadeTicks)/12.0f:musicFadeTicks/12.0f,0,1);
    if(!musicFadeTicks&&!musicFadeIn){Music_ClearMusicStack();destroyEntitySlot(SLOT_MUSIC);originalStopChannel(0);musicPlayingKind=0;setMusic(1);RSDK.SetChannelAttributes(0,0,0,1);musicFadeIn=1;musicFadeTicks=12;}
}
static void selectTrack(int index){
    index=CLAMP(index,0,TRACK_COUNT-1);if(index==selectedTrack&&musicPlayingKind==1&&RSDK.ChannelActive(0))return;
    int fade=musicEnabled&&!bossMusicTrack&&!bossMusicSilence&&musicPlayingKind==1&&RSDK.ChannelActive(0);
    stageResumePos=0;if(!bossMusicTrack&&!bossMusicSilence)musicPlayingKind=0;selectedTrack=CLAMP(index,0,TRACK_COUNT-1);stageResumeTrack=selectedTrack;musicRotationDeadline=0;musicRotationIndex=TRACK_COUNT;
    if(!testMode){char value[16];snprintf(value,sizeof(value),"%d",selectedTrack);WritePrivateProfileStringA("Desktop","MusicTrack",value,settingsFile);}
    if(fade){musicFadeIn=0;musicFadeTicks=12;}else if(musicEnabled)setMusic(1);
    char message[128];snprintf(message,sizeof(message),"MUSIC selected=%d file=%s loop=%u",selectedTrack,tracks[selectedTrack].file,tracks[selectedTrack].loop);
    if(trace){fprintf(trace,"%s\n",message);fflush(trace);}
}
static void setMusicRotation(int mode,int minutes){
    musicRotationMode=CLAMP(mode,0,2);musicRotationMinutes=minutes==10?10:5;musicRotationDeadline=0;musicRotationIndex=TRACK_COUNT;
    if(!testMode){char value[16];snprintf(value,sizeof(value),"%d",musicRotationMode);WritePrivateProfileStringA("Desktop","MusicRotation",value,settingsFile);snprintf(value,sizeof(value),"%d",musicRotationMinutes);WritePrivateProfileStringA("Desktop","MusicRotationMinutes",value,settingsFile);}
}
static int nextRotationTrack(void){
    if(musicRotationMode==1)return (selectedTrack+1)%TRACK_COUNT;
    if(musicRotationIndex>=TRACK_COUNT){for(int n=0;n<TRACK_COUNT;n++)musicRotationBag[n]=n;for(int n=TRACK_COUNT-1;n>0;n--){int other=RSDK.Rand(0,n+1),swap=musicRotationBag[n];musicRotationBag[n]=musicRotationBag[other];musicRotationBag[other]=swap;}musicRotationIndex=0;}
    if(musicRotationBag[musicRotationIndex]==selectedTrack&&musicRotationIndex+1<TRACK_COUNT){int swap=musicRotationBag[musicRotationIndex];musicRotationBag[musicRotationIndex]=musicRotationBag[musicRotationIndex+1];musicRotationBag[musicRotationIndex+1]=swap;}
    return musicRotationBag[musicRotationIndex++];
}
static void rotateMusic(void){if(backgroundMusicMatching())return;
    if(bossMusicTrack)return;
    if(!musicEnabled||!musicRotationMode){musicRotationDeadline=0;return;}
    ULONGLONG now=GetTickCount64();if(!musicRotationDeadline)musicRotationDeadline=now+(ULONGLONG)musicRotationMinutes*60000;
    if(now<musicRotationDeadline||(superMusicEnabled&&superMusicActive))return;
    int next=nextRotationTrack(),bagIndex=musicRotationIndex;selectTrack(next);musicRotationIndex=bagIndex;musicRotationDeadline=now+(ULONGLONG)musicRotationMinutes*60000;
    char line[140];snprintf(line,sizeof(line),"MUSIC ROTATION mode=%d minutes=%d selected=%d delayMs=%llu",musicRotationMode,musicRotationMinutes,selectedTrack,(unsigned long long)(musicRotationDeadline-now));logLine(line);
}
static int testNoBossDamage;
static int testFrame, testStage, testCharge,testUp,testLeft,testGlide;
static RECT testSurface;
static int testSurfaceEnabled,testRealWindows,testTaskbar;
static int fixed(int x) { return (int)((double)x * 65536.0); }
static int wx(int x) { return (int)((double)(x-originX)*worldW/physicalW); }
static int wy(int y) { return (int)((double)(y-originY)*worldH/physicalH); }
#include "DesktopDisplay.inc"
static int autoHudMode;
#include "DesktopHUDPlacement.inc"
static EntityPlayer *player(void) { return RSDK_GET_ENTITY(SLOT_PLAYER1, Player); }
static EntityPlayer *grabbedPlayer(void){return RSDK_GET_ENTITY(dragPlayerSlot,Player);}
int Desktop_ItemHeld(void*entity){return ready && dragItemSlot>=0 && entity==RSDK_GET_ENTITY_GEN(dragItemSlot) && ((Entity*)entity)->classID==dragItemClass;}
static int bossMoveHeld(Entity*,int,int);static void bossMiddleDelete(Entity*);static int moveHandItem(Entity*,int,int);static void handDragOffset(Entity*,int,int);
static int additionalBossEntity(Entity*);
static int bossPlayerPickable(Entity*);static int bossDeleteAt(int,int);
static int builderWaterOwns(Entity*);
static int draggableItem(Entity*e){
    if(spzChildItem(e))return 0;
    if(builderWaterOwns(e))return 0;
    if(Player&&e&&e->classID==Player->classID)return 0;
    if(!e || !e->visible)return 0;
    if(DNARiser&&e->classID==DNARiser->classID&&((EntityDNARiser*)e)->parent)return 0;
    // Kabasira draws visible segments with their own alpha; its base alpha is zero.
    if(Woodrow&&e->classID==Woodrow->classID&&(((EntityWoodrow*)e)->state==Woodrow_State_DesktopFade||((EntityWoodrow*)e)->state==Woodrow_State_DesktopBombFade))return 0;
    if(e->inkEffect==INK_ALPHA&&e->alpha<=0&&!(Kabasira&&e->classID==Kabasira->classID&&((EntityKabasira*)e)->state!=Kabasira_State_LaunchedAttack))return 0;
    if(ChemicalPool&&e->classID==ChemicalPool->classID&&desktopChemicalOwned((EntityChemicalPool*)e))return 1;
    if(additionalBossEntity(e))return 1;
    if((SilverSonic&&e->classID==SilverSonic->classID)||(MSBomb&&e->classID==MSBomb->classID)||(DDWrecker&&e->classID==DDWrecker->classID)||(MetalSonic&&e->classID==MetalSonic->classID)||(MSHologram&&e->classID==MSHologram->classID)||(HeavyShinobi&&e->classID==HeavyShinobi->classID)||(MSOrb&&e->classID==MSOrb->classID))return 1;
    if((Bridge&&e->classID==Bridge->classID)||(Decoration&&e->classID==Decoration->classID))return 1;
    for(int i=0;i<DebugMode->itemCount;i++)if(e->classID==DebugMode->classIDs[i])return 1;
    return 0;
}
static int itemDeletePickable(Entity*e){return draggableItem(e)||bossPlayerPickable(e)||(hostileCPU&&Player&&e->classID==Player->classID&&Desktop_IsOpponent((EntityPlayer*)e));}
static void recordItemBounds(Entity*e,int l,int t,int r,int b){
    if(!itemDeletePickable(e)){e=spzPickAnchor(e);if(!e)return;}
    int slot=RSDK.GetEntitySlot(e);if(slot<0 || slot>=ENTITY_COUNT || (slot<RESERVE_ENTITY_COUNT&&!bossPlayerPickable(e)&&!(Player&&e->classID==Player->classID&&Desktop_IsOpponent((EntityPlayer*)e))))return;
    RECT*bounds=&itemBounds[slot];
    if(!itemDrawOrder[slot])*bounds=(RECT){l,t,r,b};
    else{bounds->left=MIN(bounds->left,l);bounds->top=MIN(bounds->top,t);bounds->right=MAX(bounds->right,r);bounds->bottom=MAX(bounds->bottom,b);}
    itemDrawOrder[slot]=++pickSerial;
    l=MAX(0,l);t=MAX(0,t);r=MIN(worldW,r);b=MIN(worldH,b);if(l<r&&t<b&&itemPickCount<ENTITY_COUNT*8){memset(&itemPickRects[itemPickCount],0,sizeof(itemPickRects[0]));itemPickRects[itemPickCount].rect=(RECT){l,t,r,b};itemPickRects[itemPickCount].slot=slot;itemPickRects[itemPickCount++].classID=e->classID;}
}
static void recordItemSprite(Entity*e,const SpriteFrame*f,int x,int y,int before){
 if(itemPickCount!=before+1)return;ItemPickRegion*p=&itemPickRects[before];p->frame=*f;p->hasFrame=1;p->x=x;p->y=y;p->fx=e->drawFX;p->flip=(e->drawFX&FX_FLIP)?e->direction&((e->drawFX&FX_ROTATE)?FLIP_X:FLIP_XY):0;p->rotation=e->rotation;p->scaleX=e->scale.x;p->scaleY=e->scale.y;if((e->inkEffect==INK_ALPHA||e->inkEffect==INK_ADD||e->inkEffect==INK_SUB)&&e->alpha<=0)p->classID=0;
}
static int itemPickRegionHit(const ItemPickRegion*p,int x,int y){
 if(x<p->rect.left||x>=p->rect.right||y<p->rect.top||y>=p->rect.bottom)return 0;if(!p->hasFrame)return 1;const SpriteFrame*f=&p->frame;int sx,sy;
 if(!(p->fx&(FX_ROTATE|FX_SCALE))){int left=p->x+((p->flip&FLIP_X)?-f->pivotX-f->width:f->pivotX),top=p->y+((p->flip&FLIP_Y)?-f->pivotY-f->height:f->pivotY);sx=x-left;sy=y-top;if(p->flip&FLIP_X)sx=f->width-1-sx;if(p->flip&FLIP_Y)sy=f->height-1-sy;}
 else{double angle=(p->fx&FX_ROTATE)?(p->rotation&511)*6.283185307179586/512.0:0,cs=cos(angle),sn=sin(angle),dx=x+.5-p->x,dy=y+.5-p->y,scaleX=(p->fx&FX_SCALE)?p->scaleX/512.0:1,scaleY=(p->fx&FX_SCALE)?p->scaleY/512.0:1;if(!scaleX||!scaleY)return 0;double px=(dx*cs+dy*sn)/scaleX,py=(-dx*sn+dy*cs)/scaleY;if(p->flip&FLIP_X)px=-px;if(p->flip&FLIP_Y)py=-py;sx=(int)floor(px-f->pivotX);sy=(int)floor(py-f->pivotY);}
 if(sx<0||sy<0||sx>=f->width||sy>=f->height)return 0;static int(*pixel)(const void*,int,int);static int bound;if(!bound){bound=1;pixel=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SpriteSourceOpaque");}return pixel?pixel(f,sx,sy):1;
}
static int itemAtPoint(int x,int y,int deleting){
 for(int n=itemPickCount-1;n>=0;n--){ItemPickRegion*p=&itemPickRects[n];Entity*e=RSDK_GET_ENTITY_GEN(p->slot);if(e->classID!=p->classID||!e->classID||!(deleting?itemDeletePickable(e):draggableItem(e))||cpzChemicalPointHidden(e,x,y))continue;if(itemPickRegionHit(p,x,y))return p->slot;}return -1;
}
static int grabItemAt(int x,int y){
    int best=itemAtPoint(x,y,0);
    if(best<0)return 0;
    Entity*e=RSDK_GET_ENTITY_GEN(best);dragItemSlot=best;dragItemClass=e->classID;
    itemDragDX=(e->position.x>>16)-x;itemDragDY=(e->position.y>>16)-y;handDragOffset(e,x,y);return 1;
}
static void translateItem(Entity*e,int dx,int dy){e->position.x+=dx;e->position.y+=dy;desktopLevelObjectTranslate(e,dx,dy);int nx=e->position.x,ny=e->position.y;
#define SHIFT(v) do{(v).x+=dx;(v).y+=dy;}while(0)
    if(e->classID==Platform->classID){EntityPlatform*p=(EntityPlatform*)e;SHIFT(p->centerPos);SHIFT(p->drawPos);}
    else if(e->classID==ItemBox->classID){EntityItemBox*b=(EntityItemBox*)e;SHIFT(b->contentsPos);}
    else if(e->classID==CheckerBall->classID){EntityCheckerBall*b=(EntityCheckerBall*)e;b->roundedPos=e->position;}
    else if(Bridge&&e->classID==Bridge->classID){EntityBridge*b=(EntityBridge*)e;b->startPos+=dx;b->endPos+=dx;}
    else if(SpeedBooster&&e->classID==SpeedBooster->classID){SHIFT(((EntitySpeedBooster*)e)->drawPos);}
    else if(HandLauncher&&e->classID==HandLauncher->classID){EntityHandLauncher*h=(EntityHandLauncher*)e;SHIFT(h->startPos);SHIFT(h->hiddenPos);SHIFT(h->playerPos);}
    else if(e->classID==Ring->classID){EntityRing*r=(EntityRing*)e;if(r->drawPos.x)SHIFT(r->drawPos);}
    else if(e->classID==StarPost->classID){SHIFT(((EntityStarPost*)e)->ballPos);}
#define ANCHOR(name) else if(name && e->classID==name->classID){SHIFT(((Entity##name*)e)->startPos);}
    ANCHOR(Motobug) ANCHOR(BuzzBomber) ANCHOR(Crabmeat) ANCHOR(Newtron) ANCHOR(Splats) ANCHOR(Chopper) ANCHOR(Rhinobot)
    ANCHOR(Grabber) ANCHOR(Spiny) ANCHOR(Canista) ANCHOR(MicDrop) ANCHOR(Blaster) ANCHOR(Technosqueek)
    ANCHOR(Dango) ANCHOR(Kabasira) ANCHOR(Vultron) ANCHOR(Octus) ANCHOR(MatryoshkaBom) ANCHOR(FlasherMKII)
#undef ANCHOR
    else if(Batbrain && e->classID==Batbrain->classID){EntityBatbrain*b=(EntityBatbrain*)e;SHIFT(b->startPos);b->targetY+=dy;}
    else if(Woodrow && e->classID==Woodrow->classID){EntityWoodrow*w=(EntityWoodrow*)e;SHIFT(w->startPos);w->distUp+=dy;w->distDown+=dy;}
    else if(Caterkiller && e->classID==Caterkiller->classID){EntityCaterkiller*c=(EntityCaterkiller*)e;SHIFT(c->startPos);for(int n=0;n<CATERKILLER_BODY_COUNT;n++){SHIFT(c->bodyPosition[n]);}}
    else if(Fireworm && e->classID==Fireworm->classID){EntityFireworm*f=(EntityFireworm*)e;SHIFT(f->startPos);for(int n=0;n<FIREWORM_SEGMENT_COUNT;n++){SHIFT(f->bodyPositions[n]);}}
    else if(CircleBumper && e->classID==CircleBumper->classID){SHIFT(((EntityCircleBumper*)e)->drawPos);}
    else if(e->classID==SpecialRing->classID){EntitySpecialRing*r=(EntitySpecialRing*)e;
        RSDK.MatrixScaleXYZ(&r->matTransform,r->scale.x,r->scale.x,r->scale.x);
        RSDK.MatrixTranslateXYZ(&r->matTransform,nx,ny,0,false);
        RSDK.MatrixRotateXYZ(&r->matWorld,0,r->angleY,r->angleZ);RSDK.MatrixMultiply(&r->matWorld,&r->matWorld,&r->matTransform);}
#undef SHIFT
}
static int springboardFloorY(int,int),springboardBaseOffset(void);
static int cpzChemicalDragY(EntityChemicalBall*,int);
static void moveHeldItem(int x,int y){if(dragItemSlot<0)return;Entity*e=RSDK_GET_ENTITY_GEN(dragItemSlot);if(!Desktop_ItemHeld(e)){dragItemSlot=-1;return;}if(bossMoveHeld(e,x,y))return;if(moveHandItem(e,x,y))return;int nx=fixed(CLAMP(x+itemDragDX,0,worldW-1)),ny=fixed(CLAMP(y+itemDragDY,0,worldH-1));if(Springboard&&e->classID==Springboard->classID)ny=fixed(MAX(0,springboardFloorY(nx>>16,y+itemDragDY)));if(ZipLine&&e->classID==ZipLine->classID){nx=fixed(x+itemDragDX);ny=fixed(y+itemDragDY);}if(spzPathCountFor(e)){nx=fixed(x+itemDragDX);ny=fixed(y+itemDragDY);}if(ChemicalBall&&e->classID==ChemicalBall->classID)ny=fixed(cpzChemicalDragY((EntityChemicalBall*)e,y+itemDragDY));translateItem(e,nx-e->position.x,ny-e->position.y);if(ItemBox&&e->classID==ItemBox->classID){EntityItemBox*b=(EntityItemBox*)e;b->parent=NULL;b->onGround=false;b->velocity.x=b->velocity.y=0;}if(CheckerBall&&e->classID==CheckerBall->classID){EntityCheckerBall*b=(EntityCheckerBall*)e;b->onGround=false;b->groundVel=0;b->velocity.x=b->velocity.y=0;}}
static void logLine(const char*);
static RSDKControllerState buddyInput;
typedef struct{WORD buttons;BYTE leftTrigger,rightTrigger;SHORT lx,ly,rx,ry;}DesktopGamepad;typedef struct{DWORD packet;DesktopGamepad pad;}DesktopPadState;
static int controllerRealInputTest;static DesktopGamepad testMultiPads[4];static uint8 testMultiConnected[4];
static DesktopGamepad controllerPads[64];static uint8 controllerConnected[64],controllerEdges[64];
static void routeOpponentPads(void);
#include "DesktopControlBindings.inc"
#include "DesktopControlProfiles.inc"
static void fillControllerInputProfile(RSDKControllerState*c,DesktopGamepad*pad,int*oldJump,int profile){memset(c,0,sizeof(*c));if(menuOpen||controlCapture)return;profile=CLAMP(profile,0,4);if(padReleaseGuard[profile]){if(bindingPadMask(pad))return;InterlockedExchange(&padReleaseGuard[profile],0);}c->keyLeft.down=bindingPadDown(profile,BIND_LEFT,pad)||pad->lx<-8000;c->keyRight.down=bindingPadDown(profile,BIND_RIGHT,pad)||pad->lx>8000;c->keyUp.down=bindingPadDown(profile,BIND_UP,pad)||pad->ly>8000;c->keyDown.down=bindingPadDown(profile,BIND_DOWN,pad)||pad->ly<-8000;int jump=bindingPadDown(profile,BIND_JUMP,pad),transform=bindingPadDown(profile,BIND_SUPER,pad);c->keyC.down=jump;c->keyC.press=jump&&!(*oldJump&1);c->keyY.down=transform;c->keyY.press=transform&&!(*oldJump&2);*oldJump=jump|(transform<<1);}
static void fillControllerInput(RSDKControllerState*c,DesktopGamepad*pad,int*oldJump){fillControllerInputProfile(c,pad,oldJump,0);}
static DWORD (WINAPI*desktopGetPad)(DWORD,DesktopPadState*);
typedef struct{HANDLE device;DesktopGamepad pad;int isSwitch,setupStarted,metadata,isXinput,identified,sonyReport;unsigned vendor,product;ULONGLONG reportAt;}DesktopRawPad;
static DesktopRawPad rawPads[8];
// DS4 native USB and extended Bluetooth reports share the same gamepad payload.
static int dualshockReport(DesktopGamepad*p,const BYTE*d,UINT size){UINT base=size&&d[0]==0x01?1:size&&d[0]>=0x11&&d[0]<=0x19?3:0;if(!base||size<base+9)return 0;memset(p,0,sizeof(*p));p->lx=(SHORT)((int)d[base]*257-32768);p->ly=(SHORT)(32767-(int)d[base+1]*257);p->rx=(SHORT)((int)d[base+2]*257-32768);p->ry=(SHORT)(32767-(int)d[base+3]*257);BYTE face=d[base+4],extra=d[base+5];int hat=face&15;if(hat<8){if(hat==7||hat<=1)p->buttons|=1;if(hat>=1&&hat<=3)p->buttons|=8;if(hat>=3&&hat<=5)p->buttons|=2;if(hat>=5&&hat<=7)p->buttons|=4;}if(face&0x20)p->buttons|=0x1000;if(face&0x40)p->buttons|=0x2000;if(face&0x10)p->buttons|=0x4000;if(face&0x80)p->buttons|=0x8000;if(extra&0x20)p->buttons|=0x10;if(extra&0x10)p->buttons|=0x20;if(extra&1)p->buttons|=0x100;if(extra&2)p->buttons|=0x200;if(extra&0x40)p->buttons|=0x40;if(extra&0x80)p->buttons|=0x80;p->leftTrigger=d[base+7];p->rightTrigger=d[base+8];return 1;}
// Sony basic controls only: no sensor, touchpad, audio or haptics setup.
// DualSense simple Bluetooth uses the DS4-compatible basic packet. Extended
// USB/Bluetooth put triggers before the sequence counter and button bytes.
static int dualsenseReport(DesktopGamepad*p,const BYTE*d,UINT size){
 if(!size)return 0;if(d[0]==1&&(size==10||size==78))return dualshockReport(p,d,size);UINT base=d[0]==1&&size>=64?1:d[0]==0x31&&size>=78?2:0;if(!base||size<base+10)return 0;BYTE basic[10]={1};memcpy(basic+1,d+base,4);basic[5]=d[base+7];basic[6]=d[base+8];basic[8]=d[base+4];basic[9]=d[base+5];return dualshockReport(p,basic,sizeof(basic));
}
static int switchReport(DesktopGamepad*p,const BYTE*d,UINT size){
 if(size<13||(d[0]!=0x30&&d[0]!=0x21))return 0;memset(p,0,sizeof(*p));
 if(d[4]&2)p->buttons|=0x10;if(d[4]&1)p->buttons|=0x20;if(d[3]&4)p->buttons|=0x1000;if(d[3]&8)p->buttons|=0x2000;if(d[3]&1)p->buttons|=0x4000;if(d[3]&2)p->buttons|=0x8000;if(d[5]&0x40)p->buttons|=0x100;if(d[3]&0x40)p->buttons|=0x200;if(d[4]&8)p->buttons|=0x40;if(d[4]&4)p->buttons|=0x80;p->leftTrigger=(d[5]&0x80)?255:0;p->rightTrigger=(d[3]&0x80)?255:0;
 if(d[5]&1)p->buttons|=2;if(d[5]&2)p->buttons|=1;if(d[5]&4)p->buttons|=8;if(d[5]&8)p->buttons|=4;
 int lx=d[6]|((d[7]&15)<<8),ly=(d[7]>>4)|(d[8]<<4);p->lx=CLAMP((lx-2048)*20,-32767,32767);p->ly=CLAMP((ly-2048)*20,-32767,32767);return 1;
}
typedef struct{WCHAR path[1024];}SwitchSetup;
static int switchWrite(HANDLE h,BYTE*data,DWORD size){OVERLAPPED ov={0};ov.hEvent=CreateEvent(NULL,TRUE,FALSE,NULL);DWORD sent=0;BOOL ok=WriteFile(h,data,size,&sent,&ov);if(!ok&&GetLastError()==ERROR_IO_PENDING){if(WaitForSingleObject(ov.hEvent,250)==WAIT_OBJECT_0)ok=GetOverlappedResult(h,&ov,&sent,FALSE);else{CancelIoEx(h,&ov);GetOverlappedResult(h,&ov,&sent,TRUE);}}CloseHandle(ov.hEvent);return ok&&sent==size;}
static int switchAck(HANDLE h,BYTE command){BYTE reply[64];OVERLAPPED ov={0};ov.hEvent=CreateEvent(NULL,TRUE,FALSE,NULL);DWORD read=0;BOOL ok=ReadFile(h,reply,sizeof(reply),&read,&ov);if(!ok&&GetLastError()==ERROR_IO_PENDING){if(WaitForSingleObject(ov.hEvent,250)==WAIT_OBJECT_0)ok=GetOverlappedResult(h,&ov,&read,FALSE);else{CancelIoEx(h,&ov);GetOverlappedResult(h,&ov,&read,TRUE);}}CloseHandle(ov.hEvent);return ok&&read>=2&&reply[0]==0x81&&reply[1]==command;}
static void controllerHealth(const char*message);
static DWORD WINAPI setupSwitch(LPVOID argument){SwitchSetup*setup=argument;HANDLE h=CreateFileW(setup->path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,NULL);free(setup);if(h==INVALID_HANDLE_VALUE)return 0;BYTE packet[64]={0x80,2};int usb=0;if(switchWrite(h,packet,64))for(int attempt=0;attempt<3&&!usb;attempt++)usb=switchAck(h,2);if(usb){BYTE commands[]={3,2,4};for(int n=0;n<3;n++){memset(packet,0,64);packet[0]=0x80;packet[1]=commands[n];switchWrite(h,packet,64);if(commands[n]!=4)switchAck(h,commands[n]);}}
 // Request button/stick reports with neutral rumble; no motion sensors are enabled.
 memset(packet,0,64);packet[0]=1;packet[3]=packet[7]=1;packet[4]=packet[5]=packet[8]=packet[9]=0x40;packet[10]=3;packet[11]=0x30;switchWrite(h,packet,usb?64:49);CloseHandle(h);return 0;
}
static void discoverSwitchPads(void){static ULONGLONG nextScan;if((testMode&&!getenv("DESKTOP_MANIA_REAL_INPUT_TEST"))||GetTickCount64()<nextScan)return;nextScan=GetTickCount64()+3000;UINT count=0;GetRawInputDeviceList(NULL,&count,sizeof(RAWINPUTDEVICELIST));if(!count)return;RAWINPUTDEVICELIST*devices=calloc(count,sizeof(*devices));if(!devices)return;if(GetRawInputDeviceList(devices,&count,sizeof(*devices))!=(UINT)-1)for(UINT n=0;n<count;n++){if(devices[n].dwType!=RIM_TYPEHID)continue;RID_DEVICE_INFO info={0};info.cbSize=sizeof(info);UINT bytes=sizeof(info);if(GetRawInputDeviceInfoA(devices[n].hDevice,RIDI_DEVICEINFO,&info,&bytes)==(UINT)-1||info.hid.dwVendorId!=0x057E||info.hid.dwProductId!=0x2009)continue;int index=-1;for(int j=0;j<8;j++)if(rawPads[j].device==devices[n].hDevice){index=j;break;}if(index<0)for(int j=0;j<8;j++)if(!rawPads[j].device){index=j;rawPads[j].device=devices[n].hDevice;break;}if(index<0||rawPads[index].setupStarted)continue;rawPads[index].isSwitch=1;SwitchSetup*setup=calloc(1,sizeof(*setup));UINT chars=1024;if(!setup)continue;if(GetRawInputDeviceInfoW(devices[n].hDevice,RIDI_DEVICENAME,setup->path,&chars)==(UINT)-1){free(setup);continue;}HANDLE thread=CreateThread(NULL,0,setupSwitch,setup,0,NULL);if(thread){rawPads[index].setupStarted=1;CloseHandle(thread);controllerHealth("Switch Pro initialization started");}else free(setup);}free(devices);}
static void rawBuddyInput(HRAWINPUT handle){
 UINT bytes=0;if(GetRawInputData(handle,RID_INPUT,NULL,&bytes,sizeof(RAWINPUTHEADER))!=(UINT)0||bytes<sizeof(RAWINPUTHEADER)||bytes>65536)return;
 RAWINPUT*raw=malloc(bytes);if(!raw)return;if(GetRawInputData(handle,RID_INPUT,raw,&bytes,sizeof(RAWINPUTHEADER))==(UINT)-1||raw->header.dwType!=RIM_TYPEHID||bytes<offsetof(RAWINPUT,data.hid.bRawData)||!raw->data.hid.dwSizeHid||raw->data.hid.dwCount>(bytes-(UINT)offsetof(RAWINPUT,data.hid.bRawData))/raw->data.hid.dwSizeHid){free(raw);return;}
 int fast=-1;for(int n=0;n<8;n++)if(rawPads[n].device==raw->header.hDevice){fast=n;break;}if(fast<0)for(int n=0;n<8;n++)if(!rawPads[n].device){fast=n;rawPads[n].device=raw->header.hDevice;controllerHealth("HID connected");break;}
 if(fast>=0){DesktopRawPad*p=&rawPads[fast];if(!p->identified){RID_DEVICE_INFO info={0};info.cbSize=sizeof(info);UINT bytes=sizeof(info);if(GetRawInputDeviceInfoA(p->device,RIDI_DEVICEINFO,&info,&bytes)!=(UINT)-1){p->vendor=info.hid.dwVendorId;p->product=info.hid.dwProductId;p->identified=1;}}int sense=p->product==0x0CE6||p->product==0x0DF2;if(p->vendor==0x054C&&(sense||p->product==0x05C4||p->product==0x09CC||p->product==0x0BA0||p->product==0x05C5)){for(UINT n=0;n<raw->data.hid.dwCount;n++){BYTE*d=raw->data.hid.bRawData+n*raw->data.hid.dwSizeHid;if(sense?dualsenseReport(&p->pad,d,raw->data.hid.dwSizeHid):dualshockReport(&p->pad,d,raw->data.hid.dwSizeHid)){p->metadata=1;p->reportAt=GetTickCount64();if(p->sonyReport!=d[0]){p->sonyReport=d[0];controllerHealth(sense?(d[0]==0x31?"DualSense Bluetooth report decoded":raw->data.hid.dwSizeHid==64?"DualSense USB report decoded":"DualSense simple Bluetooth report decoded"):(d[0]>=0x11?"DualShock4 Bluetooth report decoded":"DualShock4 USB/simple Bluetooth report decoded"));}}}free(raw);return;}}
 UINT prepBytes=0;GetRawInputDeviceInfoA(raw->header.hDevice,RIDI_PREPARSEDDATA,NULL,&prepBytes);if(!prepBytes||prepBytes>65536){free(raw);return;}PHIDP_PREPARSED_DATA prep=malloc(prepBytes);if(!prep||GetRawInputDeviceInfoA(raw->header.hDevice,RIDI_PREPARSEDDATA,prep,&prepBytes)==(UINT)-1){free(prep);free(raw);return;}
 HIDP_CAPS caps;if(HidP_GetCaps(prep,&caps)!=HIDP_STATUS_SUCCESS||caps.UsagePage!=1||(caps.Usage!=4&&caps.Usage!=5&&caps.Usage!=8)){free(prep);free(raw);return;}
 int index=-1;for(int n=0;n<8;n++)if(rawPads[n].device==raw->header.hDevice){index=n;break;}if(index<0)for(int n=0;n<8;n++)if(!rawPads[n].device){index=n;rawPads[n].device=raw->header.hDevice;controllerHealth("HID connected");break;}
 if(index>=0){if(!rawPads[index].metadata){RID_DEVICE_INFO deviceInfo={0};deviceInfo.cbSize=sizeof(deviceInfo);UINT infoBytes=sizeof(deviceInfo);GetRawInputDeviceInfoA(raw->header.hDevice,RIDI_DEVICEINFO,&deviceInfo,&infoBytes);rawPads[index].vendor=deviceInfo.hid.dwVendorId;rawPads[index].product=deviceInfo.hid.dwProductId;rawPads[index].isSwitch=deviceInfo.hid.dwVendorId==0x057E&&deviceInfo.hid.dwProductId==0x2009;char path[1024]={0};UINT pathSize=sizeof(path);if(GetRawInputDeviceInfoA(raw->header.hDevice,RIDI_DEVICENAME,path,&pathSize)!=(UINT)-1)rawPads[index].isXinput=strstr(path,"IG_")||strstr(path,"ig_");rawPads[index].metadata=1;}rawPads[index].reportAt=GetTickCount64();USHORT nb=caps.NumberInputButtonCaps,nv=caps.NumberInputValueCaps;if(nb>256||nv>256){free(prep);free(raw);return;}PHIDP_BUTTON_CAPS buttons=calloc(nb,sizeof(HIDP_BUTTON_CAPS));PHIDP_VALUE_CAPS values=calloc(nv,sizeof(HIDP_VALUE_CAPS));if((nb&&!buttons)||(nv&&!values)){free(buttons);free(values);free(prep);free(raw);return;}if(HidP_GetButtonCaps(HidP_Input,buttons,&nb,prep)!=HIDP_STATUS_SUCCESS)nb=0;if(HidP_GetValueCaps(HidP_Input,values,&nv,prep)!=HIDP_STATUS_SUCCESS)nv=0;
  for(DWORD report=0;report<raw->data.hid.dwCount;report++){char*data=(char*)raw->data.hid.bRawData+report*raw->data.hid.dwSizeHid;ULONG size=raw->data.hid.dwSizeHid;DesktopGamepad*pad=&rawPads[index].pad;if(rawPads[index].isSwitch&&switchReport(pad,(BYTE*)data,size))continue;
   for(int n=0;n<nb;n++){HIDP_BUTTON_CAPS*c=&buttons[n];if(c->UsagePage!=9||(c->ReportID&&c->ReportID!=(BYTE)data[0]))continue;USAGE usages[128];ULONG count=128;if(HidP_GetUsages(HidP_Input,9,c->LinkCollection,usages,&count,prep,data,size)==HIDP_STATUS_SUCCESS){pad->buttons&=15;for(ULONG j=0;j<MIN(count,128);j++)if(usages[j]>=1&&usages[j]<=4)pad->buttons|=(WORD)(0x1000<<(usages[j]-1));else if(usages[j]<=16){pad->buttons|=0x100;if(usages[j]==9||usages[j]==10)pad->buttons|=0x10;}}}
   for(int n=0;n<nv;n++){HIDP_VALUE_CAPS*c=&values[n];if(c->UsagePage!=1||(c->ReportID&&c->ReportID!=(BYTE)data[0]))continue;int first=c->IsRange?c->Range.UsageMin:c->NotRange.Usage,last=c->IsRange?c->Range.UsageMax:first;const int axes[]={0x30,0x31,0x39};for(int axis=0;axis<3;axis++){int u=axes[axis];if(u<first||u>last)continue;ULONG value=0;if(HidP_GetUsageValue(HidP_Input,1,c->LinkCollection,u,&value,prep,data,size)!=HIDP_STATUS_SUCCESS)continue;LONG signedValue=(LONG)value;if(c->LogicalMin<0&&c->BitSize>0&&c->BitSize<32&&(value&(1UL<<(c->BitSize-1))))signedValue=(LONG)(value|(~0UL<<c->BitSize));if(u==0x30||u==0x31){long long span=(long long)c->LogicalMax-c->LogicalMin;int scaled=span?(((long long)signedValue-c->LogicalMin)*65534/span)-32767:0;scaled=CLAMP(scaled,-32767,32767);if(u==0x30)pad->lx=scaled;else pad->ly=-scaled;}else if(u==0x39){int hat=signedValue-c->LogicalMin;pad->buttons&=~15;if(hat>=0&&hat<8){if(hat==7||hat<=1)pad->buttons|=1;if(hat>=1&&hat<=3)pad->buttons|=8;if(hat>=3&&hat<=5)pad->buttons|=2;if(hat>=5&&hat<=7)pad->buttons|=4;}}}}
  }free(buttons);free(values);
 }free(prep);free(raw);
}
static int padActivity(DesktopGamepad*p){return p->buttons||abs(p->lx)>8000||abs(p->ly)>8000||p->leftTrigger>30||p->rightTrigger>30;}

#include "DesktopControllerIdentity.inc"
#include "DesktopControllers.inc"
#include "DesktopControlDialog.inc"
static void pollBuddyController(void){
 static uint8 armed[64];static unsigned buttonsBefore[64];
 memset(controllerConnected,0,sizeof(controllerConnected));memset(controllerEdges,0,sizeof(controllerEdges));
 if(!testMode||controllerRealInputTest||getenv("DESKTOP_MANIA_REAL_INPUT_TEST"))controllerSnapshot();
 if(testMode)for(int n=0;n<4;n++)if(testMultiConnected[n]){controllerConnected[n]=1;controllerPads[n]=testMultiPads[n];}
 if(testMode&&buddyTestFrames>0){buddyTestFrames--;controllerConnected[0]=1;controllerPads[0]=(DesktopGamepad){0};controllerPads[0].buttons=(buddyTestRight?8:4)|0x1000;armed[0]=1;}
 for(int n=0;n<64;n++){unsigned buttons=controllerConnected[n]?bindingPadMask(&controllerPads[n]):0;if(!(buttons&0x3fff0))armed[n]=1;controllerEdges[n]=armed[n]&&((buttons&~buttonsBefore[n])&0x3fff0);buttonsBefore[n]=buttons;if(!controllerConnected[n])armed[n]=0;}
 routeOpponentPads();
 if(buddyCharacter){EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);if(buddyManual)b->stateInput=Player_Input_P2_Player;else if(b->stateInput==Player_Input_P2_Player)b->stateInput=Player_Input_P2_AI;}
}
static uint64_t checkpointOrder[ENTITY_COUNT][DESKTOP_ACTOR_COUNT],checkpointSequence;
void Desktop_CheckpointCreated(EntityStarPost*post){int slot=RSDK.GetEntitySlot(post);if(slot>=0&&slot<ENTITY_COUNT)memset(checkpointOrder[slot],0,sizeof(checkpointOrder[slot]));}
void Desktop_CheckpointActivated(EntityStarPost*post,EntityPlayer*p){int slot=RSDK.GetEntitySlot(post),id=RSDK.GetEntitySlot(p);if(slot<0||slot>=ENTITY_COUNT||id<0||id>=DESKTOP_ACTOR_COUNT)return;checkpointOrder[slot][id]=++checkpointSequence;if(testMode)logLine("CHECKPOINT activated; per-character respawn saved");}
static void builderVisibleRespawn(EntityPlayer*p);
static int checkpointRespawn(EntityPlayer*p){
 int id=RSDK.GetEntitySlot(p),latest=-1;uint64_t order=0;if(id<0||id>=DESKTOP_ACTOR_COUNT)return 0;if(!StarPost){builderVisibleRespawn(p);return 0;}
 for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++)if(checkpointOrder[s][id]>order&&RSDK_GET_ENTITY_GEN(s)->classID==StarPost->classID){latest=s;order=checkpointOrder[s][id];}
 if(latest<0){builderVisibleRespawn(p);return 0;}EntityStarPost*post=RSDK_GET_ENTITY(latest,StarPost);Hitbox*box=Player_GetHitbox(p);
 p->position=(Vector2){post->position.x,post->position.y+fixed(20-(box?box->bottom:20))};p->direction=post->direction;p->velocity=(Vector2){0,0};p->groundVel=0;p->onGround=false;p->angle=p->rotation=p->collisionMode=0;p->state=Player_State_Air;p->nextAirState=p->nextGroundState=StateMachine_None;p->outerbox=p->innerbox=NULL;p->interaction=p->visible=true;p->tileCollisions=TILECOLLISION_DOWN;p->blinkTimer=120;
 if(id==0){standingWindow=NULL;supportY=-1;climbing=0;}builderVisibleRespawn(p);return 1;
}
static void resetBuddy(void){
    if(!buddyCharacter)return;
    EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player),*p=player();
    b->position.x=p->position.x-fixed(32);b->position.y=p->position.y;
    b->velocity.x=b->velocity.y=b->groundVel=0;b->onGround=false;
    b->state=Player_State_Air;b->stateInput=buddyManual?Player_Input_P2_Player:Player_Input_P2_AI;b->nextAirState=b->nextGroundState=StateMachine_None;
    b->interaction=b->visible=true;b->active=ACTIVE_NORMAL;b->deathType=0;b->tileCollisions=TILECOLLISION_DOWN;b->camera=NULL;
    b->isTransforming=false;b->superState=SUPERSTATE_NONE;b->superBlendState=b->superBlendAmount=0;b->blinkTimer=60;
    b->underwater=b->drownTimer=0;b->angle=b->rotation=b->collisionMode=0;b->jumpAbilityState=0;b->controlLock=0;b->outerbox=b->innerbox=NULL;b->direction=p->direction&FLIP_X;
    buddyDying=buddyAwayTicks=0;memset(&characterClimbs[1],0,sizeof(characterClimbs[1]));Player_UpdatePhysicsState(b);
    RSDK.SetSpriteAnimation(b->aniFrames,ANI_IDLE,&b->animator,true,0);
    builderVisibleRespawn(b);
}
static void setBuddy(int character){
    if(autoActive())autoSet(0);
    playerKeyboardJoinReady[0]=0;buddyManual=controllerManual=0;buddyDevice=-1;buddyJumpOld=0;
    EntityPlayer*p=player();buddyDying=buddyAwayTicks=0;coopDead[1]=coopDeathAge[1]=0;
    for(int slot=4;slot<=5;slot++){if(slot==5&&Desktop_IsOpponent(RSDK_GET_ENTITY(SLOT_PLAYER2,Player)))continue;Entity*e=RSDK_GET_ENTITY_GEN(slot);if(e->classID==Shield->classID)destroyEntity(e);}
    if(character&&Desktop_IsOpponent(RSDK_GET_ENTITY(SLOT_PLAYER2,Player)))removeOneOpponent(RSDK_GET_ENTITY(SLOT_PLAYER2,Player));
    if(!Desktop_IsOpponent(RSDK_GET_ENTITY(SLOT_PLAYER2,Player)))destroyEntitySlot(SLOT_PLAYER2);buddyCharacter=character;
    Player->playerCount=DESKTOP_ACTOR_COUNT;int second=character;if(!second&&Desktop_IsOpponent(RSDK_GET_ENTITY(SLOT_PLAYER2,Player)))second=RSDK_GET_ENTITY(SLOT_PLAYER2,Player)->characterID;globals->playerID=(globals->playerID&0xFFFF0000)|p->characterID|(second<<8);
    if(character){
        RSDK.ResetEntitySlot(SLOT_PLAYER2,Player->classID,NULL);
        EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);b->playerID=1;b->sidekick=true;
        Player_ChangeCharacter(b,character);resetBuddy();
        for(int i=0;i<16;i++)Player->leaderPositionBuffer[i]=p->position;
        Player->targetLeaderPosition=p->position;
    }
    Player_ApplyShield(p);
    if(!testMode){char value[16];snprintf(value,sizeof(value),"%d",character);WritePrivateProfileStringA("Desktop","Buddy",value,settingsFile);}
}
int Desktop_Enabled(void) { return !nativeBossMode(); }
static int bossArenaLocked(void);
int Desktop_WrapDistance(int distance){if(ready&&wrapScreen&&!bossArenaLocked()&&worldW>0){int span=fixed(worldW);while(distance>span/2)distance-=span;while(distance<-span/2)distance+=span;}return distance;}
static int pushWindowBy(HWND window,int delta){RECT outer;if(!GetWindowRect(window,&outer))return 0;return SetWindowPos(window,NULL,outer.left+delta,outer.top,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}
static void logLine(const char *text) { if (trace) { fprintf(trace,"%s\n",text); fflush(trace); } }
static int ballForm(EntityPlayer*p){return p->animator.animationID==ANI_JUMP||p->animator.animationID==ANI_SPINDASH||p->animator.animationID==ANI_DROPDASH||p->state==Player_State_Roll;}
typedef struct { HWND h; RECT r; int l,t,rgt,b,taskbar,oldL,oldT,oldR,oldB,motion;unsigned physics; } Surface;
static Surface surfaces[256];static int surfaceCount;
static int surfaceFaceSolid(const Surface*s,int face){return !(s->physics&(1u<<(17+face)));}
static int dummySurfaceMayPush(EntityPlayer*p,const Surface*s){int face=(p->position.x>>16)<(s->l+s->rgt)/2?2:3;int kind=s->physics&(1<<15)?(s->physics>>(3+3*face))&7:s->physics&7;return surfaceFaceSolid(s,face)&&!(s->physics&(1u<<16))&&kind!=1&&kind!=2;}
static struct{HWND window;int active,side;}windowRides[2];
static int bossAllowsAutoSuper(void);static int bossOpponentIgnores(Entity*);static void bossPlayerDied(void);static int bossOpponentLethal(EntityPlayer*);static int bossOpponentTick(EntityPlayer*);static void bossOpponentDefeated(void);
static int coopDeath(EntityPlayer*),coopPlayerBefore(EntityPlayer*);
static void beginDeath(void);
static void resetPlayer(void);
static int opponentFloorBlocked(int x,int floor);
#include "DesktopActors.inc"
#include "DesktopPlayerOneController.inc"
#include "DesktopControlSetupApply.inc"
#include "DesktopDeathPresentation.inc"
static int lifecycleExitOwnsPlayer(EntityPlayer*);
#include "DesktopOpponent.inc"

static void resetPlayer(void)
{
    if(autoActive()&&autoOwned(player())){autoSpawn(0);return;}
    rivalWaiting=rivalDeathAge=rivalRespawnRequested=0;
    EntityPlayer *p = player();
    if(superMusicActive || p->superState!=SUPERSTATE_NONE)restoreDesktopMusic();
    p->classID = Player->classID;
    DebugMode->debugActive = false;
    p->position.x = fixed(wx((mainMonitor.left+mainMonitor.right)/2));
    p->position.y = fixed(wy((mainMonitor.top+mainMonitor.bottom)/2));
    p->velocity.x = p->velocity.y = p->groundVel = 0;
    p->onGround = false; p->state = Player_State_Air;
    p->nextAirState = p->nextGroundState = StateMachine_None;
    p->stateInput = Player_Input_P1; p->camera = NULL;
    p->interaction = true; p->tileCollisions = TILECOLLISION_DOWN;
    p->deathType = PLAYER_DEATH_NONE; p->visible = true;
    p->active = ACTIVE_NORMAL; p->drawGroup = Zone->playerDrawGroup[0];
    p->angle = p->rotation = p->collisionMode = 0;
    p->timer = p->outtaHereTimer = p->controlLock = 0;
    p->superState=SUPERSTATE_NONE;Player_ChangeCharacter(p,p->characterID);Player_UpdatePhysicsState(p);
    const uint32*normalColors=Player->superPalette_Sonic;int colorIndex=PLAYER_PALETTE_INDEX_SONIC;
    switch(p->characterID){
        case ID_TAILS:normalColors=Player->superPalette_Tails;colorIndex=PLAYER_PALETTE_INDEX_TAILS;break;
        case ID_KNUCKLES:normalColors=Player->superPalette_Knux;colorIndex=PLAYER_PALETTE_INDEX_KNUX;break;
        case ID_MIGHTY:normalColors=Player->superPalette_Mighty;colorIndex=PLAYER_PALETTE_INDEX_MIGHTY;break;
        case ID_RAY:normalColors=Player->superPalette_Ray;colorIndex=PLAYER_PALETTE_INDEX_RAY;break;
    }
    for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++)RSDK.SetPaletteEntry(0,colorIndex+c,normalColors[c]);
    p->isTransforming=false;p->jumpAbilityState=0;
    respawnTimer=gameOver=0;
    if(p->lives<=0)p->lives=3;
    standingWindow = NULL;supportY=-1;climbing=0;
    RSDK.SetSpriteAnimation(p->aniFrames, ANI_IDLE, &p->animator, true, 0);
    resetBuddy();if(ready)builderVisibleRespawn(p);
}
static int rivalDeath(EntityPlayer*p){
 if(autoActive())return 0;if(rivalWaiting)return 1;if(!hostileCPU||p!=player()||coopDeathPaid)return 0;if(opponentDeathBehavior==0)return 0;if(opponentDeathBehavior==2){removeOpponent();logLine("RIVAL opponents removed on player death");return 0;}int living=0;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)living+=opponents[n].active&&!opponents[n].dying&&!opponents[n].waitingRespawn&&(!controlledOpponentCoop||!opponents[n].manual)&&!RSDK_GET_ENTITY(opponentSlots[n],Player)->deathType;if(!living)return 0;
 // Boss ownership is handled by co-op rules before this path is entered.
 if(!infiniteLives&&p->lives>0)p->lives--;deaths++;rivalWaiting=1;rivalDeathAge=rivalRespawnRequested=0;
 desktopDeathPresentation(p);dragging=climbing=0;releaseGameCapture();logLine("RIVAL player one down; waiting for last opponent");return 1;
}
static void rivalTick(void){
 if(!rivalWaiting)return;EntityPlayer*p=player();rivalDeathAge++;if(rivalDeathAge<90){desktopDeathMotion(p);}p->visible=rivalDeathAge<90&&p->position.y<fixed(worldH+64);
 int alive=0,winner=-1;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if(opponents[n].active&&!opponents[n].dying&&!opponents[n].waitingRespawn){EntityPlayer*b=RSDK_GET_ENTITY(opponentSlots[n],Player);if(b->classID==Player->classID&&!b->deathType){alive++;winner=n;}}
 if((alive>1&&!rivalRespawnRequested)||rivalDeathAge<60)return;
 EntityPlayer anchor=winner>=0?*RSDK_GET_ENTITY(opponentSlots[winner],Player):*p;if(winner<0){anchor.position=(Vector2){fixed(wx(mainMonitor.left+64)),fixed(worldH-20)};anchor.aniFrames=p->aniFrames;}
 if(alive==1&&winner>=0&&!opponents[winner].manual&&opponentDeathBehavior==1){removeOneOpponent(RSDK_GET_ENTITY(opponentSlots[winner],Player));logLine("RIVAL CPU winner removed before player return");}
 rivalWaiting=rivalRespawnRequested=0;rivalDeathAge=0;if(!infiniteLives&&p->lives==0){respawnTimer=1;p->visible=false;p->state=StateMachine_None;return;}coopRestore(p,&anchor);checkpointRespawn(p);p->rings=0;logLine("RIVAL player one returned after round or manual despawn");
}
static void beginDeath(void)
{
    EntityPlayer *p=player();
    if(respawnTimer || gameOver)return;
    if(!bossRetainedDeath&&coopDeath(p))return;
    if(!bossEncounterRunning()&&rivalDeath(p))return;
    if(!coopDeathPaid&&!infiniteLives && p->lives>0)p->lives--;
    bossPlayerDied();if(!coopDeathPaid)deaths++;coopDeathPaid=0;respawnTimer=60;dragging=climbing=0;releaseGameCapture();
    desktopDeathPresentation(p);if(p->animator.animationID==ANI_DROWN)respawnTimer=120;
    restoreDesktopMusic();
    destroyEntitySlot(Desktop_PlayerAuxSlot(player(),0));
    RSDK.SetEngineState(ENGINESTATE_REGULAR);
}
static void setInfinite(int enabled){infiniteLives=enabled;saveOption("InfiniteLives",enabled);if(enabled&&gameOver)resetPlayer();}
static void toggleDebug(void)
{
    EntityPlayer *p = player();
    if (p->classID == Player->classID) {
        if (!DebugMode->itemCount) return;
        p->classID = DebugMode->classID;
        p->velocity.x = p->velocity.y = p->groundVel = 0;
        p->drawGroup = Zone->playerDrawGroup[1];
        DebugMode->debugActive = true;
    } else {
        p->classID = Player->classID;
        p->state = Player_State_Air; p->onGround = false;
        p->velocity.x = p->velocity.y = p->groundVel = 0;
        p->nextAirState = p->nextGroundState = StateMachine_None;
        p->interaction = true; p->tileCollisions = TILECOLLISION_DOWN;
        p->drawGroup = Zone->playerDrawGroup[0];
        DebugMode->debugActive = false;
        RSDK.SetSpriteAnimation(p->aniFrames, ANI_AIR_WALK, &p->animator, true, 0);
    }
    standingWindow = NULL;
}

#include "DesktopEditor.inc"
#include "DesktopBackground.inc"
static int opponentFloorBlocked(int x,int floor){int height,angle;return editorFloor&&editorFloor(x,floor-36,floor+16,0,&height,&angle)&&height<floor;}
#include "DesktopLaunchers.inc"
#include "DesktopRandomSpawns.inc"
#include "DesktopBosses.inc"
#include "DesktopRespawn.inc"
#include "DesktopSpawnSafety.inc"
static const char *itemName(int i)
{
    uint16 id=DebugMode->classIDs[i];
    if(extraItemNames[i])return extraItemNames[i];
    if(Platform && id==Platform->classID)return DebugMode->draw[i]==platformLRPreview?"Platform - Left / right":DebugMode->draw[i]==platformUDPreview?"Platform - Up / down":"Platform - Static";
    if(SpecialRing && id==SpecialRing->classID)return "Big ring (+50 rings)";
#define NAME(n) if(n && id==n->classID) return #n
    NAME(Ring); NAME(ItemBox); NAME(Spring); NAME(Spikes); NAME(Motobug);
    NAME(BuzzBomber); NAME(Crabmeat); NAME(Chopper); NAME(Newtron);
    NAME(Platform); NAME(StarPost); NAME(PlaneSwitch); NAME(SpecialRing);
    NAME(Batbrain); NAME(Rhinobot); NAME(Caterkiller); NAME(BreakableWall);
    NAME(CollapsingPlatform); NAME(Bridge); NAME(SignPost); NAME(COverlay); NAME(CheckerBall); NAME(Splats);
#undef NAME
    const char*bossName=bossDebugLabel(id);return bossName?bossName:"Stage object";
}
#include "DesktopPlacement.inc"
static int springFacing(int type,int facing){return type>=2?(facing&FLIP_X):FLIP_NONE;}
static int spikeVariant(int variant,int facing){return variant>=2?(variant^(facing&FLIP_X)):variant;}
static void springPreview(void){RSDK_THIS(DebugMode);DebugMode->itemTypeCount=6;int saved=self->direction,type,flip;debugSpringOrientation(DebugMode->itemType,self->direction,&type,&flip);self->direction=flip;RSDK.SetSpriteAnimation(Spring->aniFrames,type,&DebugMode->animator,true,0);RSDK.DrawSprite(&DebugMode->animator,NULL,false);self->direction=saved;}
static void springSpawn(void){RSDK_THIS(DebugMode);int type,flip;debugSpringOrientation(DebugMode->itemType,self->direction,&type,&flip);CREATE_ENTITY(Spring,INT_TO_VOID(type|(flip<<8)),self->position.x,self->position.y);}
static void spikesPreview(void){RSDK_THIS(DebugMode);DebugMode->itemTypeCount=4;int saved=self->direction,type=debugSpikeOrientation(DebugMode->itemType,self->direction);self->direction=type<2?(type&1)*FLIP_Y:type&1;RSDK.SetSpriteAnimation(Spikes->aniFrames,type>>1,&DebugMode->animator,true,0);RSDK.DrawSprite(&DebugMode->animator,NULL,false);self->direction=saved;}
static void spikesSpawn(void){RSDK_THIS(DebugMode);CREATE_ENTITY(Spikes,INT_TO_VOID(debugSpikeOrientation(DebugMode->itemType,self->direction)),self->position.x,self->position.y);}
static void flasherPreview(void){RSDK_THIS(DebugMode);int saved=self->direction;self->direction=FLIP_NONE;FlasherMKII_DebugDraw();self->direction=saved;}
static void previewPlatform(int mode)
{
    DebugMode->itemTypeCount=platformStyleCount;
    PlatformStyle*style=&platformStyles[DebugMode->itemType%platformStyleCount];
    RSDK.SetSpriteAnimation(style->frames,0,&DebugMode->animator,true,style->frame);
    EntityDebugMode*p=(EntityDebugMode*)SceneInfo->entity;Vector2 pos=p->position;
    if(mode==1)pos.x-=fixed(8);else if(mode==2)pos.y+=fixed(8);
    RSDK.DrawSprite(&DebugMode->animator,&pos,false);
}
static void platformPreview(void){previewPlatform(0);}
static void platformLRPreview(void){previewPlatform(1);}
static void platformUDPreview(void){previewPlatform(2);}
static void spawnPlatform(int mode)
{
    EntityDebugMode*p=(EntityDebugMode*)SceneInfo->entity;
    PlatformStyle*style=&platformStyles[DebugMode->itemType%platformStyleCount];
    EntityPlatform*plat=CREATE_ENTITY(Platform,NULL,p->position.x,p->position.y);
    plat->collision=style->collision;plat->type=mode?PLATFORM_LINEAR:PLATFORM_FIXED;plat->frameID=style->frame;
    plat->amplitude.x=mode==1?fixed(64):0;
    plat->amplitude.y=mode==2?fixed(48):0;plat->speed=2;
    // Re-run native creation with the configured movement parameters.
    uint16 previous=Platform->aniFrames;Platform->aniFrames=style->frames;
    Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)plat;Platform_Create(NULL);SceneInfo->entity=saved;
    Platform->aniFrames=previous;
    plat->active=ACTIVE_NORMAL;
}
static void platformSpawn(void){spawnPlatform(0);}
static void platformLRSpawn(void){spawnPlatform(1);}
static void platformUDSpawn(void){spawnPlatform(2);}
static void loadPlatformStyles(void){
    const char*folders[]={"GHZ","CPZ","SPZ1","SPZ2","FBZ","PSZ1","PSZ2","SSZ1","SSZ2","HCZ","MSZ","OOZ","LRZ1","LRZ2","MMZ","TMZ1","AIZ"};
    const char*zones[]={"Green Hill","Chemical Plant","Studiopolis Act 1","Studiopolis Act 2","Flying Battery","Press Garden Act 1","Press Garden Act 2","Stardust Speedway Act 1","Stardust Speedway Act 2","Hydrocity","Mirage Saloon","Oil Ocean","Lava Reef Act 1","Lava Reef Act 2","Metallic Madness","Titanic Monarch","Angel Island"};
    for(int z=0;z<17;z++){
        int authored[512]={0};int(*styles)(const char*,int*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_PlatformStyles");int known=styles?styles(folders[z],authored,256):0;
        char path[80];snprintf(path,sizeof(path),"%s/Platform.bin",folders[z]);uint16 frames=RSDK.LoadSpriteAnimation(path,SCOPE_STAGE);
        Animator anim={0};RSDK.SetSpriteAnimation(frames,0,&anim,true,0);
        for(int f=0;f<anim.frameCount && platformStyleCount<192;f++){
            anim.frameID=f;const SpriteFrame*frame=nativeSpriteFrame(&anim);
            if(!frame || frame->width<24 || frame->width>192 || frame->height<8 || frame->height>96||known&&!authored[f*2])continue;
            PlatformStyle*style=&platformStyles[platformStyleCount++];style->frames=frames;style->frame=f;style->collision=known?authored[f*2+1]:PLATFORM_C_PLATFORM;style->zone=zones[z];
            snprintf(style->label,sizeof(style->label),"%s - style %d",zones[z],f+1);
        }
    }
    if(!platformStyleCount){PlatformStyle*s=&platformStyles[platformStyleCount++];s->frames=Platform->aniFrames;s->frame=0;s->zone="Green Hill";strcpy(s->label,"Green Hill");}
}
static const char*wallBumperDirections[]={"Right / Up","Down / Right","Left / Up","Up / Right","Right / Down","Down / Left","Left / Down","Up / Left"};
static void wallBumperPreview(void){int v=DebugMode->itemType%8,type=v&1,flip=(v>>1)&1,reverse=v>>2;DebugMode->itemTypeCount=8;RSDK.SetSpriteAnimation(WallBumper->aniFrames,type,&DebugMode->animator,true,0);Entity*e=SceneInfo->entity;int direction=e->direction,fx=e->drawFX;e->drawFX=FX_FLIP;e->direction=type?(flip^reverse)*FLIP_Y:flip^reverse;RSDK.DrawSprite(&DebugMode->animator,NULL,false);e->direction=direction;e->drawFX=fx;}
static void wallBumperSpawn(void){EntityDebugMode*p=(EntityDebugMode*)SceneInfo->entity;int v=DebugMode->itemType%8;EntityWallBumper*b=CREATE_ENTITY(WallBumper,NULL,p->position.x,p->position.y);b->type=v&1;b->direction=(v>>1)&1;b->reverse=v>>2;b->size=2;Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)b;WallBumper_Create(NULL);SceneInfo->entity=save;}
static void launcherPreview(uint16 frames,int animation){int v=DebugMode->itemType%8;DebugMode->itemTypeCount=8;RSDK.SetSpriteAnimation(frames,animation,&DebugMode->animator,true,0);DebugMode->animator.rotationStyle=ROTSTYLE_FULL;Entity*e=SceneInfo->entity;int direction=e->direction,rotation=e->rotation,fx=e->drawFX;e->direction=launcherFlips[v];e->rotation=launcherTurns[v]*128;e->drawFX=FX_FLIP|FX_ROTATE;RSDK.DrawSprite(&DebugMode->animator,NULL,false);e->direction=direction;e->rotation=rotation;e->drawFX=fx;}
static void boosterPreview(void){launcherPreview(SpeedBooster->aniFrames,0);}
static void boosterSpawn(void){EntityDebugMode*p=(EntityDebugMode*)SceneInfo->entity;int v=DebugMode->itemType%8;EntitySpeedBooster*b=CREATE_ENTITY(SpeedBooster,NULL,p->position.x,p->position.y);b->direction=launcherFlips[v];b->rotation=launcherTurns[v]*128;b->drawFX=FX_FLIP|FX_ROTATE;b->speed=10;b->groundVel=fixed(10);b->active=ACTIVE_NORMAL;}
static void handPreview(void){launcherPreview(HandLauncher->aniFrames,1);}
static void handSpawn(void){EntityDebugMode*p=(EntityDebugMode*)SceneInfo->entity;int v=DebugMode->itemType%8,q=launcherTurns[v];Vector2 contact=snapHandGrip(p->position.x>>16,p->position.y>>16,q),offset=quarterVector((Vector2){0,fixed(24)},q);EntityHandLauncher*h=CREATE_ENTITY(HandLauncher,NULL,contact.x-offset.x,contact.y-offset.y);h->direction=launcherFlips[v];h->rotation=q*128;h->drawFX=FX_FLIP|FX_ROTATE;h->active=ACTIVE_NORMAL;}

static void auditItemSounds(void){
 uint16(*ensure)(const char*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EnsureItemSound");if(!ensure)return;
 if(Ring&&Ring->classID){Ring->sfxRing=ensure("Global/Ring.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Ring field=sfxRing path=Global/Ring.wav id=%u",Ring->sfxRing);logLine(m);}}
 if(ItemBox&&ItemBox->classID){ItemBox->sfxDestroy=ensure("Global/Destroy.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=ItemBox field=sfxDestroy path=Global/Destroy.wav id=%u",ItemBox->sfxDestroy);logLine(m);}}
 if(ItemBox&&ItemBox->classID){ItemBox->sfxTeleport=ensure("Global/Teleport.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=ItemBox field=sfxTeleport path=Global/Teleport.wav id=%u",ItemBox->sfxTeleport);logLine(m);}}
 if(ItemBox&&ItemBox->classID){ItemBox->sfxHyperRing=ensure("Global/HyperRing.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=ItemBox field=sfxHyperRing path=Global/HyperRing.wav id=%u",ItemBox->sfxHyperRing);logLine(m);}}
 if(ItemBox&&ItemBox->classID){ItemBox->sfxPowerDown=ensure("Stage/PowerDown.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=ItemBox field=sfxPowerDown path=Stage/PowerDown.wav id=%u",ItemBox->sfxPowerDown);logLine(m);}}
 if(ItemBox&&ItemBox->classID){ItemBox->sfxRecovery=ensure("Global/Recovery.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=ItemBox field=sfxRecovery path=Global/Recovery.wav id=%u",ItemBox->sfxRecovery);logLine(m);}}
 if(StarPost&&StarPost->classID){StarPost->sfxStarPost=ensure("Global/StarPost.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=StarPost field=sfxStarPost path=Global/StarPost.wav id=%u",StarPost->sfxStarPost);logLine(m);}}
 if(StarPost&&StarPost->classID){StarPost->sfxWarp=ensure("Global/SpecialWarp.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=StarPost field=sfxWarp path=Global/SpecialWarp.wav id=%u",StarPost->sfxWarp);logLine(m);}}
 if(Splats&&Splats->classID){Splats->sfxSplatsSpawn=ensure("PSZ/SplatsSpawn.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Splats field=sfxSplatsSpawn path=PSZ/SplatsSpawn.wav id=%u",Splats->sfxSplatsSpawn);logLine(m);}}
 if(Splats&&Splats->classID){Splats->sfxSplatsLand=ensure("PSZ/SplatsLand.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Splats field=sfxSplatsLand path=PSZ/SplatsLand.wav id=%u",Splats->sfxSplatsLand);logLine(m);}}
 if(Batbrain&&Batbrain->classID){Batbrain->sfxFlap=ensure("Stage/Flap.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Batbrain field=sfxFlap path=Stage/Flap.wav id=%u",Batbrain->sfxFlap);logLine(m);}}
 if(Spring&&Spring->classID){Spring->sfxSpring=ensure("Global/Spring.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Spring field=sfxSpring path=Global/Spring.wav id=%u",Spring->sfxSpring);logLine(m);}}
 if(Spikes&&Spikes->classID){Spikes->sfxMove=ensure("Global/SpikesMove.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Spikes field=sfxMove path=Global/SpikesMove.wav id=%u",Spikes->sfxMove);logLine(m);}}
 if(Spikes&&Spikes->classID){Spikes->sfxSpike=ensure("Global/Spike.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Spikes field=sfxSpike path=Global/Spike.wav id=%u",Spikes->sfxSpike);logLine(m);}}
 if(Platform&&Platform->classID){Platform->sfxClack=ensure("Stage/Clack2.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Platform field=sfxClack path=Stage/Clack2.wav id=%u",Platform->sfxClack);logLine(m);}}
 if(Platform&&Platform->classID){Platform->sfxClacker=ensure("Stage/Clacker.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Platform field=sfxClacker path=Stage/Clacker.wav id=%u",Platform->sfxClacker);logLine(m);}}
 if(Platform&&Platform->classID){Platform->sfxClang=ensure("Stage/Clang.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Platform field=sfxClang path=Stage/Clang.wav id=%u",Platform->sfxClang);logLine(m);}}
 if(Platform&&Platform->classID){Platform->sfxPush=ensure("Global/Push.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Platform field=sfxPush path=Global/Push.wav id=%u",Platform->sfxPush);logLine(m);}}
 if(SpecialRing&&SpecialRing->classID){SpecialRing->sfxSpecialRing=ensure("Global/SpecialRing.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=SpecialRing field=sfxSpecialRing path=Global/SpecialRing.wav id=%u",SpecialRing->sfxSpecialRing);logLine(m);}}
 if(SpecialRing&&SpecialRing->classID){SpecialRing->sfxSpecialWarp=ensure("Global/SpecialWarp.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=SpecialRing field=sfxSpecialWarp path=Global/SpecialWarp.wav id=%u",SpecialRing->sfxSpecialWarp);logLine(m);}}
 if(CircleBumper&&CircleBumper->classID){CircleBumper->sfxBumper=ensure("Stage/Bumper.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=CircleBumper field=sfxBumper path=Stage/Bumper.wav id=%u",CircleBumper->sfxBumper);logLine(m);}}
 if(WallBumper&&WallBumper->classID){WallBumper->sfxBouncer=ensure("TMZ1/Bouncer.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=WallBumper field=sfxBouncer path=TMZ1/Bouncer.wav id=%u",WallBumper->sfxBouncer);logLine(m);}}
 if(SpeedBooster&&SpeedBooster->classID){SpeedBooster->sfxSpeedBooster=ensure("Global/Spring.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=SpeedBooster field=sfxSpeedBooster path=Global/Spring.wav id=%u",SpeedBooster->sfxSpeedBooster);logLine(m);}}
 if(Grabber&&Grabber->classID){Grabber->sfxGrab=ensure("Global/Grab.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Grabber field=sfxGrab path=Global/Grab.wav id=%u",Grabber->sfxGrab);logLine(m);}}
 if(Grabber&&Grabber->classID){Grabber->sfxDestroy=ensure("Global/Destroy.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Grabber field=sfxDestroy path=Global/Destroy.wav id=%u",Grabber->sfxDestroy);logLine(m);}}
 if(Spiny&&Spiny->classID){Spiny->sfxShot=ensure("Stage/Shot.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Spiny field=sfxShot path=Stage/Shot.wav id=%u",Spiny->sfxShot);logLine(m);}}
 if(Canista&&Canista->classID){Canista->sfxPon=ensure("Stage/Pon.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Canista field=sfxPon path=Stage/Pon.wav id=%u",Canista->sfxPon);logLine(m);}}
 if(MicDrop&&MicDrop->classID){MicDrop->sfxElectrify=ensure("Stage/Electrify.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=MicDrop field=sfxElectrify path=Stage/Electrify.wav id=%u",MicDrop->sfxElectrify);logLine(m);}}
 if(Woodrow&&Woodrow->classID){Woodrow->sfxExplosion=ensure("Stage/Explosion2.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Woodrow field=sfxExplosion path=Stage/Explosion2.wav id=%u",Woodrow->sfxExplosion);logLine(m);}}
 if(Woodrow&&Woodrow->classID){Woodrow->sfxPeck=ensure("PSZ/Peck.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Woodrow field=sfxPeck path=PSZ/Peck.wav id=%u",Woodrow->sfxPeck);logLine(m);}}
 if(Dango&&Dango->classID){Dango->sfxBumper=ensure("Stage/Bumper3.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Dango field=sfxBumper path=Stage/Bumper3.wav id=%u",Dango->sfxBumper);logLine(m);}}
 if(Kabasira&&Kabasira->classID){Kabasira->sfxPon=ensure("Stage/Pon.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Kabasira field=sfxPon path=Stage/Pon.wav id=%u",Kabasira->sfxPon);logLine(m);}}
 if(Kabasira&&Kabasira->classID){Kabasira->sfxExplosion2=ensure("Stage/Explosion2.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Kabasira field=sfxExplosion2 path=Stage/Explosion2.wav id=%u",Kabasira->sfxExplosion2);logLine(m);}}
 if(Blastoid&&Blastoid->classID){Blastoid->sfxShot=ensure("Stage/Shot.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Blastoid field=sfxShot path=Stage/Shot.wav id=%u",Blastoid->sfxShot);logLine(m);}}
 if(Vultron&&Vultron->classID){Vultron->sfxVultron=ensure("MSZ/Vultron.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Vultron field=sfxVultron path=MSZ/Vultron.wav id=%u",Vultron->sfxVultron);logLine(m);}}
 if(Octus&&Octus->classID){Octus->sfxShot=ensure("Stage/Shot.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=Octus field=sfxShot path=Stage/Shot.wav id=%u",Octus->sfxShot);logLine(m);}}
 if(MatryoshkaBom&&MatryoshkaBom->classID){MatryoshkaBom->sfxExplosion=ensure("Stage/Explosion.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=MatryoshkaBom field=sfxExplosion path=Stage/Explosion.wav id=%u",MatryoshkaBom->sfxExplosion);logLine(m);}}
 if(MatryoshkaBom&&MatryoshkaBom->classID){MatryoshkaBom->sfxButton=ensure("Stage/Button2.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=MatryoshkaBom field=sfxButton path=Stage/Button2.wav id=%u",MatryoshkaBom->sfxButton);logLine(m);}}
 if(MatryoshkaBom&&MatryoshkaBom->classID){MatryoshkaBom->sfxPon=ensure("Stage/Pon.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=MatryoshkaBom field=sfxPon path=Stage/Pon.wav id=%u",MatryoshkaBom->sfxPon);logLine(m);}}
 if(FlasherMKII&&FlasherMKII->classID){FlasherMKII->sfxFlop=ensure("TMZ1/FlasherFlop.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=FlasherMKII field=sfxFlop path=TMZ1/FlasherFlop.wav id=%u",FlasherMKII->sfxFlop);logLine(m);}}
 if(FlasherMKII&&FlasherMKII->classID){FlasherMKII->sfxZap=ensure("TMZ1/FlasherZap.wav");if(testMode){char m[190];snprintf(m,sizeof(m),"ITEMAUDIO54 object=FlasherMKII field=sfxZap path=TMZ1/FlasherZap.wav id=%u",FlasherMKII->sfxZap);logLine(m);}}
}
static void loadExtraItems(void){
    if(!attachObject)return;
#define EXTRA(name,folder,label) do{int first=DebugMode->itemCount;int id=attachObject(#name,folder); \
    if(id>0 && name && name->aniFrames!=(uint16)-1){externalClass[id]=1;for(int n=first;n<DebugMode->itemCount;n++)extraItemNames[n]=label;} \
    else DebugMode->itemCount=first;}while(0)
    EXTRA(CircleBumper,"SPZ1","Studiopolis - Circle bumper");EXTRA(WallBumper,"TMZ1","Titanic Monarch - Wall bumper");
    if(WallBumper)for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==WallBumper->classID){DebugMode->draw[n]=wallBumperPreview;DebugMode->spawn[n]=wallBumperSpawn;}
    EXTRA(SpeedBooster,"CPZ","Chemical Plant - Speed booster");if(SpeedBooster)for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==SpeedBooster->classID){DebugMode->draw[n]=boosterPreview;DebugMode->spawn[n]=boosterSpawn;}
    int handID=attachObject("HandLauncher","HCZ");if(handID>0&&HandLauncher&&HandLauncher->aniFrames!=(uint16)-1){externalClass[handID]=1;int n=DebugMode->itemCount;DebugMode_AddObject(HandLauncher->classID,handPreview,handSpawn);extraItemNames[n]="Hydrocity - Hand launcher";}
    EXTRA(Grabber,"CPZ","Chemical Plant - Grabber");EXTRA(Spiny,"CPZ","Chemical Plant - Spiny");
    EXTRA(Canista,"SPZ1","Studiopolis - Canista");EXTRA(MicDrop,"SPZ1","Studiopolis - Mic Drop");
    EXTRA(Blaster,"FBZ","Flying Battery - Blaster");EXTRA(Technosqueek,"FBZ","Flying Battery - Technosqueek");
    EXTRA(Woodrow,"PSZ1","Press Garden - Woodrow");EXTRA(Dango,"SSZ1","Stardust Speedway - Dango");EXTRA(Kabasira,"SSZ1","Stardust Speedway - Kabasira");
    EXTRA(Blastoid,"HCZ","Hydrocity - Blastoid");EXTRA(Vultron,"MSZ","Mirage Saloon - Vultron");
    EXTRA(Octus,"OOZ1","Oil Ocean - Octus");EXTRA(Fireworm,"LRZ1","Lava Reef - Fireworm");
    EXTRA(MatryoshkaBom,"MMZ","Metallic Madness - Matryoshka Bom");EXTRA(FlasherMKII,"TMZ1","Titanic Monarch - Flasher MKII");if(FlasherMKII)for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==FlasherMKII->classID)DebugMode->draw[n]=flasherPreview;
#undef EXTRA
    desktopSignRegister();desktopCPZRegister();
    int enemyIndex=DebugMode->itemCount;DebugMode_AddObject(Player->classID,opponentPreview,opponentSpawn);extraItemNames[enemyIndex]="Opponent character";
}
static void bigRingPreview(void)
{
    DebugMode->itemTypeCount=1;
    RSDK.SetSpriteAnimation(SpecialRing->aniFrames,0,&DebugMode->animator,true,0);
    RSDK.DrawSprite(&DebugMode->animator,NULL,false);
}
static void bigRingSpawn(void)
{
    EntityDebugMode*p=(EntityDebugMode*)SceneInfo->entity;
    EntitySpecialRing*ring=CREATE_ENTITY(SpecialRing,NULL,p->position.x,p->position.y);
    ring->id=0;ring->enabled=true;ring->active=ACTIVE_NORMAL;
}
static int desktopSpawnAllowed(void){
 int count=0,freeSlot=-1;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){if(RSDK_GET_ENTITY_GEN(n)->classID)count++;else if(freeSlot<0)freeSlot=n;}
 if(count>=DESKTOP_SPAWN_LIMIT||freeSlot<0)return 0;
 SceneInfo->createSlot=freeSlot;return 1;
}
static void spawnAt(int index, int x, int y)
{
    if(index<0 || index>=DebugMode->itemCount || !desktopSpawnAllowed()) return;
    EntityPlayer *p=player();
    Entity *savedEntity=SceneInfo->entity;
    uint16 savedSlot=SceneInfo->entitySlot;
    Vector2 savedPos=p->position;
    uint16 savedClass=p->classID;
    int oldItem=DebugMode->itemID;
    p->classID=DebugMode->classID;
    p->position.x=fixed(x); p->position.y=fixed(y);
    SceneInfo->entity=(Entity*)p; SceneInfo->entitySlot=SLOT_PLAYER1;
    DebugMode->itemID=index;
    if(index!=oldItem)DebugMode->itemType=0;
    DebugMode->itemTypeCount=1;
    StateMachine_Run(DebugMode->draw[index]); // initializes type count just as the real debug preview does
    if(DebugMode->itemType>=DebugMode->itemTypeCount)DebugMode->itemType=0;
    int automatic=debugPlacementAutomatic;debugPlacementAutomatic=1;desktopDebugSpawn(index);debugPlacementAutomatic=automatic;
    p->position=savedPos; p->classID=savedClass;
    SceneInfo->entity=savedEntity; SceneInfo->entitySlot=savedSlot;
    DebugMode->itemID=oldItem;
    spawned++;
}
static void spawnVariant(int index,int variant,int x,int y)
{
    int oldID=DebugMode->itemID,oldVariant=DebugMode->itemType;
    DebugMode->itemID=index;DebugMode->itemType=variant;spawnAt(index,x,y);
    DebugMode->itemID=oldID;DebugMode->itemType=oldVariant;
}
static void randomPreviewNoDraw(Animator*a,Vector2*p,bool32 relative){}
static int randomVariantCount(int index){
 static uint8 counts[DEBUGMODE_OBJECT_COUNT];if(counts[index])return counts[index];
 EntityDebugMode dummy={0};dummy.classID=DebugMode->classID;dummy.position=(Vector2){-fixed(512),-fixed(512)};
 Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;int id=DebugMode->itemID,type=DebugMode->itemType,count=DebugMode->itemTypeCount;Animator anim=DebugMode->animator;void(*draw)(Animator*,Vector2*,bool32)=RSDK.DrawSprite;
 SceneInfo->entity=(Entity*)&dummy;DebugMode->itemID=index;DebugMode->itemType=0;DebugMode->itemTypeCount=1;RSDK.DrawSprite=randomPreviewNoDraw;StateMachine_Run(DebugMode->draw[index]);counts[index]=MAX(1,DebugMode->itemTypeCount);
 RSDK.DrawSprite=draw;DebugMode->itemID=id;DebugMode->itemType=type;DebugMode->itemTypeCount=count;DebugMode->animator=anim;SceneInfo->entity=save;SceneInfo->entitySlot=slot;return counts[index];
}
static int springboardBaseOffset(void){
 static int loaded,bottom;static uint16 resource;if(!Springboard||!nativeSpriteFrame)return 0;if(loaded&&resource==Springboard->aniFrames)return bottom;Animator a={0};RSDK.SetSpriteAnimation(Springboard->aniFrames,0,&a,true,3);const SpriteFrame*f=nativeSpriteFrame(&a);if(!f)return 0;int(*opaque)(const void*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SpriteOpaqueBottom");bottom=opaque?opaque(&a):f->pivotY+f->height;if(bottom==-999)bottom=f->pivotY+f->height;resource=Springboard->aniFrames;loaded=1;return bottom;
}
static int springboardFloorY(int x,int y){
 int floor=worldH;POINT point={originX+(int)(x*scaleX),originY+(int)(y*scaleY)};MONITORINFO mi={sizeof(mi)};if(GetMonitorInfo(MonitorFromPoint(point,MONITOR_DEFAULTTONEAREST),&mi))floor=MIN(floor,wy(mi.rcMonitor.bottom));
 if(windowCollision)for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar&&x>=w->l&&x<w->rgt&&w->b>=floor-4)floor=MIN(floor,w->t);}
 int base=springboardBaseOffset();if(y+base>=floor-2)return floor-base;return y;
}
static RECT randomDisplayRects[32];static int randomDisplayCount;
static BOOL CALLBACK randomDisplayRect(HMONITOR m,HDC dc,LPRECT rect,LPARAM data){if(randomDisplayCount<32){RECT r={MAX(24,wx(rect->left)+24),MAX(24,wy(rect->top)+24),MIN(worldW-24,wx(rect->right)-24),MIN(worldH-24,wy(rect->bottom)-24)};if(r.right>r.left&&r.bottom>r.top)randomDisplayRects[randomDisplayCount++]=r;}return TRUE;}
static void randomDisplayPoint(int*x,int*y){randomDisplayCount=0;EnumDisplayMonitors(NULL,NULL,randomDisplayRect,0);int total=0;for(int n=0;n<randomDisplayCount;n++){RECT*r=&randomDisplayRects[n];total+=(r->right-r->left)*(r->bottom-r->top);}int pick=spawnChoice(total);for(int n=0;n<randomDisplayCount;n++){RECT*r=&randomDisplayRects[n];int area=(r->right-r->left)*(r->bottom-r->top);if(pick<area){*x=r->left+pick%(r->right-r->left);*y=r->top+pick/(r->right-r->left);return;}pick-=area;}*x=spawnRange(24,worldW-24);*y=spawnRange(24,worldH-24);}
// Independent event rolls, scaled so changing the item interval preserves rarity.
static int randomVariantEnabled(int item,int variant){return item>=0&&item<DEBUGMODE_OBJECT_COUNT&&variant>=0&&variant<256&&!(randomVariantExcluded[item][variant>>3]&(1<<(variant&7)));}
static int randomVariantChoices(int item){int enabled=0;for(int v=0;v<randomVariantCount(item);v++)enabled+=randomVariantEnabled(item,v);return enabled;}
static int randomVariantPick(int item){int choices=randomVariantChoices(item);if(!choices)return -1;int pick=spawnChoice(choices);for(int v=0;v<randomVariantCount(item);v++)if(randomVariantEnabled(item,v)&&!pick--)return v;return -1;}
static int randomOpponentKind(double seconds){double roll=spawnRandomBits()*(1800.0/4294967296.0);if(roll<seconds)return 1;if(roll<seconds*3){const int kinds[]={0,2,3,4,5};return kinds[spawnChoice(5)];}return -1;}
// Deliberate surface rolls supplement the unrestricted random positions.
static int randomSurfaceSpringFlip;
static int randomSurfacePoint(int index,int*variant,int*x,int*y,int roll){
 randomSurfaceSpringFlip=-1;int cls=DebugMode->classIDs[index],spring=Spring&&cls==Spring->classID,spikes=Spikes&&cls==Spikes->classID,bumper=WallBumper&&cls==WallBumper->classID,hand=HandLauncher&&cls==HandLauncher->classID,booster=SpeedBooster&&cls==SpeedBooster->classID;
 if(roll<5){
  int floor=displayDesktopFloorAt(*x,*y,worldH,NULL,NULL);if(floor<0)return 0;
  for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar&&*x>=w->l&&*x<w->rgt&&w->t<floor&&w->b>=floor-4)floor=w->t;}
  int foot=16;if(Ring&&cls==Ring->classID)foot=8;else if(Platform&&cls==Platform->classID)foot=8;else if(Technosqueek&&cls==Technosqueek->classID)foot=4;else if(StarPost&&cls==StarPost->classID)foot=20;else if(Octus&&cls==Octus->classID)foot=13;else if(Player&&cls==Player->classID)foot=20;
  if(spring){*variant%=2;foot=8;}else if(spikes)*variant=0;else if(bumper){*variant=3;foot=0;}else if(hand){*variant%=2;foot=0;}else if(booster){*variant%=2;foot=0;}
  *y=floor-foot;return 1;
 }
 if(roll>=10||!(spring||spikes||bumper||hand||booster))return 0;
 int walls[256],count=0;for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(!w->taskbar&&w->b-w->t>=48&&count<256)walls[count++]=n;}
 if(!count)return 0;Surface*w=&surfaces[walls[spawnChoice(count)]];int left=spawnChoice(2)==0;*y=spawnRange(w->t+20,w->b-20);*x=left?w->l:w->rgt;
 if(spring){*variant=2+(*variant&1);*x+=left?-8:8;randomSurfaceSpringFlip=left;}else if(spikes){*variant=left?3:2;*x+=left?-16:16;}
 else if(bumper)*variant=left?2:0;else if(hand||booster)*variant=left?2:3;
 return 2;
}
static void changeDesktopCharacter(int character){
 if(autoActive())autoSet(0);
 EntityPlayer*p=player();if(p->characterID==character||p->classID!=Player->classID)return;
 Vector2 at=p->position,velocity=p->velocity;int ground=p->onGround,groundVel=p->groundVel,angle=p->angle,rotation=p->rotation,mode=p->collisionMode,direction=p->direction,rings=p->rings,animation=p->animator.animationID;
 if(p->superState!=SUPERSTATE_NONE){p->superState=SUPERSTATE_NONE;p->superBlendState=p->superBlendAmount=0;p->isTransforming=false;if(superMusicActive)restoreDesktopMusic();}
 climbing=0;Player_ChangeCharacter(p,character);p->position=at;p->velocity=velocity;p->groundVel=groundVel;p->angle=angle;p->rotation=rotation;p->collisionMode=mode;p->direction=direction;p->rings=rings;p->onGround=ground;p->jumpAbilityState=0;p->controlLock=0;p->nextAirState=p->nextGroundState=StateMachine_None;
 p->state=ground?Player_State_Ground:Player_State_Air;p->stateInput=Player_Input_P1;p->interaction=p->visible=true;p->outerbox=p->innerbox=NULL;Player_UpdatePhysicsState(p);
 RSDK.SetSpriteAnimation(p->aniFrames,ground?(animation==ANI_JUMP?ANI_JUMP:ANI_IDLE):ANI_JUMP,&p->animator,true,0);
 Entity*save=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=0;
 EntityExplosion*fx=CREATE_ENTITY(Explosion,INT_TO_VOID(EXPLOSION_ENEMY),at.x,at.y);fx->drawGroup=Zone->objectDrawGroup[1];RSDK.PlaySfx(ItemBox->sfxPowerDown,false,255);
 SceneInfo->entity=save;SceneInfo->entitySlot=slot;saveInteger("Character",character);
}
static void changeDesktopBuddy(int character){
 if(character==buddyCharacter)return;
 EntityPlayer old={0};int existing=buddyCharacter&&RSDK_GET_ENTITY(SLOT_PLAYER2,Player)->classID==Player->classID;if(existing)old=*RSDK_GET_ENTITY(SLOT_PLAYER2,Player);
 setBuddy(character);if(!character)return;EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);
 if(existing&&!old.deathType&&old.interaction){b->position=old.position;b->velocity=old.velocity;b->groundVel=old.groundVel;b->direction=old.direction&FLIP_X;b->rings=old.rings;b->onGround=old.onGround;b->state=old.onGround?Player_State_Ground:Player_State_Air;RSDK.SetSpriteAnimation(b->aniFrames,old.onGround?ANI_IDLE:ANI_JUMP,&b->animator,true,0);builderVisibleRespawn(b);}
 Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;SceneInfo->entity=(Entity*)b;SceneInfo->entitySlot=SLOT_PLAYER2;
 EntityExplosion*fx=CREATE_ENTITY(Explosion,INT_TO_VOID(EXPLOSION_ENEMY),b->position.x,b->position.y);fx->drawGroup=Zone->objectDrawGroup[1];RSDK.PlaySfx(ItemBox->sfxPowerDown,false,255);SceneInfo->entity=saved;SceneInfo->entitySlot=slot;
}
static void randomItemSpawnsTick(int liveObjects){
 ULONGLONG now=GetTickCount64();if(DebugMode->debugActive||respawnTimer||gameOver){randomItemDeadline=0;return;}
 if(randomSpawnSeconds){if(!randomItemDeadline)randomItemDeadline=nextSpawnDeadline(0,now,randomSpawnSeconds);if(now>=randomItemDeadline){if(!randomPending[0])randomPending[0]=randomBatchCount[0];randomItemDeadline=nextSpawnDeadline(randomItemDeadline,now,randomSpawnSeconds);}}
 else randomItemDeadline=0;
 int budget=4;while(randomPending[0]&&budget--){randomPending[0]--;if(liveObjects>=DESKTOP_SPAWN_LIMIT||!desktopSpawnAllowed()||!DebugMode->itemCount){randomPending[0]=0;return;}
 int candidates[DEBUGMODE_OBJECT_COUNT],eligible=0,freeOpponent=0;for(int n=0;n<DESKTOP_OPPONENT_CAPACITY;n++)if(!opponents[n].active&&(opponentSlots[n]!=SLOT_PLAYER2||!buddyCharacter))freeOpponent=1;
 int opponentItem=-1;for(int n=0;n<DebugMode->itemCount;n++){if(randomExcluded[n]||!randomItemAllowed(n)||!randomVariantChoices(n))continue;if(DebugMode->classIDs[n]==Player->classID)opponentItem=n;else candidates[eligible++]=n;}
 int rare=freeOpponent&&opponentItem>=0?randomOpponentKind((randomSpawnSeconds?randomSpawnSeconds:1.0)/MAX(1,randomBatchCount[0])):-1;
 if(rare>=0&&!randomVariantEnabled(opponentItem,rare))rare=-1;
 if(!eligible&&opponentItem>=0&&freeOpponent)rare=randomVariantPick(opponentItem);if(!eligible&&rare<0){randomPending[0]=0;return;}
 int index=rare>=0?opponentItem:candidates[spawnChoice(eligible)],count=randomVariantCount(index),variant=rare>=0?rare:randomVariantPick(index),x,y;randomDisplayPoint(&x,&y);int oldX=x,oldY=y,oldVariant=variant;randomSurfacePoint(index,&variant,&x,&y,spawnChoice(100));if(!randomVariantEnabled(index,variant)){variant=oldVariant;x=oldX;y=oldY;randomSurfaceSpringFlip=-1;}spawnVariant(index,variant,x,y);liveObjects++;
 if(randomSurfaceSpringFlip>=0){foreach_all(Spring,spring){if(spring->position.x==fixed(x)&&spring->position.y==fixed(y)){spring->flipFlag=randomSurfaceSpringFlip;spring->direction=randomSurfaceSpringFlip?FLIP_X:FLIP_NONE;spring->velocity.x=randomSurfaceSpringFlip?-abs(spring->velocity.x):abs(spring->velocity.x);}}}
 if(testMode){char msg[200];snprintf(msg,sizeof(msg),"RANDOM SPAWN time=%llu interval=%.3f item=%d class=%d variant=%d/%d pos=%d,%d",(unsigned long long)now,randomSpawnSeconds,index,DebugMode->classIDs[index],variant,count,x,y);logLine(msg);}
 }
}
#include "DesktopSpawnUI.inc"
#include "DesktopGameScale.inc"
#include "DesktopDisplayUI.inc"
#include "DesktopDebugFacing.inc"
#include "DesktopDebugCategories.inc"
#include "DesktopDebugCaption.inc"
static int dummyStickyJump(EntityPlayer*);
#include "DesktopAutoRoam.inc"
#include "DesktopSpawnTests.inc"
static void clearItems(void)
{
    randomPending[0]=randomPending[1]=randomPending[2]=0;
    dragItemSlot=-1;releaseGameCapture();
    for(int s=RESERVE_ENTITY_COUNT;s<ENTITY_COUNT;s++) {
        Entity *e=RSDK_GET_ENTITY_GEN(s);
        if(e->classID){desktopLevelObjectDelete(e);destroyEntity(e);}
    }
    removeBosses();removeOpponent();spawned=0;
}
static int backgroundTryRetain(void);static void setGameplayPaused(int);
static void quitNow(void)
{
    if(backgroundTryRetain())return;
    static int cleaned;if(cleaned)ExitProcess(0);cleaned=1;
    menuClockStop();
    performanceReportStop();
    backgroundStop();
    if(testMode)remove("test-command.txt");
    Shell_NotifyIconA(NIM_DELETE,&tray);
    if(trace) {fprintf(trace,"EXIT frames=%d presented=%lu spawned=%d\n",frames,presented,spawned);fclose(trace);trace=NULL;}
    if(memoryDC) { SelectObject(memoryDC,oldBitmap); DeleteObject(dib); DeleteDC(memoryDC); }
    ExitProcess(0);
}
#include "DesktopLifecycle.inc"
#include "DesktopMultiplayer.inc"
#include "DesktopRetainedBackground.inc"
static void quit(void){if(backgroundOnly){backgroundExitForced=1;quitNow();return;}lifecycleRequestExit();}
#include "DesktopUpdate.inc"
static void sortSettingsMenu(HMENU m){MENUITEMINFOA entries[128];char labels[128][160];int count=GetMenuItemCount(m);count=MIN(count,128);for(int i=0;i<count;i++){memset(&entries[i],0,sizeof(entries[i]));entries[i].cbSize=sizeof(entries[i]);entries[i].fMask=MIIM_FTYPE|MIIM_STATE|MIIM_ID|MIIM_SUBMENU|MIIM_STRING;entries[i].dwTypeData=labels[i];entries[i].cch=159;GetMenuItemInfoA(m,i,TRUE,&entries[i]);if(entries[i].fType&MFT_SEPARATOR){count=i;break;}}for(int i=0;i<count;i++)for(int j=i+1;j<count;j++)if(_stricmp(entries[i].dwTypeData,entries[j].dwTypeData)>0){MENUITEMINFOA temp=entries[i];entries[i]=entries[j];entries[j]=temp;}for(int i=0;i<count;i++)RemoveMenu(m,0,MF_BYPOSITION);for(int i=0;i<count;i++)InsertMenuItemA(m,i,TRUE,&entries[i]);}
static const char informationText[]="SONIC WINDOWS MANIA 1.4\n\nDESKTOP PLAY\nRight-click a character or Mania stats to open settings. Click a character or placed item to focus keyboard controls; click another app to release focus. Gameplay continues while you use other apps.\n\nWindows, the visible taskbar, desktop context menus and the desktop selection rectangle can act as surfaces. Drag characters and supported objects with the mouse. Spawn dummy tab creates a movable, resizable window. Stay on top in the dummy tab right-click menu optionally keeps dummy tabs above focused applications; it starts off. Right-click it for Collisions, Colors and Media. Accent and body colors are independent; media supports local images, GIFs, Windows-supported video files and YouTube video links. Video audio starts muted. Normal is solid; Collisions > Separate faces enables independent Top, Bottom, Left and Right collision checks. An unchecked face lets characters through. A solid Top with other faces unchecked makes a jump-through platform. Run through keeps characters visible; Go behind hides them behind that tab.\n\nMULTIPLAYER AND OPPONENTS\nUp to five players can join. Enable the buddy's controller option or press an action button on a controller to take over a spawned opponent. Each controller controls one character; controlled characters have separate Mania stats.\n\nCPU buddies follow you and can hit opponents. Opponents can fight other characters. Controlled buddies have unlimited lives; controlled opponents have one life. Neither teleports back automatically while controlled. Cooperation, S monitor and opponent respawn options are available in the menu. The main Opponents menu groups spawning, removal, controller and cooperation settings. Its When player dies options let you respawn normally while opponents remain (initial setting), wait for the battle to finish, or despawn opponents when player one dies.\n\nBOSSES AND BOSS RUSH\nChoose a boss from the zone categories in the right-click menu. Some desktop encounters begin when you step onto their starter platform; window encounters transport players automatically. Middle-click a boss to remove it and end an active rush.\n\nNormal and hard boss rush follow act order. Random boss rush selects five encounters. Normal and random rush give each player three rings at the start and between bosses. Hard rush starts with one ring and provides no recovery rings.\n\nWith multiple controlled players, a fight continues while anyone is alive. Fallen cooperative teammates return between bosses. Controlled-opponent cooperation, S monitor and respawn options are available in the multiplayer settings. Completing a rush returns characters from super form and plays their victory animations. Multiple bosses (will break things) allows desktop bosses of the same or different types to fight together. Heavy Gunner copies share one scrolling stage. Tab encounters remain exclusive. Shared scenery and scripted effects can interfere. Boss rushes stay sequential.\n\nITEMS AND BUILDING\nUse Debug mode for items, enemies and level objects. Normal contains the full catalogue: items, enemies grouped by zone, then level objects. Tab switches Debug categories. Controls show for three seconds when Debug opens. While browsing categories they stay visible until you return to Normal, then fade after three seconds. Random items includes ordinary objects from every Debug category; bosses are excluded. Chemical Plant objects are available individually, with original movement variants. Matching syringe links connect tipping platforms. Green Hill adds authored zip lines and moving platforms. Breakable and collapsing terrain, burnable spike logs and movement helpers accompany their original supported act pieces. Signposts offer a grounded finish celebration, spin-only, airborne bonus and airborne spin-only variants. Signposts trigger from either direction; the airborne variant launches when passed. Bounce it for 100 points per hit. Captions beneath the preview identify the selected item and variant. Level building offers terrain from the game's acts; Simple level builder provides ready-made pieces, ramps and loops. Enable Snap ramps to windows to connect ramps to window surfaces.\n\nSave, load, undo, redo and clear terrain through Level building. Simple and Normal level builder contain the piece catalogues. Terrain pieces can overlap. All groups chunks into vertical sections. Whole-section placement is optional. Delete all tiles is in the Level building menu. Moving or erasing a piece reveals the terrain beneath it. Save layout and Load layout offer five separate slots, available after restarting. Slot 1 keeps the existing DesktopLevel.bin; the other slots use separate files beside the application. Clear layout deletes a selected saved slot. Delete all tiles clears the current build. Layout saves include builder terrain, water and slime, not ordinary debug items. Act sections do not duplicate objects available in Debug; terrain-bound transport controls accompany supported sections. Activated checkpoints set each character's respawn position until removed.\n\nWater blocks offer still pools, animated waves or the rippled tile surface. Purple Chemical Plant water has still and animated-surface variants. Chemical liquid offers harmful blue, normal bounce and high bounce; syringes change its behavior. Water is listed only for acts that contain it. Slime is saved with the layout. Drag any exposed part to move one; middle-click an exposed part to remove it. Newly placed advanced sections carry authored water where supported. Native decoration sequences animate; static props remain static.\n\nSOUND, BACKGROUNDS AND SETTINGS\nSound settings controls music, effects, mute and intro/exit audio. Master volume opens a vertical slider for all game audio, native boss audio and dummy-tab media; changes take effect immediately and save automatically. Visual settings controls animated backgrounds, stage rotation, scroll speed and startup animations. Background scrolling can follow player movement at the selected game scale or run automatically.\n\nAbilities and Behavior contain movement, window interaction, auto run and random spawn options. Random spawns in the main menu opens a configuration window for each mode. Choose item types, an item count, and an optional repeat interval (minimum 0.1 seconds). Item arrows select eligible variants. Stop all random spawns stops every mode. Display settings groups game scale and Play on display selection; restart after saving either. Desktop floors in Behavior settings lists active displays. Disabled floors become death pits. Spawning uses nearby standable ground, or a falling entry when none is available. Character groups player selection, buddy selection and Buddy settings. Buddy exits with player starts enabled. Each character leaves using native animations; the scene fades after the last departing character leaves the screen. Preferences save automatically. Pause in the main menu pauses gameplay. Start / Stop performance report records a local CSV in PerformanceReports for troubleshooting. Information.txt is also included in the application folder.\n\nHUD placement in Visual settings selects a display, corner or Top middle. Draggable applies to every HUD; separate multiplayer HUDs can be moved independently. Abilities includes optional Knuckles screen-edge climbing. Behavior includes Keep bosses after death (off initially) and Dragged windows push players (on initially). Remaining lives still apply. Controls groups keyboard enablement, Player 1 controller, and Configure controls. Player 1 controller starts disabled. When enabled, the first controller is reserved for Player 1; buddies and opponents use the remaining controllers. Configure controls has keyboard and controller pages for each player. Players 2-5 keyboard input starts disabled with blank bindings; assigning a key enables that player keyboard. Use Keyboard enabled to turn it off again. Shift is available as a binding. Keyboard keys must be unique across configured players; an override prompt can move an assigned key. Clear all clears the selected controls page. Named setups save all players controls together. Choose a setup and press Load; conflicting assignments ask before replacing current controls. Buddies remain AI-controlled until an assigned player input is pressed. F8 toggles all keyboard input. F8 and Ctrl+Alt+F12 remain fixed. Visual settings > Animated stage background includes Keep background after exit, disabled initially. The tray icon or Ctrl+Alt+F12 closes a retained background.\n\nQUICK CONTROLS (DEFAULTS)\nArrows: move / look / crouch\nSpace: jump; Down + Space: spin dash\nV: super form when enabled and eligible\nController top face button (Xbox Y / Switch X): super form\nR: reset the main character\nF8: toggle keyboard control\nCtrl+Alt+F12: exit\n\nMouse drag: pick up characters or supported objects\nRight-click a character or stats: settings\nMiddle-click an item, terrain piece or boss: remove\n\nX: enter / leave item debug mode\nDebug arrows: move the placement preview\nDebug Tab: cycle categories\nDebug A / D: next / previous item\nDebug S: cycle variants\nDebug C: rotate; left/right for upright objects\nDebug Space or Z: place\n\nE: enter / leave level builder\nBuilder arrows: move the placement preview\nBuilder L / P: next / previous act\nBuilder A: cycle categories\nBuilder S / D: next / previous piece\nBuilder Space or Z: place\nBuilder Backspace: erase at the preview\nBuilder U: undo terrain edit\nBuilder Y: redo terrain edit\nHold selection keys to speed up after one second, then again after three seconds.\n\nFREE ROAM\nAuto > Free Roam starts a temporary group of one to five characters. Character count and each character are selectable in Auto. Characters start with three rings and use native movement to pursue nearby rings, monitors, badniks, springs and reachable surfaces. They give up on failed goals instead of teleporting. Free Roam continues while unfocused; Pause when unfocused is optional. Window pushing starts off, with separate dummy-tab and application-window options. Roaming characters can be picked up, thrown and right-clicked. Automatic input pauses while held and resumes shortly after release. They pause between activities and can explore reachable window tops without a nearby pickup. Player input takes over a character. After ten seconds without gameplay input, CPU control resumes; Debug, level builder, menus and paused play suspend the timer. Resume automatic control also returns control immediately. Turning Free Roam off restores the prior roster and preserves the built environment. Auto run is now in Auto. Auto > Character HUD offers All, Top one only or Hidden while Free Roam is active; normal HUD preferences are preserved. Boss encounters and normal character/buddy changes return to normal play. Free Roam now mixes calmer walking with occasional native abilities, looking, crouching, idling and nearby character interactions. Characters can approach each other on safe shared ground, settle facing each other, then crouch, hop or idle together. Playful encounters get a separate opportunity about every 15-25 seconds when suitable characters are nearby. Their native attack contacts cause hurt knockback and blinking without losing rings, lives or shields; input, pickup or danger interrupts the pair. Abilities respect the existing ability settings. Tails sometimes offers a lift; nearby roaming characters can jump into his native flight. He prefers reachable elevated windows and built terrain, rises beside the destination, carries the passenger over it and releases them to land. Without a suitable higher destination he can give a short ride. Mouse-follow, extra human participation, Survival/Battle, boss AI and Shuffle remain later work.\n\nCREDITS\nProject direction, release artwork and gameplay recordings: DesktopDash.\nInspired by the original Sonic WindowsZone desktop toy.\nSonic Mania characters, artwork and audio belong to their original creators and use your local game data. Sonic Windows Mania is an unofficial fan project, not affiliated with or endorsed by SEGA.\nNative game/engine decompilation: Rubberduckycooly, RMGRich and contributors.\nInfinity HUD icon: Icons8 - https://icons8.com\nSee CREDITS.txt and LICENSES.md for full credits and license information.\n";
static HWND informationWindow;
static LRESULT CALLBACK informationProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 switch(msg){case WM_CREATE:{size_t size=strlen(informationText);char*text=malloc(size*2+1);if(!text)return -1;size_t out=0;for(size_t n=0;n<size;n++){if(informationText[n]=='\n')text[out++]='\r';text[out++]=informationText[n];}text[out]=0;HWND edit=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT",text,WS_CHILD|WS_VISIBLE|WS_VSCROLL|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL,12,12,600,600,h,(HMENU)1,GetModuleHandle(NULL),NULL);free(text);if(!edit)return -1;SendMessage(edit,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);SendMessage(edit,EM_SETSEL,0,0);return 0;}
 case WM_SIZE:MoveWindow(GetDlgItem(h,1),12,12,MAX(1,LOWORD(l)-24),MAX(1,HIWORD(l)-24),TRUE);return 0;
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_DESTROY:if(h==informationWindow)informationWindow=NULL;return 0;
 }return DefWindowProcA(h,msg,w,l);
}
static void showInformation(void){if(IsWindow(informationWindow)){ShowWindow(informationWindow,menuOpen?SW_SHOWNOACTIVATE:SW_RESTORE);if(!menuOpen)SetForegroundWindow(informationWindow);return;}WNDCLASSA wc={0};wc.lpfnWndProc=informationProc;wc.hInstance=GetModuleHandle(NULL);wc.lpszClassName="DesktopManiaInformation";wc.hIcon=LoadIconA(GetModuleHandle(NULL),MAKEINTRESOURCEA(101));wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&wc);int width=MIN(680,mainMonitor.right-mainMonitor.left-40),height=MIN(780,mainMonitor.bottom-mainMonitor.top-80);informationWindow=CreateWindowExA(WS_EX_APPWINDOW,wc.lpszClassName,"Sonic Windows Mania - Information",WS_OVERLAPPEDWINDOW,mainMonitor.left+40,mainMonitor.top+40,width,height,NULL,NULL,wc.hInstance,NULL);if(informationWindow&&!testMode){ShowWindow(informationWindow,menuOpen?SW_SHOWNOACTIVATE:SW_SHOW);if(!menuOpen)SetForegroundWindow(informationWindow);}}

static void setGameplayPaused(int value){
    value=value!=0;if(value==gameplayPaused)return;
    ULONGLONG now=GetTickCount64();
    if(value)pauseStarted=now;
    else{ULONGLONG delta=now-pauseStarted;
        if(backgroundDeadline)backgroundDeadline+=delta;
        if(backgroundFrameSeenAt)backgroundFrameSeenAt+=delta;
        if(backgroundLoadingStarted)backgroundLoadingStarted+=delta;
        if(backgroundRetryAt)backgroundRetryAt+=delta;
        if(musicRotationDeadline)musicRotationDeadline+=delta;
        if(randomItemDeadline)randomItemDeadline+=delta;
        if(randomMonitorDeadline)randomMonitorDeadline+=delta;
        if(randomRingDeadline)randomRingDeadline+=delta;
        for(int n=0;n<ENTITY_COUNT;n++)if(brokenMonitorAt[n])brokenMonitorAt[n]+=delta;
        memset(oldKeys,0,sizeof(oldKeys));memset(selectionStart,0,sizeof(selectionStart));memset(selectionLast,0,sizeof(selectionLast));
    }
    gameplayPaused=value;void(*setPaused)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetPaused");if(setPaused)setPaused(value);
    logLine(value?"PAUSE gameplay and animation frozen":"PAUSE gameplay and animation resumed");
}
// One theme-aware frame per window. The caption is part of the client
// area, so no older system caption can peek through an overlay during resize.
typedef struct DummyTabStyle{int dark,highContrast,color,hover,pressed,themeOverride,bodyColor,collisionMode,behindVisible,property,noPush,separateFaces,faceProperty[4],separateCollision,passFaces,deformFace,deformPoint,deformAge,deformStrong;ULONGLONG deformStarted;UINT dpi;void*media;RECT behindRect;struct DummyTabStyle*nextBehind;}DummyTabStyle;
static void dummyMediaAppend(HMENU,DummyTabStyle*);static int dummyMediaCommand(HWND,DummyTabStyle*,int);static void dummyMediaSync(HWND,DummyTabStyle*),dummyMediaDestroy(DummyTabStyle*);
static volatile LONG dummyTabsOnTop;
static BOOL CALLBACK dummyApplyTopmost(HWND h,LPARAM enabled){char cls[80];GetClassNameA(h,cls,sizeof(cls));if(!strcmp(cls,"DesktopManiaDummyTab"))SetWindowPos(h,enabled?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_ASYNCWINDOWPOS);return TRUE;}
static void dummySetTopmost(int enabled,int persist){InterlockedExchange(&dummyTabsOnTop,enabled!=0);EnumWindows(dummyApplyTopmost,enabled!=0);if(persist)saveOption("DummyTabsOnTop",enabled!=0);}
#include "DesktopDummyProperties.inc"
#include "DesktopDummyCollision.inc"
#include "DesktopDummyMask.inc"
typedef struct{POINT point;HANDLE ready;HWND window;}DummyTabStart;
static int dummyPx(DummyTabStyle*s,int px){return MulDiv(px,s&&s->dpi?s->dpi:96,96);}
static int dummyBar(DummyTabStyle*s){return dummyPx(s,32);}
static int dummyButtonWidth(DummyTabStyle*s){return dummyPx(s,30);}
static void dummyTheme(HWND h,DummyTabStyle*s){
 if(!s)return;DWORD light=1,size=sizeof(light);static HMODULE registry;
 if(!registry)registry=LoadLibraryA("advapi32.dll");
 LSTATUS(WINAPI*readValue)(HKEY,LPCSTR,LPCSTR,DWORD,LPDWORD,PVOID,LPDWORD)=(void*)GetProcAddress(registry,"RegGetValueA");
 if(readValue)readValue(HKEY_CURRENT_USER,"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize","AppsUseLightTheme",0x10,NULL,&light,&size);
 s->dark=s->themeOverride>=0?s->themeOverride:!light;
 HIGHCONTRASTA contrast={sizeof(contrast)};s->highContrast=SystemParametersInfoA(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)&&(contrast.dwFlags&HCF_HIGHCONTRASTON);
 UINT(WINAPI*dpiForWindow)(HWND)=(void*)GetProcAddress(GetModuleHandleA("user32.dll"),"GetDpiForWindow");s->dpi=dpiForWindow?dpiForWindow(h):96;if(!s->dpi)s->dpi=96;
 // Keep DWM and the undocumented UAH caption painter out of our client frame.
 int ncPolicy=1;DwmSetWindowAttribute(h,2,&ncPolicy,sizeof(ncPolicy));
 BOOL dark=s->dark;DwmSetWindowAttribute(h,20,&dark,sizeof(dark));int corners=2;DwmSetWindowAttribute(h,33,&corners,sizeof(corners));InvalidateRect(h,NULL,FALSE);
}
static COLORREF dummyBodyColor(DummyTabStyle*s){
 if(s&&s->highContrast)return GetSysColor(COLOR_WINDOW);
 static const COLORREF light[]={RGB(255,248,216),RGB(230,245,226),RGB(226,240,253),RGB(250,232,245),RGB(240,231,250),RGB(239,239,239)};
 static const COLORREF dark[]={RGB(55,50,32),RGB(32,48,34),RGB(30,43,55),RGB(52,35,47),RGB(45,32,54),RGB(36,36,36)};
 if(s&&s->bodyColor>=0&&s->bodyColor<6)return s->dark?dark[s->bodyColor]:light[s->bodyColor];return s&&s->dark?RGB(36,36,36):RGB(239,239,239);
}
static COLORREF dummyBarColor(DummyTabStyle*s){
 if(s&&s->highContrast)return GetSysColor(COLOR_ACTIVECAPTION);
 static const COLORREF light[]={0xA5ECFF,0xB3DDAF,0xF9DCB4,0xDFC4F4,0xD6BBEA,0xCACACA};
 static const COLORREF dark[]={0x265460,0x33502F,0x654D30,0x56405E,0x482D5C,0x505050};
 if(s&&s->color>=0&&s->color<6)return s->dark?dark[s->color]:light[s->color];
 return s&&s->dark?RGB(48,48,48):RGB(221,221,221);
}
#include "DesktopDummyMedia.inc"
#include "DesktopDummyPopup.inc"
static int dummyButtonAt(HWND h,DummyTabStyle*s,POINT pt){RECT r;GetClientRect(h,&r);int bar=dummyBar(s),bw=dummyButtonWidth(s);if(pt.y<0||pt.y>=bar||pt.x<r.right-3*bw||pt.x>=r.right)return -1;return (r.right-1-pt.x)/bw;}
static void dummyPaint(HWND h,HDC dc){
 DummyTabStyle*s=(void*)GetWindowLongPtrA(h,GWLP_USERDATA);RECT r;GetClientRect(h,&r);if(!s||r.right<=0||r.bottom<=0)return;
 HDC buffer=CreateCompatibleDC(dc);HBITMAP bitmap=CreateCompatibleBitmap(dc,r.right,r.bottom);HGDIOBJ oldBitmap=SelectObject(buffer,bitmap);
 HBRUSH body=CreateSolidBrush(dummyBodyColor(s)),bar=CreateSolidBrush(dummyBarColor(s));FillRect(buffer,&r,body);RECT top={0,0,r.right,dummyBar(s)};FillRect(buffer,&top,bar);DeleteObject(body);DeleteObject(bar);
 int bw=dummyButtonWidth(s),cy=top.bottom/2,half=dummyPx(s,4);COLORREF text=s->highContrast?GetSysColor(COLOR_CAPTIONTEXT):s->dark?RGB(238,238,238):RGB(28,28,28);
 for(int n=0;n<3;n++){RECT button={r.right-(n+1)*bw,0,r.right-n*bw,top.bottom};int cx=(button.left+button.right)/2;COLORREF glyph=text;
  if(s->hover==n){HBRUSH hover=CreateSolidBrush(n==0?RGB(196,43,28):s->dark?RGB(76,76,76):RGB(197,197,197));FillRect(buffer,&button,hover);DeleteObject(hover);if(n==0)glyph=RGB(255,255,255);}
  HPEN pen=CreatePen(PS_SOLID,MAX(1,dummyPx(s,1)),glyph);HGDIOBJ oldPen=SelectObject(buffer,pen);
  if(n==0){MoveToEx(buffer,cx-half,cy-half,NULL);LineTo(buffer,cx+half+1,cy+half+1);MoveToEx(buffer,cx+half,cy-half,NULL);LineTo(buffer,cx-half-1,cy+half+1);}
  else if(n==1){if(IsZoomed(h)){MoveToEx(buffer,cx-half+2,cy-half-2,NULL);LineTo(buffer,cx+half+2,cy-half-2);LineTo(buffer,cx+half+2,cy+half-2);}MoveToEx(buffer,cx-half,cy-half,NULL);LineTo(buffer,cx+half,cy-half);LineTo(buffer,cx+half,cy+half);LineTo(buffer,cx-half,cy+half);LineTo(buffer,cx-half,cy-half);}
  else{MoveToEx(buffer,cx-half,cy,NULL);LineTo(buffer,cx+half+1,cy);}
  SelectObject(buffer,oldPen);DeleteObject(pen);
 }
 HPEN edge=CreatePen(PS_SOLID,1,s->dark?RGB(72,72,72):RGB(188,188,188));HGDIOBJ oldPen=SelectObject(buffer,edge),oldBrush=SelectObject(buffer,GetStockObject(NULL_BRUSH));Rectangle(buffer,0,0,r.right,r.bottom);SelectObject(buffer,oldBrush);SelectObject(buffer,oldPen);DeleteObject(edge);
 BitBlt(dc,0,0,r.right,r.bottom,buffer,0,0,SRCCOPY);SelectObject(buffer,oldBitmap);DeleteObject(bitmap);DeleteDC(buffer);
}
static LRESULT CALLBACK dummyTabProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 DummyTabStyle*s=(void*)GetWindowLongPtrA(h,GWLP_USERDATA);
 if(msg==WM_APP+562&&s){s->deformFace=w&3;s->deformStrong=!!(w&8);s->deformPoint=(int)l;s->deformAge=0;s->deformStarted=GetTickCount64();SetTimer(h,562,16,NULL);return 0;}
 if(msg==WM_TIMER&&w==562&&s){dummyBounceMask(h,s);return 0;}
 if(msg==WM_CREATE){s=calloc(1,sizeof(*s));if(!s)return -1;s->hover=s->pressed=s->themeOverride=-1;s->color=CLAMP((int)GetPrivateProfileIntA("Desktop","DummyAccentColor",-1,settingsFile),-1,5);s->bodyColor=CLAMP((int)GetPrivateProfileIntA("Desktop","DummyBodyColor",-1,settingsFile),-1,5);SetWindowLongPtrA(h,GWLP_USERDATA,(LONG_PTR)s);dummyTheme(h,s);return 0;}
 if(msg==WM_NCCALCSIZE)return 0;
 if(msg==WM_NCPAINT||msg==0x00AE||msg==0x00AF)return 0;
 if(msg==WM_NCACTIVATE){InvalidateRect(h,NULL,FALSE);return TRUE;}
 // DefWindowProc can paint a legacy caption synchronously on text/icon changes.
 if(msg==WM_SETTEXT||msg==WM_SETICON){LONG_PTR style=GetWindowLongPtrA(h,GWL_STYLE);SetWindowLongPtrA(h,GWL_STYLE,style&~WS_VISIBLE);LRESULT result=DefWindowProcA(h,msg,w,l);SetWindowLongPtrA(h,GWL_STYLE,style);InvalidateRect(h,NULL,FALSE);return result;}
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);dummyPaint(h,dc);EndPaint(h,&ps);return 0;}
 if(msg==WM_PRINTCLIENT){dummyPaint(h,(HDC)w);return 0;}
 if(msg==WM_GETMINMAXINFO){MINMAXINFO*mm=(void*)l;mm->ptMinTrackSize=(POINT){dummyPx(s,128),dummyPx(s,64)};if(s&&s->media&&dummyMediaStatusAPI&&(dummyMediaStatusAPI(s->media)&15)==4)mm->ptMinTrackSize=(POINT){dummyPx(s,202),dummyBar(s)+dummyPx(s,201)};MONITORINFO mi={sizeof(mi)};if(GetMonitorInfo(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi)){mm->ptMaxPosition=(POINT){mi.rcWork.left-mi.rcMonitor.left,mi.rcWork.top-mi.rcMonitor.top};mm->ptMaxSize=(POINT){mi.rcWork.right-mi.rcWork.left,mi.rcWork.bottom-mi.rcWork.top};}return 0;}
 if(msg==WM_NCHITTEST&&s){POINT pt={(short)LOWORD(l),(short)HIWORD(l)};ScreenToClient(h,&pt);RECT r;GetClientRect(h,&r);int edge=dummyPx(s,5);if(!IsZoomed(h)){int left=pt.x<edge,right=pt.x>=r.right-edge,top=pt.y<edge,bottom=pt.y>=r.bottom-edge;if(top&&left)return HTTOPLEFT;if(top&&right)return HTTOPRIGHT;if(bottom&&left)return HTBOTTOMLEFT;if(bottom&&right)return HTBOTTOMRIGHT;if(left)return HTLEFT;if(right)return HTRIGHT;if(top)return HTTOP;if(bottom)return HTBOTTOM;}
  if(dummyButtonAt(h,s,pt)>=0)return HTCLIENT;return pt.y<dummyBar(s)?HTCAPTION:HTCLIENT;
 }
 if((msg==WM_SETTINGCHANGE||msg==WM_THEMECHANGED)&&s){dummyTheme(h,s);dummyMediaSync(h,s);return 0;}
 if(msg==WM_DPICHANGED&&s){RECT*r=(void*)l;s->dpi=HIWORD(w);SetWindowPos(h,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);InvalidateRect(h,NULL,FALSE);return 0;}
 if(msg==WM_SIZE){if(s)dummyMediaSync(h,s);InvalidateRect(h,NULL,FALSE);return 0;}
 if(msg==WM_MOUSEMOVE&&s){POINT pt={(short)LOWORD(l),(short)HIWORD(l)};int hovered=dummyButtonAt(h,s,pt);if(hovered!=s->hover){s->hover=hovered;RECT bar;GetClientRect(h,&bar);bar.bottom=dummyBar(s);InvalidateRect(h,&bar,FALSE);}TRACKMOUSEEVENT track={sizeof(track),TME_LEAVE,h,0};TrackMouseEvent(&track);return 0;}
 if(msg==WM_MOUSELEAVE&&s){s->hover=-1;InvalidateRect(h,NULL,FALSE);return 0;}
 if(msg==WM_LBUTTONDOWN&&s){POINT pt={(short)LOWORD(l),(short)HIWORD(l)};s->pressed=dummyButtonAt(h,s,pt);if(s->pressed>=0){SetCapture(h);return 0;}}
 if(msg==WM_LBUTTONUP&&s){POINT pt={(short)LOWORD(l),(short)HIWORD(l)};int pressed=s->pressed,button=dummyButtonAt(h,s,pt);s->pressed=-1;if(GetCapture()==h)ReleaseCapture();if(pressed>=0&&pressed==button){SendMessageA(h,WM_SYSCOMMAND,button==0?SC_CLOSE:button==2?SC_MINIMIZE:IsZoomed(h)?SC_RESTORE:SC_MAXIMIZE,0);return 0;}}
 if(msg==WM_CAPTURECHANGED&&s){s->pressed=-1;return 0;}
 if(msg==WM_NCRBUTTONUP&&w==HTCAPTION)return SendMessageA(h,WM_CONTEXTMENU,(WPARAM)h,l);
 if(msg==WM_CONTEXTMENU&&s){POINT pt={(short)LOWORD(l),(short)HIWORD(l)};if(l==-1){pt=(POINT){12,12};ClientToScreen(h,&pt);}dummyPopupOpen(h,s,pt);return 0;}
 if(msg==WM_INITMENUPOPUP)dummyPopupTrack(h,(HMENU)w,1);
 if(msg==WM_UNINITMENUPOPUP)dummyPopupTrack(h,(HMENU)w,0);
 if(msg==WM_APP+558){dummyPopupRefresh(h);return 0;}
 if(msg==WM_WINDOWPOSCHANGED||msg==WM_SHOWWINDOW){if(s){dummyBehindRefresh(h,s);dummyMediaSync(h,s);}}
 if(msg==WM_APP+552&&testMode&&s){return dummyCollisionSet(h,s,(int)w);}
 if(msg==WM_APP+553&&testMode&&s){dummyContextCommand(h,s,(int)w);return 1;}
 if(msg==WM_APP+554&&testMode&&s){if(!dummyMediaEnsure(h,s))return 0;int(*load)(void*,const wchar_t*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DummyMediaLoad");int result=load?load(s->media,(const wchar_t*)l):0;dummyMediaSync(h,s);return result;}
 if(msg==WM_APP+555&&testMode&&s){INT_PTR(*inspect)(void*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DummyMediaInspect");return inspect?inspect(s->media,(int)w):0;}
 if(msg==WM_APP+560&&testMode&&s){if(!dummyMediaEnsure(h,s))return 0;int(*load)(void*,const wchar_t*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DummyMediaYouTube");return load?load(s->media,(const wchar_t*)l):0;}
 if(msg==WM_APP+556&&testMode&&s)return (s->color+1)|((s->bodyColor+1)<<8);
 if(msg==WM_APP+557&&testMode&&s){dummyColorsSaveTo(s,(const char*)l);return 1;}
 if(msg==WM_APP+559&&testMode&&s)return dummyPopupTest(h,s);

 if(msg==WM_APP+550&&testMode&&s){s->themeOverride=(int)w;dummyTheme(h,s);return 0;}
 if(msg==WM_APP+551&&testMode&&s){s->color=(int)w;InvalidateRect(h,NULL,FALSE);return 0;}
 if(msg==WM_DESTROY){if(s)dummyMediaDestroy(s);PostQuitMessage(0);return 0;}
 if(msg==WM_NCDESTROY){if(s){dummyMediaDestroy(s);dummyBehindRemove(s);}RemovePropA(h,"WindowsManiaDummyCollision");RemovePropA(h,"WindowsManiaDummyPhysics");SetWindowLongPtrA(h,GWLP_USERDATA,0);free(s);}
 return DefWindowProcA(h,msg,w,l);
}
static DWORD WINAPI dummyTabThread(void*data){DummyTabStart*start=data;POINT pt=start->point;static LONG serial;char title[80];snprintf(title,sizeof(title),"Sonic Windows Mania dummy tab %ld",InterlockedIncrement(&serial));HWND h=CreateWindowExA(WS_EX_APPWINDOW|(InterlockedCompareExchange(&dummyTabsOnTop,0,0)?WS_EX_TOPMOST:0),"DesktopManiaDummyTab",title,(WS_POPUP|WS_CLIPCHILDREN|(WS_OVERLAPPEDWINDOW&~WS_CAPTION)),pt.x-200,pt.y-120,400,240,NULL,NULL,GetModuleHandle(NULL),NULL);start->window=h;if(h){SetWindowPos(h,NULL,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);ShowWindow(h,SW_SHOWNOACTIVATE);}SetEvent(start->ready);if(!h)return 0;MSG msg;while(GetMessageA(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}return 0;}
static HWND spawnDummyTab(POINT pt){static int registered;if(!registered){WNDCLASSA c={0};c.hInstance=GetModuleHandle(NULL);c.lpfnWndProc=dummyTabProc;c.lpszClassName="DesktopManiaDummyTab";c.hCursor=LoadCursor(NULL,IDC_ARROW);c.style=CS_DBLCLKS;registered=RegisterClassA(&c)!=0;}DummyTabStart*start=calloc(1,sizeof(*start));if(!start)return NULL;start->point=pt;start->ready=CreateEventA(NULL,FALSE,FALSE,NULL);if(!start->ready){free(start);return NULL;}HANDLE thread=CreateThread(NULL,0,dummyTabThread,start,0,NULL);if(!thread){CloseHandle(start->ready);free(start);return NULL;}CloseHandle(thread);WaitForSingleObject(start->ready,INFINITE);HWND h=start->window;CloseHandle(start->ready);free(start);return h;}
static HMENU buildSettingsMenu(void)
{
    HMENU m=CreatePopupMenu(), items=CreatePopupMenu(), chars=CreatePopupMenu(),music=CreatePopupMenu(),abilities=CreatePopupMenu(),buddies=CreatePopupMenu(),behavior=CreatePopupMenu(),musicSettings=CreatePopupMenu(),building=CreatePopupMenu(),visuals=CreatePopupMenu();
    backgroundMenu(visuals);
    HMENU controlMenu=CreatePopupMenu();AppendMenuA(controlMenu,MF_STRING|(controls?MF_CHECKED:0),1,"Keyboard controls (all players)\tF8");AppendMenuA(controlMenu,MF_STRING|(playerOneControllerEnabled?MF_CHECKED:0),27500,"Player 1 controller");AppendMenuA(controlMenu,MF_SEPARATOR,0,NULL);AppendMenuA(controlMenu,MF_STRING,27501,"Configure controls...");AppendMenuA(m,MF_POPUP,(UINT_PTR)controlMenu,"Controls");
    AppendMenuA(behavior,MF_STRING|(focusOnClick?MF_CHECKED:0),23,"Click to focus / release controls");
    AppendMenuA(m,MF_STRING|(DebugMode->debugActive&&!editorMode?MF_CHECKED:0),2,"Debug mode\tX");
    AppendMenuA(musicSettings,MF_STRING|(bossMusicEnabled?MF_CHECKED:0),95,"Boss music");
    AppendMenuA(musicSettings,MF_STRING|(superMusicEnabled?MF_CHECKED:0),31,"Super form music");AppendMenuA(abilities,MF_STRING|(superFlight?MF_CHECKED:0),32,"Super Sonic flight");
    HMENU ed=CreatePopupMenu();

    for(int act=0;act<editorActCount();){const char*zone=editorActZone(act);HMENU zoneMenu=CreatePopupMenu();
        do{HMENU tiles=CreatePopupMenu();int categories[]={0,1,2};
            
            for(int n=0;n<3;n++)AppendMenuA(tiles,MF_STRING,1400+act*10+categories[n],editorCategories[categories[n]]);
            if(act<2)AppendMenuA(tiles,MF_STRING,1400+act*10+3,"Bridges");if(editorDecorationPath(act))AppendMenuA(tiles,MF_STRING,1400+act*10+4,"Props / decorations");
            AppendMenuA(tiles,MF_STRING,1400+act*10+7,"All");if(editorHasWater&&editorHasWater(act))AppendMenuA(tiles,MF_STRING,1400+act*10+8,"Water / chemical slime");
            AppendMenuA(zoneMenu,MF_POPUP,(UINT_PTR)tiles,editorActName(act));act++;
        }while(act<editorActCount()&&!strcmp(editorActZone(act),zone));AppendMenuA(ed,MF_POPUP,(UINT_PTR)zoneMenu,zone);
    }
    AppendMenuA(ed,MF_STRING,33,"Next act\tL");AppendMenuA(ed,MF_STRING,34,"Previous act\tP");AppendMenuA(ed,MF_STRING,29,"Previous piece\tD");AppendMenuA(ed,MF_STRING,30,"Next piece\tS");
    AppendMenuA(ed,MF_STRING|(editorWholeSection?MF_CHECKED:0),25131,"All: place entire vertical section");

    HMENU saveLayouts=CreatePopupMenu(),loadLayouts=CreatePopupMenu(),clearLayouts=CreatePopupMenu();
    for(int slot=0;slot<5;slot++){char label[24],path[MAX_PATH];snprintf(label,sizeof(label),"Slot %d",slot+1);AppendMenuA(saveLayouts,MF_STRING,25500+slot,label);int exists=editorLayoutSlotPath(path,sizeof(path),slot)&&GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES;AppendMenuA(loadLayouts,MF_STRING|(exists?0:MF_GRAYED),25510+slot,label);AppendMenuA(clearLayouts,MF_STRING|(exists?0:MF_GRAYED),25550+slot,label);}
    AppendMenuA(building,MF_POPUP,(UINT_PTR)ed,"Normal level builder");
    HMENU simple=CreatePopupMenu();int oldAct=editorAct;editorSelectAct(0);for(int v=0;v<editorCount(3);v++)AppendMenuA(simple,MF_STRING,20000+v,editorStampName(editorStamp(3,v)));editorSelectAct(oldAct);AppendMenuA(simple,MF_STRING,25133,"Water block (still pool)");AppendMenuA(simple,MF_STRING,25135,"Water block (animated surface)");AppendMenuA(simple,MF_STRING,25136,"Water block (rippled surface)");AppendMenuA(simple,MF_STRING,25520,"Purple chemical water (still pool)");AppendMenuA(simple,MF_STRING,25521,"Purple chemical water (animated surface)");AppendMenuA(simple,MF_STRING,25137,"Chemical slime (normal bounce)");AppendMenuA(simple,MF_STRING,25138,"Chemical slime (high bounce)");AppendMenuA(simple,MF_STRING,25139,"Chemical liquid (harmful blue)");AppendMenuA(simple,MF_STRING,1403,"Bridges");AppendMenuA(simple,MF_STRING,1404,"Props / decorations");AppendMenuA(building,MF_POPUP,(UINT_PTR)simple,"Simple level builder");
    AppendMenuA(building,MF_SEPARATOR,0,NULL);
    AppendMenuA(building,MF_STRING|(editorMode?MF_CHECKED:0),24,"Build mode\tE");
    AppendMenuA(building,MF_POPUP,(UINT_PTR)saveLayouts,"Save layout");AppendMenuA(building,MF_POPUP,(UINT_PTR)loadLayouts,"Load layout");AppendMenuA(building,MF_POPUP,(UINT_PTR)clearLayouts,"Clear layout");
    AppendMenuA(building,MF_STRING|(editorUndoCount?0:MF_GRAYED),28,"Undo terrain edit\tU");AppendMenuA(building,MF_STRING|(editorRedoCount?0:MF_GRAYED),25530,"Redo terrain edit\tY");
    AppendMenuA(building,MF_STRING|(snapRamps?MF_CHECKED:0),35,"Snap ramps to windows");
    AppendMenuA(behavior,MF_STRING|(windowCollision?MF_CHECKED:0),3,"Windows are solid");
    AppendMenuA(behavior,MF_STRING|(behindFocusedWindow?MF_CHECKED:0),25132,"Behind focused window");AppendMenuA(behavior,MF_POPUP,(UINT_PTR)desktopFloorsMenu(),"Desktop floors");
    AppendMenuA(behavior,MF_STRING|(itemsFollowTaskbar?MF_CHECKED:0),25130,"Items follow taskbar");
    HMENU run=CreatePopupMenu();const char*runLabels[]={"Off","Forward (facing direction)","Right","Left"};for(int n=0;n<4;n++)AppendMenuA(run,MF_STRING|(autoRunMode==n?MF_CHECKED:0),40+n,runLabels[n]);HMENU autoRoot=CreatePopupMenu();AppendMenuA(autoRoot,MF_POPUP,(UINT_PTR)run,"Auto run");autoMenu(autoRoot);AppendMenuA(m,MF_POPUP,(UINT_PTR)autoRoot,"Auto");
    HMENU onDeath=CreatePopupMenu();AppendMenuA(onDeath,MF_STRING|(opponentDeathBehavior==0?MF_CHECKED:0),25120,"Respawn normally; keep opponents");AppendMenuA(onDeath,MF_STRING|(opponentDeathBehavior==1?MF_CHECKED:0),25121,"Wait for battle to finish");AppendMenuA(onDeath,MF_STRING|(opponentDeathBehavior==2?MF_CHECKED:0),25122,"Despawn opponents");AppendMenuA(behavior,MF_POPUP,(UINT_PTR)onDeath,"Opponents when player dies");
    HMENU randomModes=CreatePopupMenu();const char*randomLabels[]={"Random items...","Random monitors...","Random rings..."};for(int n=0;n<3;n++)AppendMenuA(randomModes,MF_STRING,25100+n,randomLabels[n]);AppendMenuA(randomModes,MF_SEPARATOR,0,NULL);AppendMenuA(randomModes,MF_STRING,25103,"Stop all random spawns");AppendMenuA(m,MF_POPUP,(UINT_PTR)randomModes,"Random spawns");AppendMenuA(behavior,MF_STRING|(wrapObjects?MF_CHECKED:0),38,"Wrap enemies and objects");
    AppendMenuA(behavior,MF_STRING|(pushWindows?MF_CHECKED:0),4,"Push windows");AppendMenuA(behavior,MF_STRING|(draggedWindowsPushPlayers?MF_CHECKED:0),27003,"Dragged windows push players");
    HMENU sequenceAudio=CreatePopupMenu();AppendMenuA(sequenceAudio,MF_STRING|(introAudioEnabled?MF_CHECKED:0),25013,"Title intro jingle");AppendMenuA(sequenceAudio,MF_STRING|(exitAudioEnabled?MF_CHECKED:0),25014,"Sonic exit voice");AppendMenuA(musicSettings,MF_POPUP,(UINT_PTR)sequenceAudio,"Intro and exit audio");
    AppendMenuA(musicSettings,MF_STRING|(effectsEnabled?MF_CHECKED:0),99,"Sound effects");
    AppendMenuA(musicSettings,MF_STRING|(soundEnabled?MF_CHECKED:0),55,"Sound (all audio)");
    AppendMenuA(musicSettings,MF_STRING|(musicEnabled?MF_CHECKED:0),9,"Music");
    // Short zone menus keep the native popup narrow and comfortably within the monitor.
    for(int i=0;i<TRACK_COUNT;){
        HMENU acts=CreatePopupMenu();char zone[64];const char *split=strstr(tracks[i].label," - ");
        int length=split?(int)(split-tracks[i].label):(int)strlen(tracks[i].label);memcpy(zone,tracks[i].label,length);zone[length]=0;
        do{split=strstr(tracks[i].label," - ");AppendMenuA(acts,MF_STRING|(selectedTrack==i?MF_CHECKED:0),300+i,split?split+3:tracks[i].label);i++;}
        while(i<TRACK_COUNT && !strncmp(tracks[i].label,zone,length) && tracks[i].label[length]==' ');
        AppendMenuA(music,MF_POPUP,(UINT_PTR)acts,zone);
    }
    AppendMenuA(musicSettings,MF_POPUP,(UINT_PTR)music,"Music track");
    HMENU rotationMenu=CreatePopupMenu();const char*rotationLabels[]={"Off","In order - every 5 minutes","In order - every 10 minutes","Shuffle - every 5 minutes","Shuffle - every 10 minutes"};for(int n=0;n<5;n++){int mode=n?1+(n>2):0,minutes=(n==2||n==4)?10:5;AppendMenuA(rotationMenu,MF_STRING|((musicRotationMode==mode&&(!mode||musicRotationMinutes==minutes))?MF_CHECKED:0),70+n,rotationLabels[n]);}AppendMenuA(musicSettings,MF_POPUP,(UINT_PTR)rotationMenu,"Automatic track rotation");
    AppendMenuA(m,MF_STRING|(infiniteLives?MF_CHECKED:0),13,"Infinite lives");
    AppendMenuA(behavior,MF_STRING|(wrapScreen?MF_CHECKED:0),14,"Wrap around screen edges");
    AppendMenuA(visuals,MF_STRING|(showStats?MF_CHECKED:0),15,"Show Mania stats");hudPlacementMenu(visuals);
    AppendMenuA(behavior,MF_STRING|(keepBossesAfterDeath?MF_CHECKED:0),27002,"Keep bosses after death");
    AppendMenuA(abilities,MF_STRING|(knucklesClimb?MF_CHECKED:0),16,"Knuckles climbs window walls");
    AppendMenuA(abilities,MF_STRING|(knucklesEdgeClimb?MF_CHECKED:0),27001,"Knuckles climbs screen edges");
    AppendMenuA(abilities,MF_STRING|(dropDash?MF_CHECKED:0),17,"Drop dash (Sonic)");
    AppendMenuA(abilities,MF_STRING|(instaShield?MF_CHECKED:0),18,"Insta-shield (Sonic)");
    AppendMenuA(abilities,MF_STRING|(peelout?MF_CHECKED:0),19,"Super peel-out (Sonic)");
    AppendMenuA(abilities,MF_STRING|(superForms?MF_CHECKED:0),20,"Super forms available\tV");
    AppendMenuA(m,MF_POPUP,(UINT_PTR)abilities,"Abilities");
    HMENU bosses=CreatePopupMenu();
    HMENU zoneMenu=NULL;const char*zoneName=NULL;
    for(int i=0;i<BOSS_COUNT;i++){if(!zoneName||strcmp(zoneName,bossCatalogue[i].zone)){zoneName=bossCatalogue[i].zone;zoneMenu=CreatePopupMenu();AppendMenuA(bosses,MF_POPUP,(UINT_PTR)zoneMenu,zoneName);}AppendMenuA(zoneMenu,MF_STRING,bossCatalogue[i].command,bossCatalogue[i].label);}
    AppendMenuA(bosses,MF_SEPARATOR,0,NULL);
    AppendMenuA(bosses,MF_STRING|(multipleBosses?MF_CHECKED:0),25210,"Multiple bosses (will break things)");
    AppendMenuA(bosses,MF_STRING|(bossRush==1?MF_CHECKED:0),94,"Boss rush (act order)");AppendMenuA(bosses,MF_STRING|(bossRush==2?MF_CHECKED:0),97,"Hard boss rush (one ring)");AppendMenuA(bosses,MF_STRING|(bossRush==3?MF_CHECKED:0),24004,"Random boss rush (5 bosses)");AppendMenuA(bosses,MF_STRING,91,"Remove bosses");AppendMenuA(m,MF_POPUP,(UINT_PTR)bosses,"Bosses");
    AppendMenuA(chars,MF_STRING,10,"Sonic");AppendMenuA(chars,MF_STRING,11,"Tails");AppendMenuA(chars,MF_STRING,12,"Knuckles");
    AppendMenuA(chars,MF_STRING,21,"Mighty");AppendMenuA(chars,MF_STRING,22,"Ray");
    HMENU characterMenu=CreatePopupMenu(),buddySettings=CreatePopupMenu();AppendMenuA(characterMenu,MF_POPUP,(UINT_PTR)chars,"Characters");AppendMenuA(characterMenu,MF_SEPARATOR,0,NULL);AppendMenuA(characterMenu,MF_POPUP,(UINT_PTR)buddies,"Buddy");AppendMenuA(characterMenu,MF_POPUP,(UINT_PTR)buddySettings,"Buddy settings");AppendMenuA(m,MF_POPUP,(UINT_PTR)characterMenu,"Character");
    const int buddyIDs[]={0,ID_TAILS,ID_KNUCKLES,ID_SONIC,ID_MIGHTY,ID_RAY};
    const char*buddyNames[]={"None","Tails","Knuckles","Sonic","Mighty","Ray"};
    for(int i=0;i<6;i++)AppendMenuA(buddies,MF_STRING|(buddyCharacter==buddyIDs[i]?MF_CHECKED:0),400+i,buddyNames[i]);

    HMENU opponentsMenu=CreatePopupMenu(),opponentSpawns=CreatePopupMenu(),opponentDeath=CreatePopupMenu();
    for(int n=0;n<6;n++)AppendMenuA(opponentSpawns,MF_STRING,23000+n,opponentNames[n]);
    AppendMenuA(opponentsMenu,MF_POPUP,(UINT_PTR)opponentSpawns,"Spawn opponent");
    AppendMenuA(opponentsMenu,MF_STRING,58,"Remove opponents");
    AppendMenuA(opponentsMenu,MF_SEPARATOR,0,NULL);
    AppendMenuA(opponentsMenu,MF_STRING|(opponentControllerEnabled?MF_CHECKED:0),59,"Controller control");
    AppendMenuA(opponentsMenu,MF_STRING|(controlledOpponentCoop?MF_CHECKED:0),25030,"Controlled opponents cooperate");
    AppendMenuA(opponentsMenu,MF_STRING|(controlledOpponentMonitors?MF_CHECKED:0),25031,"S monitors for controlled opponents");
    AppendMenuA(opponentsMenu,MF_STRING|(controlledOpponentRespawn?MF_CHECKED:0),25032,"Respawn controlled opponents after encounters");
    const char*deathLabels[]={"Respawn normally; keep opponents","Wait for battle to finish","Despawn opponents"};
    for(int n=0;n<3;n++)AppendMenuA(opponentDeath,MF_STRING|(opponentDeathBehavior==n?MF_CHECKED:0),25120+n,deathLabels[n]);
    AppendMenuA(opponentsMenu,MF_POPUP,(UINT_PTR)opponentDeath,"When player dies");
    AppendMenuA(m,MF_POPUP,(UINT_PTR)opponentsMenu,"Opponents");
    for(int order=0;order<DebugMode->itemCount;order++) {
        int i=debugMasterIndex(order);int id=DebugMode->classIDs[i];if(id==Player->classID)continue;
        if(legacyPlatformMenu(items,i))continue;
        if(nativePlatformMenu(items,i))continue;
        if(cpzPresetMenu(items,i))continue;
        if((SpeedBooster&&id==SpeedBooster->classID)||(HandLauncher&&id==HandLauncher->classID)||(WallBumper&&id==WallBumper->classID)){HMENU variants=CreatePopupMenu();for(int v=0;v<8;v++)AppendMenuA(variants,MF_STRING,21000+i*8+v,(WallBumper&&id==WallBumper->classID)?wallBumperDirections[v]:launcherDirections[v]);AppendMenuA(items,MF_POPUP,(UINT_PTR)variants,itemName(i));continue;}
        if(Platform && DebugMode->classIDs[i]==Platform->classID){
            HMENU platforms=CreatePopupMenu();
            for(int first=0;first<platformStyleCount;){HMENU styles=CreatePopupMenu();const char*zone=platformStyles[first].zone;
                do{char styleName[40];snprintf(styleName,sizeof(styleName),"Style %d",platformStyles[first].frame+1);
                    AppendMenuA(styles,MF_STRING,600+platformModeAt(i)*192+first,styleName);first++;}
                while(first<platformStyleCount && !strcmp(platformStyles[first].zone,zone));
                AppendMenuA(platforms,MF_POPUP,(UINT_PTR)styles,zone);
            }
            AppendMenuA(items,MF_POPUP,(UINT_PTR)platforms,itemName(i));continue;
        }
        char label[100]; snprintf(label,sizeof(label),"%02d  %s",i+1,itemName(i));
        AppendMenuA(items,MF_STRING,100+i,label);
    }
    AppendMenuA(m,MF_POPUP,(UINT_PTR)items,"Spawn at mouse (Mania debug objects)");
    AppendMenuA(items,MF_STRING,203,"Super monitor (S)");
    HMENU enemies=CreatePopupMenu();for(int n=0;n<6;n++)AppendMenuA(enemies,MF_STRING,23000+n,opponentNames[n]);AppendMenuA(enemies,MF_STRING,58,"Remove opponent");AppendMenuA(items,MF_POPUP,(UINT_PTR)enemies,"Opponent character");AppendMenuA(buddySettings,MF_STRING|(exitWithBuddy?MF_CHECKED:0),25540,"Buddy exits with player");AppendMenuA(buddySettings,MF_SEPARATOR,0,NULL);AppendMenuA(buddySettings,MF_STRING|(buddyControllerEnabled?MF_CHECKED:0),36,"2 player (controller)");AppendMenuA(buddySettings,MF_STRING|(controlledOpponentCoop?MF_CHECKED:0),25030,"Controlled opponents cooperate");AppendMenuA(buddySettings,MF_STRING|(controlledOpponentMonitors?MF_CHECKED:0),25031,"S monitors for controlled opponents");AppendMenuA(buddySettings,MF_STRING|(controlledOpponentRespawn?MF_CHECKED:0),25032,"Respawn controlled opponents after encounters");AppendMenuA(m,MF_POPUP,(UINT_PTR)behavior,"Behavior settings");AppendMenuA(m,MF_POPUP,(UINT_PTR)building,"Level building");AppendMenuA(m,MF_POPUP,(UINT_PTR)musicSettings,"Sound settings");AppendMenuA(m,MF_POPUP,(UINT_PTR)visuals,"Visual settings");HMENU startup=CreatePopupMenu();const char*introNames[]={"Classic Mania Intro","Quick Intro","Off"};for(int n=0;n<3;n++)AppendMenuA(startup,MF_STRING|(startupAnimation==n?MF_CHECKED:0),25010+n,introNames[n]);AppendMenuA(visuals,MF_POPUP,(UINT_PTR)startup,"Startup Animation");sortSettingsMenu(visuals);AppendMenuA(m,MF_STRING,37,"Information");sortSettingsMenu(abilities);sortSettingsMenu(behavior);sortSettingsMenu(musicSettings);AppendMenuA(musicSettings,MF_SEPARATOR,0,NULL);AppendMenuA(musicSettings,MF_STRING,28200,"Master volume...");sortSettingsMenu(m);RemoveMenu(m,37,MF_BYCOMMAND);InsertMenuA(m,0,MF_BYPOSITION|MF_STRING,37,"Information");InsertMenuA(m,1,MF_BYPOSITION|MF_SEPARATOR,0,NULL);
    AppendMenuA(m,MF_SEPARATOR,0,NULL);
    AppendMenuA(m,MF_STRING,25200,performanceReportActive?"Stop performance report":"Start performance report");
    AppendMenuA(m,MF_STRING|(gameplayPaused?MF_CHECKED:0),24002,"Pause");
    AppendMenuA(m,MF_STRING,24003,"Spawn dummy tab");
    AppendMenuA(m,MF_STRING,5,"Reset character\tR");
    AppendMenuA(m,MF_STRING,6,"Clear spawned objects");
    AppendMenuA(building,MF_SEPARATOR,0,NULL);AppendMenuA(building,MF_STRING,25211,"Delete all tiles");
    displayMenu(m);
    AppendMenuA(m,MF_STRING,7,"Control reference (defaults)");
    AppendMenuA(m,MF_STRING|(desktopUpdaterRunning()?MF_GRAYED:0),27700,"Check for updates...");
    AppendMenuA(m,MF_STRING,8,"Exit\tCtrl+Alt+F12");
    bindingRefreshMenu(m);return m;
}
static void settingsCommand(int cmd,POINT pt)
{
    if(cmd==28200){showMasterVolume();return;}
    if(autoCommand(cmd))return;
    if(!lifecycleMode&&hudPlacementCommand(cmd))return;
    const int buddyIDs[]={0,ID_TAILS,ID_KNUCKLES,ID_SONIC,ID_MIGHTY,ID_RAY};
    if(lifecycleMode&&cmd!=8&&cmd!=37&&!(cmd>=25010&&cmd<=25012))return;
    if(cmd>=25120&&cmd<=25122){opponentDeathBehavior=cmd-25120;saveInteger("OpponentDeathBehavior",opponentDeathBehavior);if(rivalWaiting&&opponentDeathBehavior!=1){if(opponentDeathBehavior==2)removeOpponent();rivalRespawnRequested=1;}return;}
    if(cmd==25520||cmd==25521){if(!editorMode||!DebugMode->debugActive)editorToggle();editorCategory=8;editorVariant=cmd==25520?6:7;return;}
    if(cmd>=25500&&cmd<=25504){editorFileSlot(0,cmd-25500);return;}
    if(cmd>=25550&&cmd<=25554){editorClearSavedSlot(cmd-25550);return;}
    if(cmd>=25510&&cmd<=25514){editorFileSlot(1,cmd-25510);return;}
    if(cmd==25103){stopRandomSpawns(-1);return;}
    if(cmd>=25100&&cmd<=25102){showSpawnDialog(cmd-25100);return;}
    if(cmd==25540){exitWithBuddy=!exitWithBuddy;saveOption("ExitWithBuddy",exitWithBuddy);return;}
    if(cmd==25013){introAudioEnabled=!introAudioEnabled;saveOption("IntroAudio",introAudioEnabled);return;}
    if(cmd==25014){exitAudioEnabled=!exitAudioEnabled;saveOption("ExitAudio",exitAudioEnabled);return;}
    if(displayCommand(cmd))return;
    if(cmd==25490){showDesktopFloors();return;}
    if(cmd==25212){showGameScale();return;}
    if(cmd==25210){multipleBosses=!multipleBosses;if(!multipleBosses)removeBosses();saveOption("MultipleBosses",multipleBosses);return;}
    if(cmd==24003){spawnDummyTab(pt);return;}
    if(cmd==24002){setGameplayPaused(!gameplayPaused);return;}
    if(cmd==24004){setBossRush(bossRush==3?0:3);return;}
    if(cmd>=25010&&cmd<=25012){startupAnimation=cmd-25010;saveInteger("StartupAnimation",startupAnimation);return;}
    if(lifecycleMode&&cmd!=8&&cmd!=37)return;
    if(legacyPlatformCommand(cmd,wx(pt.x),wy(pt.y)))return;
    if(nativePlatformCommand(cmd,wx(pt.x),wy(pt.y)))return;
    if(cpzPresetCommand(cmd,wx(pt.x),wy(pt.y)))return;
    if(backgroundCommand(cmd))return;
    for(int n=0;n<BOSS_COUNT;n++)if(cmd==bossCatalogue[n].command){startBoss(bossCatalogue[n].kind,0);return;}
    switch(cmd) {
        case 94:setBossRush(bossRush==1?0:1);break;case 97:setBossRush(bossRush==2?0:2);break;case 95:setBossMusic(!bossMusicEnabled);break;case 91:removeBosses();break;
        case 39:case 56:spawnOpponent(0,wx(pt.x),wy(pt.y));break;case 57:spawnOpponent(1,wx(pt.x),wy(pt.y));break;case 58:removeOpponent();break;
        case 80:case 81:case 82:case 83:{int times[]={0,15,30,60};setRandomGroundMode(1,times[cmd-80]);break;}case 84:case 85:case 86:case 87:{int times[]={0,10,25,60};setRandomGroundMode(0,times[cmd-84]);break;}
        case 70:case 71:case 72:case 73:case 74:{int n=cmd-70;setMusicRotation(n?1+(n>2):0,(n==2||n==4)?10:5);break;}
        case 25136:if(!editorMode||!DebugMode->debugActive)editorToggle();editorCategory=8;editorVariant=2;break;
        case 25135:if(!editorMode||!DebugMode->debugActive)editorToggle();editorCategory=8;editorVariant=1;break;
        case 25137:if(!editorMode||!DebugMode->debugActive)editorToggle();editorCategory=8;editorVariant=3;break;
        case 25139:if(!editorMode||!DebugMode->debugActive)editorToggle();editorCategory=8;editorVariant=5;break;
        case 25138:if(!editorMode||!DebugMode->debugActive)editorToggle();editorCategory=8;editorVariant=4;break;
        case 25133:if(!editorMode||!DebugMode->debugActive)editorToggle();editorCategory=8;editorVariant=0;break;
        case 25134:editorWaterSnap=!editorWaterSnap;saveOption("SnapWaterRegions",editorWaterSnap);break;
        case 25132:behindFocusedWindow=!behindFocusedWindow;presentationOrderDirty=1;saveOption("BehindFocusedWindow",behindFocusedWindow);break;
        case 25130:itemsFollowTaskbar=!itemsFollowTaskbar;saveOption("ItemsFollowTaskbar",itemsFollowTaskbar);break;
        case 38:wrapObjects=!wrapObjects;saveOption("WrapObjects",wrapObjects);break;
        case 40:case 41:case 42:case 43:autoRunMode=cmd-40;if(!testMode){char value[16];snprintf(value,sizeof(value),"%d",autoRunMode);WritePrivateProfileStringA("Desktop","AutoRun",value,settingsFile);}break;
        case 50:case 51:case 52:case 53:case 54:{int times[]={0,5,10,30,60};randomSpawnSeconds=times[cmd-50];randomItemDeadline=0;saveSpawnSeconds(0,randomSpawnSeconds);break;}
        case 25200:performanceReportToggle();break;
        case 37:showInformation();break;
        case 27501:controlDialogOpen();break;case 27500:playerOneSet(!playerOneControllerEnabled);break;case 25030:controlledOpponentCoop=!controlledOpponentCoop;saveOption("ControlledOpponentCoop",controlledOpponentCoop);break;case 25031:controlledOpponentMonitors=!controlledOpponentMonitors;saveOption("ControlledOpponentMonitors",controlledOpponentMonitors);break;case 25032:controlledOpponentRespawn=!controlledOpponentRespawn;saveOption("ControlledOpponentRespawn",controlledOpponentRespawn);break;case 59:setOpponentController(!opponentControllerEnabled);break;case 36:buddyControllerEnabled=!buddyControllerEnabled;if(!hostileCPU)controllerManual=buddyManual=0;saveOption("BuddyController",buddyControllerEnabled);break;case 1:controls=!controls;saveOption("KeyboardControl",controls);break;
        case 23:setFocusMode(!focusOnClick);break;
        case 2:editorMode=0;toggleDebug();break;
        case 24:editorToggle();break;case 33:editorChangeAct((editorAct+1)%editorActCount());break;case 34:editorChangeAct((editorAct+editorActCount()-1)%editorActCount());break;case 25131:editorWholeSection=!editorWholeSection;saveOption("EditorWholeSection",editorWholeSection);break;case 35:snapRamps=!snapRamps;saveOption("SnapRamps",snapRamps);break;case 25:editorFile(0);break;case 26:editorFile(1);break;case 27:case 25211:editorClearAll();break;case 28:editorUndoLast();break;case 25530:editorRedoLast();break;case 29:if(editorVariants())editorVariant=(editorVariant+editorVariants()-1)%editorVariants();break;case 30:if(editorVariants())editorVariant=(editorVariant+1)%editorVariants();break;
        case 3:windowCollision=!windowCollision;standingWindow=NULL;saveOption("WindowsSolid",windowCollision);break;
        case 4:pushWindows=!pushWindows;saveOption("PushWindows",pushWindows);break;
        case 9:setMusic(!musicEnabled);break;case 55:setSound(!soundEnabled);break;case 99:setEffects(!effectsEnabled);break;
        case 13:setInfinite(!infiniteLives);break;
        case 14:wrapScreen=!wrapScreen;saveOption("WrapScreen",wrapScreen);break;
        case 15:showStats=!showStats;saveOption("ShowStats",showStats);hudShowAll(showStats);break;
        case 27003:draggedWindowsPushPlayers=!draggedWindowsPushPlayers;saveOption("DraggedWindowsPushPlayers",draggedWindowsPushPlayers);break;
        case 27002:keepBossesAfterDeath=!keepBossesAfterDeath;saveOption("KeepBossesAfterDeath",keepBossesAfterDeath);break;
        case 27700:desktopCheckUpdates();break;
        case 27001:knucklesEdgeClimb=!knucklesEdgeClimb;saveOption("KnucklesScreenEdges",knucklesEdgeClimb);break;
        case 16:knucklesClimb=!knucklesClimb;
            if(climbing&&!climbEdge){climbing=0;player()->state=Player_State_KnuxGlideDrop;player()->tileCollisions=TILECOLLISION_DOWN;player()->onGround=false;player()->velocity.x=player()->velocity.y=0;}
            saveOption("KnucklesClimb",knucklesClimb);break;
        case 17:dropDash=!dropDash;saveOption("DropDash",dropDash);applyAbilities();break;
        case 18:instaShield=!instaShield;saveOption("InstaShield",instaShield);applyAbilities();break;
        case 19:peelout=!peelout;saveOption("Peelout",peelout);applyAbilities();break;
        case 31:setSuperMusic(!superMusicEnabled);break;case 32:setSuperFlight(!superFlight);break;
        case 20:superForms=!superForms;if(!superForms && player()->superState==SUPERSTATE_SUPER)player()->superState=SUPERSTATE_FADEOUT;saveOption("SuperForms",superForms);break;
        case 5:resetPlayer();break;
        case 6:clearItems();break;
        case 7:MessageBoxA(overlay,"Click a character or item to focus Sonic Windows Mania. Click another app to release keyboard control. Gameplay keeps running.\nArrows: move / look / crouch\nSpace: jump; hold Down and tap Space for spin dash\nV: super form when enabled and you have 50 rings\nE: enter / leave level builder\nBuilder: L/P act, A category, S/D piece, Space/Z place, U undo\nMiddle-click: delete object or terrain piece\nSuper Sonic flight: jump then jump again while super\nRight-click editor menu: save, load, clear\nX: enter / leave Mania debug mode\nDebug: Tab category, A/D item, S variant, Z/Space place\nMouse: drag characters or items; right-click for the menu\nF8: toggle keyboard control\nR: reset character\nCtrl+Alt+F12: exit", "Sonic Windows Mania controls", MB_OK|MB_ICONINFORMATION);break;
        case 8:quit();break;
        case 10:case 11:case 12:case 21:case 22:
            if(DebugMode->debugActive) toggleDebug();
            changeDesktopCharacter(cmd==10?ID_SONIC:cmd==11?ID_TAILS:cmd==12?ID_KNUCKLES:cmd==21?ID_MIGHTY:ID_RAY);break;
        default:if(cmd>=20000&&cmd<20100){editorChangeAct(0);editorCategory=6;editorVariant=cmd-20000;if(!Desktop_EditorActive())editorToggle();}else if(cmd>=1400&&cmd<1400+editorActCount()*10&&(cmd-1400)%10<9){editorChangeAct((cmd-1400)/10);editorCategory=(cmd-1400)%10;editorVariant=0;if(!Desktop_EditorActive())editorToggle();}
            else if(cmd>=400 && cmd<406)changeDesktopBuddy(buddyIDs[cmd-400]);
            else if(cmd>=300 && cmd<300+TRACK_COUNT)selectTrack(cmd-300);
            else if(cmd>=600 && cmd<1176){int mode=(cmd-600)/192,style=(cmd-600)%192;
                for(int i=0;i<DebugMode->itemCount;i++)if(DebugMode->classIDs[i]==Platform->classID && platformModeAt(i)==mode)spawnVariant(i,style,wx(pt.x),wy(pt.y));}
            else if(cmd==203){for(int i=0;i<DebugMode->itemCount;i++)if(DebugMode->classIDs[i]==ItemBox->classID)spawnVariant(i,ITEMBOX_SUPER,wx(pt.x),wy(pt.y));}
            else if(cmd>=23000&&cmd<23006)spawnOpponent(cmd-23000,wx(pt.x),wy(pt.y));
            else if(cmd>=21000&&cmd<21000+DebugMode->itemCount*8)spawnVariant((cmd-21000)/8,(cmd-21000)%8,wx(pt.x),wy(pt.y));
            else if(cmd>=100 && cmd<100+DebugMode->itemCount)spawnAt(cmd-100,wx(pt.x),wy(pt.y));break;
    }
}
static void updatePresentationOrder(void);static HWND presentationMenuAnchor(void);static int presentationBelow(HWND);
static HMENU settingsRoot,settingsVisible[16];
static int settingsVisibleCount,testPersistentMenu,testMenuStep,testMenuExit,testMenuFrameStart;
static HHOOK settingsHook;
static POINT settingsOrigin;
#include "DesktopMenuCascade.inc"
static void settingsRefresh(HMENU destination,HMENU source){
    if(GetMenuItemID(destination,0)==27100)hudPlacementSyncPlayers(destination);
    int count=GetMenuItemCount(destination);
    for(int n=0;n<count;n++){
        HMENU child=GetSubMenu(destination,n),fresh=GetSubMenu(source,n);
        if(child&&fresh){settingsRefresh(child,fresh);continue;}
        MENUITEMINFOA old={0},next={0};old.cbSize=next.cbSize=sizeof(old);old.fMask=next.fMask=MIIM_STATE;
        if(GetMenuItemInfoA(destination,n,TRUE,&old)&&GetMenuItemInfoA(source,n,TRUE,&next)){
            old.fState=(old.fState&~(MFS_CHECKED|MFS_DISABLED))|(next.fState&(MFS_CHECKED|MFS_DISABLED));
            SetMenuItemInfoA(destination,n,TRUE,&old);
        }
    }
}
static int settingsHit(POINT pt,int*command){
    for(int n=settingsVisibleCount-1;n>=0;n--){
        HMENU m=settingsVisible[n];int item=MenuItemFromPoint(NULL,m,pt);
        if(item<0)continue;
        UINT state=GetMenuState(m,item,MF_BYPOSITION);
        *command=GetSubMenu(m,item)||(state&(MF_SEPARATOR|MF_DISABLED|MF_GRAYED))?0:GetMenuItemID(m,item);
        return 1;
    }
    return 0;
}
static LRESULT CALLBACK focusProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_APP+31){SetForegroundWindow(h);SetActiveWindow(h);SetFocus(h);return 0;}
    return DefWindowProcA(h,msg,w,l);
}
static void restoreGameFocus(void){
    if(!focusWindow){WNDCLASSA c={0};c.lpfnWndProc=focusProc;c.hInstance=GetModuleHandle(NULL);c.lpszClassName="DesktopManiaInput";RegisterClassA(&c);focusWindow=CreateWindowExA(WS_EX_TOOLWINDOW,c.lpszClassName,"Sonic Windows Mania input",WS_POPUP,-30000,-30000,1,1,NULL,NULL,c.hInstance,NULL);ShowWindow(focusWindow,SW_SHOWNOACTIVATE);}
    HWND foreground=GetForegroundWindow();DWORD other=foreground?GetWindowThreadProcessId(foreground,NULL):0,own=GetCurrentThreadId();BOOL attached=other&&other!=own&&AttachThreadInput(own,other,TRUE);
    SetForegroundWindow(focusWindow);SetActiveWindow(focusWindow);SetFocus(focusWindow);
    if(attached)AttachThreadInput(own,other,FALSE);
    PostMessageA(focusWindow,WM_APP+31,0,0);
}
static int settingsKeepFocus,settingsDeferredCommand,settingsPressedCommand,settingsPressedButton;
static void menu46Timer(void);static int menu46Active;
static int menu21Phase,menu21Age,menu21Deferred;static HMENU menu21Controls;
static LRESULT CALLBACK settingsFilter(int code,WPARAM w,LPARAM l){
    if(code==MSGF_MENU&&settingsRoot){
        MSG*msg=(MSG*)l;
        if(msg->message==WM_KEYDOWN||msg->message==WM_SYSKEYDOWN){if(testMode&&(settingsCascade12Active||testMenuExit==6||menu46Active))return CallNextHookEx(settingsHook,code,w,l);EndMenu();return 1;}
        if(msg->message==WM_LBUTTONDOWN||msg->message==WM_RBUTTONDOWN||msg->message==WM_MBUTTONDOWN){int cmd;if(!settingsHit(msg->pt,&cmd)){settingsKeepFocus=1;EndMenu();return 1;}settingsPressedCommand=cmd;settingsPressedButton=(int)msg->message;if(cmd)return 1;}
        if(msg->message==WM_LBUTTONUP||msg->message==WM_RBUTTONUP){
            int cmd;if(settingsHit(msg->pt,&cmd)&&cmd){
                int matching=settingsPressedCommand==cmd&&(msg->message==WM_LBUTTONUP?settingsPressedButton==WM_LBUTTONDOWN:settingsPressedButton==WM_RBUTTONDOWN);settingsPressedCommand=settingsPressedButton=0;if(!matching)return 1;
                if(cmd==28200||cmd==28000||cmd==27501||cmd==8||cmd==25212||cmd==25490||(cmd>=25300&&cmd<25342)||(cmd>=25100&&cmd<=25103)){settingsDeferredCommand=cmd;EndMenu();return 1;}
                settingsCommand(cmd,settingsOrigin);
                HMENU fresh=buildSettingsMenu();settingsRefresh(settingsRoot,fresh);DestroyMenu(fresh);
                return 1;
            }
        }
    }
    return CallNextHookEx(settingsHook,code,w,l);
}
static void settingsPopupOpened(HMENU m){
    for(int n=0;n<settingsVisibleCount;n++)if(settingsVisible[n]==m)return;
    if(settingsVisibleCount<16)settingsVisible[settingsVisibleCount++]=m;
}
static void settingsPopupClosed(HMENU m){
    for(int n=0;n<settingsVisibleCount;n++)if(settingsVisible[n]==m){memmove(&settingsVisible[n],&settingsVisible[n+1],(--settingsVisibleCount-n)*sizeof(HMENU));break;}
}
#include "DesktopMenuTiming.inc"
static void settingsTestTimer(void){
    if(menu46Active){menu46Timer();return;}
    if(testPersistentMenu&&testMenuExit==6){
     if(++menu21Age>45){char line[100];snprintf(line,sizeof(line),"MENU21 passed=0 timeout=1 phase=%d visible=%d",menu21Phase,settingsVisibleCount);logLine(line);EndMenu();return;}
     if(!menu21Phase){int row=-1;for(int n=0;n<GetMenuItemCount(settingsRoot);n++){char label[80];GetMenuStringA(settingsRoot,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,"Controls")){row=n;menu21Controls=GetSubMenu(settingsRoot,n);break;}}PostMessageA(overlay,WM_KEYDOWN,VK_HOME,0);for(int n=0;n<row;n++)PostMessageA(overlay,WM_KEYDOWN,VK_DOWN,0);menu21Phase=1;return;}
     if(menu21Phase==1){PostMessageA(overlay,WM_KEYDOWN,VK_RIGHT,0);menu21Phase=2;return;}
     if(menu21Phase==2){RECT leaf;int shown=0;for(int n=0;n<settingsVisibleCount;n++)shown|=settingsVisible[n]==menu21Controls;if(shown&&GetMenuItemRect(NULL,menu21Controls,3,&leaf)){MSG msg={0};msg.message=WM_LBUTTONUP;msg.pt=(POINT){(leaf.left+leaf.right)/2,(leaf.top+leaf.bottom)/2};msg.message=WM_LBUTTONDOWN;CallMsgFilterA(&msg,MSGF_MENU);msg.message=WM_LBUTTONUP;CallMsgFilterA(&msg,MSGF_MENU);menu21Deferred=settingsDeferredCommand==27501&&!controlsWindow;menu21Phase=3;}return;}
     return;
    }
    if(settingsCascade12Active){settingsCascade12Timer();return;}
    if(!testPersistentMenu)return;
    if(!settingsRoot){KillTimer(overlay,25001);return;}
    if(testMenuExit==3&&testMenuStep++<15)return;
    if(testMenuExit==5&&testMenuStep==0){HWND capture=GetCapture();beginDeath();int death=GetCapture()==capture;clearItems();char line[140];snprintf(line,sizeof(line),"MENU CAPTURE CHECK passed=%d captured=%d death=%d clear=%d",capture!=NULL&&death&&GetCapture()==capture,capture!=NULL,death,GetCapture()==capture);logLine(line);}
    updatePresentationOrder();HWND popup=presentationMenuAnchor();char layering[100];snprintf(layering,sizeof(layering),"MENU NATIVE LAYERING popup=%d passed=%d",popup!=NULL,popup&&presentationBelow(popup));logLine(layering);
    if(testMenuStep<(testMenuExit==2?1:2)){
        RECT r;int index=-1;for(int n=0;n<GetMenuItemCount(settingsRoot);n++)if(GetMenuItemID(settingsRoot,n)==(testMenuExit==2?8:13)){index=n;break;}
        if(index<0||!GetMenuItemRect(NULL,settingsRoot,index,&r)){logLine("PERSISTENT MENU geometry unavailable");EndMenu();return;}
        MSG msg={0};msg.message=WM_LBUTTONUP;msg.pt=(POINT){(r.left+r.right)/2,(r.top+r.bottom)/2};
        msg.message=WM_LBUTTONDOWN;CallMsgFilterA(&msg,MSGF_MENU);msg.message=WM_LBUTTONUP;BOOL consumed=CallMsgFilterA(&msg,MSGF_MENU);
        UINT state=GetMenuState(settingsRoot,13,MF_BYCOMMAND);char line[160];snprintf(line,sizeof(line),"PERSISTENT MENU click=%d consumed=%d open=%d infinite=%d checked=%d",++testMenuStep,consumed,menuOpen,infiniteLives,!!(state&MF_CHECKED));logLine(line);
    }else{
        MSG msg={0};msg.message=testMenuExit?WM_LBUTTONDOWN:WM_KEYDOWN;msg.wParam='Q';msg.pt=(POINT){-10000,-10000};
        CallMsgFilterA(&msg,MSGF_MENU);KillTimer(overlay,25001);
    }
}
static void menu(void){
    if(backgroundOnly){backgroundOnlyMenu();return;}
    if(lifecycleMode)return;
    if(menuOpen)return;
    releaseGameCapture();
    HMENU m=buildSettingsMenu();
    if(testMode&&!testPersistentMenu){int root=0,plain=0;for(int n=0;n<GetMenuItemCount(m);n++){char label[80];GetMenuStringA(m,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,"Random spawns")){root=1;HMENU sub=GetSubMenu(m,n);plain=1;for(int id=25100;id<=25102;id++)plain&=(GetMenuState(sub,id,MF_BYCOMMAND)&MF_CHECKED)==0;}}char check[100];snprintf(check,sizeof(check),"MENU RANDOM root=%d plainEntries=%d",root,plain);logLine(check);for(int n=0;n<GetMenuItemCount(m);n++){char label[180],line[220];GetMenuStringA(m,n,label,sizeof(label),MF_BYPOSITION);snprintf(line,sizeof(line),"MENU %s",label);logLine(line);HMENU sub=GetSubMenu(m,n);if(sub&&(!strcmp(label,"Abilities")||!strcmp(label,"Behavior settings")||!strcmp(label,"Sound settings")||!strcmp(label,"Level building")||!strcmp(label,"Opponents")||!strcmp(label,"Buddy")||!strcmp(label,"Bosses")||!strcmp(label,"Visual settings")))for(int i=0;i<GetMenuItemCount(sub);i++){char child[160];GetMenuStringA(sub,i,child,sizeof(child),MF_BYPOSITION);snprintf(line,sizeof(line),"MENU %s > %s",label,child);logLine(line);}}DestroyMenu(m);return;}
    GetCursorPos(&settingsOrigin);testMenuFrameStart=frames;menuOpen=1;settingsRoot=m;settingsVisibleCount=0;
    settingsKeepFocus=settingsDeferredCommand=settingsPressedCommand=settingsPressedButton=0;HWND previousForeground=GetForegroundWindow();SetForegroundWindow(overlay);
    settingsHook=SetWindowsHookExA(WH_MSGFILTER,settingsFilter,NULL,GetCurrentThreadId());
    if(!menuClockStart())SetTimer(overlay,25004,16,NULL);stabilityCheck("menu open");
    SetLastError(0);int cmd=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,settingsOrigin.x,settingsOrigin.y,0,overlay,NULL);
    if(testPersistentMenu){char line[150];snprintf(line,sizeof(line),"PERSISTENT MENU nativeReturn=%d error=%lu steps=%d hook=%d owner=%d",cmd,GetLastError(),testMenuStep,settingsHook!=NULL,IsWindow(overlay));logLine(line);}
    menuClockStop();KillTimer(overlay,25004);stabilityCheck("menu closed");if(settingsHook)UnhookWindowsHookEx(settingsHook);settingsHook=NULL;settingsRoot=NULL;settingsVisibleCount=0;menuOpen=0;
    PostMessage(overlay,WM_NULL,0,0);DestroyMenu(m);
    if(testPersistentMenu){char line[100];snprintf(line,sizeof(line),"PERSISTENT MENU dismissed=%s open=%d",testMenuExit==2?"exit":testMenuExit?"outside":"keyboard",menuOpen);logLine(line);snprintf(line,sizeof(line),"MENU79 simulationAdvanced=%d frames=%d",frames>testMenuFrameStart,frames-testMenuFrameStart);logLine(line);testPersistentMenu=0;KillTimer(overlay,25001);}
    if(settingsDeferredCommand){cmd=settingsDeferredCommand;settingsDeferredCommand=0;}
    if(cmd)settingsCommand(cmd,settingsOrigin);
    if(settingsKeepFocus){restoreGameFocus();if(testMode){char line[120];snprintf(line,sizeof(line),"MENU FOCUS requested=1 foreground=%d threadFocus=%d",GetForegroundWindow()==focusWindow,GetFocus()==focusWindow);logLine(line);}}
    else if(!focusOnClick&&previousForeground&&previousForeground!=overlay&&GetForegroundWindow()==overlay)SetForegroundWindow(previousForeground);
    if(testMode&&menuTestDelay){char line[160];snprintf(line,sizeof(line),"MENU BUSY CHECK passed=%d delayMs=%d busyFrames=%d clicks=%d",menuTestPendingOK&&menuTestFrames>0&&testMenuStep==2,menuTestDelay,menuTestFrames,testMenuStep);logLine(line);}
}
static void menuTileClearChecks(void){
 editorClearAll();editorChangeAct(0);editorPlace(6,0,300,300);int count=editorCount(0),bytes=editorBytes;uint8*placed=malloc(bytes),*empty=malloc(bytes);if(!placed||!empty){free(placed);free(empty);logLine("MENU TILE CLEAR passed=0 allocation=0");return;}
 memcpy(placed,editorData(),bytes);editorFile(0);int slot=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Ring->classID){spawnVariant(n,0,40,40);for(int i=RESERVE_ENTITY_COUNT;i<ENTITY_COUNT;i++)if(RSDK_GET_ENTITY_GEN(i)->classID==Ring->classID){slot=i;break;}break;}
 HMENU m=buildSettingsMenu();int entry=GetMenuState(m,25211,MF_BYCOMMAND)!=0xFFFFFFFF;DestroyMenu(m);POINT pt={0};settingsCommand(25211,pt);memcpy(empty,editorData(),bytes);int cleared=memcmp(placed,empty,bytes)!=0,catalogue=editorCount(0)==count,items=slot>=0&&RSDK_GET_ENTITY_GEN(slot)->classID==Ring->classID;
 editorFile(1);int loaded=!memcmp(placed,editorData(),bytes);editorClearAll();int sameClear=!memcmp(empty,editorData(),bytes);editorPlace(6,0,300,300);int canPlace=!memcmp(placed,editorData(),bytes);free(placed);free(empty);char line[220];snprintf(line,sizeof(line),"MENU TILE CLEAR passed=%d rootEntry=%d cleared=%d catalogue=%d debugItems=%d savedReload=%d sameAsClearLayout=%d placeAgain=%d",entry&&cleared&&catalogue&&items&&loaded&&sameClear&&canPlace,entry,cleared,catalogue,items,loaded,sameClear,canPlace);logLine(line);editorClearAll();clearItems();
}
static int pauseTestNativeAge;static int pauseTestStep,pauseTestFrames,pauseTestAnimation;static unsigned long long pauseTestTicks;static Vector2 pauseTestPosition;
static void pauseTestTimer(void){
    EntityPlayer*p=player();
    if(pauseTestStep==0){setGameplayPaused(1);}
    else if(pauseTestStep==1){pauseTestFrames=frames;pauseTestTicks=elapsedTicks;pauseTestAnimation=p->animator.frameID;pauseTestPosition=p->position;pauseTestNativeAge=nativeBossParent?nativeBossParent->age:0;}
    else if(pauseTestStep==2){if(nativeBossParent){char n[120];snprintf(n,sizeof(n),"NATIVEPAUSE frozen=%d before=%d after=%d",pauseTestNativeAge==nativeBossParent->age,pauseTestNativeAge,nativeBossParent->age);logLine(n);}char line[220];HMENU m=buildSettingsMenu();snprintf(line,sizeof(line),"PAUSE CHECK frozen=%d frame=%d animation=%d position=%d checked=%d",frames==pauseTestFrames&&elapsedTicks==pauseTestTicks,frames==pauseTestFrames,p->animator.frameID==pauseTestAnimation,p->position.x==pauseTestPosition.x&&p->position.y==pauseTestPosition.y,(GetMenuState(m,24002,MF_BYCOMMAND)&MF_CHECKED)!=0);logLine(line);DestroyMenu(m);if(hudWindow){logLine("HUD right-click fixture");SendMessageA(hudWindow,WM_RBUTTONUP,0,0);}}
    else if(pauseTestStep==3)setGameplayPaused(0);
    else if(pauseTestStep==4){char line[160];HMENU m=buildSettingsMenu();snprintf(line,sizeof(line),"PAUSE CHECK resumed=%d unchecked=%d",frames>pauseTestFrames&&elapsedTicks>pauseTestTicks,(GetMenuState(m,24002,MF_BYCOMMAND)&MF_CHECKED)==0);logLine(line);DestroyMenu(m);KillTimer(overlay,25002);}
    pauseTestStep++;
}
static struct{POINT point;ULONGLONG time;}tossHistory[16];static int tossHistoryCount;
static void sampleTossAt(POINT pt,ULONGLONG now){
 if(pt.x==lastMouse.x&&pt.y==lastMouse.y)return;
 POINT from=lastMouse;ULONGLONG fromTime=tossSampleAt?tossSampleAt:now-16;
 for(int n=0;n<tossHistoryCount;n++)if(now-tossHistory[n].time<=60){from=tossHistory[n].point;fromTime=tossHistory[n].time;break;}
 int dt=MAX(4,(int)MIN((ULONGLONG)100,now-fromTime));tossX=fixed(CLAMP((int)((pt.x-from.x)*16/(scaleX*dt)),-16,16));tossY=fixed(CLAMP((int)((pt.y-from.y)*16/(scaleY*dt)),-16,16));tossSampleAt=now;lastMouse=pt;
 if(tossHistoryCount==16){memmove(tossHistory,tossHistory+1,15*sizeof(tossHistory[0]));tossHistoryCount=15;}tossHistory[tossHistoryCount].point=pt;tossHistory[tossHistoryCount++].time=now;
}
static void sampleToss(POINT pt){sampleTossAt(pt,GetTickCount64());}
static void throwCharacter(EntityPlayer*p,int vx,int vy){
 p->velocity=(Vector2){vx,vy};p->groundVel=0;p->onGround=false;p->state=Player_State_Air;p->tileCollisions=TILECOLLISION_DOWN;p->interaction=true;p->angle=p->rotation=p->collisionMode=0;p->jumpAbilityState=0;p->applyJumpCap=false;p->controlLock=0;p->stateInputReplay=StateMachine_None;p->nextGroundState=p->nextAirState=StateMachine_None;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);
}
static int characterGrabTarget(int x,int y){int best=-1,dist=INT_MAX;for(int i=0;i<DESKTOP_PARTY_COUNT;i++){EntityPlayer*p=RSDK_GET_ENTITY(i,Player);if(p->classID!=Player->classID||!p->visible||p->deathType||p->inkEffect==INK_ALPHA&&p->alpha<=0||nativeBossParentActive()&&bossWindowParty[i].present)continue;int dx=abs(x-(p->position.x>>16)),dy=abs(y-(p->position.y>>16));if(dx<=30&&dy<=35&&dx+dy<dist){best=i;dist=dx+dy;}}return best;}
static LRESULT CALLBACK wndproc(HWND h,UINT msg,WPARAM w,LPARAM l)
{
    switch(msg) {
        case WM_INITMENUPOPUP:if(settingsRoot)settingsPopupOpened((HMENU)w);break;
        case WM_UNINITMENUPOPUP:if(settingsRoot)settingsPopupClosed((HMENU)w);break;
        case WM_APP+79:menu();return 0;
        case WM_APP+578:if(desktopUpdateNonce&&(UINT)w==desktopUpdateNonce){backgroundExitForced=1;quitNow();}return 0;
        case WM_APP+579:desktopUpdatedNotice();return 0;
        case WM_APP+577:if(testMode)menu31Run();return 0;
        case WM_APP+576:return controlApplySetup((const ControlSetup*)l,0);
        case WM_APP+124:displayApplyFloorRequests();return 0;
        case WM_APP+84:menuClockFrame();return 0;
        case WM_TIMER:if(w==25005){backgroundOnlyTick();return 0;}if(w==25004){static int(*advance)(void);if(!advance)advance=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EngineModalFrame");if(menuOpen&&advance)advance();return 0;}if(w==24042){backgroundSurfaceMaintenance();return 0;}if(w==25003){if((lifecycleMode==2||lifecycleMode==3)&&GetTickCount64()>lifeExitDeadline)quitNow();return 0;}if(w==25002){pauseTestTimer();return 0;}if(w==25001){settingsTestTimer();return 0;}break;
        case WM_INPUT:break;

        case WM_MOUSEACTIVATE:return focusOnClick?MA_ACTIVATE:MA_NOACTIVATE;
        case WM_LBUTTONDOWN:{
            if(lifecycleMode){if(lifecycleMode==1){POINT pt;GetCursorPos(&pt);POINT hit={wx(pt.x),wy(pt.y)};lifecycleClick(hit.x,hit.y);if(focusOnClick){SetForegroundWindow(overlay);SetFocus(overlay);}}return 0;}
            if(focusOnClick){SetForegroundWindow(overlay);SetFocus(overlay);}
            POINT pt;GetCursorPos(&pt);EntityPlayer *p=player();dragPlayerSlot=0;
            int target=characterGrabTarget(wx(pt.x),wy(pt.y));
            if(target<0){if(grabItemAt(wx(pt.x),wy(pt.y))){dragging=0;SetCapture(overlay);return 0;}if(!boss.kind&&editorGrabWater(wx(pt.x),wy(pt.y),0)){dragging=0;SetCapture(overlay);return 0;}if(editorGrabTerrain(wx(pt.x),wy(pt.y))){dragging=0;SetCapture(overlay);return 0;}break;}
            dragPlayerSlot=target;p=RSDK_GET_ENTITY(target,Player);
            dragging=1;climbing=0;controls=1;SetCapture(overlay);lastMouse=pt;
            dragDX=(p->position.x>>16)-wx(pt.x);dragDY=(p->position.y>>16)-wy(pt.y);
            tossX=tossY=0;tossSampleAt=GetTickCount64();tossHistoryCount=1;tossHistory[0].point=pt;tossHistory[0].time=tossSampleAt;standingWindow=NULL;p->nextAirState=p->nextGroundState=StateMachine_None;p->controlLock=0;p->isTransforming=false;return 0;
        }
        case WM_MOUSEMOVE:if(editorWaterDragging){POINT pt;GetCursorPos(&pt);editorMoveWater(wx(pt.x),wy(pt.y),(GetAsyncKeyState(VK_MENU)&0x8000)!=0);}if(dragging){POINT pt;GetCursorPos(&pt);sampleToss(pt);}return 0;
        case WM_LBUTTONUP:
            if(editorWaterDragging){editorWaterDragging=0;releaseGameCapture();return 0;}
            if(terrainDragging){editorDropTerrain();releaseGameCapture();return 0;}
            if(dragItemSlot>=0){dragItemSlot=-1;releaseGameCapture();return 0;}
            if(dragging){POINT pt;GetCursorPos(&pt);sampleToss(pt);int recent=GetTickCount64()-tossSampleAt<100,vx=recent?tossX:0,vy=recent?tossY:0;EntityPlayer*p=grabbedPlayer();dragging=0;releaseGameCapture();if(p->classID==Player->classID)throwCharacter(p,vx,vy);}

            return 0;
        case WM_CAPTURECHANGED:editorWaterDragging=0;dragging=0;dragItemSlot=-1;if(terrainDragging){editorDropTerrain();}return 0;
        case WM_MBUTTONDOWN:{POINT pt;GetCursorPos(&pt);editorDeleteAt(wx(pt.x),wy(pt.y));return 0;}
        case WM_MBUTTONUP:return 0;
        case WM_RBUTTONUP:menu();return 0;
        case WM_APP+1:if(l==WM_RBUTTONUP || l==WM_LBUTTONUP)menu();return 0;
        case WM_HOTKEY:if(w==1){controls=!controls;saveOption("KeyboardControl",controls);}else if(w==2)quit();return 0;
        case WM_QUERYENDSESSION:backgroundExitForced=1;quitNow();return TRUE;
        case WM_ENDSESSION:if(w){backgroundExitForced=1;quitNow();}return 0;
        case WM_CLOSE:quit();return 0;
    }
    return DefWindowProcA(h,msg,w,l);
}
static BOOL CALLBACK findEngine(HWND h,LPARAM arg)
{
    DWORD pid;GetWindowThreadProcessId(h,&pid);
    if(pid==GetCurrentProcessId() && h!=overlay && IsWindowVisible(h)) {
        char c[100];GetClassNameA(h,c,sizeof(c));
        if(strcmp(c,"DesktopManiaOverlay")) {engineWindow=h;return FALSE;}
    }
    return TRUE;
}


static bool32 (*originalTileCollision)(void*,uint16,uint8,uint8,int32,int32,bool32);
static bool32 (*originalTileGrip)(void*,uint16,uint8,uint8,int32,int32,int32);
static int groundAt(int x,int y,int tolerance,int grip)
{
    int best=-1;
    int floor=displayDesktopFloorAt(x>>16,(y>>16)-tolerance,(y>>16)+(grip?tolerance:0),NULL,NULL);if(boss.kind){if((grip&&abs(y-fixed(worldH))<=fixed(tolerance))||(!grip&&y>=fixed(worldH)))best=fixed(worldH);}else if(floor>=0)best=fixed(floor);
    for(int i=0;i<surfaceCount;i++){
        Surface*s=&surfaces[i];if(!surfaceFaceSolid(s,0)||s->taskbar&&!displayTaskbarSolid(&s->r))continue;int t=fixed(s->t);
        if(x>=fixed(s->l) && x<=fixed(s->rgt) &&
           ((grip && abs(y-t)<=fixed(tolerance)) || (!grip && y>=t && y<=t+fixed(tolerance))))
            if(best<0 || t<best)best=t;
    }
    return best;
}
static bool32 tileCollision(void *entity,uint16 layers,uint8 mode,uint8 plane,int32 xo,int32 yo,bool32 setPos)
{
    if(!ready)return originalTileCollision(entity,layers,mode,plane,xo,yo,setPos);
    Entity*e=entity;int x=e->position.x+xo,y=e->position.y+yo;
    if(boss.kind==30&&boss.phase&&(phantomEntity(e)||e->classID==Player->classID)){int surface;if(phantomPocket>=0){if(phantomProbe&&phantomProbe(x>>16,y>>16,mode,plane,&surface)){if(setPos){if(mode==CMODE_FLOOR||mode==CMODE_ROOF)e->position.y=fixed(surface)-yo;else e->position.x=fixed(surface)-xo;}return true;}return false;}if(mode==CMODE_FLOOR&&y>=fixed(bossFloor(x>>16))){if(setPos)e->position.y=fixed(bossFloor(x>>16))-yo;return true;}return false;}
    if(boss.kind==29&&boss.phase&&laundroProbe){int surface;if(laundroProbe(x>>16,y>>16,mode,plane,&surface)){if(setPos){if(mode==CMODE_FLOOR||mode==CMODE_ROOF)e->position.y=fixed(surface)-yo;else e->position.x=fixed(surface)-xo;}return true;}return false;}
    if(boss.kind==27&&drillerEntity(e)){if(mode==CMODE_FLOOR&&e->velocity.y>=0&&y>=fixed(drillerFloor)&&y<fixed(drillerFloor+64)){if(setPos)e->position.y=fixed(drillerFloor)-yo;return true;}return false;}
    if(boss.kind==25&&HeavyKing&&e->classID==HeavyKing->classID){if(mode==CMODE_FLOOR&&e->velocity.y>=0&&y>=fixed(kingFloor)){if(setPos)e->position.y=fixed(kingFloor)-yo;e->onGround=true;return true;}return false;}
    if(boss.kind==24&&DBTower&&e->classID==DBTower->classID){if(mode==CMODE_FLOOR&&e->velocity.y>=0&&y>=fixed(dbFloor)){if(setPos)e->position.y=fixed(dbFloor)-yo;return true;}return false;}
    if(boss.kind==22&&diveEntity(e)){if(mode==CMODE_LWALL&&x>=fixed(arenaLockRight)){if(setPos)e->position.x=fixed(arenaLockRight)-xo;return true;}if(mode==CMODE_RWALL&&x<=fixed(arenaLockLeft)){if(setPos)e->position.x=fixed(arenaLockLeft)-xo;return true;}return false;}
    if(gunnerActive()&&gunnerFloor&&mode==CMODE_FLOOR){int height,angle,nativeBoss=HeavyGunner&&e->classID==HeavyGunner->classID;if(gunnerFloor(x>>16,gunnerFloorY,nativeBoss?player()->collisionPlane:plane,&height,&angle)&&y>=fixed(height)&&(nativeBoss||y<=fixed(height+MAX(4,abs(e->velocity.y>>16)+3)))){if(setPos)e->position.y=fixed(height)-yo;return true;}return false;}
    // Amoeba's bounce must land on its own continuous arena, independently of
    // desktop windows, taskbars, or saved builder tiles behind the encounter.
    if(boss.kind==15&&AmoebaDroid&&e->classID==AmoebaDroid->classID&&mode==CMODE_FLOOR){
        int surface=fixed(amoebaGround),reach=MAX(fixed(4),abs(e->velocity.y)+fixed(3));
        if(e->velocity.y>=0&&x>=fixed(arenaLockLeft)&&x<=fixed(arenaLockRight)&&y>=surface&&y-surface<=reach){if(setPos)e->position.y=surface-yo;return true;}
        return false;
    }
    if((boss.kind==19||boss.kind==20)&&boss.phase&&mode==CMODE_FLOOR){int surface=fixed(boss.kind==19?spiderFloor:pistonFloor);if(e->velocity.y>=0&&y>=surface&&y-surface<=MAX(fixed(4),abs(e->velocity.y)+fixed(3))){if(setPos)e->position.y=surface-yo;return true;}return false;}
    if(mode==CMODE_FLOOR){if(objectWraps(e)){int span=fixed(worldW);x%=span;if(x<0)x+=span;}int ground=groundAt(x,y,MAX(4,abs(e->velocity.y>>16)+3),0);
        int height,angle;if(editorFloor && editorFloor(x>>16,(y>>16)-MAX(4,abs(e->velocity.y>>16)+3),(y>>16)+MAX(4,abs(e->velocity.y>>16)+3),plane,&height,&angle)){int candidate=fixed(height);if(candidate<=y&&(ground<0||candidate<ground))ground=candidate;}if(ground>=0){if(setPos)e->position.y=ground-yo;return true;}}
    else if(mode==CMODE_LWALL && !(objectWraps(e)||enemyProjectile(e)) && x>=fixed(worldW)){if(setPos)e->position.x=fixed(worldW)-xo;return true;}
    else if(mode==CMODE_RWALL && !(objectWraps(e)||enemyProjectile(e)) && x<=0){if(setPos)e->position.x=-xo;return true;}
    else if(mode==CMODE_ROOF && y<=0){if(setPos)e->position.y=-yo;return true;}
    return false;
}
static bool32 tileGrip(void *entity,uint16 layers,uint8 mode,uint8 plane,int32 xo,int32 yo,int32 tolerance)
{
    if(!ready)return originalTileGrip(entity,layers,mode,plane,xo,yo,tolerance);
    Entity*e=entity;
    if(boss.kind==28&&megaEntity(e)){if(mode==CMODE_FLOOR&&abs(e->position.y+yo-fixed(megaOil))<=fixed(tolerance)){e->position.y=fixed(megaOil)-yo;return true;}return false;}
    if(gunnerActive()&&gunnerFloor){int height,angle,nativeBoss=HeavyGunner&&e->classID==HeavyGunner->classID;if(mode==CMODE_FLOOR&&gunnerFloor((e->position.x+xo)>>16,gunnerFloorY,nativeBoss?player()->collisionPlane:plane,&height,&angle)&&abs((e->position.y+yo)-fixed(height))<=fixed(tolerance)){e->position.y=fixed(height)-yo;return true;}return false;}
    if(mode==CMODE_LWALL || mode==CMODE_RWALL){
        EntityPlayer*p=(EntityPlayer*)e;
        if(e->classID==Player->classID && (p->characterID!=ID_KNUCKLES || (!knucklesClimb&&!knucklesEdgeClimb)))return false;
        int x=e->position.x+xo,y=e->position.y+yo;
        int actorSlot=e->classID==Player->classID?RSDK.GetEntitySlot(e):-1;DesktopClimbContext actorClimb=actorSlot>0&&actorSlot<DESKTOP_ACTOR_COUNT?characterClimbs[actorSlot]:climbRead();
        if(e->classID==Player->classID&&knucklesEdgeClimb&&actorClimb.active&&actorClimb.edge&&y>=-fixed(128)&&y<fixed(worldH+128)){
            int wall=actorClimb.edge>0?fixed(worldW):0;
            if(mode==(actorClimb.edge>0?CMODE_LWALL:CMODE_RWALL)&&abs(x-wall)<=fixed(tolerance)){e->position.x=wall-xo;return true;}
        }
        if(e->classID!=Player->classID||knucklesClimb)for(int i=0;i<surfaceCount;i++){
            Surface*s=&surfaces[i];int wall=fixed(mode==CMODE_LWALL?s->l:s->rgt);
            if(!s->taskbar && y>=fixed(s->t) && y<fixed(s->b) && abs(x-wall)<=fixed(tolerance)){
                e->position.x=wall-xo;return true;
            }
        }
        if(Canista&&e->classID==Canista->classID){
            EntityCanista*c=(EntityCanista*)e;int origin=c->startPos.x+xo,realWall=0;
            for(int i=0;i<surfaceCount;i++){Surface*s=&surfaces[i];if(!s->taskbar&&abs(origin-fixed(mode==CMODE_LWALL?s->l:s->rgt))<=fixed(8)){realWall=1;break;}}
            // A freely placed Canista keeps a bounded vertical patrol even without stage walls.
            if(!realWall&&abs(e->position.y-c->startPos.y)<=fixed(64)&&y>=0&&y<=fixed(worldH)){e->position.x=origin-xo;return true;}
        }
        return false;
    }
    if(mode==CMODE_ROOF){int x=e->position.x+xo,y=e->position.y+yo;
        if(abs(y)<=fixed(tolerance)){e->position.y=-yo;return true;}
        for(int i=0;i<surfaceCount;i++){Surface*s=&surfaces[i];if(!s->taskbar&&x>=fixed(s->l)&&x<=fixed(s->rgt)&&abs(y-fixed(s->b))<=fixed(tolerance)){e->position.y=fixed(s->b)-yo;return true;}}
        return false;
    }
    if(mode!=CMODE_FLOOR)return false;
    int probeX=e->position.x+xo;if(objectWraps(e)){int span=fixed(worldW);probeX%=span;if(probeX<0)probeX+=span;}if(Platform&&e->classID==Platform->classID&&cpzOwns(e)&&((EntityPlatform*)e)->type==PLATFORM_PUSH&&((EntityPlatform*)e)->state==Platform_State_Push_Fall)tolerance=MAX(tolerance,(abs(e->velocity.y)>>16)+3);
    int ground=groundAt(probeX,e->position.y+yo,tolerance,1);
    int height,angle;if(editorFloor&&editorFloor(probeX>>16,((e->position.y+yo)>>16)-tolerance,((e->position.y+yo)>>16)+tolerance,plane,&height,&angle)){int candidate=fixed(height);if(ground<0||candidate<ground)ground=candidate;}if(ground<0)return false;e->position.y=ground-yo;return true;
}
static int solidWindow(HWND h,RECT *r,int *taskbar)
{
    if(h==overlay || h==engineWindow || !IsWindowVisible(h) || IsIconic(h))return 0;
    char ownClass[128];GetClassNameA(h,ownClass,sizeof(ownClass));int dummy=!strcmp(ownClass,"DesktopManiaDummyTab");if(dummy&&dummyCollisionMode(h))return 0;
    DWORD pid;GetWindowThreadProcessId(h,&pid);if(pid==GetCurrentProcessId()&&!dummy)return 0;
    if(!strcmp(ownClass,"#32768")){*taskbar=0;return GetWindowRect(h,r)&&r->right-r->left>4&&r->bottom-r->top>4;}
    WINDOWPLACEMENT placement={sizeof(placement)};
    if(GetWindowPlacement(h,&placement) && (placement.showCmd==SW_SHOWMINIMIZED || placement.showCmd==SW_MINIMIZE || placement.showCmd==SW_SHOWMINNOACTIVE))return 0;
    DWORD cloaked=0;DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));if(cloaked)return 0;
    char name[128];GetClassNameA(h,name,sizeof(name));
    *taskbar=!strcmp(name,"Shell_TrayWnd")||!strcmp(name,"Shell_SecondaryTrayWnd");
    LONG_PTR style=GetWindowLongPtr(h,GWL_STYLE),ex=GetWindowLongPtr(h,GWL_EXSTYLE);
    if(!*taskbar && ((ex&WS_EX_TOOLWINDOW) || IsZoomed(h) || !strcmp(name,"Progman") || !strcmp(name,"WorkerW") || !strcmp(name,"Shell_TrayWnd")))return 0;
    if(!*taskbar){if(ex&WS_EX_TRANSPARENT)return 0;if(ex&WS_EX_LAYERED){BYTE alpha=255;DWORD flags=0;COLORREF keyColor;if(GetLayeredWindowAttributes(h,&keyColor,&alpha,&flags)&&(flags&LWA_ALPHA)&&alpha<16)return 0;}}
    if(!GetWindowRect(h,r))return 0;if(*taskbar&&!displayTaskbarSolid(r))return 0;
    if(!*taskbar){
        if(!(style&WS_CAPTION)&&!(style&WS_THICKFRAME))return 0;
        RECT frame;if(!dummy&&SUCCEEDED(DwmGetWindowAttribute(h,DWMWA_EXTENDED_FRAME_BOUNDS,&frame,sizeof(frame))))*r=frame;
        if(r->right-r->left<100 || r->bottom-r->top<50)return 0;
        MONITORINFO mi={sizeof(mi)};GetMonitorInfo(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi);
        RECT area=mi.rcWork;
        if(r->left<=area.left+12 && r->top<=area.top+12 && r->right>=area.right-12 && r->bottom>=area.bottom-12)return 0;
    }
    if(r->right<=originX || r->left>=originX+physicalW || r->bottom<=originY || r->top>=originY+physicalH)return 0;
    if(*taskbar && (MIN(r->right,originX+physicalW)-MAX(r->left,originX)<4 || MIN(r->bottom,originY+physicalH)-MAX(r->top,originY)<4))return 0;
    if(!*taskbar){
        static struct{HWND h;RECT r;ULONGLONG expires;int visible;}cache[128];static int next;
        int index=-1;for(int n=0;n<128;n++)if(cache[n].h==h){index=n;break;}if(index<0)index=next++%128;
        if(cache[index].h!=h||!EqualRect(&cache[index].r,r)||GetTickCount64()>cache[index].expires){int visible=0;for(int yy=0;yy<3&&!visible;yy++)for(int xx=0;xx<3&&!visible;xx++){POINT point={r->left+(r->right-r->left)*(xx*2+1)/6,r->top+(r->bottom-r->top)*(yy*2+1)/6};HWND hit=WindowFromPoint(point);if(hit&&GetAncestor(hit,GA_ROOT)==h)visible=1;}cache[index].h=h;cache[index].r=*r;cache[index].visible=visible;cache[index].expires=GetTickCount64()+200;}
        if(!cache[index].visible)return 0;
    }
    return 1;
}
static void desktopSelectionSurface(void){
 static int pressed,selecting;static POINT start;int down=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;POINT pt;GetCursorPos(&pt);
 if(down&&!pressed&&!dragging&&!menuOpen){HWND hit=WindowFromPoint(pt),root=GetAncestor(hit,GA_ROOT);char name[128],child[128];GetClassNameA(root,name,sizeof(name));GetClassNameA(hit,child,sizeof(child));selecting=(!strcmp(name,"Progman")||!strcmp(name,"WorkerW"))&&(!strcmp(child,"SysListView32")||!strcmp(child,"DirectUIHWND")||hit==root);start=pt;}
 if(!down)selecting=0;pressed=down;
 if(selecting&&surfaceCount<256&&abs(pt.x-start.x)>5&&abs(pt.y-start.y)>5){Surface*s=&surfaces[surfaceCount++];memset(s,0,sizeof(*s));s->h=DESKTOP_SELECTION_HANDLE;s->r=(RECT){MIN(pt.x,start.x),MIN(pt.y,start.y),MAX(pt.x,start.x),MAX(pt.y,start.y)};s->l=wx(s->r.left);s->rgt=wx(s->r.right);s->t=wy(s->r.top);s->b=wy(s->r.bottom);}
}
#include "DesktopWindowMotion.inc"
static BOOL CALLBACK enumWindows(HWND h,LPARAM unused)
{
    if(testMode&&testRealWindows){char title[80];GetWindowTextA(h,title,sizeof(title));if(strcmp(title,"Sonic Windows Mania window fixture"))return TRUE;}
    RECT r;int taskbar;
    if(surfaceCount>=256 || !solidWindow(h,&r,&taskbar))return TRUE;
    Surface *s=&surfaces[surfaceCount++];s->h=h;s->r=r;s->physics=MAX(0,(int)(INT_PTR)GetPropA(h,"WindowsManiaDummyPhysics")-1);
    s->l=wx(r.left);s->rgt=wx(r.right);s->t=wy(r.top);s->b=wy(r.bottom);s->taskbar=taskbar;windowMotionRead(s);
    return TRUE;
}
static HWND modal53Window;static int modal53Frame;static uint32 modal53Audio;
static void modal53Start(void){POINT pt={(mainMonitor.left+mainMonitor.right)/2,(mainMonitor.top+mainMonitor.bottom)/2};setMusic(1);modal53Window=spawnDummyTab(pt);modal53Frame=frames;modal53Audio=RSDK.GetChannelPos(0);PostMessageA(modal53Window,WM_SYSCOMMAND,SC_MOVE|2,0);}
static void modal53Report(void){PostMessageA(modal53Window,WM_CANCELMODE,0,0);PostMessageA(modal53Window,WM_KEYDOWN,VK_ESCAPE,0);PostMessageA(modal53Window,WM_CLOSE,0,0);char m[160];snprintf(m,sizeof(m),"MODAL53 framesAdvanced=%d audioAdvanced=%d ownThread=%d",frames-modal53Frame,RSDK.GetChannelPos(0)!=modal53Audio,GetWindowThreadProcessId(modal53Window,NULL)!=GetCurrentThreadId());logLine(m);}
static COLORREF dummyWindow55Pixel(HWND h,int x,int y,const char*file){
 RECT r;GetClientRect(h,&r);BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=r.right;info.bmiHeader.biHeight=-r.bottom;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;uint32*pixels=NULL;HDC dc=CreateCompatibleDC(NULL);HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0);HGDIOBJ old=SelectObject(dc,bitmap);SendMessageA(h,WM_PRINTCLIENT,(WPARAM)dc,PRF_CLIENT);COLORREF color=GetPixel(dc,x,y);
 if(file){BITMAPFILEHEADER header={0};header.bfType=0x4D42;header.bfOffBits=sizeof(header)+sizeof(BITMAPINFOHEADER);header.bfSize=header.bfOffBits+r.right*r.bottom*4;for(int n=0;n<r.right*r.bottom;n++)pixels[n]|=0xFF000000;FILE*f=fopen(file,"wb");if(f){fwrite(&header,sizeof(header),1,f);fwrite(&info.bmiHeader,sizeof(BITMAPINFOHEADER),1,f);fwrite(pixels,4,r.right*r.bottom,f);fclose(f);}}
 SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);return color;
}
static void dummyWindow55Fixture(void){
 POINT pt={mainMonitor.left+150,mainMonitor.top+150};HWND tabs[12];for(int n=0;n<12;n++){pt.x+=12;tabs[n]=spawnDummyTab(pt);}HWND h=tabs[0];SendMessageA(h,WM_APP+550,0,0);RECT wr,cr;GetWindowRect(h,&wr);GetClientRect(h,&cr);int noOldFrame=wr.right-wr.left==cr.right&&wr.bottom-wr.top==cr.bottom&&((GetWindowLongPtrA(h,GWL_STYLE)&WS_CAPTION)!=WS_CAPTION);char frameDimensions[130];snprintf(frameDimensions,sizeof(frameDimensions),"WINDOW56 geometry outer=%ld,%ld client=%ld,%ld caption=%d",wr.right-wr.left,wr.bottom-wr.top,cr.right,cr.bottom,(GetWindowLongPtrA(h,GWL_STYLE)&WS_CAPTION)==WS_CAPTION);logLine(frameDimensions);COLORREF light=dummyWindow55Pixel(h,50,60,"dummy-v55-light.bmp");SendMessageA(h,WM_APP+550,1,0);COLORREF dark=dummyWindow55Pixel(h,50,60,"dummy-v55-dark.bmp");int theme=light==RGB(239,239,239)&&dark==RGB(36,36,36);
 COLORREF original=dummyWindow55Pixel(h,20,16,NULL);int nativePaintSuppressed=1;for(int n=0;n<60;n++){SendMessageA(h,WM_NCACTIVATE,n&1,0);SendMessageA(h,0x00AE,0,0);SendMessageA(h,0x00AF,0,0);SetWindowTextA(h,"Sonic Windows Mania dummy tab repaint test");SendMessageA(h,WM_THEMECHANGED,0,0);nativePaintSuppressed&=dummyWindow55Pixel(h,20,16,NULL)==original;}BOOL ncEnabled=TRUE;HRESULT ncResult=DwmGetWindowAttribute(h,1,&ncEnabled,sizeof(ncEnabled));char captionReport[100];snprintf(captionReport,sizeof(captionReport),"WINDOW56 repaintStable=%d nativeRenderingDisabled=%d cycles=60",nativePaintSuppressed,SUCCEEDED(ncResult)&&!ncEnabled);logLine(captionReport);
 SendMessageA(h,WM_APP+551,0,0);int tint=original!=dummyWindow55Pixel(h,20,16,"dummy-v55-color.bmp");MINMAXINFO mm={0};SendMessageA(h,WM_GETMINMAXINFO,0,(LPARAM)&mm);int compact=mm.ptMinTrackSize.x<=192&&mm.ptMinTrackSize.y<=96;
 int count=0;for(int n=0;n<12;n++)count+=IsWindow(tabs[n])&&IsWindowVisible(tabs[n]);POINT drag={12,16};ClientToScreen(h,&drag);int hit=SendMessageA(h,WM_NCHITTEST,0,MAKELPARAM(drag.x,drag.y))==HTCAPTION;
 int taskbar=0,solid=solidWindow(tabs[11],&wr,&taskbar);int bw=dummyButtonWidth((void*)GetWindowLongPtrA(h,GWLP_USERDATA));LPARAM minPoint=MAKELPARAM(cr.right-5*bw/2,16),maxPoint=MAKELPARAM(cr.right-3*bw/2,16);SendMessageA(h,WM_LBUTTONDOWN,MK_LBUTTON,minPoint);SendMessageA(h,WM_LBUTTONUP,0,minPoint);int minimized=IsIconic(h)&&!solidWindow(h,&wr,&taskbar);SendMessageA(h,WM_SYSCOMMAND,SC_RESTORE,0);SendMessageA(h,WM_LBUTTONDOWN,MK_LBUTTON,maxPoint);SendMessageA(h,WM_LBUTTONUP,0,maxPoint);int maximized=IsZoomed(h);SendMessageA(h,WM_SYSCOMMAND,SC_RESTORE,0);
 GetClientRect(tabs[11],&cr);LPARAM closePoint=MAKELPARAM(cr.right-bw/2,16);SendMessageA(tabs[11],WM_LBUTTONDOWN,MK_LBUTTON,closePoint);SendMessageA(tabs[11],WM_LBUTTONUP,0,closePoint);int remain=0;for(int n=0;n<11;n++)remain+=IsWindow(tabs[n]);for(int n=0;n<12;n++)if(IsWindow(tabs[n]))SendMessageA(tabs[n],WM_CLOSE,0,0);int closed=1;for(int n=0;n<12;n++)closed&=!IsWindow(tabs[n]);char m[240];snprintf(m,sizeof(m),"WINDOW55 noOldFrame=%d theme=%d tint=%d compact=%d independent=%d othersRemain=%d captionDrag=%d solid=%d minimized=%d maximized=%d closed=%d",noOldFrame,theme,tint,compact,count,remain,hit,solid,minimized,maximized,closed);logLine(m);
}
static void window52Fixture(void){
 POINT pt={(mainMonitor.left+mainMonitor.right)/2,(mainMonitor.top+mainMonitor.bottom)/2};HWND h=spawnDummyTab(pt);RECT rect;int taskbar=0;SendMessageA(h,WM_NULL,0,0);int solid=h&&solidWindow(h,&rect,&taskbar);SetWindowPos(h,NULL,pt.x-150,pt.y-100,480,280,SWP_NOACTIVATE|SWP_NOZORDER);int resized=solidWindow(h,&rect,&taskbar);ShowWindow(h,SW_MINIMIZE);int minimized=!solidWindow(h,&rect,&taskbar);ShowWindow(h,SW_RESTORE);ShowWindow(h,SW_MAXIMIZE);int maximized=IsZoomed(h);ShowWindow(h,SW_RESTORE);SendMessageA(h,WM_CLOSE,0,0);int closed=!IsWindow(h);
 EntityPlayer*p=player();p->applyJumpCap=true;p->jumpAbilityState=1;p->onGround=false;p->state=Player_State_Air;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);throwCharacter(p,fixed(6),-fixed(12));Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)p;p->jumpHold=false;for(int n=0;n<3;n++)Player_HandleAirMovement();SceneInfo->entity=save;int thrown=p->velocity.y<-fixed(8)&&p->state==Player_State_Air&&!p->onGround&&!p->applyJumpCap;

 char m[180];snprintf(m,sizeof(m),"WINDOW52 solid=%d resized=%d minimizedExcluded=%d maximize=%d closed=%d throwAfterJump=%d",solid,resized,minimized,maximized,closed,thrown);logLine(m);snprintf(m,sizeof(m),"THROW53 vy=%d ground=%d cap=%d air=%d sample=%d,%d gravity=%d",p->velocity.y,p->onGround,p->applyJumpCap,p->state==Player_State_Air,tossX,tossY,p->gravityStrength);logLine(m);
}
typedef struct{HWND window;int bottom,floor,l,r;}DesktopBar;
static DesktopBar desktopBars[8];static int desktopBarCount;
static struct{uint16 classID;HWND bar;int baseY,lastShift;}barMounts[ENTITY_COUNT];
static int mountedAnchor(Entity*e){return Springboard&&e->classID==Springboard->classID?e->position.y+fixed(springboardBaseOffset()):HandLauncher&&e->classID==HandLauncher->classID?((EntityHandLauncher*)e)->startPos.y:e->position.y;}
static int floorItem(Entity*e){return (Springboard&&e->classID==Springboard->classID)||(Spring&&e->classID==Spring->classID)||(ItemBox&&e->classID==ItemBox->classID)||(Spikes&&e->classID==Spikes->classID)||(SpeedBooster&&e->classID==SpeedBooster->classID&&!e->rotation)||(HandLauncher&&e->classID==HandLauncher->classID&&!e->rotation)||(StarPost&&e->classID==StarPost->classID)||(Bridge&&e->classID==Bridge->classID);}
static void desktopObjectFeatures(void){
 for(int n=0;n<desktopBarCount;n++){DesktopBar*b=&desktopBars[n];b->floor=b->bottom;}
 for(int n=0;n<surfaceCount;n++){Surface*s=&surfaces[n];if(!s->taskbar||s->rgt-s->l<64)continue;int index=-1;for(int j=0;j<desktopBarCount;j++)if(desktopBars[j].window==s->h){index=j;break;}if(index<0&&desktopBarCount<8){index=desktopBarCount++;DesktopBar*b=&desktopBars[index];b->window=s->h;MONITORINFO mi={sizeof(mi)};if(s->h&&GetMonitorInfo(MonitorFromWindow(s->h,MONITOR_DEFAULTTONEAREST),&mi))b->bottom=wy(mi.rcMonitor.bottom);else b->bottom=worldH;}if(index>=0){DesktopBar*b=&desktopBars[index];b->floor=s->t;b->l=s->l;b->r=s->rgt;}}
 ULONGLONG featureNow=GetTickCount64();int liveObjects=0;for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);
  if(monitorCleanup(e,slot,featureNow))continue;
  if(e->classID)liveObjects++;
  if(enemyProjectile(e)){if(++projectileAge[slot]>=600||e->position.x<fixed(-96)||e->position.x>fixed(worldW+96)||e->position.y<fixed(-96)||e->position.y>fixed(worldH+96)){destroyEntity(e);projectileAge[slot]=0;}continue;}projectileAge[slot]=0;
  if(Animals&&e->classID==Animals->classID&&((EntityAnimals*)e)->behaviour==ANIMAL_BEHAVE_FREE){if(++freedAnimalAge[slot]>=600||e->position.x<fixed(-96)||e->position.x>fixed(worldW+96)||e->position.y>fixed(worldH+96))destroyEntity(e);continue;}freedAnimalAge[slot]=0;
  if(!e->classID||e->classID>=1024||!wrappedClasses[e->classID]){barMounts[slot].classID=0;continue;}
  if(slot==dragItemSlot){barMounts[slot].classID=0;continue;}
  if(objectWraps(e)){int span=fixed(worldW),x=HandLauncher&&e->classID==HandLauncher->classID?handGrip((EntityHandLauncher*)e).x:Platform&&e->classID==Platform->classID?((EntityPlatform*)e)->drawPos.x:e->position.x,oldX=x;while(x<0)x+=span;while(x>=span)x-=span;if(x!=oldX)translateItem(e,x-oldX,0);}
  if(!itemsFollowTaskbar||!windowCollision||!floorItem(e)){barMounts[slot].classID=0;continue;}
  int anchor=mountedAnchor(e);if(barMounts[slot].classID==e->classID){if(abs(anchor-(barMounts[slot].baseY+barMounts[slot].lastShift))>fixed(2))barMounts[slot].classID=0;else for(int n=0;n<desktopBarCount;n++){DesktopBar*b=&desktopBars[n];if(b->window==barMounts[slot].bar){int shift=fixed(b->floor-b->bottom);translateItem(e,0,shift-barMounts[slot].lastShift);barMounts[slot].lastShift=shift;break;}}}
  if(!barMounts[slot].classID){int x=e->position.x>>16,foot=itemBounds[slot].bottom;if(ItemBox&&e->classID==ItemBox->classID)foot=(e->position.y>>16)+16;if(HandLauncher&&e->classID==HandLauncher->classID)foot=(anchor>>16)+24;if(!itemDrawOrder[slot]&&!(HandLauncher&&e->classID==HandLauncher->classID))continue;
   for(int n=0;n<desktopBarCount;n++){DesktopBar*b=&desktopBars[n];if(x<b->l||x>=b->r)continue;int baseFloor=abs(foot-b->bottom)<=24?b->bottom:abs(foot-b->floor)<=8?b->floor:-1;if(baseFloor<0)continue;barMounts[slot].classID=e->classID;barMounts[slot].bar=b->window;barMounts[slot].baseY=anchor-fixed(baseFloor-b->bottom);barMounts[slot].lastShift=fixed(b->floor-b->bottom);translateItem(e,0,barMounts[slot].baseY+barMounts[slot].lastShift-anchor);break;}}
 }
 applySpawnRequests();randomItemSpawnsTick(liveObjects);
}

#include "DesktopBuilderWater.inc"
#include "DesktopLevelObjects.inc"
#include "DesktopCPZPresets.inc"
#include "DesktopStudiopolis.inc"
#include "DesktopTerrainNative.inc"
#include "DesktopCPZAdvanced.inc"
#include "DesktopStudiopolis2.inc"
#include "DesktopLegacyPlatforms.inc"
#include "DesktopNativePlatforms.inc"
#include "DesktopLayering.inc"

// Terrain has its own stable desktop surface. Moving sprite crop bounds cannot move it.
static void presentTerrain(const RECT *bounds,const uint16*source,int sourcePitch){
 int active=bounds->right>bounds->left&&bounds->bottom>bounds->top;
 static int lastOpacity=-1;static uint32 lastRevision;static uint32(*serial)(void);static int(*changes)(int*,int);static int bound;
 if(!bound){bound=1;HMODULE m=GetModuleHandle(NULL);serial=(void*)GetProcAddress(m,"Desktop_EditorRenderSerial");changes=(void*)GetProcAddress(m,"Desktop_EditorRenderChanges");}
 uint32 revision=serial?serial():editorRevision?editorRevision():0;int shapeChanged=memcmp(&terrainBounds,bounds,sizeof(RECT))!=0,opacityChanged=lastOpacity!=sceneOpacity;
 if(!shapeChanged&&!opacityChanged&&lastRevision==revision&&editorRevision)return;
 int dirty[256*4],dirtyCount=!shapeChanged&&!opacityChanged&&changes?changes(dirty,256):-1;
 lastRevision=revision;lastOpacity=sceneOpacity;terrainBounds=*bounds;
 if(dirtyCount>=0){for(int n=0;n<dirtyCount;n++){int*r=dirty+n*4;for(int y=MAX(0,r[1]);y<MIN(ScreenInfo->size.y,r[3]);y++)memcpy(terrainFrame+y*ScreenInfo->pitch+MAX(0,r[0]),source+y*sourcePitch+MAX(0,r[0]),MAX(0,MIN(ScreenInfo->size.x,r[2])-MAX(0,r[0]))*2);}}
 else for(int y=0;y<ScreenInfo->size.y;y++)memcpy(terrainFrame+y*ScreenInfo->pitch,source+y*sourcePitch,ScreenInfo->size.x*2);
 if(!active){if(terrainWindow)ShowWindow(terrainWindow,SW_HIDE);terrainVisible=0;return;}
 terrainVisible=1;terrainUpdates++;
 int left=CLAMP((int)floor(bounds->left*scaleX),0,physicalW-1),top=CLAMP((int)floor(bounds->top*scaleY),0,physicalH-1);
 int w=MAX(1,CLAMP((int)ceil(bounds->right*scaleX),left+1,physicalW)-left),h=MAX(1,CLAMP((int)ceil(bounds->bottom*scaleY),top+1,physicalH)-top);
 if(testMode){char line[180];snprintf(line,sizeof(line),"TERRAIN surface update=%d origin=%d,%d size=%d,%d dirty=%d",terrainUpdates,left,top,w,h,dirtyCount);logLine(line);if(!testNativePresentation)return;}
 if(!terrainWindow||!terrainPixels){terrainVisible=0;return;}
 RECT upload={w,h,0,0};int regions=dirtyCount>=0?dirtyCount:1;
 for(int n=0;n<regions;n++){int l=left,t=top,r=left+w,b=top+h;if(dirtyCount>=0){int*d=dirty+n*4;l=MAX(l,(int)floor(d[0]*scaleX));t=MAX(t,(int)floor(d[1]*scaleY));r=MIN(r,(int)ceil(d[2]*scaleX));b=MIN(b,(int)ceil(d[3]*scaleY));}if(l>=r||t>=b)continue;
  upload.left=MIN(upload.left,l-left);upload.top=MIN(upload.top,t-top);upload.right=MAX(upload.right,r-left);upload.bottom=MAX(upload.bottom,b-top);int lastY=-1;
  for(int y=t;y<b;y++){int sy=CLAMP((int)(y/scaleY),0,ScreenInfo->size.y-1);uint32*dst=terrainPixels+(y-top)*physicalW+l-left;if(sy==lastY){memcpy(dst,dst-physicalW,(r-l)*4);continue;}lastY=sy;for(int x=l;x<r;){int end=MIN(r,xSampleEnds[x]),index=sy*ScreenInfo->pitch+xSamples[x];uint32 c=colors565[terrainFrame[index]];do{*dst++=c;x++;}while(x<end);}}
 }
 if(upload.right<=upload.left||upload.bottom<=upload.top)return;
 POINT dst={originX+testDisplayOffsetX+left,originY+top},src={0,0};SIZE size={w,h};BLENDFUNCTION blend={AC_SRC_OVER,0,(BYTE)sceneOpacity,AC_SRC_ALPHA};
 UPDATELAYEREDWINDOWINFO update={sizeof(update)};update.pptDst=&dst;update.psize=&size;update.hdcSrc=terrainDC;update.pptSrc=&src;update.pblend=&blend;update.dwFlags=ULW_ALPHA;update.prcDirty=dirtyCount>=0?&upload:NULL;
 if(!UpdateLayeredWindowIndirect(terrainWindow,&update))UpdateLayeredWindow(terrainWindow,NULL,&dst,&size,terrainDC,&src,0,&blend,ULW_ALPHA);
 ShowWindow(terrainWindow,SW_SHOWNOACTIVATE);presentationOrderDirty=1;
}
static void markSpriteTiles(int l,int t,int r,int b){
 int cols=(physicalW+511)/512,rows=(physicalH+511)/512;if(cols*rows>128)return;
 l=CLAMP((int)floor(l*scaleX),0,physicalW);r=CLAMP((int)ceil(r*scaleX),0,physicalW);
 t=CLAMP((int)floor(t*scaleY),0,physicalH);b=CLAMP((int)ceil(b*scaleY),0,physicalH);if(l>=r||t>=b)return;
 for(int y=t/512;y<=(b-1)/512;y++)for(int x=l/512;x<=(r-1)/512;x++){
  int id=y*cols+x;RECT bounds={MAX(l,x*512),MAX(t,y*512),MIN(r,(x+1)*512),MIN(b,(y+1)*512)};
  if(!spriteTiles[id])spriteTileBounds[id]=bounds;
  else{RECT*old=&spriteTileBounds[id];old->left=MIN(old->left,bounds.left);old->top=MIN(old->top,bounds.top);old->right=MAX(old->right,bounds.right);old->bottom=MAX(old->bottom,bounds.bottom);}
  spriteTiles[id]=1;
 }
}
static void drawWoodrowTrees(void){
 static int(*render)(int,int,int,int,int*,uint32*,uint16*,int);if(!render)render=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_WoodrowTreeComposite");if(!render||!Woodrow)return;
 for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){EntityWoodrow*w=RSDK_GET_ENTITY(slot,Woodrow);if(w->classID!=Woodrow->classID||!w->desktopTree||(w->state==Woodrow_State_Bomb||w->state==Woodrow_State_DesktopBombFade)||!w->visible)continue;int r[4],alpha=w->state==Woodrow_State_DesktopFade?w->alpha:255;if(!render(w->startPos.x>>16,w->startPos.y>>16,(w->direction&FLIP_X)!=0,worldH,r,compositePixels,composite565,alpha))continue;if(alpha<255)hasCompositePixels=1;markSpriteTiles(r[0],r[1],r[2],r[3]);spriteBounds.left=MIN(spriteBounds.left,r[0]);spriteBounds.top=MIN(spriteBounds.top,r[1]);spriteBounds.right=MAX(spriteBounds.right,r[2]);spriteBounds.bottom=MAX(spriteBounds.bottom,r[3]);if(w->state!=Woodrow_State_DesktopFade)recordItemBounds((Entity*)w,r[0],r[1],r[2],r[3]);}
}
static int spriteProfileEnabled;static double spriteProfileMs[4],spriteProfileNativeMs,spriteProfileClassMs[256];static int spriteProfileNativeCalls;static int spriteProfileCalls;
static double profileBossDrawMs;static double profileTerrainMs,profileTerrainMax;static int profileTerrainCalls;
static void profiledOriginalDrawSprite(Animator*a,Vector2*p,bool32 relative){if(!spriteProfileEnabled){originalDrawSprite(a,p,relative);return;}LARGE_INTEGER b,e;QueryPerformanceCounter(&b);originalDrawSprite(a,p,relative);QueryPerformanceCounter(&e);spriteProfileNativeMs+=(e.QuadPart-b.QuadPart)*1000.0/perfFrequency.QuadPart;spriteProfileNativeCalls++;}
static void clearFrame(void)
{
    dummyBehindSnapshot();
    if(testMode&&dummy14NativePending){dummy14NativePending=0;dummy14NativeChecks();}
    performanceReportDrawBegin();
    
    // Only translucent sprite bounds can contain nonzero composite pixels.
    if(compositePixels&&hasCompositePixels){int l=CLAMP(spriteBounds.left,0,worldW),r=CLAMP(spriteBounds.right,0,worldW),t=CLAMP(spriteBounds.top,0,worldH),b=CLAMP(spriteBounds.bottom,0,worldH);for(int y=t;y<b;y++)memset(compositePixels+y*ScreenInfo->pitch+l,0,MAX(0,r-l)*4);}
    uint32 *buffer=(uint32*)ScreenInfo->frameBuffer;
    int count=ScreenInfo->pitch*ScreenInfo->size.y/2;
    for(int i=0;i<count;i++)buffer[i]=0xF81FF81F;
    memset(spriteTiles,0,sizeof(spriteTiles));
    hasCompositePixels=0;
    spriteBounds=(RECT){worldW,worldH,0,0};
    memset(itemDrawOrder,0,sizeof(itemDrawOrder));pickSerial=itemPickCount=0;
    if(lifecycleMode==1||lifecycleMode==3)return;
    if(DebugMode->debugActive&&!editorMode&&DebugMode->itemID>=0&&DebugMode->itemID<DebugMode->itemCount){DebugMode->itemTypeCount=randomVariantCount(DebugMode->itemID);DebugMode->itemType%=DebugMode->itemTypeCount;}
    if(meterSceneryRender&&boss.kind==14){int r[4];int alpha=boss.finish?MIN(255,boss.finish*255/24):255;meterSceneryRender(r,compositePixels,composite565,alpha);if(alpha<255)hasCompositePixels=1;if(r[2]>r[0]){spriteBounds=(RECT){r[0],r[1],r[2],r[3]};markSpriteTiles(r[0],r[1],r[2],r[3]);}}
    if(riderArenaRender){int r[4];static void(*fade)(int*,uint32*,uint16*,int);if(!fade)fade=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_RiderArenaComposite");int alpha=boss.kind==7?(boss.finish?MIN(255,boss.finish*255/24):MIN(255,boss.entryTicks*255/24)):255;if(fade){fade(r,compositePixels,composite565,alpha);if(alpha<255)hasCompositePixels=1;}else riderArenaRender(r);if(r[2]>r[0]){spriteBounds=(RECT){r[0],r[1],r[2],r[3]};markSpriteTiles(r[0],r[1],r[2],r[3]);}}
    if(editorRender){
        static uint32 cachedRevision;static int cached;
        int dedicated=terrainWindow&&terrainPixels&&terrainFrame&&(!testMode||testNativePresentation);
        uint32 revision=editorRevision?editorRevision():0;
        if(!dedicated||!editorRevision||!cached||cachedRevision!=revision||sceneOpacity<255){
            LARGE_INTEGER timingBegin,timingEnd;if(testMode||performanceReportActive)QueryPerformanceCounter(&timingBegin);int r[4],sourcePitch=ScreenInfo->pitch;const uint16*source=ScreenInfo->frameBuffer;static const uint16*(*detached)(int*,int*);if(!detached)detached=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorRenderDetached");int detachedFrame=dedicated&&detached;if(detachedFrame)source=detached(r,&sourcePitch);else editorRender(r);RECT bounds={r[0],r[1],r[2],r[3]};if(terrainFrame)presentTerrain(&bounds,source,sourcePitch);if(testMode||performanceReportActive){QueryPerformanceCounter(&timingEnd);double ms=(timingEnd.QuadPart-timingBegin.QuadPart)*1000.0/perfFrequency.QuadPart;profileTerrainMs+=ms;profileTerrainMax=MAX(profileTerrainMax,ms);profileTerrainCalls++;}
            cachedRevision=revision;cached=1;
            if(dedicated&&terrainVisible){if(!detachedFrame)for(int y=MAX(0,r[1]);y<MIN(worldH,r[3]);y++)for(int x=MAX(0,r[0]);x<MIN(worldW,r[2]);x++)ScreenInfo->frameBuffer[y*ScreenInfo->pitch+x]=0xF81F;}
            else if(r[2]>r[0])spriteBounds=bounds;
        }
    }
    editorSilhouettesVisible=terrainVisible&&editorSilhouetteBounds&&editorSilhouetteBounds(0,0,worldW,worldH);
    if(!nativeBossParentActive()&&bossArenaRender&&(boss.kind==15||((boss.kind==16||boss.kind==18||boss.kind==19||boss.kind==20||boss.kind==21||boss.kind==22||boss.kind>=25)&&boss.phase))){int r[4];int alpha=(boss.kind==16||boss.kind==18||boss.kind==19||boss.kind==20||boss.kind==21||boss.kind==22||boss.kind>=25)?(boss.finish?MIN(255,boss.finish*255/24):MIN(255,boss.entryTicks*255/24)):255;if(bossArenaComposite&&alpha<255){bossArenaComposite(r,compositePixels,composite565,alpha);hasCompositePixels=1;}else bossArenaRender(r);if(r[2]>r[0]){spriteBounds.left=MIN(spriteBounds.left,r[0]);spriteBounds.top=MIN(spriteBounds.top,r[1]);spriteBounds.right=MAX(spriteBounds.right,r[2]);spriteBounds.bottom=MAX(spriteBounds.bottom,r[3]);markSpriteTiles(r[0],r[1],r[2],r[3]);}}
    if(boss.kind==25&&boss.phase){void(*floorRender)(int,int,int*,uint32*,uint16*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_KingFloor");if(floorRender){int r[4],alpha=boss.finish?MIN(255,boss.finish*255/24):MIN(255,boss.entryTicks*255/24);floorRender(worldW,kingFloor,r,compositePixels,composite565,alpha);if(alpha<255)hasCompositePixels=1;if(r[2]>r[0]){markSpriteTiles(r[0],r[1],r[2],r[3]);spriteBounds.left=MIN(spriteBounds.left,r[0]);spriteBounds.right=MAX(spriteBounds.right,r[2]);spriteBounds.bottom=MAX(spriteBounds.bottom,r[3]);}}}
    if(gunnerRender&&gunnerSceneUsers){int r[4];gunnerRender(r,compositePixels);if(r[2]>r[0]){spriteBounds.left=MIN(spriteBounds.left,r[0]);spriteBounds.top=MIN(spriteBounds.top,r[1]);spriteBounds.right=MAX(spriteBounds.right,r[2]);spriteBounds.bottom=MAX(spriteBounds.bottom,r[3]);markSpriteTiles(r[0],r[1],r[2],r[3]);if(gunnerIntroTicks<45&&gunnerSceneRunning&&compositePixels){for(int y=MAX(0,r[1]);y<MIN(worldH,r[3]);y++)for(int x=MAX(0,r[0]);x<MIN(worldW,r[2]);x++){int n=y*ScreenInfo->pitch+x;if(compositePixels[n])composite565[n]=ScreenInfo->frameBuffer[n];}hasCompositePixels=1;}}}
    drawSPZPaths();drawWoodrowTrees();builderWaterDraw();
}
static uint32 compositePixel(int index,uint16 color){
    return compositePixels && compositePixels[index] && composite565[index]==color?compositePixels[index]:colors565[color];
}
static void builderWaterTintRect(int left,int top,int width,int height,int rgb,int owner){
 if(boss.kind||!compositePixels)return;int l=MAX(0,left),t=MAX(0,top),r=MIN(worldW,left+width),b=MIN(worldH,top+height),alpha=96;
 for(int y=t;y<b;y++)for(int x=l;x<r;x++){if(owner&&builderWaterOwnerAt&&builderWaterOwnerAt(x,y)!=owner)continue;if(!owner&&builderWaterOccluded&&builderWaterOccluded(x,y,65535))continue;int n=y*ScreenInfo->pitch+x;uint32 dst=compositePixel(n,ScreenInfo->frameBuffer[n]);int a=alpha+(dst>>24)*(255-alpha)/255,red=((rgb>>16)&255)*alpha/255+((dst>>16)&255)*(255-alpha)/255,green=((rgb>>8)&255)*alpha/255+((dst>>8)&255)*(255-alpha)/255,blue=(rgb&255)*alpha/255+(dst&255)*(255-alpha)/255;uint16 packed=(red>>3)<<11|(green>>2)<<5|(blue>>3);ScreenInfo->frameBuffer[n]=composite565[n]=packed;compositePixels[n]=((uint32)a<<24)|(red<<16)|(green<<8)|blue;}
 if(r>l&&b>t){hasCompositePixels=1;spriteBounds.left=MIN(spriteBounds.left,l);spriteBounds.top=MIN(spriteBounds.top,t);spriteBounds.right=MAX(spriteBounds.right,r);spriteBounds.bottom=MAX(spriteBounds.bottom,b);markSpriteTiles(l,t,r,b);}
}
static void builderWaterActTop(int left,int top,int owner){if(boss.kind||!builderWaterActSurface||!compositePixels)return;static uint32 pixels[128*8];static int tick=-1,valid;if(tick!=frames){tick=frames;valid=builderWaterActSurface(frames,pixels);}if(!valid)return;for(int y=0;y<8;y++)for(int x=0;x<128;x++){int px=left+x,py=top+y;if(px<0||py<0||px>=worldW||py>=worldH||!pixels[y*128+x])continue;if(owner&&builderWaterOwnerAt&&builderWaterOwnerAt(px,top)!=owner)continue;if(builderWaterOccluded&&builderWaterOccluded(px,py,owner?owner:65535))continue;uint32 c=pixels[y*128+x];uint16 packed=(((c>>19)&31)<<11)|(((c>>10)&63)<<5)|((c>>3)&31);int n=py*ScreenInfo->pitch+px;ScreenInfo->frameBuffer[n]=composite565[n]=packed;compositePixels[n]=c;}hasCompositePixels=1;markSpriteTiles(left,top,left+128,top+8);}
static void gunnerFlash(int alpha){
 if(alpha<=0||!compositePixels)return;int source=240*alpha/255;
 for(int y=0;y<worldH;y++)for(int x=0;x<worldW;x++){int n=y*ScreenInfo->pitch+x;uint32 dst=alpha<255?compositePixel(n,ScreenInfo->frameBuffer[n]):0;
  int r=source+((dst>>16)&255)*(255-alpha)/255,g=source+((dst>>8)&255)*(255-alpha)/255,b=source+(dst&255)*(255-alpha)/255,a=alpha+(dst>>24)*(255-alpha)/255;
  uint16 packed=((r>>3)<<11)|((g>>2)<<5)|(b>>3);ScreenInfo->frameBuffer[n]=packed;composite565[n]=packed;compositePixels[n]=((uint32)a<<24)|(r<<16)|(g<<8)|b;
 }hasCompositePixels=1;spriteBounds=(RECT){0,0,worldW,worldH};markSpriteTiles(0,0,worldW,worldH);
}
// FillScreen normally blends against the opaque game framebuffer. The desktop
// clear key is transparent, so it must never participate in those blends.
static void desktopFillScreen(uint32 color,int32 ar,int32 ag,int32 ab){
 if(!compositePixels)return;int alpha=CLAMP(MAX(ar,MAX(ag,ab)),0,255);if(!alpha)return;
 int l=0,t=0,r=worldW,b=worldH;if(bossWindowKind==boss.kind&&bossWindowKind){l=MAX(0,bossWindowRect.left);t=MAX(0,bossWindowRect.top);r=MIN(r,bossWindowRect.right);b=MIN(b,bossWindowRect.bottom);}
 int cr=(color>>16)&255,cg=(color>>8)&255,cb=color&255;
 int white=cr>=224&&cg>=224&&cb>=224;if(white)cr=cg=cb=255;
 int sr=cr*alpha/255,sg=cg*alpha/255,sb=cb*alpha/255;
 for(int y=t;y<b;y++)for(int x=l;x<r;x++){int n=y*ScreenInfo->pitch+x;uint16 before=ScreenInfo->frameBuffer[n];uint32 dst=before==0xF81F?0:compositePixel(n,before);int red=sr+((dst>>16)&255)*(255-alpha)/255,green=sg+((dst>>8)&255)*(255-alpha)/255,blue=sb+(dst&255)*(255-alpha)/255,a=alpha+(dst>>24)*(255-alpha)/255;uint16 c=(red>>3)<<11|(green>>2)<<5|(blue>>3);ScreenInfo->frameBuffer[n]=composite565[n]=c;compositePixels[n]=(uint32)a<<24|red<<16|green<<8|blue;}
 hasCompositePixels=1;markSpriteTiles(l,t,r,b);spriteBounds.left=MIN(spriteBounds.left,l);spriteBounds.top=MIN(spriteBounds.top,t);spriteBounds.right=MAX(spriteBounds.right,r);spriteBounds.bottom=MAX(spriteBounds.bottom,b);
}
// Preserve transparent desktop pixels while applying Mania's negative-color circles.
int Desktop_ERZCircle(int fx,int fy,int radius){
 if(!Desktop_ERZActive())return 0;if(radius<=0||!compositePixels)return 1;int cx=fx>>16,cy=fy>>16;
 int left=MAX(0,cx-radius),right=MIN(worldW,cx+radius+1),top=MAX(0,cy-radius),bottom=MIN(worldH,cy+radius+1);
 for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){int dx=x-cx,dy=y-cy;if(dx*dx+dy*dy>radius*radius)continue;int n=y*ScreenInfo->pitch+x;uint32 dst=compositePixel(n,ScreenInfo->frameBuffer[n]);int a=dst>>24;if(!a)continue;int r=MAX(0,a-((dst>>16)&255)),g=MAX(0,a-((dst>>8)&255)),b=MAX(0,a-(dst&255));uint16 p=((r>>3)<<11)|((g>>2)<<5)|(b>>3);compositePixels[n]=((uint32)a<<24)|(r<<16)|(g<<8)|b;composite565[n]=p;ScreenInfo->frameBuffer[n]=p;hasCompositePixels=1;}
 return 1;
}
// Native additive heat rectangles must blend against transparency, not the
// renderer's magenta clear color. The source hue comes from SPZ2's own palette.
static void weatherDrawRect(int32 x,int32 y,int32 width,int32 height,uint32 color,int32 alpha,int32 ink,bool32 screenRelative){
 if(!compositePixels||width<=0||height<=0||alpha<=0)return;
 if(!screenRelative){x-=ScreenInfo->position.x;y-=ScreenInfo->position.y;}
 int left=MAX(0,x),top=MAX(0,y),right=MIN(ScreenInfo->size.x,x+width),bottom=MIN(ScreenInfo->size.y,y+height);if(right<=left||bottom<=top)return;alpha=CLAMP(alpha,0,255);
 int sr=((color>>16)&255)*alpha/255,sg=((color>>8)&255)*alpha/255,sb=(color&255)*alpha/255,sa=MAX(sr,MAX(sg,sb));
 uint16 source565=((sr>>3)<<11)|((sg>>2)<<5)|(sb>>3);uint32 source=((uint32)sa<<24)|(sr<<16)|(sg<<8)|sb;
 for(int yy=top;yy<bottom;yy++)for(int xx=left;xx<right;xx++){int n=yy*ScreenInfo->pitch+xx;uint16 before=ScreenInfo->frameBuffer[n],packed=source565;uint32 result=source;
  if(before!=0xF81F||compositePixels[n]){uint32 dst=compositePixel(n,before);int r=MIN(255,((dst>>16)&255)+sr),g=MIN(255,((dst>>8)&255)+sg),b=MIN(255,(dst&255)+sb),a=MAX(dst>>24,MAX(r,MAX(g,b)));result=((uint32)a<<24)|(r<<16)|(g<<8)|b;packed=((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
  compositePixels[n]=result;composite565[n]=packed;ScreenInfo->frameBuffer[n]=packed;
 }
 hasCompositePixels=1;spriteBounds.left=MIN(spriteBounds.left,left);spriteBounds.top=MIN(spriteBounds.top,top);spriteBounds.right=MAX(spriteBounds.right,right);spriteBounds.bottom=MAX(spriteBounds.bottom,bottom);markSpriteTiles(left,top,right,bottom);
}
// Mania's additive white circles must blend with desktop transparency rather
// than the magenta framebuffer clear key, just like additive weather effects.
int Desktop_HotaruCircle(int fx,int fy,int radius,uint32 color,int alpha){
 if(!ready||boss.kind!=10)return 0;
 if(radius<=0||alpha<=0||!compositePixels)return 1;
 int cx=(fx>>16)-ScreenInfo->position.x,cy=(fy>>16)-ScreenInfo->position.y;
 int top=MAX(0,cy-radius),bottom=MIN(ScreenInfo->size.y,cy+radius+1);
 for(int y=top;y<bottom;y++){double dy=y-cy;int span=(int)sqrt((double)radius*radius-dy*dy);weatherDrawRect(cx-span,y,span*2+1,1,color,alpha,INK_ADD,true);}
 return 1;
}
void Desktop_DivePoolDraw(void){
 if(!compositePixels)return;
 int left=MAX(0,boss.kind==22?wx(mainMonitor.left):arenaLockLeft),right=MIN(worldW,boss.kind==22?wx(mainMonitor.right):arenaLockRight),top=MAX(0,diveWaterY),bottom=MIN(worldH,boss.kind==22?wy(mainMonitor.bottom):diveFloor);
 int opacity=boss.kind==22&&diveExit?MAX(0,96-diveExit*96/24):96;if(opacity<=0)return;for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
  int n=y*ScreenInfo->pitch+x;uint16 before=ScreenInfo->frameBuffer[n];uint32 dst=before==0xF81F?0:compositePixel(n,before);
  int r=24*opacity/255+((dst>>16)&255)*(255-opacity)/255,g=48*opacity/255+((dst>>8)&255)*(255-opacity)/255,b=160*opacity/255+(dst&255)*(255-opacity)/255,a=opacity+(dst>>24)*(255-opacity)/255;
  uint16 packed=((r>>3)<<11)|((g>>2)<<5)|(b>>3);ScreenInfo->frameBuffer[n]=composite565[n]=packed;compositePixels[n]=((uint32)a<<24)|(r<<16)|(g<<8)|b;
 }hasCompositePixels=1;spriteBounds.left=MIN(spriteBounds.left,left);spriteBounds.top=MIN(spriteBounds.top,top);spriteBounds.right=MAX(spriteBounds.right,right);spriteBounds.bottom=MAX(spriteBounds.bottom,bottom);markSpriteTiles(left,top,right,bottom);
}
int Desktop_ChemicalPoolDraw(EntityChemicalPool*p){
 if(desktopChemicalDraw(p))return 1;
 if(!ready||boss.kind!=15||!amoebaBossEntity((Entity*)p)||!compositePixels)return 0;
 int ox=(p->position.x>>16)-ScreenInfo->position.x,oy=ScreenInfo->position.y;
 int left=MAX(arenaLockLeft,MAX(0,ox-(p->updateRange.x>>16))),right=MIN(arenaLockRight,MIN(ScreenInfo->size.x,ox+(p->updateRange.x>>16)));
 int bottom=MIN(ScreenInfo->size.y,(p->position.y+p->updateRange.y)>>16),top=bottom;
 for(int x=left;x<right;x++){
  int local=x-ox+(p->updateRange.x>>16),segment=CLAMP(local/16,0,p->tileSizeX-1),fraction=local&15;
  Vector2*a=&p->vertices[segment*2],*b=&p->vertices[(segment+1)*2];
  int y0=(a[0].y+((b[0].y-a[0].y)*fraction/16))>>16;
  int y1=(a[1].y+((b[1].y-a[1].y)*fraction/16))>>16;
  y0-=oy;y1=MAX(y0+1,y1-oy);top=MIN(top,y0);
  for(int y=MAX(0,y0);y<bottom;y++){
   int blend=CLAMP((y-y0)*256/(y1-y0),0,256);uint32 c0=p->timer>=1?0xE0E0E0:p->surfaceColors[0],c1=p->timer>=1?0xE0E0E0:p->surfaceColors[2];
   int r=((((c0>>16)&255)*(256-blend)+((c1>>16)&255)*blend)>>8)*192/255;
   int g=((((c0>>8)&255)*(256-blend)+((c1>>8)&255)*blend)>>8)*192/255;
   int b0=(((c0&255)*(256-blend)+(c1&255)*blend)>>8)*192/255;
   int n=y*ScreenInfo->pitch+x;uint16 before=ScreenInfo->frameBuffer[n];uint32 dst=before==0xF81F?0:compositePixel(n,before);
   r+=((dst>>16)&255)*63/255;g+=((dst>>8)&255)*63/255;b0+=(dst&255)*63/255;int alpha=192+(dst>>24)*63/255;
   uint16 packed=((r>>3)<<11)|((g>>2)<<5)|(b0>>3);ScreenInfo->frameBuffer[n]=composite565[n]=packed;compositePixels[n]=((uint32)alpha<<24)|(r<<16)|(g<<8)|b0;
  }
 }
 hasCompositePixels=1;top=MAX(0,top);spriteBounds.left=MIN(spriteBounds.left,left);spriteBounds.top=MIN(spriteBounds.top,top);spriteBounds.right=MAX(spriteBounds.right,right);spriteBounds.bottom=MAX(spriteBounds.bottom,bottom);markSpriteTiles(left,top,right,bottom);return 1;
}
static int objects42Pending;static void objects42DrawChecks(void);
static void drawCompositedSpriteImpl(Animator*anim,Vector2*position,bool32 screenRelative)
{
    if(testMode&&objects42Pending){objects42Pending=0;objects42DrawChecks();return;}
    Entity*e=SceneInfo->entity;int ink=e?e->inkEffect:INK_NONE;
    EntityPlayer*terrainActor=e&&e->classID==Player->classID?(EntityPlayer*)e:e&&ImageTrail&&e->classID==ImageTrail->classID?((EntityImageTrail*)e)->player:NULL;
    int terrainMask=terrainVisible&&editorForegroundPixel&&terrainActor&&terrainActor->drawGroup==Zone->playerDrawGroup[0]&&!DebugMode->debugActive&&!nativeBossParentActive()&&!bossWindowOwn((Entity*)terrainActor);
    int waterMask=builderWaterNativeCount&&!boss.kind&&!screenRelative&&e&&e->classID!=DebugMode->classID;
    int chemicalMask=!screenRelative&&e&&ChemicalBall&&e->classID==ChemicalBall->classID&&cpzOwns(e);
    int shadowEligible=editorSilhouettesVisible&&!screenRelative&&e&&e->classID!=DebugMode->classID&&(terrainActor||e->drawGroup<=Zone->objectDrawGroup[1]);
    int translucent=shadowEligible || chemicalMask || builderWaterDrawing || waterMask || terrainMask || ink==INK_BLEND || ink==INK_ALPHA || ink==INK_ADD || ink==INK_SUB;
    if(!compositePixels || (!translucent && !hasCompositePixels) || !e || !anim || !anim->frames){profiledOriginalDrawSprite(anim,position,screenRelative);return;}
    const SpriteFrame*f=nativeSpriteFrame?nativeSpriteFrame(anim):NULL;
    if(!f || (!translucent && ink!=INK_NONE)){profiledOriginalDrawSprite(anim,position,screenRelative);return;}
    Vector2 pos=position?*position:e->position;int x=pos.x>>16,y=pos.y>>16;
    if(!screenRelative){x-=ScreenInfo->position.x;y-=ScreenInfo->position.y;}
    double sx=(e->drawFX&FX_SCALE)?e->scale.x/512.0:1,sy=(e->drawFX&FX_SCALE)?e->scale.y/512.0:1;
    int flip=(e->drawFX&FX_FLIP)?(e->direction&((e->drawFX&FX_ROTATE)?FLIP_X:FLIP_XY)):0;
    double angle=(e->drawFX&FX_ROTATE)?(e->rotation&511)*6.283185307179586/512.0:0,cs=cos(angle),sn=sin(angle),minX=1e9,minY=1e9,maxX=-1e9,maxY=-1e9;
    for(int n=0;n<4;n++){double px=f->pivotX+((n&1)?f->width:0),py=f->pivotY+((n&2)?f->height:0);if(flip&FLIP_X)px=-px;if(flip&FLIP_Y)py=-py;px*=sx;py*=sy;double tx=px*cs-py*sn,ty=px*sn+py*cs;minX=MIN(minX,tx);maxX=MAX(maxX,tx);minY=MIN(minY,ty);maxY=MAX(maxY,ty);}
    int l=MAX(0,x+(int)floor(minX)-3),t=MAX(0,y+(int)floor(minY)-3),r=MIN(ScreenInfo->size.x,x+(int)ceil(maxX)+3),b=MIN(ScreenInfo->size.y,y+(int)ceil(maxY)+3);
    int w=r-l,h=b-t,pitch=ScreenInfo->pitch;if(w<=0 || h<=0)return;
    int shadowMask=shadowEligible&&!nativeBossParentActive()&&!bossWindowOwn(e)&&editorSilhouettePixel&&editorSilhouetteBounds&&editorSilhouetteBounds(l,t,r,b);
    int waterStyles=waterMask?builderWaterStyles(l,t,r,b):0;waterMask=waterStyles!=0;
    if(chemicalMask)cpzChemicalMask(l,t,w,h);
    translucent=shadowMask||chemicalMask||builderWaterDrawing||waterMask||terrainMask||ink==INK_BLEND||ink==INK_ALPHA||ink==INK_ADD||ink==INK_SUB;
    if(!translucent){int overlaps=0;for(int yy=t;yy<b && !overlaps;yy++)for(int xx=l;xx<r;xx++)if(compositePixels[yy*pitch+xx]){overlaps=1;break;}
        if(!overlaps){profiledOriginalDrawSprite(anim,position,screenRelative);return;}
        static int(*fast)(const void*,const void*,int,uint32*,uint16*,const uint32*);static int bound;if(!bound){bound=1;if(!getenv("DESKTOP_MANIA_REFERENCE_SPRITES"))fast=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DrawOpaqueComposite");}if(fast&&fast(anim,position,screenRelative,compositePixels,composite565,colors565))return;}
    size_t count=(size_t)w*h;
    if(count>spriteScratchCapacity){
        uint16*before=malloc(count*2),*source=malloc(count*2);
        if(!before || !source){free(before);free(source);profiledOriginalDrawSprite(anim,position,screenRelative);return;}
        free(spriteBefore);free(spriteSource);spriteBefore=before;spriteSource=source;spriteScratchCapacity=count;
    }
    for(int yy=0;yy<h;yy++){uint16*row=&ScreenInfo->frameBuffer[(t+yy)*pitch+l];memcpy(&spriteBefore[yy*w],row,w*2);for(int xx=0;xx<w;xx++)row[xx]=0xF81F;}
    int originalInk=e->inkEffect,originalAlpha=e->alpha;e->inkEffect=INK_NONE;
    profiledOriginalDrawSprite(anim,position,screenRelative);e->inkEffect=originalInk;
    for(int yy=0;yy<h;yy++){uint16*row=&ScreenInfo->frameBuffer[(t+yy)*pitch+l];memcpy(&spriteSource[yy*w],row,w*2);memcpy(row,&spriteBefore[yy*w],w*2);}
    if(waterStyles&7){
        if(count*3>builderWaterWetCapacity){uint16*data=realloc(builderWaterWetSource,count*3*2);if(data){builderWaterWetSource=data;builderWaterWetCapacity=count*3;}else waterStyles&=8;}
        for(int style=0;style<3;style++)if((waterStyles&(1<<style))&&builderWaterPaletteBegin&&builderWaterPaletteEnd){
            for(int yy=t;yy<b;yy++)for(int xx=l;xx<r;xx++)ScreenInfo->frameBuffer[yy*pitch+xx]=0xF81F;
            int changed=builderWaterPaletteBegin(style);if(changed)builderWaterCharacterPalette(terrainActor,style);e->inkEffect=INK_NONE;profiledOriginalDrawSprite(anim,position,screenRelative);e->inkEffect=originalInk;if(changed)builderWaterPaletteEnd();
            for(int yy=0;yy<h;yy++){memcpy(builderWaterWetSource+style*count+yy*w,ScreenInfo->frameBuffer+(t+yy)*pitch+l,w*2);memcpy(ScreenInfo->frameBuffer+(t+yy)*pitch+l,spriteBefore+yy*w,w*2);}
        }
    }
    int alpha=ink==INK_BLEND?128:ink==INK_NONE?255:CLAMP(originalAlpha,0,255);
    if(!alpha)return;
    // Composite premultiplied RGBA against actual sprite pixels, never the magenta clear color.
    for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){
        int n=yy*w+xx,index=(t+yy)*pitch+l+xx;uint16 source=spriteSource[n];if(source==0xF81F||(chemicalMask&&cpzChemicalCover[n])||(terrainMask&&editorForegroundPixel(l+xx,t+yy))||(builderWaterDrawing&&builderWaterOccluded&&builderWaterOccluded(l+xx,t+yy,builderWaterSurfaceOwner?builderWaterSurfaceOwner:65535)))continue;
        if(waterMask&&builderWaterPoint){int water=builderWaterPoint(l+xx,t+yy);if(water>0&&water<=3&&(waterStyles&(1<<(water-1)))&&builderWaterWetSource){uint16 wet=builderWaterWetSource[(water-1)*count+n];if(wet!=0xF81F)source=wet;}else if(water<0)source=desktopWaterPoolColor(source,water);}
        if(shadowMask&&editorSilhouettePixel(l+xx,t+yy)){ScreenInfo->frameBuffer[index]=composite565[index]=0x100D;compositePixels[index]=0xFF000000|colors565[0x100D];hasCompositePixels=1;continue;} // Native post-object INK_UNMASKED, including additive details.
        uint32 src=colors565[source],dst=compositePixel(index,spriteBefore[n]);
        int da=dst>>24,dr=(dst>>16)&255,dg=(dst>>8)&255,db=dst&255;
        int sr=(src>>16)&255,sg=(src>>8)&255,sb=src&255,a,red,green,blue;
        if(ink==INK_SUB){if(!da)continue;red=MAX(0,dr-sr*alpha/255);green=MAX(0,dg-sg*alpha/255);blue=MAX(0,db-sb*alpha/255);a=da;}
        else if(ink==INK_ADD){red=MIN(255,dr+sr*alpha/255);green=MIN(255,dg+sg*alpha/255);blue=MIN(255,db+sb*alpha/255);a=MAX(da,MAX(red,MAX(green,blue)));}
        else{int inverse=255-alpha;a=alpha+da*inverse/255;red=sr*alpha/255+dr*inverse/255;green=sg*alpha/255+dg*inverse/255;blue=sb*alpha/255+db*inverse/255;}
        if(!a)continue;
        uint16 packed=((red>>3)<<11)|((green>>2)<<5)|(blue>>3);
        compositePixels[index]=((uint32)a<<24)|(red<<16)|(green<<8)|blue;composite565[index]=packed;
        ScreenInfo->frameBuffer[index]=packed;hasCompositePixels=1;
    }
}
static void drawCompositedSprite(Animator*anim,Vector2*position,bool32 screenRelative){int mask=dummyMaskBegin(anim,position,screenRelative);if(mask==2)return;Desktop_PhantomClip(1);Desktop_BossWindowClip(SceneInfo->entity,1);if(bossWindowOwn(SceneInfo->entity)&&bossWindowOpacity()==255)profiledOriginalDrawSprite(anim,position,screenRelative);else drawCompositedSpriteImpl(anim,position,screenRelative);Desktop_BossWindowClip(SceneInfo->entity,0);Desktop_PhantomClip(0);if(mask==1)dummyMaskRestore();}
static void markWrappedSprite(Animator*anim,Vector2*pos,Entity*e){const SpriteFrame*f=nativeSpriteFrame?nativeSpriteFrame(anim):NULL;if(!f)return;int x=(pos->x>>16)-ScreenInfo->position.x,y=(pos->y>>16)-ScreenInfo->position.y,r=MAX(abs(f->pivotX)+f->width,abs(f->pivotY)+f->height)+8;if(e->drawFX&FX_SCALE)r=(int)(r*(double)MAX(abs(e->scale.x),abs(e->scale.y))/512)+8;if(e->drawFX&FX_ROTATE)r*=2;if(x+r<0||x-r>=worldW||y+r<0||y-r>=worldH)return;markSpriteTiles(x-r,y-r,x+r,y+r);spriteBounds.left=MIN(spriteBounds.left,x-r);spriteBounds.right=MAX(spriteBounds.right,x+r);spriteBounds.top=MIN(spriteBounds.top,y-r);spriteBounds.bottom=MAX(spriteBounds.bottom,y+r);int before=itemPickCount;recordItemBounds(e,x-r,y-r,x+r,y+r);recordItemSprite(e,f,x,y,before);}
static void drawSprite(Animator *anim,Vector2 *position,bool32 screenRelative)
{
    LARGE_INTEGER sp[5];int mainPick=itemPickCount;if(spriteProfileEnabled)QueryPerformanceCounter(&sp[0]);
    stabilityCheck("sprite begin");
    if(drawingHUD){int scoped=beginSpritePalette&&beginSpritePalette(anim);profiledOriginalDrawSprite(anim,position,screenRelative);if(scoped)endSpritePalette();return;}
    if(anim && anim->frames){
        const SpriteFrame *f=nativeSpriteFrame?nativeSpriteFrame(anim):NULL;
        if(!f){spriteBounds=(RECT){0,0,worldW,worldH};profiledOriginalDrawSprite(anim,position,screenRelative);return;}
        Entity *e=SceneInfo->entity;Vector2 p=position?*position:e->position;
        int x=p.x>>16,y=p.y>>16;
        if(!screenRelative){x-=ScreenInfo->position.x;y-=ScreenInfo->position.y;}
        int radius=MAX(abs(f->pivotX)+f->width,abs(f->pivotY)+f->height)+8;
        int pickBefore=itemPickCount;int itemL=x+f->pivotX,itemT=y+f->pivotY;
        if((e->drawFX&FX_FLIP)&&(e->direction&FLIP_X))itemL=x-f->pivotX-f->width;
        if((e->drawFX&FX_FLIP)&&(e->direction&FLIP_Y))itemT=y-f->pivotY-f->height;
        if(e->drawFX&FX_SCALE)radius=(int)(radius*(double)MAX(abs(e->scale.x),abs(e->scale.y))/512.0)+8;
        if(e->drawFX&FX_ROTATE)radius*=2;
        if(e->drawFX&(FX_SCALE|FX_ROTATE))recordItemBounds(e,x-radius,y-radius,x+radius,y+radius);
        else recordItemBounds(e,itemL,itemT,itemL+f->width,itemT+f->height);
        recordItemSprite(e,f,x,y,pickBefore);
        spriteBounds.left=MIN(spriteBounds.left,x-radius);spriteBounds.right=MAX(spriteBounds.right,x+radius);
        spriteBounds.top=MIN(spriteBounds.top,y-radius);spriteBounds.bottom=MAX(spriteBounds.bottom,y+radius);markSpriteTiles(x-radius,y-radius,x+radius,y+radius);
    }
    Entity*e=SceneInfo->entity;
    if(spriteProfileEnabled)QueryPerformanceCounter(&sp[1]);
    EntityPlayer*paletteOwner=e&&e->classID==Player->classID?(EntityPlayer*)e:(e&&ImageTrail&&e->classID==ImageTrail->classID?((EntityImageTrail*)e)->player:NULL);
    if(paletteOwner)Desktop_BeginPlayerPalette(paletteOwner);
    int crossPalette=(e&&e->classID<1024&&badnikPaletteClass[e->classID])||lifeDrawing==2 || (!boss.kind&&editorIsDecoration(e)) || (!boss.kind&&builderWaterNativeCount&&e&&Water&&e->classID==Water->classID) || (e && ((Explosion&&e->classID==Explosion->classID) || (Debris&&e->classID==Debris->classID) || e->classID==Platform->classID || (Ring&&e->classID==Ring->classID) || (Spikes&&e->classID==Spikes->classID) || (Reagent&&e->classID==Reagent->classID&&cpzOwns(e)) || (ChemBubble&&e->classID==ChemBubble->classID&&desktopChemicalOwned(((EntityChemBubble*)e)->parent)) || (e->classID<256 && externalClass[e->classID])));
    if(e && e->classID==DebugMode->classID && DebugMode->itemID<DebugMode->itemCount){int id=DebugMode->classIDs[DebugMode->itemID];crossPalette=(id<1024&&badnikPaletteClass[id])||(editorMode&&editorCategory==4)||id==Platform->classID || (id<256 && externalClass[id]);}
    static int(*characterPalette)(const void*,int);if(!characterPalette)characterPalette=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BeginCharacterPalette");
    uint32 spiderBumperColour=boss.kind==19?RSDK.GetPaletteEntry(0,18):0;
    static int(*monitorPalette)(const void*,int);if(!monitorPalette)monitorPalette=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BeginMonitorPalette");
    int monitor=e&&ItemBox&&(e->classID==ItemBox->classID||(e->classID==DebugMode->classID&&DebugMode->itemID<DebugMode->itemCount&&DebugMode->classIDs[DebugMode->itemID]==ItemBox->classID));
    static int(*spz2Palette)(const void*,int);if(!spz2Palette)spz2Palette=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BeginStudiopolis2Palette");
    static int(*spzPalette)(const void*,int);if(!spzPalette)spzPalette=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BeginStudiopolisPalette");
    static int(*platformPalette)(const void*,const char*,int);if(!platformPalette)platformPalette=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BeginNativePlatformPalette");
    const char*platformFolder=nativePlatformFolderFor(e);
    int paletteChanged=paletteOwner&&characterPalette?characterPalette(anim,opponentPalette(paletteOwner->characterID)):monitor&&monitorPalette?monitorPalette(anim,Zone->timer):platformFolder&&platformPalette?platformPalette(anim,platformFolder,frames):spzPalette&&spzSpriteEntity(e)?(spzSpriteEntity(e)==2&&spz2Palette?spz2Palette(anim,frames):spzPalette(anim,frames)):crossPalette&&beginSpritePalette&&beginSpritePalette(anim);
    if(paletteChanged&&ChemicalBall&&e&&((e->classID==ChemicalBall->classID&&cpzOwns(e))||(!editorMode&&e->classID==DebugMode->classID&&DebugMode->itemID<DebugMode->itemCount&&DebugMode->classIDs[DebugMode->itemID]==ChemicalBall->classID))){static int(*chemicalPalette)(int);if(!chemicalPalette)chemicalPalette=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_ApplyChemicalBallPalette");if(chemicalPalette)chemicalPalette(e->classID==DebugMode->classID?0:Zone->timer);}
    if(paletteChanged&&boss.kind==19&&bossWindowOwn(e)&&!paletteOwner){static void(*nativeColours)(void);if(!nativeColours)nativeColours=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BossArenaSpriteColours");if(nativeColours)nativeColours();for(int bank=0;bank<8;bank++)RSDK.SetPaletteEntry(bank,18,spiderBumperColour);}
    if(paletteChanged&&paletteOwner&&paletteOwner->superState==SUPERSTATE_NONE&&!paletteOwner->isTransforming){const uint32*colors=opponentColors(paletteOwner->characterID);int index=opponentPalette(paletteOwner->characterID);for(int bank=0;bank<8;bank++)for(int c=0;c<PLAYER_PRIMARY_COLOR_COUNT;c++)RSDK.SetPaletteEntry(bank,index+c,colors[c]);}
    int savedInk=e?e->inkEffect:0,savedAlpha=e?e->alpha:0;int dropFade=e==(Entity*)player()&&lifeDropFade>0;
    int buddyFade=e&&e->classID==Player->classID&&((EntityPlayer*)e)->sidekick&&!Desktop_IsControlled((EntityPlayer*)e)&&buddyPhaseAlpha<255;
    int machineAlpha=erzPhaseAlpha(e);if(boss.kind==26&&crimsonEntity(e)&&boss.phase)machineAlpha=boss.finish?MIN(255,boss.finish*255/24):MIN(255,boss.entryTicks*255/24);if(boss.kind==22&&diveEntity(e)&&boss.phase)machineAlpha=boss.finish?MIN(255,boss.finish*255/24):MIN(255,boss.entryTicks*255/24);
    if(bossWindowOwn(e))machineAlpha=MIN(machineAlpha,bossWindowOpacity());
    if(boss.kind==7&&additionalBossEntity(e))machineAlpha=boss.finish?MIN(255,boss.finish*255/24):MIN(255,boss.entryTicks*255/24);
    if(boss.kind==25&&kingEntity(e))machineAlpha=boss.finish?MIN(255,boss.finish*255/24):MIN(255,boss.entryTicks*255/24);
    if(dropFade||buddyFade||machineAlpha<255){e->inkEffect=INK_ALPHA;e->alpha=MIN(savedInk==INK_ALPHA?savedAlpha:255,machineAlpha<255?machineAlpha:buddyFade?buddyPhaseAlpha:(lifeDropFade-1)*255/48);}
    static int(*divePalette)(int,int);if(!divePalette)divePalette=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_DivePalette");int wetScope=boss.kind==22&&boss.phase&&diveEntity(e)&&divePalette;if(wetScope)divePalette(1,diveWaterY-ScreenInfo->position.y);
    if(spriteProfileEnabled)QueryPerformanceCounter(&sp[2]);
    if(itemPickCount==mainPick+1&&e&&(e->inkEffect==INK_ALPHA||e->inkEffect==INK_ADD||e->inkEffect==INK_SUB)&&e->alpha<=0)itemPickRects[mainPick].classID=0;
    drawCompositedSprite(anim,position,screenRelative);if(spriteProfileEnabled)QueryPerformanceCounter(&sp[3]);if(wetScope)divePalette(0,0);
    if(e && ((wrapScreen&&e->classID==Player->classID&&!bossArenaLocked())||objectWraps(e)||(boss.kind==17&&gigaEntity(e)))){
        Vector2 pos=position?*position:e->position;int x=pos.x>>16;
        if(boss.kind==17&&gigaEntity(e)){pos.x+=fixed(worldW);markWrappedSprite(anim,&pos,e);drawCompositedSprite(anim,&pos,screenRelative);pos.x-=fixed(worldW*2);markWrappedSprite(anim,&pos,e);drawCompositedSprite(anim,&pos,screenRelative);}else if(x<64){pos.x+=fixed(worldW);markWrappedSprite(anim,&pos,e);drawCompositedSprite(anim,&pos,screenRelative);spriteBounds.right=worldW;}
        else if(x>worldW-64){pos.x-=fixed(worldW);markWrappedSprite(anim,&pos,e);drawCompositedSprite(anim,&pos,screenRelative);spriteBounds.left=0;}
    }
    if(dropFade||buddyFade||machineAlpha<255){e->inkEffect=savedInk;e->alpha=savedAlpha;}
    if(paletteChanged)endSpritePalette();
    if(paletteOwner)Desktop_EndPlayerPalette(paletteOwner);
    stabilityCheck("sprite end");
    if(spriteProfileEnabled){QueryPerformanceCounter(&sp[4]);spriteProfileCalls++;if(e&&e->classID<256)spriteProfileClassMs[e->classID]+=(sp[3].QuadPart-sp[2].QuadPart)*1000.0/perfFrequency.QuadPart;for(int n=0;n<4;n++)spriteProfileMs[n]+=(sp[n+1].QuadPart-sp[n].QuadPart)*1000.0/perfFrequency.QuadPart;}
}
static void hudElement(int frame,int x,int y)
{
    desktopHUD.hudElementsAnimator.frameID=frame;Vector2 pos={fixed(x),fixed(y+hudRow)};
    RSDK.DrawSprite(&desktopHUD.hudElementsAnimator,&pos,true);
}
static void hudNumber(int value,int digits,int x,int y)
{
    Vector2 pos={fixed(x),fixed(y+hudRow)};HUD_DrawNumbersBase10(&pos,value,digits);
}
static void presentHUD(void)
{
    if(!showStats || !hudPixels)return;
    if(autoActive()&&autoHudMode==2){hudShowAll(0);return;}
    EntityPlayer*roster[DESKTOP_ACTOR_COUNT];int rows=1;roster[0]=player();
    for(int slot=1;slot<DESKTOP_PARTY_COUNT;slot++){EntityPlayer*p=RSDK_GET_ENTITY(slot,Player);int n=opponentIndexFor(p);if(p->classID==Player->classID&&(Desktop_IsControlled(p)||autoOwned(p))&&(n<0||(!p->deathType&&!opponents[n].dying)))roster[rows++]=p;}
    if(autoActive()&&autoHudMode==1)rows=1;
    const int w=180,h=96*rows;int visiblePixelH=(int)(h*hudScale);int savedHudClip=ScreenInfo->clipBound_Y2;ScreenInfo->clipBound_Y2=MAX(savedHudClip,h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)ScreenInfo->frameBuffer[y*ScreenInfo->pitch+x]=0xF81F;
    Entity *saved=SceneInfo->entity;SceneInfo->entity=(Entity*)&desktopHUD;drawingHUD=1;
    for(int row=0;row<rows;row++){hudRow=row*96;EntityPlayer *p=roster[row];
    hudElement(0,10,8);hudNumber(p->score,0,147,22);
    hudElement(1,10,26);hudElement(12,102,24);
    Vector2 pos={fixed(147),fixed(40+hudRow)};
    HUD_DrawNumbersBase10(&pos,(int)(elapsedTicks%60)*100/60,2);pos.x-=fixed(9);
    HUD_DrawNumbersBase10(&pos,(int)(elapsedTicks/60)%60,2);pos.x-=fixed(9);
    int minutes=(int)(elapsedTicks/3600);
    HUD_DrawNumbersBase10(&pos,minutes,minutes<100?2:0);
    hudElement(p->rings?3:4,10,44);hudNumber(p->rings,0,147,58);
    desktopHUD.lifeIconAnimator.frameID=HUD_CharacterIndexFromID(p->characterID);
    // Mania's life sprite has a different pivot from its text. Align its visible bounds.
    const SpriteFrame *life=nativeSpriteFrame?nativeSpriteFrame(&desktopHUD.lifeIconAnimator):NULL;
    Vector2 icon={fixed(life?10-life->pivotX:18),fixed((life?66-life->pivotY:78)+hudRow)};
    RSDK.DrawSprite(&desktopHUD.lifeIconAnimator,&icon,true);
    desktopHUD.hudElementsAnimator.frameID=14;
    const SpriteFrame*mark=nativeSpriteFrame?nativeSpriteFrame(&desktopHUD.hudElementsAnimator):NULL;
    int lifeHeight=life?life->height:18;
    hudElement(14,mark?32-mark->pivotX:28,mark?66+(lifeHeight-mark->height)/2-mark->pivotY:78);
    if(row==0?!infiniteLives:Desktop_IsOpponent(p)&&!controlledOpponentCoop){
        int digits=1,value=p->lives;while(value>=10){digits++;value/=10;}
        desktopHUD.numbersAnimator.frameID=0;
        const SpriteFrame*number=nativeSpriteFrame?nativeSpriteFrame(&desktopHUD.numbersAnimator):NULL;
        hudNumber(p->lives,0,44+(digits-1)*8-(number?number->pivotX:0),number?66+(lifeHeight-number->height)/2-number->pivotY:85);
    }
    }hudRow=0;drawingHUD=0;SceneInfo->entity=saved;ScreenInfo->clipBound_Y2=savedHudClip;
    // The HUD uses nearest-neighbour scaling. Sample each source row once,
    // then copy repeated output rows rather than divide for every output pixel.
    static int samples[512],sampleWidth;static double sampleScale;
    if(sampleWidth!=hudPixelW||sampleScale!=hudScale){for(int x=0;x<hudPixelW;x++)samples[x]=MIN(w-1,(int)(x/hudScale));sampleWidth=hudPixelW;sampleScale=hudScale;}
    int lastHUDRow=-1;
    for(int y=0;y<visiblePixelH;y++){
        int sy=MIN(h-1,(int)(y/hudScale));uint32*dst=hudPixels+y*hudPixelW;
        if(sy==lastHUDRow){memcpy(dst,dst-hudPixelW,hudPixelW*4);continue;}lastHUDRow=sy;
        for(int x=0;x<hudPixelW;x++){uint32 c=colors565[ScreenInfo->frameBuffer[sy*ScreenInfo->pitch+samples[x]]];dst[x]=c?c:0x01000000;}
    }
    for(int row=0;row<rows;row++){if((!row&&!infiniteLives)||(row&&Desktop_IsOpponent(roster[row])&&!controlledOpponentCoop))continue;
        int size=(int)(24*hudScale),left=(int)(44*hudScale),top=(int)((62+row*96)*hudScale);
        for(int y=0;y<size;y++)for(int x=0;x<size;x++){
            uint32 color=infinityPixels[(y*32/size)*32+x*32/size];
            if(color>>24)hudPixels[(top+y)*hudPixelW+left+x]=color;
        }
    }
    if(!testMode){
        int used[DESKTOP_PARTY_COUNT]={0};
        for(int row=0;row<(hudSeparate?rows:1);row++){
            int slot=hudSeparate?RSDK.GetEntitySlot(roster[row]):0;if(slot<0||slot>=DESKTOP_PARTY_COUNT)continue;
            int height=hudSeparate?(int)(96*hudScale):visiblePixelH;POINT dst=hudPlacementPoint(slot,hudWorkArea(slot),hudPixelW,height),src={0,hudSeparate?(int)(row*96*hudScale):0};dst.x+=testDisplayOffsetX;SIZE size={hudPixelW,height};
            BLENDFUNCTION blend={AC_SRC_OVER,0,(BYTE)sceneOpacity,AC_SRC_ALPHA};UpdateLayeredWindow(hudPartyWindows[slot],NULL,&dst,&size,hudDC,&src,0,&blend,ULW_ALPHA);hudSetVisible(slot,1);used[slot]=1;
        }for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++)if(!used[slot])hudSetVisible(slot,0);
    }else if(testStage==0){
        BITMAPFILEHEADER f={0};BITMAPINFOHEADER b={0};f.bfType=0x4D42;f.bfOffBits=sizeof(f)+sizeof(b);f.bfSize=f.bfOffBits+hudPixelW*visiblePixelH*4;
        b.biSize=sizeof(b);b.biWidth=hudPixelW;b.biHeight=-visiblePixelH;b.biPlanes=1;b.biBitCount=32;
        FILE*out=fopen("test-hud.bmp","wb");if(out){fwrite(&f,sizeof(f),1,out);fwrite(&b,sizeof(b),1,out);fwrite(hudPixels,hudPixelW*visiblePixelH*4,1,out);fclose(out);}
    }
}
static LRESULT CALLBACK hudProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(hudPlacementMouse(h,msg))return 0;
    if(msg==WM_RBUTTONUP){menu();return 0;}
    if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP||msg==WM_MBUTTONDOWN||msg==WM_MBUTTONUP)return 0;
    return DefWindowProcA(h,msg,w,l);
}
static void initHUD(void)
{
    memset(&desktopHUD,0,sizeof(desktopHUD));desktopHUD.classID=HUD->classID;
    RSDK.SetSpriteAnimation(HUD->aniFrames,0,&desktopHUD.hudElementsAnimator,true,0);
    RSDK.SetSpriteAnimation(HUD->aniFrames,1,&desktopHUD.numbersAnimator,true,0);
    RSDK.SetSpriteAnimation(HUD->aniFrames,2,&desktopHUD.lifeIconAnimator,true,0);
    hudScale=MIN(2.25,MAX(0.5,(mainMonitor.bottom-mainMonitor.top-24)/(96.0*DESKTOP_PARTY_COUNT)));hudPixelW=(int)(180*hudScale);hudPixelH=(int)(96*DESKTOP_PARTY_COUNT*hudScale);
    if(testMode&&!testNativePresentation){hudPixels=calloc((size_t)hudPixelW*hudPixelH,4);return;}
    WNDCLASSA hudClass={0};hudClass.hInstance=GetModuleHandle(NULL);hudClass.lpfnWndProc=hudProc;hudClass.lpszClassName="DesktopManiaStats";RegisterClassA(&hudClass);
    for(int slot=0;slot<DESKTOP_PARTY_COUNT;slot++)hudPartyWindows[slot]=CreateWindowExA(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,"DesktopManiaStats","Sonic Windows Mania stats",WS_POPUP,0,0,hudPixelW,hudPixelH,NULL,NULL,GetModuleHandle(NULL),NULL);hudWindow=hudPartyWindows[0];
    hudDC=CreateCompatibleDC(NULL);BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=hudPixelW;bi.bmiHeader.biHeight=-hudPixelH;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    hudBitmap=CreateDIBSection(hudDC,&bi,DIB_RGB_COLORS,(void**)&hudPixels,NULL,0);SelectObject(hudDC,hudBitmap);
    hudShowAll(showStats);
}
#include "DesktopPresentation.inc"
static void woodrowRecordFrame(void){
 if(!testMode||woodrowRecordRemaining<=0)return;if(spzRecordMode&&spzPictureDelay>0){spzPictureDelay--;return;}char path[80];snprintf(path,sizeof(path),"woodrow-video-%04d.ppm",woodrowRecordIndex);FILE*f=fopen(path,"wb");if(f){int captureW=(debugPreviewCapture||spzRecordMode)?worldW:384,captureH=(debugPreviewCapture||spzRecordMode)?worldH:384;fprintf(f,"P6\n%d %d\n255\n",captureW,captureH);uint8 row[SCREEN_XMAX*3];for(int y=0;y<captureH;y++){int sy=y+((debugPreviewCapture||spzRecordMode)?0:216);for(int x=0;x<captureW;x++){int sx=x+((debugPreviewCapture||spzRecordMode)?0:108);uint32 c=sx<worldW&&sy<worldH?compositePixel(sy*ScreenInfo->pitch+sx,ScreenInfo->frameBuffer[sy*ScreenInfo->pitch+sx]):0;if(spzRecordMode&&terrainFrame&&terrainVisible&&sx>=terrainBounds.left&&sx<terrainBounds.right&&sy>=terrainBounds.top&&sy<terrainBounds.bottom){int index=sy*ScreenInfo->pitch+sx;uint16 tile=terrainFrame[index];if(tile!=0xF81F){uint32 bg=colors565[tile];int alpha=c>>24,r=MIN(255,((c>>16)&255)+((bg>>16)&255)*(255-alpha)/255),g=MIN(255,((c>>8)&255)+((bg>>8)&255)*(255-alpha)/255),b=MIN(255,(c&255)+(bg&255)*(255-alpha)/255);c=0xFF000000|(r<<16)|(g<<8)|b;}}int a=c>>24;row[x*3]=((c>>16)&255)+30*(255-a)/255;row[x*3+1]=((c>>8)&255)+34*(255-a)/255;row[x*3+2]=(c&255)+48*(255-a)/255;}fwrite(row,1,captureW*3,f);}fclose(f);}
 woodrowRecordIndex++;woodrowRecordRemaining--;if(spzRecordMode){if(!woodrowRecordRemaining){spzRecordMode=0;logLine("SPZ1 RECORD complete");}return;}if(debugPreviewCapture){debugPreviewCapture=0;return;}EntityPlayer*p=player();if(!(woodrowRecordIndex%30)){for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++){EntityWoodrow*w=RSDK_GET_ENTITY(n,Woodrow);if(w->classID==Woodrow->classID&&w->state!=Woodrow_State_Bomb){char msg[220];snprintf(msg,sizeof(msg),"WOODROW VIDEO frame=%d pos=%d,%d player=%d,%d range=%d delay=%d cooldown=%d,%d,%d idle=%d inactive=%d",woodrowRecordIndex,w->position.x>>16,w->position.y>>16,p->position.x>>16,p->position.y>>16,w->rangeMask,w->bombFallDelay,w->desktopBombDelay[0],w->desktopBombDelay[1],w->desktopBombDelay[2],w->state==Woodrow_State_Idle,Desktop_IsInactive(p));logLine(msg);break;}}}if(!p->deathType)p->position.x=fixed(woodrowRecordIndex>=90&&woodrowRecordIndex<500?259:worldW-40);if(!woodrowRecordRemaining)logLine("WOODROW RECORD complete");
}
static void presentFrame(void)
{
    
    if(!ready)return;
    if(presentationFPS==30 && (frames&1)){performanceReportEndFrame(0);return;}
    LARGE_INTEGER begin,end;QueryPerformanceCounter(&begin);
    LARGE_INTEGER bossBegin,bossEnd;int measureBoss=(testMode||performanceReportActive)&&nativeBossParentActive();if(measureBoss)QueryPerformanceCounter(&bossBegin);nativeBossDraw();if(measureBoss){QueryPerformanceCounter(&bossEnd);profileBossDrawMs+=(bossEnd.QuadPart-bossBegin.QuadPart)*1000.0/perfFrequency.QuadPart;}
    drawDebugCaption();editorDrawOverlayCaption();
    lifecycleDraw();
    if(erzEndingAlpha()>0)gunnerFlash(erzEndingAlpha());
    if(boss.kind==29&&laundroFlash>0)gunnerFlash(MIN(255,laundroFlash*255/12));
    if(boss.kind==23&&uberFlash>0)gunnerFlash(MIN(255,uberFlash*255/24));
    if(boss.kind==17&&gigaFlash>0)gunnerFlash(MIN(255,gigaFlash*255/32));
    if(boss.kind==13&&erzFlashFrames>0)gunnerFlash(CLAMP(erzFlashFrames*255/(boss.phase==3?8:24),0,255));
    int width=ScreenInfo->size.x,height=ScreenInfo->size.y;
    if(SpecialRing){foreach_active(SpecialRing,ring){
        if(ring->visible){int x=ring->position.x>>16,y=ring->position.y>>16;
            recordItemBounds((Entity*)ring,x-40,y-40,x+40,y+40);markSpriteTiles(x-48,y-48,x+48,y+48);
            spriteBounds.left=MIN(spriteBounds.left,x-48);spriteBounds.right=MAX(spriteBounds.right,x+48);
            spriteBounds.top=MIN(spriteBounds.top,y-48);spriteBounds.bottom=MAX(spriteBounds.bottom,y+48);}
    }}
    int left=CLAMP((int)floor(spriteBounds.left*scaleX),0,physicalW-1);
    int top=CLAMP((int)floor(spriteBounds.top*scaleY),0,physicalH-1);
    int cropW=MAX(1,CLAMP((int)ceil(spriteBounds.right*scaleX),left+1,physicalW)-left);
    int cropH=MAX(1,CLAMP((int)ceil(spriteBounds.bottom*scaleY),top+1,physicalH)-top);
    int tiled=(!testMode||testNativePresentation)&&(physicalW+511)/512*((physicalH+511)/512)<=128;
    if(tiled)presentSpriteTiles();
    if(!tiled||(testMode&&testStage==0)){
    int lastY=-1;
    for(int y=0;y<cropH;y++) {
        int sy=CLAMP((int)((top+y)/scaleY),0,height-1);
        if(sy==lastY){memcpy(&pixels[y*physicalW],&pixels[(y-1)*physicalW],cropW*4);continue;}
        lastY=sy;
        for(int x=0;x<cropW;) {
            int sx=xSamples[left+x],endX=MIN(cropW,xSampleEnds[left+x]-left);
            int index=sy*ScreenInfo->pitch+sx;
            uint32 color=compositePixel(index,ScreenInfo->frameBuffer[index]);
            do{pixels[y*physicalW+x++]=color;}while(x<endX);
        }
    }
    }
    POINT pt={originX+testDisplayOffsetX+left,originY+top},src={0,0};SIZE size={cropW,cropH};BLENDFUNCTION blend={AC_SRC_OVER,0,(BYTE)sceneOpacity,AC_SRC_ALPHA};
    if(tiled){}
    else if(testMode&&!testNativePresentation) { /* Framebuffer capture below verifies rendering without a desktop. */ }
    else if(UpdateLayeredWindow(overlay,NULL,&pt,&size,memoryDC,&src,0,&blend,ULW_ALPHA))presented++;
    else if(presented==0){char text[100];snprintf(text,sizeof(text),"UpdateLayeredWindow error=%lu",GetLastError());logLine(text);}
    woodrowRecordFrame();
    if(!lifecycleMode||lifecycleMode==2)presentHUD();
    updatePresentationOrder();
    if(testMode && frames>30 && testStage==0){
        BITMAPFILEHEADER fh={0};BITMAPINFOHEADER bh={0};
        fh.bfType=0x4D42;fh.bfOffBits=sizeof(fh)+sizeof(bh);fh.bfSize=fh.bfOffBits+cropW*cropH*4;
        bh.biSize=sizeof(bh);bh.biWidth=cropW;bh.biHeight=-cropH;bh.biPlanes=1;bh.biBitCount=32;
        FILE*f=fopen("test-overlay.bmp","wb");if(f){fwrite(&fh,sizeof(fh),1,f);fwrite(&bh,sizeof(bh),1,f);for(int y=0;y<cropH;y++)fwrite(&pixels[y*physicalW],cropW*4,1,f);fclose(f);}testStage=1;
    }
    QueryPerformanceCounter(&end);
    double elapsed=(end.QuadPart-begin.QuadPart)*1000.0/perfFrequency.QuadPart;
    performanceReportEndFrame(elapsed);
    presentTotalMs+=elapsed;presentMaxMs=MAX(presentMaxMs,elapsed);
    if(++perfFrames==300){
        char text[200];double seconds=(end.QuadPart-perfStart.QuadPart)/(double)perfFrequency.QuadPart;
        snprintf(text,sizeof(text),"PERF fps=%.2f presentAvgMs=%.3f presentMaxMs=%.3f crop=%dx%d scale=%.4f,%.4f",perfFrames/seconds,presentTotalMs/perfFrames,presentMaxMs,cropW,cropH,scaleX,scaleY);logLine(text);
        perfFrames=0;perfStart=end;presentTotalMs=presentMaxMs=0;
    }
}
#include "DesktopPerformanceReport.inc"
#include "DesktopPerformance91.inc"
static void init(void)
{
    HANDLE retained=OpenEventA(EVENT_MODIFY_STATE,FALSE,"Local\\WindowsManiaRetainedBackground");if(retained){SetEvent(retained);CloseHandle(retained);}
    trace=fopen("desktop-trace.log","w");logLine("INIT Sonic Windows Mania native game integration");
    effectsToggle=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetEffectsEnabled");soundToggle=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetSoundEnabled");audioPeak=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_AudioPeak");
    testMode=getenv("DESKTOP_MANIA_TEST")!=NULL;testNativePresentation=testMode&&getenv("DESKTOP_MANIA_NATIVE_PRESENTATION")!=NULL;
    GetFullPathNameA("DesktopSettings.ini",MAX_PATH,settingsFile,NULL);
    if(!testMode){
        bindingLoadFrom(settingsFile);autoLoadSettings();multipleBosses=GetPrivateProfileIntA("Desktop","MultipleBosses",0,settingsFile)!=0;bossMusicEnabled=GetPrivateProfileIntA("Desktop","BossMusic",1,settingsFile);bossRush=GetPrivateProfileIntA("Desktop","BossRush",0,settingsFile);autoRunMode=CLAMP(GetPrivateProfileIntA("Desktop","AutoRun",0,settingsFile),0,3);wrapObjects=GetPrivateProfileIntA("Desktop","WrapObjects",1,settingsFile);loadSpawnOptions();
        effectsEnabled=GetPrivateProfileIntA("Desktop","SoundEffects",1,settingsFile);soundEnabled=GetPrivateProfileIntA("Desktop","Sound",1,settingsFile);
        musicEnabled=GetPrivateProfileIntA("Desktop","Music",0,settingsFile);
        infiniteLives=GetPrivateProfileIntA("Desktop","InfiniteLives",1,settingsFile);
        wrapScreen=GetPrivateProfileIntA("Desktop","WrapScreen",1,settingsFile);
        showStats=GetPrivateProfileIntA("Desktop","ShowStats",1,settingsFile);hudPlacementLoad();keepBossesAfterDeath=GetPrivateProfileIntA("Desktop","KeepBossesAfterDeath",0,settingsFile)!=0;
        controls=GetPrivateProfileIntA("Desktop","KeyboardControl",1,settingsFile);playerOneControllerEnabled=GetPrivateProfileIntA("Desktop","Player1Controller",0,settingsFile)!=0;
        focusOnClick=GetPrivateProfileIntA("Desktop","ClickToFocus",1,settingsFile);
        editorWaterSnap=GetPrivateProfileIntA("Desktop","SnapWaterRegions",1,settingsFile);behindFocusedWindow=GetPrivateProfileIntA("Desktop","BehindFocusedWindow",0,settingsFile);windowCollision=GetPrivateProfileIntA("Desktop","WindowsSolid",1,settingsFile);itemsFollowTaskbar=GetPrivateProfileIntA("Desktop","ItemsFollowTaskbar",0,settingsFile);
        pushWindows=GetPrivateProfileIntA("Desktop","PushWindows",1,settingsFile);draggedWindowsPushPlayers=GetPrivateProfileIntA("Desktop","DraggedWindowsPushPlayers",1,settingsFile)!=0;
        knucklesClimb=GetPrivateProfileIntA("Desktop","KnucklesClimb",1,settingsFile);
        knucklesEdgeClimb=GetPrivateProfileIntA("Desktop","KnucklesScreenEdges",0,settingsFile);
        musicRotationMode=CLAMP(GetPrivateProfileIntA("Desktop","MusicRotation",0,settingsFile),0,2);musicRotationMinutes=GetPrivateProfileIntA("Desktop","MusicRotationMinutes",5,settingsFile)==10?10:5;
        selectedTrack=CLAMP(GetPrivateProfileIntA("Desktop","MusicTrack",0,settingsFile),0,TRACK_COUNT-1);
        opponentDeathBehavior=CLAMP(GetPrivateProfileIntA("Desktop","OpponentDeathBehavior",0,settingsFile),0,2);controlledOpponentCoop=GetPrivateProfileIntA("Desktop","ControlledOpponentCoop",0,settingsFile);controlledOpponentMonitors=GetPrivateProfileIntA("Desktop","ControlledOpponentMonitors",1,settingsFile);controlledOpponentRespawn=GetPrivateProfileIntA("Desktop","ControlledOpponentRespawn",1,settingsFile);superMusicEnabled=GetPrivateProfileIntA("Desktop","SuperMusic",0,settingsFile);superFlight=GetPrivateProfileIntA("Desktop","SuperFlight",0,settingsFile);buddyControllerEnabled=GetPrivateProfileIntA("Desktop","BuddyController",0,settingsFile);snapRamps=GetPrivateProfileIntA("Desktop","SnapRamps",1,settingsFile);editorWholeSection=GetPrivateProfileIntA("Desktop","EditorWholeSection",0,settingsFile);
        hostileCPU=0; // Opponents are placed enemies, never restored as a buddy preference.
        superForms=GetPrivateProfileIntA("Desktop","SuperForms",1,settingsFile);
        dropDash=GetPrivateProfileIntA("Desktop","DropDash",1,settingsFile);
        instaShield=GetPrivateProfileIntA("Desktop","InstaShield",0,settingsFile);
        peelout=GetPrivateProfileIntA("Desktop","Peelout",0,settingsFile);
    }
    spriteProfileEnabled=getenv("DESKTOP_MANIA_PROFILE")!=NULL;
    SetProcessDPIAware();
    originX=GetSystemMetrics(SM_XVIRTUALSCREEN);originY=GetSystemMetrics(SM_YVIRTUALSCREEN);
    physicalW=GetSystemMetrics(SM_CXVIRTUALSCREEN);physicalH=GetSystemMetrics(SM_CYVIRTUALSCREEN);testDisplayOffsetX=testMode&&testNativePresentation?physicalW+2048:0;
    if(testMode){int tw,th;const char*size=getenv("DESKTOP_MANIA_TEST_SIZE");if(size&&sscanf(size,"%dx%d",&tw,&th)==2&&tw>=320&&tw<=3200&&th>=240&&th<=1200){physicalW=tw;physicalH=th;}}
    displayInitialize();testDisplayOffsetX=testMode&&testNativePresentation?physicalW+2048:0;
    void(*backgroundBounds)(int,int,int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceBounds");if(backgroundBounds)backgroundBounds(originX,originY,physicalW,physicalH);
    xSamples=malloc(physicalW*sizeof(int));xSampleEnds=malloc(physicalW*sizeof(int));for(int x=0;x<physicalW;x++)xSamples[x]=CLAMP((int)(x/scaleX),0,worldW-1);for(int x=physicalW-1;x>=0;x--)xSampleEnds[x]=x+1<physicalW&&xSamples[x]==xSamples[x+1]?xSampleEnds[x+1]:x+1;
    for(unsigned c=0;c<65536;c++){unsigned r=(c>>11)&31,g=(c>>5)&63,b=c&31;colors565[c]=c==0xF81F?0:0xFF000000|((r*255/31)<<16)|((g*255/63)<<8)|(b*255/31);}
    RSDK.SetScreenSize(0,worldW,worldH);
    terrainFrame=calloc((size_t)ScreenInfo->pitch*worldH,2);
    compositePixels=calloc((size_t)ScreenInfo->pitch*worldH,4);composite565=calloc((size_t)ScreenInfo->pitch*worldH,2);
    QueryPerformanceFrequency(&perfFrequency);QueryPerformanceCounter(&perfStart);
    presentationFPS=RSDK.GetVideoSetting(VIDEOSETTING_REFRESHRATE)==30?30:60;
    if(testMode&&!testNativePresentation){
        pixels=calloc((size_t)physicalW*physicalH,4);
        goto prepareGame;
    }
    WNDCLASSA wc={0};wc.lpfnWndProc=wndproc;wc.hInstance=GetModuleHandle(NULL);wc.lpszClassName="DesktopManiaOverlay";
    wc.hIcon=LoadIconA(GetModuleHandle(NULL),MAKEINTRESOURCEA(101));wc.hCursor=LoadCursor(NULL,IDC_HAND);RegisterClassA(&wc);
    overlay=CreateWindowExA(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|(focusOnClick?0:WS_EX_NOACTIVATE),wc.lpszClassName,"Sonic Windows Mania",WS_POPUP,
                           originX+testDisplayOffsetX,originY,physicalW,physicalH,NULL,NULL,wc.hInstance,NULL);
    if(!overlay){logLine("FAILED CreateWindowEx");quitNow();return;}

    memoryDC=CreateCompatibleDC(NULL);BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=physicalW;bi.bmiHeader.biHeight=-physicalH;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    dib=CreateDIBSection(memoryDC,&bi,DIB_RGB_COLORS,(void**)&pixels,NULL,0);oldBitmap=SelectObject(memoryDC,dib);
    if(!pixels){logLine("FAILED CreateDIBSection");DestroyWindow(overlay);overlay=NULL;quitNow();return;}
    terrainWindow=CreateWindowExA(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|(focusOnClick?0:WS_EX_NOACTIVATE),wc.lpszClassName,"Sonic Windows Mania terrain",WS_POPUP,0,0,1,1,NULL,NULL,GetModuleHandle(NULL),NULL);
    terrainDC=CreateCompatibleDC(NULL);terrainDIB=CreateDIBSection(terrainDC,&bi,DIB_RGB_COLORS,(void**)&terrainPixels,NULL,0);SelectObject(terrainDC,terrainDIB);
    ShowWindow(overlay,SW_SHOWNOACTIVATE);
    EnumWindows(findEngine,0);if(engineWindow)ShowWindow(engineWindow,SW_HIDE);
    tray.cbSize=sizeof(tray);tray.hWnd=overlay;tray.uID=1;tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
    tray.uCallbackMessage=WM_APP+1;tray.hIcon=LoadIconA(GetModuleHandle(NULL),MAKEINTRESOURCEA(101));if(!tray.hIcon)tray.hIcon=LoadIcon(NULL,IDI_APPLICATION);
    strcpy(tray.szTip,"Sonic Windows Mania - right-click for controls; F8 toggles keyboard");Shell_NotifyIconA(NIM_ADD,&tray);
    RegisterHotKey(overlay,1,MOD_NOREPEAT,VK_F8);RegisterHotKey(overlay,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F12);
prepareGame:
    Player->playerCount=DESKTOP_ACTOR_COUNT;editorInit();
    for(int s=0;s<ENTITY_COUNT;s++) {
        Entity *e=RSDK_GET_ENTITY_GEN(s);
        if(!e->classID || s==SLOT_PLAYER1 || s==SLOT_ZONE)continue;
        if(e->classID==Shield->classID || e->classID==ImageTrail->classID || e->classID==Music->classID)continue;
        destroyEntity(e);
    }
    for(int i=0;i<LAYER_COUNT;i++){TileLayer *l=RSDK.GetTileLayer(i);if(l){l->type=0;for(int s=0;s<4;s++)l->drawGroup[s]=255;
        if(l->layout)for(int t=0;t<l->width*l->height;t++)l->layout[t]=0xFFFF;}}
    Zone->active=ACTIVE_ALWAYS;
    Zone->collisionLayers=Zone->moveLayerMask=0;Player->playerCount=DESKTOP_ACTOR_COUNT;SceneInfo->timeEnabled=false;SceneInfo->debugMode=true;
    desktopCamera.x=fixed(worldW/2);desktopCamera.y=fixed(worldH/2);
    RSDK.ClearCameras();RSDK.AddCamera(&desktopCamera,fixed(worldW/2),fixed(worldH/2),true);
    // Level exits and the tile collision visualizer need a stage, and do not belong
    // in the desktop sandbox. Keep Mania's actual spawn callbacks for playable objects.
    int count=0;
    for(int i=0;i<DebugMode->itemCount;i++){
        int id=DebugMode->classIDs[i];
        if((SignPost&&id==SignPost->classID)||(SpecialRing&&id==SpecialRing->classID)||(COverlay&&id==COverlay->classID))continue;
        DebugMode->classIDs[count]=id;DebugMode->draw[count]=DebugMode->draw[i];DebugMode->spawn[count]=DebugMode->spawn[i];count++;
    }
    DebugMode->itemCount=count;DebugMode->itemID=DebugMode->itemType=0;
    for(int i=0;i<DebugMode->itemCount;i++)if(ItemBox&&DebugMode->classIDs[i]==ItemBox->classID)DebugMode->draw[i]=monitorPreview;
    if(Spring)DebugMode_AddObject(Spring->classID,springPreview,springSpawn);
    if(Spikes)DebugMode_AddObject(Spikes->classID,spikesPreview,spikesSpawn);
    nativeSpriteFrame=(const SpriteFrame*(*)(const void*))GetProcAddress(GetModuleHandle(NULL),"Desktop_GetSpriteFrame");
    attachObject=(int(*)(const char*,const char*))GetProcAddress(GetModuleHandle(NULL),"Desktop_AttachObject");
    beginSpritePalette=(int(*)(const void*))GetProcAddress(GetModuleHandle(NULL),"Desktop_BeginSpritePalette");
    endSpritePalette=(void(*)(void))GetProcAddress(GetModuleHandle(NULL),"Desktop_EndSpritePalette");
    if(Platform)loadPlatformStyles();
    if(SpecialRing)DebugMode_AddObject(SpecialRing->classID,bigRingPreview,bigRingSpawn);
    loadExtraItems();nativePlatformsRegister();auditItemSounds();bindBadnikPalettes();
    globals->medalMods|=MEDAL_DEBUGMODE|MEDAL_NOTIMEOVER;globals->playerID=ID_SONIC;
    applyAbilities();
    RSDK.SetDrawGroupProperties(0,false,clearFrame);RSDK.SetDrawGroupProperties(15,false,presentFrame);
    originalDrawSprite=RSDK.DrawSprite;RSDK.DrawSprite=drawSprite;RSDK.FillScreen=desktopFillScreen;
    nativeSpriteFrame=(const SpriteFrame*(*)(const void*))GetProcAddress(GetModuleHandle(NULL),"Desktop_GetSpriteFrame");
    for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]<1024)wrappedClasses[DebugMode->classIDs[n]]=1;if(ChemicalPool&&ChemicalPool->classID<1024)wrappedClasses[ChemicalPool->classID]=1;if(Bridge&&Bridge->classID<1024)wrappedClasses[Bridge->classID]=1;if(Decoration&&Decoration->classID<1024)wrappedClasses[Decoration->classID]=1;
    originalTileCollision=RSDK.ObjectTileCollision;originalTileGrip=RSDK.ObjectTileGrip;
    RSDK.ObjectTileCollision=tileCollision;RSDK.ObjectTileGrip=tileGrip;
    globals->superMusicEnabled=superMusicEnabled;ready=1;
    if(!testMode){int character=GetPrivateProfileIntA("Desktop","Character",ID_SONIC,settingsFile);if(character==ID_SONIC||character==ID_TAILS||character==ID_KNUCKLES||character==ID_MIGHTY||character==ID_RAY)Player_ChangeCharacter(player(),character);}
    dummySetTopmost(GetPrivateProfileIntA("Desktop","DummyTabsOnTop",0,settingsFile),0);
    resetPlayer();initHUD();setSound(soundEnabled);setEffects(effectsEnabled);masterVolumeApply(GetPrivateProfileIntA("Desktop","MasterVolume",100,settingsFile),0);
    exitWithBuddy=GetPrivateProfileIntA("Desktop","ExitWithBuddy",1,settingsFile);introAudioEnabled=GetPrivateProfileIntA("Desktop","IntroAudio",1,settingsFile);exitAudioEnabled=GetPrivateProfileIntA("Desktop","ExitAudio",1,settingsFile);
    dummyMediaGlobalSound(soundEnabled);
    startupAnimation=testMode&&!getenv("DESKTOP_MANIA_STARTUP_TEST")?2:CLAMP(GetPrivateProfileIntA("Desktop","StartupAnimation",0,settingsFile),0,2);
    if(!lifecycleBeginIntro(startupAnimation))setMusic(musicEnabled);backgroundInitialize();
    if(!testMode){int savedBuddy=GetPrivateProfileIntA("Desktop","Buddy",0,settingsFile);
        if(savedBuddy==ID_SONIC||savedBuddy==ID_TAILS||savedBuddy==ID_KNUCKLES||savedBuddy==ID_MIGHTY||savedBuddy==ID_RAY)setBuddy(savedBuddy);}
    if(!testMode)PostMessageA(overlay,WM_APP+579,0,0);
    char text[200];snprintf(text,sizeof(text),"READY physical=%dx%d world=%dx%d debugItems=%d playerFrames=%u",physicalW,physicalH,worldW,worldH,DebugMode->itemCount,player()->aniFrames);logLine(text);
    for(int i=0;i<DebugMode->itemCount;i++){snprintf(text,sizeof(text),"ITEM %d %s class=%d",i,itemName(i),DebugMode->classIDs[i]);logLine(text);}
}

static void key(InputState *k,int vk,int allow)
{
    if(vk<=0||vk>=256){k->press=k->down=false;return;}int down=allow&&!controlCapture&&bindingKeyDown(vk);
    k->press=down&&!oldKeys[vk];k->down=down;ULONGLONG now=GetTickCount64();if(DebugMode->debugActive&&(vk==bindingVK(BIND_NEXT)||vk==bindingVK(BIND_VARIANT)||vk==bindingVK(BIND_PREVIOUS))){if(k->press||(down&&!selectionStart[vk]))selectionStart[vk]=selectionLast[vk]=now;if(down&&now-selectionStart[vk]>=1000){selectionRepeatActive=1;if(now-selectionLast[vk]>=(now-selectionStart[vk]>=3000?25:75)){k->press=true;selectionLast[vk]=now;}}if(!down)selectionStart[vk]=selectionLast[vk]=0;}oldKeys[vk]=down;
}

#include "DesktopDragTests.inc"
#include "DesktopBuilderTests.inc"
#include "DesktopLevelObjectTests.inc"
#include "DesktopStudiopolisTests.inc"
#include "DesktopStudiopolis2Tests.inc"
#include "DesktopNativePlatformTests.inc"
#include "DesktopSPZ2Revision5Tests.inc"
#include "DesktopCatalogue6Tests.inc"
#include "DesktopSPZ8Tests.inc"
#include "DesktopBtg10Tests.inc"
#include "DesktopSettings11Tests.inc"
#include "DesktopHUDMenu12Tests.inc"
#include "DesktopDummy14Tests.inc"
#include "DesktopDummy15Tests.inc"
#include "DesktopDummy16Tests.inc"
#include "DesktopYouTube18Tests.inc"
#include "DesktopPlayerOne18Tests.inc"
#include "DesktopFeatures19Tests.inc"
#include "DesktopControls20Tests.inc"
#include "DesktopControlUI20Tests.inc"
#include "DesktopGameScaleTests.inc"
#include "DesktopCorrections20Tests.inc"
#include "DesktopLayoutSlotTests.inc"
#include "DesktopFeatures21Tests.inc"
#include "DesktopVariants22Tests.inc"
#include "DesktopDisplayTests.inc"
#include "DesktopCarry25Tests.inc"
#include "DesktopAuto26Tests.inc"
#include "DesktopAuto26LifecycleTests.inc"
#include "DesktopAuto27Tests.inc"
#include "DesktopAuto28Tests.inc"
#include "DesktopRefinements29Tests.inc"
#include "DesktopMaster30Tests.inc"
#include "DesktopLift31Tests.inc"
#include "DesktopSocial32Tests.inc"
#include "DesktopSocial33Tests.inc"
#include "DesktopDummyPhysics.inc"
static void playerMove(EntityPlayer*,Hitbox*,Hitbox*);
#include "DesktopNav34Tests.inc"
#include "DesktopProperties34Tests.inc"
#include "DesktopProperties35Tests.inc"
#include "DesktopRandomMonitor.inc"
#include "DesktopContinuation36Tests.inc"
#include "DesktopFeedback36Tests.inc"
#include "DesktopMotion36Tests.inc"
#include "DesktopRefinements37Tests.inc"
#include "DesktopRefinements38Tests.inc"
#include "DesktopRefinements39Tests.inc"
#include "DesktopRefinements40Tests.inc"
#include "DesktopFixes41Tests.inc"
#include "DesktopObjects42Tests.inc"
#include "DesktopBuilder43Tests.inc"
#include "DesktopLimits44Tests.inc"
#include "DesktopPicking45Tests.inc"
#include "DesktopFeedback46Tests.inc"
#include "DesktopMenu47Tests.inc"
#include "DesktopInteractions26Tests.inc"
#include "DesktopExit27Tests.inc"
void Desktop_Tick(void)
{
    if(backgroundMode()){backgroundChildTick();return;}if(backgroundOnly)return;
    if(!ready){if(Player && player()->classID==Player->classID)init();if(!ready)return;}
    
    performanceReportBeginFrame();
    stabilityCheck("tick begin");
    if(!boss.kind&&(lifecycleMode==0||lifecycleMode==2))editorSceneryTick();
    HWND inputForeground=GetForegroundWindow();int inputDialogFocused=(controlsWindow&&GetAncestor(inputForeground,GA_ROOT)==controlsWindow)||masterVolumeFocused();int focused=testMode?testControlFocus:presentationWindow(inputForeground);multiplayerKeyboardPoll(!inputDialogFocused&&!lifecycleMode&&controls&&!menuOpen&&(!focusOnClick||focused));debugObserve();frames++;if(buddyPhaseAlpha<buddyPhaseTarget)buddyPhaseAlpha=MIN(buddyPhaseTarget,buddyPhaseAlpha+6);else if(buddyPhaseAlpha>buddyPhaseTarget)buddyPhaseAlpha=MAX(buddyPhaseTarget,buddyPhaseAlpha-6);musicFadeTick();if(lifecycleMode!=3){backgroundTrackMovement();backgroundRotate();}if(!lifecycleMode)rotateMusic();pollBuddyController();stabilityCheck("controller poll");lifecycleTick();if(terrainDragging&&!testMode){POINT mouse;GetCursorPos(&mouse);editorDragMove(wx(mouse.x),wy(mouse.y));}
    if(!lifecycleMode)elapsedTicks++;
    
    static int previousFocus=-1;if(focused!=previousFocus){char note[80];snprintf(note,sizeof(note),"FOCUS active=%d simulationRunning=1",focused);logLine(note);previousFocus=focused;}
    int allow=!inputDialogFocused&&!lifecycleMode&&controls&&!menuOpen&&(!focusOnClick || focused);selectionRepeatActive=0;
    RSDKControllerState *c=&ControllerInfo[CONT_P1];memset(c,0,sizeof(*c));
    key(&c->keyLeft,bindingVK(BIND_LEFT),allow);key(&c->keyRight,bindingVK(BIND_RIGHT),allow);key(&c->keyUp,bindingVK(BIND_UP),allow);key(&c->keyDown,bindingVK(BIND_DOWN),allow);
    key(&c->keyC,bindingVK(BIND_JUMP),allow);key(&c->keyX,bindingVK(BIND_DEBUG),allow);key(&c->keyA,bindingVK(BIND_NEXT),allow);key(&c->keyB,bindingVK(BIND_VARIANT),allow);
    key(&c->keyY,bindingVK(BIND_PLACE),allow);key(&debugCategoryKey,bindingVK(BIND_CATEGORY),allow);key(&debugRotateKey,bindingVK(BIND_ROTATE),allow);InputState reset={0};key(&reset,bindingVK(BIND_RESET),allow);if(reset.press){if(boss.kind==21||boss.kind==22)removeBosses();resetPlayer();}
    InputState editorKey={0};key(&editorKey,bindingVK(BIND_BUILDER),allow);if(editorKey.press&&boss.kind!=21&&boss.kind!=22)editorToggle();InputState undoKey={0};key(&undoKey,bindingVK(BIND_UNDO),allow);if(undoKey.press&&editorMode)editorUndoLast();InputState redoKey={0};key(&redoKey,bindingVK(BIND_REDO),allow);if(redoKey.press&&editorMode)editorRedoLast();
    InputState eraseKey={0};key(&eraseKey,bindingVK(BIND_ERASE),allow);if(eraseKey.press&&editorMode)editorPlace(5,0,player()->position.x>>16,player()->position.y>>16);
    InputState nextAct={0},prevAct={0};key(&nextAct,bindingVK(BIND_NEXT_ACT),allow);key(&prevAct,bindingVK(BIND_PREV_ACT),allow);if(editorMode&&nextAct.press)editorChangeAct((editorAct+1)%editorActCount());if(editorMode&&prevAct.press)editorChangeAct((editorAct+editorActCount()-1)%editorActCount());
    playerOneMerge(c);if(testSelectionFrames>0)testSelectionFrames--;
    InputState prevSection={0};key(&prevSection,bindingVK(BIND_PREVIOUS),allow);if(prevSection.press){if(editorMode&&editorVariants())editorVariant=(editorVariant+editorVariants()-1)%editorVariants();else if(DebugMode->debugActive&&DebugMode->itemCount){debugSelectStep(-1);}}
    
    InputState transformKey={0};key(&transformKey,bindingVK(BIND_SUPER),allow);
    if(transformKey.press && boss.kind!=21&&boss.kind!=22 && !dragging && !respawnTimer && !gameOver && player()->classID==Player->classID)
        Player_TryTransform(player(),0x7F);
    // File commands are used by the local smoke test; never enabled in a normal session.
    if(testMode){
        FILE *f=fopen("test-command.txt","r");if(f){char cmd[80];if(fgets(cmd,sizeof(cmd),f)){logLine(cmd);
            int a=0,b=0,d=0,v=0;
            if(!strncmp(cmd,"menu47checks",12))menu47Checks();else if(!strncmp(cmd,"faces46checks",13))faces46Checks();else if(!strncmp(cmd,"lotto46checks",13))lotto46Checks();else if(!strncmp(cmd,"menu46checks",12))menu46Start();else if(!strncmp(cmd,"rail45checks",12))rail45Checks();else if(!strncmp(cmd,"pick45checks",12))pick45Checks();else if(!strncmp(cmd,"limits44checks",14))limits44Checks();else if(!strncmp(cmd,"builder43picture",16))builder43Picture();else if(!strncmp(cmd,"builder43checks",15))builder43Checks();else if(!strncmp(cmd,"objects42checks",15))objects42Checks();else if(!strncmp(cmd,"objects42picture",16))objects42Picture();else if(!strncmp(cmd,"fixes41checks",13))fixes41Checks();else if(!strncmp(cmd,"shadow41picture",15))shadow41Picture();else if(!strncmp(cmd,"menu40checks",12))menu40Checks();else if(!strncmp(cmd,"hazard40checks",14))hazard40Checks();else if(!strncmp(cmd,"bounce39checks",14))bounce39Checks();else if(!strncmp(cmd,"push39checks",12))push39Checks();else if(!strncmp(cmd,"recovery39checks",16))recovery39Checks();else if(!strncmp(cmd,"mighty39flow",12))mighty39Start();else if(!strncmp(cmd,"manual38checks",14))manual38Checks();else if(!strncmp(cmd,"swing38picture",14))swing38Picture();else if(!strncmp(cmd,"swing38checks",13))swing38Checks();else if(!strncmp(cmd,"notice38checks",14))notice38Checks();else if(sscanf(cmd,"knux38 %d",&a)==1)knux38Start(a);else if(!strncmp(cmd,"swap37checks",12))climb37SwapChecks();else if(!strncmp(cmd,"ray37natural",12))ray37NaturalStart();else if(!strncmp(cmd,"climb37checks",13))climb37ContextChecks();else if(sscanf(cmd,"edge37 %d %d %d",&a,&b,&d)==3)edge37Start(a,b,d);else if(!strncmp(cmd,"rock37checks",12))rock37Checks();else if(sscanf(cmd,"combat36 %d",&a)==1){auto26InteractionStart(AUTO_ENEMY);int id=1<<CLAMP(a,0,4);autoCharacters[0]=id;Player_ChangeCharacter(player(),id);autoActors[0].nextAbility=0;}else if(!strncmp(cmd,"objectvisual27checks",20))objectVisual27Checks();else if(!strncmp(cmd,"monitor28checks",15))monitor28Checks();else if(!strncmp(cmd,"water28checks",13))water28Checks();else if(!strncmp(cmd,"water27reference",16))water27Reference();else if(!strncmp(cmd,"menu27checks",12))menu27Checks();else if(!strncmp(cmd,"exit27checks",12))exit27Checks();else if(!strncmp(cmd,"buddy27checks",13))buddy27Checks();else if(!strncmp(cmd,"death26fixture",14))death26Fixture();else if(!strncmp(cmd,"death26report",13))death26Report();else if(!strncmp(cmd,"interactions26checks",20))interactions26Checks();else if(!strncmp(cmd,"layouts25save",13))layoutSlotChecks(0);else if(!strncmp(cmd,"layouts25load",13))layoutSlotChecks(1);else if(!strncmp(cmd,"pausefixture",12)){pauseTestStep=0;SetTimer(overlay,25002,1000,NULL);}else if(sscanf(cmd,"persistentmenu %d",&a)==1){testPersistentMenu=1;testMenuStep=0;testMenuExit=a;SetTimer(overlay,25001,400,NULL);PostMessageA(overlay,WM_APP+79,0,0);}else if(sscanf(cmd,"menuload %d",&a)==1){menuTestDelay=CLAMP(a,0,250);menuTestFrames=0;menuTestPendingOK=1;}else if(!strncmp(cmd,"scalebossactivate",17))gameScaleBossActivate();else if(!strncmp(cmd,"scalebossreport",15))gameScaleBossReport();else if(!strncmp(cmd,"scalemovementchecks",19))gameScaleMovementChecks();else if(!strncmp(cmd,"display24pitfixture",19))display24PitFixture();else if(!strncmp(cmd,"display24pitreport",18))display24PitReport();else if(!strncmp(cmd,"display24checks",15))display24Checks();else if(!strncmp(cmd,"display24uichecks",17)){desktopFloorSelfTest=1;showDesktopFloors();}else if(!strncmp(cmd,"variants22checks",16))variants22Checks();else if(!strncmp(cmd,"features21checks",16))features21Checks();else if(!strncmp(cmd,"corrections20checks",19))corrections20Checks();else if(!strncmp(cmd,"background20checks",18))background20Checks();else if(!strncmp(cmd,"layout20audit",13))layout20Audit();else if(!strncmp(cmd,"scalechecks",11))gameScaleChecks();else if(!strncmp(cmd,"scaleuichecks",13))gameScaleUIChecks();else if(!strncmp(cmd,"menu17checks",12))menuTileClearChecks();else if(lifecycleTestCommand(cmd)){}else if(backgroundTestCommand(cmd)){}else if(sscanf(cmd,"menuselect %d",&a)==1){POINT pt={0,0};settingsCommand(a,pt);}else if(chaosTestCommand(cmd)){}else if(bossTestCommand(cmd)){}else if(!strncmp(cmd,"bossremove",10))removeBosses();else if(!strncmp(cmd,"bossspawn",9))spawnSilverBoss();else if(!strncmp(cmd,"bossreport",10))bossReport();else if(sscanf(cmd,"bossstate %d",&a)==1&&bossSlot>=0){EntitySilverSonic*b=RSDK_GET_ENTITY(bossSlot,SilverSonic);if(b->classID==SilverSonic->classID){b->timer=0;b->state=a==0?SilverSonic_State_Roll:a==1?SilverSonic_State_Boost_Ground:a==2?SilverSonic_State_RollRebound:a==4?SilverSonic_State_RollJump:SilverSonic_State_FinishedAttack;b->groundVel=b->velocity.x=fixed(8);b->velocity.y=a==4?-0x68000:0;b->onGround=a!=2&&a!=4;RSDK.SetSpriteAnimation(SilverSonic->aniFrames,a<3?SSONIC_ANI_JUMP:SSONIC_ANI_IDLE,&b->animator,true,0);}}else if((!strncmp(cmd,"opponentfly",11)&&hostileCPU)||!strncmp(cmd,"flightfixture",13)){if(!strncmp(cmd,"flightfixture",13)){resetPlayer();respawnTimer=gameOver=0;EntityPlayer*p=player();p->position=(Vector2){fixed(worldW/2),fixed(worldH-20)};p->onGround=true;p->state=Player_State_Ground;spawnOpponent(1,worldW/2-140,worldH-40);}EntityPlayer*b=opponentPlayer();Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)b;b->superState=SUPERSTATE_SUPER;b->isTransforming=false;b->nextGroundState=b->nextAirState=StateMachine_None;Player_UpdatePhysicsState(b);b->state=Player_State_Air;b->jumpAbilityState=1;b->jumpPress=true;b->onGround=false;b->position=(Vector2){player()->position.x-fixed(140),player()->position.y-fixed(20)};b->velocity=(Vector2){fixed(4),0};opponent.charge=opponent.dropActive=0;ERZStart_Player_StartSuperFly();opponent.flightAimFrames=0;SceneInfo->entity=save;}else if(!strncmp(cmd,"bossgrab",8)&&bossSlot>=0){Entity*e=RSDK_GET_ENTITY_GEN(bossSlot);grabItemAt(e->position.x>>16,e->position.y>>16);}else if(!strncmp(cmd,"bossdefeat",10)&&bossSlot>=0){EntitySilverSonic*b=RSDK_GET_ENTITY(bossSlot,SilverSonic);Entity*save=SceneInfo->entity;SceneInfo->entity=(Entity*)b;EntityPlayer*p=player();p->position=b->position;p->velocity.y=fixed(2);p->state=Player_State_Air;p->onGround=false;p->blinkTimer=0;RSDK.SetSpriteAnimation(p->aniFrames,ANI_JUMP,&p->animator,true,0);SilverSonic_CheckPlayerCollisions_Badnik();SceneInfo->entity=save;}else if(sscanf(cmd,"editorplace %d %d %d %d",&a,&v,&b,&d)==4)editorPlace(a,v,b,d);
            else if(sscanf(cmd,"editoract %d",&a)==1)editorChangeAct(a);else if(!strncmp(cmd,"editorall",9)){for(int n=0;n<editorActCount();n++)editorChangeAct(n);editorChangeAct(0);}else if(sscanf(cmd,"deleteat %d %d",&a,&b)==2)editorDeleteAt(a,b);
            else if(sscanf(cmd,"editorselect %d %d",&a,&v)==2){editorCategory=CLAMP(a,0,8);editorVariant=editorVariants()?v%editorVariants():0;}
            else if(sscanf(cmd,"animatedstress %d",&a)==1){int(*fixture)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorAnimatedStress");char line[100];snprintf(line,sizeof(line),"ANIMATED STRESS layers=%d tiles=%d",a,fixture?fixture(a):0);logLine(line);}else if(sscanf(cmd,"renderstress %d %d",&a,&b)==2){clearItems();stopRandomSpawns(-1);spawnStressSilent=1;player()->rings=999999;player()->blinkTimer=60000;for(int n=0;n<CLAMP(a,0,2000);n++){int i=b?n%DebugMode->itemCount:1;if(DebugMode->classIDs[i]==Player->classID)i=1;spawnVariant(i,n%MAX(1,randomVariantCount(i)),32+n*67%MAX(1,worldW-64),64+n*37%MAX(1,worldH-128));}logLine("RENDER STRESS ready=1");}else if(!strncmp(cmd,"spriteprofile",13)){char line[260];snprintf(line,sizeof(line),"SPRITE PROFILE calls=%d boundsMs=%.3f palettesMs=%.3f rasterMs=%.3f restoreMs=%.3f",spriteProfileCalls,spriteProfileMs[0],spriteProfileMs[1],spriteProfileMs[2],spriteProfileMs[3]);logLine(line);snprintf(line,sizeof(line),"SPRITE NATIVE calls=%d ms=%.3f",spriteProfileNativeCalls,spriteProfileNativeMs);logLine(line);for(int n=0;n<DebugMode->itemCount;n++){int cls=DebugMode->classIDs[n];if(cls>=0&&cls<256&&spriteProfileClassMs[cls]>0){snprintf(line,sizeof(line),"SPRITE TYPE name=%s class=%d ms=%.3f",itemName(n),cls,spriteProfileClassMs[cls]);logLine(line);}}}else if(!strncmp(cmd,"reportstart",11)){if(!performanceReportActive)performanceReportToggle();}else if(!strncmp(cmd,"reportstop",10))performanceReportStop();else if(!strncmp(cmd,"bossperfact",11)){if(!nativeBossParentActive()){if(boss.kind==12&&!boss.phase)gunnerActivate();else if(boss.kind==22&&!boss.phase)diveActivate();else if(boss.kind==29&&!boss.phase)laundroActivate();}}else if(!strncmp(cmd,"menuclockchecks",15))menuClockChecks();else if(!strncmp(cmd,"spawnprofilechecks",18))spawnProfileBatchChecks();else if(!strncmp(cmd,"opaquechecks",12)){int(*check)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestOpaqueComposite");char line[80];snprintf(line,sizeof(line),"OPAQUE COMPOSITE GAME passed=%d",check&&check());logLine(line);}else if(!strncmp(cmd,"rendercachechecks",17)){int(*check)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorRenderCacheChecks");char line[80];snprintf(line,sizeof(line),"RENDER CACHE GAME passed=%d",check&&check());logLine(line);}else if(!strncmp(cmd,"editorprofile",13)){double data[12]={0};void(*profile)(double*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorProfile");if(profile)profile(data,0);char line[420];snprintf(line,sizeof(line),"EDITOR PROFILE moveCalls=%.0f moveTotalMs=%.3f moveMaxMs=%.3f renderCalls=%.0f renderTotalMs=%.3f renderMaxMs=%.3f animationCalls=%.0f animationTotalMs=%.3f animationMaxMs=%.3f terrainCalls=%d terrainTotalMs=%.3f terrainMaxMs=%.3f",data[0],data[1],data[2],data[3],data[4],data[5],data[6],data[7],data[8],profileTerrainCalls,profileTerrainMs,profileTerrainMax);logLine(line);}else if(!strncmp(cmd,"profilereset",12)){void(*profile)(double*,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorProfile");if(profile)profile(NULL,1);memset(spriteProfileMs,0,sizeof(spriteProfileMs));spriteProfileCalls=spriteProfileNativeCalls=0;spriteProfileNativeMs=0;memset(spriteProfileClassMs,0,sizeof(spriteProfileClassMs));profileBossDrawMs=0;profileTerrainMs=profileTerrainMax=0;profileTerrainCalls=0;}else if(!strncmp(cmd,"editorclear",11))editorClearAll();else if(!strncmp(cmd,"editorsave",10))editorFile(0);else if(!strncmp(cmd,"editorload",10))editorFile(1);else if(!strncmp(cmd,"editorundo",10))editorUndoLast();else if(!strncmp(cmd,"editortoggle",12))editorToggle();
            else if(sscanf(cmd,"spawnvariant %d %d %d %d",&a,&v,&b,&d)==4)spawnVariant(a,v,b,d);
            else if(!strncmp(cmd,"debugpreview ",13)){char name[40];if(sscanf(cmd,"debugpreview %39s %d %d %d",name,&v,&a,&b)==4)debugPreviewFixture(name,v,a,b);}
            else if(!strncmp(cmd,"previewname ",12)){char name[40];if(sscanf(cmd,"previewname %39s %d",name,&v)==2){int id=RSDK.FindObject(name);if(!DebugMode->debugActive)toggleDebug();debugObserve();debugCategory=4;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==id){DebugMode->itemID=n;DebugMode->itemType=v;break;}}}
            else if(!strncmp(cmd,"spawnname ",10)){char name[40];if(sscanf(cmd,"spawnname %39s %d %d %d",name,&v,&b,&d)==4){int id=RSDK.FindObject(name);for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==id){spawnVariant(n,v,b,d);break;}}}
            else if(!strncmp(cmd,"moveobject ",11)){char name[40];if(sscanf(cmd,"moveobject %39s %d %d",name,&b,&d)==3){int id=RSDK.FindObject(name);for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);if(e->classID==id){translateItem(e,fixed(b)-e->position.x,fixed(d)-e->position.y);break;}}}}
            else if(sscanf(cmd,"taskbar %d",&a)==1){testTaskbar=a>=0;testSurfaceEnabled=a>=0;testSurface=(RECT){0,a,worldW,worldH};}
            else if(sscanf(cmd,"animalfree %d %d",&a,&b)==2){EntityAnimals*e=CREATE_ENTITY(Animals,INT_TO_VOID(ANIMAL_FLICKY+1),fixed(a),fixed(b));e->behaviour=ANIMAL_BEHAVE_FREE;}
            else if(!strncmp(cmd,"animalexpire",12)){for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++)if(RSDK_GET_ENTITY_GEN(slot)->classID==Animals->classID)freedAnimalAge[slot]=599;}
            else if(sscanf(cmd,"roof %d %d %d",&a,&b,&d)==3){EntityPlayer*p=player();p->position.x=fixed(a);p->position.y=fixed(b);p->velocity.x=-fixed(d);p->velocity.y=0;p->groundVel=fixed(d);p->onGround=true;p->state=Player_State_Ground;p->angle=128;p->rotation=256;p->collisionMode=CMODE_ROOF;supportY=-1;standingWindow=NULL;}
            else if(sscanf(cmd,"buddyroof %d %d %d",&a,&b,&d)==3){EntityPlayer*p=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);p->position.x=fixed(a);p->position.y=fixed(b);p->velocity.x=-fixed(d);p->velocity.y=0;p->groundVel=fixed(d);p->onGround=true;p->state=Player_State_Ground;p->angle=128;p->rotation=256;p->collisionMode=CMODE_ROOF;}
            else if(sscanf(cmd,"duelcase %d",&a)==1){setHostile(1);EntityPlayer*p=player(),*b=opponentPlayer();p->position.x=b->position.x=fixed(1000);p->position.y=b->position.y=fixed(400);p->onGround=b->onGround=false;p->state=b->state=Player_State_Air;p->interaction=b->interaction=true;p->rings=b->rings=10;p->blinkTimer=b->blinkTimer=0;RSDK.SetSpriteAnimation(p->aniFrames,(a==2||a==3)?ANI_JUMP:ANI_IDLE,&p->animator,true,0);RSDK.SetSpriteAnimation(b->aniFrames,a==3?ANI_IDLE:ANI_JUMP,&b->animator,true,0);duelContact();char result[160];snprintf(result,sizeof(result),"DUEL case=%d mainRings=%d cpuRings=%d mainBlink=%d cpuBlink=%d",a,p->rings,b->rings,p->blinkTimer,b->blinkTimer);logLine(result);}
            else if(sscanf(cmd,"spawn %d %d %d",&a,&b,&d)==3)spawnAt(a,b,d);
            else if(sscanf(cmd,"move %d %d",&a,&b)==2){player()->position.x=fixed(a);player()->position.y=fixed(b);player()->onGround=false;player()->state=Player_State_Air;player()->velocity.x=player()->velocity.y=player()->groundVel=0;}
            else if(sscanf(cmd,"character %d",&a)==1){Player_ChangeCharacter(player(),a);resetPlayer();}
            else if(sscanf(cmd,"surface %d %d %d %d",&a,&b,&d,&v)==4){testSurface=(RECT){a,b,a+d,b+v};testSurfaceEnabled=1;}else if(sscanf(cmd,"realwindows %d",&a)==1)testRealWindows=a;else if(sscanf(cmd,"surface %d %d %d",&a,&b,&d)==3){testSurface.left=a;testSurface.top=b;testSurface.right=a+d;testSurface.bottom=b+40;testSurfaceEnabled=1;}
            else if(!strncmp(cmd,"pushfixture",11)){showInformation();RECT before,right,left;GetWindowRect(informationWindow,&before);pushWindowBy(informationWindow,3);GetWindowRect(informationWindow,&right);pushWindowBy(informationWindow,-3);GetWindowRect(informationWindow,&left);char result[160];snprintf(result,sizeof(result),"PUSH rightDelta=%d leftDelta=%d verticalStable=%d",(int)(right.left-before.left),(int)(left.left-right.left),before.top==right.top&&right.top==left.top);logLine(result);DestroyWindow(informationWindow);}
            else if(!strncmp(cmd,"information",11)){showInformation();char text[8192]={0};HWND edit=GetDlgItem(informationWindow,1);GetWindowTextA(edit,text,sizeof(text));logLine(IsWindow(informationWindow)&&strstr(text,"original Sonic WindowsZone")&&(GetWindowLongPtr(edit,GWL_STYLE)&ES_READONLY)?"INFORMATION valid=1 credits=1 readonly=1":"INFORMATION valid=0");DestroyWindow(informationWindow);logLine("INFORMATION closed; simulation continues");}else if(!strncmp(cmd,"menulog",7))menu();else if(!strncmp(cmd,"debug",5)){editorMode=0;toggleDebug();}else if(!strncmp(cmd,"builder",7))editorToggle();else if(sscanf(cmd,"selectionhold %d %d",&a,&b)==2){testSelectionKey=a;testSelectionFrames=b;}
            else if(sscanf(cmd,"jumphold %d",&a)==1){c->keyC.down=c->keyC.press=true;testGlide=a;}else if(!strncmp(cmd,"jump",4)){c->keyC.down=c->keyC.press=true;}
            else if(sscanf(cmd,"right %d",&a)==1)testFrame=a;else if(!strncmp(cmd,"right",5))testFrame=60;
            else if(!strncmp(cmd,"up",2))testUp=90;
            else if(sscanf(cmd,"left %d",&a)==1)testLeft=a;else if(!strncmp(cmd,"left",4))testLeft=60;
            else if(!strncmp(cmd,"nosurface",9))testSurfaceEnabled=0;
            else if(!strncmp(cmd,"glide",5)){
                EntityPlayer *p=player();p->state=Player_State_KnuxGlideRight;p->onGround=false;
                p->velocity.x=p->abilitySpeed=fixed(4);p->velocity.y=0;p->timer=0;p->direction=FLIP_NONE;
                RSDK.SetSpriteAnimation(p->aniFrames,ANI_GLIDE,&p->animator,true,0);testGlide=60;
            }
            else if(!strncmp(cmd,"spindash",8))testCharge=12;
            else if(sscanf(cmd,"woodrowfadefixture %d",&a)==1)woodrowFadeFixture(a);else if(sscanf(cmd,"woodrowrecord %d",&a)==1)woodrowRecordFixture(a);else if(!strncmp(cmd,"woodrowbombchecks",17))woodrowBombDamageChecks();else if(!strncmp(cmd,"woodrowreadyfixture",19))woodrowReadyFixture();else if(!strncmp(cmd,"woodrowfixture",14))woodrowBombFixture();else if(!strncmp(cmd,"woodrowreport",13))woodrowBombReport();else if(sscanf(cmd,"specialterrainfixture %d %d",&a,&b)==2)editorSpecialFixture(a,b);else if(!strncmp(cmd,"wateraudit",10))builderWaterAudit();else if(!strncmp(cmd,"cpzsyringecolorchecks",21))cpzSyringeColorChecks();else if(!strncmp(cmd,"cpzbluechecks",13))cpzBlueChemicalChecks();else if(!strncmp(cmd,"cpzfixfixture",13))cpzFixesFixture();else if(sscanf(cmd,"categoryfixture %d",&a)==1)debugCategoryFixture(a);else if(sscanf(cmd,"chemicalballpicture %d %d",&a,&b)==2)chemicalBallPicture(a,b);else if(!strncmp(cmd,"springboardfloorfixture",22))springboardFloorFixture();else if(!strncmp(cmd,"springboardoriginaudit",22))springboardOriginAudit();else if(!strncmp(cmd,"facingpicture",13))debugFacingPicture();else if(!strncmp(cmd,"facingchecks",12))debugFacingChecks();else if(!strncmp(cmd,"chemicaloriginchecks",20))chemicalOriginChecks();else if(!strncmp(cmd,"chemicalmaskchecks",18))chemicalMaskChecks();else if(!strncmp(cmd,"chemicalballchecks",18))chemicalBallChecks();else if(sscanf(cmd,"chemicalballfixture %d",&a)==1)chemicalBallFixture(a);else if(!strncmp(cmd,"retiredtubechecks",17))retiredTubeChecks();else if(!strncmp(cmd,"legacycontrolchecks",19))debugLegacyControlChecks();else if(!strncmp(cmd,"placementkeychecks",18))debugPlacementKeyChecks();else if(!strncmp(cmd,"categorychecks",14))debugCategoryChecks();else if(!strncmp(cmd,"cpzspringboardchecks",20))cpzSpringboardChecks();else if(!strncmp(cmd,"cpzlinkchecks",13))cpzAdvancedLinkChecks();else if(sscanf(cmd,"terrainpicture %d %d %d",&a,&b,&d)==3)nativeTerrainPicture(a,b,d);else if(!strncmp(cmd,"terrainstress",13)){int(*fixture)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorTerrainStress");clearItems();editorClearAll();resetPlayer();if(fixture)fixture();cpzAdvancedTick();spz2Tick();player()->position=(Vector2){fixed(40),fixed(40)};player()->state=Player_State_Static;char line[100];snprintf(line,sizeof(line),"TERRAIN STRESS nativeControllers=%d",cpzAdvancedCount);logLine(line);}else if(!strncmp(cmd,"spz1animationchecks",19))spz1AnimationChecks();else if(sscanf(cmd,"spz1still %d %d",&a,&b)==2)spz1Still(a,b);else if(!strncmp(cmd,"screenwallchecks",16))screenWallChecks();else if(sscanf(cmd,"spz2picture %d",&a)==1)spz2Picture(a);else if(!strncmp(cmd,"spz2revision5checks",19))spz2Revision5Checks();else if(sscanf(cmd,"spz2fixpicture %d",&a)==1)spz2Revision5Picture(a);else if(!strncmp(cmd,"screenedge10picture",19))screenEdge10Picture();else if(!strncmp(cmd,"windowmotion11checks",20))windowMotion11Checks();else if(!strncmp(cmd,"hud11nativechecks",17))hud11NativeChecks();else if(sscanf(cmd,"bosskeep11native %d",&a)==1)bossKeep11Native(a);else if(sscanf(cmd,"bosskeep11flow %d",&a)==1)bossKeep11Flow(a);else if(sscanf(cmd,"dummy14fixture %d",&a)==1)dummy14Fixture(a);else if(sscanf(cmd,"dummy15fixture %d",&a)==1)dummy15Fixture(a);else if(!strncmp(cmd,"menu21checks",12))controls21MenuStart();else if(!strncmp(cmd,"ui20checks",10))controls20UIStart();else if(!strncmp(cmd,"playstation20checks",19))playstation20Checks();else if(!strncmp(cmd,"buttons20checks",15))controllerButtons20Checks();else if(!strncmp(cmd,"alias20checks",13))controllerAlias20Checks();else if(!strncmp(cmd,"recovery34checks",16))recovery34Checks();else if(sscanf(cmd,"motion36 %d",&a)==1)motion36Start(a);else if(!strncmp(cmd,"lottery36checks",15))lottery36Checks();else if(!strncmp(cmd,"sticky36checks",14))sticky36Checks();else if(!strncmp(cmd,"feedback36checks",16))feedback36Checks();else if(!strncmp(cmd,"continue36checks",16))continuation36Checks();else if(sscanf(cmd,"chaos36 %d",&a)==1)chaos36Begin(a);else if(!strncmp(cmd,"properties35checks",18))properties35Checks();else if(!strncmp(cmd,"properties34checks",18))properties34Checks();else if(!strncmp(cmd,"popcorn34picture",16))popcorn34Picture();else if(sscanf(cmd,"nav34 %d",&a)==1)nav34Start(a);else if(!strncmp(cmd,"drop33",6)){social32Start(2,ID_SONIC);instaShield=0;dropDash=1;applyAbilities();}else if(!strncmp(cmd,"visible33",9))visible33Start();else if(!strncmp(cmd,"playful33checks",15))playful33Checks();else if(sscanf(cmd,"lift33 %d %d %d",&a,&b,&d)==3)lift33Start(a,b,d);else if(!strncmp(cmd,"wrap32checks",12))wrap32Checks();else if(!strncmp(cmd,"social32checks",14))social32Checks();else if(sscanf(cmd,"social32 %d %d",&a,&b)==2)social32Start(a,b);else if(!strncmp(cmd,"menu31checks",12))menu31Checks();else if(!strncmp(cmd,"idle31checks",12))idle31Checks();else if(!strncmp(cmd,"lift31checks",12))lift31Checks();else if(sscanf(cmd,"lift31 %d %d %d",&a,&b,&d)==3)lift31Start(a,b,d);else if(!strncmp(cmd,"options30checks",15))options30Start();else if(!strncmp(cmd,"master30checks",14))master30Checks();else if(!strncmp(cmd,"master30media",13))master30MediaStart();else if(!strncmp(cmd,"master30boss",12))master30BossStart();else if(sscanf(cmd,"vertical30 %d %d",&a,&b)==2)vertical30Start(a,b);else if(!strncmp(cmd,"rotation29launchers",19))rotation29Launchers();else if(!strncmp(cmd,"rotation29audit",15))rotation29Audit();else if(!strncmp(cmd,"auto29checks",12))auto29Checks();else if(sscanf(cmd,"auto29flow %d",&a)==1)auto29Start(a);else if(sscanf(cmd,"auto28charge %d",&a)==1)auto28ChargeStart(a);else if(!strncmp(cmd,"auto28picture",13))auto28Picture();else if(sscanf(cmd,"auto28window %d",&a)==1)auto28WindowStart(a);else if(!strncmp(cmd,"auto28abilities",15))auto28AbilityStart();else if(!strncmp(cmd,"auto28checks",12))auto28Checks();else if(!strncmp(cmd,"auto27tabs",10))auto27TabsStart();else if(!strncmp(cmd,"auto27natural",13))auto27NaturalStart();else if(!strncmp(cmd,"auto27grabchecks",16))auto27GrabChecks();else if(!strncmp(cmd,"auto26picture",13))auto26Picture();else if(!strncmp(cmd,"auto26transitionchecks",22))auto26TransitionChecks();else if(!strncmp(cmd,"auto26physicschecks",19))auto26PhysicsChecks();else if(!strncmp(cmd,"auto26lifechecks",16))auto26LifecycleChecks();else if(!strncmp(cmd,"auto26window",12))auto26WindowStart();else if(!strncmp(cmd,"auto26elevated",14))auto26ElevatedStart();else if(!strncmp(cmd,"auto26checks",12))auto26Checks();else if(sscanf(cmd,"auto26interaction %d",&a)==1)auto26InteractionStart(a);else if(sscanf(cmd,"auto26flow %d",&a)==1)auto26StartFlow(a);else if(sscanf(cmd,"auto26start %d",&a)==1){if(autoActive())autoSet(0);autoCount=CLAMP(a,1,5);autoSet(1);}else if(!strncmp(cmd,"auto26stop",10))autoSet(0);else if(!strncmp(cmd,"carry25checks",13))carry25Checks();else if(!strncmp(cmd,"keyboard23joinchecks",20))keyboardJoin23Checks();else if(!strncmp(cmd,"keyboard20fivechecks",20))keyboardFive20Checks();else if(!strncmp(cmd,"keyboard20checks",16))keyboard20Checks();else if(!strncmp(cmd,"profiles20checks",16))profiles20Checks();else if(!strncmp(cmd,"real20checks",12))controllerReal20Start();else if(!strncmp(cmd,"playerone19checks",17))playerOne19Checks();else if(!strncmp(cmd,"bindings19checks",16))bindings19Checks();else if(!strncmp(cmd,"controls19checks",16))controls19Start();else if(!strncmp(cmd,"retained19closechecks",21)){retained19Close=1;retained19Start();}else if(!strncmp(cmd,"retained19checks",16)){retained19Close=0;retained19Start();}else if(!strncmp(cmd,"playerone18checks",17))playerOne18Checks();else if(!strncmp(cmd,"youtube18checks",15))youtube18Start();else if(!strncmp(cmd,"dummy16checks",13))dummy16Start();else if(!strncmp(cmd,"dummy15colorchecks",18))dummy15Colors();else if(!strncmp(cmd,"dummy15mediachecks",18))dummy15MediaStart();else if(!strncmp(cmd,"dummy14checks",13))dummy14Checks();else if(!strncmp(cmd,"dummy14maskchecks",17))dummy14MaskChecks();else if(!strncmp(cmd,"dummy14nativechecks",19))dummy14NativePending=1;else if(!strncmp(cmd,"menu13checks",12))menu13Checks();else if(!strncmp(cmd,"hudmenu12checks",15))hudMenu12Checks();else if(!strncmp(cmd,"settings11checks",16))settings11Checks();else if(!strncmp(cmd,"bosskeep11checks",16))bossKeep11Checks();else if(!strncmp(cmd,"screenedge10checks",18))screenEdge10Checks();else if(!strncmp(cmd,"tv9checks",9))tv9Checks();else if(!strncmp(cmd,"tv9picture",10))tv9Picture();else if(!strncmp(cmd,"tv9audit",8)){int(*audit)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestTV9Audit");if(audit)audit();}else if(!strncmp(cmd,"spz8tvchecks",12))spz8TVChecks();else if(!strncmp(cmd,"spz8tvpicture",13))spz8TVPicture();else if(!strncmp(cmd,"spz8inverterpicture",19))spz8InverterPicture();else if(!strncmp(cmd,"spz8checks",10))spz8Checks();else if(!strncmp(cmd,"captions7checks",15))captions7Checks();else if(sscanf(cmd,"captions7picture %d",&a)==1)catalogue6PictureMode(a);else if(!strncmp(cmd,"catalogue6checks",16))catalogue6Checks();else if(!strncmp(cmd,"catalogue6picture",17))catalogue6Picture();else if(!strncmp(cmd,"pushrockpicture",15))nativePushPicture();else if(!strncmp(cmd,"pushwrap5checks",15))nativePushWrapChecks();else if(!strncmp(cmd,"nativeplatformchecks",20))nativePlatformChecks();else if(sscanf(cmd,"nativeplatformpicture %d",&a)==1)nativePlatformPicture(a);else if(!strncmp(cmd,"spz2platformchecks",18))spz2PlatformChecks();else if(!strncmp(cmd,"spz2layoutchecks",16))spz2LayoutChecks();else if(!strncmp(cmd,"spz2partychecks",15))spz2PartyChecks();else if(!strncmp(cmd,"spz2isolationchecks",19))spz2IsolationChecks();else if(!strncmp(cmd,"spz2interactionchecks",21))spz2InteractionChecks();else if(!strncmp(cmd,"spz2cablechecks",15))spz2CableChecks();else if(!strncmp(cmd,"spz2objectchecks",16))spz2ObjectChecks();else if(!strncmp(cmd,"spz2animationchecks",19))spz2AnimationChecks();else if(!strncmp(cmd,"spz2inventory",13)){int(*audit)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestSPZ2Inventory");if(audit)audit();void(*art)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_TestEggTVArt");if(art)art();}else if(!strncmp(cmd,"spz1revisionchecks",18))spz1RevisionChecks();else if(!strncmp(cmd,"spz1enemychecks",15))spz1EnemyChecks();else if(!strncmp(cmd,"spz1partychecks",15))spz1PartyChecks();else if(!strncmp(cmd,"spz1pathchecks",14))spz1PathChecks();else if(!strncmp(cmd,"spz1transportchecks",19))spz1TransportChecks();else if(!strncmp(cmd,"spz1objectchecks",16))spz1ObjectChecks();else if(sscanf(cmd,"spz1picture %d",&a)==1)spz1Picture(a);else if(!strncmp(cmd,"spz1inventory",13)){int(*audit)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorZoneInventory");if(audit)audit(4);logLine("SPZ1 INVENTORY ready=1");}else if(!strncmp(cmd,"zoneinventory",13)){int(*audit)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorZoneInventory");if(audit)for(int act=0;act<4;act++)audit(act);logLine("ZONE INVENTORY ready=1");}else if(sscanf(cmd,"greenhillpicture %d",&a)==1)greenHillPicture(a);else if(!strncmp(cmd,"greenhillchecks",15)){greenHillChecks();greenHillLogChecks();}else if(!strncmp(cmd,"nativeterrainchecks",19))nativeTerrainChecks();else if(!strncmp(cmd,"cpzadvancedchecks",17))cpzAdvancedChecks();else if(sscanf(cmd,"cpzadvancedfixture %d",&a)==1)cpzAdvancedFixture(a);else if(!strncmp(cmd,"cpzreactionchecks",17))cpzReactionChecks();else if(!strncmp(cmd,"cpzpresetchecks",15))cpzPresetChecks();else if(sscanf(cmd,"cpzpresetfixture %d",&a)==1)cpzPresetFixture(a);else if(!strncmp(cmd,"cpzsceneaudit",13))desktopCPZSceneAudit();else if(!strncmp(cmd,"scriptedpartychecks",19))desktopScriptedPartyChecks();else if(!strncmp(cmd,"slimeeditorchecks",17))desktopSlimeEditorChecks();else if(!strncmp(cmd,"dnarisefixture",14))desktopDNARiseFixture();else if(!strncmp(cmd,"cpzobjectchecks",15))desktopCPZChecks();else if(!strncmp(cmd,"cpzobjectfixture",16))desktopCPZFixture();else if(!strncmp(cmd,"signpostchecks",14))desktopSignChecks();else if(!strncmp(cmd,"signpostfixture",15))desktopSignFixture();else if(!strncmp(cmd,"pooltilefixture",15))builderPoolTileFixture();else if(!strncmp(cmd,"waterterrainpalettechecks",25))builderWaterTerrainPaletteChecks();else if(!strncmp(cmd,"waterartworkchecks",18))builderWaterArtworkChecks();else if(!strncmp(cmd,"actsurfacechecks",16))builderActSurfaceChecks();else if(!strncmp(cmd,"waterdeletechecks",17))builderWaterDeleteChecks();else if(!strncmp(cmd,"waterinteractionchecks",22))builderWaterInteractionChecks();else if(!strncmp(cmd,"simplewaterchecks",17))builderSimpleWaterChecks();else if(!strncmp(cmd,"watercolorchecks",16))builderWaterCharacterChecks();else if(!strncmp(cmd,"waterreport",11))builderWaterRuntimeReport();else if(sscanf(cmd,"waterfixture %d",&a)==1)builderWaterPerformanceFixture(a);else if(!strncmp(cmd,"tileanimationchecks",19))builderAnimationTileChecks();else if(!strncmp(cmd,"waterrenderchecks",17))builderWaterRenderChecks();else if(!strncmp(cmd,"watereffectchecks",17))builderWaterEffectChecks();else if(!strncmp(cmd,"watereditorchecks",17))builderWaterEditorChecks();else if(!strncmp(cmd,"waterchecks",11))builderWaterChecks();else if(!strncmp(cmd,"scenerychecks",13))editorSceneryChecks();else if(!strncmp(cmd,"menulayeringchecks",18))presentationMenuChecks();else if(!strncmp(cmd,"layeringchecks",14))presentationOrderChecks();else if(!strncmp(cmd,"specialterrainchecks",20))editorSpecialChecks();else if(!strncmp(cmd,"allcategorychecks",17))editorAllChecks();else if(!strncmp(cmd,"editoroverlapfiles",18))editorOverlapFileChecks();else if(!strncmp(cmd,"editoroverlapchecks",19)){int(*check)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorOverlapChecks");char line[80];int ok=check?check():0;int(*flags)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorOverlapCheckFlags");uint32(*pixels)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorOverlapCheckPixels");snprintf(line,sizeof(line),"EDITOR OVERLAP passed=%d flags=%d pixels=%08x",ok,flags?flags():0,pixels?pixels():0);logLine(line);uint32(*screen)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorOverlapScreen");snprintf(line,sizeof(line),"EDITOR OVERLAP screen=%08x",screen?screen():0);logLine(line);}else if(!strncmp(cmd,"taskbaritemchecks",17))taskbarItemChecks();else if(!strncmp(cmd,"dragchecks",10))dragRegressionChecks();else if(!strncmp(cmd,"enemymotionchecks",17))enemyMotionChecks();else if(!strncmp(cmd,"dragspringchecks",16))draggedSpringLaunchChecks();else if(sscanf(cmd,"monitorfixture %d",&a)==1)monitorVisibilityFixture(a);else if(!strncmp(cmd,"monitorreport",13))monitorVisibilityReport();else if(!strncmp(cmd,"opponentdeathchecks",19))opponentDeathOptionChecks();else if(!strncmp(cmd,"stopspawns",10))stopRandomSpawns(-1);else if(sscanf(cmd,"spawndense %d %d",&a,&b)==2)spawnDensityFixture(a,b);else if(!strncmp(cmd,"spawncapcheck",13))spawnCapChecks();else if(!strncmp(cmd,"poolprobe",9))spawnPoolProbe();else if(!strncmp(cmd,"spawnpersist",12))spawnPersistenceChecks();else if(!strncmp(cmd,"spawnchecks",11))spawnFeatureChecks();else if(!strncmp(cmd,"captioninfo",11)){char label[240],line[300];debugItemLabel(DebugMode->itemID,DebugMode->itemType,label,sizeof(label));snprintf(line,sizeof(line),"DEBUG CAPTION %s",label);logLine(line);}else if(sscanf(cmd,"spawnconfig %d %d %d %d",&a,&b,&d,&v)==4){SpawnDialog request={0};request.mode=CLAMP(a,0,2);request.count=CLAMP(b,1,RANDOM_BATCH_LIMIT);request.seconds=MAX(0.1,d/1000.0);request.repeat=v;request.rows=request.mode==0?DebugMode->itemCount:request.mode==1?ITEMBOX_COUNT:1;spawnDialogSubmit(&request,0);applySpawnRequests();}else if(sscanf(cmd,"spawnbatch %d %d",&a,&b)==2)randomPending[CLAMP(a,0,2)]=CLAMP(b,0,RANDOM_BATCH_LIMIT);else if(sscanf(cmd,"spawnexclude %d %d",&a,&b)==2){if(a>=0&&a<DebugMode->itemCount)randomExcluded[a]=b!=0;}else if(sscanf(cmd,"spawnuicheck %d",&a)==1){spawnDialogSelfTest=1;showSpawnDialog(CLAMP(a,0,2));}else if(sscanf(cmd,"spawndialog %d",&a)==1)showSpawnDialog(CLAMP(a,0,2));else if(!strncmp(cmd,"spawnwindowstatus",17)){char line[120];snprintf(line,sizeof(line),"SPAWN WINDOW mode=%d open=%d queued=%d",spawnDialogMode,IsWindow(spawnDialogWindow),spawnDialogNextMode);logLine(line);}else if(!strncmp(cmd,"spawnstatus",11)){char line[240];snprintf(line,sizeof(line),"SPAWN STATUS items=%.3f/%d/%d monitors=%.3f/%d/%d rings=%.3f/%d/%d",randomSpawnSeconds,randomBatchCount[0],randomPending[0],randomMonitorSeconds,randomBatchCount[1],randomPending[1],randomRingSeconds,randomBatchCount[2],randomPending[2]);logLine(line);}else if(!strncmp(cmd,"previewinfo",11)){char line[160];snprintf(line,sizeof(line),"PREVIEW item=%d variant=%d frames=%d animation=%d count=%d",DebugMode->itemID,DebugMode->itemType,DebugMode->animator.frameID,DebugMode->animator.animationID,DebugMode->animator.frameCount);logLine(line);}else if(!strncmp(cmd,"capture",7))testStage=0;
            else if(!strncmp(cmd,"reset",5))resetPlayer();
            else if(!strncmp(cmd,"die",3))beginDeath();
            else if(sscanf(cmd,"sound %d",&a)==1)setSound(a);
            else if(sscanf(cmd,"effects %d",&a)==1)setEffects(a);else if(!strncmp(cmd,"audiopeak",9)){char text[120];snprintf(text,sizeof(text),"AUDIO sound=%d music=%d peak=%.6f stream=%d",soundEnabled,musicEnabled,audioPeak?audioPeak():-1.0f,RSDK.ChannelActive(0));logLine(text);}
            else if(sscanf(cmd,"music %d",&a)==1)setMusic(a);
            else if(sscanf(cmd,"rotation %d %d",&a,&b)==2)setMusicRotation(a,b);else if(!strncmp(cmd,"rotationdue",11)){musicRotationDeadline=1;rotateMusic();}else if(sscanf(cmd,"track %d",&a)==1)selectTrack(a);
            else if(sscanf(cmd,"buddy %d",&a)==1)setBuddy(a);else if(sscanf(cmd,"buddycontroller %d",&a)==1)buddyControllerEnabled=a;else if(sscanf(cmd,"switchreport %d",&a)==1){BYTE report[13]={0x30,0,0,0,0,0,0,8,128,0,8,128,0};if(a==1)report[5]=4;else if(a==2)report[5]=8;else if(a==3)report[3]=4;rawPads[0].device=(HANDLE)1;switchReport(&rawPads[0].pad,report,13);buddyDevice=-1;}else if(sscanf(cmd,"buddyinput %d %d",&a,&b)==2){buddyTestRight=a;buddyTestFrames=b;}else if(!strncmp(cmd,"buddyidle",9)){buddyTestFrames=0;}else if(sscanf(cmd,"terraingrab %d %d",&a,&b)==2)editorGrabTerrain(a,b);else if(sscanf(cmd,"terrainmove %d %d",&a,&b)==2)editorDragMove(a,b);else if(!strncmp(cmd,"terraindrop",11)){editorDropTerrain();}
            else if(sscanf(cmd,"bossmusic %d",&a)==1)setBossMusic(a);else if(sscanf(cmd,"supermusic %d",&a)==1)setSuperMusic(a);else if(sscanf(cmd,"superflight %d",&a)==1)setSuperFlight(a);else if(!strncmp(cmd,"startflight",11)){EntityPlayer*p=player();p->state=ERZStart_State_PlayerSuperFly;p->onGround=false;p->abilityValues[0]=60;RSDK.SetSpriteAnimation(p->aniFrames,ANI_RUN,&p->animator,true,0);}
            else if(sscanf(cmd,"superforms %d",&a)==1)superForms=a;
            else if(sscanf(cmd,"rings %d",&a)==1)player()->rings=a;
            else if(!strncmp(cmd,"transform",9))c->keyY.press=true;
            else if(!strncmp(cmd,"superbutton",11))Player_TryTransform(player(),0x7F);
            else if(sscanf(cmd,"opponent %d %d %d",&a,&b,&d)==3)spawnOpponent(a,b,d);
            else if(sscanf(cmd,"opponentmove %d %d",&a,&b)==2){EntityPlayer*e=opponentPlayer();e->position=(Vector2){fixed(a),fixed(b)};e->velocity=(Vector2){0,0};e->groundVel=0;e->onGround=false;e->state=Player_State_Air;opponent.lastProgress=e->position;}
            else if(!strncmp(cmd,"opponentchancedue",17)){opponent.age=opponent.monitorDue[opponent.monitorRolls<2?opponent.monitorRolls:1]-1;}else if(sscanf(cmd,"opponentchanceforce %d",&a)==1){testOpponentChance=a;}else if(sscanf(cmd,"lethalcase %d",&a)==1){opponentLethalFixture(a);}else if(sscanf(cmd,"opponentcontroller %d",&a)==1)setOpponentController(a);
            else if(!strncmp(cmd,"opponentdrain",13)){opponentPlayer()->superRingLossTimer=1;}else if(!strncmp(cmd,"playerdash",10)){Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)player();ERZStart_Player_HandleSuperDash(player());SceneInfo->entity=saved;}else if(!strncmp(cmd,"opponentjump",12)){EntityPlayer*b=opponentPlayer();Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)b;Player_Action_Jump(b);opponent.charge=0;opponent.jump=30;opponent.flightJump=0;SceneInfo->entity=saved;}else if(sscanf(cmd,"opponentrings %d",&a)==1)opponentPlayer()->rings=a;
            else if(!strncmp(cmd,"opponentkill",12))opponentPlayer()->deathType=PLAYER_DEATH_DIE_USESFX;
            else if(!strncmp(cmd,"opponenthurt",12)){EntityPlayer*e=opponentPlayer();e->blinkTimer=0;Player_Hurt(e,player());}
            else if(!strncmp(cmd,"raycontact",10)){resetPlayer();EntityPlayer*a=player();spawnOpponent(5,(a->position.x>>16)+8,a->position.y>>16);EntityPlayer*b=opponentPlayer();b->state=Player_State_RayGlide;a->rings=10;a->blinkTimer=0;a->onGround=false;a->state=Player_State_Air;RSDK.SetSpriteAnimation(a->aniFrames,ANI_IDLE,&a->animator,true,0);duelContact();char line[90];snprintf(line,sizeof(line),"RAY CONTACT rings=%d hurt=%d",a->rings,a->state==Player_State_Hurt);logLine(line);}
            else if(!strncmp(cmd,"opponenttry",11)){int ok=Player_TryTransform(opponentPlayer(),0x7F);char line[80];snprintf(line,sizeof(line),"OPPONENT manual transform allowed=%d",ok);logLine(line);}else if(!strncmp(cmd,"opponentmonitor",15)){EntityPlayer*e=opponentPlayer();EntityItemBox*m=CREATE_ENTITY(ItemBox,INT_TO_VOID(ITEMBOX_SUPER),e->position.x,e->position.y);ItemBox_Break(m,e);}
            else if(sscanf(cmd,"opponentattack %d",&a)==1){opponent.cooldown=0;opponent.charge=1;opponent.dash=a;EntityPlayer*e=opponentPlayer();e->onGround=true;e->position.y=fixed(580);e->state=Player_State_Ground;e->groundVel=0;e->direction=FLIP_NONE;Entity*saved=SceneInfo->entity;SceneInfo->entity=(Entity*)e;if(a==0)Player_Action_Spindash();else if(a==1)Player_Action_Peelout();else{Player_Action_Jump(e);opponent.jump=30;opponent.dropActive=1;}SceneInfo->entity=saved;}
            else if(!strncmp(cmd,"opponentstuck",13)){opponent.stuck=300;opponent.bestDistance=0;}
            else if(!strncmp(cmd,"projectileexpire",16)){for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++)if(enemyProjectile(RSDK_GET_ENTITY_GEN(slot)))projectileAge[slot]=599;}
            else if(sscanf(cmd,"projectile %d %d",&a,&b)==2){Entity*e=NULL;switch(a){case 0:e=(Entity*)CREATE_ENTITY(BuzzBomber,INT_TO_VOID(1),fixed(b),fixed(300));((EntityBuzzBomber*)e)->state=BuzzBomber_State_ProjectileShot;break;case 1:e=(Entity*)CREATE_ENTITY(Crabmeat,INT_TO_VOID(1),fixed(b),fixed(300));break;case 2:e=(Entity*)CREATE_ENTITY(Spiny,INT_TO_VOID(1),fixed(b),fixed(300));break;case 3:e=(Entity*)CREATE_ENTITY(Canista,INT_TO_VOID(1),fixed(b),fixed(300));break;case 4:e=(Entity*)CREATE_ENTITY(Blaster,INT_TO_VOID(BLASTER_SHOT),fixed(b),fixed(300));break;case 5:e=(Entity*)CREATE_ENTITY(Blastoid,INT_TO_VOID(1),fixed(b),fixed(300));break;case 6:e=(Entity*)CREATE_ENTITY(Octus,INT_TO_VOID(1),fixed(b),fixed(300));break;}if(e){e->velocity=(Vector2){fixed(2),0};e->active=ACTIVE_NORMAL;char line[140];snprintf(line,sizeof(line),"PROJECTILE created family=%d class=%d wrapped=%d",a,e->classID,objectWraps(e));logLine(line);}}
            else if(sscanf(cmd,"hostile %d",&a)==1)setHostile(a);
            else if(sscanf(cmd,"autorun %d",&a)==1)autoRunMode=CLAMP(a,0,3);else if(sscanf(cmd,"randommonitors %d",&a)==1)setRandomGroundMode(1,a);else if(sscanf(cmd,"randomrings %d",&a)==1)setRandomGroundMode(0,a);else if(!strncmp(cmd,"monitordue",10)){if(randomMonitorSeconds)randomMonitorDeadline=1;randomGroundSpawnsTick();}else if(!strncmp(cmd,"ringdue",7)){if(randomRingSeconds)randomRingDeadline=1;randomGroundSpawnsTick();}else if(!strncmp(cmd,"breakmonitor",12)){for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);if(ItemBox&&e->classID==ItemBox->classID&&closedMonitor((EntityItemBox*)e)){ItemBox_Break((EntityItemBox*)e,player());break;}}}else if(!strncmp(cmd,"brokenexpire",12)){for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++)if(brokenMonitorAt[slot])brokenMonitorAt[slot]=GetTickCount64()-15001;}else if(!strncmp(cmd,"randstatus",10)){char line[200];snprintf(line,sizeof(line),"RANDOM STATUS closed=%d paused=%d monitorSeconds=%.3f ringSeconds=%.3f monitorRemaining=%lld ringRemaining=%lld",closedMonitorCount(),randomMonitorPaused,randomMonitorSeconds,randomRingSeconds,randomMonitorDeadline?(long long)(randomMonitorDeadline-GetTickCount64()):-1LL,randomRingDeadline?(long long)(randomRingDeadline-GetTickCount64()):-1LL);logLine(line);}else if(sscanf(cmd,"spawnfilter %d",&a)==1)testSpawnGroundFilter=a;else if(!strncmp(cmd,"spawnlocations",14)){reachableSpawnGrounds();int terrain=0,windows=0,floor=0;for(int n=0;n<spawnGroundCount;n++)if(spawnGrounds[n].reached){if(spawnGrounds[n].window==-2)terrain++;else if(spawnGrounds[n].window>=0)windows++;else floor++;}char line[120];snprintf(line,sizeof(line),"SPAWN LOCATIONS floor=%d windows=%d terrain=%d",floor,windows,terrain);logLine(line);}else if(sscanf(cmd,"randomspawns %d",&a)==1){randomSpawnSeconds=a;randomItemDeadline=0;}else if(!strncmp(cmd,"randomdue",9))randomItemDeadline=1;else if(sscanf(cmd,"wrapobjects %d",&a)==1)wrapObjects=a;
            else if(sscanf(cmd,"push %d",&a)==1)pushWindows=a;
            else if(sscanf(cmd,"focus %d",&a)==1)testControlFocus=a;
            else if(sscanf(cmd,"focusmode %d",&a)==1)setFocusMode(a);
            else if(sscanf(cmd,"shield %d",&a)==1){player()->shield=a;Player_ApplyShield(player());}
            else if(!strncmp(cmd,"instashield",11)){
                EntityPlayer*p=player();EntityShield*s=RSDK_GET_ENTITY(Desktop_PlayerAuxSlot(player(),0),Shield);
                RSDK.ResetEntity(s,Shield->classID,p);s->inkEffect=INK_ADD;s->alpha=0x100;
                RSDK.SetSpriteAnimation(Shield->aniFrames,SHIELDANI_INSTA,&s->shieldAnimator,true,0);s->state=Shield_State_Insta;
            }
            else if(sscanf(cmd,"variant %d",&a)==1)DebugMode->itemType=a;
            else if(sscanf(cmd,"grabitem %d %d",&a,&b)==2)grabItemAt(a,b);
            else if(sscanf(cmd,"grabclass %d",&a)==1 && a>=0 && a<DebugMode->itemCount){
                for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);if(e->classID==DebugMode->classIDs[a] && itemDrawOrder[slot]){RECT*r=&itemBounds[slot];grabItemAt((r->left+r->right)/2,(r->top+r->bottom)/2);break;}}
            }
            else if(sscanf(cmd,"placeitem %d %d",&a,&b)==2)moveHeldItem(a,b);
            else if(!strncmp(cmd,"releaseitem",11))dragItemSlot=-1;
            else if(sscanf(cmd,"infinite %d",&a)==1)setInfinite(a);
            else if(sscanf(cmd,"lives %d",&a)==1)player()->lives=a;
            else if(sscanf(cmd,"launch %d %d %d %d",&a,&b,&d,&v)==4){EntityPlayer*p=player();p->position.x=fixed(a);p->position.y=fixed(b);p->velocity.x=p->groundVel=fixed(d);p->velocity.y=fixed(v);p->onGround=false;p->state=Player_State_Air;}else if(sscanf(cmd,"buddylaunch %d %d %d %d",&a,&b,&d,&v)==4){EntityPlayer*p=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);p->position.x=fixed(a);p->position.y=fixed(b);p->velocity.x=p->groundVel=fixed(d);p->velocity.y=fixed(v);p->onGround=false;p->state=Player_State_Air;}
            else if(sscanf(cmd,"velocity %d",&a)==1){player()->groundVel=player()->velocity.x=fixed(a);}
            else if(!strncmp(cmd,"quit",4)){fclose(f);remove("test-command.txt");quitNow();}
        }fclose(f);remove("test-command.txt");}
        if(testFrame>0){c->keyRight.down=true;testFrame--;}
        if(testLeft>0){c->keyLeft.down=true;testLeft--;}
        if(testUp>0){c->keyUp.down=true;testUp--;}
        if(testGlide>0){c->keyC.down=true;testGlide--;}
        if(focusOnClick && !focused)memset(c,0,sizeof(*c));
        if(testCharge>0){c->keyDown.down=true;c->keyC.press=testCharge<11&&testCharge%3==0;c->keyC.down=c->keyC.press;testCharge--;}
    }
    if(lifecycleMode){
        memset(c,0,sizeof(*c));
        if(lifecycleMode==2){
            surfaceCount=0;if(windowCollision)EnumWindows(enumWindows,0);
            if(editorWorld)editorWorld(worldW,wrapScreen);if(editorScreenWalls)editorScreenWalls(!wrapScreen&&!boss.kind&&!bossArenaLocked()&&!nativeBossParentActive());
            desktopObjectFeatures();randomGroundSpawnsTick();builderWaterTick();cpzAdvancedTick();spz2Tick();bossTick();rivalTick();opponentRespawnTick();
            player()->visible=false;
        }
        return;
    }
    memset(&AnalogStickInfoL[CONT_P1],0,sizeof(RSDKAnalogState));
    displayApplyFloorRequests();windowMotionRemember();surfaceCount=0;if(windowCollision){EnumWindows(enumWindows,0);if(!testMode)desktopSelectionSurface();}
    if(testMode && testSurfaceEnabled){Surface*s=&surfaces[surfaceCount++];memset(s,0,sizeof(*s));s->l=testSurface.left;s->rgt=testSurface.right;s->t=testSurface.top;s->b=testSurface.bottom;s->taskbar=testTaskbar;}
    if(displayInitialSpawn){displayInitialSpawn=0;builderVisibleRespawn(player());}
    if(editorWorld)editorWorld(worldW,wrapScreen);if(editorScreenWalls)editorScreenWalls(!wrapScreen&&!boss.kind&&!bossArenaLocked()&&!nativeBossParentActive());
    desktopObjectFeatures();randomGroundSpawnsTick();builderWaterTick();cpzAdvancedTick();spz2Tick();
    if(DebugMode->debugActive&&!editorMode&&!c->keyA.down&&!desktopSpawnAllowed()){c->keyC.press=c->keyY.press=false;}
    bossTick();stabilityCheck("boss tick");rivalTick();opponentRespawnTick();
    if(editorWindows){int rects[256][4],count=0,floor=displayDesktopFloorAt(worldW/2,0,worldH,NULL,NULL);if(floor<0)floor=-100000;for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(!surfaceFaceSolid(w,0))continue;if(w->taskbar){floor=MIN(floor,w->t);continue;}if(count<256){rects[count][0]=w->l;rects[count][1]=w->t;rects[count][2]=w->rgt;rects[count++][3]=w->b;}}editorWindows(&rects[0][0],count,floor,snapRamps&&!terrainDragging);}
    EntityPlayer *p=player();if(DebugMode->debugActive){p->position.x=CLAMP(p->position.x,fixed(editorMode?-1024:0),fixed(editorMode?worldW+1024:worldW-1));p->position.y=CLAMP(p->position.y,fixed(editorMode?-1024:0),fixed(editorMode?worldH+1024:worldH-1));if(editorMode)editorKeepPreviewVisible(p);}p->camera=NULL;SceneInfo->timeEnabled=false;ScreenInfo->position.x=ScreenInfo->position.y=0;
    if(p->superState==SUPERSTATE_FADEIN || p->superState==SUPERSTATE_SUPER)superMusicActive=1;
    else if(superMusicActive)restoreDesktopMusic();
    if(testMode&&testDeathStress&&!respawnTimer&&!rivalWaiting&&!gameOver){p->rings=0;p->deathType=PLAYER_DEATH_DIE_USESFX;if(testDeathStress&1)Desktop_OpponentLate(p);else beginDeath();testDeathStress--;testDeathStressDone++;if(testDeathStressDone%15==0){char m[140];snprintf(m,sizeof(m),"DEATHSTRESS54 completed=%d remaining=%d engine=%d frames=%d",testDeathStressDone,testDeathStress,SceneInfo->state,frames-testDeathStressStart);logLine(m);}}
    if(!autoOwned(p)&&(p->deathType || p->state==Player_State_Death || p->state==Player_State_Drown))beginDeath();
    if(respawnTimer){
        desktopDeathMotion(p);
        if(respawnTimer==1&&p->position.y<fixed(worldH+64))respawnTimer=2;
        if(--respawnTimer==0){
            if(!infiniteLives && p->lives==0){gameOver=1;p->visible=false;lifecycleBeginGameOver();}
            else{
                resetPlayer();int floorY=wy(mainMonitor.bottom),spawnX=wx(mainMonitor.left+48);int hasFloor=displayDesktopFloorAt(spawnX,floorY-2,floorY+2,NULL,NULL)>=0;
                for(int i=0;i<surfaceCount;i++){Surface*s=&surfaces[i];if(s->taskbar && spawnX>=s->l && spawnX<s->rgt && s->t<floorY && s->b>=floorY-4)floorY=s->t;}
                Hitbox*box=Player_GetHitbox(p);if(hasFloor){p->position.x=fixed(spawnX);p->position.y=fixed(floorY-(box?box->bottom:20));p->onGround=true;p->state=Player_State_Ground;supportY=floorY;supportLeft=wx(mainMonitor.left);supportRight=wx(mainMonitor.right);}
                p->blinkTimer=120;p->rings=0;p->ringExtraLife=100;Player_UpdatePhysicsState(p);checkpointRespawn(p);bossKeptRespawn(p);resetBuddy();
            }
        }
    }
    if(testMode){mighty39Observe();knux38Observe();ray37NaturalObserve();edge37Observe();motion36Observe();chaos36Observe();nav34Observe();visible33Observe();lift33Observe();social32Observe();lift31Observe();options30Observe();master30MediaObserve();master30BossObserve();vertical30Observe();auto29Observe();auto28Observe();auto27Observe();auto26Observe();death26Observe();bossKeep11Observe();dummy15Observe();dummy16Observe();youtube18Observe();controls19Observe();retained19Observe();controllerReal20Observe();controls20UIObserve();}
    if(boss.kind!=21&&boss.kind!=22 && p->classID==Player->classID && c->keyX.press){toggleDebug();c->keyX.press=false;}
    if(p->classID==DebugMode->classID){p->position.x=CLAMP(p->position.x,fixed(editorMode?-1024:0),fixed(editorMode?worldW+1024:worldW-1));p->position.y=CLAMP(p->position.y,fixed(editorMode?-1024:0),fixed(editorMode?worldH+1024:worldH-1));if(editorMode)editorKeepPreviewVisible(p);}
    if(!autoActive()&&autoRunMode&&boss.kind!=21&&boss.kind!=22&&!menuOpen&&!DebugMode->debugActive&&!dragging&&!respawnTimer&&!gameOver&&!c->keyLeft.down&&!c->keyRight.down){int left=autoRunMode==3||(autoRunMode==1&&player()->direction==FLIP_X);c->keyLeft.down=left;c->keyRight.down=!left;}
    autoConfigFocused=inputDialogFocused;autoTick(focused);
    if(dragging){EntityPlayer*grab=grabbedPlayer();POINT pt;GetCursorPos(&pt);sampleToss(pt);
        grab->position.x=fixed(CLAMP(wx(pt.x)+dragDX,editorMode?-1024:10,editorMode?worldW+1024:worldW-10));grab->position.y=fixed(CLAMP(wy(pt.y)+dragDY,editorMode?-1024:15,editorMode?worldH+1024:worldH-20));
        if(editorMode)editorKeepPreviewVisible(grab);grab->velocity.x=grab->velocity.y=grab->groundVel=0;grab->onGround=false;lastMouse=pt;
    }
    if(dragItemSlot>=0 && !testMode){POINT pt;GetCursorPos(&pt);moveHeldItem(wx(pt.x),wy(pt.y));}
    if(frames%(testMode&&!spawnStressSilent?3:600)==0){char text[500];snprintf(text,sizeof(text),"FRAME %d pos=%d,%d velocity=%d,%d grounded=%d debug=%d rings=%d spawned=%d surfaces=%d presented=%lu animation=%d lives=%d infinite=%d deaths=%d respawn=%d gameOver=%d music=%d time=%llu boxes=%d springs=%d stream=%d climbing=%d",frames,p->position.x>>16,p->position.y>>16,p->velocity.x,p->velocity.y,p->onGround,DebugMode->debugActive,p->rings,spawned,surfaceCount,presented,p->animator.animationID,p->lives,infiniteLives,deaths,respawnTimer,gameOver,musicEnabled,elapsedTicks/60,RSDK.GetEntityCount(ItemBox->classID,false),RSDK.GetEntityCount(Spring->classID,false),RSDK.ChannelActive(0),climbing);logLine(text);
        if(testMode){EntityPlayer*b=RSDK_GET_ENTITY(SLOT_PLAYER2,Player);snprintf(text,sizeof(text),"DETAIL character=%d super=%d superEnabled=%d buddy=%d buddyPos=%d,%d buddyGround=%d platforms=%d bigRings=%d musicTrack=%d buddyAngle=%d buddyMode=%d buddyVel=%d",p->characterID,p->superState,superForms,buddyCharacter,b->position.x>>16,b->position.y>>16,b->onGround,RSDK.GetEntityCount(Platform->classID,false),RSDK.GetEntityCount(SpecialRing->classID,false),Music->activeTrack,b->angle,b->collisionMode,b->groundVel);logLine(text);}
        if(testMode){snprintf(text,sizeof(text),"PHYSICS angle=%d mode=%d groundVel=%d flight=%d superMusic=%d buddyManual=%d wallRide=%d browseFast=%d selection=%d",p->angle,p->collisionMode,p->groundVel,p->state==ERZStart_State_PlayerSuperFly,superMusicEnabled,buddyManual,windowRides[0].active,selectionRepeatActive,editorMode?editorVariant:DebugMode->itemID);logLine(text);}
        if(testMode&&HandLauncher){foreach_active(HandLauncher,h){snprintf(text,sizeof(text),"HAND start=%d,%d grip=%d,%d pos=%d,%d rotation=%d held=%d grab=%d timer=%d",h->startPos.x>>16,h->startPos.y>>16,handGrip(h).x>>16,handGrip(h).y>>16,h->position.x>>16,h->position.y>>16,h->rotation,h->activePlayers,h->state==HandLauncher_State_GrabbedPlayer,h->timer);logLine(text);}}
        if(testMode){bossReport();EntityPlayer*b=opponentPlayer();snprintf(text,sizeof(text),"OPP present=%d kind=%d pos=%d,%d rings=%d super=%d grounded=%d animation=%d velocity=%d,%d dying=%d target=%d targetType=%d charge=%d dash=%d phase=%d recoveries=%d buddy=%d playerCount=%d controller=%d manual=%d",hostileCPU,opponent.kind,b->position.x>>16,b->position.y>>16,b->rings,b->superState,b->onGround,b->animator.animationID,b->velocity.x,b->velocity.y,opponent.dying,opponent.target,opponent.targetType,opponent.charge,opponent.dash,Desktop_PlayerPhases(b),opponent.recoveries,buddyCharacter,Player->playerCount,opponentControllerEnabled,opponentManual);logLine(text);snprintf(text,sizeof(text),"OPPSTATE flight=%d drop=%d held=%d nextGround=%d device=%d pushDefault=%d",b->state==ERZStart_State_PlayerSuperFly,b->state==Player_State_DropDash,b->jumpHold,b->nextGroundState!=StateMachine_None,buddyDevice,pushWindows);logLine(text);snprintf(text,sizeof(text),"OPPLIFE age=%d rolls=%d monitors=%d visible=%d angle=%d mode=%d stuck=%d",opponent.age,opponent.monitorRolls,opponent.monitors,b->visible,b->angle,b->collisionMode,opponent.stuck);logLine(text);snprintf(text,sizeof(text),"OPPCHASE high=%d spinCharge=%d spinTimer=%d targetType=%d flightContact=%d",opponent.tailsHigh,b->spindashCharge,b->abilityTimer,opponent.targetType,opponent.flightContact);logLine(text);snprintf(text,sizeof(text),"OPPABILITY character=%d tailsFlight=%d rayGlide=%d hammer=%d climb=%d",b->characterID,b->state==Player_State_TailsFlight,b->state==Player_State_RayGlide,b->state==Player_State_MightyHammerDrop,b->state==Desktop_OpponentClimb);logLine(text);int shots=0;for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++)if(enemyProjectile(RSDK_GET_ENTITY_GEN(slot)))shots++;snprintf(text,sizeof(text),"PROJECTILES alive=%d",shots);logLine(text);}
        if(testMode){for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);if(e->classID<1024&&wrappedClasses[e->classID]){snprintf(text,sizeof(text),"OBJECT slot=%d class=%d pos=%d,%d rawY=%d shift=%d",slot,e->classID,e->position.x>>16,e->position.y>>16,e->position.y,barMounts[slot].lastShift);logLine(text);}}snprintf(text,sizeof(text),"EXTRAS autoRun=%d randomSeconds=%.3f wrapObjects=%d hostile=%d animals=%d cpuBall=%d cpuBlink=%d",autoRunMode,randomSpawnSeconds,wrapObjects,hostileCPU,RSDK.GetEntityCount(Animals->classID,false),buddyCharacter?ballForm(RSDK_GET_ENTITY(SLOT_PLAYER2,Player)):0,buddyCharacter?RSDK_GET_ENTITY(SLOT_PLAYER2,Player)->blinkTimer:0);logLine(text);}
        if(testMode && dragItemSlot>=0){Entity*e=RSDK_GET_ENTITY_GEN(dragItemSlot);snprintf(text,sizeof(text),"HELD slot=%d class=%d pos=%d,%d",dragItemSlot,e->classID,e->position.x>>16,e->position.y>>16);logLine(text);}
        if(testMode && !itemAuditQuiet && Platform){foreach_active(Platform,plat){snprintf(text,sizeof(text),"PLATFORM pos=%d,%d center=%d,%d",plat->drawPos.x>>16,plat->drawPos.y>>16,plat->centerPos.x>>16,plat->centerPos.y>>16);logLine(text);}}
        if(testMode && !spawnStressSilent && CheckerBall){foreach_active(CheckerBall,ball){snprintf(text,sizeof(text),"BALL pos=%d,%d velocity=%d,%d grounded=%d",ball->position.x>>16,ball->position.y>>16,ball->velocity.x,ball->velocity.y,ball->onGround);logLine(text);}}
    }
}
void Desktop_Input(EntityPlayer *p)
{
    if(autoOwned(p)){autoStateInput();return;}
    int oi=opponentIndexFor(p);RSDKControllerState *c=oi>=0?&opponents[oi].input:p->sidekick?&buddyInput:&ControllerInfo[CONT_P1];
    p->left=c->keyLeft.down&&!c->keyRight.down;p->right=c->keyRight.down&&!c->keyLeft.down;p->up=c->keyUp.down&&!c->keyDown.down;p->down=c->keyDown.down&&!c->keyUp.down;
    p->jumpPress=c->keyC.press;p->jumpHold=c->keyC.down;desktopControllerTransform(p,c);
}
// Carry before Mania checks ground contact, using the same surface snapshot as
// collision. Re-querying a rapidly dragged window here used a newer rectangle
// than the collision list and made a standing actor miss its own support.
static void desktopCarrySurface(EntityPlayer*p,int bottom,int top){
 if(!standingWindow||!p->onGround||p->collisionMode!=CMODE_FLOOR||!windowCollision)return;
 if(abs((p->position.y>>16)+bottom-MAX(wy(standingRect.top),bottom-top))>16){standingWindow=NULL;supportY=-1;return;}
 Surface*w=NULL;for(int i=0;i<surfaceCount;i++)if(surfaces[i].h==standingWindow){w=&surfaces[i];break;}
 if(!w||!surfaceFaceSolid(w,0)){standingWindow=NULL;supportY=-1;return;}
 int dx=wx(w->r.left)-wx(standingRect.left),dy=wy(w->r.top)-wy(standingRect.top);
 p->position.x+=fixed(dx);p->position.y+=fixed(dy);
 // Carry only the window's displacement. Horizontal confinement here prevents
 // normal movement from clearing either edge; playerMove checks roof overlap.
 p->position.y=fixed(MAX(w->t,bottom-top)-bottom);standingRect=w->r;
 supportY=MAX(w->t,bottom-top);supportLeft=w->l;supportRight=w->rgt;
}
static void desktopCarryBefore(EntityPlayer*p){
 if(!ready||bossWindowKind||dragging||p->deathType||!p->interaction||p->state==Player_State_Hurt)return;
 int id=RSDK.GetEntitySlot(p);if(id<0||id>=DESKTOP_ACTOR_COUNT)return;
 Hitbox*h=Player_GetHitbox(p);HWND win=standingWindow;RECT r=standingRect;int y=supportY,l=supportLeft,rr=supportRight;
 if(id){standingWindow=supportWindows[id];standingRect=supportRects[id];supportY=supportYs[id];supportLeft=supportLs[id];supportRight=supportRs[id];}
 desktopCarrySurface(p,h?h->bottom:20,h?h->top:-20);windowMotionPlayers(p,h);
 if(id){supportWindows[id]=standingWindow;supportRects[id]=standingRect;supportYs[id]=supportY;supportLs[id]=supportLeft;supportRs[id]=supportRight;standingWindow=win;standingRect=r;supportY=y;supportLeft=l;supportRight=rr;}
}
static int desktopBeforePlayerImpl(EntityPlayer *p)
{
    if(!ready)return 0;
    if(autoOwned(p)&&autoBefore(p))return 1;
    if(!boss.kind&&!nativeBossParentActive()&&!lifecycleMode&&!DebugMode->debugActive&&!editorMode&&!dragging&&p->classID==Player->classID&&!Desktop_SPZScriptOwns(p)&&p->position.y>fixed(displayLowestEdge(p->position.x>>16)+64))p->deathType=PLAYER_DEATH_DIE_USESFX;
    if(p->characterID==ID_SONIC&&(!Desktop_IsOpponent(p)||Desktop_IsControlled(p)))p->statePeelout=peelout?Player_Action_Peelout:StateMachine_None;
    if(lifecycleMode==1||lifecycleMode==3||(lifecycleMode==2&&lifecycleExitOwnsPlayer(p))){p->visible=false;return 1;}
    // The desktop owns the death arc. Retained arena entry handlers must not
    // teleport a dying player back into their opening positions each frame.
    if(p==player()&&(respawnTimer||gameOver))return 1;
    if(bossVictoryBefore(p))return 1;
    if(puyoPlayerBefore(p))return 1;
    if(nativeBossParentBefore(p))return 1;
    if(bossWindowPlayerBefore(p))return 1;
    if(p==player())duelAllContact();
    if(p==player()&&rivalWaiting)return 1;
    if(coopPlayerBefore(p))return 1;
    if(divePlayerBefore(p))return 1;
    if(amoebaPlayerBefore(p))return 1;
    if(!climbing&&p->characterID==ID_KNUCKLES&&p->state==Player_State_KnuxWallClimb&&knucklesClimb&&windowCollision){for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar||!surfaceFaceSolid(w,p->direction&FLIP_X?3:2)||p->position.y<fixed(w->t)||p->position.y>fixed(w->b))continue;int left=abs(p->position.x-fixed(w->l))<fixed(32),right=abs(p->position.x-fixed(w->rgt))<fixed(32);if(left||right){climbing=1;climbEdge=0;climbWindow=w->h;climbSide=left?1:-1;break;}}}
    if(climbing){
        Surface edge={0},*wall=NULL;
        if(climbEdge){edge.l=worldW;edge.rgt=0;edge.t=-128;edge.b=worldH+128;wall=&edge;}
        else for(int i=0;i<surfaceCount;i++)if(surfaces[i].h==climbWindow && !surfaces[i].taskbar&&surfaceFaceSolid(&surfaces[i],climbSide==1?2:3)){wall=&surfaces[i];break;}
        if(!wall || (climbEdge?!knucklesEdgeClimb:!knucklesClimb||!windowCollision) || p->characterID!=ID_KNUCKLES){
            climbing=0;p->state=Player_State_KnuxGlideDrop;p->tileCollisions=TILECOLLISION_DOWN;
            p->onGround=false;p->velocity.x=p->velocity.y=0;
            RSDK.SetSpriteAnimation(p->aniFrames,ANI_GLIDE_DROP,&p->animator,true,0);
        }else if(p->state!=Player_State_KnuxWallClimb && p->state!=Player_State_KnuxLedgePullUp)climbing=0;
        else if(p->state==Player_State_KnuxWallClimb){p->position.x=fixed(climbSide==1?wall->l-12:wall->rgt+12);if(climbEdge)p->position.y=CLAMP(p->position.y,fixed(20),fixed(worldH-20));}
        if(!climbing)climbEdge=0;
    }
    editorSpecialPlanes(p);editorLoopPlanes(p);if(erzPlayerBefore(p))return 1;if(Desktop_IsOpponent(p)){int held=opponentBefore(p);return held?held:gunnerPlayerBefore(p);}
    if(gunnerPlayerBefore(p))return 1;
    if(dragging && p==grabbedPlayer()){RSDK.SetSpriteAnimation(p->aniFrames,ANI_DIE,&p->animator,false,0);return 1;}
    if(p->sidekick){
        if(buddyManual||p->deathType||buddyDying||p->state==Player_State_Drown||p->state==Player_State_Death){
            if(p->deathType||buddyDying||p->state==Player_State_Drown||p->state==Player_State_Death){if(!buddyDying){buddyDying=1;desktopDeathPresentation(p);}desktopDeathMotion(p);p->visible=true;if(++buddyDying>=120&&p->position.y>fixed(worldH+64)){buddyDying=0;resetBuddy();checkpointRespawn(p);p->rings=0;if(buddyManual)p->stateInput=Player_Input_P2_Player;}return 1;}

        }
        p->camera=NULL;p->collisionLayers=0;
        if(wrapScreen&&!bossArenaLocked()){int span=fixed(worldW);while(p->position.x<0)p->position.x+=span;while(p->position.x>=span)p->position.x-=span;}
        if(respawnTimer || gameOver || DebugMode->debugActive){p->visible=false;return 1;}
        p->visible=p->state!=Ice_PlayerState_Frozen;
        if(p->deathType || p->state==Player_State_HoldRespawn || p->state==Player_State_Death || (!buddyManual&&abs(Desktop_WrapDistance(p->position.x-player()->position.x))>fixed(1280)))resetBuddy();
        return 0;
    }
    if(p->deathType)beginDeath();
    if(respawnTimer || gameOver)return 1;
    p->camera=NULL;p->collisionLayers=0;
    if(p->characterID==ID_SONIC){if((superFlight||boss.kind==13)&&p->superState==SUPERSTATE_SUPER)p->stateAbility=ERZStart_Player_StartSuperFly;else{if(p->state==ERZStart_State_PlayerSuperFly){p->state=Player_State_Air;p->onGround=false;}if(p->stateAbility==ERZStart_Player_StartSuperFly)p->stateAbility=Player_JumpAbility_Sonic;}}
    return 0;
}
int Desktop_BeforePlayer(EntityPlayer*p){dummyPhysicsBefore(p);desktopCarryBefore(p);int slot=RSDK.GetEntitySlot(p);DesktopClimbContext saved=climbRead();if(slot>0&&slot<DESKTOP_ACTOR_COUNT)climbWrite(characterClimbs[slot]);int result=desktopBeforePlayerImpl(p);if(slot>0&&slot<DESKTOP_ACTOR_COUNT){characterClimbs[slot]=climbRead();climbWrite(saved);}if(result)dummyPhysicsRestore(p);return result;}
static int playerFloorX(int x){if(wrapScreen&&!bossArenaLocked()&&worldW>0){x%=worldW;if(x<0)x+=worldW;}return x;}
static void playerMove(EntityPlayer *p,Hitbox *outer,Hitbox *inner)
{
    if(!ready){RSDK.ProcessObjectMovement(p,outer,inner);return;}
    int bottom=outer?outer->bottom:20,left=outer?outer->left:-10,right=outer?outer->right:10,top=outer?outer->top:-20;
    if(climbing && p->onGround && p->state==Player_State_KnuxLedgePullUp){
        for(int i=0;i<surfaceCount;i++)if(surfaces[i].h==climbWindow && !surfaces[i].taskbar&&surfaceFaceSolid(&surfaces[i],climbSide==1?2:3)){
            Surface*s=&surfaces[i];p->position.y=fixed(s->t-bottom);
            p->position.x=CLAMP(p->position.x,fixed(s->l-left+1),fixed(s->rgt-right-1));
            supportY=s->t;supportLeft=s->l;supportRight=s->rgt;standingWindow=s->h;standingRect=s->r;
            break;
        }
    }
    if(spzInverterOwner(p)){p->position.x+=p->velocity.x;p->position.y+=p->velocity.y;standingWindow=NULL;supportY=-1;return;}
    int contactFace=-1,contactSpeed=0;Surface*contactSurface=NULL;int incomingY=p->velocity.y;
    int x=p->position.x,y=p->position.y;
    desktopCarrySurface(p,bottom,top);x=p->position.x;y=p->position.y;
    // Rolling and standing animations have different feet offsets. Keep the same surface
    // while Mania changes hitboxes after landing, rather than falling through it.
    if(p->onGround && supportY>=0 && (x>>16)>=supportLeft && (x>>16)<=supportRight && abs((y>>16)+bottom-supportY)<=8){
        y=fixed(supportY-bottom);p->position.y=y;
    }
    if(p->sidekick&&!buddyManual&&p->onGround&&p->collisionMode!=CMODE_FLOOR){EntityPlayer*leader=player();if(leader->onGround&&leader->collisionMode==p->collisionMode&&abs(leader->groundVel)>0x28000&&abs(p->groundVel)<0x30000)p->groundVel=leader->groundVel<0?-0x30000:0x30000;}
    if(p->onGround){p->velocity.x=(p->groundVel*RSDK.Cos256(p->angle))>>8;p->velocity.y=(p->groundVel*RSDK.Sin256(p->angle))>>8;}
    int nativeTerrain=0;if(editorMove && boss.kind!=15 && !((boss.kind==19||boss.kind==20)&&boss.phase) && !climbing && !(standingWindow && p->onGround && p->collisionMode==CMODE_FLOOR))nativeTerrain=editorMove(p,outer,inner);
    int nx=nativeTerrain?p->position.x:x+p->velocity.x,ny=nativeTerrain?p->position.y:y+p->velocity.y;
    int desktopY=displayDesktopFloorAt(playerFloorX(nx>>16),(y>>16)+bottom-2,(ny>>16)+bottom+1,NULL,NULL);int floor=boss.kind==18&&boss.phase==2?BigSqueeze->boundsB-fixed(bottom):(boss.kind==19&&boss.phase?fixed(spiderFloor-bottom):boss.kind==20&&boss.phase?fixed(pistonFloor-bottom):(boss.kind?fixed(worldH-bottom):desktopY>=0?fixed(desktopY-bottom):0x30000000)),land=0,landL=0,landR=worldW;HWND landedWindow=NULL;RECT landedRect={0};
    if(boss.kind==25&&boss.phase)floor=fixed(kingFloor-bottom);
    int nativeSupport=nativeTerrain&&p->onGround;int landAngle=0;if(nativeSupport){land=1;landAngle=p->angle;}int prevBottom=y+fixed(bottom),nextBottom=ny+fixed(bottom);
    if(p->velocity.y>=0){
        if(ny>=floor){ny=floor;land=1;nativeSupport=0;landAngle=0;if(!boss.kind)displayDesktopFloorAt(playerFloorX(nx>>16),desktopY,desktopY,&landL,&landR);}
        for(int i=0;i<surfaceCount&&!((boss.kind==15||boss.kind==19||boss.kind==20)&&boss.phase);i++){
            Surface *s=&surfaces[i];if(!surfaceFaceSolid(s,0)||s->taskbar&&!displayTaskbarSolid(&s->r))continue;int t=fixed(MAX(s->t,bottom-top));
            if(s->taskbar && p->onGround && nx+fixed(right)>fixed(s->l) && nx+fixed(left)<fixed(s->rgt) &&
               nextBottom>=t && y+fixed(top)<fixed(s->b) && s->t>=0 && s->t<worldH){
                int candidate=t-fixed(bottom);if(!land || candidate<ny){ny=candidate;land=1;nativeSupport=0;landAngle=0;landedWindow=s->h;landedRect=s->r;landL=s->l;landR=s->rgt;}
            }
            if(nx+fixed(right)>fixed(s->l) && nx+fixed(left)<fixed(s->rgt) && prevBottom<=t+fixed(2) && nextBottom>=t && s->t>=0 && s->t<worldH){
                int candidate=t-fixed(bottom);if(!land || candidate<ny){ny=candidate;land=1;nativeSupport=0;landAngle=0;landedWindow=s->h;landedRect=s->r;landL=s->l;landR=s->rgt;}
            }
        }
    }
    if(!((boss.kind==19||boss.kind==20)&&boss.phase) && !nativeTerrain && editorFloor && (p->onGround || p->velocity.y>=0)){int height,angle;int reach=p->onGround?MAX(16,abs(p->velocity.x>>16)+8):2;
        if(editorFloor(nx>>16,(prevBottom>>16)-reach,(nextBottom>>16)+reach,p->collisionPlane,&height,&angle)){int candidate=fixed(height-bottom);if(!land||candidate<ny){ny=candidate;land=1;landAngle=angle;landedWindow=NULL;landL=0;landR=worldW;}}}
    if(gunnerSceneUsers&&!gunnerSceneRunning&&gunnerFloor&&p->velocity.y>=0){int height,angle,reach=p->onGround?8:2;if(gunnerFloor(nx>>16,nextBottom>>16,p->collisionPlane,&height,&angle)&&height>=(prevBottom>>16)-reach&&height<=(nextBottom>>16)+reach){int candidate=fixed(height-bottom);if(!land||candidate<ny){ny=candidate;land=1;landAngle=angle;landedWindow=NULL;landL=gunnerCenter-196;landR=gunnerCenter+60;}}}
    // Window sides and undersides form walls. Objects use Mania's own collision callbacks.
    for(int i=0;i<surfaceCount&&!((boss.kind==15||boss.kind==19||boss.kind==20)&&boss.phase);i++){
        Surface *s=&surfaces[i];int l=fixed(s->l),r=fixed(s->rgt),t=fixed(s->t),b=fixed(s->b);
        if(!(nativeTerrain&&p->onGround&&p->collisionMode!=CMODE_FLOOR)&&ny+fixed(bottom)>t+fixed(2) && ny+fixed(top)<b-fixed(2)){
            int side=0;
            if(surfaceFaceSolid(s,2)&&p->velocity.x>0 && x+fixed(right)<=l && nx+fixed(right)>l){nx=l-fixed(right);side=1;}
            else if(surfaceFaceSolid(s,3)&&p->velocity.x<0 && x+fixed(left)>=r && nx+fixed(left)<r){nx=r-fixed(left);side=-1;}
            // Floor contact and animation changes can leave feet exactly against a wall.
            // Keep pushing while the input is held, rather than requiring a fresh crossing.
            if((!dummySurfaceMayPush(p,s)||autoMayPush(p,s->h)) && !s->taskbar && (p->onGround || land)){
                if(surfaceFaceSolid(s,2)&&p->right && (dummySurfaceMayPush(p,s)||p->velocity.x>=0) && abs(x+fixed(right)-l)<=fixed(dummySurfaceMayPush(p,s)?3:8)){nx=l-fixed(right);side=1;}
                else if(surfaceFaceSolid(s,3)&&p->left && (dummySurfaceMayPush(p,s)||p->velocity.x<=0) && abs(x+fixed(left)-r)<=fixed(dummySurfaceMayPush(p,s)?3:8)){nx=r-fixed(left);side=-1;}
            }
            if(side){
                contactFace=side==1?2:3;contactSpeed=p->velocity.x;contactSurface=s;
                if(dummySurfaceMayPush(p,s)&&autoMayPush(p,s->h) && !s->taskbar && (p->onGround || land) && ((side==1&&p->right)||(side==-1&&p->left)))
                    pushWindowBy(s->h,side*3);
                if(knucklesClimb && !s->taskbar && p->characterID==ID_KNUCKLES &&
                   (p->state==Player_State_KnuxGlideLeft || p->state==Player_State_KnuxGlideRight) && !p->onGround){
                    climbing=1;climbEdge=0;climbWindow=s->h;climbSide=side;land=0;
                    nx=side==1?l-fixed(12):r+fixed(12);
                    p->velocity.y=0;p->state=Player_State_KnuxWallClimb;p->abilitySpeed=p->timer=0;
                    p->direction=side==1?FLIP_NONE:FLIP_X;
                    RSDK.SetSpriteAnimation(p->aniFrames,ANI_CLIMB_IDLE,&p->animator,true,0);
                    RSDK.PlaySfx(Player->sfxGrab,false,255);
                }
                p->velocity.x=p->groundVel=0;int faceKind=dummyFaceProperty(s->physics,side==1?2:3);p->pushing=faceKind==1||faceKind==2?0:side*4;
            }
        }
        if(surfaceFaceSolid(s,1)&&p->velocity.y<0 && nx+fixed(right)>l && nx+fixed(left)<r && y+fixed(top)>=b && ny+fixed(top)<b){ny=b-fixed(top);contactFace=1;contactSpeed=p->velocity.y;contactSurface=s;p->velocity.y=0;}
    }
    if(knucklesEdgeClimb&&!autoKnuxBypassEdge(p)&&!bossArenaLocked()&&!boss.kind&&p->characterID==ID_KNUCKLES&&!p->onGround&&(p->state==Player_State_KnuxGlideLeft||p->state==Player_State_KnuxGlideRight)){
        int side=p->velocity.x>0&&nx+fixed(right)>=fixed(worldW)?1:p->velocity.x<0&&nx+fixed(left)<=0?-1:0;
        if(side){climbing=1;climbEdge=climbSide=side;climbWindow=NULL;land=0;nx=fixed(side>0?worldW-12:12);ny=CLAMP(ny,fixed(20),fixed(worldH-20));p->velocity=(Vector2){0,0};p->groundVel=0;p->state=Player_State_KnuxWallClimb;p->abilitySpeed=p->timer=0;p->direction=side>0?FLIP_NONE:FLIP_X;RSDK.SetSpriteAnimation(p->aniFrames,ANI_CLIMB_IDLE,&p->animator,true,0);RSDK.PlaySfx(Player->sfxGrab,false,255);}
    }
    if(climbing&&climbEdge)ny=CLAMP(ny,fixed(-top),fixed(worldH-bottom));
    if(bossArenaLocked()){
        int bounded=CLAMP(nx,fixed(arenaLockLeft-left),fixed(arenaLockRight-right));if(bounded!=nx){nx=bounded;p->velocity.x=p->groundVel=0;}
    }else if(wrapScreen){
        int edgeL=0,edgeR=fixed(worldW),span=edgeR-edgeL;
        if(nx<edgeL || nx>edgeR){while(nx<edgeL)nx+=span;while(nx>edgeR)nx-=span;standingWindow=NULL;supportY=-1;}
    }else{
        if(nx<fixed(-left)){nx=fixed(-left);p->velocity.x=p->groundVel=0;}
        if(nx>fixed(worldW-right)){nx=fixed(worldW-right);p->velocity.x=p->groundVel=0;}
    }
    p->position.x=nx;p->position.y=ny;
    if(land){
        if(!p->onGround)p->groundVel=p->velocity.x;
        p->onGround=true;p->velocity.y=0;p->angle=landAngle;p->rotation=landAngle*2;if(!nativeSupport||landedWindow)p->collisionMode=0;
        standingWindow=landedWindow;standingRect=landedRect;
        supportY=nativeSupport&&!landedWindow?-1:(ny>>16)+bottom;supportLeft=landL;supportRight=landR;
    }else{
        // Mania solid objects may have grounded the player earlier in this frame.
        if(p->onGround && p->collisionFlagV&1){p->onGround=true;}
        else p->onGround=false;
        standingWindow=NULL;
        supportY=-1;
    }
    if(landedWindow&&land){contactSurface=dummyPhysicsSurface(landedWindow);contactFace=0;contactSpeed=incomingY;}
    if(!contactSurface&&land&&!landedWindow&&!nativeSupport&&!boss.kind){for(int n=0;n<desktopDisplayCount;n++){Surface*s=dummyDesktopSurface(n);if(s&&(p->position.x>>16)>=s->l&&(p->position.x>>16)<s->rgt&&abs((p->position.y>>16)+bottom-s->t)<=1){contactSurface=s;contactFace=0;contactSpeed=incomingY;break;}}}
    if(contactSurface)dummyPhysicsContact(p,contactSurface,contactFace,contactSpeed);
}
static void desktopMoveImpl(EntityPlayer*p,Hitbox*outer,Hitbox*inner)
{
    dummyPhysicsRestore(p);if(p->state==dummyStickyState)return;if(Desktop_SPZScriptOwns(p)){if(Desktop_SPZLottoGrounded(p)){p->velocity.x=p->groundVel;p->velocity.y=0;}else p->onGround=false;p->position.x+=p->velocity.x;p->position.y+=p->velocity.y;standingWindow=NULL;supportY=-1;return;}
    int wallPreviousX=p->position.x;
    if(erzPlayerMove(p))return;
    if(gunnerPlayerMove(p,outer,inner))return;
    if(uberPlayerMove(p,outer,inner))return;
    if(megaPlayerMove(p,outer,inner))return;
    if(laundroPlayerMove(p,outer,inner))return;
    if(phantomPlayerMove(p,outer,inner))return;
    if(Desktop_PlayerInHand(p))return;
    metalWallEscape(p);
    int oi=opponentIndexFor(p);if(oi>=0)opponents[oi].flightContact=p->superState==SUPERSTATE_SUPER&&p->state==ERZStart_State_PlayerSuperFly;
    opponentPreciseFlight(p);
    if(Desktop_PlayerPhases(p)){
        p->tileCollisions=TILECOLLISION_NONE;p->angle=p->rotation=p->collisionMode=0;
        if(p->onGround)p->velocity.x=p->groundVel;
        p->position.x+=p->velocity.x;p->position.y+=p->velocity.y;
        int h=displayDesktopFloorAt(playerFloorX(p->position.x>>16),((p->position.y-p->velocity.y)>>16)+outer->bottom-2,(p->position.y>>16)+outer->bottom+1,NULL,NULL);int floor=boss.kind?fixed(worldH-outer->bottom):h>=0?fixed(h-outer->bottom):0x30000000;
        if(p->velocity.y>=0&&p->position.y>=floor){p->position.y=floor;p->velocity.y=0;if(!p->onGround)p->groundVel=p->velocity.x;p->onGround=true;if(p->nextGroundState){p->state=p->nextGroundState;p->nextGroundState=StateMachine_None;}}
        else p->onGround=false;
if(wrapScreen&&!bossArenaLocked()){int span=fixed(worldW);while(p->position.x<0)p->position.x+=span;while(p->position.x>=span)p->position.x-=span;}metalWallBarrier(p,wallPreviousX);return;}
    if(p==player()){playerMove(p,outer,inner);metalWallBarrier(p,wallPreviousX);return;}
    // The buddy keeps its own floor/window support; it must not overwrite the leader's.
    int id=CLAMP(p->playerID,0,DESKTOP_ACTOR_COUNT-1);
    HWND mainWindow=standingWindow;RECT mainRect=standingRect;int mainY=supportY,mainL=supportLeft,mainR=supportRight;
    standingWindow=supportWindows[id];standingRect=supportRects[id];supportY=supportYs[id];supportLeft=supportLs[id];supportRight=supportRs[id];
    playerMove(p,outer,inner);
    supportWindows[id]=standingWindow;supportRects[id]=standingRect;supportYs[id]=supportY;supportLs[id]=supportLeft;supportRs[id]=supportRight;
    standingWindow=mainWindow;standingRect=mainRect;supportY=mainY;supportLeft=mainL;supportRight=mainR;metalWallBarrier(p,wallPreviousX);
}
void Desktop_Move(EntityPlayer*p,Hitbox*outer,Hitbox*inner){int slot=RSDK.GetEntitySlot(p);DesktopClimbContext saved=climbRead();if(slot>0&&slot<DESKTOP_ACTOR_COUNT)climbWrite(characterClimbs[slot]);encounterConstrain(p,outer);if(!editorCorkscrewMove(p))desktopMoveImpl(p,outer,inner);encounterConstrain(p,outer);if(slot>0&&slot<DESKTOP_ACTOR_COUNT){characterClimbs[slot]=climbRead();climbWrite(saved);}}
void Desktop_BallMove(EntityCheckerBall *ball)
{
    if(!ready){RSDK.ProcessObjectMovement(ball,&CheckerBall->outerBox,&CheckerBall->innerBox);return;}
    // A ball has its own entity layout. Keep its rolling logic, replacing only tile movement.
    int radius=22,x=ball->position.x,y=ball->position.y;
    ball->velocity.x=CLAMP(ball->velocity.x,-fixed(24),fixed(24));
    ball->velocity.y=CLAMP(ball->velocity.y,-fixed(24),fixed(24));
    int nx=x+ball->velocity.x,ny=y+ball->velocity.y,land=0;
    if(ball->velocity.y>=0 && ny>=fixed(worldH-radius)){ny=fixed(worldH-radius);land=1;}
    for(int i=0;i<surfaceCount;i++){
        Surface *s=&surfaces[i];int l=fixed(s->l),r=fixed(s->rgt),t=fixed(s->t),b=fixed(s->b),rad=fixed(radius);
        if(surfaceFaceSolid(s,0)&&ball->velocity.y>=0 && nx+rad>l && nx-rad<r && y+rad<=t+fixed(2) && ny+rad>=t){
            if(!land || t-rad<ny){ny=t-rad;land=1;}
        }
        if(ny+rad>t+fixed(2) && ny-rad<b-fixed(2)){
            if(surfaceFaceSolid(s,2)&&ball->velocity.x>0 && x+rad<=l && nx+rad>l){nx=l-rad;ball->velocity.x=ball->groundVel=0;}
            if(surfaceFaceSolid(s,3)&&ball->velocity.x<0 && x-rad>=r && nx-rad<r){nx=r+rad;ball->velocity.x=ball->groundVel=0;}
        }
        if(surfaceFaceSolid(s,1)&&ball->velocity.y<0 && nx+rad>l && nx-rad<r && y-rad>=b && ny-rad<b){ny=b+rad;ball->velocity.y=0;}
    }
    if(editorFloor && ball->velocity.y>=0){int height,angle;if(editorFloor(nx>>16,(y>>16)+radius-2,(ny>>16)+radius+2,0,&height,&angle)){int candidate=fixed(height-radius);if(!land||candidate<ny){ny=candidate;land=1;}}}
    if(!objectWraps((Entity*)ball)){if(nx<fixed(radius)){nx=fixed(radius);ball->velocity.x=ball->groundVel=0;}
    if(nx>fixed(worldW-radius)){nx=fixed(worldW-radius);ball->velocity.x=ball->groundVel=0;}}
    if(ny<fixed(radius)){ny=fixed(radius);ball->velocity.y=0;}
    ball->position.x=nx;ball->position.y=ny;
    ball->onGround=land;ball->angle=ball->rotation=ball->collisionMode=0;
    if(land){ball->velocity.y=0;ball->groundVel=ball->velocity.x;}
}













