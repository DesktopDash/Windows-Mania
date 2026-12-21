// Native scenery adds scrollSpeed after this frame's phase normalization.
// Permit that single pending step; the next frame normalizes it again.
static int backgroundTestPhaseInvalid(EntityParallaxSprite*e){
 if(e->loopPoint.x<=0)return 0;int64_t step=e->scrollSpeed.x;if(step<0)step=-step;
 return (int64_t)e->scrollPos.x < -step || (int64_t)e->scrollPos.x >= (int64_t)e->loopPoint.x+step;
}
static const int backgroundActs[]={0,1,2,3,4,5,6,7,8,9,10,11,13,14,15,16,17,19,20,21,22,24,25,26,27};
#define BACKGROUND_COUNT ((int)(sizeof(backgroundActs)/sizeof(backgroundActs[0])))
static int backgroundScrollMode,backgroundTestLaunchFailures;
static int keepBackgroundAfterExit,backgroundOnly,backgroundExitForced;static HANDLE backgroundRetainedEvent;
static HANDLE backgroundTravelMap;static volatile LONG*backgroundTravel;static int backgroundTravelValue,backgroundLastX,backgroundHaveX;
static int backgroundEnabled,backgroundSelection,backgroundRotation,backgroundMinutes=10,backgroundMusic;
static int backgroundBag[BACKGROUND_COUNT],backgroundBagIndex=BACKGROUND_COUNT;
static ULONGLONG backgroundDeadline,backgroundLoadingStarted;static int backgroundVisibleSelection;
static HANDLE backgroundProcess,backgroundJob,backgroundOldProcess,backgroundOldJob,backgroundReadyEvent,backgroundHostMap;static HWND backgroundHost,backgroundIcons;
static const char*(*backgroundFolder)(int),*(*backgroundScene)(int);
#define BACKGROUND_FRAME_CAPACITY (1280*1200)
static HANDLE backgroundFramesPending,backgroundFramesActive;
static LONG *backgroundPixelsPending,*backgroundPixelsActive;static LONG backgroundFrameSequence;
static ULONGLONG backgroundRetryAt,backgroundFrameSeenAt;static int backgroundFailures;
static void backgroundFrameRelease(HANDLE*map,LONG**view){if(*view){UnmapViewOfFile(*view);*view=NULL;}if(*map){CloseHandle(*map);*map=NULL;}}
static int backgroundFramePresentMap(LONG*view,LONG*last){
    if(!view)return 0;LONG seq=view[1];if(!seq)return 0;if(seq==*last){int(*maintain)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceMaintain");return maintain?maintain():0;}MemoryBarrier();int front=view[0];if(front<0||front>1)return 0;int w=view[2+front*2],h=view[3+front*2];
    if(w<=0||h<=0||w*h>BACKGROUND_FRAME_CAPACITY)return 0;
    static unsigned*copy;static int capacity;if(w*h>capacity){unsigned*next=realloc(copy,w*h*4);if(!next)return 0;copy=next;capacity=w*h;}
    memcpy(copy,(unsigned*)(view+6)+front*BACKGROUND_FRAME_CAPACITY,w*h*4);MemoryBarrier();if(seq!=view[1])return 0;
    static int(*show)(int,int,const void*);if(!show)show=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceFrame");int painted=show&&show(w,h,copy);*last=seq;return painted;
}
static void backgroundFramePresent(void){LONG before=backgroundFrameSequence;backgroundFramePresentMap(backgroundPixelsActive,&backgroundFrameSequence);if(before!=backgroundFrameSequence)backgroundFrameSeenAt=GetTickCount64();}
static int backgroundMode(void){return getenv("DESKTOP_MANIA_BACKGROUND")!=NULL;}
static long long backgroundScaleRemainder;
static void backgroundTrackMovement(void){
    if(!backgroundTravel){char name[96];snprintf(name,sizeof(name),"Local\\DesktopManiaTravel_%lu",GetCurrentProcessId());backgroundTravelMap=CreateFileMappingA(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,4,name);if(backgroundTravelMap)backgroundTravel=MapViewOfFile(backgroundTravelMap,FILE_MAP_ALL_ACCESS,0,0,4);}
    int x=player()->position.x,desktop=!Desktop_BackgroundPlayerTransported();
    if(desktop&&backgroundHaveX&&!dragging&&!respawnTimer&&!gameOver){int delta=x-backgroundLastX,wrap=fixed(worldW);if(delta>wrap/2)delta-=wrap;if(delta<-wrap/2)delta+=wrap;delta+=gunnerBackgroundTravel();long long scaled=(long long)delta*gameScalePercent+backgroundScaleRemainder;delta=(int)(scaled/100);backgroundScaleRemainder=scaled%100;backgroundTravelValue=((unsigned)backgroundTravelValue+delta)&0x7fffffff;}
    backgroundLastX=x;backgroundHaveX=desktop;if(backgroundTravel)*backgroundTravel=backgroundTravelValue;
}
static void backgroundSaveInt(const char*key,int value){if(!testMode){char text[32];snprintf(text,sizeof(text),"%d",value);WritePrivateProfileStringA("Desktop",key,text,settingsFile);}}
static void(*backgroundCleanTiles)(void);
static void backgroundDrawStart(void){if(backgroundCleanTiles)backgroundCleanTiles();if(CPZSetup||HCZSetup)Water_DrawHook_ApplyWaterPalette();if(LRZ1Setup)LRZ1Setup_DrawHook_ApplyBGSmoothing();if(TMZ2Setup)TMZ2Setup_DrawHook_ApplyDynTilesPalette();}
static int backgroundMusicMatching(void){return backgroundEnabled&&backgroundMusic;}
static void backgroundChildTick(void){
    static int prepared;static void(*tick)(void);
    const char*requested=getenv("DESKTOP_MANIA_BACKGROUND_FOLDER");if(!prepared&&requested&&!RSDK.CheckSceneFolder(requested))return;

    if(!prepared){
        if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&HeavyRider){FILE*f=fopen("background-rider.log","w");if(f){for(int s=0;s<ENTITY_COUNT;s++){Entity*e=RSDK_GET_ENTITY_GEN(s);if(e->classID==HeavyRider->classID)fprintf(f,"RIDER %d type=%d pos=%d,%d\n",s,((EntityHeavyRider*)e)->type,e->position.x>>16,e->position.y>>16);if(Flamethrower&&e->classID==Flamethrower->classID)fprintf(f,"FLAME %d dir=%d pos=%d,%d range=%d spread=%d duration=%d\n",s,((EntityFlamethrower*)e)->orientation,e->position.x>>16,e->position.y>>16,((EntityFlamethrower*)e)->maxDist,((EntityFlamethrower*)e)->spread,((EntityFlamethrower*)e)->duration);}fclose(f);}}
        if(!Player||player()->classID!=Player->classID)return;
        if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&Music){FILE*f=fopen("background-music.log","w");if(f){for(int n=0;n<16;n++)fprintf(f,"TRACK %d %s %u\n",n,Music->trackNames[n],Music->trackLoops[n]);fclose(f);}}
        if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&DERobot){FILE*f=fopen("background-assembly.log","w");if(f){for(int s=0;s<ENTITY_COUNT;s++){EntityDERobot*d=RSDK_GET_ENTITY(s,DERobot);if(d->classID==DERobot->classID)fprintf(f,"PART slot=%d ani=%d frame=%d pos=%d,%d direction=%d fx=%d group=%d\n",s,d->aniID,d->frameID,d->position.x>>16,d->position.y>>16,d->direction,d->drawFX,d->drawGroup);}fclose(f);}}
        EntityCamera*camera=player()->camera;if(camera&&camera->classID==Camera->classID)Camera_SetCameraBounds(camera);
        if(BGSwitch&&camera){
            // Resolve the authored region first. Calling every distant switch
            // also executes intermediate callbacks, exposing alternative layers.
            int id=BGSwitch->layerIDs[0];
            foreach_all(BGSwitch,region){if(abs(camera->position.x-region->position.x)<region->size.x&&abs(camera->position.y-region->position.y)<region->size.y&&region->bgID<LAYER_COUNT)id=region->bgID;}
            BGSwitch->screenID=0;BGSwitch->layerIDs[0]=BGSwitch->layerIDs[4]=id;
            StateMachine_Run(BGSwitch->switchCallback[id]);
        }
        if(TMZ1Setup&&TMZ1Setup->stageState!=TMZ1_STAGESTATE_LIFT){Entity*saved=SceneInfo->entity;uint16 slot=SceneInfo->entitySlot;EntityTMZ1Setup*setup=CREATE_ENTITY(TMZ1Setup,NULL,0,0);SceneInfo->entity=(Entity*)setup;SceneInfo->entitySlot=RSDK.GetEntitySlot(setup);if(ScreenInfo->position.y+ScreenInfo->center.y>4192)TMZ1Setup_State_ShowCityBG();else TMZ1Setup_State_ShowSkyBG();SceneInfo->entity=saved;SceneInfo->entitySlot=slot;}
        void(*prepare)(int,int,int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundPrepare");
        tick=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundTick");
        if(!prepare||!tick){ExitProcess(1);return;}
        if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")){FILE*f=fopen("background-placement.log","w");if(f){for(int n=0;n<3;n++){TileLayer*l=RSDK.GetTileLayer(n);fprintf(f,"NATIVE layer=%d sourceY=%d scroll=%d factor=%d\n",n,(l->scrollPos>>16)+(ScreenInfo->position.y*l->parallaxFactor>>8),l->scrollPos>>16,l->parallaxFactor);}if(ParallaxSprite){foreach_all(ParallaxSprite,scenery){fprintf(f,"SPRITE ani=%d pos=%d,%d factor=%d,%d loop=%d,%d\n",scenery->aniID,scenery->position.x>>16,scenery->position.y>>16,scenery->parallaxFactor.x,scenery->parallaxFactor.y,scenery->loopPoint.x>>16,scenery->loopPoint.y>>16);}}fclose(f);}}
        // Scenery sprites must receive the same vertical translation as the city tiles.
        int sceneryNativeScroll=RSDK.GetTileLayer(MSZSetup?0:1)->scrollPos;
        prepare(Zone->fgLayer[0],Zone->fgLayer[1],ScreenInfo->position.x,ScreenInfo->position.y);prepared=1;
        if((SPZ1Setup||MSZSetup)&&ParallaxSprite){int shift=sceneryNativeScroll-RSDK.GetTileLayer(MSZSetup?0:1)->scrollPos;foreach_all(ParallaxSprite,scenery){scenery->position.y+=shift;}if(getenv("DESKTOP_MANIA_BACKGROUND_TEST")){FILE*f=fopen("background-placement.log","a");if(f){fprintf(f,"ALIGN sceneryShift=%d\n",shift>>16);fclose(f);}}}

        if(OOZSetup&&RSDK.CheckSceneFolder("OOZ2")){foreach_all(ParallaxSprite,scenery){scenery->position.y+=fixed(352);}}
        if(CPZSetup||HCZSetup){RSDK.SetDrawGroupProperties(0,false,Water_DrawHook_ApplyWaterPalette);RSDK.SetDrawGroupProperties(Zone->hudDrawGroup,false,Water_DrawHook_RemoveWaterPalette);}
        if(LRZ1Setup)RSDK.SetDrawGroupProperties(0,false,LRZ1Setup_DrawHook_ApplyBGSmoothing);
        if(SSZ2Setup&&!(SceneInfo->filter&FILTER_ENCORE))RSDK.SetDrawGroupProperties(1,false,SSZ2Setup_DrawHook_PrepareDrawingFX);
        if(TMZ2Setup)RSDK.SetDrawGroupProperties(1,false,TMZ2Setup_DrawHook_RemoveDynTilesPalette);
        backgroundCleanTiles=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundCleanTiles");RSDK.SetDrawGroupProperties(0,false,backgroundDrawStart);
    }
    tick();
    if(OOZSetup&&ParallaxSprite&&getenv("DESKTOP_MANIA_BACKGROUND_TEST")&&!(Zone->timer%60)){
        int emitters=0,particles=0,alphaMin=256,alphaMax=0,phase=0;
        foreach_all(ParallaxSprite,scenery){if(scenery->attribute==PARALLAXSPRITE_ATTR_EMITTER){emitters++;phase=scenery->scrollPos.x>>16;}if(scenery->attribute==PARALLAXSPRITE_ATTR_PARTICLE){particles++;alphaMin=MIN(alphaMin,scenery->alpha);alphaMax=MAX(alphaMax,scenery->alpha);}}
        FILE*f=fopen("background-steam.log","a");if(f){fprintf(f,"STEAM tick=%d emitters=%d particles=%d alpha=%d..%d phase=%d\n",Zone->timer,emitters,particles,alphaMin,alphaMax,phase);fclose(f);}
    }
    static int(*step)(void);if(!step)step=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundCameraStep");
    if(step&&ParallaxSprite){int delta=step();foreach_all(ParallaxSprite,scenery){if(scenery->loopPoint.x>0){int64_t phase=(int64_t)scenery->scrollPos.x+(int64_t)delta*scenery->parallaxFactor.x/65536;int64_t period=scenery->loopPoint.x;scenery->scrollPos.x=(int32)((phase%period+period)%period);}}}
    static int soaked;
    const char*soak=getenv("DESKTOP_MANIA_BACKGROUND_SOAK");
    if(!soaked&&soak&&getenv("DESKTOP_MANIA_BACKGROUND_TEST")){
        soaked=1;int count=CLAMP(atoi(soak),1,432000);void(*autoScroll)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSoakStep");
        Entity*saved=SceneInfo->entity;uint16 savedSlot=SceneInfo->entitySlot;
        for(int n=0;n<count;n++){
            Zone->timer=(Zone->timer+1)&0x7fff;tick();if(autoScroll)autoScroll();
            if(OOZSetup)OOZSetup_StaticUpdate();if(MMZSetup)MMZSetup_StaticUpdate();
            if(ParallaxSprite){int delta=step?step():0;for(int slot=0;slot<ENTITY_COUNT;slot++){
                EntityParallaxSprite*e=RSDK_GET_ENTITY(slot,ParallaxSprite);if(e->classID!=ParallaxSprite->classID)continue;
                if(e->loopPoint.x>0){int64_t phase=(int64_t)e->scrollPos.x+(int64_t)delta*e->parallaxFactor.x/65536,period=e->loopPoint.x;e->scrollPos.x=(int32)((phase%period+period)%period);}
                SceneInfo->entity=(Entity*)e;SceneInfo->entitySlot=slot;ParallaxSprite_Update();
            }}
        }
        SceneInfo->entity=saved;SceneInfo->entitySlot=savedSlot;
        int particles=0,invalid=0,pendingWrap=0;if(ParallaxSprite){foreach_all(ParallaxSprite,e){if(e->attribute==PARALLAXSPRITE_ATTR_PARTICLE){particles++;if(e->alpha<=0||e->alpha>256)invalid++;}if(backgroundTestPhaseInvalid(e))invalid++;else if(e->loopPoint.x>0&&(e->scrollPos.x<0||e->scrollPos.x>=e->loopPoint.x))pendingWrap++;}}
        FILE*f=fopen("background-soak.log","w");if(f){fprintf(f,"SOAK ticks=%d simulatedSeconds=%d particles=%d invalid=%d pendingWrap=%d scene=%s\n",count,count/60,particles,invalid,pendingWrap,OOZSetup?"Oil Ocean":"Metallic Madness");if(ParallaxSprite){foreach_all(ParallaxSprite,e){if((e->attribute==PARALLAXSPRITE_ATTR_PARTICLE&&(e->alpha<=0||e->alpha>256))||backgroundTestPhaseInvalid(e))fprintf(f,"SOAKDETAIL slot=%d attribute=%d alpha=%d phase=%d period=%d active=%d\n",RSDK.GetEntitySlot(e),e->attribute,e->alpha,e->scrollPos.x,e->loopPoint.x,e->active);}}fclose(f);}
    }

}
static void backgroundRetireOld(void){if(backgroundOldJob){CloseHandle(backgroundOldJob);backgroundOldJob=NULL;}if(backgroundOldProcess){CloseHandle(backgroundOldProcess);backgroundOldProcess=NULL;}}
static void backgroundNote(const char*note){logLine(note);FILE*f=fopen("background-events.log","a");if(f){fprintf(f,"tick=%llu %s\n",(unsigned long long)GetTickCount64(),note);fclose(f);}}
static void backgroundSurfaceMaintenance(void){if(backgroundEnabled){int(*maintain)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceMaintain");if(maintain)maintain();}}
static void backgroundStop(void){
    backgroundRetryAt=backgroundFrameSeenAt=backgroundLoadingStarted=0;backgroundFailures=0;
    backgroundRetireOld();backgroundFrameRelease(&backgroundFramesPending,&backgroundPixelsPending);backgroundFrameRelease(&backgroundFramesActive,&backgroundPixelsActive);void(*hide)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceHide");if(hide)hide();backgroundHost=backgroundIcons=NULL;if(backgroundHostMap){CloseHandle(backgroundHostMap);backgroundHostMap=NULL;}if(backgroundReadyEvent){CloseHandle(backgroundReadyEvent);backgroundReadyEvent=NULL;}

    if(backgroundJob){CloseHandle(backgroundJob);backgroundJob=NULL;}
    if(backgroundProcess){CloseHandle(backgroundProcess);backgroundProcess=NULL;}
}
static void backgroundMatchMusic(void){if(lifecycleMode)return;if(backgroundEnabled&&backgroundMusic)selectTrack(backgroundSelection);}
static void backgroundStart(void){
    if(!backgroundEnabled||!backgroundFolder||!backgroundScene){backgroundStop();return;}
    backgroundRetryAt=0;
    if(backgroundOldProcess){if(backgroundJob)CloseHandle(backgroundJob);if(backgroundProcess)CloseHandle(backgroundProcess);}else{backgroundOldProcess=backgroundProcess;backgroundOldJob=backgroundJob;}
    backgroundFrameRelease(&backgroundFramesPending,&backgroundPixelsPending);backgroundProcess=backgroundJob=NULL;if(backgroundHostMap){CloseHandle(backgroundHostMap);backgroundHostMap=NULL;}if(backgroundReadyEvent){CloseHandle(backgroundReadyEvent);backgroundReadyEvent=NULL;}

    int act=backgroundActs[backgroundSelection];char exe[MAX_PATH],command[1024],pid[32];GetModuleFileNameA(NULL,exe,sizeof(exe));
    snprintf(command,sizeof(command),"\"%s\" stage=%s;scene=%s;filter=1;",exe,backgroundFolder(act),backgroundScene(act));
    snprintf(pid,sizeof(pid),"%lu",GetCurrentProcessId());
    SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND","1");SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_PARENT",pid);char scrolling[16];snprintf(scrolling,sizeof(scrolling),"%d",backgroundScrollMode);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_SCROLL",scrolling);
    static unsigned launchSerial;char frameName[128];snprintf(frameName,sizeof(frameName),"Local\\DesktopManiaFrames_%lu_%u",GetCurrentProcessId(),++launchSerial);
    backgroundFramesPending=CreateFileMappingA(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,6*sizeof(LONG)+2*BACKGROUND_FRAME_CAPACITY*4,frameName);if(backgroundFramesPending)backgroundPixelsPending=MapViewOfFile(backgroundFramesPending,FILE_MAP_ALL_ACCESS,0,0,0);
    SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_FRAMES",frameName);
    char hostText[48],iconsText[48];snprintf(hostText,sizeof(hostText),"%llu",(unsigned long long)(uintptr_t)backgroundHost);snprintf(iconsText,sizeof(iconsText),"%llu",(unsigned long long)(uintptr_t)backgroundIcons);
    SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_HOST",hostText);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_ICONS",iconsText);
    SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_FOLDER",backgroundFolder(act));SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_SCENE",backgroundScene(act));
    STARTUPINFOA si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof(si);si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
    BOOL ok;if(testMode&&backgroundTestLaunchFailures>0){backgroundTestLaunchFailures--;ok=FALSE;}else ok=CreateProcessA(exe,command,NULL,NULL,FALSE,CREATE_NO_WINDOW|CREATE_SUSPENDED,NULL,NULL,&si,&pi);
    SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND",NULL);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_PARENT",NULL);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_SCROLL",NULL);
    SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_FRAMES",NULL);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_HOST",NULL);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_ICONS",NULL);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_FOLDER",NULL);SetEnvironmentVariableA("DESKTOP_MANIA_BACKGROUND_SCENE",NULL);
    if(ok){
        backgroundJob=CreateJobObjectA(NULL,NULL);JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if(backgroundJob&&SetInformationJobObject(backgroundJob,JobObjectExtendedLimitInformation,&limits,sizeof(limits))&&AssignProcessToJobObject(backgroundJob,pi.hProcess)){
            backgroundProcess=pi.hProcess;backgroundLoadingStarted=GetTickCount64();char eventName[96];snprintf(eventName,sizeof(eventName),"Local\\DesktopManiaBgReady_%lu",pi.dwProcessId);backgroundReadyEvent=CreateEventA(NULL,TRUE,FALSE,eventName);snprintf(eventName,sizeof(eventName),"Local\\DesktopManiaBgHost_%lu",pi.dwProcessId);backgroundHostMap=CreateFileMappingA(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,3*sizeof(uintptr_t),eventName);ResumeThread(pi.hThread);
        }else{TerminateProcess(pi.hProcess,1);CloseHandle(pi.hProcess);if(backgroundJob)CloseHandle(backgroundJob);backgroundJob=NULL;ok=FALSE;}
        CloseHandle(pi.hThread);
    }
    if(!ok){if(backgroundOldProcess){backgroundProcess=backgroundOldProcess;backgroundJob=backgroundOldJob;backgroundOldProcess=backgroundOldJob=NULL;}backgroundFrameRelease(&backgroundFramesPending,&backgroundPixelsPending);if(backgroundReadyEvent){CloseHandle(backgroundReadyEvent);backgroundReadyEvent=NULL;}if(backgroundHostMap){CloseHandle(backgroundHostMap);backgroundHostMap=NULL;}backgroundLoadingStarted=0;backgroundFailures++;backgroundRetryAt=GetTickCount64()+(ULONGLONG)CLAMP(backgroundFailures,1,6)*2000;backgroundNote("BACKGROUND renderer launch failed; keeping wallpaper preference and retrying");}
    backgroundDeadline=GetTickCount64()+(ULONGLONG)backgroundMinutes*60000;
}
static void backgroundSelect(int index){backgroundSelection=CLAMP(index,0,BACKGROUND_COUNT-1);backgroundSaveInt("BackgroundAct",backgroundSelection);backgroundBagIndex=BACKGROUND_COUNT;backgroundStart();}
static void backgroundInitialize(void){
    if(overlay)SetTimer(overlay,24042,2000,NULL);
    backgroundFolder=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorActFolder");backgroundScene=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorActScene");
    void(*setPaused)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_SetPaused");if(setPaused)setPaused(0);
    if(testMode)return;
    srand((unsigned)GetTickCount64());
    keepBackgroundAfterExit=GetPrivateProfileIntA("Desktop","KeepBackgroundAfterExit",0,settingsFile)!=0;
    backgroundScrollMode=CLAMP(GetPrivateProfileIntA("Desktop","BackgroundScroll",0,settingsFile),0,6);
    backgroundEnabled=GetPrivateProfileIntA("Desktop","Background",0,settingsFile);backgroundSelection=CLAMP(GetPrivateProfileIntA("Desktop","BackgroundAct",0,settingsFile),0,BACKGROUND_COUNT-1);
    backgroundMusic=GetPrivateProfileIntA("Desktop","BackgroundMusic",1,settingsFile);backgroundRotation=CLAMP(GetPrivateProfileIntA("Desktop","BackgroundRotation",0,settingsFile),0,2);
    WritePrivateProfileStringA("Desktop","BackgroundZoom",NULL,settingsFile);
    if(GetPrivateProfileIntA("Desktop","BackgroundFramingVersion",0,settingsFile)<27){if(backgroundEnabled){backgroundMusic=1;saveOption("BackgroundMusic",1);}backgroundSaveInt("BackgroundFramingVersion",27);}
    int minutes=GetPrivateProfileIntA("Desktop","BackgroundMinutes",10,settingsFile);backgroundMinutes=(minutes==5||minutes==10||minutes==30||minutes==60||minutes==90)?minutes:10;
    backgroundStart();
}
static int backgroundNext(void){
    if(backgroundRotation==1)return (backgroundSelection+1)%BACKGROUND_COUNT;
    if(backgroundBagIndex>=BACKGROUND_COUNT){for(int i=0;i<BACKGROUND_COUNT;i++)backgroundBag[i]=i;for(int i=BACKGROUND_COUNT-1;i>0;i--){int j=rand()%(i+1),tmp=backgroundBag[i];backgroundBag[i]=backgroundBag[j];backgroundBag[j]=tmp;}backgroundBagIndex=0;}
    if(backgroundBag[backgroundBagIndex]==backgroundSelection&&backgroundBagIndex+1<BACKGROUND_COUNT){int tmp=backgroundBag[backgroundBagIndex];backgroundBag[backgroundBagIndex]=backgroundBag[backgroundBagIndex+1];backgroundBag[backgroundBagIndex+1]=tmp;}
    return backgroundBag[backgroundBagIndex++];
}
static void backgroundRotate(void){
    static ULONGLONG nextSurfaceCheck;if(backgroundEnabled&&GetTickCount64()>=nextSurfaceCheck){nextSurfaceCheck=GetTickCount64()+2000;int(*maintain)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceMaintain");if(maintain)maintain();}
    LONG preparedSequence=0;int previouslyVisible=backgroundPixelsActive!=NULL;
    if(backgroundReadyEvent&&WaitForSingleObject(backgroundReadyEvent,0)==WAIT_OBJECT_0&&backgroundFramePresentMap(backgroundPixelsPending,&preparedSequence)){CloseHandle(backgroundReadyEvent);backgroundReadyEvent=NULL;if(backgroundHostMap){uintptr_t*info=MapViewOfFile(backgroundHostMap,FILE_MAP_READ,0,0,3*sizeof(uintptr_t));if(info){backgroundHost=(HWND)info[0];backgroundIcons=(HWND)info[1];UnmapViewOfFile(info);}CloseHandle(backgroundHostMap);backgroundHostMap=NULL;}backgroundFrameRelease(&backgroundFramesActive,&backgroundPixelsActive);backgroundFramesActive=backgroundFramesPending;backgroundPixelsActive=backgroundPixelsPending;backgroundFramesPending=NULL;backgroundPixelsPending=NULL;backgroundFrameSequence=preparedSequence;backgroundFrameSeenAt=GetTickCount64();backgroundFailures=0;backgroundRetireOld();backgroundLoadingStarted=0;int sameAct=previouslyVisible&&backgroundVisibleSelection==backgroundSelection;backgroundVisibleSelection=backgroundSelection;if(!sameAct)backgroundMatchMusic();backgroundNote("BACKGROUND replacement painted; previous renderer retired");if(testMode){uintptr_t(*window)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceWindow");char line[140];snprintf(line,sizeof(line),"BACKGROUND PRESENTER window=%llu act=%d sequence=%ld",(unsigned long long)(window?window():0),backgroundSelection,preparedSequence);logLine(line);}}

    ULONGLONG healthNow=GetTickCount64();
    int stopped=backgroundProcess&&WaitForSingleObject(backgroundProcess,0)==WAIT_OBJECT_0;
    int timedOut=backgroundLoadingStarted&&healthNow-backgroundLoadingStarted>20000;
    if(stopped||timedOut){
        DWORD status=0;if(stopped)GetExitCodeProcess(backgroundProcess,&status);
        char note[180];snprintf(note,sizeof(note),"BACKGROUND renderer failure act=%d exit=%lu loadingTimeout=%d retries=%d; retaining last frame",backgroundSelection,status,timedOut,backgroundFailures);backgroundNote(note);
        if(backgroundOldProcess){
            if(backgroundJob)CloseHandle(backgroundJob);CloseHandle(backgroundProcess);backgroundProcess=backgroundOldProcess;backgroundJob=backgroundOldJob;backgroundOldProcess=backgroundOldJob=NULL;
            if(backgroundReadyEvent){CloseHandle(backgroundReadyEvent);backgroundReadyEvent=NULL;}if(backgroundHostMap){CloseHandle(backgroundHostMap);backgroundHostMap=NULL;}
            backgroundFrameRelease(&backgroundFramesPending,&backgroundPixelsPending);backgroundLoadingStarted=0;backgroundSelection=backgroundVisibleSelection;backgroundSaveInt("BackgroundAct",backgroundSelection);
        }else{
            if(backgroundJob)CloseHandle(backgroundJob);CloseHandle(backgroundProcess);backgroundProcess=backgroundJob=NULL;
            if(backgroundReadyEvent){CloseHandle(backgroundReadyEvent);backgroundReadyEvent=NULL;}
            backgroundFrameRelease(&backgroundFramesPending,&backgroundPixelsPending);backgroundLoadingStarted=0;
        }
        backgroundFailures++;backgroundRetryAt=healthNow+(ULONGLONG)CLAMP(backgroundFailures,1,6)*2000;
    }
    if(backgroundEnabled&&backgroundProcess&&!backgroundLoadingStarted&&!backgroundRetryAt&&backgroundFrameSeenAt&&healthNow-backgroundFrameSeenAt>20000){
        backgroundNote("BACKGROUND frame stream stalled; restarting while retaining last frame");backgroundRetryAt=healthNow;
    }
    if(backgroundEnabled&&backgroundRetryAt&&healthNow>=backgroundRetryAt){backgroundNote("BACKGROUND retrying renderer with current settings");backgroundStart();}
    backgroundFramePresent();
    if(!backgroundEnabled||!backgroundRotation||backgroundLoadingStarted||backgroundRetryAt)return;
    ULONGLONG now=GetTickCount64();if(now<backgroundDeadline)return;
    backgroundSelection=backgroundNext();backgroundSaveInt("BackgroundAct",backgroundSelection);backgroundStart();
}
static void backgroundMenu(HMENU visuals){
    HMENU bg=CreatePopupMenu(),acts=CreatePopupMenu(),rotation=CreatePopupMenu(),interval=CreatePopupMenu();
    AppendMenuA(bg,MF_STRING|(backgroundEnabled?MF_CHECKED:0),24000,"Enabled");
    for(int i=0;i<BACKGROUND_COUNT;){int act=backgroundActs[i];const char*zone=editorActZone(act);HMENU zoneMenu=CreatePopupMenu();do{act=backgroundActs[i];AppendMenuA(zoneMenu,MF_STRING|(backgroundSelection==i?MF_CHECKED:0),24100+i,editorActName(act));i++;}while(i<BACKGROUND_COUNT&&!strcmp(zone,editorActZone(backgroundActs[i])));AppendMenuA(acts,MF_POPUP,(UINT_PTR)zoneMenu,zone);}
    AppendMenuA(bg,MF_POPUP,(UINT_PTR)acts,"Stage / act");const char*names[]={"Off","In order","Shuffle"};for(int i=0;i<3;i++)AppendMenuA(rotation,MF_STRING|(backgroundRotation==i?MF_CHECKED:0),24010+i,names[i]);AppendMenuA(bg,MF_POPUP,(UINT_PTR)rotation,"Automatic rotation");
    const int minutes[]={5,10,30,60,90};for(int i=0;i<5;i++){char label[40];snprintf(label,sizeof(label),"Every %d minutes",minutes[i]);AppendMenuA(interval,MF_STRING|(backgroundMinutes==minutes[i]?MF_CHECKED:0),24020+i,label);}AppendMenuA(bg,MF_POPUP,(UINT_PTR)interval,"Rotation interval");
    HMENU scroll=CreatePopupMenu();const char*scrollNames[]={"Off","Normal running speed","70% running speed","50% running speed","25% running speed","10% running speed","Follow Sonic's movement"};int modes[]={0,1,2,3,5,6,4};for(int n=0;n<7;n++)AppendMenuA(scroll,MF_STRING|(backgroundScrollMode==modes[n]?MF_CHECKED:0),24030+modes[n],scrollNames[n]);AppendMenuA(bg,MF_POPUP,(UINT_PTR)scroll,"Scrolling");
    AppendMenuA(bg,MF_STRING|(backgroundMusic?MF_CHECKED:0),24001,"Match music to background");AppendMenuA(bg,MF_STRING|(keepBackgroundAfterExit?MF_CHECKED:0),27601,"Keep background after exit");AppendMenuA(visuals,MF_POPUP,(UINT_PTR)bg,"Animated stage background");
}
static int backgroundCommand(int cmd){
    if(cmd>=24030&&cmd<=24036){backgroundScrollMode=cmd-24030;backgroundSaveInt("BackgroundScroll",backgroundScrollMode);backgroundStart();return 1;}
    if(cmd==24000){backgroundEnabled=!backgroundEnabled;if(backgroundEnabled){backgroundMusic=1;saveOption("BackgroundMusic",1);}saveOption("Background",backgroundEnabled);backgroundStart();return 1;}
    if(cmd==27601){keepBackgroundAfterExit=!keepBackgroundAfterExit;saveOption("KeepBackgroundAfterExit",keepBackgroundAfterExit);return 1;}
    if(cmd==24001){backgroundMusic=!backgroundMusic;saveOption("BackgroundMusic",backgroundMusic);backgroundMatchMusic();return 1;}
    if(cmd>=24100&&cmd<24100+BACKGROUND_COUNT){backgroundSelect(cmd-24100);return 1;}
    if(cmd>=24010&&cmd<=24012){backgroundRotation=cmd-24010;backgroundBagIndex=BACKGROUND_COUNT;backgroundSaveInt("BackgroundRotation",backgroundRotation);backgroundDeadline=GetTickCount64()+(ULONGLONG)backgroundMinutes*60000;return 1;}
    if(cmd>=24020&&cmd<=24024){int minutes[]={5,10,30,60,90};backgroundMinutes=minutes[cmd-24020];backgroundSaveInt("BackgroundMinutes",backgroundMinutes);backgroundDeadline=GetTickCount64()+(ULONGLONG)backgroundMinutes*60000;return 1;}
    return 0;
}
static int backgroundTestCommand(const char*cmd){
    int mode;if(sscanf(cmd,"backgroundscroll %d",&mode)==1){backgroundCommand(24030+CLAMP(mode,0,6));char line[96];snprintf(line,sizeof(line),"BACKGROUND SCROLL mode=%d",backgroundScrollMode);logLine(line);return 1;}
    if(!strncmp(cmd,"backgroundtoggle",16)){backgroundCommand(24000);return 1;}
    if(!strncmp(cmd,"backgroundmenureport",20)){HMENU root=CreatePopupMenu();backgroundMenu(root);HMENU bg=GetSubMenu(root,0);for(int n=0;n<GetMenuItemCount(bg);n++){char label[120],line[180];GetMenuStringA(bg,n,label,sizeof(label),MF_BYPOSITION);snprintf(line,sizeof(line),"BACKGROUND MENU %s",label);logLine(line);}DestroyMenu(root);return 1;}
    if(!strncmp(cmd,"backgroundpersist",17)){int old=testMode;testMode=0;saveOption("Background",0);backgroundSaveInt("BackgroundAct",24);backgroundSaveInt("BackgroundRotation",2);backgroundSaveInt("BackgroundMinutes",90);backgroundInitialize();testMode=old;char line[120];snprintf(line,sizeof(line),"BACKGROUND PROFILE act=%d rotation=%d minutes=%d enabled=%d",backgroundSelection,backgroundRotation,backgroundMinutes,backgroundEnabled);logLine(line);return 1;}
    int a,b;
    if(sscanf(cmd,"backgroundstartfail %d",&a)==1){backgroundTestLaunchFailures=a;backgroundStart();return 1;}
    if(sscanf(cmd,"backgroundfault %d",&a)==1){int(*fault)(int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceFaultTest");if(fault)fault(a);return 1;}
    if(!strncmp(cmd,"backgroundsurface",17)){int(*status)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceStatus");char note[120];snprintf(note,sizeof(note),"BACKGROUND SURFACE healthy=%d sequence=%ld",status?status():0,backgroundFrameSequence);logLine(note);return 1;}
    if(sscanf(cmd,"backgroundselect %d",&a)==1){backgroundEnabled=1;backgroundSelect(a);return 1;}
    if(sscanf(cmd,"backgroundrotation %d %d",&a,&b)==2){backgroundRotation=a;backgroundMinutes=b;backgroundDeadline=GetTickCount64()+(ULONGLONG)b*60000;return 1;}
    if(sscanf(cmd,"backgroundmusic %d",&a)==1){backgroundMusic=a;backgroundMatchMusic();return 1;}
    if(!strncmp(cmd,"backgrounddue",13)){backgroundDeadline=1;backgroundRotate();return 1;}
    if(!strncmp(cmd,"backgroundstalltest",19)){
        DWORD pid=backgroundProcess?GetProcessId(backgroundProcess):0;HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);THREADENTRY32 entry={0};entry.dwSize=sizeof(entry);
        if(snapshot!=INVALID_HANDLE_VALUE){if(Thread32First(snapshot,&entry))do{if(pid&&entry.th32OwnerProcessID==pid){HANDLE thread=OpenThread(THREAD_SUSPEND_RESUME,FALSE,entry.th32ThreadID);if(thread){SuspendThread(thread);CloseHandle(thread);}}}while(Thread32Next(snapshot,&entry));CloseHandle(snapshot);}
        if(backgroundPixelsActive)backgroundFrameSequence=backgroundPixelsActive[1];backgroundFrameSeenAt=GetTickCount64()-21000;backgroundRotate();return 1;
    }
    if(!strncmp(cmd,"backgroundcrashtest",19)){if(backgroundProcess)TerminateProcess(backgroundProcess,37);return 1;}
    if(!strncmp(cmd,"backgroundhosttest",18)){int(*breakHost)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_BackgroundSurfaceRecoverTest");char line[100];snprintf(line,sizeof(line),"BACKGROUND HOST destroyed=%d",breakHost?breakHost():0);logLine(line);return 1;}
    if(!strncmp(cmd,"backgroundoff",13)){backgroundEnabled=0;backgroundStop();return 1;}
    if(!strncmp(cmd,"backgroundreport",16)){char line[200];snprintf(line,sizeof(line),"BACKGROUND enabled=%d act=%d rotation=%d minutes=%d music=%d track=%d process=%d sequence=%ld",backgroundEnabled,backgroundSelection,backgroundRotation,backgroundMinutes,backgroundMusic,selectedTrack,backgroundProcess!=NULL,backgroundFrameSequence);logLine(line);return 1;}
    return 0;
}

