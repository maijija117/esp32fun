#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <WiFiManager.h>

// --- LCD Configuration สำหรับ T-Display S3 ---
class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789  _panel_instance;
    lgfx::Bus_Parallel8 _bus_instance; 
public:
    LGFX(void) {
        {
            auto cfg = _bus_instance.config();
            cfg.port = 0; cfg.freq_write = 20000000;
            cfg.pin_wr = 8; cfg.pin_rd = 9; cfg.pin_rs = 7;
            cfg.pin_d0 = 39; cfg.pin_d1 = 40; cfg.pin_d2 = 41; cfg.pin_d3 = 42;
            cfg.pin_d4 = 45; cfg.pin_d5 = 46; cfg.pin_d6 = 47; cfg.pin_d7 = 48;
            _bus_instance.config(cfg);
            _panel_instance.setBus(&_bus_instance);
        }
        {
            auto cfg = _panel_instance.config();
            cfg.pin_cs = 6; cfg.pin_rst = 5;
            cfg.panel_width = 170; cfg.panel_height = 320;
            cfg.offset_x = 35; cfg.offset_y = 0;
            cfg.invert = true;
            _panel_instance.config(cfg);
        }
        setPanel(&_panel_instance);
    }
};

static LGFX lcd;
LGFX_Sprite canvas(&lcd);      
WiFiManager wm;

// --- Global Variables ---
String globalBtcPrice = "0.00"; 
bool isFetching = false;
int screenMode = 0; // 0:BTC, 1:Clock, 2:Matrix, 3:Radar, 4:Koi, 5:Cactus
bool modeChanged = true;
int lastSecond = -1;
unsigned long lastBlink = 0;
#define BUTTON_PIN 0 

// --- Motion Tracker (Radar) Variables ---
struct AlienBlip {
  float x, y;
  int brightness;
  bool active;
  float distance;
};
AlienBlip aliens[4];
unsigned long lastRadarUpdate = 0;
int scanRadius = 0;
const int CENTER_X = 145; 
const int CENTER_Y = 40;  

// --- Koi Fish Variables ---
struct KoiFish {
    float x, y;
    float angle;
    float speed;
    float tailPhase;
};
KoiFish myKoi;
struct Lotus { float x, y, size; };
Lotus lotuses[2];
unsigned long lastKoiUpdate = 0;

// --- Cactus Pixel Art Variables ---
unsigned long lastCactusUpdate = 0;

// --- Matrix Variables ---
unsigned long lastMatrixUpdate = 0;

// --- NTP Settings ---
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 7 * 3600;
const int   daylightOffset_sec = 0;

// --- UI Helper Functions ---
void drawFrame(String title) {
    lcd.fillScreen(TFT_BLACK);
    for (int i = 0; i < 320; i += 20) lcd.drawLine(i, 0, i, 170, lcd.color565(0, 30, 30));
    for (int i = 0; i < 170; i += 20) lcd.drawLine(0, i, 320, i, lcd.color565(0, 30, 30));
    lcd.drawRect(5, 5, 310, 160, TFT_CYAN);
    lcd.fillRect(10, 10, 300, 30, TFT_CYAN);
    lcd.setTextColor(TFT_BLACK);
    lcd.setTextSize(2);
    lcd.setCursor(25, 17);
    lcd.print(title);
}

void clearAll() {
    canvas.fillSprite(TFT_BLACK);
    lcd.fillScreen(TFT_BLACK);
}

// --- WiFi Config Mode Display ---
void configModeCallback(WiFiManager *myWiFiManager) {
    lcd.fillScreen(TFT_BLACK);
    drawFrame("WIFI CONFIGURATION");
    lcd.setTextColor(TFT_WHITE);
    lcd.setTextSize(2);
    lcd.setCursor(20, 60);
    lcd.println("Please Connect to WiFi:");
    lcd.setTextColor(TFT_YELLOW);
    lcd.setCursor(20, 90);
    lcd.println("SSID: " + myWiFiManager->getConfigPortalSSID());
    lcd.setTextColor(TFT_CYAN);
    lcd.setCursor(20, 120);
    lcd.println("Open Browser -> 192.168.4.1");
}

// --- MODE 5: Pixel Kawaii Garden ---
void drawCactus() {
    if (millis() - lastCactusUpdate > 1000) { 
        lastCactusUpdate = millis();
        canvas.fillSprite(lcd.color565(30, 30, 45));
        int bx = 145; int by = 75;
        canvas.fillRoundRect(bx - 50, by - 20, 100, 20, 8, lcd.color565(220, 180, 150));
        canvas.fillRect(bx - 54, by - 24, 108, 6, lcd.color565(240, 210, 180));
        canvas.fillRect(bx - 45, by - 20, 90, 4, lcd.color565(100, 70, 50));
        canvas.fillCircle(bx + 30, by - 30, 12, lcd.color565(130, 200, 180));
        canvas.fillCircle(bx + 30, by - 30, 6, lcd.color565(180, 230, 210));
        canvas.fillCircle(bx - 32, by - 32, 14, lcd.color565(50, 160, 80));
        for(int a=0; a<360; a+=45) {
            float rad = a * PI / 180.0;
            canvas.drawLine(bx-32, by-32, bx-32 + cos(rad)*14, by-32 + sin(rad)*14, lcd.color565(30, 100, 50));
        }
        canvas.fillCircle(bx - 32, by - 46, 5, TFT_RED);
        canvas.fillCircle(bx, by - 28, 15, lcd.color565(200, 140, 180));
        canvas.fillCircle(bx, by - 28, 10, lcd.color565(230, 170, 210));
        canvas.fillCircle(bx, by - 28, 5, lcd.color565(255, 210, 240));
        canvas.fillCircle(bx + 12, by - 22, 6, lcd.color565(160, 190, 60));
        canvas.fillCircle(bx - 14, by - 22, 6, lcd.color565(160, 190, 60));
        canvas.fillCircle(bx - 12, by - 10, 2, TFT_BLACK);
        canvas.fillCircle(bx + 12, by - 10, 2, TFT_BLACK);
        canvas.drawFastHLine(bx - 4, by - 6, 8, TFT_BLACK);
        canvas.fillCircle(bx - 20, by - 10, 3, lcd.color565(255, 180, 180));
        canvas.fillCircle(bx + 20, by - 10, 3, lcd.color565(255, 180, 180));
        canvas.pushSprite(15, 60);
    }
}

// --- MODE 4: Zen Koi Garden ---
void initKoi() {
    myKoi.x = 145; myKoi.y = 40; myKoi.angle = 0; myKoi.speed = 1.2; myKoi.tailPhase = 0;
    lotuses[0] = {50, 30, 12}; lotuses[1] = {230, 50, 15};
}

void drawKoi() {
    if (millis() - lastKoiUpdate > 30) {
        lastKoiUpdate = millis();
        canvas.fillSprite(lcd.color565(0, 25, 50));
        for(int i=0; i<2; i++) {
            canvas.fillEllipse(lotuses[i].x, lotuses[i].y, lotuses[i].size, lotuses[i].size*0.7, lcd.color565(0, 60, 20));
            canvas.fillTriangle(lotuses[i].x, lotuses[i].y, lotuses[i].x+lotuses[i].size, lotuses[i].y-5, lotuses[i].x+lotuses[i].size, lotuses[i].y+5, lcd.color565(0, 25, 50));
            canvas.fillCircle(lotuses[i].x + 5, lotuses[i].y - 2, 4, TFT_PINK);
            canvas.fillCircle(lotuses[i].x + 3, lotuses[i].y - 4, 3, lcd.color565(255, 180, 200));
        }
        myKoi.angle += (random(-10, 11) * 0.015); 
        myKoi.x += cos(myKoi.angle) * myKoi.speed;
        myKoi.y += sin(myKoi.angle) * myKoi.speed;
        myKoi.tailPhase += 0.25;
        if (myKoi.x < 20 || myKoi.x > 270) myKoi.angle = PI - myKoi.angle;
        if (myKoi.y < 15 || myKoi.y > 65) myKoi.angle = -myKoi.angle;
        float cosA = cos(myKoi.angle); float sinA = sin(myKoi.angle);
        for (int i = 0; i < 15; i++) {
            float sx = myKoi.x - cosA * i, sy = myKoi.y - sinA * i;
            float r = 5 - (i * 0.25);
            uint16_t c = (i > 3 && i < 8) ? TFT_RED : (i >= 8 && i < 11 ? lcd.color565(30,30,30) : (i >= 11 ? TFT_RED : TFT_WHITE));
            canvas.fillCircle(sx, sy, r, c);
        }
        canvas.fillCircle(myKoi.x + cosA*3, myKoi.y + sinA*3, 5, TFT_WHITE);
        canvas.fillCircle(myKoi.x + cosA*5, myKoi.y + sinA*5, 2, TFT_RED);
        float tx = (myKoi.x - cosA*15) - cosA*8;
        float ty = (myKoi.y - sinA*15) - sinA*8 + sin(myKoi.tailPhase)*7;
        canvas.fillTriangle(myKoi.x - cosA*15, myKoi.y - sinA*15, tx, ty, (myKoi.x - cosA*15) - cosA*2, (myKoi.y - sinA*15) - sinA*2, lcd.color565(200, 0, 0));
        canvas.pushSprite(15, 60);
    }
}

// --- MODE 3: Motion Tracker (Radar) [FIXED BRIGHTNESS] ---
void initRadar() {
    for (int i = 0; i < 4; i++) aliens[i].active = false;
    scanRadius = 0;
}

void drawRadar() {
    if (millis() - lastRadarUpdate > 30) {
        lastRadarUpdate = millis();
        canvas.fillSprite(TFT_BLACK);
        for (int r = 20; r <= 110; r += 30) canvas.drawCircle(CENTER_X, CENTER_Y, r, lcd.color565(0, 40, 0));
        
        scanRadius += 3;
        if (scanRadius > 150) {
            scanRadius = 0;
            if (random(10) > 4) {
                for (int i = 0; i < 4; i++) {
                    if (!aliens[i].active) {
                        float a = random(360) * PI / 180.0;
                        // เริ่มที่ระยะ 140 สว่างน้อย (30)
                        aliens[i] = {CENTER_X + cos(a)*140, CENTER_Y + sin(a)*140, 30, true, 140};
                        break;
                    }
                }
            }
        }
        canvas.drawCircle(CENTER_X, CENTER_Y, scanRadius, TFT_GREEN);
        
        for (int i = 0; i < 4; i++) {
            if (aliens[i].active) {
                // วาด Alien ด้วยค่าความสว่างปัจจุบัน
                canvas.fillCircle(aliens[i].x, aliens[i].y, 3, lcd.color565(0, aliens[i].brightness, 0));
                
                aliens[i].distance -= 0.7; // ความเร็วเข้าหาศูนย์กลาง
                
                // แก้ไขตรรกะความสว่าง: ยิ่ง distance น้อย (ใกล้ 0) brightness ยิ่งเข้าใกล้ 255
                // map(distance, 0, 140, 255, 30) -> ใกล้(0)สว่างสุด(255), ไกล(140)จางสุด(30)
                aliens[i].brightness = map((int)aliens[i].distance, 0, 140, 255, 30);
                if(aliens[i].brightness > 255) aliens[i].brightness = 255;
                if(aliens[i].brightness < 0) aliens[i].brightness = 0;

                float a = atan2(aliens[i].y - CENTER_Y, aliens[i].x - CENTER_X);
                aliens[i].x = CENTER_X + cos(a) * aliens[i].distance;
                aliens[i].y = CENTER_Y + sin(a) * aliens[i].distance;
                
                // หายไปเมื่อถึงจุดศูนย์กลาง
                if (aliens[i].distance < 2) aliens[i].active = false;
            }
        }
        canvas.pushSprite(15, 60);
    }
}

// --- MODE 2: Matrix Protocol ---
void drawMatrix() {
    if (millis() - lastMatrixUpdate > 40) {
        lastMatrixUpdate = millis();
        canvas.scroll(0, 4);
        canvas.fillRect(0, 0, 290, 8, TFT_BLACK);
        for (int i = 0; i < 29; i++) {
            if (random(10) > 8) {
                canvas.setTextColor(lcd.color565(0, random(150, 255), 0));
                canvas.setTextSize(1);
                canvas.setCursor(i * 10, 0);
                canvas.print((char)random(33, 126));
            }
        }
        canvas.pushSprite(15, 60);
    }
}

// --- Crypto Fetch Task ---
void cryptoTask(void * pvParameters) {
    while(1) {
        if (WiFi.status() == WL_CONNECTED) {
            isFetching = true;
            HTTPClient http;
            http.begin("https://api.binance.com/api/v3/ticker/price?symbol=BTCUSDT");
            if (http.GET() > 0) {
                JsonDocument doc;
                deserializeJson(doc, http.getString());
                String p = doc["price"].as<String>();
                if (p.indexOf('.') != -1) p = p.substring(0, p.indexOf('.') + 3);
                globalBtcPrice = p;
            }
            http.end();
            isFetching = false;
        }
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}

// --- MODE 0 & 1: BTC & Clock ---
void updateDisplay() {
    if (screenMode >= 2) return;
    canvas.fillSprite(TFT_BLACK);
    if (screenMode == 0) {
        canvas.setTextColor(TFT_YELLOW); canvas.setTextSize(3);
        canvas.setCursor(5, 0); canvas.print("BTC / USDT");
        canvas.setTextColor(TFT_MAGENTA); canvas.setTextSize(4);
        canvas.setCursor(5, 35); canvas.print("$" + globalBtcPrice);
    } 
    else if (screenMode == 1) {
        struct tm ti;
        if(getLocalTime(&ti)){
            char t[10], d[20];
            strftime(t, 10, "%H:%M:%S", &ti);
            strftime(d, 20, "%A, %b %d", &ti);
            canvas.setTextColor(TFT_GREEN); canvas.setTextSize(5);
            canvas.setCursor(25, 10); canvas.print(t);
            canvas.setTextColor(TFT_WHITE); canvas.setTextSize(2);
            canvas.setCursor(45, 60); canvas.print(d);
        }
    }
    canvas.pushSprite(15, 60);
}

void setup() {
    Serial.begin(115200);
    pinMode(15, OUTPUT); digitalWrite(15, HIGH); 
    pinMode(38, OUTPUT); digitalWrite(38, HIGH); 
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    lcd.init();
    lcd.setRotation(1);
    canvas.createSprite(290, 80);
    lcd.fillScreen(TFT_BLACK);
    
    wm.setAPCallback(configModeCallback);
    if (!wm.autoConnect("ESP32_CRYPTO_LINK")) ESP.restart();
    
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    xTaskCreatePinnedToCore(cryptoTask, "CryptoTask", 10000, NULL, 1, NULL, 0);
    drawFrame("NEURAL CRYPTO LINK");
}

void loop() {
    unsigned long now = millis();
    static unsigned long pressStart = 0;
    if (digitalRead(BUTTON_PIN) == LOW) {
        if (pressStart == 0) pressStart = now;
        if (now - pressStart > 3000) { wm.resetSettings(); ESP.restart(); }
    } else {
        if (pressStart != 0 && (now - pressStart < 500)) { 
            screenMode = (screenMode + 1) % 6; 
            modeChanged = true;
            clearAll();
            if (screenMode == 0) drawFrame("NEURAL CRYPTO LINK");
            else if (screenMode == 1) drawFrame("SYSTEM CLOCK SYNC");
            else if (screenMode == 2) drawFrame("MATRIX PROTOCOL");
            else if (screenMode == 3) { drawFrame("ALIEN TRACKER"); initRadar(); }
            else if (screenMode == 4) { drawFrame("ZEN KOI GARDEN"); initKoi(); }
            else if (screenMode == 5) { drawFrame("KAWAII SUCCULENT"); }
        }
        pressStart = 0;
    }

    if (screenMode == 0) {
        static String lp = "";
        if (globalBtcPrice != lp || modeChanged) { updateDisplay(); lp = globalBtcPrice; modeChanged = false; }
    } 
    else if (screenMode == 1) {
        struct tm ti;
        if(getLocalTime(&ti) && ti.tm_sec != lastSecond) { updateDisplay(); lastSecond = ti.tm_sec; modeChanged = false; }
    } 
    else if (screenMode == 2) drawMatrix();
    else if (screenMode == 3) drawRadar();
    else if (screenMode == 4) drawKoi();
    else if (screenMode == 5) drawCactus();

    if (now - lastBlink > 500) {
        static bool b = false;
        lcd.fillRect(290, 17, 10, 10, isFetching ? TFT_YELLOW : (b ? TFT_RED : TFT_BLACK));
        b = !b; lastBlink = now;
    }
}