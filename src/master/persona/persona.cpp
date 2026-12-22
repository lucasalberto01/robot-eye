#include "persona.h"
#include "../config.h"
#include <Arduino.h>
#include <string.h>

namespace { MD_MAX72XX display(HARDWARE_TYPE, CS_PIN, MAX_DEVICES); }

void Persona::begin(uint8_t moduleStart) {
    moduleStart_=moduleStart;
    display.begin();
    engine_.reset(millis());
    lastFrame_=millis()-17;
    state_=AWAKE;
}

void Persona::render(const EyeEngine::Frame& frame) {
    display.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    // MD_MAX72XX columns count from the right; module 0 is the right eye.
    for(uint8_t x=0;x<16;++x) {
        uint8_t column=0;
        for(uint8_t y=0;y<8;++y)
            if(frame.rows[y] & (0x8000u>>x)) column|=uint8_t(1u<<y);
        uint8_t physical=15-x;
        display.setColumn(moduleStart_+physical/8, physical%8, column);
    }
    display.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
}

void Persona::cancelText() {
    if(textActive_) { textActive_=false; engine_.invalidate(); }
}

bool Persona::setText(const char* text) {
    if(!text || !*text || textActive_) return false;
    strncpy(text_,text,sizeof(text_)-1);
    text_[sizeof(text_)-1]='\0';
    textActive_=true; textIndex_=column_=count_=padding_=0;
    display.clear(moduleStart_,moduleStart_+1);
    lastScroll_=millis();
    return true;
}

void Persona::scroll(uint32_t now) {
    if(now-lastScroll_<50) return;
    lastScroll_=now;
    uint8_t value=0;
    if(column_<count_) value=charColumns_[column_++];
    else if(padding_) {
        --padding_;
        if(!padding_ && text_[textIndex_]=='\0') { cancelText(); return; }
    } else if(text_[textIndex_]!='\0') {
        count_=display.getChar(text_[textIndex_++],sizeof(charColumns_),charColumns_);
        column_=0;
        padding_=text_[textIndex_]=='\0'?16:1;
        if(count_) value=charColumns_[column_++];
    } else { cancelText(); return; }
    display.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    display.transform(moduleStart_,moduleStart_+1,MD_MAX72XX::TSL);
    display.setColumn(moduleStart_,0,value);
    display.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
}

bool Persona::runAnimation() {
    const uint32_t now=millis();
    if(textActive_) { scroll(now); return !textActive_; }
    // At most ~60 FPS, transfer only changed frames.
    if(now-lastFrame_>=17) {
        lastFrame_=now;
        EyeEngine::Frame frame;
        if(engine_.update(now,frame)) render(frame);
    }
    return engine_.phase(now)==EyeEngine::Loop;
}

void Persona::setEmotion(EyeEngine::Emotion emotion) {
    cancelText();
    explicitSleep_=emotion==EyeEngine::Sleep;
    engine_.setEmotion(emotion,millis());
}

void Persona::lookAt(float x,float y) {
    cancelText();
    engine_.look(x,y,millis());
}

void Persona::setState(State state) {
    if(state==state_) return;
    state_=state;
    if(state==SLEEPING) { cancelText(); engine_.setEmotion(EyeEngine::Sleep,millis()); engine_.look(0,0,millis()); }
    else if(state==AWAKE && !explicitSleep_ && engine_.emotion()==EyeEngine::Sleep)
        engine_.setEmotion(EyeEngine::Neutral,millis());
    else if(state==ANGRY) setEmotion(EyeEngine::Angry);
}

void Persona::setAnimation(emotion_t e, bool r, bool b, bool force) {
    (void)force; // New engine always supports interruption from the current pose.
    if(e==E_NONE) return;
    cancelText();
    uint32_t now=millis();
    uint16_t hold=r?650:0;
    if(b) { explicitSleep_=false; engine_.setEmotion(EyeEngine::Neutral,now); engine_.look(0,0,now); return; }
    switch(e){
        case E_BLINK:case E_SQUINT_BLINK:engine_.blink(now);return;
        case E_WINK:engine_.blink(now,true);return;
        case E_LOOK_L:engine_.look(-2,0,now,hold);return;
        case E_LOOK_R:engine_.look(2,0,now,hold);return;
        case E_LOOK_U:case E_SCAN_UD:engine_.look(0,-1,now,hold?hold:650);return;
        case E_LOOK_D:engine_.look(0,1,now,hold);return;
        case E_SCAN_LR:engine_.look(2,0,now,hold?hold:650);return;
        default:break;
    }
    EyeEngine::Emotion target=EyeEngine::Neutral;
    switch(e){
        case E_ANGRY:target=EyeEngine::Angry;break;
        case E_SAD:target=EyeEngine::Sad;break;
        case E_EVIL:target=EyeEngine::Evil;break;
        case E_EVIL2:target=EyeEngine::Evil2;break;
        case E_SQUINT:target=EyeEngine::Squint;break;
        case E_DEAD:target=EyeEngine::Dead;break;
        case E_HEART:target=EyeEngine::Heart;break;
        case E_SLEEP:target=EyeEngine::Sleep;break;
        default:break;
    }
    explicitSleep_=target==EyeEngine::Sleep && !r;
    engine_.setEmotion(target,now,target==EyeEngine::Neutral?0:hold);
}

void Persona::processCommand(const char* command) {
    if(!command) return;
    if(!strcmp(command,"neutral") || !strcmp(command,"idle") || !strcmp(command,"wake")) {
        setEmotion(EyeEngine::Neutral); lookAt(0,0);
    } else if(!strcmp(command,"blink")) engine_.blink(millis());
    else if(!strcmp(command,"wink")) engine_.blink(millis(),true);
    else if(!strcmp(command,"happy")) setEmotion(EyeEngine::Happy);
    else if(!strcmp(command,"angry")) setEmotion(EyeEngine::Angry);
    else if(!strcmp(command,"sad")) setEmotion(EyeEngine::Sad);
    else if(!strcmp(command,"thinking")) setEmotion(EyeEngine::Thinking);
    else if(!strcmp(command,"confused")) setEmotion(EyeEngine::Confused);
    else if(!strcmp(command,"tired")) setEmotion(EyeEngine::Tired);
    else if(!strcmp(command,"surprise")) setEmotion(EyeEngine::Surprise);
    else if(!strcmp(command,"startle")) { cancelText(); engine_.startle(millis()); }
    else if(!strcmp(command,"sleep")) setEmotion(EyeEngine::Sleep);
    else if(!strcmp(command,"evil")) setAnimation(E_EVIL,true);
    else if(!strcmp(command,"evil2")) setAnimation(E_EVIL2,true);
    else if(!strcmp(command,"squint")) setAnimation(E_SQUINT,true);
    else if(!strcmp(command,"dead")) setAnimation(E_DEAD,true);
    else if(!strcmp(command,"core")) setAnimation(E_HEART,true);
    // Prefix prevents collisions with existing drive commands (left/right/up/down).
    else if(!strcmp(command,"eyes#left")) lookAt(-2,0);
    else if(!strcmp(command,"eyes#right")) lookAt(2,0);
    else if(!strcmp(command,"eyes#up")) lookAt(0,-1);
    else if(!strcmp(command,"eyes#down")) lookAt(0,1);
    else if(!strcmp(command,"eyes#center")) lookAt(0,0);
    else setText(command);
}
