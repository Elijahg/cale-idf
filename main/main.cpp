#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_pm.h"

#include <type_traits>
#include <cmath>

// Color
#define IS_COLOR_EPD 0
#include "waveshare0154v2.h"

#include <Fonts/ubuntu/Ubuntu_M100pt7b.h>
#include <Fonts/ubuntu/Ubuntu_M48pt8b.h>
#include <Fonts/ubuntu/Ubuntu_M24pt8b.h>
#include <Fonts/ubuntu/Ubuntu_M16pt8b.h>

#include "i2cComms.hpp"
#include "si7021.hpp"

QueueHandle_t displayQueue;

i2cComms *i2c;
si7021 *boardTempSensor;

const int16_t posYTemp = 127;
const int16_t posYHumid = 35;
const int16_t posYSetpoint = 165;
const int16_t posYStatus = 193;

enum class displayUpdate_t : int
{
    temperature = 0x1,
    humidity = 0x02,
    setpoint = 0x04,
    status = 0x08,
    battery = 0x10
};

inline displayUpdate_t operator|(displayUpdate_t lhs, int rhs)
{
    return static_cast<displayUpdate_t>(static_cast<int>(lhs) | rhs);
}

inline displayUpdate_t operator|=(displayUpdate_t &lhs, displayUpdate_t rhs)
{
    return lhs = static_cast<displayUpdate_t>(static_cast<int>(lhs) | static_cast<int>(rhs));
}

inline displayUpdate_t operator&(displayUpdate_t lhs, displayUpdate_t rhs)
{
    return static_cast<displayUpdate_t>(static_cast<int>(lhs) & static_cast<int>(rhs));
}

inline bool operator>=(displayUpdate_t lhs, int rhs)
{
    return static_cast<int>(lhs) >= rhs;
}

inline bool operator>(displayUpdate_t lhs, int rhs)
{
    return static_cast<int>(lhs) > rhs;
}

inline bool operator!=(displayUpdate_t &lhs, int rhs)
{
    return static_cast<int>(lhs) != rhs;
}

struct displayUpdateData_t
{
    displayUpdate_t updateType;
    float dataTemperature;
    float dataHumidity;
    std::string dataSetpoint;
    std::string dataStatus;
    std::string dataBattery;
};

void displayTask(void *);

uint8_t batteryBg[] = {
    0xff, 0xff, 0xff, 0xf8,
    0xff, 0xff, 0xff, 0xf8,
    0xff, 0xff, 0xff, 0xf8,
    0xff, 0xff, 0xff, 0xf8,
    0xff, 0xff, 0xff, 0xf8,
    0xff, 0xc0, 0x3, 0xf8,
    0xff, 0x80, 0x1, 0xf8,
    0xff, 0x80, 0x1, 0xf8,
    0xff, 0x80, 0x1, 0xf8,
    0xff, 0x0, 0x0, 0xf8,
    0xfc, 0x0, 0x0, 0x38,
    0xf8, 0x0, 0x0, 0x18,
    0xf8, 0x3f, 0xfc, 0x18,
    0xf0, 0xff, 0xff, 0x8,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf1, 0xff, 0xff, 0x88,
    0xf0, 0xff, 0xff, 0x8,
    0xf8, 0x3f, 0xfc, 0x18,
    0xf8, 0x0, 0x0, 0x18,
    0xfc, 0x0, 0x0, 0x38,
    0xff, 0x0, 0x0, 0xf8

};

extern "C"
{
    void app_main();
}
void delay(uint32_t millis) { vTaskDelay(millis / portTICK_PERIOD_MS); }
displayUpdateData_t displayUpdateDataOut;

void app_main(void)
{
    i2c = new i2cComms(GPIO_NUM_2, GPIO_NUM_1);

    boardTempSensor = new si7021(i2c, 0x40, "TempSensor");

    esp_pm_config_t pmCfg = {.max_freq_mhz = 80,
                             .min_freq_mhz = 40,
                             .light_sleep_enable = true};

    // ESP_ERROR_CHECK(esp_pm_configure(&pmCfg));

    // display.init(0);

    // // draw_content_lines(1);
    // display.setRotation(1);

    // // display.setFont(&Ubuntu_M48pt8b);
    // // display.setTextColor(EPD_BLACK);
    // int16_t x = 0, y = 0;
    // uint16_t w, h;
    // char temperatureChar[30] = "59%";
    // int middle = 0;

    // display.setFont(&Ubuntu_M24pt8b);
    // x = 0;
    // display.getTextBounds(temperatureChar, 0, 0, &x, &y, &w, &h);

    // middle = 100 - (w / 2);

    // ESP_LOGI("yeet", "Will print at x:%i, y:%i, w:%i, h:%i", x, y, w, h);

    // display.setCursor(middle, 35);
    // display.print(temperatureChar);

    // strncpy(temperatureChar, "24", 5);
    // display.setFont(&Ubuntu_M48pt8b);
    // x = 0;
    // display.getTextBounds(temperatureChar, 0, 0, &x, &y, &w, &h);

    // middle = 90 - (w / 2);

    // strncpy(temperatureChar, "24°", 5);

    // ESP_LOGI("yeet", "Will print at x:%i, y:%i, w:%i, h:%i", x, y, w, h);

    // display.setCursor(middle, 125);
    // display.print(temperatureChar);

    // display.setFont(&Ubuntu_M16pt8b);

    // strncpy(temperatureChar, "Set to 21°", 30);

    // x = 0;
    // y = 0;
    // display.getTextBounds(temperatureChar, 0, 0, &x, &y, &w, &h);

    // middle = 100 - (w / 2);

    // ESP_LOGI("yeet", "Will print %s at x:%i, y:%i, w:%i, h:%i", temperatureChar, x, y, w, h);

    // display.setCursor(middle, 165);
    // display.print(temperatureChar);

    // strncpy(temperatureChar, "On at 23:40", 30);

    // x = 0;
    // y = 0;
    // w = 0;
    // display.getTextBounds(temperatureChar, 0, 0, &x, &y, &w, &h);

    // middle = 100 - (w / 2);

    // ESP_LOGI("yeet", "Will print %s at x:%i, y:%i, w:%i, h:%i", temperatureChar, x, y, w, h);

    // display.setCursor(middle, 195);
    // display.print(temperatureChar);
    // display.drawBitmap(0, 0, batteryBg, 29, 47, EPD_WHITE, EPD_BLACK);
    // display.fillRoundRect(5, 24, 22, 22, 2, EPD_BLACK);

    // display.update();

    ESP_LOGI("MAIN", "Main task running");

    displayQueue = xQueueCreate(5, sizeof(displayUpdateData_t *));
    xTaskCreate(displayTask, "Display Task", 10000, NULL, 1, NULL);
    ESP_LOGI("MAIN", "Display task started");

    vTaskDelay(pdMS_TO_TICKS(1000));

    displayUpdateData_t *const displayPtr = &displayUpdateDataOut;

    float maxTemp = 0;
    float temperatureCache;
    std::string maxTempStr;

    while (1)
    {
        // boardTempSensor->updateTemperature();

        temperatureCache = boardTempSensor->updateTemperature();
        if (maxTemp < temperatureCache)
        {
            maxTemp = temperatureCache;
            maxTempStr = to_string(maxTemp);
            maxTempStr = maxTempStr.substr(0, maxTempStr.find(".") + 3);
        }

        displayUpdateDataOut.updateType = displayUpdate_t::temperature;
        displayUpdateDataOut.dataTemperature = temperatureCache;
        displayUpdateDataOut.dataTemperature = round(displayUpdateDataOut.dataTemperature * 10) / 10;

        displayUpdateDataOut.updateType |= displayUpdate_t::humidity;
        displayUpdateDataOut.dataHumidity = boardTempSensor->updateHumidity();
        displayUpdateDataOut.dataHumidity = round(displayUpdateDataOut.dataHumidity);

        displayUpdateDataOut.updateType |= displayUpdate_t::status;
        displayUpdateDataOut.dataStatus = "Max: ";
        displayUpdateDataOut.dataStatus.append(maxTempStr);

        displayUpdateDataOut.updateType |= displayUpdate_t::setpoint;
        displayUpdateDataOut.dataSetpoint = "Set to 21°";

        ESP_LOGI("MAIN", "Sending display update to queue");
        xQueueSend(displayQueue, &displayPtr, 10);
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void displayBaseImage()
{
}

void renderHumidity(waveshare0154v2 *_display, float _humidity)
{
    std::string stringBuf;

    _display->setFont(&Ubuntu_M24pt8b);
    uint16_t w, h;
    int16_t x = 0, y = 0;
    stringBuf = std::to_string((lroundf(_humidity))).append("%").c_str();
    // returns upper left corner, width and height
    _display->getTextBounds(stringBuf.c_str(), 0, 50, &x, &y, &w, &h);

    uint middle = 100 - (w / 2);

    _display->setCursor(middle, posYHumid);
    _display->print(stringBuf.c_str());
}

void renderTemperature(waveshare0154v2 *_display, float _temperature)
{
    /* refresh temperature */
    ESP_LOGI("renderTemperature", "Got temp update %f", _temperature);
    static uint16_t minPosX = 199;
    static uint16_t minPosY = 199;
    static uint16_t maxTextHeight = 0;
    static uint16_t maxTextWidth = 0;
    int16_t bigX = 0, bigY = 0;
    int16_t smallX = 0, smallY = 0;
    uint16_t bigW = 0, bigH = 0;
    uint16_t smallW = 0, smallH = 0;
    std::string stringBuf;

#define DECIMAL_GAP 2

    stringBuf = std::to_string(_temperature);

    // get smaller digits
    int decimalIsAt = stringBuf.find('.');

    // chop off anything after decimal
    std::string bigDigits = stringBuf.substr(0, decimalIsAt);

    std::string smallDigits = ".";
    smallDigits += stringBuf.substr(decimalIsAt + 1, 1);

    ESP_LOGI(__func__, "Smalldigit is %s", smallDigits.c_str());

    _display->setFont(&Ubuntu_M48pt8b);
    _display->getTextBounds(bigDigits.c_str(), 0, posYTemp, &bigX, &bigY, &bigW, &bigH);

    _display->setFont(&Ubuntu_M24pt8b);
    _display->getTextBounds(smallDigits.c_str(), 0, posYTemp, &smallX, &smallY, &smallW, &smallH);

    int posX = 100 - ((bigW + smallW + DECIMAL_GAP) / 2);

    bigH = bigH - bigY;

    maxTextHeight = ((maxTextHeight < bigH) ? bigH : maxTextHeight);
    maxTextWidth = ((maxTextWidth < bigW + smallW + 2) ? bigW + smallW + 4 : maxTextWidth);

    minPosY = (bigY < minPosY) ? bigY : minPosY;
    minPosX = (posX < minPosX) ? posX : minPosX;

    ESP_LOGI(__func__, "Will print %s at x:%u, y:%i, w:%i, h:%i, bigY: %i", stringBuf.c_str(), minPosX, minPosY, maxTextWidth, maxTextHeight, bigY);

    _display->fillRect(minPosX, minPosY, maxTextWidth, maxTextHeight, EPD_WHITE);

    _display->setFont(&Ubuntu_M48pt8b);
    _display->setCursor(minPosX - 6, posYTemp);
    _display->print(bigDigits.c_str());

    _display->setFont(&Ubuntu_M24pt8b);
    _display->setCursor(minPosX + bigW + DECIMAL_GAP, posYTemp);
    _display->print(smallDigits.c_str());
}

void displayTask(void *)
{

    const char *TAG = "DisplayTask";
    displayUpdateData_t *displayUpdateData;
    uint32_t partialRefreshCount = 0;
    std::string stringBuf;

    EpdSpi io;

    waveshare0154v2 display(io);

    float curTemp = 0, curHumid = 0;
    std::string curSetpoint;
    std::string curStatus;

    TickType_t displayUpdateWait = 0;

    ESP_LOGI(TAG, "Display init...");
    // Enable debug to print SPI and GPIO configuration for troubleshooting
    display.init(true);

    // Runtime diagnostics: print configured pin numbers and their levels
    ESP_LOGI(TAG, "EINK pins configured - MOSI:%d CLK:%d CS:%d DC:%d RST:%d BUSY:%d",
             CONFIG_EINK_SPI_MOSI, CONFIG_EINK_SPI_CLK, CONFIG_EINK_SPI_CS, CONFIG_EINK_DC, CONFIG_EINK_RST, CONFIG_EINK_BUSY);

    // Read and log current pin levels for CS, DC, RST, BUSY (may help detect stuck BUSY)
    int cs_level = gpio_get_level((gpio_num_t)CONFIG_EINK_SPI_CS);
    int dc_level = gpio_get_level((gpio_num_t)CONFIG_EINK_DC);
    int rst_level = gpio_get_level((gpio_num_t)CONFIG_EINK_RST);
    int busy_level = gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY);
    ESP_LOGI(TAG, "EINK pin levels - CS:%d DC:%d RST:%d BUSY:%d", cs_level, dc_level, rst_level, busy_level);
    // display.hardwareReset();
    // display.initFullUpdate();
    ESP_LOGI(TAG, "done");

    // Diagnostic: try toggling reset and force a full update to see if the panel responds.
    ESP_LOGI(TAG, "Diag: forcing reset pulse and full update...");
    // Ensure RST gpio is set as output and try to drive it high
    gpio_set_direction((gpio_num_t)CONFIG_EINK_RST, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    // pulse low then high
    gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(50));
    gpio_set_level((gpio_num_t)CONFIG_EINK_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(200));

    int rst_after = gpio_get_level((gpio_num_t)CONFIG_EINK_RST);
    int busy_after = gpio_get_level((gpio_num_t)CONFIG_EINK_BUSY);
    ESP_LOGI(TAG, "Diag levels after pulse - RST:%d BUSY:%d", rst_after, busy_after);

    // Try a full init/update sequence
    // display.hardwareReset();
    display.initFullUpdate();
    display.fillScreen(EPD_WHITE);
    display.update();
    ESP_LOGI(TAG, "Diag: full update attempted");

    display.setRotation(1);

    //    display.clear(); // empty RAM

    display.setTextColor(EPD_BLACK);
    display.fillScreen(EPD_WHITE);

    static uint16_t minPosX = 100;
    static uint16_t minPosY = posYTemp;
    static uint16_t maxTextHeight = 0;
    static uint16_t maxTextWidth = 0;

    // renderTemperature(&display, 15);

    // display.update();

    // display.initPartialUpdate();

    // display.setBaseImage();

    while (1)
    {
        if (xQueueReceive(displayQueue, &displayUpdateData, portMAX_DELAY))
        {

            // display.initPartialUpdate();

            // display.setBaseImage();

            // display.forceWake();
            partialRefreshCount++;
            display.setCursor(0, 0);
            display.setTextColor(EPD_BLACK);
            display.fillScreen(EPD_WHITE);

            // update incoming

            if ((curTemp != displayUpdateData->dataTemperature) || (curHumid != displayUpdateData->dataHumidity) || (displayUpdateData->dataSetpoint != curSetpoint) || (displayUpdateData->dataStatus == curStatus))
            {
                curTemp = displayUpdateData->dataTemperature;
                curHumid = displayUpdateData->dataHumidity;
                curSetpoint = displayUpdateData->dataSetpoint;
                curStatus = displayUpdateData->dataStatus;
            }
            else
            {
                // dont update
                // continue;
            }
            ESP_LOGI(TAG, "Display update requested");
            renderTemperature(&display, displayUpdateData->dataTemperature);
            renderHumidity(&display, displayUpdateData->dataHumidity);
            // display.updateWindowNew();
            display.updateWindow(0, 0, 199, 199, true);

            continue;
            // update incoming
            if (((displayUpdateData->updateType & displayUpdate_t::setpoint) > 0))
            {
                /* refresh Humidity */
                ESP_LOGI(TAG, "Got setpoint update");

                display.setFont(&Ubuntu_M16pt8b);
                uint16_t w, h;
                int16_t x = 0, y = 0;

                // returns upper left corner, width and height
                display.getTextBounds(displayUpdateData->dataSetpoint.c_str(), 0, 0, &x, &y, &w, &h);

                uint middle = 100 - (w / 2);

                stringBuf = displayUpdateData->dataSetpoint;
                // stringBuf.append("°");

                ESP_LOGI("yeet", "Will print %s at x:%i, y:%i, w:%i, h:%i", stringBuf.c_str(), middle, posYTemp, w, h);

                display.setCursor(middle, posYSetpoint);
                display.print(stringBuf.c_str());
            }

            if (((displayUpdateData->updateType & displayUpdate_t::status) > 0))
            {
                /* refresh Humidity */
                ESP_LOGI(TAG, "Got status update");

                display.setFont(&Ubuntu_M16pt8b);
                uint16_t w, h;
                int16_t x = 0, y = 0;

                // returns upper left corner, width and height
                display.getTextBounds(displayUpdateData->dataStatus.c_str(), 0, 0, &x, &y, &w, &h);

                uint middle = 100 - (w / 2);

                stringBuf = displayUpdateData->dataStatus;
                // stringBuf.append("°");

                ESP_LOGI("yeet", "Will print %s at x:%i, y:%i, w:%i, h:%i", stringBuf.c_str(), middle, posYTemp, w, h);

                display.setCursor(middle, posYStatus);
                display.print(stringBuf.c_str());
            }

            if ((displayUpdateData->updateType & displayUpdate_t::battery) > 0)
            {
                /* refresh Humidity */
                ESP_LOGE(TAG, "Got battery update NOT IMPLEMENTED");

                display.setFont(&Ubuntu_M24pt8b);
                uint16_t w, h;
                int16_t x = 0, y = 0;

                // returns upper left corner, width and height
                // display.getTextBounds(displayUpdateData->dataHumidity.c_str(), 0, 0, &x, &y, &w, &h);

                // //uint middle = 100 - (w / 2);

                // stringBuf = displayUpdateData->dataHumidity;
                // // stringBuf.append("°");

                // ESP_LOGI("yeet", "Will print %s at x:%i, y:%i, w:%i, h:%i", stringBuf.c_str(), middle, posYTemp, w, h);

                // display.setCursor(middle, posYSetpoint);
                // display.print(stringBuf.c_str());
            }

            // display.update();
        }
        ESP_LOGI(TAG, "Waiting...");
    }
}