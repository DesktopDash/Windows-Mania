static int spz2PlatformCreate(DesktopCPZPreset*p,int variant,int x,int y){
 int count=cpzPresetValue(p,variant,"childCount",0)+1;if(count<2||count>17)return -1;
 int(*info)(const char*,int,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorNativeObjectInfo"),(*create)(int,int,int,int,int,int)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorNativeSourceCreate");const char*(*source)(int,int,int*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorNativeSourceInfo");int data[4];if(!info||!create||!source||!info(p->name,variant,data))return -1;
 int live=0,base=-1,empty=0;for(int s=TEMPENTITY_START;s<ENTITY_COUNT;s++){if(RSDK_GET_ENTITY_GEN(s)->classID){live++;empty=0;}else empty++;if(base<0&&empty==count)base=s-count+1;}if(base<0||live+count>DESKTOP_SPAWN_LIMIT)return -1;
 int dx=fixed(x)-data[2],dy=fixed(y)-data[3],ok=1;uint16 old=Platform->aniFrames;Platform->aniFrames=p->frames;
 for(int n=1;n<=count;n++){int offset=n%count,position[2];const char*name=source(5,data[1]+offset,position);int cls=offset==0?Platform->classID:name&&!strcmp(name,"Spring")?Spring->classID:name&&!strcmp(name,"Ring")?Ring->classID:name&&!strcmp(name,"ItemBox")?ItemBox->classID:name&&!strcmp(name,"Spikes")?Spikes->classID:0;int slot=base+offset;spzPresetCreated(slot);
 if(!cls||create(5,data[1]+offset,cls,slot,position[0]+dx,position[1]+dy)<0){ok=0;break;}cpzNativeClasses[slot]=cls;nativePresetKind[slot]=p-cpzPresets;cpzNativeVariants[slot]=variant;spzRemember(slot);if(offset)spzChildRoot[slot]=base+1;
 }Platform->aniFrames=old;
 if(!ok){for(int n=0;n<count;n++){destroyEntity(RSDK_GET_ENTITY_GEN(base+n));cpzNativeClasses[base+n]=0;spzPresetCreated(base+n);}return -1;}
 spzPathBase[base]=base;spzPathSize[base]=count;return base;
}
