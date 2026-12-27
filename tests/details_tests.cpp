#include "details.h"
#include <stdexcept>
#include <iostream>
using namespace PortPilot;
void check(bool test) { if (!test) throw std::runtime_error("details test failed"); }
int main()
{
    Dashboard model;
    PortInfo mysql{3306,9588,"mysqld.exe",{},0};
    PortInfo dbx{33060,9588,"mysqld.exe",{},0x7f000001};
    PortInfo cache{6379,72,"redis.exe",{},0};
    model.update({{mysql,dbx,cache},0},{{mysql},0},"23:59:59");
    check(model.processCount()==2 && model.changes()==0);
    check(model.bindings(9588)=="TCP 3306, 33060   UDP 3306");
    check(model.visible(false,0,"pid:9588").size()==3);
    check(model.visible(false,0,"port:3306").size()==2);
    check(model.visible(false,0,"port:9588").empty());
    check(addressHint(mysql.address)=="全部本机 IPv4 地址");
    check(addressHint(dbx.address)=="仅本机回环");
    check(serviceHint(true,3306)=="MySQL" && serviceHint(false,3306).empty());
    check(parentLabel(9588,{{100,"services.exe"}},{{9588,100}})=="services.exe  (100)");
    auto list=model.visible(false,1,"");
    orderRows(list,Column::PortNumber,true);
    check(list.front().row.port==33060 && list.back().row.port==3306);
    orderRows(list,Column::Pid,false);
    check(list.front().row.pid==72);
    model.update({{mysql},0},{{},5},"23:59:59");
    check(model.changes()==2);
    model.update({{mysql,cache},0},{{mysql},0},"00:00:01");
    auto history=model.visible(true,0,"");
    orderRows(history,Column::Time,true);
    check(history.front().time=="00:00:01" && model.changes()==3);
    std::cout<<"Detail checks passed.\n";
}
