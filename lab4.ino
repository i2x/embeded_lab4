#include <Arduino.h>

constexpr int DIR_PIN = 18;

constexpr float COEF_VOLTAGE   = 0.001f;
constexpr float COEF_FREQUENCY = 0.001f;

uint8_t rxbuf[64];
int rxlen = 0;

static uint16_t MODBUS_CRC16(const uint8_t* buf, unsigned int len)
{
  uint16_t crc = 0xFFFF;
  for (unsigned int i = 0; i < len; i++) {
    crc ^= buf[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (crc & 1) { crc >>= 1; crc ^= 0xA001; }
      else        { crc >>= 1; }
    }
  }
  return crc;
}

// [slave][03][startHi][startLo][qtyHi][qtyLo][crcLo][crcHi]
static void send_read03(uint8_t slave, uint16_t startAddr, uint16_t qty)
{
  uint8_t p[8];
  p[0] = slave;
  p[1] = 0x03;
  p[2] = (startAddr >> 8) & 0xFF;
  p[3] = (startAddr >> 0) & 0xFF;
  p[4] = (qty >> 8) & 0xFF;
  p[5] = (qty >> 0) & 0xFF;

  uint16_t crc = MODBUS_CRC16(p, 6);
  p[6] = crc & 0xFF;
  p[7] = (crc >> 8) & 0xFF;

  digitalWrite(DIR_PIN, HIGH);
  delay(2);
  Serial1.write(p, 8);
  Serial1.flush();
  delay(2);
  digitalWrite(DIR_PIN, LOW);
}

static void recv_frame()
{
  rxlen = 0;
  delay(50);
  while (Serial1.available() && rxlen < (int)sizeof(rxbuf)) {
    rxbuf[rxlen++] = (uint8_t)Serial1.read();
    delay(2);
  }
}

// assume response: [slave][03][04][d0][d1][d2][d3][crcLo][crcHi]
static uint32_t read_u32()
{
  recv_frame();
  return ((uint32_t)rxbuf[3] << 24) |
         ((uint32_t)rxbuf[4] << 16) |
         ((uint32_t)rxbuf[5] << 8)  |
         (uint32_t)rxbuf[6];
}

void setup()
{
  Serial.begin(115200);
  pinMode(DIR_PIN, OUTPUT);
  Serial1.begin(9600, SERIAL_8N1, 23, 19);
  Serial.println("BEGIN");
}

void loop()
{
  const uint8_t slave = 1;

  send_read03(slave, 0x0000, 0x0002);
  uint32_t vraw = read_u32();
  float v = (float)vraw * COEF_VOLTAGE;
  Serial.print("V raw32 = "); Serial.println((int32_t)vraw);
  Serial.print("V = "); Serial.println(v, 3);

  delay(15000);

  send_read03(slave, 0x0032, 0x0002);
  uint32_t fraw = read_u32();
  float f = (float)fraw * COEF_FREQUENCY;
  Serial.print("F raw32 = "); Serial.println((int32_t)fraw);
  Serial.print("F = "); Serial.println(f, 3);

  delay(15000);
}
