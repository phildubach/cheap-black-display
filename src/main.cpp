#include <Arduino.h>
#include <Wire.h>
#include <cstdint>
#include <lvgl.h>
#include "esp_heap_caps.h"
#include "driver/spi_master.h"
#include "soc/gpio_struct.h"

#define LCD_W 320
#define LCD_H 480
#define PIN_CS 10
#define PIN_CLK 12
#define PIN_D0 11
#define PIN_D1 13
#define PIN_D2 14
#define PIN_D3 9
#define PIN_BL 41
#define TOUCH_SDA 38
#define TOUCH_SCL 39
#define TOUCH_RST 48
#define TOUCH_INT 47
#define TOUCH_ADDR 0x55
#define TX_LEN 0x4000

struct InitCmd { uint8_t cmd; const uint8_t *data; uint8_t len; uint16_t delay_ms; };
#define C(...) (const uint8_t[]){__VA_ARGS__}

static const InitCmd initTable[] = {
  {0xF1,C(0x00),1,0}, {0x60,C(0x00,0x00,0x00),3,0}, {0x65,C(0x80),1,0},
  {0x79,C(0x06),1,0}, {0x7B,C(0x00,0x08,0x08),3,0},
  {0x80,C(0x55,0x62,0x2F,0x17,0xF0,0x52,0x70,0xD2,0x52,0x62,0xEA),11,0},
  {0x81,C(0x26,0x52,0x72,0x27),4,0}, {0x84,C(0x92,0x25),2,0},
  {0x87,C(0x10,0x10,0x58,0x00,0x02,0x3A),6,0},
  {0x88,C(0x00,0x00,0x2C,0x10,0x04,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x01,0x00,0x06),15,0},
  {0x89,C(0x00,0x00,0x00),3,0},
  {0x8A,C(0x13,0x00,0x2C,0x00,0x00,0x2C,0x10,0x10,0x00,0x3E,0x19),11,0},
  {0x8B,C(0x15,0xB1,0xB1,0x44,0x96,0x2C,0x10,0x97,0x8E),9,0},
  {0x8C,C(0x1D,0xB1,0xB1,0x44,0x96,0x2C,0x10,0x50,0x0F,0x01,0xC5,0x12,0x09),13,0},
  {0x8D,C(0x0C),1,0}, {0x8E,C(0x33,0x01,0x0C,0x13,0x01,0x01),6,0},
  {0xB3,C(0x00,0x30),2,0}, {0xF1,C(0x00),1,0}, {0x71,C(0xD0),1,0},
  {0x66,C(0x02,0x3F),2,0}, {0xBE,C(0x26,0x00,0x9D),3,0},
  {0x70,C(0x01,0xA6,0x11,0x40,0xE0,0x00,0x11,0x60,0x11,0x00,0x00,0x1A),12,0},
  {0x90,C(0x04,0x04,0x55,0x74,0x00,0x40,0x43,0x2D,0x2D),9,0},
  {0x91,C(0x04,0x04,0x55,0x75,0x00,0x40,0x42,0x2D,0x2D),9,0},
  {0x92,C(0x04,0x44,0x55,0xC0,0x06,0x00,0x07,0x05,0x90,0x2D),10,0},
  {0x93,C(0x04,0x43,0x11,0x00,0x00,0x00,0x00,0x05,0x90,0x2D),10,0},
  {0x94,C(0x00,0x00,0x00,0x00,0x00,0x00),6,0},
  {0x95,C(0x96,0x16,0x00,0x00,0xFF),5,0},
  {0x96,C(0x44,0x53,0x03,0x12,0x23,0x24,0x06,0x05,0x9A,0x2D,0x00,0x44),12,0},
  {0x97,C(0x44,0x53,0x47,0x56,0x20,0x20,0x02,0x01,0x9A,0x2D,0x00,0x44),12,0},
  {0xBA,C(0x55,0x9A,0x2D,0x9A,0x2D),5,0},
  {0x9A,C(0x40,0x00,0x06,0x00,0x00,0x00,0x00),7,0},
  {0x9B,C(0x00,0x00,0x06,0x00,0x00,0x00,0x00),7,0},
  {0x9C,C(0x5C,0x12,0x00,0x00,0x10,0x12,0x00,0x00,0x10,0x02,0x00,0x00,0x00),13,0},
  {0x9D,C(0x8A,0x51,0x00,0x00,0x00,0x80,0x1E,0x01),7,0},
  {0x9E,C(0x51,0x00,0x00,0x00,0x80,0x1E,0x01),7,0},
  {0xB4,C(0x1D,0x1C,0x1E,0x0B,0x14,0x02,0x13,0x09,0x1E,0x00,0x1E,0x10),12,0},
  {0xB5,C(0x1D,0x1C,0x1E,0x0A,0x15,0x03,0x11,0x08,0x1E,0x01,0x1E,0x12),12,0},
  {0xB6,C(0x77,0x77,0x00,0x0A,0xFF,0x0A,0xFF),7,0},
  {0x86,C(0xC6,0x04,0xB1,0x02,0x58,0x12,0x58,0x0C,0x13,0x01,0xA5,0x00,0xA5,0xA5),14,0},
  {0xB7,C(0x07,0x0A,0x0E,0x06,0x05,0x03,0x2B,0x03,0x03,0x42,0x07,0x10,0x10,0x2E,0x3F,0x0D),16,0},
  {0xB8,C(0x07,0x0A,0x0D,0x05,0x05,0x02,0x2B,0x02,0x03,0x42,0x06,0x10,0x0F,0x2E,0x3F,0x0D),16,0},
  {0xB9,C(0x23,0x23),2,0}, {0xBF,C(0x10,0x14,0x14,0x0B,0x0B,0x0B),6,0},
  {0xF2,C(0x00),1,0}, {0x73,C(0x04,0xDA,0x12,0x54,0x47),5,0},
  {0x77,C(0x6B,0x5B,0xFD,0xC3,0xC5),5,0}, {0x7A,C(0x15,0x27),2,0},
  {0x7B,C(0x04,0x57),2,0}, {0x7E,C(0x01,0x0E),2,0}, {0xBF,C(0x36),1,0},
  {0xE3,C(0x40,0x40),2,0}, {0xF0,C(0x00),1,0}, {0xD0,C(0x00),1,0},
  {0x2A,C(0x00,0x00,0x01,0x3F),4,0}, {0x2B,C(0x00,0x00,0x01,0xDF),4,0},
  {0x21,nullptr,0,0}, {0x11,nullptr,0,120}, {0x29,nullptr,0,0},
  {0x2C,nullptr,0,0}, {0x3A,C(0x01),1,0}, {0x36,C(0x00),1,0}, {0x35,C(0x01),1,20}
};

static spi_device_handle_t qspi;

static inline void csLow()  { GPIO.out_w1tc = (1u << PIN_CS); }
static inline void csHigh() { GPIO.out_w1ts = (1u << PIN_CS); }

static void lcdReg(uint8_t cmd, const uint8_t *data, uint8_t len) {
  csLow();
  spi_transaction_ext_t t{};
  t.base.flags = SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR;
  t.base.cmd = 0x02;
  t.base.addr = (uint32_t)cmd << 8;
  t.command_bits = 8;
  t.address_bits = 24;
  if (len) { t.base.tx_buffer = data; t.base.length = 8 * len; }
  spi_device_polling_transmit(qspi, (spi_transaction_t *)&t);
  csHigh();
}

static void lcdSetWindow(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
  uint8_t xa[4] = {(uint8_t)(x1 >> 8), (uint8_t)x1, (uint8_t)(x2 >> 8), (uint8_t)x2};
  uint8_t ya[4] = {(uint8_t)(y1 >> 8), (uint8_t)y1, (uint8_t)(y2 >> 8), (uint8_t)y2};
  lcdReg(0x2A, xa, 4);
  lcdReg(0x2B, ya, 4);
}

static uint16_t *txFrame;

static void lcdPushFrame(const lv_area_t *area, uint16_t *px) {
  size_t lvW = area->x2 - area->x1 + 1;
  for (int ly = area->y1; ly <= area->y2; ly++) {
    for (int lx = area->x1; lx <= area->x2; lx++) {
      size_t lvIndex = (size_t)(ly - area->y1) * lvW + (lx - area->x1);
      int px16 = ly;
      int py16 = LCD_H - 1 - lx;
      txFrame[(size_t)py16 * LCD_W + px16] = __builtin_bswap16(px[lvIndex]);
    }
  }

  lcdSetWindow(0, 0, LCD_W - 1, LCD_H - 1);
  size_t total = (size_t)LCD_W * LCD_H;
  bool first = true;
  spi_transaction_ext_t t{};
  csLow();
  while (total) {
    if (first) {
      t.base.flags = SPI_TRANS_MODE_QIO | SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR;
      t.base.cmd = 0x32; t.base.addr = 0x3C << 8;
      t.command_bits = 8; t.address_bits = 24;
      first = false;
    } else {
      t.base.flags = SPI_TRANS_MODE_QIO | SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY;
      t.command_bits = 0; t.address_bits = 0; t.dummy_bits = 0;
    }
    size_t n = total > TX_LEN ? TX_LEN : total;
    t.base.tx_buffer = txFrame;
    t.base.length = n * 16;
    spi_device_polling_transmit(qspi, (spi_transaction_t *)&t);
    txFrame += n;
    total -= n;
  }
  csHigh();
  txFrame -= (size_t)LCD_W * LCD_H;
}

static void lcdInit() {
  pinMode(PIN_CS, OUTPUT); digitalWrite(PIN_CS, HIGH);
  spi_bus_config_t bus{};
  bus.data0_io_num = PIN_D0; bus.data1_io_num = PIN_D1; bus.sclk_io_num = PIN_CLK;
  bus.data2_io_num = PIN_D2; bus.data3_io_num = PIN_D3;
  bus.max_transfer_sz = TX_LEN * 2 + 8;
  bus.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  spi_device_interface_config_t dev{};
  dev.mode = 0; dev.clock_speed_hz = 40000000; dev.spics_io_num = -1;
  dev.flags = SPI_DEVICE_HALFDUPLEX; dev.queue_size = 4;
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &qspi));
  for (const auto &entry : initTable) {
    lcdReg(entry.cmd, entry.data, entry.len);
    if (entry.delay_ms) delay(entry.delay_ms);
  }
}

static uint32_t lvTick() { return millis(); }

static void dispFlush(lv_display_t *disp, const lv_area_t *area, uint8_t *px) {
  lcdPushFrame(area, (uint16_t *)px);
  lv_display_flush_ready(disp);
}

static int16_t lastTouchX;
static int16_t lastTouchY;

static void touchRead(lv_indev_t *indev, lv_indev_data_t *data) {
  uint8_t d[4 + 5 * 7];
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write((uint8_t)0x00); Wire.write((uint8_t)0x10);
  if (Wire.endTransmission(false) != 0) { data->state = LV_INDEV_STATE_RELEASED; return; }
  if (Wire.requestFrom((uint8_t)TOUCH_ADDR, (uint8_t)sizeof(d)) != sizeof(d)) {
    data->state = LV_INDEV_STATE_RELEASED; return;
  }
  for (uint8_t &v : d) v = Wire.read();
  for (int i = 0; i < 5; i++) {
    const uint8_t *p = d + 4 + i * 7;
    if (p[0] & 0x80) {
      int16_t x = ((p[0] & 0x3F) << 8) | p[1];
      int16_t y = ((p[2] & 0x3F) << 8) | p[3];
      if (x < LCD_W && y < LCD_H) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = x;
        data->point.y = y;
        lastTouchX = LCD_H - 1 - y;
        lastTouchY = x;
        Serial.printf("Raw touch %d,%d -> %d,%d\n", x, y, lastTouchX, lastTouchY);
        return;
      }
    }
  }
  data->state = LV_INDEV_STATE_RELEASED;
}

static lv_obj_t *touchMarker;

static void touchMarkerEvent(lv_event_t *e) {
  lv_event_code_t code = lv_event_get_code(e);
  if (code == LV_EVENT_PRESSED || code == LV_EVENT_PRESSING) {
    lv_obj_set_pos(touchMarker, lastTouchX - 20, lastTouchY - 20);
    lv_obj_set_hidden(touchMarker, false);
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
    lv_obj_set_hidden(touchMarker, true);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BL, OUTPUT); digitalWrite(PIN_BL, LOW);
  pinMode(TOUCH_INT, INPUT);

  lcdInit();

  pinMode(TOUCH_RST, OUTPUT);
  digitalWrite(TOUCH_RST, LOW); delay(10);
  digitalWrite(TOUCH_RST, HIGH); delay(100);
  Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);

  lv_init();
  lv_tick_set_cb(lvTick);
  size_t bufBytes = (size_t)480 * 320 * 2;
  lv_color_t *buf1 = (lv_color_t *)heap_caps_malloc(bufBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  lv_color_t *buf2 = (lv_color_t *)heap_caps_malloc(bufBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!buf1 || !buf2) {
    Serial.println("LVGL buffer allocation failed");
    while (true) delay(1000);
  }

  lv_display_t *disp = lv_display_create(LCD_W, LCD_H);
  lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_90);
  lv_display_set_flush_cb(disp, dispFlush);
  lv_display_set_buffers(disp, buf1, buf2, bufBytes, LV_DISPLAY_RENDER_MODE_FULL);

  txFrame = (uint16_t *)heap_caps_malloc((size_t)LCD_W * LCD_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!txFrame) {
    Serial.println("Framebuffer allocation failed");
    while (true) delay(1000);
  }

  lv_indev_t *touch = lv_indev_create();
  lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(touch, touchRead);

  lv_obj_t *screen = lv_screen_active();
  lv_obj_set_style_bg_color(screen, lv_color_hex(0x101010), LV_PART_MAIN);

  touchMarker = lv_obj_create(screen);
  lv_obj_set_size(touchMarker, 40, 40);
  lv_obj_set_style_radius(touchMarker, LV_RADIUS_CIRCLE, LV_PART_MAIN);
  lv_obj_set_style_bg_color(touchMarker, lv_color_hex(0xFF3B30), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(touchMarker, LV_OPA_80, LV_PART_MAIN);
  lv_obj_set_style_border_width(touchMarker, 3, LV_PART_MAIN);
  lv_obj_set_style_border_color(touchMarker, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_set_hidden(touchMarker, true);
  lv_indev_add_event_cb(touch, touchMarkerEvent, LV_EVENT_PRESSED, nullptr);
  lv_indev_add_event_cb(touch, touchMarkerEvent, LV_EVENT_PRESSING, nullptr);
  lv_indev_add_event_cb(touch, touchMarkerEvent, LV_EVENT_RELEASED, nullptr);
  lv_indev_add_event_cb(touch, touchMarkerEvent, LV_EVENT_PRESS_LOST, nullptr);

  lv_obj_t *label = lv_label_create(screen);
  lv_label_set_text(label, "Hello World");
  lv_obj_set_style_text_font(label, &lv_font_montserrat_24, LV_PART_MAIN);
  lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_center(label);

  digitalWrite(PIN_BL, HIGH);
  Serial.println("HelloWorld on ES3C35P");
}

void loop() {
  lv_timer_handler();
  delay(5);
}
