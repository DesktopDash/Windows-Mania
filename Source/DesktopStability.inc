#include <dbghelp.h>
// Opt-in guard pages for desktop-owned allocations. Normal builds retain CRT
// allocation performance; diagnostic sessions stop at the offending write.
static struct{void*base,*ptr;size_t bytes,reserved;const char*file;int line;}stabilityBlocks[4096];
static const char*stabilityPhase="startup";
static BOOL(WINAPI*stabilityDump)(HANDLE,DWORD,HANDLE,MINIDUMP_TYPE,PMINIDUMP_EXCEPTION_INFORMATION,PMINIDUMP_USER_STREAM_INFORMATION,PMINIDUMP_CALLBACK_INFORMATION);
static LONG stabilityDumping;
static SRWLOCK stabilityBlockLock=SRWLOCK_INIT;
static int stabilityGuards(void){static int mode=-1;if(mode<0)mode=getenv("DESKTOP_MANIA_HEAP_CHECKS")!=NULL;return mode;}
static void stabilityWrite(const char*message){HANDLE f=CreateFileA("desktop-crash.log",FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);if(f!=INVALID_HANDLE_VALUE){DWORD n;WriteFile(f,message,(DWORD)strlen(message),&n,NULL);CloseHandle(f);}}
static LONG CALLBACK stabilityException(EXCEPTION_POINTERS*p){
 DWORD code=p->ExceptionRecord->ExceptionCode;if(code!=EXCEPTION_ACCESS_VIOLATION&&code!=0xC0000374&&code!=EXCEPTION_STACK_OVERFLOW&&code!=EXCEPTION_ILLEGAL_INSTRUCTION)return EXCEPTION_CONTINUE_SEARCH;
 HMODULE module=NULL;GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCSTR)p->ExceptionRecord->ExceptionAddress,&module);char path[MAX_PATH]={0},line[1024];GetModuleFileNameA(module,path,sizeof(path));
 uintptr_t address=p->ExceptionRecord->NumberParameters>1?p->ExceptionRecord->ExceptionInformation[1]:0;
 snprintf(line,sizeof(line),"EXCEPTION code=%lx phase=%s module=%s offset=%llx address=%llx\n",code,stabilityPhase,path,(unsigned long long)((uintptr_t)p->ExceptionRecord->ExceptionAddress-(uintptr_t)module),(unsigned long long)address);stabilityWrite(line);
 for(int i=0;i<4096;i++)if(stabilityBlocks[i].base&&address>=(uintptr_t)stabilityBlocks[i].base&&address<(uintptr_t)stabilityBlocks[i].base+stabilityBlocks[i].reserved){snprintf(line,sizeof(line),"GUARD allocation=%s:%d bytes=%llu offset=%lld\n",stabilityBlocks[i].file,stabilityBlocks[i].line,(unsigned long long)stabilityBlocks[i].bytes,(long long)(address-(uintptr_t)stabilityBlocks[i].ptr));stabilityWrite(line);}
 void*stack[24];USHORT depth=CaptureStackBackTrace(0,24,stack,NULL);for(USHORT i=0;i<depth;i++){HMODULE m=NULL;GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCSTR)stack[i],&m);char name[MAX_PATH]={0};GetModuleFileNameA(m,name,sizeof(name));snprintf(line,sizeof(line),"STACK %s +%llx\n",name,(unsigned long long)((uintptr_t)stack[i]-(uintptr_t)m));stabilityWrite(line);}
 if(stabilityDump&&!InterlockedExchange(&stabilityDumping,1)){HANDLE f=CreateFileA("desktop-crash.dmp",GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);if(f!=INVALID_HANDLE_VALUE){MINIDUMP_EXCEPTION_INFORMATION info={GetCurrentThreadId(),p,FALSE};stabilityDump(GetCurrentProcess(),GetCurrentProcessId(),f,(MINIDUMP_TYPE)(MiniDumpNormal|MiniDumpWithThreadInfo),&info,NULL,NULL);CloseHandle(f);}}
 return EXCEPTION_CONTINUE_SEARCH;
}
static void stabilityInit(void){static int once;if(!once++){HMODULE dbg=LoadLibraryA("dbghelp.dll");if(dbg)stabilityDump=(void*)GetProcAddress(dbg,"MiniDumpWriteDump");AddVectoredExceptionHandler(1,stabilityException);}}
static void stabilityCheck(const char*phase){stabilityPhase=phase;if(!stabilityGuards())return;HANDLE heaps[128];DWORD count=GetProcessHeaps(128,heaps);if(count>128)return;for(DWORD i=0;i<count;i++)if(!HeapValidate(heaps[i],0,NULL)){char line[200];snprintf(line,sizeof(line),"HEAP FAILURE phase=%s heap=%p\n",phase,heaps[i]);stabilityWrite(line);ExitProcess(79);}}
static void*stabilityAlloc(size_t bytes,int clear,const char*file,int line){
 if(!stabilityGuards())return clear?calloc(1,bytes):malloc(bytes);
 size_t rounded=(bytes+15)&~(size_t)15,usable=(rounded+4095)&~(size_t)4095;if(!usable)usable=4096;
 if(usable<bytes||usable>SIZE_MAX-4096)return NULL;
 void*base=VirtualAlloc(NULL,usable+4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!base)return NULL;DWORD previous;VirtualProtect((char*)base+usable,4096,PAGE_NOACCESS,&previous);void*ptr=(char*)base+usable-rounded;
 AcquireSRWLockExclusive(&stabilityBlockLock);for(int i=0;i<4096;i++)if(!stabilityBlocks[i].base){stabilityBlocks[i].base=base;stabilityBlocks[i].ptr=ptr;stabilityBlocks[i].bytes=bytes;stabilityBlocks[i].reserved=usable+4096;stabilityBlocks[i].file=file;stabilityBlocks[i].line=line;ReleaseSRWLockExclusive(&stabilityBlockLock);return ptr;}
 ReleaseSRWLockExclusive(&stabilityBlockLock);VirtualFree(base,0,MEM_RELEASE);return NULL;
}
static void*stabilityCalloc(size_t count,size_t bytes,const char*file,int line){if(bytes&&count>SIZE_MAX/bytes)return NULL;return stabilityAlloc(count*bytes,1,file,line);}
static void stabilityFree(void*ptr){if(!ptr)return;if(stabilityGuards()){AcquireSRWLockExclusive(&stabilityBlockLock);for(int i=0;i<4096;i++)if(stabilityBlocks[i].ptr==ptr&&stabilityBlocks[i].base){VirtualFree(stabilityBlocks[i].base,0,MEM_RELEASE);memset(&stabilityBlocks[i],0,sizeof(stabilityBlocks[i]));ReleaseSRWLockExclusive(&stabilityBlockLock);return;}ReleaseSRWLockExclusive(&stabilityBlockLock);}free(ptr);}

#define malloc(bytes) stabilityAlloc((bytes),0,__FILE__,__LINE__)
#define calloc(count,bytes) stabilityCalloc((count),(bytes),__FILE__,__LINE__)
#define free(ptr) stabilityFree(ptr)
