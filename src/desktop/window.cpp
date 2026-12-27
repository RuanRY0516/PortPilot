#include <cstdio>
#include "table.h"
#include <dwmapi.h>
#include "dashboard.h"
#include "tcp_scanner.h"
#include "udp_scanner.h"
#include <windowsx.h>
#include <algorithm>
#include <cstring>

using namespace PortPilot;
using namespace Ui;
using std::to_wstring;

namespace {
constexpr int top=186, step=38;
enum Action { Live, History, All, Tcp, Udp, Pause, Refresh, Copy, Clear };
struct Button { Action action; int x,y,w; };

std::wstring label(const Item& item) {
    if(item.event=="OPENED") return L"新增";
    if(item.event=="RELEASED") return L"释放";
    if(item.event=="ERROR") return L"失败";
    if(item.event=="RECOVERED") return L"恢复";
    return item.tcp ? L"监听" : L"绑定";
}

bool copyText(HWND hwnd,const std::wstring& text) {
    if(!OpenClipboard(hwnd)) return false;
    bool copied=false;
    const auto bytes=(text.size()+1)*sizeof(wchar_t);
    HGLOBAL data=GlobalAlloc(GMEM_MOVEABLE,bytes);
    if(data) {
        if(auto p=GlobalLock(data)) {
            std::memcpy(p,text.c_str(),bytes);
            GlobalUnlock(data);
            if(EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,data)) { data=nullptr; copied=true; }
        }
        if(data) GlobalFree(data);
    }
    CloseClipboard();
    return copied;
}

struct Window {
    HWND hwnd{},search{};
    HBRUSH editBrush=CreateSolidBrush(field);
    HFONT editFont{};
    Dashboard model;
    ParentList parents;
    ProcessList names;
    Column sort=Column::PortNumber;
    bool descending=false, popup=false, pathValid=false;
    int hot=-1, hotColumn=-1;
    std::wstring notice;
    Table table() const { return {width-324,history,sort,descending}; }
    std::vector<Item> items;
    std::vector<Button> buttons;
    std::wstring clock,path;
    int width{},height{},dpi=96,protocol=0,offset=0,index=-1;
    bool paused=false,history=false;

    ~Window() { DeleteObject(editBrush); if(editFont) DeleteObject(editFont); }
    int px(int n) const { return MulDiv(n,dpi,96); }
    int unit(int n) const { return MulDiv(n,96,dpi); }
    int rows() const { return std::max(1,(height-top-50)/step); }
    int limit() const { return std::max(0,static_cast<int>(items.size())-rows()); }
    void redraw() { InvalidateRect(hwnd,nullptr,FALSE); }
    void layout() {
        RECT r{};
        GetClientRect(hwnd,&r);
        width=unit(r.right); height=unit(r.bottom);
        offset=std::clamp(offset,0,limit());
        if(search) {
            auto font=CreateFontW(-px(15),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,
                                   CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
            SendMessageW(search,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
            if(editFont) DeleteObject(editFont);
            editFont=font;
            MoveWindow(search,px(82),px(96),px(width-753),px(23),TRUE);
        }
        redraw();
    }
    void select(int n,bool focus=false) {
        if(n<0 || n>=static_cast<int>(items.size())) n=-1;
        index=n; path.clear(); pathValid=false;
        if(n>=0) {
            const auto& entry=items[n];
            if(history) path=L"历史记录未采集路径";
            else if(model.error(entry.tcp)) path=L"查询失败，暂不显示路径";
            else {
                auto name=getProcessPath(entry.row.pid);
                if(name=="Access Denied") path=L"当前权限无法读取路径。仍可查看端口、PID 和进程名。";
                else if(name=="Path unavailable") path=L"路径不可用";
                else { path=wide(name); pathValid=true; }
            }
            if(focus) offset=std::clamp(offset,n-rows()+1,n);
        }
        redraw();
    }
    void rebuild(bool reset) {
        wchar_t query[256]{};
        GetWindowTextW(search,query,256);
        auto filtered=model.visible(history,protocol,utf8(query));
        orderRows(filtered,sort,descending);
        int next=-1;
        if(!reset && index>=0) {
            for(int n=0;n<static_cast<int>(filtered.size());++n)
                if(items[index].same(filtered[n])) { next=n; break; }
        }
        items.swap(filtered);
        offset=reset?0:std::clamp(offset,0,limit());
        if(next<0 && !items.empty() && (reset || index<0)) next=offset;
        if(next>=0 && !reset && index>=0 && !history && !model.error(items[next].tcp) && path!=L"查询失败，暂不显示路径") {
            index=next;
            redraw();
        } else select(next);
    }
    void sample() {
        names=getProcessList(parents);
        auto t=scanTcpPorts(names),u=scanUdpPorts(names);
        SYSTEMTIME now{};
        GetLocalTime(&now);
        char stamp[32]{};
        std::snprintf(stamp,sizeof stamp,"%02d:%02d:%02d",now.wHour,now.wMinute,now.wSecond);
        clock=wide(stamp);
        model.update(std::move(t),std::move(u),stamp);
        rebuild(false);
    }
    std::wstring parent(const Item& item) const {
        return wide(parentLabel(item.row.pid,names,parents));
    }
    std::wstring bindings(const Item& item) const {
        return wide(model.bindings(item.row.pid));
    }
    void put(const std::wstring& value) {
        notice=copyText(hwnd,value)?L"已复制到剪贴板":L"复制失败，请重试";
        SetTimer(hwnd,2,1700,nullptr);
        redraw();
    }
    void context(int x,int y) {
        if(x<24 || x>=width-342 || y<top || y>=top+rows()*step) return;
        select(offset+(y-top)/step);
        if(index<0 || !items[index].row.port) return;
        const auto item=items[index];
        auto menu=CreatePopupMenu();
        if(!menu) return;
        AppendMenuW(menu,MF_STRING,1,L"复制详情");
        AppendMenuW(menu,MF_STRING,2,L"复制端口号");
        AppendMenuW(menu,MF_STRING,3,L"复制 PID");
        AppendMenuW(menu,MF_STRING,4,L"复制进程名");
        if(!history) {
            AppendMenuW(menu,MF_STRING|(pathValid?0:MF_GRAYED),5,L"复制完整路径");
            AppendMenuW(menu,MF_STRING,6,L"复制关联端口");
        }
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,7,L"只看此 PID");
        AppendMenuW(menu,MF_STRING,8,L"只看此端口");
        POINT pt{px(x),px(y)};
        ClientToScreen(hwnd,&pt);
        popup=true;
        auto action=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr);
        popup=false;
        DestroyMenu(menu);
        switch(action) {
        case 1: activate(Copy); break;
        case 2: put(to_wstring(item.row.port)); break;
        case 3: put(to_wstring(item.row.pid)); break;
        case 4: put(wide(item.row.process)); break;
        case 5: if(pathValid) put(path); break;
        case 6: put(bindings(item)); break;
        case 7: case 8: {
            protocol=0;
            auto query=action==7 ? L"pid:"+to_wstring(item.row.pid) : L"port:"+to_wstring(item.row.port);
            SetWindowTextW(search,query.c_str());
            rebuild(true);
            break;
        }
        }
    }
    void hover(int x,int y) {
        int next=-1;
        for(const auto& b:buttons)
            if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+34) next=b.action;
        int col=table().columnAt(x,y);
        if(next!=hot || col!=hotColumn) { hot=next; hotColumn=col; redraw(); }
        if(next>=0 || col>=0) SetCursor(LoadCursorW(nullptr,IDC_HAND));
    }
    void activate(Action a) {
        if(a==Pause) { paused=!paused; if(!paused) sample(); redraw(); return; }
        if(a==Refresh) { sample(); return; }
        if(a==Clear) { SetWindowTextW(search,L""); SetFocus(search); return; }
        if(a==Copy) {
            if(index>=0) {
                const auto& i=items[index];
                auto details=(i.tcp?L"TCP  ":L"UDP  ")+wide(formatAddress(i.row.address))+
                    L":"+to_wstring(i.row.port)+L"  PID "+to_wstring(i.row.pid)+L"  "+wide(i.row.process);
                if(history) details+=L"\r\n"+wide(i.time)+L" "+label(i);
                else details+=L"\r\n父进程："+parent(i)+L"\r\n关联端口："+bindings(i)+L"\r\n"+path;
                put(details);
            }
            return;
        }
        if(a==History || a==Live) {
            history=a==History;
            sort=history?Column::Time:Column::PortNumber;
            descending=history;
        }
        else protocol=static_cast<int>(a)-All;
        rebuild(true);
    }
    void click(int x,int y) {
        for(const auto& b:buttons) {
            if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+34) {
                activate(b.action); return;
            }
        }
        SetFocus(hwnd);
        const int header=table().columnAt(x,y);
        if(header>=0) {
            const auto key=static_cast<Column>(header);
            descending=key==sort ? !descending : key==Column::Time;
            sort=key;
            rebuild(false);
            if(index>=0) offset=std::clamp(offset,index-rows()+1,index);
            return;
        }
        if(y<top || y>=top+rows()*step) return;
        if(x>=width-342 && x<width-320 && limit()>0) {
            offset=std::clamp(MulDiv(y-top,limit(),rows()*step),0,limit());
            redraw();
        } else if(x>=24 && x<width-342) select(offset+(y-top)/step);
    }

    void draw(Canvas c) {
        const int side=width-304, end=width-324, body=height-194;
        c.box(0,0,width+2,height+2,bg);
        c.box(0,0,width,72,panel);
        c.box(24,18,36,36,green,9);
        for(int k=0;k<3;++k) c.box(32+8*k,35-5*k,5,10+5*k,bg,2);
        c.text(72,11,155,46,L"PortPilot",white,24,true);
        c.text(196,22,65,30,L"v"+wide(PORTPILOT_VERSION),muted,13);
        buttons.clear();
        auto button=[&](Action a,int x,int y,int w,const std::wstring& s,bool active=false) {
            buttons.push_back({a,x,y,w});
            c.box(x,y,w,34,a==hot?RGB(42,72,91):active?selected:field,7);
            c.text(x,y,w,34,s,active?green:white,14,active,DT_CENTER);
        };
        button(Live,268,19,96,L"实时端口",!history);
        button(History,372,19,96,L"变更历史",history);
        const bool failed=model.error(true)||model.error(false);
        const auto accent=failed||paused?orange:green;
        c.box(width-393,32,9,9,accent,5);
        c.text(width-374,18,192,36,(paused?L"已暂停   ":failed?L"采集异常   ":L"监控中   ")+clock,accent);
        button(Pause,width-192,19,80,paused?L"继续":L"暂停");
        button(Refresh,width-104,19,80,L"刷新");
        c.box(24,87,width-654,39,field,7);
        c.text(38,88,44,37,L"搜索",muted,14);
        button(Clear,width-669,89,34,L"×");
        button(All,width-614,89,60,L"全部",protocol==0);
        button(Tcp,width-548,89,60,L"TCP",protocol==1);
        button(Udp,width-482,89,60,L"UDP",protocol==2);
        overview(c,model,width-385);
        c.box(24,144,end-24,body,panel,10);
        c.box(side,144,280,body,panel,10);
        auto drawRow=[&](int y,const Item& i) {
            const auto& r=i.row;
            const int last=table().last();
            c.text(40,y,70,step,r.port?to_wstring(r.port):L"—",white,14,true);
            c.text(110,y,58,step,i.tcp?L"TCP":L"UDP",i.tcp?blue:green,14);
            c.text(174,y,144,step,r.port?wide(formatAddress(r.address)):L"—",white,14);
            c.text(322,y,78,step,r.port?to_wstring(r.pid):L"—",white,14);
            c.text(408,y,last-416,step,wide(r.process),white,14);
            if(history) c.text(last+53,y,90,step,wide(i.time),muted,14);
            c.text(last,y,history?48:80,step,label(i),
                   i.event=="RELEASED"||i.error?orange:green,14);
        };
        table().header(c,hotColumn);
        c.box(24,184,end-24,1,line);
        for(int r=0;r<rows() && r+offset<static_cast<int>(items.size());++r) {
            int y=top+r*step;
            if(r+offset==index) {
                c.box(24,y,end-24,step,selected);
                c.box(24,y,3,step,green);
            }
            drawRow(y,items[r+offset]);
        }
        if(items.empty())
            c.text(25,225,end-25,65,history?L"暂无匹配的变更记录":L"未找到匹配的端口",muted,16,false,DT_CENTER);
        if(limit()>0) {
            int track=rows()*step;
            int thumb=std::max(22,MulDiv(track,rows(),static_cast<int>(items.size())));
            c.box(end-9,top+MulDiv(track-thumb,offset,limit()),5,thumb,muted,3);
        }
        int x=side+18;
        c.text(x,150,230,34,history?L"事件详情":L"端口详情",muted,14);
        if(index>=0) {
            const auto& i=items[index];
            const auto& r=i.row;
            c.text(x,185,246,38,(i.tcp?L"TCP  ":L"UDP  ")+(r.port?to_wstring(r.port):label(i)),white,24,true);
            c.text(x,227,245,25,history?wide(i.time)+L"   "+label(i):wide(formatAddress(r.address)),green,15);
            if(r.port) {
                c.text(x,254,245,23,wide(addressHint(r.address)),muted,13);
                const auto hint=serviceHint(i.tcp,r.port);
                c.text(x,279,245,23,hint.empty()?L"常见用途：未收录":L"常见用途："+wide(hint),blue,14);
                c.box(x,313,244,1,line);
                c.text(x,323,244,27,wide(r.process),white,16,true);
                c.text(x,352,244,23,L"PID   "+to_wstring(r.pid),muted,14);
                if(history) {
                    c.text(x,386,240,26,L"记录时的本地地址",muted,13);
                    c.text(x,414,244,26,wide(formatAddress(r.address)),white,15);
                } else {
                    c.text(x,377,244,23,L"父进程   "+parent(i),white,13);
                    c.text(x,403,244,24,L"关联端口   "+bindings(i),white,13);
                    c.box(x,438,244,1,line);
                    c.text(x,447,240,24,L"可执行文件路径",muted,13);
                    c.text(x,474,244,std::max(44,height-586),path,pathValid?white:orange,13,false,DT_WORDBREAK|DT_EDITCONTROL);
                }
                button(Copy,x,height-104,244,L"复制详情");
            } else if(i.error) c.text(x,288,244,32,L"Windows 错误 "+to_wstring(i.error),orange);
        } else c.text(x,207,248,34,L"选择左侧记录查看详情",muted);
        if(!notice.empty()) c.text(24,height-45,width-48,41,notice,green);
        else c.text(24,height-45,width-48,41,failed?
            L"采集异常，保留最近一次有效结果。TCP 错误码 "+to_wstring(model.error(true))+L"   UDP 错误码 "+to_wstring(model.error(false)):
            to_wstring(items.size())+L" 条匹配    ·    本机 IPv4    ·    每秒采样    ·    单击列头排序    ·    右键复制或筛选    ·    Ctrl+F 搜索",failed?orange:muted,13);
    }
};

LRESULT CALLBACK procedure(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_NCCREATE) {
        const auto create=reinterpret_cast<CREATESTRUCTW*>(lp);
        auto w=static_cast<Window*>(create->lpCreateParams);
        w->hwnd=h;
        w->dpi=static_cast<int>(GetDpiForWindow(h));
        SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(w));
    }
    auto data=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(!data) return DefWindowProcW(h,msg,wp,lp);
    auto& w=*data;
    switch(msg) {
    case WM_CREATE: {
        BOOL dark=TRUE;
        DwmSetWindowAttribute(h,20,&dark,sizeof(dark));
        COLORREF caption=panel;
        DwmSetWindowAttribute(h,35,&caption,sizeof(caption));
        w.search=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,
            0,0,1,1,h,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!w.search) return -1;
        SendMessageW(w.search,EM_SETLIMITTEXT,255,0);
        w.layout();
        w.sample();
        if(!SetTimer(h,1,1000,nullptr)) return -1;
        return 0;
    }
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={w.px(1040),w.px(685)};
        return 0;
    case WM_SIZE:
        if(wp!=SIZE_MINIMIZED) w.layout();
        return 0;
    case WM_DPICHANGED: {
        w.dpi=HIWORD(wp);
        auto r=reinterpret_cast<RECT*>(lp);
        SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER);
        w.layout();
        return 0;
    }
    case WM_TIMER:
        if(wp==2) { KillTimer(h,2); w.notice.clear(); w.redraw(); }
        else if(wp==1 && !w.paused && !w.popup) w.sample();
        return 0;
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT track{sizeof(TRACKMOUSEEVENT),TME_LEAVE,h,0};
        TrackMouseEvent(&track);
        w.hover(w.unit(GET_X_LPARAM(lp)),w.unit(GET_Y_LPARAM(lp)));
        return 0;
    }
    case WM_MOUSELEAVE: w.hover(-1,-1); return 0;
    case WM_RBUTTONUP: w.context(w.unit(GET_X_LPARAM(lp)),w.unit(GET_Y_LPARAM(lp))); return 0;
    case WM_COMMAND:
        if(HIWORD(wp)==EN_CHANGE && w.search) w.rebuild(true);
        return 0;
    case WM_CTLCOLOREDIT: {
        auto dc=reinterpret_cast<HDC>(wp);
        SetBkColor(dc,field);
        SetTextColor(dc,white);
        return reinterpret_cast<LRESULT>(w.editBrush);
    }
    case WM_LBUTTONDOWN: w.click(w.unit(GET_X_LPARAM(lp)),w.unit(GET_Y_LPARAM(lp))); return 0;
    case WM_MOUSEWHEEL:
        w.offset=std::clamp(w.offset+(GET_WHEEL_DELTA_WPARAM(wp)>0?-3:3),0,w.limit());
        w.redraw(); return 0;
    case WM_KEYDOWN:
        if(wp==VK_SPACE) w.activate(Pause);
        else if(wp==VK_F5) w.sample();
        else if(!w.items.empty()) {
            int delta=wp==VK_UP?-1:wp==VK_DOWN?1:wp==VK_NEXT?w.rows():wp==VK_PRIOR?-w.rows():0;
            if(delta) w.select(std::clamp(w.index+delta,0,static_cast<int>(w.items.size())-1),true);
        }
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC live=BeginPaint(h,&ps);
        if(w.width>0 && w.height>0) {
            HDC memory=CreateCompatibleDC(live);
            const int x=w.px(w.width+2),y=w.px(w.height+2);
            auto bitmap=CreateCompatibleBitmap(live,x,y);
            auto old=SelectObject(memory,bitmap);
            w.draw({memory,w.dpi});
            BitBlt(live,0,0,x,y,memory,0,0,SRCCOPY);
            SelectObject(memory,old);
            DeleteObject(bitmap);
            DeleteDC(memory);
        }
        EndPaint(h,&ps);
        return 0;
    }
    case WM_DESTROY: KillTimer(h,1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
} // namespace

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR,int show) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Window w;
    WNDCLASSW cls{};
    cls.lpfnWndProc=procedure;
    cls.hInstance=instance;
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    cls.lpszClassName=L"PortPilotDesktop";
    if(!RegisterClassW(&cls)) return 1;
    w.dpi=static_cast<int>(GetDpiForSystem());
    auto h=CreateWindowExW(0,cls.lpszClassName,L"PortPilot  ·  本机端口监控",
        WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,
        std::min(w.px(1190),GetSystemMetrics(SM_CXSCREEN)),
        std::min(w.px(775),GetSystemMetrics(SM_CYSCREEN)-48),
        nullptr,nullptr,instance,&w);
    if(!h) return 1;
    ShowWindow(h,show);
    MSG m{};
    while(GetMessageW(&m,nullptr,0,0)>0) {
        if(m.message==WM_KEYDOWN && m.wParam=='F' && (GetKeyState(VK_CONTROL)&0x8000)) {
            SetFocus(w.search);
            SendMessageW(w.search,EM_SETSEL,0,-1);
            continue;
        }
        if(m.message==WM_KEYDOWN && m.wParam==VK_ESCAPE && m.hwnd==w.search) {
            SetWindowTextW(w.search,L"");
            SetFocus(h);
            continue;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}
