// Manual update checks run in a separate helper; no network work in gameplay.
static HANDLE desktopUpdaterProcess;static UINT desktopUpdateNonce;
static int desktopUpdaterRunning(void){if(!desktopUpdaterProcess)return 0;if(WaitForSingleObject(desktopUpdaterProcess,0)==WAIT_TIMEOUT)return 1;CloseHandle(desktopUpdaterProcess);desktopUpdaterProcess=NULL;return 0;}
static void desktopCheckUpdates(void){
 if(desktopUpdaterRunning())return;wchar_t exe[32768],directory[32768],helper[32768],args[33000];if(!GetModuleFileNameW(NULL,exe,32768))return;wcscpy(directory,exe);wchar_t*slash=wcsrchr(directory,L'\\');if(!slash)return;*slash=0;swprintf(helper,32768,L"%ls\\Windows Mania Updater.exe",directory);
 desktopUpdateNonce=(UINT)(GetTickCount64()^(uintptr_t)overlay^GetCurrentProcessId());if(!desktopUpdateNonce)desktopUpdateNonce=1;swprintf(args,33000,L"--check \"%ls\" \"1.4\" %lu %llu %u",directory,GetCurrentProcessId(),(unsigned long long)(uintptr_t)overlay,desktopUpdateNonce);
 SHELLEXECUTEINFOW info={0};info.cbSize=sizeof(info);info.fMask=SEE_MASK_NOCLOSEPROCESS;info.hwnd=overlay;info.lpFile=helper;info.lpParameters=args;info.lpDirectory=directory;info.nShow=SW_SHOWNORMAL;
 if(!ShellExecuteExW(&info)){if(!testMode)MessageBoxA(overlay,"The updater could not start. Make sure Windows Mania Updater.exe is in the game folder.","Windows Mania update",MB_OK|MB_ICONERROR);return;}desktopUpdaterProcess=info.hProcess;
}
static void desktopUpdatedNotice(void){
 if(testMode)return;char file[MAX_PATH],version[48]={0},message[128];snprintf(file,sizeof(file),"%s",settingsFile);char*slash=strrchr(file,'\\');if(!slash)slash=strrchr(file,'/');if(!slash)return;strcpy(slash+1,"DesktopUpdatedVersion.txt");FILE*f=fopen(file,"rb");if(!f)return;fgets(version,sizeof(version),f);fclose(f);version[strcspn(version,"\r\n")]=0;if(!version[0]||strspn(version,"vV0123456789.")!=strlen(version))return;snprintf(message,sizeof(message),"Game updated to version %s.",version[0]=='v'||version[0]=='V'?version+1:version);MessageBoxA(overlay,message,"Windows Mania updated",MB_OK|MB_ICONINFORMATION);DeleteFileA(file);
}
