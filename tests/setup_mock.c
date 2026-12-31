#define HOSTTEST
#include "../import/setup.c"
extern int printf(const char *, ...); extern void exit(int); static int missing; static int root;
static void u(const WCHAR *s){while(*s)printf("%c",*s++);}
void ExitProcess(DWORD c){printf("EXIT %u\n",c);exit((int)c);} DWORD GetModuleFileNameW(HANDLE h,WCHAR*o,DWORD n){const WCHAR*s=W("Z:\\Imp ort\\setup.exe");int i=0;(void)h;(void)n;while((o[i]=s[i]))i++;return i;}
const WCHAR*GetCommandLineW(void){return W("setup.exe --quiet");} BOOL CreateDirectoryW(const WCHAR*a,void*b){(void)a;(void)b;return 1;} BOOL CopyFileW(const WCHAR*a,const WCHAR*b,BOOL c){(void)c;printf("  COPY ");u(a);printf(" -> ");u(b);return 1;}
DWORD GetFileAttributesW(const WCHAR*p){if(has(p,W("windows")))return has(p,W("verdanab"))?32:0xFFFFFFFFu;return missing&&has(p,W("QuickFont"))?0xFFFFFFFFu:32;}
HANDLE CreateFileW(const WCHAR*p,DWORD a,DWORD b,void*c,DWORD d,DWORD e,HANDLE f){(void)p;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return(HANDLE)1;} static const char*TXT="M|Image-Line|\nM|Shared DLLs|FL Studio 2026\\Shared\nU|FL Studio|FL Studio 2026\\FL64.exe\r\nW|Gone|QuickFont\n"; BOOL ReadFile(HANDLE h,void*b,DWORD n,DWORD*r,void*o){DWORD i=0;(void)h;(void)n;(void)o;if(missing==2){*r=0;return 1;}while(TXT[i]){((char*)b)[i]=TXT[i];i++;}*r=i;return 1;} BOOL WriteFile(HANDLE h,const void*b,DWORD n,DWORD*w,void*o){(void)h;(void)w;(void)o;printf("%.*s",(int)n,(const char*)b);return 1;} BOOL CloseHandle(HANDLE h){(void)h;return 1;}
LONG RegCreateKeyExW(HANDLE a,const WCHAR*b,DWORD c,WCHAR*d,DWORD e,DWORD f,void*g,HANDLE*h,DWORD*i){(void)c;(void)d;(void)e;(void)f;(void)g;(void)i;root=(int)(long)a&3;*h=(HANDLE)2;printf("KEY %d ",root);u(b);printf("\n");return 0;}
LONG RegSetValueExW(HANDLE a,const WCHAR*b,DWORD c,DWORD d,const void*e,DWORD f){int n=0;(void)a;(void)c;(void)d;while(((const WCHAR*)e)[n])n++;if(f!=(DWORD)(n+1)*2)return 87;printf("  ");u(b);printf("=");u(e);printf("\n");return 0;}
LONG RegCloseKey(HANDLE a){(void)a;return 0;} LONG RegFlushKey(HANDLE a){(void)a;return 0;} int MessageBoxW(HANDLE a,const WCHAR*b,const WCHAR*c,DWORD d){(void)a;(void)b;(void)c;(void)d;printf("BOX\n");return 1;}
int main(int c,char**v){(void)v;missing=c;entry();return 0;}
