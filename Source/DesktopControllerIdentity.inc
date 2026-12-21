// Device identity discovery runs only on the input worker after a device-change
// notification. The game thread only filters the already-published snapshot.
static volatile LONG controllerIdentityRevision=1;
typedef struct {unsigned vendor,product;}ControllerUSBIdentity;
typedef struct {ControllerUSBIdentity items[64];int count;LONG revision;}ControllerXInputInventory;
static void controllerRefreshIdentity(ControllerXInputInventory*inventory){
 LONG revision=InterlockedCompareExchange(&controllerIdentityRevision,0,0);if(inventory->revision==revision)return;inventory->revision=revision;inventory->count=0;
 UINT count=0;if(GetRawInputDeviceList(NULL,&count,sizeof(RAWINPUTDEVICELIST))==(UINT)-1||!count||count>4096)return;RAWINPUTDEVICELIST*list=calloc(count,sizeof(*list));if(!list)return;
 if(GetRawInputDeviceList(list,&count,sizeof(*list))!=(UINT)-1)for(UINT n=0;n<count&&inventory->count<64;n++){if(list[n].dwType!=RIM_TYPEHID)continue;RID_DEVICE_INFO info={0};info.cbSize=sizeof(info);UINT size=sizeof(info);if(GetRawInputDeviceInfoA(list[n].hDevice,RIDI_DEVICEINFO,&info,&size)==(UINT)-1||info.hid.usUsagePage!=1||(info.hid.usUsage!=4&&info.hid.usUsage!=5&&info.hid.usUsage!=8))continue;char path[1024]={0};size=sizeof(path);if(GetRawInputDeviceInfoA(list[n].hDevice,RIDI_DEVICENAME,path,&size)==(UINT)-1||(!strstr(path,"IG_")&&!strstr(path,"ig_")))continue;int present=0;for(int i=0;i<inventory->count;i++)present|=inventory->items[i].vendor==info.hid.dwVendorId&&inventory->items[i].product==info.hid.dwProductId;if(!present)inventory->items[inventory->count++]=(ControllerUSBIdentity){info.hid.dwVendorId,info.hid.dwProductId};}
 free(list);
}
static int controllerHasXInputIdentity(const ControllerXInputInventory*inventory,unsigned vendor,unsigned product){for(int n=0;n<inventory->count;n++)if(inventory->items[n].vendor==vendor&&inventory->items[n].product==product)return 1;return 0;}
static int controllerWinMMIdentity(const ControllerXInputInventory*inventory,const JOYCAPSA*caps,int index,unsigned*vendor,unsigned*product){
 *vendor=caps->wMid;*product=caps->wPid;if(controllerHasXInputIdentity(inventory,*vendor,*product))return 1;
 // Some legacy drivers expose multimedia manufacturer IDs instead of USB IDs.
 // Their OEM registry key provides the corresponding VID/PID when available.
 static HMODULE library;static LSTATUS(WINAPI*readValue)(HKEY,LPCSTR,LPCSTR,DWORD,LPDWORD,PVOID,LPDWORD);if(!library){library=LoadLibraryA("advapi32.dll");if(library)readValue=(void*)GetProcAddress(library,"RegGetValueA");}if(!readValue)return 0;
 char path[512],name[64],oem[256]={0};snprintf(path,sizeof(path),"System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\Joystick\\%s\\CurrentJoystickSettings",caps->szRegKey);snprintf(name,sizeof(name),"Joystick%dOEMName",index+1);DWORD bytes=sizeof(oem);LSTATUS status=readValue(HKEY_CURRENT_USER,path,name,0x2,NULL,oem,&bytes);if(status!=ERROR_SUCCESS){bytes=sizeof(oem);status=readValue(HKEY_LOCAL_MACHINE,path,name,0x2,NULL,oem,&bytes);}if(status!=ERROR_SUCCESS)return 0;CharUpperBuffA(oem,(DWORD)strlen(oem));char*id=strstr(oem,"VID_");unsigned v=0,p=0;if(id&&sscanf(id,"VID_%4x&PID_%4x",&v,&p)==2){*vendor=v;*product=p;return controllerHasXInputIdentity(inventory,v,p);}return 0;
}
