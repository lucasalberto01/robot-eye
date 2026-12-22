#pragma once
#include <MD_MAX72xx.h>
#include "EyeEngine.h"

enum State { AWAKE, SLEEPING, ANGRY };

class Persona {
public:
    // Preserve values and public API used by the web/motor controller.
    enum emotion_t { E_NONE, E_NEUTRAL, E_BLINK, E_WINK, E_LOOK_L, E_LOOK_R,
        E_LOOK_U, E_LOOK_D, E_ANGRY, E_SAD, E_EVIL, E_EVIL2, E_SQUINT,
        E_DEAD, E_SCAN_UD, E_SCAN_LR, E_SQUINT_BLINK, E_IDLE, E_HEART, E_SLEEP };
    Persona() = default;
    void begin(uint8_t moduleStart=0);
    bool runAnimation();
    void setAnimation(emotion_t e, bool r, bool b=false, bool force=false);
    void setBlinkTime(uint16_t t) { engine_.setBlinkMinimum(t); }
    void setAutoBlink(bool b) { engine_.setAutoBlink(b); }
    bool setText(const char* text);
    void setState(State state);
    void processCommand(const char* command);
    void setEmotion(EyeEngine::Emotion emotion);
    void lookAt(float x,float y);
private:
    EyeEngine engine_;
    State state_=AWAKE;
    uint8_t moduleStart_=0;
    uint32_t lastFrame_=0, lastScroll_=0;
    bool explicitSleep_=false;
    char text_[128]={};
    bool textActive_=false;
    uint8_t charColumns_[8]={}, column_=0, count_=0, padding_=0;
    uint16_t textIndex_=0;
    void render(const EyeEngine::Frame& frame);
    void scroll(uint32_t now);
    void cancelText();
};
using Emotion = Persona::emotion_t;
