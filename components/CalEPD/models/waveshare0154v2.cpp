#include "waveshare0154v2.h"
#include <stdio.h>
#include <stdlib.h>
#include "esp_log.h"
#include "freertos/task.h"
  // Preserve controller state: do NOT perform a hardware reset here. A
  // reset clears the controller's internal RAM and waveform state which
  // makes the first partial update appear faint. Only load the partial LUT
  // so we preserve the base image.
// Partial Update Delay
#define WAVESHARE0154V2_PU_DELAY 300

// waveform full refresh
unsigned char WF_Full_1IN54[159] =
    {
        0x80, 0x48, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x40, 0x48, 0x80, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x80, 0x48, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x40, 0x48, 0x80, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0xA, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x8, 0x1, 0x0, 0x8, 0x1, 0x0, 0x2,
        0xA, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
        0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x0, 0x0, 0x0,
        0x22, 0x17, 0x41, 0x0, 0x32, 0x20};

// waveform partial refresh(fast)
unsigned char WF_PARTIAL_1IN54_0[159] =
    {
        0x0,
        0x40,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x80,
        0x80,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x40,
        0x40,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x80,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0xF,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x1,
        0x1,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x0,
        0x22,
        0x22,
        0x22,
        0x22,
        0x22,
        0x22,
        0x0,
        0x0,
        0x0,
        0x02,
        0x17,
        0x41,
        0xB0,
        0x32,
        0x28,
};

// Constructor
waveshare0154v2::waveshare0154v2(EpdSpi &dio) : Adafruit_GFX(WAVESHARE0154V2_WIDTH, WAVESHARE0154V2_HEIGHT),
                                                Epd(WAVESHARE0154V2_WIDTH, WAVESHARE0154V2_HEIGHT), IO(dio)
{
  printf("waveshare0154v2() %d*%d\n",
         WAVESHARE0154V2_WIDTH, WAVESHARE0154V2_HEIGHT);
}

void waveshare0154v2::initFullUpdate()
{
  _wakeUp();
  //_partial_mode = false;
  _PowerOn();
  if (debug_enabled)
    printf("initFullUpdate()\n");
}

void waveshare0154v2::initPartialUpdate()
{
  _partial_mode = true;
  _wakeUp();
  _PowerOn();
  if (debug_enabled)
    printf("initPartialUpdate()\n");
}

// Initialize the display
void waveshare0154v2::init(bool debug)
{
  debug_enabled = debug;
  if (debug_enabled)
    printf("waveshare0154v2::init(%d)\n", debug);
  IO.init(4, debug); // 4MHz frequency

  printf("Free heap:%d\n", (int)xPortGetFreeHeapSize());
  fillScreen(EPD_WHITE);
}

void waveshare0154v2::fillScreen(uint16_t color)
{
  // 0xFF = 8 pixels black, 0x00 = 8 pix. white
  uint8_t data = (color == EPD_BLACK) ? WAVESHARE0154V2_8PIX_BLACK : WAVESHARE0154V2_8PIX_WHITE;
  for (uint16_t x = 0; x < sizeof(_buffer); x++)
  {
    _buffer[x] = data;
  }

  if (debug_enabled)
    printf("fillScreen(%d) _buffer len:%d\n", data, sizeof(_buffer));
}

void waveshare0154v2::_setPartialRamArea(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
  // Do NOT perform a hardware reset here. A reset clears the controller's
  // internal RAM and waveform state which makes the first partial update
  // appear faint. Only load the partial LUT so we preserve the base image.
  SetLut(WF_PARTIAL_1IN54_0);

  IO.cmd(0x37);
  IO.data(0x00);
  IO.data(0x00);
  IO.data(0x00);
  IO.data(0x00);
  IO.data(0x00);
  IO.data(0x40);    //enable ping-pong. Must use display mode 2
  IO.data(0x00);
  IO.data(0x00);
  IO.data(0x00);
  IO.data(0x00);

  IO.cmd(0x3c);
  IO.data(0x80);

  IO.cmd(0x22);
  IO.data(0xc0);  //c0 is enable clock and analog
  IO.cmd(0x20);

  WaitUntilIdle();

  IO.cmd(0x11);  // set ram entry mode
  IO.data(0x03); // x increase, y increase : normal mode



  IO.cmd(0x44); // set Ram-X address start/end position
  IO.data((x >> 3) & 0xFF);
  IO.data(((x + w - 1) >> 3) & 0xFF);

//   ESP_LOGI(TAG, "io cmd 44: a:%#x b:%#x", (x >> 3) & 0xFF, (((x + w - 1) >> 3) & 0xFF));

  IO.cmd(0x45);      // set Ram-Y address start/end position
  IO.data(y & 0xFF); // 0xC7-->(199+1)=200
  IO.data((y >> 8) & 0xFF);

  IO.data((y + h - 1) & 0xFF);
  IO.data(((y + h - 1) >> 8) & 0xFF);

  //ESP_LOGI(TAG, "io cmd 45: y+h:%i (y + h - 1) & 0xFF :%#x ((y + h - 1) >> 8) & 0xFF:%#x", y + h, (y + h - 1) & 0xFF, ((y + h - 1) >> 8) & 0xFF);

  IO.cmd(0x4e);
  IO.data((x >> 3) & 0xFF);

  IO.cmd(0x4f);
  IO.data(y & 0xFF);
  IO.data((y >> 8) & 0xFF);

  WaitUntilIdle();
}

void waveshare0154v2::Lut(const unsigned char *lut)
{
  IO.cmd(0x32);
  for (unsigned char i = 0; i < 153; i++)
    IO.data(lut[i]);
  WaitUntilIdle();
}

void waveshare0154v2::SetLut(const unsigned char *lut)
{
  Lut(lut);

  IO.cmd(0x3f);
  IO.data(lut[153]);

  IO.cmd(0x03);
  IO.data(lut[154]);

  IO.cmd(0x04);
  IO.data(lut[155]);
  IO.data(lut[156]);
  IO.data(lut[157]);

  IO.cmd(0x2c);
  IO.data(lut[158]);
}

void waveshare0154v2::WaitUntilIdle(void)
{
  while (gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY) == 1)
  { // LOW: idle, HIGH: busy
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  vTaskDelay(pdMS_TO_TICKS(200));
}

int waveshare0154v2::partialInit(void)
{
  if (!_has_init)
  {
    IO.init(4, false); // 4MHz frequency
    _has_init = true;
  }
  _partial_mode = true;

  /* this calls the peripheral hardware interface, see epdif */

  //	if (IfInit() != 0) {
  //    printf("ifinit !=0 ");
  //
  //		return -1;
  //	}
  /* EPD hardware init start */
  gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 1);
  _waitBusy("epd_wakeup_power:ON", 20);
  gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 0);
  _waitBusy("epd_wakeup_power:ON", 5);
  gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 1);
  _waitBusy("epd_wakeup_power:ON", 20);

  WaitUntilIdle();

  IO.cmd(0x12); // SWRESET

  WaitUntilIdle();

  IO.cmd(0x01); // Driver output control
  IO.data(0xC7);
  IO.data(0x00);
  IO.data(0x01);

  IO.cmd(0x3C); // BorderWavefrom
  IO.data(0x05);

  IO.cmd(0x18);
  IO.data(0x80);

  IO.cmd(0x11); // data entry mode
  IO.data(0x03);

  IO.cmd(0x44); // set Ram-X address start/end position
  IO.data(0x00);
  IO.data(0x18); // 0x0C-->(18+1)*8=200

  IO.cmd(0x45);  // set Ram-Y address start/end position
  IO.data(0x00); // 0xC7-->(199+1)=200
  IO.data(0x00);
  IO.data(0xC7);
  IO.data(0x00);

  IO.cmd(0x4E); // set RAM x address count to 0;
  IO.data(0x00);
  IO.cmd(0x4F); // set RAM y address count to 0X199;
  IO.data(0xC7);
  IO.data(0x00);
  WaitUntilIdle();

  SetLut(WF_Full_1IN54);

  // IO.cmd(0x22); // //Load Temperature and waveform setting.
  // IO.data(0xB9);
  //  IO.cmd(0x20);

  // /* EPD hardware init end */

  // IO.cmd(0x24); // write to ram
  for (uint16_t y = 0; y < WAVESHARE0154V2_HEIGHT; y++)
  // {
  //   for (uint16_t x = 0; x < WAVESHARE0154V2_WIDTH / 8; x++)
  //   {
  //     IO.data(0);
      IO.data(0xFF);

  // IO.cmd(0x22); // //Load Temperature and waveform setting.
  // IO.data(0xB1);
  //   IO.cmd(0x20);

  // IO.cmd(0x20);

  // IO.cmd(0x24); // write to ram
  // for (uint16_t y = 0; y < WAVESHARE0154V2_HEIGHT; y++)
  // {
  //   for (uint16_t x = 0; x < WAVESHARE0154V2_WIDTH / 8; x++)
  //   {
  //     IO.data(0);
  //   }
  // }

  // IO.cmd(0x20);

  return 0;
}

void waveshare0154v2::_wakeUp()
{
  gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 1);
  _waitBusy("epd_wakeup_power:ON", power_on_time);

  IO.cmd(0x12);
  _waitBusy("epd_wakeup_power:ON", power_on_time);
  IO.cmd(0x01); // Driver output control
  IO.data(0xC7);
  IO.data(0x00);
  IO.data(0x00);

  IO.cmd(0x3C); // BorderWavefrom
  IO.data(0x05);

  IO.cmd(0x18);
  IO.data(0x80);

  IO.cmd(0x11); // data entry mode
  IO.data(0x03);

  IO.cmd(0x44); // set Ram-X address start/end position
  IO.data(0x00);
  IO.data(0x18); // 0x0C-->(18+1)*8=200

  IO.cmd(0x45);  // set Ram-Y address start/end position
  IO.data(0x00); // 0xC7-->(199+1)=200
  IO.data(0x00);
  IO.data(0xC7);
  IO.data(0x00);

  IO.cmd(0x4E); // set RAM x address count to 0;
  IO.data(0x00);
  IO.cmd(0x4F); // set RAM y address count to 0X199;
  IO.data(0xC7);
  IO.data(0x00);
  WaitUntilIdle();
  IO.cmd(0x22); // //Load Temperature and waveform setting.
  IO.data(0XB1);
  IO.cmd(0x20);

  //_setRamDataEntryMode(0x03);
}

void waveshare0154v2::update()
{
  uint64_t startTime = esp_timer_get_time();
  initFullUpdate();
  //_using_partial_mode = false;
  _initial_refresh = true;
  printf("BUFF Size:%d\n", sizeof(_buffer));

  IO.cmd(0x24); // write to ram
  for (uint16_t y = 0; y < WAVESHARE0154V2_HEIGHT; y++)
  {
    for (uint16_t x = 0; x < WAVESHARE0154V2_WIDTH / 8; x++)
    {
      uint16_t idx = y * (WAVESHARE0154V2_WIDTH / 8) + x;
      uint8_t data = (idx < sizeof(_buffer)) ? _buffer[idx] : 0x00;
      IO.data(~data);
    }
  }
  uint64_t endTime = esp_timer_get_time();

  IO.cmd(0x22);
  IO.data(0xf7);
  IO.cmd(0x20);
  _waitBusy("_Update_Full", full_refresh_time);

  uint64_t updateTime = esp_timer_get_time();

  printf("\n\nSTATS (ms)\n%llu _wakeUp settings+send Buffer\n%llu update \n%llu total time in millis\n",
         (endTime - startTime) / 1000, (updateTime - endTime) / 1000, (updateTime - startTime) / 1000);

  if (!_partial_mode)
  {
    _sleep();
  }
}

void waveshare0154v2::_setRamDataEntryMode(uint8_t em)
{
  const uint16_t xPixelsPar = WAVESHARE0154V2_WIDTH - 1;
  const uint16_t yPixelsPar = WAVESHARE0154V2_HEIGHT - 1;
  em = gx_uint16_min(em, 0x03);
  IO.cmd(0x11);
  IO.data(em);

  switch (em)
  {
  case 0x00:                                                                           // x decrease, y decrease
    _SetRamArea(xPixelsPar / 8, 0x00, yPixelsPar % 256, yPixelsPar / 256, 0x00, 0x00); // X-source area,Y-gate area
    _SetRamPointer(xPixelsPar / 8, yPixelsPar % 256, yPixelsPar / 256);                // set ram
    break;
  case 0x01:                                                                           // x increase, y decrease : as in demo code
    _SetRamArea(0x00, xPixelsPar / 8, yPixelsPar % 256, yPixelsPar / 256, 0x00, 0x00); // X-source area,Y-gate area
    _SetRamPointer(0x00, yPixelsPar % 256, yPixelsPar / 256);                          // set ram
    break;
  case 0x02:                                                                           // x decrease, y increase
    _SetRamArea(xPixelsPar / 8, 0x00, 0x00, 0x00, yPixelsPar % 256, yPixelsPar / 256); // X-source area,Y-gate area
    _SetRamPointer(xPixelsPar / 8, 0x00, 0x00);                                        // set ram
    break;
  case 0x03:                                                                           // x increase, y increase : normal mode
    _SetRamArea(0x00, xPixelsPar / 8, 0x00, 0x00, yPixelsPar % 256, yPixelsPar / 256); // X-source area,Y-gate area
    _SetRamPointer(0x00, 0x00, 0x00);                                                  // set ram
    break;
  }
}

void waveshare0154v2::_SetRamArea(uint8_t Xstart, uint8_t Xend, uint8_t Ystart, uint8_t Ystart1, uint8_t Yend, uint8_t Yend1)
{
  IO.cmd(0x44);
  IO.data(Xstart);
  IO.data(Xend);
  IO.cmd(0x45);
  IO.data(Ystart);
  IO.data(Ystart1);
  IO.data(Yend);
  IO.data(Yend1);
}

void waveshare0154v2::_SetRamPointer(uint8_t addrX, uint8_t addrY, uint8_t addrY1)
{
  IO.cmd(0x4e);
  IO.data(addrX);
  IO.cmd(0x4f);
  IO.data(addrY);
  IO.data(addrY1);
  WaitUntilIdle();
}

void waveshare0154v2::_PowerOn(void)
{
  IO.cmd(0x22);
  IO.data(0xc0);
  IO.cmd(0x20);
  _waitBusy("_PowerOn", power_on_time);
}

void waveshare0154v2::setBaseImage()
{
  uint16_t xe = WAVESHARE0154V2_WIDTH - 1;
  uint16_t ye = WAVESHARE0154V2_HEIGHT - 1;
  uint16_t xe_d8 = xe / 8;

  IO.cmd(0x24);
  for (int16_t y1 = 0; y1 <= ye; y1++)
  {
    for (int16_t x1 = 0; x1 <= xe_d8; x1++)
    {
      uint16_t idx = y1 * (WIDTH / 8) + x1;
      uint8_t data = (idx < sizeof(_buffer)) ? _buffer[idx] : 0x00;
      IO.data(~data);
    }
  }

  IO.cmd(0x26);

  for (int16_t y1 = 0; y1 <= ye; y1++)
  {
    for (int16_t x1 = 0; x1 <= xe_d8; x1++)
    {
      uint16_t idx = y1 * (WIDTH / 8) + x1;
      uint8_t data = (idx < sizeof(_buffer)) ? _buffer[idx] : 0x00;
      IO.data(~data);
    }
  }
  WaitUntilIdle();

}

void waveshare0154v2::clear()
{

  IO.cmd(0x24); // write to ram
  for (uint16_t y = 0; y < WAVESHARE0154V2_HEIGHT; y++)
  {
    for (uint16_t x = 0; x < WAVESHARE0154V2_WIDTH / 8; x++)
    {
      uint16_t idx = y * (WAVESHARE0154V2_WIDTH / 8) + x;
      (void)idx;
      IO.data(0xFF);
    }
  }



  IO.cmd(0x22);
  IO.data(0xc7);
  IO.cmd(0x20);
  WaitUntilIdle();
}
void waveshare0154v2::updateWindow(int16_t x, int16_t y, int16_t w, int16_t h, bool using_rotation)
{
 

  // ESP_LOGI(TAG, "updateWindow x: %i, y: %i, w: %i, h: %i", x, y, w, h);
  if (using_rotation)
    _rotate(x, y, w, h);
  if (x+w >= WIDTH)
  {
    printf("x:%d exceeded width %d, will be clipped\n", x, WIDTH);
    w = WIDTH;
    
  }
  if (y+h >= HEIGHT)
  {
    printf("y:%d exceeded height %d, will be clipped\n", y, HEIGHT);
    h=HEIGHT;
  }

  // if (!_initial_refresh)
  // {
  //   printf("updateWindow() doing initial refresh\n");
  //    update();
  // }

  uint64_t startTime = esp_timer_get_time();

  uint16_t xe = gx_uint16_min(WAVESHARE0154V2_WIDTH, x + w) - 1;
  uint16_t ye = gx_uint16_min(WAVESHARE0154V2_HEIGHT, y + h) - 1;
  uint16_t xs_d8 = x / 8;
  uint16_t xe_d8 = xe / 8;

  printf("window from %i, %i, w:%i h:%i\n", x, y, w, h);

  // Quick sanity/debug: if module reset line is low the controller is held
  // in reset and must be woken up before attempting a partial update.
  int rst_level = gpio_get_level((gpio_num_t)CONFIG_EINK_RST);
  int busy_level = gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY);
  printf("DEBUG: RST=%d BUSY=%d before partial update\n", rst_level, busy_level);
  if (rst_level == 0)
  {
    printf("DEBUG: RST is low, calling _wakeUp() and _PowerOn() before partial update\n");
    _wakeUp();
    _PowerOn();
  }

  _setPartialRamArea(x, y, w, h); // X-source area,Y-gate area
  //_SetRamPointer(xs_d8, y % 256, y / 256); // set ram
  IO.cmd(0x24);

  for (int16_t y1 = y; y1 <= ye; y1++)
  {
    for (int16_t x1 = xs_d8; x1 <= xe_d8; x1++)
    {
      uint16_t idx = y1 * (WIDTH / 8) + x1;
      uint8_t data = (idx < sizeof(_buffer)) ? _buffer[idx] : 0x00;
      IO.data(~data);
    }
  }

  uint64_t endTime = esp_timer_get_time();

  // Update partial
  IO.cmd(0x22);
  IO.data(0xcf);
  IO.cmd(0x20);
  printf("DEBUG: partial update requested, BUSY=%d\n", gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY));
  _waitBusy("partial_update", 100);
  printf("DEBUG: partial update finished, BUSY=%d\n", gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY));
  uint64_t updateTime = esp_timer_get_time();

  // // Clean buffer: 0x01 is essential
  // _setRamDataEntryMode(0x01);


  if (debug_enabled)
  {
    uint64_t cleanTime = esp_timer_get_time();
    printf("\n\nSTATS (ms)\n%llu _wakeUp settings+send Buffer\n%llu update \nclean_buffer:%llu\n%llu total time in millis\n",
           (endTime - startTime) / 1000, (updateTime - endTime) / 1000, (cleanTime - updateTime) / 1000, (cleanTime - startTime) / 1000);
  }
}

void waveshare0154v2::_waitBusy(const char *message, uint16_t busy_time)
{
  if (1)
  {
    // ESP_LOGI(TAG, "_waitBusy for %s", message);
  }
  int64_t time_since_boot = esp_timer_get_time();
  // On high is busy
  if (gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY) == 1)
  {
    while (1)
    {
      if (gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY) == 0)
        break;
      vTaskDelay(1);
      if (esp_timer_get_time() - time_since_boot > 7000000)
      {
        if (debug_enabled)
          ESP_LOGI(TAG, "Busy Timeout");
        break;
      }
    }
  }
  else
  {
    vTaskDelay(busy_time / portTICK_PERIOD_MS);
  }
  // ESP_LOGI(TAG, "_waitBusy for %s done", message);
}

void waveshare0154v2::_waitBusy(const char *message)
{
  if (debug_enabled)
  {
    // ESP_LOGI(TAG, "_waitBusy for %s", message);
  }
  int64_t time_since_boot = esp_timer_get_time();

  while (1)
  {
    // On low is not busy anymore
    if (gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY) == 0)
      break;
    vTaskDelay(1);
    if (esp_timer_get_time() - time_since_boot > 7000000)
    {
      if (debug_enabled)
        ESP_LOGI(TAG, "Busy Timeout");
      break;
    }
  }
  // ESP_LOGI(TAG, "_waitBusy for %s done", message);
}

void waveshare0154v2::_sleep()
{
  IO.cmd(0x10); // power off display
  IO.data(0x01);
  // IO.cmd(0x20);
  gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 0);
  _waitBusy("power_off", power_off_time);
}

void waveshare0154v2::_rotate(int16_t &x, int16_t &y, int16_t &w, int16_t &h)
{
  switch (getRotation())
  {
  case 1:
    swap(x, y);
    swap(w, h);
    x = WAVESHARE0154V2_WIDTH - x - w - 1;
    break;
  case 2:
    x = WAVESHARE0154V2_WIDTH - x - w - 1;
    y = WAVESHARE0154V2_HEIGHT - y - h - 1;
    break;
  case 3:
    swap(x, y);
    swap(w, h);
    y = WAVESHARE0154V2_HEIGHT - y - h - 1;
    break;
  }
}

void waveshare0154v2::drawPixel(int16_t x, int16_t y, uint16_t color)
{
  if ((x < 0) || (x >= width()) || (y < 0) || (y >= height()))
    return;

  // check rotation, move pixel around if necessary
  switch (getRotation())
  {
  case 1:
    swap(x, y);
    x = WAVESHARE0154V2_WIDTH - x - 1;
    break;
  case 2:
    x = WAVESHARE0154V2_WIDTH - x - 1;
    y = WAVESHARE0154V2_HEIGHT - y - 1;
    break;
  case 3:
    swap(x, y);
    y = WAVESHARE0154V2_HEIGHT - y - 1;
    break;
  }
  uint16_t i = x / 8 + y * WAVESHARE0154V2_WIDTH / 8;

  // This is the trick to draw colors right. Genious Jean-Marc
  if (color)
  {
    _buffer[i] = (_buffer[i] & (0xFF ^ (1 << (7 - x % 8))));
  }
  else
  {
    _buffer[i] = (_buffer[i] | (1 << (7 - x % 8)));
  }
}
