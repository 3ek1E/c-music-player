#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <stdio.h>
#include <wchar.h>
#include <stdlib.h>

typedef struct Song {
    struct Song *prev, *next;
    wchar_t path[MAX_PATH];
} Song;
static Song head = {&head,&head,{0}}, *current;
static HWND list, status, window;
static int paused, mode;
static DWORD length;
static wchar_t savePath[MAX_PATH];

static void add(const wchar_t *path){
    if(!*path || wcslen(path)>=MAX_PATH) return;
    for(Song *p=head.next;p!=&head;p=p->next)
        if(!lstrcmpiW(path,p->path)) return;
    Song *p=calloc(1,sizeof *p);
    if(!p) return;
    wcscpy(p->path,path);
    const wchar_t *name=wcsrchr(path,L'\\');
    if(SendMessage(list,LB_ADDSTRING,0,(LPARAM)(name?name+1:path))<0){ free(p); return; }
    p->prev=head.prev;
    p->next=&head;
    head.prev->next=p;
    head.prev=p;
}
static Song *selected(void){
    int i=SendMessage(list,LB_GETCURSEL,0,0);
    Song *p=head.next;
    while(i-->0 && p!=&head) p=p->next;
    return p==&head?NULL:p;
}
static void stop(void){
    mciSendString(L"close track",NULL,0,NULL);
    current=NULL;
    paused=0;
    SetWindowText(status,L"已停止");
}
static DWORD query(const wchar_t *command){
    wchar_t s[64]={0};
    mciSendString(command,s,64,NULL);
    return wcstoul(s,NULL,10);
}
static void play(Song *p){
    if(!p || p==&head) return;
    stop();
    wchar_t cmd[MAX_PATH+64];
    _snwprintf(cmd,MAX_PATH+64,L"open \"%ls\" alias track",p->path);
    if(mciSendString(cmd,NULL,0,NULL) ||
       mciSendString(L"set track time format milliseconds",NULL,0,NULL) ||
       mciSendString(L"play track",NULL,0,NULL)){
        stop();
        SetWindowText(status,L"无法播放，请检查文件路径或音频格式");
        return;
    }
    length=query(L"status track length");
    current=p;
    int i=0;
    while(p->prev!=&head){ i++; p=p->prev; }
    SendMessage(list,LB_SETCURSEL,i,0);
}
static void step(int forward){
    Song *p=current?current:&head;
    p=forward?p->next:p->prev;
    if(p==&head) p=forward?head.next:head.prev;
    play(p);
}
static void importFiles(void){
    static wchar_t files[32768];
    files[0]=0;
    OPENFILENAME of={0};
    of.lStructSize=sizeof of;
    of.hwndOwner=window;
    of.lpstrFilter=L"音乐文件\0*.mp3;*.wav\0\0";
    of.lpstrFile=files;
    of.nMaxFile=32768;
    of.Flags=OFN_EXPLORER|OFN_ALLOWMULTISELECT|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileName(&of)) return;
    wchar_t *s=files+wcslen(files)+1;
    if(!*s) add(files);
    else while(*s){
        wchar_t path[MAX_PATH];
        if(wcslen(files)+wcslen(s)+2<=MAX_PATH){
            _snwprintf(path,MAX_PATH,L"%ls\\%ls",files,s);
            add(path);
        }
        s+=wcslen(s)+1;
    }
}
static void tick(void){
    if(!current) return;
    wchar_t state[32]={0}, info[400];
    if(mciSendString(L"status track mode",state,32,NULL)) {stop();return;}
    if(!paused && !wcscmp(state,L"stopped")){
        if(mode==1) play(current);
        else if(mode==2 && current->next==&head) stop();
        else step(1);
        return;
    }
    DWORD t=query(L"status track position")/1000, total=length/1000;
    const wchar_t *name=wcsrchr(current->path,L'\\');
    _snwprintf(info,400,L"%ls  %02lu:%02lu / %02lu:%02lu    %ls",
        paused?L"暂停":L"播放",t/60,t%60,total/60,total%60,name?name+1:current->path);
    SetWindowText(status,info);
}
static HWND control(const wchar_t *cls,const wchar_t *label,int id,int x,int y,int w,int h,DWORD style){
    HWND c=CreateWindow(cls,label,WS_CHILD|WS_VISIBLE|style,x,y,w,h,window,(HMENU)(INT_PTR)id,NULL,NULL);
    SendMessage(c,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
    return c;
}
static const wchar_t *modes[]={L"列表循环",L"单曲循环",L"顺序播放"};
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        window=hwnd;
        status=control(L"static",L"点击添加音乐，双击歌曲播放",0,16,16,610,25,SS_NOPREFIX);
        list=control(L"listbox",L"",10,16,48,610,300,LBS_NOTIFY|WS_BORDER|WS_VSCROLL);
        const wchar_t *buttons[]={L"添加音乐",L"移除",L"上一首",L"播放",L"暂停/继续",L"停止",L"下一首",modes[0]};
        for(int i=0;i<8;i++) control(L"button",buttons[i],i+1,16+77*i,356,71,36,0);
        GetModuleFileName(NULL,savePath,MAX_PATH);
        wchar_t *slash=wcsrchr(savePath,L'\\');
        if(slash && slash-savePath<MAX_PATH-16) wcscpy(slash+1,L"playlist.bin");
        else savePath[0]=0;
        FILE *f=_wfopen(savePath,L"rb");
        if(f){
            wchar_t path[MAX_PATH];
            while(fread(path,sizeof path,1,f)==1){
                path[MAX_PATH-1]=0;
                add(path);
            }
            fclose(f);
        }
        SetTimer(hwnd,1,250,NULL);
        return 0;
    }
    case WM_TIMER: tick(); return 0;
    case WM_COMMAND:{
        Song *p=selected();
        switch(LOWORD(wp)){
        case 1: importFiles(); break;
        case 2:
            if(p){
                if(p==current) stop();
                SendMessage(list,LB_DELETESTRING,SendMessage(list,LB_GETCURSEL,0,0),0);
                p->prev->next=p->next;
                p->next->prev=p->prev;
                free(p);
            }
            break;
        case 3: step(0); break;
        case 4: play(p?p:head.next); break;
        case 5:
            if(current && !mciSendString(paused?L"play track":L"pause track",NULL,0,NULL)) paused=!paused;
            break;
        case 6: stop(); break;
        case 7: step(1); break;
        case 8: mode=(mode+1)%3; SetDlgItemText(hwnd,8,modes[mode]); break;
        case 10: if(HIWORD(wp)==LBN_DBLCLK) play(p); break;
        }
        return 0;
    }
    case WM_DESTROY:{
        stop();
        FILE *f=_wfopen(savePath,L"wb");
        int ok=f!=NULL;
        while(head.next!=&head){
            Song *p=head.next;
            head.next=p->next;
            if(f && fwrite(p->path,sizeof p->path,1,f)!=1) ok=0;
            free(p);
        }
        if(f && fclose(f)) ok=0;
        if(!ok) MessageBox(hwnd,L"无法保存歌单",L"音乐播放器",MB_OK);
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR args,int show){
    (void)previous;
    WNDCLASS wc={0};
    wc.hInstance=instance;
    wc.lpfnWndProc=proc;
    wc.lpszClassName=L"CoursePlayer";
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    RegisterClass(&wc);
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT r={0,0,642,410};
    AdjustWindowRect(&r,style,FALSE);
    HWND w=CreateWindow(wc.lpszClassName,L"音乐播放器",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,instance,NULL);
    if(!w) return 1;
    if(!strcmp(args,"--test")){
        int result=0;
        add(L"a.wav"); add(L"b.wav"); add(L"a.wav");
        if(SendMessage(list,LB_GETCOUNT,0,0)!=2) result=2;
        SendMessage(list,LB_SETCURSEL,1,0);
        SendMessage(w,WM_COMMAND,2,0);
        if(head.next!=head.prev || head.prev->next!=&head) result=3;
        wcscpy(head.next->path,L"test.wav");
        play(head.next);
        if(!current || !length) result=4;
        SendMessage(w,WM_COMMAND,5,0);
        if(!paused && !result) result=5;
        SendMessage(w,WM_COMMAND,5,0);
        if(paused) result=6;
        stop();
        return result;
    }
    ShowWindow(w,show);
    MSG m;
    while(GetMessage(&m,NULL,0,0)>0){ TranslateMessage(&m); DispatchMessage(&m); }
    return 0;
}

