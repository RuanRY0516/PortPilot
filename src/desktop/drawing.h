#pragma once
#include <windows.h>
#include <string>

namespace Ui {
inline constexpr COLORREF bg=RGB(14,20,30), panel=RGB(22,31,45), line=RGB(42,54,71),
    field=RGB(29,41,58), selected=RGB(27,63,76), white=RGB(237,243,252),
    muted=RGB(160,178,201), green=RGB(88,221,184), blue=RGB(122,181,255),
    orange=RGB(255,184,112);

inline std::wstring wide(const std::string& s) {
    const int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    if(n<=0) return {};
    std::wstring w(n,0);
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,w.data(),n);
    w.pop_back();
    return w;
}

inline std::string utf8(const wchar_t* s) {
    const int n=WideCharToMultiByte(CP_UTF8,0,s,-1,nullptr,0,nullptr,nullptr);
    if(n<=0) return {};
    std::string result(n,0);
    WideCharToMultiByte(CP_UTF8,0,s,-1,result.data(),n,nullptr,nullptr);
    result.pop_back();
    return result;
}

struct Canvas {
    HDC dc;
    int dpi;
    int px(int x) const { return MulDiv(x,dpi,96); }
    void box(int x,int y,int w,int h,COLORREF color,int radius=0) const {
        auto brush=CreateSolidBrush(color);
        RECT r{px(x),px(y),px(x+w),px(y+h)};
        if(radius) {
            auto old=SelectObject(dc,brush);
            auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
            RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius*2),px(radius*2));
            SelectObject(dc,pen);
            SelectObject(dc,old);
        } else FillRect(dc,&r,brush);
        DeleteObject(brush);
    }
    void text(int x,int y,int w,int h,const std::wstring& s,COLORREF color=white,
              int size=15,bool bold=false,UINT mode=DT_LEFT) const {
        RECT r{px(x),px(y),px(x+w),px(y+h)};
        auto font=CreateFontW(-px(size),0,0,0,bold?FW_BOLD:FW_NORMAL,0,0,0,
                DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
        auto old=SelectObject(dc,font);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,color);
        if(!(mode&DT_WORDBREAK)) mode|=DT_SINGLELINE|DT_VCENTER;
        DrawTextW(dc,s.c_str(),-1,&r,mode|DT_NOPREFIX|DT_END_ELLIPSIS);
        SelectObject(dc,old);
        DeleteObject(font);
    }
};
}
