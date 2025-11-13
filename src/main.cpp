/***********************************************************************
 * Project      :     tenergy32hub_relay8ch_modBusRTU
 * Description  :     Template coding for tenergy32hub on vscode with platformIO
 * Hardware     :     tenergy32hub
 * Author       :     Tenergy Innovation Co., Ltd.
 * Date         :     27/04/2025
 * Revision     :     1.0
 * Rev1.0       :     Original
 * website      :     http://www.tenergyinnovation.co.th
 * Email        :     uten.boonliam@tenergyinnovation.co.th
 * TEL          :     +66 89-140-7205
 ***********************************************************************/
#include <Arduino.h>
#include <tenergy32hub.h>
#include <esp_task_wdt.h>
#include <esp_system.h> // สำหรับ esp_read_mac
#include <ModbusMaster.h>

/**************************************/
/*          Firmware Version          */
/**************************************/
String version = "0.1";

/**************************************/
/*          Header project            */
/**************************************/
void header_print(void)
{
    Serial.printf("\r\n***********************************************************************\r\n");
    Serial.printf("* Project      :     tenergy32hub_relay8ch_modBusRTU\r\n");
    Serial.printf("* Description  :     Template coding for tenergy32hub on vscode with platformIO\r\n");
    Serial.printf("* Hardware     :     tenergy32hub\r\n");
    Serial.printf("* Author       :     Tenergy Innovation Co., Ltd.\r\n");
    Serial.printf("* Date         :     04/07/2022\r\n");
    Serial.printf("* Revision     :     %s\r\n", version);
    Serial.printf("* Rev1.0       :     Origital\r\n");
    Serial.printf("* website      :     http://www.tenergyinnovation.co.th\r\n");
    Serial.printf("* Email        :     uten.boonliam@tenergyinnovation.co.th\r\n");
    Serial.printf("* TEL          :     +66 89-140-7205\r\n");
    Serial.printf("***********************************************************************/\r\n");
}

/**************************************/
/*        define object variable      */
/**************************************/
Tenergy32Hub mcu;
ModbusMaster modbus;     // สร้างอ็อบเจ็กต์ ModbusMaster สำหรับการสื่อสาร Modbus
HardwareSerial rs485(2); // ใช้ UART2 สำหรับ RS485
/**************************************/
/*            GPIO define             */
/**************************************/

/**************************************/
/*       Constand define value        */
/**************************************/
// 10 seconds WDT
#define WDT_TIMEOUT 10

// Modbus Slave ID
#define WIND_DIRECTION_SENSOR_ID 1
#define WIND_SPEED_SENSOR_ID 2
#define RAIN_SENSOR_ID 3
#define RELAY_MODULE_ID 4

// GPIO define
#define PIN_RX 27 // RX pin for RS485
#define PIN_TX 26 // TX pin for RS485
#define PIN_SW1 34
#define PIN_SW2 35

/**************************************/
/*       eeprom address define        */
/**************************************/

/**************************************/
/*        define global variable      */
/**************************************/

// ตัวแปรสำหรับเก็บชื่อ unitName
String unitName = "";

/**************************************/
/*           define function          */
/**************************************/
bool RelayModule_GetChannelState(uint8_t channel, bool &state);
bool RelayModule_SetChannelState(uint8_t id, uint8_t channel, uint8_t value);
bool RelayModbusRTU_begin(uint8_t rx, uint8_t tx);

/***********************************************************************
 * FUNCTION:    getUnitNameFromMac
 * DESCRIPTION: สร้างชื่อ unitName จาก MAC Address (6 ตัวหลัง)
 * RETURNED:    String ชื่อบอร์ด tenergy32hub-xxxxxx
 ***********************************************************************/
String getUnitNameFromMac()
{
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    char macStr[7];
    snprintf(macStr, sizeof(macStr), "%02X%02X%02X", mac[3], mac[4], mac[5]);
    return "tenergy32hub-" + String(macStr);
}

/***********************************************************************
 * FUNCTION:    setup
 * DESCRIPTION: setup process
 * PARAMETERS:  nothing
 * RETURNED:    nothing
 ***********************************************************************/
void setup()
{
    // Initialize serial communication and print the header
    Serial.begin(115200);
    header_print();

    pinMode(PIN_SW1, INPUT_PULLUP);
    pinMode(PIN_SW2, INPUT_PULLUP);

    // Initialize and enable the watchdog with a 10-second timeout.
    esp_task_wdt_init(WDT_TIMEOUT, true); // true resets the CPU on WDT timeout
    esp_task_wdt_add(NULL);               // Add current task to watchdog monitoring

    mcu.begin();
    mcu.displayOLEDInfo();
    vTaskDelay(1000);

    // สร้าง unitName จาก MAC Address
    unitName = getUnitNameFromMac();

    // แสดงชื่อ unitName บน Serial และ OLED
    Serial.printf("unitName: %s\r\n", unitName.c_str());
    mcu.displayOLED(unitName.c_str());

    // ตั้งค่า RS485
    Serial.println("Setting RS485 pins...");
    // rs485.begin(9600, SERIAL_8N1, PIN_RX, PIN_TX);
}

/***********************************************************************
 * FUNCTION:    loop
 * DESCRIPTION: loop process
 * PARAMETERS:  nothing
 * RETURNED:    nothing
 ***********************************************************************/
void loop()
{
    static bool state = true;
    for(uint8_t ch=1; ch<=8; ch++)
    {
        if(RelayModule_SetChannelState(RELAY_MODULE_ID, ch, state ? 1 : 0))
        {
            Serial.printf("Channel %d set to %s\r\n", ch, state ? "ON" : "OFF");
        }
        else
        {
            Serial.printf("Failed to set Channel %d to %s\r\n", ch, state ? "ON" : "OFF");
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_task_wdt_reset();

        
        if(RelayModule_GetChannelState(ch, state))
        {
            Serial.printf("Channel %d state: %s\r\n", ch, state ? "ON" : "OFF");
        }
        else
        {
            Serial.printf("Failed to get state for Channel %d\r\n", ch);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_task_wdt_reset();

        Serial.println("-------------------------------------------------\r\n\r\n");
        vTaskDelay(pdMS_TO_TICKS(5000));

    }

    state = !state;

    esp_task_wdt_reset();
    vTaskDelay(pdMS_TO_TICKS(100));

}




/***********************************************************************
 * FUNCTION:    tiny32_RelayModule_SetChannelState
 * DESCRIPTION: Control Device by function 06 write single register
 * PARAMETERS:  id, address, value
 * RETURNED:    true/false
 ***********************************************************************/
bool RelayModule_SetChannelState(uint8_t id, uint8_t channel, uint8_t value)
{
    RelayModbusRTU_begin(PIN_RX, PIN_TX);

    // Optimized implementation: build packet, write, read with timeout, align response, verify CRC
    Serial.printf("RelayModule_SetChannelState: ID=%d, Channel=0x%02X, Value=0x%02X\r\n", id, channel, value);

    const bool debug = false; // change to false to disable runtime debug prints

    uint8_t tx[8];
    uint8_t rx[40];
    size_t rx_len = 0;

    // Build packet (function 0x06 - write single register) using tiny32 semantics
    tx[0] = id;
    tx[1] = 0x06;
    tx[2] = 0x00;
    tx[3] = channel;
    tx[4] = value ? 0x01 : 0x02; // DATA_HIGH: 0x01=ON, 0x02=OFF
    tx[5] = 0x00;                // DATA_LOW

    // CRC16 (compute for first 6 bytes)
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < 6; ++i)
        crc = crc16_update(crc, tx[i]);
    tx[6] = crc & 0xFF;        // CRC low
    tx[7] = (crc >> 8) & 0xFF; // CRC high

    if (debug)
    {
        Serial.print("Data write(8): [ ");
        for (size_t i = 0; i < 8; ++i)
        {
            if (tx[i] > 0x0F)
                Serial.printf("0x%X ", tx[i]);
            else
                Serial.printf("0x0%X ", tx[i]);
        }
        Serial.println("]");
    }

    // Transmit
    rs485.flush();
    rs485.write(tx, sizeof(tx));

    // Wait for response up to 300 ms, polling every 10 ms
    const uint32_t timeout_ms = 300;
    uint32_t start = millis();
    while ((millis() - start) < timeout_ms)
    {
        while (rs485.available() && rx_len < sizeof(rx))
        {
            rx[rx_len++] = rs485.read();
        }
        if (rx_len >= 8)
            break; // we have at least minimal response
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    if (debug)
    {
        Serial.print("Data read(");
        Serial.print(rx_len);
        Serial.print("): [ ");
        for (size_t i = 0; i < rx_len; ++i)
        {
            if (rx[i] > 0x0F)
                Serial.printf("0x%X ", rx[i]);
            else
                Serial.printf("0x0%X ", rx[i]);
        }
        Serial.println("]");
    }

    if (rx_len < 8)
    {
        Serial.println("Error: data error (no/short response)");
        return false;
    }

    // Find a valid frame in buffer: look for ID + function(0x06)
    int offset = -1;
    for (int i = 0; i <= (int)rx_len - 8; ++i)
    {
        if (rx[i] == id && rx[i + 1] == 0x06)
        {
            offset = i;
            break;
        }
    }
    if (offset < 0)
    {
        Serial.println("Error: data error (no matching frame)");
        return false;
    }

    // Validate CRC of response (first 6 bytes at offset)
    uint16_t crc_resp = 0xFFFF;
    for (size_t i = 0; i < 6; ++i)
        crc_resp = crc16_update(crc_resp, rx[offset + i]);
    uint16_t crc_in = (uint16_t)rx[offset + 6] | ((uint16_t)rx[offset + 7] << 8);

    if (crc_resp == crc_in)
    {
        Serial.printf("Info: Success to set value [%d]:%d\r\n", channel, value);
        return true;
    }
    else
    {
        Serial.println("Error: crc16 mismatch");
        return false;
    }
}

/***********************************************************************
 * FUNCTION:    ModusRTU_begin
 * DESCRIPTION: Setup RS485 port
 * PARAMETERS:  tx, rx
 * RETURNED:    true/false
 ***********************************************************************/
bool RelayModbusRTU_begin(uint8_t rx, uint8_t tx)
{
    if ((rx == PIN_RX) && ((tx == PIN_TX)))
    {
        rs485.begin(9600, SERIAL_8N1, rx, tx);
        return true;
    }
    else
    {
        Serial.printf("Error: Fail to define RS485 port!!\r\n");
        return false;
    }
}

/***********************************************************************
 * FUNCTION:    tiny32_RelayModule_GetChannelState
 * DESCRIPTION: Read Device by function 03 read holding registers
 * PARAMETERS:  channel, state
 * RETURNED:    true/false
 ***********************************************************************/
bool RelayModule_GetChannelState(uint8_t channel, bool &state)
{
    RelayModbusRTU_begin(PIN_RX, PIN_TX);

    // Optimized implementation: build packet (function 0x03), write, read with timeout, align response, verify CRC
    Serial.printf("RelayModule_GetChannelState: Channel=0x%02X\r\n", channel);

    const bool debug = false;
    uint8_t tx[8];
    uint8_t rx[40];
    size_t rx_len = 0;

    // Build packet (function 0x03 - read holding registers, 1 register)
    tx[0] = RELAY_MODULE_ID; // slave id
    tx[1] = 0x03;
    tx[2] = 0x00;
    tx[3] = channel; // address
    tx[4] = 0x00;
    tx[5] = 0x01; // read 1 register

    // CRC16
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < 6; ++i)
        crc = crc16_update(crc, tx[i]);
    tx[6] = crc & 0xFF;
    tx[7] = (crc >> 8) & 0xFF;

    if (debug)
    {
        Serial.print("Read request: [ ");
        for (size_t i = 0; i < 8; ++i)
        {
            if (tx[i] > 0x0F)
                Serial.printf("0x%X ", tx[i]);
            else
                Serial.printf("0x0%X ", tx[i]);
        }
        Serial.println("]");
    }

    // Transmit
    rs485.flush();
    rs485.write(tx, sizeof(tx));

    // Wait for response up to 300 ms
    const uint32_t timeout_ms = 300;
    uint32_t start = millis();
    while ((millis() - start) < timeout_ms)
    {
        while (rs485.available() && rx_len < sizeof(rx))
            rx[rx_len++] = rs485.read();
        if (rx_len >= 7)
            break;
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    if (debug)
    {
        Serial.print("Read response("); Serial.print(rx_len); Serial.print("): [ ");
        for (size_t i = 0; i < rx_len; ++i)
        {
            if (rx[i] > 0x0F)
                Serial.printf("0x%X ", rx[i]);
            else
                Serial.printf("0x0%X ", rx[i]);
        }
        Serial.println("]");
    }

    if (rx_len < 7)
    {
        Serial.println("Error: no/short response");
        return false;
    }

    // Find a valid frame: ID + 0x03
    int offset = -1;
    for (int i = 0; i <= (int)rx_len - 7; ++i)
    {
        if (rx[i] == RELAY_MODULE_ID && rx[i + 1] == 0x03)
        {
            offset = i;
            break;
        }
    }
    if (offset < 0)
    {
        Serial.println("Error: no matching frame");
        return false;
    }

    // Validate CRC: compute over bytes offset..offset+4 (ID..data low)
    uint16_t crc_calc = 0xFFFF;
    for (size_t i = 0; i < 5; ++i)
        crc_calc = crc16_update(crc_calc, rx[offset + i]);
    uint16_t crc_in = (uint16_t)rx[offset + 5] | ((uint16_t)rx[offset + 6] << 8);

    if (crc_calc != crc_in)
    {
        Serial.println("Error: crc mismatch");
        return false;
    }

    // data bytes at offset+3 (high) and offset+4 (low)
    uint16_t reg = ((uint16_t)rx[offset + 3] << 8) | (uint16_t)rx[offset + 4];
    if (debug)
        Serial.printf("Register value = 0x%04X (%d)\r\n", reg, reg);

    // Some modules return 0x0001 for ON and 0x0000 for OFF (see observed responses).
    // Treat non-zero as ON to be tolerant.
    state = (reg != 0);
    return true;
}