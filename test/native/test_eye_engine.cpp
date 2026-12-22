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
    // Repeating a temporary expression must not erase the original return.
    e.reset(0); e.setAutoBlink(false); e.setOrganic(false);
    e.setEmotion(EyeEngine::Happy, 0);
    e.update(700, f);
    e.setEmotion(EyeEngine::Evil, 1000, 650);
    e.setEmotion(EyeEngine::Evil, 1100, 650);
    e.update(2100, f); assert(e.emotion() == EyeEngine::Evil);
    e.update(2170, f); assert(e.emotion() == EyeEngine::Happy);

    // Repeating after entry extends the hold; explicitly permanent wins.
    e.setEmotion(EyeEngine::Evil, 3000, 650);
    e.update(3600, f);
    e.setEmotion(EyeEngine::Evil, 3900, 650);
    e.update(4300, f); assert(e.emotion() == EyeEngine::Evil);
    e.update(4550, f); assert(e.emotion() == EyeEngine::Happy);
    e.setEmotion(EyeEngine::Evil, 5000, 650);
    e.setEmotion(EyeEngine::Evil, 5100);
    e.update(7000, f); assert(e.emotion() == EyeEngine::Evil);

    // A second startle must not make a temporary surprise permanent.
    e.reset(0); e.setAutoBlink(false); e.setOrganic(false);
    e.startle(100); e.startle(200);
    e.update(1280, f); assert(e.emotion() == EyeEngine::Neutral);
    std::puts("RobotEyes animation checks passed");
}
