#define _WIN32_WINNT 0x0A00
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <wbemidl.h>
#include <cmath>
#include <cstdio>
#include <algorithm>
using namespace Gdiplus;

constexpr int W=286,H=245;
constexpr UINT Reading=WM_APP+1;
HICON badge=nullptr;
bool pinned=true;
double temp=-1,cpu=-1,ram=0,history[60];
int samples=0,hover=0;
float scale=1;
HANDLE stopEvent;
ULONGLONG lastTemp=0;
int processor=-1,fan=-1,core=-1;
bool connected=false;
struct Sample { ULONGLONG stamp; int package,core,fan,count; };
bool readBridge(Sample& out){
    HANDLE map=OpenFileMappingW(FILE_MAP_READ,FALSE,L"Local\\HanWidgetSensorsV1");
    if(!map)return false;
    auto data=(const volatile Sample*)MapViewOfFile(map,FILE_MAP_READ,0,0,32);
    bool ok=false;
    if(data){
        ULONGLONG stamp=data->stamp;
        MemoryBarrier();
        out={stamp,data->package,data->core,data->fan,data->count};
        MemoryBarrier();
        ok=stamp && stamp==data->stamp && GetTickCount64()-stamp<8000;
        UnmapViewOfFile((const void*)data);
    }
    CloseHandle(map);
    return ok;
}
void connectSensors(HWND w){
    Sample s={};
    if(readBridge(s))return;
    wchar_t path[1024];
    DWORD n=GetModuleFileNameW(nullptr,path,1024);
    auto slash=n && n<1024 ? wcsrchr(path,L'\\') : nullptr;
    if(!slash) return;
    *slash=0;
    wchar_t folder[1100],helper[1150];
    swprintf(folder,1100,L"%ls\\Conitor.runtime",path);
    swprintf(helper,1150,L"%ls\\ConitorSensors.exe",folder);
    if(GetFileAttributesW(helper)==INVALID_FILE_ATTRIBUTES)
        MessageBoxW(w,L"Conitor.runtime\\ConitorSensors.exe is missing.",L"Conitor",MB_ICONWARNING);
    else if(INT_PTR(ShellExecuteW(w,L"runas",helper,nullptr,folder,SW_HIDE))<=32)
        MessageBeep(MB_ICONWARNING);
}
// Keep WMI off the UI thread. TZ00 is a firmware zone, not CPU package data.
DWORD WINAPI sensor(void* arg){
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))) return 1;
    IWbemLocator* locator=nullptr;
    IWbemServices* service=nullptr;
    CoCreateInstance(CLSID_WbemLocator,nullptr,CLSCTX_INPROC_SERVER,IID_IWbemLocator,(void**)&locator);
    BSTR path=SysAllocString(L"ROOT\\CIMV2"),lang=SysAllocString(L"WQL");
    BSTR query=SysAllocString(L"SELECT Name,HighPrecisionTemperature,Temperature FROM Win32_PerfFormattedData_Counters_ThermalZoneInformation");
    do {
        int value=0;
        if(locator && !service && SUCCEEDED(locator->ConnectServer(path,nullptr,nullptr,nullptr,0,nullptr,nullptr,&service)))
            CoSetProxyBlanket(service,RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,nullptr,RPC_C_AUTHN_LEVEL_CALL,RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE);
        IEnumWbemClassObject* rows=nullptr;
        if(service && SUCCEEDED(service->ExecQuery(lang,query,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,nullptr,&rows))){
            IWbemClassObject* row=nullptr;
            ULONG count=0;
            while(rows->Next(1500,1,&row,&count)==S_OK && count){
                VARIANT name={},v={};
                row->Get(L"Name",0,&name,nullptr,nullptr);
                if(name.vt==VT_BSTR && wcscmp(name.bstrVal,L"\\_TZ.TZ00")==0){
                    row->Get(L"HighPrecisionTemperature",0,&v,nullptr,nullptr);
                    if(v.vt==VT_I4) value=v.lVal;
                    if(!value){
                        VariantClear(&v);
                        row->Get(L"Temperature",0,&v,nullptr,nullptr);
                        if(v.vt==VT_I4) value=v.lVal*10;
                    }
                }
                VariantClear(&v); VariantClear(&name); row->Release();
            }
            rows->Release();
        } else if(service){service->Release();service=nullptr;}
        Sample sample={};
        bool ok=readBridge(sample);
        int c=ok && sample.package>0 && sample.package<150?sample.package:-1;
        int hottest=ok && sample.core>0 && sample.core<150?sample.core:-1;
        int rpm=ok && sample.fan>0 && sample.fan<30000?sample.fan:-1;
        PostMessage((HWND)arg,Reading,MAKEWPARAM(value,ok?hottest+2:0),MAKELPARAM(c+2,rpm+2));
    } while(WaitForSingleObject(stopEvent,2000)==WAIT_TIMEOUT);
    if(service) service->Release();
    if(locator) locator->Release();
    SysFreeString(path);SysFreeString(query);SysFreeString(lang);
    CoUninitialize();return 0;
}
ULONGLONG ticks(FILETIME f){return (ULONGLONG(f.dwHighDateTime)<<32)|f.dwLowDateTime;}
void update(HWND w){
    static ULONGLONG total=0,idle=0;
    FILETIME i,k,u;
    if(GetSystemTimes(&i,&k,&u)){
        auto t=ticks(k)+ticks(u),a=ticks(i);
        if(total && t>total) cpu=std::clamp(100.-100.*(a-idle)/(t-total),0.,100.);
        total=t; idle=a;
    }
    MEMORYSTATUSEX m={};m.dwLength=sizeof(m);
    if(GlobalMemoryStatusEx(&m)) ram=100.-100.*m.ullAvailPhys/m.ullTotalPhys;
    if(GetTickCount64()-lastTemp>8000){connected=false;temp=-1;processor=fan=core=-1;samples=0;}
    wchar_t title[128];
    swprintf(title,128,L"Conitor | TZ00 %.1f | CPU %.1f | RAM %.1f | CPU Package %d | RPM %d | Core max %d",temp,cpu,ram,processor,fan,core);
    SetWindowText(w,title);InvalidateRect(w,nullptr,FALSE);
}
void draw(HWND w){
    PAINTSTRUCT ps; HDC dc=BeginPaint(w,&ps);
    RECT r;GetClientRect(w,&r);
    Bitmap frame(r.right,r.bottom);
    {
        Graphics g(&frame);g.ScaleTransform(scale,scale);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.Clear(Color(0xff121923));
        Color white(0xfff4f8ff),muted(0xffa7b7ca),mint(0xff66e1bc),blue(0xff83b5ff),track(0xff2b3747);
        auto text=[&](const wchar_t* s,float x,float y,float size,Color c,bool bold=false){
            Font f(L"Segoe UI",size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
            SolidBrush b(c);g.DrawString(s,-1,&f,PointF(x,y),&b);
        };
        auto line=[&](float x,float y,float a,float b,Color c,float width=1.5f){
            Pen p(c,width);p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);g.DrawLine(&p,x,y,a,b);
        };
        HDC iconDC=g.GetHDC();
        DrawIconEx(iconDC,int(14*scale),int(9*scale),badge,int(24*scale),int(24*scale),0,nullptr,DI_NORMAL);
        g.ReleaseHDC(iconDC);
        text(L"Conitor",43,10,14,white,true);
        text(L"PIN",210,12,11,hover==1?white:pinned?mint:muted,true);
        Color x=hover==2?Color(0xffff8383):muted;
        line(258,16,268,26,x);line(268,16,258,26,x);
        line(18,40,268,40,track,1);
        text(processor>0?L"CPU PACKAGE":L"ACPI  /  TZ00",15,50,11,muted,true);
        double primary=processor>0?processor:temp;
        wchar_t s[32]=L"--";
        if(primary>=0) swprintf(s,32,L"%.1f\u00b0C",primary);
        text(s,12,64,30,white,true);
        for(int y=57;y<=97;y+=20) line(143,y,267,y,track,1);
        if(samples && primary>=0){
            auto mm=std::minmax_element(history,history+samples);
            double mid=(*mm.first+*mm.second)/2,span=std::max(10.,*mm.second-*mm.first+2);
            float px=0,py=0;
            for(int j=0;j<samples;j++){
                float a=266-(samples-1-j)*2.05f,b=float(77-(history[j]-mid)*40/span);
                if(j) line(px,py,a,b,mint,2);
                px=a;py=b;
            }
            SolidBrush dot(mint);g.FillEllipse(&dot,px-3,py-3,6.f,6.f);
        }
        auto bar=[&](const wchar_t* label,int y,double v,Color c){
            text(label,15,y-10,13,muted,true);
            line(66,y,211,y,track,6);
            if(v>0) line(66,y,float(66+1.45*v),y,c,6);
            if(v<0) wcscpy(s,L"--");else swprintf(s,32,L"%.0f%%",v);
            text(s,224,y-11,14,white,true);
        };
        bar(L"CPU",124,cpu,mint);bar(L"RAM",154,ram,blue);
        line(18,175,268,175,track,1);
        auto metric=[&](const wchar_t* label,int x,int v,bool rpm){
            text(label,x,185,10,muted,true);
            if(v<0) text(L"N/A",x,202,15,muted,true);
            else {
                swprintf(s,32,rpm?L"%d":L"%d\u00b0C",v);
                text(s,x-1,199,20,rpm?blue:mint,true);
            }
        };
        if(processor>0) metric(L"TZ00",15,int(std::round(temp)),false);
        else metric(L"CPU TEMP",15,-1,false);
        metric(L"CORE MAX",104,core,false);
        metric(L"FAN RPM",199,fan,true);
        if(!connected)
            text(L"LINK",159,12,11,hover==3?white:blue,true);
        else text(L"LHM",159,12,11,mint,true);
    }
    Graphics target(dc);target.DrawImage(&frame,0,0,r.right,r.bottom);
    EndPaint(w,&ps);
}
int hit(LPARAM lp){
    int x=int(GET_X_LPARAM(lp)/scale),y=int(GET_Y_LPARAM(lp)/scale);
    return y>=40?0:x>=246?2:x>=200?1:x>=145 && !connected?3:0;
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_PAINT:draw(w);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_TIMER:update(w);return 0;
    case Reading:{
        bool wasPackage=processor>0;
        connected=HIWORD(wp)!=0;
        lastTemp=GetTickCount64();
        processor=int(LOWORD(lp))-2;fan=int(HIWORD(lp))-2;core=int(HIWORD(wp))-2;
        temp=LOWORD(wp)>=2732 && LOWORD(wp)<4500 ? LOWORD(wp)/10.-273.15 : -1;
        if(wasPackage!=(processor>0))samples=0;
        if(temp<0 && processor<0) samples=0;
        else {
            if(samples==60){memmove(history,history+1,59*sizeof(double));--samples;}
            history[samples++]=processor>0?processor:temp;
        }
        InvalidateRect(w,nullptr,FALSE);return 0;
    }
    case WM_MOUSEMOVE:{
        TRACKMOUSEEVENT t={sizeof(t),TME_LEAVE,w,0};TrackMouseEvent(&t);
        if(hover!=hit(lp)){hover=hit(lp);InvalidateRect(w,nullptr,FALSE);}
        SetCursor(LoadCursor(nullptr,hover?IDC_HAND:IDC_SIZEALL));return 0;}
    case WM_MOUSELEAVE:hover=0;InvalidateRect(w,nullptr,FALSE);return 0;
    case WM_LBUTTONDOWN:
        if(hit(lp)==2) DestroyWindow(w);
        else if(hit(lp)==3){
            connectSensors(w);
        } else if(hit(lp)==1){
            pinned=!pinned;
            SetWindowPos(w,pinned?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
            InvalidateRect(w,nullptr,FALSE);
        } else SendMessage(w,WM_NCLBUTTONDOWN,HTCAPTION,GetMessagePos());
        return 0;
    case WM_DESTROY:SetEvent(stopEvent);PostQuitMessage(0);return 0;
    }
    return DefWindowProc(w,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR args,int){
    SetProcessDPIAware();
    const wchar_t* cls=L"HanNativeWidget";
    if(HWND old=FindWindow(cls,nullptr)){SetForegroundWindow(old);return 0;}
    GdiplusStartupInput input;ULONG_PTR token;
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    WNDCLASS wc={};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=cls;
    wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));
    badge=(HICON)LoadImageW(inst,MAKEINTRESOURCEW(1),IMAGE_ICON,48,48,LR_SHARED);
    RegisterClass(&wc);
    RECT area;SystemParametersInfo(SPI_GETWORKAREA,0,&area,0);
    scale=GetDpiForSystem()/96.f;
    int width=int(W*scale),height=int(H*scale);
    stopEvent=CreateEvent(nullptr,TRUE,FALSE,nullptr);
    HWND w=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_LAYERED,cls,L"Conitor",WS_POPUP,
        area.right-width-22,area.top+24,width,height,nullptr,nullptr,inst,nullptr);
    if(!w)return 2;
    SetLayeredWindowAttributes(w,0,246,LWA_ALPHA);
    SetWindowRgn(w,CreateRoundRectRgn(0,0,width+1,height+1,int(28*scale),int(28*scale)),TRUE);
    update(w);SetTimer(w,1,1000,nullptr);ShowWindow(w,SW_SHOWNOACTIVATE);
    HANDLE worker=CreateThread(nullptr,0,sensor,w,0,nullptr);
    if(wcsstr(args,L"--sensors"))connectSensors(w);
    MSG msg;
    while(GetMessage(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}
    WaitForSingleObject(worker,2000);CloseHandle(worker);
    GdiplusShutdown(token);return 0;
}
