#pragma once
#include <U8g2lib.h>
#include "config.h"

class DisplayManager {
public:
    DisplayManager();
    void setup();
    void update(float temp, float hum, String status, bool mist, bool fan, bool fresh, String ip);
    void showStartupText(String text, String ip = "");

private:
    U8G2_SSD1306_128X64_NONAME_F_HW_I2C _u8g2;
    void drawQRCode(String url, int x, int y, int scale);
};
