// Private PCG stream prevents animation/AI random calls from correlating item choices.
static uint64_t spawnRandomState;
static uint32_t spawnRandomBits(void){if(!spawnRandomState){LARGE_INTEGER t;QueryPerformanceCounter(&t);uint64_t seed=0;HMODULE lib=GetModuleHandleA("advapi32.dll");if(!lib)lib=LoadLibraryA("advapi32.dll");BOOLEAN(WINAPI*entropy)(PVOID,ULONG)=lib?(void*)GetProcAddress(lib,"SystemFunction036"):NULL;if(!entropy||!entropy(&seed,sizeof(seed)))seed=(uint64_t)t.QuadPart^((uint64_t)GetCurrentProcessId()<<32)^GetTickCount64();spawnRandomState=seed|1;}uint64_t old=spawnRandomState;spawnRandomState=old*6364136223846793005ULL+1442695040888963407ULL;uint32_t bits=(uint32_t)(((old>>18)^old)>>27),rot=(uint32_t)(old>>59);return(bits>>rot)|(bits<<((-rot)&31));}
static int spawnChoice(int bound){if(bound<=1)return 0;uint32_t b=bound,threshold=(0U-b)%b,r;do{r=spawnRandomBits();}while(r<threshold);return r%b;}
static int spawnRange(int lo,int hi){return lo+spawnChoice(MAX(1,hi-lo));}
static ULONGLONG nextSpawnDeadline(ULONGLONG old,ULONGLONG now,double seconds){ULONGLONG interval=(ULONGLONG)MAX(100.0,round(seconds*1000.0));return old&&old+interval>now?old+interval:now+interval;}
// Independent random modes. Locations are chosen from a run/jump connectivity graph.
static double randomMonitorSeconds,randomRingSeconds;static int randomMonitorPaused;
static ULONGLONG randomMonitorDeadline,randomRingDeadline,brokenMonitorAt[ENTITY_COUNT];
typedef struct{int x,y,angle,window,reached;} SpawnGround;
static SpawnGround spawnGrounds[1600];static int spawnGroundCount,testSpawnGroundFilter=-100;
static int spawnWrapX(int x){if(wrapScreen){x%=worldW;if(x<0)x+=worldW;}return x;}
static int spawnDistance(int x,int y){return Desktop_WrapDistance(fixed(x-y))>>16;}
static int closedMonitor(EntityItemBox*m){return m->state==ItemBox_State_Idle||m->state==ItemBox_State_Falling||m->state==ItemBox_State_Conveyor;}
void Desktop_MonitorBroken(EntityItemBox*m){if(!ready)return;int slot=RSDK.GetEntitySlot(m);if(slot>=0&&slot<ENTITY_COUNT)brokenMonitorAt[slot]=GetTickCount64();}
static int monitorCleanup(Entity*e,int slot,ULONGLONG now){
    if(!ItemBox||e->classID!=ItemBox->classID){brokenMonitorAt[slot]=0;return 0;}
    EntityItemBox*m=(EntityItemBox*)e;
    if(m->state==ItemBox_State_Break||m->state==ItemBox_State_IconFinish||m->state==ItemBox_State_Broken){
        if(!brokenMonitorAt[slot])brokenMonitorAt[slot]=now;
        if(now-brokenMonitorAt[slot]>=15000){destroyEntity(e);brokenMonitorAt[slot]=0;logLine("BROKEN MONITOR despawned after 15 seconds");return 1;}
    }else brokenMonitorAt[slot]=0;return 0;
}
static int openSpawnPoint(int x,int feet,int clearance,int halfWidth){
    if(x<halfWidth||x>=worldW-halfWidth||feet<clearance||feet>worldH)return 0;
    for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(x+halfWidth>w->l&&x-halfWidth<w->rgt&&feet>w->t+2&&feet-clearance<w->b)return 0;}
    if(editorFloor)for(int side=-1;side<=1;side++){int height,angle;if(editorFloor(x+side*halfWidth,feet-clearance,feet-2,player()->collisionPlane,&height,&angle))return 0;}
    return 1;
}
static void addSpawnGround(int x,int y,int angle,int window){
    if(spawnGroundCount>=1600||!openSpawnPoint(x,y-18,22,10))return;
    for(int n=0;n<spawnGroundCount;n++)if(abs(spawnGrounds[n].x-x)<6&&abs(spawnGrounds[n].y-y)<4)return;
    spawnGrounds[spawnGroundCount++]=(SpawnGround){x,y,angle,window,0};
}
static int spawnJumpPath(SpawnGround*a,SpawnGround*b,double jump,double gravity,double speed){
    int dx=spawnDistance(b->x,a->x),rise=a->y-b->y;
    if(abs(dx)<=20&&abs(rise)<=20)return 1;
    double discriminant=jump*jump-2*gravity*rise;if(discriminant<0)return 0;
    double time=(jump+sqrt(discriminant))/gravity;if(time<=0||abs(dx)>speed*time)return 0;
    for(int step=1;step<8;step++){
        double t=time*step/8.0;int x=spawnWrapX(a->x+dx*step/8),feet=(int)(a->y-jump*t+gravity*t*t/2);
        if(feet<0)continue;if(!openSpawnPoint(x,feet,36,8))return 0;
    }return 1;
}
static void reachableSpawnGrounds(void){
    spawnGroundCount=0;EntityPlayer*p=player();int plane=p->collisionPlane;
    for(int x=24;x<worldW-24;x+=16){
        int floor=displayDesktopFloorAt(x,0,worldH,NULL,NULL);for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar&&displayTaskbarSolid(&w->r)&&x>=w->l&&x<=w->rgt&&(floor<0||w->t<floor))floor=w->t;}if(floor>=0)addSpawnGround(x,floor,0,-1);
        if(editorFloor){int from=0,height,angle;for(int layer=0;layer<16&&from<worldH;layer++){if(!editorFloor(x,from,worldH,plane,&height,&angle))break;addSpawnGround(x,height,angle,-2);from=height+8;}}
    }
    for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(w->taskbar)continue;for(int x=MAX(24,w->l+16);x<MIN(worldW-24,w->rgt-16);x+=16)addSpawnGround(x,w->t,0,n);}
    if(Platform){foreach_active(Platform,platform){Hitbox*box=RSDK.GetHitbox(&platform->animator,0);if(box&&platform->collision==PLATFORM_C_PLATFORM){int l=(platform->drawPos.x>>16)+box->left,r=(platform->drawPos.x>>16)+box->right,y=(platform->drawPos.y>>16)+box->top;for(int x=l+12;x<=r-12;x+=16)addSpawnGround(x,y,0,-3);}}}
    if(Bridge){foreach_active(Bridge,bridge){if(bridge->burnOffset!=0xFF)continue;for(int x=(bridge->startPos>>16)+16;x<(bridge->endPos>>16)-16;x+=16)addSpawnGround(x,(bridge->position.y>>16)-8,0,-3);}}
    Hitbox*box=Player_GetHitbox(p);int px=p->position.x>>16,feet=(p->position.y>>16)+(box?box->bottom:20),seed=-1,best=0x7FFFFFFF;
    for(int n=0;n<spawnGroundCount;n++){SpawnGround*g=&spawnGrounds[n];int dx=abs(spawnDistance(g->x,px)),dy=g->y-feet;if(dx<=32&&dy>=-12&&dy+dx<best){best=dy+dx;seed=n;}}
    if(seed<0)return;
    double jump=MAX(1.0,(p->jumpStrength+p->gravityStrength)/(double)65536),gravity=MAX(0.05,p->gravityStrength/(double)65536),speed=MAX(6.0,p->topSpeed/(double)65536);
    int queue[1600],head=0,tail=0;queue[tail++]=seed;spawnGrounds[seed].reached=1;
    while(head<tail){SpawnGround*a=&spawnGrounds[queue[head++]];
        for(int n=0;n<spawnGroundCount;n++){SpawnGround*b=&spawnGrounds[n];if(b->reached)continue;int dx=abs(spawnDistance(b->x,a->x));if(dx>speed*(jump+sqrt(jump*jump+2*gravity*worldH))/gravity)continue;
            int ramp=0;if(b->window>=0&&a->window==-2&&(a->angle>16&&a->angle<64||a->angle>192&&a->angle<240)){Surface*w=&surfaces[b->window];int height,angle;int left=abs(a->x-w->l)<=80&&a->angle>192,right=abs(a->x-w->rgt)<=80&&a->angle<64;if(abs(a->y-w->b)<100&&editorFloor){if(left&&editorFloor(w->l-8,w->b-128,w->b+16,plane,&height,&angle)&&angle>192&&angle<240)ramp=1;if(right&&editorFloor(w->rgt+8,w->b-128,w->b+16,plane,&height,&angle)&&angle>16&&angle<64)ramp=1;}}
            if(ramp||spawnJumpPath(a,b,jump,gravity,speed)){b->reached=1;queue[tail++]=n;}
        }
    }
}
static int spawnSupportedAt(int x,int y){
    int floor=worldH;for(int n=0;n<surfaceCount;n++){Surface*w=&surfaces[n];if(x>=w->l&&x<=w->rgt){if(w->taskbar)floor=MIN(floor,w->t);if(abs(y-w->t)<=3)return 1;}}
    if(abs(y-floor)<=3)return 1;int height,angle;if(editorFloor&&editorFloor(x,y-3,y+3,player()->collisionPlane,&height,&angle))return 1;
    if(Platform){foreach_active(Platform,platform){Hitbox*box=RSDK.GetHitbox(&platform->animator,0);if(box&&platform->collision==PLATFORM_C_PLATFORM&&x>=(platform->drawPos.x>>16)+box->left&&x<=(platform->drawPos.x>>16)+box->right&&abs(y-((platform->drawPos.y>>16)+box->top))<=3){foreach_return 1;}}}
    if(Bridge){foreach_active(Bridge,bridge){if(bridge->burnOffset!=0xFF)continue;if(x>bridge->startPos>>16&&x<bridge->endPos>>16&&abs(y-((bridge->position.y>>16)-8))<=3){foreach_return 1;}}}
    return 0;
}
static int spawnOverlaps(int x,int y,int half){
    for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++){Entity*e=RSDK_GET_ENTITY_GEN(slot);int other=0;if(ItemBox&&e->classID==ItemBox->classID)other=16;else if(Ring&&e->classID==Ring->classID&&((EntityRing*)e)->state!=Ring_State_Sparkle&&((EntityRing*)e)->state!=Ring_State_LostFX)other=8;if(other&&abs(spawnDistance(e->position.x>>16,x))<half+other+3&&abs((e->position.y>>16)-y)<half+other+3)return 1;}
    return 0;
}
static int closedMonitorCount(void){int count=0;if(ItemBox){foreach_active(ItemBox,m){int x=m->position.x>>16,y=m->position.y>>16;if(closedMonitor(m)&&m->visible&&x>=-16&&x<worldW+16&&y>=-16&&y<worldH+16)count++;}}return count;}
static EntityItemBox*createDesktopMonitor(int type,int x,int y){
 // Like Mania's debug spawner, initialize the shell before selecting its contents.
 // Passing swap/random as Create data clears the entity in normal game mode.
 EntityItemBox*m=CREATE_ENTITY(ItemBox,NULL,fixed(x),fixed(y));
 m->type=type;m->contentsAnimator.frameID=type;m->active=ACTIVE_NORMAL;
 return m;
}
static int randomGroundSpawn(int monitor){
    if(!desktopSpawnAllowed())return 0;
    static int graphFrame=-1;if(graphFrame!=frames){reachableSpawnGrounds();graphFrame=frames;}int candidates[1600],count=0;for(int n=0;n<spawnGroundCount;n++)if(spawnGrounds[n].reached&&(!testMode||testSpawnGroundFilter==-100||spawnGrounds[n].window==testSpawnGroundFilter))candidates[count++]=n;if(!count)return 0;
    int maxRise=MAX(0,(int)((player()->jumpStrength/(double)65536)*(player()->jumpStrength/(double)65536)/(2*MAX(0.05,player()->gravityStrength/(double)65536))));
    for(int attempt=0;attempt<160;attempt++){SpawnGround*g=&spawnGrounds[candidates[spawnChoice(count)]];int x=g->x+spawnRange(-7,8),y=g->y-(monitor?16:24+spawnChoice(maxRise+1));
        if(!monitor&&y<g->y-36&&!openSpawnPoint(x,g->y-2,g->y-y+4,8))continue;
        if(monitor&&(!spawnSupportedAt(x-14,g->y)||!spawnSupportedAt(x+14,g->y)))continue;
        if(!openSpawnPoint(x,y+(monitor?16:8),monitor?32:16,monitor?16:8)||spawnOverlaps(x,y,monitor?16:8))continue;
        if(monitor){int types[ITEMBOX_COUNT],typesCount=0;for(int n=0;n<ITEMBOX_COUNT;n++)if(!randomMonitorExcluded[n])types[typesCount++]=n;if(!typesCount)return 0;int type=types[spawnChoice(typesCount)];if(type==ITEMBOX_SUPER&&!bossAllowsAutoSuper())type=ITEMBOX_RING;createDesktopMonitor(type,x,y);}
        else{EntityRing*ring=CREATE_ENTITY(Ring,NULL,fixed(x),fixed(y));ring->active=ACTIVE_NORMAL;}
        spawned++;char line[160];snprintf(line,sizeof(line),"RANDOM %s pos=%d,%d support=%d kind=%d reachable=1",monitor?"MONITOR":"RING",x,y,g->y,g->window);logLine(line);return 1;
    }return 0;
}
static void setRandomGroundMode(int monitor,int seconds){
 if(monitor){randomMonitorSeconds=MAX(0,seconds);randomMonitorDeadline=0;randomMonitorPaused=0;}else{randomRingSeconds=MAX(0,seconds);randomRingDeadline=0;}
 if(!testMode){char value[40];snprintf(value,sizeof(value),"%d",MAX(0,seconds));WritePrivateProfileStringA("Desktop",monitor?"RandomMonitors":"RandomRings",value,settingsFile);}
}
static void randomGroundSpawnsTick(void){
 ULONGLONG now=GetTickCount64();if(DebugMode->debugActive||respawnTimer||gameOver){randomMonitorDeadline=randomRingDeadline=0;return;}
 if(randomMonitorSeconds){int count=closedMonitorCount(),limit=MAX(5,randomBatchCount[1]);if(count>=limit){if(!randomMonitorPaused)logLine("RANDOM MONITORS paused at configured live limit");randomMonitorPaused=1;randomMonitorDeadline=0;}
 else{if(randomMonitorPaused){randomMonitorPaused=0;randomMonitorDeadline=nextSpawnDeadline(0,now,randomMonitorSeconds);}if(!randomMonitorDeadline)randomMonitorDeadline=nextSpawnDeadline(0,now,randomMonitorSeconds);if(now>=randomMonitorDeadline){if(!randomPending[1])randomPending[1]=randomBatchCount[1];randomMonitorDeadline=nextSpawnDeadline(randomMonitorDeadline,now,randomMonitorSeconds);}}}else randomMonitorDeadline=0;
 if(randomRingSeconds){if(!randomRingDeadline)randomRingDeadline=nextSpawnDeadline(0,now,randomRingSeconds);if(now>=randomRingDeadline){if(!randomPending[2])randomPending[2]=randomBatchCount[2];randomRingDeadline=nextSpawnDeadline(randomRingDeadline,now,randomRingSeconds);}}else randomRingDeadline=0;
 // One placement per frame bounds expensive ground reachability work and keeps large batches responsive.
 static int turn;int mode=randomPending[1]&&randomPending[2]?1+((turn++)&1):randomPending[1]?1:randomPending[2]?2:0;if(!mode)return;
 int live=0;for(int slot=RESERVE_ENTITY_COUNT;slot<ENTITY_COUNT;slot++)if(RSDK_GET_ENTITY_GEN(slot)->classID)live++;if(live>=DESKTOP_SPAWN_LIMIT||!desktopSpawnAllowed()){randomPending[mode]=0;return;}
 if(mode==1&&randomMonitorSeconds&&closedMonitorCount()>=MAX(5,randomBatchCount[1])){randomPending[mode]=0;return;}
 randomPending[mode]--;if(!randomGroundSpawn(mode==1))randomPending[mode]=0;
}
