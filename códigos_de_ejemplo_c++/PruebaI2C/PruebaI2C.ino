// Universidad Cenfotec
// Escáner I2C para el IdeaBoard del Sumobot 2025
//
// Recorre todas las direcciones del bus I2C, imprime las que responden
// y comprueba si la IMU (LSM6DS3TR-C) está donde se espera.

#include <Wire.h>

// Pines I2C del IdeaBoard
#define SDA_PIN 21
#define SCL_PIN 22

// Direcciones posibles de la IMU. En el repo se usa 0x6B (code_acc.py)
#define IMU_DIR_PRINCIPAL 0x6B
#define IMU_DIR_ALTERNA   0x6A

// Registro WHO_AM_I del LSM6DS3TR-C y valor que debe devolver
#define REG_WHO_AM_I 0x0F
#define WHO_AM_I_ESPERADO 0x6A

// Lee el registro WHO_AM_I de un dispositivo. Devuelve -1 si no responde.
int leerWhoAmI(uint8_t direccion) {
  Wire.beginTransmission(direccion);
  Wire.write(REG_WHO_AM_I);
  if (Wire.endTransmission(false) != 0) return -1;   // reinicio sin liberar el bus
  if (Wire.requestFrom((int)direccion, 1) != 1) return -1;
  return Wire.read();
}

// Recorre las direcciones 0x01 a 0x7E y cuenta cuántas responden
int escanear() {
  int encontrados = 0;

  for (uint8_t direccion = 0x01; direccion < 0x7F; direccion++) {
    Wire.beginTransmission(direccion);
    uint8_t error = Wire.endTransmission();   // 0 significa que alguien contestó

    if (error == 0) {
      Serial.print("  Dispositivo en 0x");
      if (direccion < 16) Serial.print("0");
      Serial.print(direccion, HEX);

      if (direccion == IMU_DIR_PRINCIPAL || direccion == IMU_DIR_ALTERNA) {
        int quien = leerWhoAmI(direccion);
        Serial.print("  <- posible IMU, WHO_AM_I = 0x");
        Serial.print(quien, HEX);
        if (quien == WHO_AM_I_ESPERADO) Serial.print(" (LSM6DS3TR-C confirmado)");
      }
      Serial.println();
      encontrados++;
    }
  }
  return encontrados;
}

void setup() {
  Serial.begin(115200);
  delay(1000);                     // tiempo para abrir el Monitor Serial

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);           // 100 kHz, lo más tolerante con cables largos

  Serial.println("Escáner I2C del IdeaBoard");
  Serial.println("SDA = IO21, SCL = IO22");
}

void loop() {
  Serial.println();
  Serial.println("Buscando dispositivos...");

  int n = escanear();

  if (n == 0) {
    Serial.println("  No respondió nada. Revisa el cable Qwiic y que el IdeaBoard tenga energía.");
  } else {
    Serial.print("Total: ");
    Serial.println(n);
  }

  delay(3000);                     // repite cada 3 segundos
}
