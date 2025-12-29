#include <SPI.h>
#include <Wire.h>
#include <Adafruit_MLX90614.h>
#include <RadioLib.h>

#define PIN_DIO0 0 //RFM95W(SX1276)--ESP32-C3 GPIO-k
#define PIN_SCK  4
#define PIN_MISO 5
#define PIN_MOSI 6
#define PIN_CS   7
#define PIN_RST  10

#define I2C_SDA  1 //MLX90614 I2C: GPIO1 és GPIO2
#define I2C_SCL  2

SX1276 radio = new Module( //a LoRa rádió objektum
  PIN_CS,                 // CS  -> GPIO7
  PIN_DIO0,               // DIO0 -> GPIO0
  PIN_RST,                // RST -> GPIO10
  RADIOLIB_NC,  //figyelj API, a DIO1 nincs bekötve!
  SPI,                    // az SPI busz objektum
  SPISettings(1000000,MSBFIRST,SPI_MODE0)//1 MHz,MODE0
);

Adafruit_MLX90614 mlx = Adafruit_MLX90614(); //MLX obj

void setup() {
  Serial.begin(115200);
  while (!Serial);

  //A Wire az Arduino I²C (TWI) könyvtára.
  Wire.begin(I2C_SDA, I2C_SCL, 50000);//I2C inicializ. MLX90614-hez

  if (!mlx.begin()) { //MLX90614 inicializálása 
      //(most az I2C cím és a busz példány a lib alapértelmezése lesz)
    Serial.println(F("MLX90614 HIBA: nincs szenzor"));
  } 
    
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_CS);//SPI indítás C3-on

  int16_t state=radio.begin(868.0, 125.0, 7, 5, 0x12, 12, 8, 0);
  //             freq, BW, SF, CR, sync, power, preamble,  gain
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("Init failed, code %d\n", state);
    for(;;) delay(1000);
  }
  Serial.println(F("Init OK, starting TX loop..."));
}

void loop() {  
  double T = mlx.readObjectTempC();   //°C olvasása
  bool tempValid = !isnan(T);//math.h-ból 'is Not A Number()?'
  //true, ha a T értéke "Not a Number'

  if (tempValid) Serial.printf("Tobj = %.2f °C\n", T);
    
  uint8_t Tbyte; //Hőmérséklet kódolása 1 bájtra:
  if (!tempValid) {
    Tbyte = 0xFF; // Érvénytelen mérés → 0xFF (külön kód)
  } else { //clamp: -10..110 közé
    if (T < -10.0) T = -10.0;
    if (T > 110.0) T = 110.0;

    //eltolás +10°C-al, majd 0.5°C lépések → szorozva 2-vel
    int t_code=(int)round((T + 10.0)*2.0);//-10→0, 110→240
    Tbyte = (uint8_t)t_code;
  }

  uint8_t payload[2];//2 bájtos bináris LoRa payload
  payload[0] = Tbyte;
  payload[1] = 0 ;// fenntartott
 
  Serial.printf("Kuldott Tbyte=%u, Vbyte=%u\n", Tbyte, 0);
 
  int16_t state = radio.transmit(payload, sizeof(payload));
  
  if(state != RADIOLIB_ERR_NONE) {
     Serial.printf("TX failed, code %d\n", state);
  }
  delay(2000);
}
