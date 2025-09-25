// ==== ESP32 SPI PINS Configuration ====
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   5    // Chip select for TFT
#define TFT_DC   19   // Data/Command
#define TFT_RST  18   // Reset line

// ==== Display Driver and Settings ====
#define ST7735_DRIVER      // This is the display driver for 1.8" 128x160

#define TFT_WIDTH  128
#define TFT_HEIGHT 160

// === ST7735 specific options ===
// If your display is red tab, green tab etc., uncomment only one:
#define ST7735_REDTAB
//#define ST7735_GREENTAB
//#define ST7735_BLACKTAB

// Optional: use faster SPI
#define SPI_FREQUENCY  27000000  // 27 MHz is usually safe
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY 2500000
