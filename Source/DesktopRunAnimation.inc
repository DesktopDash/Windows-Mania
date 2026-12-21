// Desktop toggles must not accumulate edits in the shared native frame table.
typedef struct{int used;uint16 file;SpriteFrame*base;int count;SpriteFrame dash[32];}DesktopSonicRun;
static DesktopSonicRun desktopSonicRuns[4];
void Desktop_ResetSonicRunFrames(void){memset(desktopSonicRuns,0,sizeof(desktopSonicRuns));}
void Desktop_SonicRunFrames(uint16 file){
 if(file==(uint16)-1)return;Animator a={0};RSDK.SetSpriteAnimation(file,ANI_DASH,&a,true,0);if(!a.frames||a.frameCount<1||a.frameCount>32)return;SpriteFrame*base=RSDK.GetFrame(file,ANI_DASH,0);if(!base)return;DesktopSonicRun*record=NULL;
 for(int n=0;n<4;n++)if(desktopSonicRuns[n].used&&desktopSonicRuns[n].file==file&&desktopSonicRuns[n].base==base){record=&desktopSonicRuns[n];break;}
 if(!record)for(int n=0;n<4;n++)if(!desktopSonicRuns[n].used){record=&desktopSonicRuns[n];record->used=1;record->file=file;record->base=base;record->count=a.frameCount;for(int f=0;f<record->count;f++)record->dash[f]=*RSDK.GetFrame(file,ANI_DASH,f);break;}
 if(!record)return;for(int f=0;f<record->count;f++)*RSDK.GetFrame(file,ANI_DASH,f)=record->dash[f];
 // Native creation preserves the transition frame and replaces cycle frames 1-4.
 if(globals->medalMods&MEDAL_PEELOUT)for(int f=0;f<4&&f+1<record->count;f++){SpriteFrame*src=RSDK.GetFrame(file,ANI_PEELOUT,f);if(src)*RSDK.GetFrame(file,ANI_DASH,f+1)=*src;}
}
static void desktopRunSettingChanged(void){
 for(int n=0;n<4;n++)if(desktopSonicRuns[n].used)Desktop_SonicRunFrames(desktopSonicRuns[n].file);
 if(!ready||!Player)return;for(int s=0;s<DESKTOP_ACTOR_COUNT;s++){EntityPlayer*p=RSDK_GET_ENTITY(s,Player);if(p->classID!=Player->classID||p->characterID!=ID_SONIC)continue;p->statePeelout=peelout?Player_Action_Peelout:StateMachine_None;}
}
