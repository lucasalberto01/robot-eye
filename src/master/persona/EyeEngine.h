#pragma once
#include <stdint.h>
#include <math.h>

// Hardware-independent 16x8 animation engine. Time is supplied by the caller.
class EyeEngine {
public:
    enum Emotion : uint8_t { Neutral, Happy, Sad, Angry, Surprise, Sleep, Thinking, Confused, Tired, Evil, Evil2, Squint, Dead, Heart };
    enum Phase : uint8_t { Exit, Enter, Loop };
    struct Pose { float w, h, tilt, curve, y, asym; };
    struct Frame { uint16_t rows[8]; }; // bit 15 is the leftmost pixel
    EyeEngine() { reset(0); }
    void reset(uint32_t now) {
        emotion_ = Neutral; from_ = mid_ = to_ = shape(Neutral);
        start_ = gazeStart_ = blinkStart_ = now; duration_ = gazeDuration_ = 0;
        gx_ = gy_ = fx_ = fy_ = tx_ = ty_ = 0;
        blinking_ = returning_ = gazeReturning_ = false; wink_ = false;
        nextBlink_ = now + 3500; nextGaze_ = now + 7000;
        split_ = .27f; random_ = now ^ 0x6d2b79f5u; speed_ = 1;
        lastFrame_ = Frame{}; dirty_ = true;
    }
    void setSpeed(float speed) { speed_ = bound(speed, .25f, 2); }
    void setAutoBlink(bool enabled) { autoBlink_ = enabled; }
    void setBlinkMinimum(uint16_t ms) { blinkMinimum_ = ms; }
    void setOrganic(bool enabled) { organic_ = enabled; }
    Emotion emotion() const { return emotion_; }
    Phase phase(uint32_t now) const {
        float p = progress(now);
        return p >= 1 ? Loop : (p < split_ ? Exit : Enter);
    }
    float progress(uint32_t now) const { return duration_ ? clamp(float(now-start_)/duration_) : 1; }
    Pose pose(uint32_t now) const {
        float p = progress(now);
        return p < split_ ? mix(from_, mid_, ease(p/split_)) : mix(mid_, to_, ease((p-split_)/(1-split_)));
    }
    void setEmotion(Emotion e, uint32_t now, uint16_t hold = 0) {
        if (e == emotion_) {
            // A permanent command cancels a pending return. Repeating a
            // temporary command preserves the original emotion and restarts
            // its hold after any remaining part of the entry transition.
            if (!hold) returning_ = false;
            else if (returning_) {
                const uint32_t elapsed = now - start_;
                const uint32_t remaining = elapsed < duration_ ? duration_ - elapsed : 0;
                returnAt_ = now + remaining + scaled(hold);
            }
            return;
        }
        returning_ = false;
        Pose a = pose(now);
        Emotion previous = emotion_;
        from_ = a; to_ = shape(e); mid_ = a; split_ = .27f;
        uint32_t ms = 520;
        if (e == Sleep) { ms = 1600; mid_ = {4,2.8f,0,0,.4f,0}; split_ = .42f; }
        else if (e == Surprise) { ms = 280; mid_ = {4,2,0,0,0,0}; split_ = .18f; }
        else if (previous == Sleep) { ms = 950; mid_ = {4,2,0,0,.5f,0}; split_ = .45f; }
        else if (e == Happy) { ms = 600; mid_.h = smaller(a.h,1.5f); mid_.tilt = mid_.curve = 0; }
        else if (e == Angry) { ms = 550; mid_.h = smaller(a.h,2.5f); mid_.tilt = 0; }
        else { mid_.h = smaller(a.h,2.8f); mid_.tilt *= .4f; mid_.curve *= .4f; }
        emotion_ = e; start_ = now; duration_ = scaled(ms);
        if (hold) { returning_ = true; returnEmotion_ = previous; returnAt_ = now + duration_ + scaled(hold); }
    }
    void look(float x, float y, uint32_t now, uint16_t hold = 0) {
        sampleGaze(now); fx_=gx_; fy_=gy_; tx_=bound(x,-2,2); ty_=bound(y,-1,1);
        gazeStart_=now; gazeDuration_=scaled(330);
        gazeReturning_=hold!=0; gazeReturnAt_=now+gazeDuration_+scaled(hold);
        nextGaze_=now+8000;
    }
    void blink(uint32_t now, bool wink = false) {
        blinking_=true; blinkStart_=now; wink_=wink; blinkDuration_=scaled(280);
        nextBlink_=now+blinkMinimum_+random(3500);
    }
    void startle(uint32_t now) { if(emotion_==Surprise) return; bool wasSleeping=emotion_==Sleep; setEmotion(Surprise,now,900); if(wasSleeping) returnEmotion_=Neutral; }
    bool update(uint32_t now, Frame &out) {
        if (returning_ && due(now, returnAt_)) { Emotion e=returnEmotion_; returning_=false; setEmotion(e,now); }
        if (gazeReturning_ && due(now,gazeReturnAt_)) look(0,0,now);
        if (emotion_ != Sleep && phase(now)==Loop) {
            if (autoBlink_ && !blinking_ && due(now,nextBlink_)) blink(now);
            if (organic_ && emotion_==Neutral && due(now,nextGaze_)) look(random(2)?1:-1,0,now,1500);
        }
        sampleGaze(now);
        float closure=0;
        if (blinking_) {
            float t=float(now-blinkStart_)/blinkDuration_;
            if(t>=1) blinking_=false;
            else closure=t<.36f?ease(t/.36f):1-ease((t-.36f)/.64f);
        }
        Pose p=pose(now); Frame frame{};
        // Icons appear once their entry completes; the preceding pose narrows first.
        bool icon=phase(now)==Loop && (emotion_==Heart || emotion_==Dead);
        static const uint8_t heart[8]={0x00,0x66,0xff,0xff,0x7e,0x3c,0x18,0};
        static const uint8_t dead[8]={0,0x42,0x24,0x18,0x18,0x24,0x42,0};
        for (int y=0;y<8;++y) for(int x=0;x<16;++x) {
            bool lit=false;
            if(icon) { const uint8_t* b=emotion_==Heart?heart:dead; lit=(b[y] & (0x80u>>(x%8)))!=0; }
            else for(int i=0;i<2;++i){
                float dx=x-(3.5f+8*i+gx_);
                float dy=y-(3.5f+p.y+gy_+p.asym*(i==0?-.6f:.6f));
                float w=p.w/2, h=larger(.52f,p.h/2*(1-.95f*(wink_&&i==1?0:closure)));
                // Align fully closed eyes to one actual matrix row, including fractional gaze.
                if(h<.65f) dy=y-roundf(3.5f+p.y+gy_+p.asym*(i==0?-.6f:.6f));
                float cy=dy-p.tilt*dx*(i==0?1:-1)-p.curve*(dx/w)*(dx/w);
                float d=smaller(w+.04f-fabsf(dx),h+.04f-fabsf(cy));
                if(h>1.7f)d=smaller(d,(w+h-.65f-fabsf(dx)-fabsf(cy))*.7f);
                if(d>=0)lit=true;
            }
            if(lit)frame.rows[y]|=uint16_t(0x8000u>>x);
        }
        bool changed=dirty_;
        for(int y=0;y<8;++y) if(frame.rows[y]!=lastFrame_.rows[y]) changed=true;
        lastFrame_=frame; out=frame; dirty_=false; return changed;
    }
    void invalidate() { dirty_=true; }
    static Pose shape(Emotion e) {
        switch(e){
            case Happy:return {4,2,0,-1.5f,0,0};
            case Sad:return {4,3,-.65f,0,.6f,0};
            case Angry:return {5,3,.75f,0,0,0};
            case Surprise:return {5,6,0,0,-.2f,0};
            case Sleep:return {5,.85f,0,0,1,0};
            case Thinking:return {3.5f,3,0,0,-.5f,.7f};
            case Confused:return {4,4,-.2f,0,0,1};
            case Tired:return {4,2.4f,0,0,.7f,0};
            case Evil:return {5,3,1,0,0,0};
            case Evil2:return {5,3,.7f,0,0,1};
            case Squint:return {5,1.4f,0,0,0,0};
            case Heart:case Dead:return {4,1,0,0,0,0};
            default:return {4,4,0,0,0,0};
        }
    }
private:
    Emotion emotion_, returnEmotion_;
    Pose from_, mid_, to_;
    uint32_t start_, duration_, gazeStart_, gazeDuration_, blinkStart_, blinkDuration_=280;
    uint32_t nextBlink_, nextGaze_, returnAt_, gazeReturnAt_, random_;
    float split_, speed_, gx_, gy_, fx_, fy_, tx_, ty_;
    bool blinking_, wink_, returning_, gazeReturning_, dirty_;
    bool autoBlink_=true, organic_=true;
    uint16_t blinkMinimum_=2600;
    Frame lastFrame_;
    static float smaller(float a,float b){return a<b?a:b;}
    static float larger(float a,float b){return a>b?a:b;}
    static float bound(float a,float lo,float hi){return larger(lo,smaller(a,hi));}
    static float clamp(float a){return bound(a,0,1);}
    static float ease(float a){a=clamp(a);return a*a*(3-2*a);}
    static float lerp(float a,float b,float t){return a+(b-a)*t;}
    static Pose mix(Pose a,Pose b,float t){return {lerp(a.w,b.w,t),lerp(a.h,b.h,t),lerp(a.tilt,b.tilt,t),lerp(a.curve,b.curve,t),lerp(a.y,b.y,t),lerp(a.asym,b.asym,t)};}
    static bool due(uint32_t n,uint32_t at){return int32_t(n-at)>=0;}
    uint32_t scaled(uint32_t ms) const {return uint32_t(ms/speed_);}
    uint32_t random(uint32_t limit){random_=1664525u*random_+1013904223u;return (random_>>8)%limit;}
    void sampleGaze(uint32_t now){
        float t=gazeDuration_?clamp(float(now-gazeStart_)/gazeDuration_):1;
        float k=ease(t)+.18f*sinf(3.14159265f*t)*t;
        gx_=lerp(fx_,tx_,k);gy_=lerp(fy_,ty_,ease(t));
    }
};
