#include "BluetoothA2DPSource.h"
#include <M5StickCPlus2.h>
#include "esp_a2dp_api.h" 
#include <string.h>
#include <math.h>

// --- JBL Clip 5 的 MAC 地址（非 const） ---
uint8_t JBL_CLIP_5_MAC[6] = { 0x20, 0x18, 0x5B, 0xF3, 0xBF, 0x88 };

BluetoothA2DPSource a2dp_source;

// --- 音乐数据 ---
const float C4 = 261.63;
const float D4 = 293.66;
const float E4 = 329.63;
const float F4 = 349.23;
const float G4 = 392.00;
const float A4 = 440.00;
const float REST = 0.0;

const float melody[] = {
  C4, C4, G4, G4, A4, A4, G4, 
  F4, F4, E4, E4, D4, D4, C4, 
  G4, G4, F4, F4, E4, E4, D4, 
  G4, G4, F4, F4, E4, E4, D4, 
  C4, C4, G4, G4, A4, A4, G4, 
  F4, F4, E4, E4, D4, D4, C4  
};
const int melody_length = sizeof(melody) / sizeof(melody[0]);
int current_note_index = 0;
unsigned long next_note_change_time = 0;
const int note_duration_ms = 450;

const int sample_rate = 44100;
float phase = 0.0;
const float two_pi = 6.28318530718;
const float amplitude = 1.0;

float get_current_frequency() {
    return melody[current_note_index];
}

// --- 音频数据回调 ---
int32_t get_sound_data(uint8_t *data, int32_t byteCount) {
    if (!a2dp_source.is_connected()) return 0;

    float frequency = get_current_frequency();
    int16_t *samples = (int16_t*) data;
    int32_t sample_count = byteCount / 2; // 16bit 每个 sample 2 字节

    if (frequency < 1.0) { // 休止符
        memset(data, 0, byteCount);
        return byteCount;
    }

    for (int i = 0; i < sample_count; i++) {
        float val = sin(phase) * amplitude;
        samples[i] = (int16_t)(val * 32767.0);

        phase += two_pi * frequency / sample_rate;
        if (phase > two_pi) phase -= two_pi;
    }

    return byteCount;
}

void setup() {
    M5.begin();
    M5.Lcd.setRotation(1);
    M5.Lcd.setTextSize(2);
    M5.Lcd.fillScreen(BLACK);
    M5.Lcd.setTextColor(WHITE);
    M5.Lcd.setCursor(0, 0);
    M5.Lcd.println("A2DP Music Player");
    M5.Lcd.println("Auto Connect by MAC");

    Serial.begin(115200);

    a2dp_source.set_data_callback(get_sound_data);
    a2dp_source.start(); 
    a2dp_source.connect_to(JBL_CLIP_5_MAC);
}

void loop() {
    M5.Lcd.setCursor(0, M5.Lcd.height() - 30);
    M5.Lcd.fillRect(0, M5.Lcd.height() - 30, M5.Lcd.width(), 30, BLACK); 

    if (a2dp_source.is_connected()) {
        M5.Lcd.setTextColor(GREEN, BLACK);
        M5.Lcd.println(">> Connected & Playing <<");

        if (millis() >= next_note_change_time) {
            current_note_index = (current_note_index + 1) % melody_length;
            next_note_change_time = millis() + note_duration_ms;

            M5.Lcd.setCursor(0, 50);
            M5.Lcd.fillRect(0, 50, M5.Lcd.width(), 20, BLACK);
            M5.Lcd.setTextColor(WHITE);
            M5.Lcd.printf("Note Freq: %.2f Hz", get_current_frequency());
        }

    } else {
        M5.Lcd.setTextColor(RED, BLACK);
        M5.Lcd.println("Connecting by MAC...");

        if (millis() > next_note_change_time + 5000) {
             next_note_change_time = millis(); 
             a2dp_source.connect_to(JBL_CLIP_5_MAC);
        }
    }

    delay(10);
}
