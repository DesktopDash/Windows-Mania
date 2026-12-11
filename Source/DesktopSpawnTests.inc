static void spawnFeatureChecks(void){
 int ok=1;double seconds;const char*valid[]={"0.1","0.250","1.125","300.55","86400","2147483647"};for(int n=0;n<6;n++)ok&=parseSpawnSeconds(valid[n],&seconds)&&seconds>=0.1;
 const char*invalid[]={"","0","-0.2","0.09","NaN","inf","1foo","1e90"};for(int n=0;n<8;n++)ok&=!parseSpawnSeconds(invalid[n],&seconds);
 ok&=nextSpawnDeadline(0,1000,0.1)==1100&&nextSpawnDeadline(1000,1050,0.125)==1125&&nextSpawnDeadline(1,9000,0.1)==9100;
 uint8 exclusions[DEBUGMODE_OBJECT_COUNT];memcpy(exclusions,randomExcluded,sizeof(exclusions));double oldSeconds=randomSpawnSeconds;int oldPending=randomPending[0];ULONGLONG oldDeadline=randomItemDeadline;
 memset(randomExcluded,1,sizeof(randomExcluded));int ring=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Ring->classID){ring=n;break;}ok&=ring>=0;
 if(ring>=0){randomExcluded[ring]=0;randomSpawnSeconds=0;randomPending[0]=6;int old=spawned;randomItemSpawnsTick(0);ok&=spawned-old==4&&randomPending[0]==2;randomItemSpawnsTick(0);ok&=spawned-old==6&&!randomPending[0];randomPending[0]=8;randomItemSpawnsTick(DESKTOP_SPAWN_LIMIT);ok&=!randomPending[0];}
 memcpy(randomExcluded,exclusions,sizeof(exclusions));randomSpawnSeconds=oldSeconds;randomPending[0]=oldPending;randomItemDeadline=oldDeadline;
 char line[180];snprintf(line,sizeof(line),"SPAWN CHECKS passed=%d parser=14cases deadline=3cases batch=6 budget=4 cap=7680",ok);logLine(line);
}
// Exercise the real dialog controls on the UI thread without requiring mouse automation.
static void spawnDialogChecks(HWND h,SpawnDialog*d){
 int ok=1;HWND list=GetDlgItem(h,104);int visible=ListView_GetItemCount(list),expected=0;for(int n=0;n<d->rows;n++)expected+=d->mode!=0||randomItemAllowed(n);ok&=visible==expected;for(int row=0;row<visible;row++){LVITEMA item={0};item.mask=LVIF_PARAM;item.iItem=row;ok&=SendMessageA(list,LVM_GETITEMA,0,(LPARAM)&item)&&item.lParam>=0&&item.lParam<d->rows&&(d->mode!=0||randomItemAllowed((int)item.lParam));}SetDlgItemTextA(h,101,"7");SetDlgItemTextA(h,102,"0.100");NMUPDOWN delta={0};delta.hdr.idFrom=112;delta.hdr.code=UDN_DELTAPOS;delta.iDelta=-1;SendMessage(h,WM_NOTIFY,112,(LPARAM)&delta);char text[64];GetDlgItemTextA(h,102,text,sizeof(text));ok&=!strcmp(text,"0.200");
 SetDlgItemTextA(h,102,"0.09");ok&=!spawnDialogRead(h,d);SetDlgItemTextA(h,102,"1234.125");SetDlgItemTextA(h,101,"7681");ok&=!spawnDialogRead(h,d);SetDlgItemTextA(h,101,"7");SendMessage(h,WM_COMMAND,106,0);ok&=!spawnDialogRead(h,d);SendMessage(h,WM_COMMAND,105,0);CheckDlgButton(h,103,BST_CHECKED);ok&=spawnDialogRead(h,d)&&d->count==7&&d->seconds==1234.125&&d->repeat;
 if(d->mode==0){int row=-1;for(int r=0;r<visible;r++){int item=spawnListMaster(list,r);if(item>=0&&d->variantCounts[item]>1){row=r;break;}}int variants=row>=0;if(row>=0){int item=spawnListMaster(list,row);NMITEMACTIVATE click={0};click.hdr.hwndFrom=list;click.hdr.idFrom=104;click.hdr.code=NM_CLICK;click.iItem=row;click.iSubItem=1;SendMessage(h,WM_NOTIFY,104,(LPARAM)&click);variants&=spawnVariantCountSelected(d,item)==1&&!(d->variantExcluded[item][0]&1)&&ListView_GetCheckState(list,row);memset(d->variantExcluded[item],255,RANDOM_VARIANT_BYTES);ListView_SetCheckState(list,row,0);ListView_SetCheckState(list,row,1);variants&=spawnVariantCountSelected(d,item)==d->variantCounts[item];memset(d->variantExcluded[item],0,RANDOM_VARIANT_BYTES);}char note[120];snprintf(note,sizeof(note),"SPAWN VARIANT UI passed=%d arrowPicker=1 subset=1 parentCheckboxRestoresAll=1",variants);logLine(note);ok&=variants;}
 char line[140];snprintf(line,sizeof(line),"SPAWN DIALOG CHECKS passed=%d spinner=0.200 arbitrarySeconds=1234.125 countValidation=1 emptySelection=1",ok);logLine(line);
 SendMessage(h,WM_COMMAND,110,0);AcquireSRWLockShared(&spawnDialogLock);ok=IsWindow(h)&&spawnRequestReady[d->mode]&&!spawnRequests[d->mode].stop;ReleaseSRWLockShared(&spawnDialogLock);SendMessage(h,WM_COMMAND,108,0);AcquireSRWLockShared(&spawnDialogLock);ok&=IsWindow(h)&&spawnRequests[d->mode].stop;ReleaseSRWLockShared(&spawnDialogLock);snprintf(line,sizeof(line),"SPAWN BUTTONS passed=%d applyStaysOpen=1 stopStaysOpen=1",ok);logLine(line);
 DestroyWindow(h);
}
static void spawnPersistenceChecks(void){
 char original[MAX_PATH];strcpy(original,settingsFile);GetFullPathNameA("spawn-settings-check.ini",MAX_PATH,settingsFile,NULL);int oldTest=testMode;testMode=0;
 for(int mode=0;mode<3;mode++){SpawnDialog request={0};request.mode=mode;request.rows=mode==0?DebugMode->itemCount:mode==1?ITEMBOX_COUNT:1;request.count=7;request.seconds=1234.125;request.repeat=1;request.excluded[0]=mode<2;spawnDialogSubmit(&request,0);}applySpawnRequests();loadSpawnOptions();int ok=randomSpawnSeconds==1234.125&&randomMonitorSeconds==1234.125&&randomRingSeconds==1234.125&&randomBatchCount[0]==7&&randomBatchCount[1]==7&&randomBatchCount[2]==7&&randomExcluded[0]&&randomMonitorExcluded[0];
 WritePrivateProfileStringA("Desktop","RandomSpawns","10",settingsFile);WritePrivateProfileStringA("Desktop","RandomMonitors","15",settingsFile);WritePrivateProfileStringA("Desktop","RandomRings","25",settingsFile);loadSpawnOptions();ok&=randomSpawnSeconds==10&&randomMonitorSeconds==15&&randomRingSeconds==25;
 DeleteFileA(settingsFile);strcpy(settingsFile,original);testMode=oldTest;randomSpawnSeconds=randomMonitorSeconds=randomRingSeconds=0;randomItemDeadline=randomMonitorDeadline=randomRingDeadline=0;for(int n=0;n<3;n++){randomBatchCount[n]=1;randomPending[n]=0;}memset(randomExcluded,0,sizeof(randomExcluded));memset(randomMonitorExcluded,0,sizeof(randomMonitorExcluded));char line[120];snprintf(line,sizeof(line),"SPAWN PERSISTENCE passed=%d count=7 seconds=1234.125 filters=1 legacySettings=1",ok);logLine(line);
}
static void spawnPoolProbe(void){
 clearItems();int first=-1,seen[ENTITY_COUNT]={0},unique=0;
 for(int n=0;n<TEMPENTITY_COUNT+44;n++){EntityRing*r=CREATE_ENTITY(Ring,NULL,fixed(n),-fixed(512));int slot=RSDK.GetEntitySlot((Entity*)r);if(seen[slot]&&!~first)first=n+1;if(!seen[slot])unique++;seen[slot]=1;}
 char line[180];snprintf(line,sizeof(line),"SPAWN POOL total=%d temporary=%d unique=%d firstReplacement=%d",ENTITY_COUNT,TEMPENTITY_COUNT,unique,first);logLine(line);clearItems();
}
static void spawnCapChecks(void){
 clearItems();int index=-1;for(int n=0;n<DebugMode->itemCount;n++)if(DebugMode->classIDs[n]==Ring->classID)index=n;int old=spawned;
 for(int n=0;n<DESKTOP_SPAWN_LIMIT+100;n++)spawnVariant(index,0,n,-100);
 int live=0;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)live+=RSDK_GET_ENTITY_GEN(n)->classID!=0;
 int ok=live==DESKTOP_SPAWN_LIMIT&&spawned-old==DESKTOP_SPAWN_LIMIT&&!desktopSpawnAllowed();
 randomSpawnSeconds=randomMonitorSeconds=randomRingSeconds=0.1;randomPending[0]=randomPending[1]=randomPending[2]=12;stopRandomSpawns(-1);ok&=!randomSpawnSeconds&&!randomMonitorSeconds&&!randomRingSeconds&&!randomPending[0]&&!randomPending[1]&&!randomPending[2];
 clearItems();ok&=desktopSpawnAllowed();char line[160];snprintf(line,sizeof(line),"SPAWN CAP passed=%d requests=7780 accepted=%d limit=%d temporary=%d stopAll=1 resumesAfterDelete=1",ok,live,DESKTOP_SPAWN_LIMIT,TEMPENTITY_COUNT);logLine(line);
}
static void spawnDensityFixture(int count,int mixed){
 spawnStressSilent=1;clearItems();stopRandomSpawns(-1);player()->rings=999999;player()->blinkTimer=60000;count=CLAMP(count,0,DESKTOP_SPAWN_LIMIT);
 int indices[DEBUGMODE_OBJECT_COUNT],eligible=0,ring=-1;for(int n=0;n<DebugMode->itemCount;n++){int cls=DebugMode->classIDs[n];if(cls==Ring->classID)ring=n;if(cls!=Player->classID)indices[eligible++]=n;}
 int before=spawned;for(int n=0;n<count;n++){int index=mixed?indices[spawnChoice(eligible)]:ring;int x,y;randomDisplayPoint(&x,&y);spawnVariant(index,spawnChoice(randomVariantCount(index)),x,y);}
 int live=0;for(int n=TEMPENTITY_START;n<ENTITY_COUNT;n++)live+=RSDK_GET_ENTITY_GEN(n)->classID!=0;char line[160];snprintf(line,sizeof(line),"SPAWN DENSITY requested=%d spawned=%d live=%d mixed=%d capacity=%d",count,spawned-before,live,mixed,TEMPENTITY_COUNT);logLine(line);
}
static void monitorVisibilityFixture(int count){
 spawnStressSilent=1;clearItems();stopRandomSpawns(-1);player()->blinkTimer=60000;player()->position.x=fixed(worldW/2);player()->position.y=fixed(40);
 int valid=1;for(int n=0;n<CLAMP(count,0,DESKTOP_SPAWN_LIMIT);n++){int x=40+n%MAX(1,worldW-80),y=100+n%MAX(1,worldH-200);EntityItemBox*m=createDesktopMonitor(n%ITEMBOX_COUNT,x,y);valid&=m->boxAnimator.frames&&m->contentsAnimator.frames&&m->type==n%ITEMBOX_COUNT&&m->position.x==fixed(x)&&m->position.y==fixed(y);}
 char line[120];snprintf(line,sizeof(line),"MONITOR INITIALIZATION passed=%d requested=%d types=%d",valid,count,ITEMBOX_COUNT);logLine(line);
}
static void monitorVisibilityReport(void){
 int live=0,hidden=0,visible=0,drawn=0,empty=0;for(int s=TEMPENTITY_START;s<ENTITY_COUNT;s++){EntityItemBox*m=RSDK_GET_ENTITY(s,ItemBox);if(m->classID!=ItemBox->classID)continue;live++;hidden+=m->hidden!=0;visible+=m->visible!=0;drawn+=itemDrawOrder[s]!=0;empty+=!m->boxAnimator.frames;}
 char line[180];snprintf(line,sizeof(line),"MONITOR VISIBILITY live=%d hidden=%d visible=%d drawn=%d empty=%d",live,hidden,visible,drawn,empty);logLine(line);
}
static void opponentDeathOptionChecks(void){
 int original=opponentDeathBehavior;removeBosses();removeOpponent();setBuddy(0);resetPlayer();opponentDeathBehavior=1;spawnOpponent(0,200,worldH-40);spawnOpponent(2,worldW-200,worldH-40);int waits=rivalDeath(player())&&rivalWaiting&&hostileCPU;removeOpponent();resetPlayer();opponentDeathBehavior=2;spawnOpponent(0,200,worldH-40);spawnOpponent(2,worldW-200,worldH-40);int removes=!rivalDeath(player())&&!hostileCPU&&!rivalWaiting;removeOpponent();resetPlayer();opponentDeathBehavior=0;spawnOpponent(0,200,worldH-40);int normal=!rivalDeath(player())&&hostileCPU&&!rivalWaiting;removeOpponent();resetPlayer();opponentDeathBehavior=original;char line[130];snprintf(line,sizeof(line),"OPPONENT DEATH OPTION passed=%d waitKeepsBattle=%d despawnRemovesAll=%d defaultNormal=%d",waits&&removes&&normal,waits,removes,original==0);logLine(line);
}

