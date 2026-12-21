static HWND youtube18Window;static int youtube18Age,youtube18Phase,youtube18OK;
static LRESULT youtube18Inspect(int q){return SendMessageA(youtube18Window,WM_APP+555,q,0);}
static void youtube18Start(void){
 int(*valid)(const wchar_t*)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_YouTubeURLValid");const wchar_t*yes[]={L"https://youtu.be/Bdh_FjXrJdc?si=test",L"https://www.youtube.com/watch?v=Bdh_FjXrJdc&t=2",L"https://m.youtube.com/shorts/Bdh_FjXrJdc",L"https://www.youtube.com/live/Bdh_FjXrJdc",L"https://youtube.com/watch?x=1&v=Bdh_FjXrJdc"};const wchar_t*no[]={L"https://youtube.com.evil.test/watch?v=Bdh_FjXrJdc",L"file:///tmp/youtube.com",L"javascript:alert(1)",L"https://youtu.be/invalid",L"https://youtube.com/watch?v=Bdh_'jXrJdc"};int ok=valid!=NULL;for(int n=0;n<5;n++)ok&=valid&&valid(yes[n])&&!valid(no[n]);youtube18OK=ok;char line[90];snprintf(line,sizeof(line),"YOUTUBE18 URL passed=%d",ok);logLine(line);POINT pt={originX+320,originY+240};youtube18Window=spawnDummyTab(pt);youtube18Age=0;youtube18Phase=1;youtube18OK&=SendMessageA(youtube18Window,WM_APP+560,0,(LPARAM)L"https://youtu.be/Bdh_FjXrJdc")!=0;
}
static void youtube18Finish(void){SendMessageA(youtube18Window,WM_CLOSE,0,0);youtube18Phase=0;char line[180];snprintf(line,sizeof(line),"YOUTUBE18 COMPLETE passed=%d",youtube18OK);logLine(line);}
static void youtube18Observe(void){
 if(!youtube18Phase)return;youtube18Age++;int error=(int)youtube18Inspect(112);if(error||youtube18Age>1200){char line[150];snprintf(line,sizeof(line),"YOUTUBE18 unavailable error=%d ready=%d state=%d age=%d",error,(int)youtube18Inspect(110),(int)youtube18Inspect(111),youtube18Age);logLine(line);youtube18OK=0;youtube18Finish();return;}
 if(youtube18Phase==1&&youtube18Inspect(113)>0){youtube18OK&=(youtube18Inspect(0)&15)==4&&(youtube18Inspect(0)&32)&&youtube18Inspect(114);SendMessageA(youtube18Window,WM_APP+553,41,0);youtube18Phase=2;return;}
 if(youtube18Phase==2&&youtube18Inspect(111)==2){youtube18OK&=dummy15Load(youtube18Window,L"media15.png");youtube18OK&=(youtube18Inspect(0)&15)==1&&!youtube18Inspect(110);youtube18Finish();}
}
