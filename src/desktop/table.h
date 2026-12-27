#pragma once
#include "drawing.h"
#include "details.h"
#include <array>

namespace Ui {
struct Table {
    int end;
    bool history;
    PortPilot::Column sort;
    bool descending;
    int last() const { return end-(history?155:98); }
    int columnAt(int x,int y) const {
        if(y<144 || y>=185 || x<24 || x>=end) return -1;
        if(x<106) return 0;
        if(x<170) return 1;
        if(x<316) return 2;
        if(x<402) return 3;
        if(x<last()-4) return 4;
        return history && x>=last()+49 ? 6:5;
    }
    void header(Canvas c,int hot) const {
        const std::array<int,8> x={40,110,174,322,408,last(),last()+53,end};
        const std::array<const wchar_t*,7> titles={L"端口",L"协议",L"本地地址",L"PID",
                                                  L"进程",history?L"事件":L"状态",L"时间"};
        for(int i=0;i<(history?7:6);++i) {
            bool active=i==static_cast<int>(sort);
            std::wstring title=titles[i];
            if(active) title+=descending ? L" ↓":L" ↑";
            c.text(x[i],146,x[i+1]-x[i]-3,38,title,active?green:i==hot?white:muted,14,active);
        }
    }
};
inline void overview(Canvas c,const PortPilot::Dashboard& model,int x) {
    const std::array<const wchar_t*,4> labels={L"TCP",L"UDP",L"进程",L"变更"};
    const std::array<std::uint64_t,4> values={model.count(true),model.count(false),
                                              model.processCount(),model.changes()};
    for(int i=0;i<4;++i) {
        c.text(x,82,84,19,labels[i],muted,12,false,DT_CENTER);
        c.text(x,100,84,27,std::to_wstring(values[i]),i==3?green:white,18,true,DT_CENTER);
        if(i<3) c.box(x+87,91,1,30,line);
        x+=92;
    }
}
}
