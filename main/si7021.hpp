#ifndef SI7021_H
#define SI7021_H
#include <string>
#include "i2cComms.hpp"

class si7021
{
private:
    i2cComms *i2c;
    uint8_t address;
    float temperatureC,humidity;
    uint64_t nextUpdateTimestamp;
    std::string temperatureCStr;
    uint32_t updateFrequencySec = 5;
    std::string name;
public:
    si7021(i2cComms *_i2c, uint8_t _address, std::string _name);
    ~si7021();
    float getTemperatureC(bool _updateNow);
    // double getTemperatureF();
    float updateTemperature();
    float updateHumidity();
};

si7021::si7021(i2cComms *_i2c, u_int8_t _address, std::string _name):name(_name)
{
    i2c = _i2c;
    address = _address;
    //sensorType = SI7021Sensor;
    //sensorTypeString = "si7021";
}

si7021::~si7021()
{
}

float si7021::getTemperatureC(bool _updateNow)
{
    if ((esp_timer_get_time() > nextUpdateTimestamp) || _updateNow)
    {
        this->updateTemperature();
    }
    return temperatureC;
}

float si7021::updateTemperature()
{
    uint8_t temperatureRaw[2];

//    i2c->errorCheck(i2c->writePacket(address, 0xE3, 2, &temperatureRaw[0], I2C_MASTER_LAST_NACK));

    //i2c->errorCheck(i2c->writePacket(address, 0xF3, 0));

    i2c->errorCheck(i2c->readPacketWithDelay(address, 0xE3, 2, &temperatureRaw[0], I2C_MASTER_LAST_NACK, 30));


    ESP_LOGD(name.c_str(), "Got temperature bytes: %#x, %#x", temperatureRaw[0], temperatureRaw[1]);
    uint16_t temperature16 = (temperatureRaw[0]<<8) | temperatureRaw[1];

    temperatureC=((175.72F*temperature16)/65536)-46.85F;

    ESP_LOGI(name.c_str(), "Got temperature: %f", temperatureC);


    // update time last proc'd
    nextUpdateTimestamp = esp_timer_get_time() + updateFrequencySec;
    temperatureCStr = std::to_string(temperatureC);
    return temperatureC;
}

float si7021::updateHumidity()
{
    uint8_t humidityRaw[2];

    i2c->errorCheck(i2c->readPacketWithDelay(address, 0xF5, 2, &humidityRaw[0], I2C_MASTER_LAST_NACK, 30));

    // ESP_LOGI(name.c_str(), "Got temperature bytes: %#x, %#x", temperatureRaw[0], temperatureRaw[1]);
    uint16_t humidity16 = (humidityRaw[0]<<8) | humidityRaw[1];

    humidity=((125.F*humidity16)/65536)-6;

    ESP_LOGI(name.c_str(), "Got humidity: %f%%", humidity);


    // update time last proc'd
    nextUpdateTimestamp = esp_timer_get_time() + updateFrequencySec;
    //temperatureCStr = std::to_string(temperatureC);
    return humidity;
}

#endif