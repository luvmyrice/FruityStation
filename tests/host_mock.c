/* Runs probe.c's logic on Linux with stand-ins for Windows. It checks the probe,
 * not Wine or the PS5. gcc -DHOSTTEST -fshort-wchar -pthread */
#define HOSTTEST
#include "../probe/probe.c"
#include <stdarg.h>
#undef W
extern int printf(const char *, ...); extern int usleep(unsigned); extern void exit(int); extern int fflush(void *);
extern int clock_gettime(int, long *); extern long write(int, const void *, unsigned long);
extern int pthread_create(unsigned long *, void *, void *(*)(void *), void *);
static int done_flag; static WAVEHDR *q[16]; static volatile int qh, qt; static int opened, lo = 9999999, hi = -9999999; static DWORD regval; static char filebuf[16];
static long writes, zero_cross; static short last;
BOOL QueryPerformanceCounter(I64 *t){long s[2];clock_gettime(1,s);*t=s[0]*1000000000L+s[1];return 1;} BOOL QueryPerformanceFrequency(I64*f){*f=1000000000;return 1;}
void ExitProcess(UINT c){printf("EXIT %u peak=%d..%d crossings=%ld\n",c,lo,hi,zero_cross);fflush(0);exit((int)c);} static void play(void); static unsigned long audio_thread; extern unsigned long pthread_self(void); void Sleep(DWORD m){if(pthread_self()==audio_thread)play();usleep(m>1000?1000:m*1000);} DWORD GetLastError(void){return 50;}
HANDLE GetModuleHandleW(const WCHAR*n){(void)n;return(HANDLE)1;} DWORD GetModuleFileNameW(HANDLE h,WCHAR*o,DWORD n){const WCHAR*s=(const WCHAR*)L"C:\\t\\p.exe";(void)h;(void)n;int i=0;while((o[i]=s[i]))i++;return i;}
const WCHAR*GetCommandLineW(void){return(const WCHAR*)L"p.exe";} HANDLE LoadLibraryW(const WCHAR*n){return n[0]=='u'?0:(HANDLE)1;}
HANDLE CreateFileW(const WCHAR*p,DWORD a,DWORD b,void*c,DWORD d,DWORD e,HANDLE f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return p[5]=='f'&&p[6]=='s'?(HANDLE)7:(HANDLE)1;}
BOOL WriteFile(HANDLE h,const void*b,DWORD n,DWORD*w,void*o){(void)o;if(h==(HANDLE)7){for(DWORD i=0;i<n;i++)filebuf[i]=((const char*)b)[i];}else write(1,b,n);*w=n;return 1;}
BOOL ReadFile(HANDLE h,void*b,DWORD n,DWORD*r,void*o){(void)h;(void)o;for(DWORD i=0;i<n;i++)((char*)b)[i]=filebuf[i];*r=n;return 1;}
BOOL FlushFileBuffers(HANDLE h){(void)h;return 1;} BOOL CloseHandle(HANDLE h){(void)h;return 1;} BOOL DeleteFileW(const WCHAR*p){(void)p;return 1;}
DWORD GetFileAttributesW(const WCHAR*p){(void)p;return 0xFFFFFFFF;} void GetSystemInfo(SYSINFO*s){s->ncpu=13;s->page=4096;s->gran=65536;} BOOL GlobalMemoryStatusEx(MEMSTAT*m){m->phys=12ULL<<30;m->aphys=8ULL<<30;return m->len==64;}
static void*tramp(void*p){(void)p;audio_thread=pthread_self();run_tests(0);done_flag=1;return 0;} HANDLE CreateThread(void*a,U64 b,THREADPROC c,void*d,DWORD e,DWORD*f){unsigned long t;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;pthread_create(&t,0,tramp,0);return(HANDLE)1;}
BOOL SetThreadPriority(HANDLE h,int p){(void)h;(void)p;return 1;} HANDLE GetCurrentThread(void){return 0;} HANDLE CreateEventW(void*a,BOOL b,BOOL c,const WCHAR*d){(void)a;(void)b;(void)c;(void)d;return(HANDLE)3;}
/* The "device" plays the oldest queued block each time the probe waits. */
static void play(void){if(qh!=qt){WAVEHDR*x=q[qh%16];short*s=(short*)x->data;for(DWORD i=0;i<x->len/4;i++){int v=s[2*i];if(v<lo)lo=v;if(v>hi)hi=v;if((last<0)!=(v<0))zero_cross++;last=(short)v;}qh++;__atomic_fetch_or(&x->flags,1,__ATOMIC_SEQ_CST);}}
DWORD WaitForSingleObject(HANDLE h,DWORD m){(void)h;(void)m;usleep(200);play();return 0;}
BOOL GetExitCodeProcess(HANDLE h,DWORD*c){(void)h;*c=0;return 1;} BOOL CreateProcessW(const WCHAR*a,WCHAR*b,void*c,void*d,BOOL e,DWORD f,void*g,const WCHAR*h,STARTUPINFOW*i,PROCINFO*j){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)j;if(i->cb!=104)exit(9);return 0;}
WORD RegisterClassW(const WNDCLASSW*c){return c->proc!=0;} LRESULT DefWindowProcW(HANDLE h,UINT m,WPARAM w,LPARAM l){(void)h;(void)m;(void)w;(void)l;return 0;}
HANDLE CreateWindowExW(DWORD a,const WCHAR*b,const WCHAR*c,DWORD d,int e,int f,int g,int h,HANDLE i,HANDLE j,HANDLE k,void*l){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;(void)k;(void)l;return(HANDLE)5;}
BOOL SetLayeredWindowAttributes(HANDLE a,DWORD b,unsigned char c,DWORD d){(void)a;(void)b;(void)c;(void)d;return 1;} static MSG post[64];static volatile int ph,pt;
BOOL PostMessageW(HANDLE h,UINT m,WPARAM w,LPARAM l){MSG x={h,m,w,l,0,{0,0}};post[pt%64]=x;pt++;return 1;} BOOL DestroyWindow(HANDLE h){(void)h;return 1;} BOOL InvalidateRect(HANDLE h,const RECT*r,BOOL e){(void)h;(void)r;(void)e;return 1;} void PostQuitMessage(int c){(void)c;}
BOOL GetMessageW(MSG*m,HANDLE h,UINT a,UINT b){static int s;(void)h;(void)a;(void)b;for(;;){if(ph!=pt){*m=post[ph++%64];return 1;}if(done_flag){MSG k={(HANDLE)5,0x100,116,0,0,{0,0}},c={(HANDLE)5,0x201,0,(200<<16)|100,0,{0,0}},p={(HANDLE)5,0x0F,0,0,0,{0,0}};s++;if(s==1){*m=k;return 1;}if(s==2){*m=c;return 1;}if(s==3){*m=p;return 1;}return 0;}usleep(500);}}
BOOL TranslateMessage(const MSG*m){(void)m;return 1;} LRESULT DispatchMessageW(const MSG*m){return proc(m->hwnd,m->msg,m->w,m->l);} HANDLE BeginPaint(HANDLE h,PAINTSTRUCT*p){(void)h;(void)p;return(HANDLE)1;} BOOL EndPaint(HANDLE h,const PAINTSTRUCT*p){(void)h;(void)p;return 1;}
int FillRect(HANDLE h,const RECT*r,HANDLE b){(void)h;(void)r;(void)b;return 1;} BOOL GetClientRect(HANDLE h,RECT*r){(void)h;(void)r;return 1;} HANDLE LoadCursorW(HANDLE h,const WCHAR*n){(void)h;(void)n;return 0;}
HANDLE GetStockObject(int i){(void)i;return 0;} static int drawn; BOOL TextOutW(HANDLE h,int x,int y,const WCHAR*s,int n){(void)h;(void)x;(void)y;(void)s;(void)n;drawn++;return 1;} DWORD SetTextColor(HANDLE h,DWORD c){(void)h;(void)c;return 0;} int SetBkMode(HANDLE h,int m){(void)h;(void)m;return 0;}
LONG RegCreateKeyExW(HANDLE a,const WCHAR*b,DWORD c,WCHAR*d,DWORD e,DWORD f,void*g,HANDLE*h,DWORD*i){(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)i;*h=(HANDLE)2;return a==(HANDLE)0xFFFFFFFF80000001ULL?0:87;} LONG RegSetValueExW(HANDLE a,const WCHAR*b,DWORD c,DWORD d,const void*e,DWORD f){(void)a;(void)b;(void)c;(void)d;(void)f;regval=*(const DWORD*)e;return 0;}
LONG RegQueryValueExW(HANDLE a,const WCHAR*b,DWORD*c,DWORD*d,void*e,DWORD*f){(void)a;(void)b;(void)c;(void)d;(void)f;*(DWORD*)e=regval;return 0;} LONG RegCloseKey(HANDLE h){(void)h;return 0;}
UINT waveOutGetNumDevs(void){return 1;} UINT waveInGetNumDevs(void){return 1;} UINT midiInGetNumDevs(void){return 0;} UINT midiOutGetNumDevs(void){return 0;} UINT timeBeginPeriod(UINT p){(void)p;return 0;} UINT timeEndPeriod(UINT p){(void)p;return 0;}
UINT waveOutOpen(HANDLE*h,UINT d,const WAVEFMT*f,U64 c,U64 i,DWORD g){(void)d;(void)c;(void)i;(void)g;*h=(HANDLE)4;opened++;return f->bps==192000?0:32;} UINT waveOutClose(HANDLE h){(void)h;return 0;} UINT waveOutReset(HANDLE h){(void)h;qh=qt;return 0;}
UINT waveOutPrepareHeader(HANDLE h,WAVEHDR*w,UINT s){(void)h;w->flags|=2;return s==48?0:11;} UINT waveOutUnprepareHeader(HANDLE h,WAVEHDR*w,UINT s){(void)h;(void)w;(void)s;return 0;} UINT waveOutWrite(HANDLE h,WAVEHDR*w,UINT s){(void)h;(void)s;q[qt%16]=w;qt++;writes++;return 0;}
int wsprintfW(WCHAR*o,const WCHAR*f,...){va_list a;int n=0;va_start(a,f);for(;*f;f++){if(*f!='%'){o[n++]=*f;continue;}f++;if(*f=='s'){const WCHAR*s=va_arg(a,const WCHAR*);while(*s)o[n++]=*s++;}else{int v=va_arg(a,int);unsigned u=(unsigned)v;char t[12];int k=0;if(*f=='d'&&v<0){o[n++]='-';u=-u;}do t[k++]=(char)('0'+u%10);while(u/=10);while(k)o[n++]=(WCHAR)t[--k];}}o[n]=0;va_end(a);return n;}
int main(void){entry();return 0;}
