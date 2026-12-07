// Universidad Cenfotec
// Prueba de la IMU (acelerómetro y giroscopio) del Sumobot 2025
//
// Lee el LSM6DS3TR-C por I2C, calibra el sesgo del giroscopio en reposo,
// calcula cuántos grados ha girado el robot y detecta el pico de un golpe.
// Con esto compruebas el signo del giro y el umbral de impacto que usa sumobot_avanzado.ino.

#include <Arduino.h>
#include <Wire.h>

// Pines I2C del IdeaBoard
#define SDA_PIN 21
#define SCL_PIN 22

// En el repo la IMU está en 0x6B (code_acc.py). El programa prueba también 0x6A.
uint8_t direccionIMU = 0x6B;

// Registros del LSM6DS3TR-C
#define REG_WHO_AM_I 0x0F
#define REG_CTRL1_XL 0x10
#define REG_CTRL2_G  0x11
#define REG_CTRL3_C  0x12
#define REG_OUTX_L_G 0x22      // desde aquí: gx, gy, gz, ax, ay, az (2 bytes cada uno)

// Escalas elegidas: giroscopio ±1000 °/s y acelerómetro ±8 g
const float SENS_GIRO = 0.035f;     // °/s por cada unidad del sensor
const float SENS_ACEL = 0.000244f;  // g por cada unidad del sensor

// Eje que corresponde al giro del robot sobre el piso (0 = X, 1 = Y, 2 = Z)
const int   EJE_GIRO   = 2;
// Si al girar el robot a la izquierda el ángulo baja, cambia este valor a -1
const float GIRO_SIGNO = 1.0f;

const int PIN_BOTON = 0;            // botón BOOT, activo en LOW
const int MUESTRAS_CALIBRACION = 400;

float sesgo[3] = {0, 0, 0};         // sesgo del giroscopio en reposo (°/s)
float yaw = 0;                      // ángulo acumulado (°), positivo hacia la izquierda
float picoImpacto = 0;              // mayor valor de |a| - 1 desde el último reinicio (g)

void escribirRegistro(uint8_t reg, uint8_t valor) {
  Wire.beginTransmission(direccionIMU);
  Wire.write(reg);
  Wire.write(valor);
  Wire.endTransmission();
}

// Devuelve el valor de WHO_AM_I o -1 si no responde
int leerWhoAmI(uint8_t direccion) {
  Wire.beginTransmission(direccion);
  Wire.write(REG_WHO_AM_I);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((int)direccion, 1) != 1) return -1;
  return Wire.read();
}

bool iniciarIMU() {
  int quien = leerWhoAmI(0x6B);
  if (quien >= 0) {
    direccionIMU = 0x6B;
  } else {
    quien = leerWhoAmI(0x6A);
    if (quien < 0) return false;
    direccionIMU = 0x6A;
  }
  Serial.printf("IMU en 0x%02X, WHO_AM_I = 0x%02X\n", direccionIMU, quien);

  escribirRegistro(REG_CTRL3_C, 0x44);    // BDU activado y lectura de bytes seguidos
  escribirRegistro(REG_CTRL1_XL, 0x7C);   // acelerómetro 833 Hz, ±8 g
  escribirRegistro(REG_CTRL2_G, 0x78);    // giroscopio 833 Hz, ±1000 °/s
  return true;
}

// Lee los tres ejes del giroscopio (°/s) y del acelerómetro (g)
bool leerIMU(float *g, float *a) {
  Wire.beginTransmission(direccionIMU);
  Wire.write(REG_OUTX_L_G);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)direccionIMU, 12) != 12) return false;

  int16_t crudo[6];
  for (int i = 0; i < 6; i++) {
    uint8_t bajo = Wire.read();
    uint8_t alto = Wire.read();
    crudo[i] = (int16_t)((alto << 8) | bajo);
  }
  for (int i = 0; i < 3; i++) {
    g[i] = crudo[i] * SENS_GIRO;
    a[i] = crudo[3 + i] * SENS_ACEL;
  }
  return true;
}

// Promedia el giroscopio con el robot quieto para medir su sesgo
void calibrarGiroscopio() {
  Serial.println();
  Serial.println("Calibrando el giroscopio. No muevas el robot...");

  float suma[3] = {0, 0, 0};
  int n = 0;
  while (n < MUESTRAS_CALIBRACION) {
    float g[3], a[3];
    if (leerIMU(g, a)) {
      for (int i = 0; i < 3; i++) suma[i] += g[i];
      n++;
    }
    delay(2);
  }
  for (int i = 0; i < 3; i++) sesgo[i] = suma[i] / n;

  yaw = 0;
  picoImpacto = 0;
  Serial.printf("Sesgo medido: gx=%.2f  gy=%.2f  gz=%.2f (°/s)\n", sesgo[0], sesgo[1], sesgo[2]);
  Serial.println("Listo. Presiona BOOT para calibrar de nuevo y poner el ángulo en cero.");
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTON, INPUT_PULLUP);
  delay(1000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  Serial.println("Prueba de la IMU LSM6DS3TR-C");
  if (!iniciarIMU()) {
    Serial.println("La IMU no responde en 0x6B ni en 0x6A. Corre antes PruebaI2C y revisa el cable Qwiic.");
    while (true) delay(1000);
  }
  calibrarGiroscopio();
}

void loop() {
  static unsigned long tMuestra = micros();
  static unsigned long tImpresion = 0;
  static float g[3] = {0, 0, 0}, a[3] = {0, 0, 1};
  static float modulo = 1.0f;

  // Botón BOOT: recalibrar y volver el ángulo a cero
  if (digitalRead(PIN_BOTON) == LOW) {
    delay(30);
    if (digitalRead(PIN_BOTON) == LOW) {
      calibrarGiroscopio();
      tMuestra = micros();
      while (digitalRead(PIN_BOTON) == LOW) delay(10);
    }
  }

  // Lee la IMU cada 2 ms e integra el ángulo
  unsigned long ahora = micros();
  if (ahora - tMuestra >= 2000) {
    float dt = (ahora - tMuestra) * 1e-6f;
    tMuestra = ahora;

    if (leerIMU(g, a)) {
      for (int i = 0; i < 3; i++) g[i] -= sesgo[i];

      float giro = g[EJE_GIRO] * GIRO_SIGNO;
      if (fabsf(giro) < 0.2f) giro = 0;          // zona muerta para que no derive en reposo
      yaw += giro * dt;

      modulo = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
      float pico = fabsf(modulo - 1.0f);
      if (pico > picoImpacto) picoImpacto = pico;
    }
  }

  // Imprime 10 veces por segundo
  if (millis() - tImpresion >= 100) {
    tImpresion = millis();
    Serial.printf("a(g) x=%6.2f y=%6.2f z=%6.2f |a|=%4.2f | g(°/s) x=%7.1f y=%7.1f z=%7.1f | yaw=%7.1f° | pico=%.2f g\n",
                  a[0], a[1], a[2], modulo, g[0], g[1], g[2], yaw, picoImpacto);
  }
}
