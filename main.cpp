#include <Arduino.h>
#include <SD_MMC.h>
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
  Serial.begin(115200);
  delay(200);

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
  Serial.println("[SD] Initializing Guition SD_MMC (1-bit)...");
  gfx->setTextColor(RGB565_YELLOW);
  gfx->println("Mounting SD_MMC...");

  // Guition JC3248W535C_I_Y routes its TF slot as 1-bit SD_MMC:
  // CLK=GPIO12, CMD=GPIO11, D0=GPIO13.
  // This matches the manufacturer's Arduino demo.
  SD_MMC.setPins(12, 11, 13);
  if (!SD_MMC.begin("/sdmmc", true, false, 20000)) {
    Serial.println("[SD] Card mount failed.");
    gfx->setTextColor(RGB565_RED);
    gfx->println("SD_MMC mount FAILED!");
    while (true) delay(1000);
  }

  Serial.printf("[SD] Card type: %u\n", (unsigned)SD_MMC.cardType());
  Serial.printf("[SD] Card size: %llu bytes\n", SD_MMC.cardSize());

  // Check both files through Arduino's SD_MMC filesystem before starting
  // the C inference code, which opens them with fopen()/mmap().
  File modelFile = SD_MMC.open("/stories260K.bin", FILE_READ);
  if (!modelFile || modelFile.isDirectory()) {
    Serial.println("[SD] Missing /stories260K.bin");
    gfx->setTextColor(RGB565_RED);
    gfx->println("Missing stories260K.bin");
    if (modelFile) modelFile.close();
    while (true) delay(1000);
  }
  Serial.printf("[SD] stories260K.bin: %llu bytes\n", (unsigned long long)modelFile.size());
  modelFile.close();

  File tokenizerFile = SD_MMC.open("/tokenizer.bin", FILE_READ);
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

  // SD_MMC is mounted at /sdmmc. The C code uses fopen() and mmap(),
  // so pass the VFS mount paths rather than Arduino FS-relative paths.
  char *args[] = {
    (char*)"llama",
    (char*)"/sdmmc/stories260K.bin",
    (char*)"-z", (char*)"/sdmmc/tokenizer.bin",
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
