#include "control.h"

#include <Arduino.h>
#include <ESP32_Servo.h>

#include "../config.h"

// Older local configs may not define these optional pins.
#ifndef SERVO_CAM_TITL
#define SERVO_CAM_TITL -1
#endif
#ifndef SERVO_CAM_PAN
#define SERVO_CAM_PAN -1
#endif

Servo tiltControl;
Servo panControl;

CamControl::CamControl() {
}

void CamControl::setup() {
    if (SERVO_CAM_TITL >= 0) tiltControl.attach(SERVO_CAM_TITL);
    if (SERVO_CAM_PAN >= 0) panControl.attach(SERVO_CAM_PAN);
    setCenter();
}

void CamControl::setCamTilt(int angle) {
    if (SERVO_CAM_TITL >= 0 && tiltControl.attached()) tiltControl.write(checkLimit(angle));
}

void CamControl::setCamPan(int angle) {
    if (SERVO_CAM_PAN >= 0 && panControl.attached()) panControl.write(checkLimit(angle));
}

void CamControl::setCenter() {
    setCamTilt(90);
    setCamPan(90);
}

int CamControl::checkLimit(int angle) {
    if (angle > 180) {
        return 180;
    } else if (angle < 0) {
        return 0;
    } else {
        return angle;
    }
}

void CamControl::test() {
    if ((SERVO_CAM_TITL < 0 || !tiltControl.attached()) &&
        (SERVO_CAM_PAN < 0 || !panControl.attached())) return;
    for (int i = 0; i < 180; i++) {
        setCamTilt(i);
        setCamPan(i);
        delay(10);
    }
}
