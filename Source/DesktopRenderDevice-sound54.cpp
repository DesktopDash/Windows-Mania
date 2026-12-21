extern "C" void Desktop_BackgroundPresent();
extern "C" void Desktop_SetSoundEnabled(int);
void RenderDevice::CopyFrameBuffer(){Desktop_BackgroundPresent();}
static LARGE_INTEGER desktopFrequency;
static double desktopNextFrame, desktopFrameTicks;
static bool desktopTimerPeriod;
static uint16 desktopSheetPalettes[SURFACE_COUNT][256];
static bool desktopSheetPaletteValid[SURFACE_COUNT];
static uint16 desktopSavedPalette[PALETTE_BANK_COUNT][256];
extern "C" void Desktop_CaptureSpritePalette(uint16 id,const uint32*palette){
    if(id>=SURFACE_COUNT || !palette)return;
    for(int c=0;c<256;c++){uint32 rgb=palette[c];desktopSheetPalettes[id][c]=RGB888_TO_RGB565((rgb>>16)&255,(rgb>>8)&255,rgb&255);}
    desktopSheetPaletteValid[id]=true;
}
extern "C" __declspec(dllexport) int Desktop_BeginSpritePalette(const void*value){
    const Animator*anim=(const Animator*)value;if(!anim || !anim->frames || anim->frameID<0 || anim->frameID>=anim->frameCount)return false;
    int sheet=anim->frames[anim->frameID].sheetID;if(sheet>=SURFACE_COUNT || !desktopSheetPaletteValid[sheet])return false;
    memcpy(desktopSavedPalette,fullPalette,sizeof(desktopSavedPalette));
    for(int b=0;b<PALETTE_BANK_COUNT;b++)memcpy(fullPalette[b],desktopSheetPalettes[sheet],256*sizeof(uint16));
    return true;
}
extern "C" __declspec(dllexport) void Desktop_EndSpritePalette(){memcpy(fullPalette,desktopSavedPalette,sizeof(desktopSavedPalette));}
extern "C" __declspec(dllexport) int Desktop_AttachObject(const char*name,const char*folder){
    // External debug items do not load their original StageConfig sound bank.
    if(!strcmp(name,"CircleBumper")){const char*paths[]={"Stage/Bumper.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"WallBumper")){const char*paths[]={"TMZ1/Bouncer.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"SpeedBooster")){const char*paths[]={"Global/Spring.wav","Stage/SpeedBooster.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Grabber")){const char*paths[]={"Global/Grab.wav","Global/Destroy.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Spiny")){const char*paths[]={"Stage/Shot.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Canista")){const char*paths[]={"Stage/Pon.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"MicDrop")){const char*paths[]={"Stage/Electrify.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Woodrow")){const char*paths[]={"Stage/Explosion2.wav","PSZ/Peck.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Dango")){const char*paths[]={"Stage/Bumper3.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Kabasira")){const char*paths[]={"Stage/Pon.wav","Stage/Explosion2.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Blastoid")){const char*paths[]={"Stage/Shot.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Vultron")){const char*paths[]={"MSZ/Vultron.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Octus")){const char*paths[]={"Stage/Shot.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"MatryoshkaBom")){const char*paths[]={"Stage/Explosion.wav","Stage/Button2.wav","Stage/Pon.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"FlasherMKII")){const char*paths[]={"TMZ1/FlasherFlop.wav","TMZ1/FlasherZap.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"HandLauncher")){const char*paths[]={"HCZ/Dunkey.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(folder,"SSZ2")||!strcmp(name,"DDWrecker")){
        const char*common[]={"Stage/BossHit.wav","Stage/Explosion2.wav","Stage/Explosion3.wav","Stage/Explosion4.wav","Stage/Rumble.wav","Stage/Jump2.wav","Global/SpecialRing.wav","Stage/Beep3.wav","Stage/Beep4.wav","Stage/RockemSockem.wav","Stage/Drop.wav","Stage/Impact2.wav","Stage/Assemble.wav","Stage/Rotate.wav","Stage/Sharp.wav"};
        const char*ssz[]={"SSZ2/SSJump.wav","SSZ2/SSDash.wav","SSZ2/SSBoost.wav","SSZ2/SSRebound.wav","SSZ2/SSArm.wav","SSZ2/MSElecPulse.wav","SSZ2/MSBall.wav","SSZ2/MSFireball.wav","SSZ2/MSShoot.wav","SSZ2/MSChargeFire.wav"};
        for(const char*path:common)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);
        if(!strcmp(folder,"SSZ2"))for(const char*path:ssz)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);
    }

    if(!strcmp(folder,"PSZ2")){
        const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","Stage/LedgeBreak.wav","Stage/WindowShatter.wav","PSZ/Freeze.wav","PSZ/ShinobiDefeat.wav","PSZ/ShinobiDropIn.wav","PSZ/ShinobiExplode.wav","PSZ/ShinobiGlitch.wav","PSZ/ShinobiJump.wav","PSZ/ShinobiParry.wav","PSZ/ShinobiSlash.wav","PSZ/ShinobiStick.wav","PSZ/ShinobiThrow.wav"};
        for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);
    }
    if(!strcmp(name,"HeavyMystic")){const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","MSZ/MagicBox.wav","Stage/Clack.wav","Stage/Impact3.wav","Stage/PowerDown.wav","Stage/Pon.wav","Stage/Drop.wav","Stage/Assemble.wav","MSZ/MysticPoof.wav","MSZ/MysticTwinkle.wav","MSZ/MysticHat.wav","MSZ/MysticHatNode.wav","MSZ/MysticBleeps.wav","MSZ/MysticAppearAct1.wav","MSZ/MysticTransform.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"HeavyRider")){const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","LRZ/RiderCharge.wav","LRZ/RiderLaunch.wav","LRZ/RiderSkid.wav","LRZ/RiderJump.wav","LRZ/RiderCheer.wav","Stage/Bumper3.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Flamethrower")){const char*paths[]={"Stage/Flame2.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"Gachapandora")){const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","Stage/Unravel.wav","Stage/Pon.wav","Stage/Fireball.wav","MMZ/Giggle.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"DERobot")){const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","Stage/Impact2.wav","Stage/Targeting1.wav","Stage/LedgeBreak.wav","Stage/Buzzsaw.wav","Stage/Drop.wav","Stage/Button2.wav","Stage/HullClose.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"WeatherMobile")||!strcmp(name,"WeatherTV")){const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","SPZ2/Cloud.wav","SPZ2/Lightning.wav","SPZ2/Sun.wav","SPZ2/Wind.wav","FBZ/Rain.wav","SPZ/TheBuzz.wav","SPZ2/CardAppear.wav","SPZ2/CardFlip.wav","SPZ2/CardSelected.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"HotaruHiWatt")){const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","Stage/Zap.wav","SSZ1/HHWAppear.wav","SSZ1/HHWFlash.wav","SSZ1/HotaruLaser.wav","SSZ1/HotaruAppear.wav","SSZ1/HotaruFly.wav","SSZ1/HHWFlyUp.wav","SSZ1/HHWCharge.wav","SSZ1/HHWLaser.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"HeavyGunner")){const char*paths[]={"Stage/CannonFire.wav","Stage/RocketJet.wav","Stage/BossHit.wav","Stage/Explosion2.wav","Stage/Explosion3.wav","SPZ1/BazookaCharge.wav","SPZ1/BazookaThrow.wav","SPZ1/EggRoboFlyIn.wav","SPZ1/HeliWooshIn.wav","SPZ1/HeliWooshOut.wav","SPZ1/RocketFlip.wav","SPZ1/Rumble.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"PhantomKing")||!strcmp(name,"KleptoMobile")||!strcmp(name,"ERZStart")||!strcmp(name,"PKingAttack")){const char*paths[]={"Stage/BossHit.wav","Stage/Explosion2.wav","SSZ1/Flail.wav","Stage/Whack.wav","Stage/PowerUp.wav","Stage/RocketJet.wav","Stage/ElecPulse.wav","Stage/Clack.wav","ERZ/FlyIn.wav","Stage/HullClose.wav","Stage/Rumble.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    if(!strcmp(name,"PhantomRuby")){const char*paths[]={"Ruby/Attack1_L.wav","Ruby/Attack1_R.wav","Ruby/Attack2_L.wav","Ruby/Attack2_R.wav","Ruby/Attack3_L.wav","Ruby/Attack3_R.wav","Ruby/Attack4_L.wav","Ruby/Attack4_R.wav","Ruby/Attack5_L.wav","Ruby/Attack5_R.wav","Ruby/Attack6_L.wav","Ruby/Attack6_R.wav","Ruby/RedCube_L.wav","Ruby/RedCube_R.wav"};for(const char*path:paths)if(GetSfx(path)==(uint16)-1)LoadSfx((char*)path,4,SCOPE_STAGE);}
    int existing=FindObject(name);if(existing)return existing;
    if(sceneInfo.classCount>=TYPE_COUNT)return -1;
    RETRO_HASH_MD5(hash);GEN_HASH_MD5(name,hash);
    for(int i=0;i<objectClassCount;i++)if(HASH_MATCH_MD5(hash,objectClassList[i].hash)){
        ObjectClass*cls=&objectClassList[i];if(!cls->staticVars)return -1;
        int id=sceneInfo.classCount++;stageObjectIDs[id]=i;
        if(!*cls->staticVars){AllocateStorage((void**)cls->staticVars,cls->staticClassSize,DATASET_STG,true);
            if(!*cls->staticVars){sceneInfo.classCount--;return -1;}
#if RETRO_REV0U
            if(cls->staticLoad)cls->staticLoad(*cls->staticVars);
            else LoadStaticVariables((uint8*)*cls->staticVars,cls->hash,sizeof(Object));
#else
            LoadStaticVariables((uint8*)*cls->staticVars,cls->hash,sizeof(Object));
#endif
        }
        (*cls->staticVars)->classID=id;(*cls->staticVars)->active=ACTIVE_NORMAL;
        char savedFolder[sizeof(sceneInfo.listData[sceneInfo.listPos].folder)];
        memcpy(savedFolder,sceneInfo.listData[sceneInfo.listPos].folder,sizeof(savedFolder));
        snprintf(sceneInfo.listData[sceneInfo.listPos].folder,sizeof(savedFolder),"%s",folder);
        uint16 savedPalette[PALETTE_BANK_COUNT][256];memcpy(savedPalette,fullPalette,sizeof(savedPalette));
        if(cls->stageLoad)cls->stageLoad();
        memcpy(fullPalette,savedPalette,sizeof(savedPalette));memcpy(sceneInfo.listData[sceneInfo.listPos].folder,savedFolder,sizeof(savedFolder));
        return id;
    }
    return -1;
}
extern "C" __declspec(dllexport) const void *Desktop_GetSpriteFrame(const void *value){
    const Animator *anim=(const Animator*)value;
    return anim && anim->frames && anim->frameID>=0 && anim->frameID<anim->frameCount ? &anim->frames[anim->frameID] : nullptr;
}
bool RenderDevice::InitShaders(){shaderCount=1;return true;}
bool RenderDevice::Init(){
    static Display d={1920,1080,60};displayInfo.displays=&d;displayCount=1;
    d.width=GetSystemMetrics(SM_CXVIRTUALSCREEN);d.height=GetSystemMetrics(SM_CYVIRTUALSCREEN);
    viewSize={(float)d.width,(float)d.height};pixelSize={(float)videoSettings.pixWidth,SCREEN_YSIZE};textureSize={SCREEN_XMAX,SCREEN_YSIZE};
    videoSettings.windowState=WINDOWSTATE_ACTIVE;videoSettings.screenCount=1;engine.inFocus=1;
    if(!getenv("DESKTOP_MANIA_BACKGROUND"))InitInputDevices();else {SetScreenSize(0,424,240);Desktop_SetSoundEnabled(0);}AudioDevice::Init();return true;
}
bool RenderDevice::ProcessEvents(){
    MSG m;while(PeekMessage(&m,NULL,0,0,PM_REMOVE)){if(m.message==WM_QUIT){isRunning=false;break;}TranslateMessage(&m);DispatchMessage(&m);}return true;
}
void RenderDevice::InitFPSCap(){
    QueryPerformanceFrequency(&desktopFrequency);LARGE_INTEGER now;QueryPerformanceCounter(&now);
    desktopNextFrame=(double)now.QuadPart;
    // Mania physics always advances at 60 Hz; the shell can present at 30 Hz.
    desktopFrameTicks=(double)desktopFrequency.QuadPart/60.0;
    desktopTimerPeriod=timeBeginPeriod(1)==TIMERR_NOERROR;
}
bool RenderDevice::CheckFPSCap(){
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    if((double)now.QuadPart<desktopNextFrame){Sleep(1);return false;}return true;
}
void RenderDevice::UpdateFPSCap(){
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    desktopNextFrame+=desktopFrameTicks;
    if((double)now.QuadPart-desktopNextFrame>desktopFrameTicks*3)desktopNextFrame=(double)now.QuadPart+desktopFrameTicks;
}
void RenderDevice::Release(bool32){if(desktopTimerPeriod){timeEndPeriod(1);desktopTimerPeriod=false;}}

extern "C" __declspec(dllexport) void Desktop_BossPaletteScope(int begin){static uint16 saved[PALETTE_BANK_COUNT][256];if(begin)memcpy(saved,fullPalette,sizeof(saved));else memcpy(fullPalette,saved,sizeof(saved));}
