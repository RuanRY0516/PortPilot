#include "dashboard.h"
#include <stdexcept>
#include <iostream>

using namespace PortPilot;
void check(bool test) { if (!test) throw std::runtime_error("dashboard test failed"); }

int main()
{
    Dashboard model;
    PortInfo mysql{3306, 101, "MySQL.exe", {}, 0x7f000001};
    PortInfo other{33060, 102, "服务.exe", {}, 0};
    ScanResult tcp{{mysql,other},0};
    ScanResult udp{{other},0};
    model.update(tcp, udp, "12:00:00");
    check(model.visible(true,0,"").empty());
    check(model.visible(false,0,"3306").size()==1);
    check(model.visible(false,1,"mysql").size()==1);
    check(model.visible(false,2,"服务").size()==1);
    check(model.visible(false,0,"102").size()==2);
    check(model.visible(false,0,"127.0.0.1").size()==1);
    model.update({{},5},udp,"12:00:01");
    check(model.error(true)==5 && model.count(true)==2);
    model.update({},udp,"12:00:02");
    check(model.visible(true,1,"3306").at(0).event=="RELEASED");
    model.update(tcp,udp,"12:00:03");
    const auto events=model.visible(true,0,"3306");
    check(events.size()==2 && events.front().event=="OPENED");
    check(!events[0].same(events[1]));
    for(int i=0;i<600;++i)
        model.update(i%2 ? tcp : ScanResult{},udp,"12:00:04");
    check(model.visible(true,0,"").size()==1000);
    std::cout << "Dashboard tests passed.\n";
}
