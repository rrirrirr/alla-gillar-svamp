#include "Display.h"
#include "qrcode.h"

DisplayManager::DisplayManager() : _u8g2(U8G2_R0, U8X8_PIN_NONE, PIN_OLED_SCL, PIN_OLED_SDA) {
}

void DisplayManager::setup() {
    _u8g2.begin();
    _u8g2.setFont(u8g2_font_ncenB08_tr);
    _u8g2.clearBuffer();
    _u8g2.drawStr(0, 10, "SVAMPARE v1.0");
    _u8g2.drawStr(0, 25, "Initializing...");
    _u8g2.sendBuffer();
    _u8g2.sendBuffer();
}

void DisplayManager::drawQRCode(String url, int x, int y, int scale) {
    // Create QR code
    // QR Version 3 can encode up to 77 alphanumeric chars, enough for http://192.168.xxx.xxx
    QRCode qrcode;
    uint8_t qrcodeData[qrcode_getBufferSize(3)];
    qrcode_initText(&qrcode, qrcodeData, 3, ECC_LOW, url.c_str());

    // Draw the QR code pixel by pixel
    for (uint8_t qy = 0; qy < qrcode.size; qy++) {
        for (uint8_t qx = 0; qx < qrcode.size; qx++) {
            if (qrcode_getModule(&qrcode, qx, qy)) {
                // Draw a filled rectangle for each module
                if (scale == 1) {
                    _u8g2.drawPixel(x + qx, y + qy);
                } else {
                    _u8g2.drawBox(x + qx * scale, y + qy * scale, scale, scale);
                }
            }
        }
    }
}

void DisplayManager::showStartupText(String text, String ip) {
    _u8g2.clearBuffer();
    _u8g2.setFont(u8g2_font_ncenB08_tr); // Use standard font (Safe)
    _u8g2.drawStr(0, 10, "SVAMPARE v1.0");
    _u8g2.drawStr(0, 30, text.c_str());
    if (ip.length() > 0) {
        // Draw QR code on the right side linking to control page
        String url = "http://" + ip;
        // QR code at position (82, 2) with scale 2 = ~58x58 pixels max for version 3
        // Version 3 QR = 29 modules, at scale 2 = 58px, which fits in 128-82=46px... 
        // Let's use scale 1: 29px, position at x=96 to center in remaining 32px
        drawQRCode(url, 99, 3, 1);
    }
    _u8g2.sendBuffer();
}

void DisplayManager::update(float temp, float hum, String status, bool mist, bool fan, bool fresh, String ip) {
    _u8g2.clearBuffer();
    _u8g2.setFont(u8g2_font_ncenB08_tr);

    // Left Side: Text Info (0-65px)
    // Header
    _u8g2.drawStr(0, 10, status.c_str());

    // Sensor Data
    char buf[16];
    if (isnan(temp) || isnan(hum)) {
        sprintf(buf, "--.- C");
        _u8g2.drawStr(0, 25, buf);
        sprintf(buf, "--.- %%");
        _u8g2.drawStr(0, 38, buf);
    } else {
        sprintf(buf, "%.1f C", temp);
        _u8g2.drawStr(0, 25, buf);
        sprintf(buf, "%.1f %%", hum);
        _u8g2.drawStr(0, 38, buf);
    }

    // Icons
    int y = 55;
    if (mist) _u8g2.drawStr(0, y, "M");
    if (fan) _u8g2.drawStr(15, y, "F");
    if (fresh) _u8g2.drawStr(30, y, "A");

    // Right Side: QR Code linking to control page (max height)
    if (ip.length() > 0) {
        String url = "http://" + ip;
        // Draw QR code on right side, version 3 = 29 modules
        // At scale 2 = 58px, positioned at x=68 (68+58=126, fits in 128)
        // Vertically centered: (64-58)/2 = 3
        drawQRCode(url, 68, 3, 2);
    }

    _u8g2.sendBuffer();
}
