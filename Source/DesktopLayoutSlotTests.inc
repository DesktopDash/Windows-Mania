static void layoutSlotChecks(int loadOnly){
    if(!testMode)return;
    int oldAct=editorAct,oldCategory=editorCategory,oldVariant=editorVariant,oldWhole=editorWholeSection;
    editorWholeSection=0;editorSelectAct(0);editorCategory=6;
    uint8*expected=malloc(editorBytes);int passed=expected!=NULL;
    for(int slot=0;slot<5&&expected;slot++){
        editorClearAll();editorPlace(6,0,180+slot*144,300);memcpy(expected,editorData(),editorBytes);
        char path[MAX_PATH];int ok=editorLayoutSlotPath(path,sizeof(path),slot);
        if(!loadOnly)ok&=editorFileSlot(0,slot);
        editorClearAll();ok&=editorFileSlot(1,slot);ok&=!memcmp(expected,editorData(),editorBytes);
        char line[160];snprintf(line,sizeof(line),"LAYOUT SLOTS phase=%s slot=%d passed=%d",loadOnly?"restart":"save",slot+1,ok);logLine(line);passed&=ok;
    }
    if(expected){memcpy(expected,editorData(),editorBytes);passed&=!editorFileSlot(1,5)&&!memcmp(expected,editorData(),editorBytes);free(expected);}
    char path[MAX_PATH];passed&=editorLayoutSlotPath(path,sizeof(path),0)&&strstr(path,"test-level.bin")!=NULL;
    HMENU menu=buildSettingsMenu(),building=NULL,builder=NULL;int dropdowns=0;
    for(int n=0;n<GetMenuItemCount(menu);n++){char label[80];GetMenuStringA(menu,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,"Level building"))building=GetSubMenu(menu,n);}
    if(building)for(int n=0;n<GetMenuItemCount(building);n++){char label[80];GetMenuStringA(building,n,label,sizeof(label),MF_BYPOSITION);if(!strcmp(label,"Level builder"))builder=GetSubMenu(building,n);}
    if(building)for(int n=0;n<GetMenuItemCount(building);n++){char label[80];GetMenuStringA(building,n,label,sizeof(label),MF_BYPOSITION);int save=!strcmp(label,"Save layout"),load=!strcmp(label,"Load layout");if(!save&&!load)continue;HMENU sub=GetSubMenu(building,n);int ok=sub&&GetMenuItemCount(sub)==5;for(int slot=0;slot<5&&ok;slot++)ok&=GetMenuItemID(sub,slot)==(save?25500:25510)+slot&&!(GetMenuState(sub,slot,MF_BYPOSITION)&MF_GRAYED);dropdowns+=ok;}
    DestroyMenu(menu);passed&=dropdowns==2;
    char line[100];snprintf(line,sizeof(line),"LAYOUT SLOTS phase=%s passed=%d dropdowns=%d",loadOnly?"restart":"save",passed,dropdowns);logLine(line);
    editorClearAll();editorSelectAct(oldAct);editorCategory=oldCategory;editorVariant=oldVariant;editorWholeSection=oldWhole;
}
