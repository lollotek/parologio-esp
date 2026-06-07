/*
fairytwinkle 51
Halloween 53
Blink Rainbow 26
Running 15
fade 12
*/

#ifndef USERMOD_PAROLOGIO_H
#define USERMOD_PAROLOGIO_H
#define PAROLOGIO_VERSION "0.1.0-dev"

#include "wled.h"
#include <time.h>

class ParologioUsermod : public Usermod {
  private:
    #define maskMaxPixels 162
    uint16_t _totalLeds = maskMaxPixels;
    uint8_t maskLedsOn[maskMaxPixels];

    uint8_t bootState = 0;       // 0: Init, 1: Success, 2: Fail, 3: Normal
    unsigned long bootTimer = 0;
    uint8_t bootAnimFrame = 0;
    bool bootDone = false;

    #ifdef SIZE_50X50
      char const * oreArray[13] = {"dodici","una","due","tre","quattro","cinque","sei","sette","otto","nove","dieci","undici","dodici"};
      char const * minutiArray[6] = {"cinque","dieci","quarto","venti","venticinque","mezza"};
      byte const pinOreArray[13] = {44, 16, 12, 22, 59, 66, 55, 50, 25, 29, 39, 33, 44};
      byte const pinMinutiArray[6] = {93, 105, 77, 88, 88, 99};
      byte const pinPalliniArray[4] = {113, 112, 111, 110};
      byte const pinEL = 19;
      byte const pinSonoLe = 0;
      byte const pinE = 87;
      byte const pinUN = 84;
      byte const pinMeno = 73;
      byte const MAX_COLUMNS = 11;
      byte const MAX_ROWS = 10;
    #else
      char const * oreArray[12] = {"dodici","una","due","tre","quattro","cinque","sei","sette","otto","nove","dieci","undici"};
      char const * minutiArray[6] = {"cinque","dieci","un quarto","venti","venticinque","mezza"};
      byte const pinOreArray[12] = {64, 11, 14, 18, 21, 28, 34, 37, 42, 46, 50, 56};
      byte const pinMinutiArray[6] = {103, 84, 89, 98, 98, 78};
      byte const pinPalliniArray[4] = {115, 112, 113, 114};
      byte const pinEL = 8;
      byte const pinSonoLe = 0;
      byte const pinE = 70;
      byte const pinUN = 0;
      byte const pinMeno = 71;
      byte const MAX_COLUMNS = 14;
      byte const MAX_ROWS = 8;
    #endif
    #ifdef IS_STONE
      byte const pinStonePalliniArray[4] = {120, 133, 146, 159};
    #endif

    // configs
    bool enableSecondary = false;
    bool animateSecondary = false;
    // invert animation
    // enable alexa

    uint8_t lastMinute = 255;

    int8_t minuteLast = 99;
    unsigned long clockCheck = 0;

    void setSegmentWord(byte start, String chars){
      setSegment(start, chars.length());
    }

    void setSegment(byte start, byte len){
      for (int x=0; x < len; x++) {
        maskLedsOn[start + x] = 1;
      }
    }

    void displayTime(int8_t hour, int8_t minute, int8_t dots, bool past) {
        for (int x=0; x < maskMaxPixels; x++) {
          maskLedsOn[x] = 0;
        }

        if (hour != 1){
          setSegment(0, 4);  // sono [le]
          setSegment(5, 2);  // le
          // setSegment(8, 3);  // ore
        }else{
          setSegment(19, 1);  // [è] l'
          setSegment(21, 1);  // è [l']
        }

        setSegmentWord(pinOreArray[hour], oreArray[hour]);

        DEBUG_PRINTF("minute: %u minute \n", minute);

        if (past) {
          setSegmentWord(pinMeno, "meno");
        }
        if (minute == 3){
          setSegment(pinUN, 2);
        }

        if (minute > 0){
          if (minute >= 1 && !past){
            setSegment(pinE, 1);
          }
          setSegmentWord(pinMinutiArray[minute-1], minutiArray[minute-1]);
        }
        
        #ifdef IS_STONE
          for (byte j=1; j < 5; j++) {
            setSegment(pinStonePalliniArray[j-1] -10, 10); // side decoration always on
            if (dots >= j){
              setSegment(pinStonePalliniArray[j-1], 3);
            }
          }
        #else
          for (byte j=1; j < 5; j++) {
            if (dots >= j){
              setSegment(pinPalliniArray[j-1], 1);
            }
          }
        #endif
    }

  public:

    ParologioUsermod() {
      // Serial.printf(">>> PAROLOGIO v%s loaded\n", PAROLOGIO_VERSION);
    }

    uint16_t getId() override {
      return USERMOD_ID_RESERVED + 162; // Un numero unico casuale
    }
    
    void setup() override {
      DEBUG_PRINTF(">>> Init Parologio Usermod\n");   

      _totalLeds = strip.getLengthTotal();
      memset(maskLedsOn, 0, sizeof(maskLedsOn));
      DEBUG_PRINTF(">>> DEBUG: LED totali rilevati: %u\n", _totalLeds);

      // force on the first segment to enable overlay drawing
      Segment& seg = strip.getSegment(0);
      seg.setOption(SEG_OPTION_ON, true);
      seg.setOption(SEG_OPTION_SELECTED, true);
    }

    void connected() override {

    }

    void handleBootAnimation() {
      unsigned long now = millis();

      if (WLED_CONNECTED && bootState == 0) {
        bootState = 1; 
        bootTimer = now;
        return;
      }
      
      switch (bootState) {
        case 0:
          if (now - bootTimer > 600) {
            bootTimer = now;
            memset(maskLedsOn, 0, sizeof(maskLedsOn));
            setSegment(pinPalliniArray[bootAnimFrame % 4], 1);
            bootAnimFrame++;
            
            if (now > 60000 && apActive) {
              bootState = 2;
              bootTimer = now;
              bootAnimFrame = 0;
            }
          }
          break;

        case 1:
          memset(maskLedsOn, 0, sizeof(maskLedsOn));
          for(int i=0; i<4; i++) setSegment(pinPalliniArray[i], 1);
          if (now - bootTimer > 2000) {
            bootDone = true;
            bootState = 3;
          }
          break;

        case 2:
          if (now - bootTimer > 500) {
            memset(maskLedsOn, 0, sizeof(maskLedsOn));
            bootTimer = now;
            bool toggle = (bootAnimFrame % 2 == 0);
            if (toggle){
              for(int i=0; i<4; i++) setSegment(pinPalliniArray[i], 1);
            }
            bootAnimFrame++;
            if (bootAnimFrame >= 8) { // (on/off * 4)
              bootDone = true;
              bootState = 3;
            }
          }
          break;
      }
    }

    void loop() override {
      if (strip.isUpdating()) return;

      if (!bootDone) {
        handleBootAnimation();
        return; 
      }

      if (millis() - clockCheck > 4999) {
        clockCheck = millis();
        tm timeinfo;
        localtime_r(&localTime, &timeinfo);

        int8_t nowHour = timeinfo.tm_hour;
        int8_t nowMinutes = timeinfo.tm_min;

        if (nowHour < 0 || nowHour > 23 || nowMinutes < 0 || nowMinutes > 59) return;

        if (nowMinutes != minuteLast)
        {
          DEBUG_PRINTF("Read: %u hour, %u minutes | ntp:%d\n", nowHour, nowMinutes, WLED_CONNECTED);
          minuteLast = nowMinutes;  // save for next refresh
          nowHour = nowHour % 12;  // nomalize hour to 0-12 instead 0-24

          bool usePast = false;
          if (nowMinutes > 34){
            nowMinutes = abs (nowMinutes - 60);
            nowHour ++; // need to show new hour es 2:45 -> 3 past 15
            usePast = true;
          }

          uint8_t nowDots = nowMinutes % 5;
          if (nowMinutes > 4) {
            nowMinutes = (nowMinutes/5); // 1 based value
            DEBUG_PRINTF("%u fration five minute \n", nowMinutes);
          }else{
            nowMinutes = 0;
            DEBUG_PRINTF("%u zero minute \n", nowMinutes);
          }

          DEBUG_PRINTF("Show: %i hour, %i minutes, %u dots, past: %i \n", nowHour, nowMinutes, nowDots, usePast);
          displayTime(nowHour, nowMinutes, nowDots, usePast);
        }
      }
    }

    /*
     * handleOverlayDraw() is called just before every show() (LED strip update frame) after effects have set the colors.
     * Use this to blank out some LEDs or set them to a different color regardless of the set effect mode.
     * Commonly used for custom clocks (Cronixie, 7 segment)
     */
    void handleOverlayDraw() override {
      uint32_t statusColor = RGBW32(0, 0, 0, 0);
      uint32_t backColor = strip.getSegment(0).colors[1]; // Colore secondario di WLED

      if (!bootDone) { 
        if (bootState == 1) 
          statusColor = RGBW32(0, 255, 0, 0); // green - connected
        else if (bootState == 2) 
          statusColor = RGBW32(255, 0, 0, 0); // Red - not connected
        else 
          statusColor = RGBW32(0, 0, 255, 0); // blue - loading
      }

      for (uint16_t x = 0; x < _totalLeds; x++) {
        if (!bootDone) {
          strip.setPixelColor(x, maskLedsOn[x] ? statusColor : RGBW32(0,0,0,0));
        }else if (x < maskMaxPixels && (maskLedsOn[x] == (animateSecondary ? 1 : 0))) {
          strip.setPixelColor(x, enableSecondary ? backColor : RGBW32(0,0,0,0));
        }
      }
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"].createNestedObject("Parologio");
      user["version"] = "0.1.0";
      user["status"]  = "running";
    }


// Integrazione API JSON per Home Assistant e UI Personalizzata
    void addToJsonState(JsonObject& root) override {
      JsonObject usermod = root["parologio"] | root.createNestedObject("parologio");
      usermod["enableSecondary"] = enableSecondary;
    }

    void readFromJsonState(JsonObject& root) override {
      JsonObject usermod = root["parologio"];
      if (!usermod.isNull() && usermod.containsKey("enableSecondary")) {
        enableSecondary = usermod["enableSecondary"];
        serializeConfigToFS(); // Salva nel file cfg.json su LittleFS
      }
    }

    // Persistenza impostazioni tra i riavvii
    void addToConfig(JsonObject& root) override {
      JsonObject top = root["Parologio"] | root.createNestedObject("Parologio");
      top["enableSecondary"] = enableSecondary;
      top["animateSecondary"] = animateSecondary;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root["Parologio"];
      if (top.isNull()) return false;
      enableSecondary = top["enableSecondary"] | false;
      animateSecondary = top["animateSecondary"] | false;
      return true;
    }
};

#endif // USERMOD_PAROLOGIO_H
