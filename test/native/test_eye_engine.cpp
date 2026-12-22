#include "../../src/master/persona/EyeEngine.h"
#include <cassert>
#include <cstdio>
int main() {
    EyeEngine e; EyeEngine::Frame f;
    e.reset(0); e.setAutoBlink(false); e.setOrganic(false);
    assert(e.update(0,f)); assert(!e.update(1,f));
    auto a=e.pose(5); e.setEmotion(EyeEngine::Happy,100);
    assert(e.phase(100)==EyeEngine::Exit); assert(e.pose(100).h==a.h);
    auto b=e.pose(250); e.setEmotion(EyeEngine::Sleep,250);
    assert(e.pose(250).h==b.h); assert(e.phase(1850)==EyeEngine::Loop);
    e.update(1850,f); assert(f.rows[5]!=0);
    e.startle(1900); e.update(3400,f); assert(e.emotion()==EyeEngine::Neutral);
    e.update(4000,f);
    auto normal=f;
    e.look(-2,0,4100,400); e.update(4430,f);
    bool changed=false; for(int i=0;i<8;++i) changed|=f.rows[i]!=normal.rows[i]; assert(changed);
    e.update(4900,f); e.update(5300,f);
    for(int i=0;i<8;++i) assert(f.rows[i]==normal.rows[i]);
    e.blink(5400); e.update(5500,f);
    int lit=0;for(auto row:f.rows)for(;row;row&=row-1)++lit;assert(lit<=12 && lit>0);
    e.reset(UINT32_MAX-100); e.setEmotion(EyeEngine::Happy,UINT32_MAX-50);
    assert(e.phase(700)==EyeEngine::Loop);
    std::puts("RobotEyes animation checks passed");
}
