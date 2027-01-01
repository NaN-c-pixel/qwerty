#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Arduino_GFX_Library.h>

Arduino_DataBus *bus = new Arduino_ESP32QSPI(45, 47, 21, 48, 40, 39);
Arduino_GFX *gfx = new Arduino_AXS15231B(bus, GFX_NOT_DEFINED, 0, false, 320, 480);

extern "C" {
  int llama_cli_main(int argc, char *argv[]);
  void lcd_print(const char *piece) {
    if (gfx->getCursorY() > 300) {
      gfx->fillScreen(RGB565_BLACK);
      gfx->setCursor(8, 8);
    }
    gfx->print(piece);
  }
}

void setup() {
  pinMode(1, OUTPUT);
  digitalWrite(1, HIGH);
  gfx->begin();
  gfx->setRotation(1);
  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextColor(RGB565_CYAN);
  gfx->setTextSize(2);
  gfx->setCursor(8, 8);
  gfx->println("Guition Offline AI (stories260K)");

  SPI.begin(12, 13, 11, 10);
  if (!SD.begin(10, SPI, 20000000, "/sd")) {
    gfx->setTextColor(RGB565_RED);
    gfx->println("SD Mount Failed!");
    while (1) delay(100);
  }

  gfx->setTextColor(RGB565_GREEN);
  gfx->println("Generating story...\n");
  gfx->setTextColor(RGB565_WHITE);

  char *args[] = {
    (char*)"llama",
    (char*)"/sd/stories260K.bin",
    (char*)"-z", (char*)"/sd/tokenizer.bin",
    (char*)"-t", (char*)"0.8",
    (char*)"-n", (char*)"256",
    (char*)"-i", (char*)"Once upon a time"
  };
  llama_cli_main(10, args);
}

void loop() {
  delay(1000);
}