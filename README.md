# Robot-eye 🤖

<p align="center">
  <img width="460" height="auto" src="https://github.com/lucasalberto01/robot-eye/assets/29151352/0019a6b6-f43f-4883-b67c-b0a6fffccd30">
</p>

This GitHub project consists of a control system for a mobile robot equipped with an ESP32, a MAX7219 LED display and a 3s2p battery. The main objective is to allow controlling the robot in an intuitive and fun way, using features such as animated eyes, speed control and display of texts in the eyes.

In open field tests, we were able to control it at a distance of 100 meters

## Compile

```
copy config.sample.h config.h
```

## Hardware/Software

- PlatformIO
- Esp32
- Led MAX7219
- Baterry 3s2p
- Antenna 9dbi

## Features

- Real time controller
- Change eye types
- Control the two treadmills
- Control movement speed
- Display texts in eyes
- Two types of joystick for control
- FVP (option)
- Change FPV resolution (option)
- Controller with Wi-Fi
- Autonomy of more than 6 hours

### Future feature

- Encoder in motors
- SLAM

## Challenges

One of the main challenges was the interference it experiences from other 2.4 GHz networks. This leads to high latency at certain times, which can result in a loss of control.

## Conclusion

This project offers a complete platform for controlling a mobile robot with additional features such as animated eyes and the possibility of customization. It's a great choice for robotics and programming enthusiasts who want to experiment and explore the potential of the ESP32 in remotely controlled robot designs.


## RobotEyes V4 (animation engine)

This branch replaces the master controller's eye animation player with a portable procedural engine. It keeps the ESP32, two FC16/MAX7219 modules and the existing WebSocket command routing.

### Browser simulator

Open [simulator/index.html](simulator/index.html) locally in your browser (no server or dependencies required). Try different expressions, independent gaze, blink, startle, sleep/wake, speed and automatic demo. The default is a binary 16×8 matrix; individual PWM is only simulated and is not implemented on the MAX7219 firmware.

### ESP32 firmware

Copy `src/master/config.sample.h` to `src/master/config.h` (or keep your local configuration), then use PlatformIO:

    pio run -e esp32dev
    pio run -e esp32dev -t upload

Before uploading, configure actual motor, display and optional servo GPIOs, Wi-Fi and host settings. Servo pins default to disabled (-1), including in older configurations without these definitions. The master build uses the pinned ESP32 platform 6.12.0 (Arduino 2.0.17) and ESP32-compatible AsyncTCP. The camera-board environment is unchanged. Physical display orientation, connectivity and robot hardware still require testing.

The engine renders a 16-byte binary framebuffer, updates at up to ~60 FPS using millis(), and sends only changed frames. Emotion, gaze and blink have independent timing. Expression transitions use Exit / Enter / Loop, easing and anticipation; gaze uses a small overshoot. Commands interrupt transitions from the current interpolated pose. Sleep/wake have their own durations. The text scroller retains a bounded copy of messages (127 bytes), does not block and restores rendering when done.

### Commands

Send these through the existing robot WebSocket command channel:

- Persistent emotion: neutral, happy, sad, angry, thinking, confused, surprise, tired, sleep, wake
- Action: blink, wink, startle (temporary surprise)
- Independent gaze: eyes#left, eyes#right, eyes#up, eyes#down, eyes#center
- Legacy temporary expressions: evil, evil2, squint, dead, core
- Unrecognized commands are displayed as scrolling text, as before.
- Existing drive commands are unchanged. Legacy scan enum calls perform a temporary gaze rather than a full scan cycle. Old sprite tables remain in RobotEyes_Data.h for reference; the new renderer does not use them. Heart/dead icons are special binary poses, not fully blended shapes.

### Native smoke test

    g++ -std=c++11 -Wall -Wextra -Werror test/native/test_eye_engine.cpp -o /tmp/roboteyes-test
    /tmp/roboteyes-test
    node test/simulator/test_startle.js

The simulator is a JavaScript port of the procedural poses and timing, not a byte-for-byte firmware emulator.
