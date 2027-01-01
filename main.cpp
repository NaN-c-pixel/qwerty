#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Arduino_GFX_Library.h>

#define SD_CS   10
#define SD_MOSI 11
#define SD_SCK  12
#define SD_MISO 13

Arduino_DataBus *bus = new Arduino_ESP32QSPI(45, 47, 21, 48, 40, 39);
Arduino_GFX *gfx = new Arduino_AXS15231B(bus, GFX_NOT_DEFINED, 0, false, 320, 480);

// The JC3248W535C_I_Y uses a separate HSPI bus for its microSD slot.
SPIClass sdSpi(HSPI);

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
  Serial.begin(115200);
  delay(500);

  pinMode(1, OUTPUT);
  digitalWrite(1, HIGH);

  gfx->begin();
  gfx->setRotation(1);
  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextColor(RGB565_CYAN);
  gfx->setTextSize(2);
  gfx->setCursor(8, 8);
  gfx->println("Guition Offline AI");

  Serial.println();
  Serial.println("[SD] Initializing Guition microSD over HSPI...");
  gfx->setTextColor(RGB565_YELLOW);
  gfx->println("Mounting microSD...");

  // JC3248W535C_I_Y microSD wiring: CS=10, MOSI=11, SCK=12, MISO=13.
  // Keep this on its own HSPI bus, separate from the display's QSPI bus.
  sdSpi.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, sdSpi, 20000000, "/sd")) {
    Serial.println("[SD] Card mount failed.");
    gfx->setTextColor(RGB565_RED);
    gfx->println("SD mount FAILED!");
    while (true) delay(1000);
  }

  Serial.printf("[SD] Card type: %u\n", (unsigned)SD.cardType());
  Serial.printf("[SD] Card size: %llu bytes\n", SD.cardSize());

  // Check both files before starting the C inference code.
  File modelFile = SD.open("/stories260K.bin", FILE_READ);
  if (!modelFile || modelFile.isDirectory()) {
    Serial.println("[SD] Missing /stories260K.bin");
    gfx->setTextColor(RGB565_RED);
    gfx->println("Missing stories260K.bin");
    if (modelFile) modelFile.close();
    while (true) delay(1000);
  }
  Serial.printf("[SD] stories260K.bin: %llu bytes\n", (unsigned long long)modelFile.size());
  modelFile.close();

  File tokenizerFile = SD.open("/tokenizer.bin", FILE_READ);
  if (!tokenizerFile || tokenizerFile.isDirectory()) {
    Serial.println("[SD] Missing /tokenizer.bin");
    gfx->setTextColor(RGB565_RED);
    gfx->println("Missing tokenizer.bin");
    if (tokenizerFile) tokenizerFile.close();
    while (true) delay(1000);
  }
  Serial.printf("[SD] tokenizer.bin: %llu bytes\n", (unsigned long long)tokenizerFile.size());
  tokenizerFile.close();

  gfx->setTextColor(RGB565_GREEN);
  gfx->println("SD ready. Generating...");
  Serial.println("[AI] Starting llama_cli_main...");

  // SD is mounted at /sd. The C code uses fopen()/mmap(), so pass VFS paths.
  char *args[] = {
    (char*)"llama",
    (char*)"/sd/stories260K.bin",
    (char*)"-z", (char*)"/sd/tokenizer.bin",
    (char*)"-t", (char*)"0.8",
    (char*)"-n", (char*)"256",
    (char*)"-i", (char*)"Once upon a time"
  };

  llama_cli_main(10, args);
  Serial.println("[AI] llama_cli_main returned.");
}

void loop() {
  delay(1000);
}
