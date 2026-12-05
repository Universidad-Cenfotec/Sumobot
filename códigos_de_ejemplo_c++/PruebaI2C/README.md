# 🔎 PruebaI2C (ESP32): Escáner de dispositivos I2C

**Universidad CENFOTEC**

Este programa sirve para **comprobar que los sensores I2C del Sumobot responden**.
Recorre todas las direcciones del bus, imprime en el **Monitor Serial** las que contestan y verifica si la **IMU (acelerómetro y giroscopio)** está donde se espera.

Es la primera prueba que conviene hacer antes de programar cualquier cosa que use el giroscopio, por ejemplo para avanzar en línea recta.

---

## 🧠 ¿Qué hace este código?

El programa repite un ciclo cada 3 segundos:

1. Inicia el bus I2C en los pines del IdeaBoard
2. Envía una llamada a cada dirección, de `0x01` a `0x7E`
3. Imprime las direcciones que responden
4. Si responde `0x6B` o `0x6A`, lee el registro `WHO_AM_I` para confirmar que es el LSM6DS3TR-C
5. Muestra cuántos dispositivos encontró

---

## 📚 Librerías utilizadas

Solo usa lo que ya viene con el framework de Arduino para ESP32:

```cpp
#include <Wire.h>
```

No hace falta instalar nada.

---

## 🎯 Concepto clave: direcciones I2C

En un bus I2C cada dispositivo tiene una **dirección** de 7 bits. El maestro (el ESP32) llama a una dirección y, si alguien está ahí, ese dispositivo contesta.

| Pin del IdeaBoard | Función |
|-----|-------------|
| IO21 | SDA (datos) |
| IO22 | SCL (reloj) |

La IMU del Sumobot es un **LSM6DS3TR-C**. El repo la usa en la dirección `0x6B` (ver `code_acc.py`). Ese chip puede responder también en `0x6A`, según cómo esté conectado uno de sus pines.

El registro `WHO_AM_I` (`0x0F`) devuelve un número fijo que identifica al chip. Si lees `0x6A`, es un LSM6DS3TR-C.

💡 No confundas la **dirección** `0x6A` con el **valor** `0x6A` que devuelve `WHO_AM_I`. Son dos cosas distintas que coinciden en número.

---

## 📟 Salida esperada

Con la IMU conectada:

```text
Escáner I2C del IdeaBoard
SDA = IO21, SCL = IO22

Buscando dispositivos...
  Dispositivo en 0x6B  <- posible IMU, WHO_AM_I = 0x6A (LSM6DS3TR-C confirmado)
Total: 1
```

Sin nada conectado:

```text
Buscando dispositivos...
  No respondió nada. Revisa el cable Qwiic y que el IdeaBoard tenga energía.
```

---

## 🧪 Cómo usar el programa (Arduino IDE)

1. Instala **Arduino IDE**
2. Conecta el ESP32 por USB
3. Abre `PruebaI2C.ino`
4. Selecciona:
   - **Tools → Board → ESP32**
   - **Tools → Port → tu puerto**
5. Presiona **Upload**

### Para ver los datos:
- Abre **Serial Monitor**
- Baud rate: **115200**

---

## ❗ Errores comunes

### No aparece ningún dispositivo
- Revisa que el cable **Qwiic** esté bien insertado en los dos extremos
- Comprueba que el Sumobot tenga energía (USB o baterías)
- Prueba con otro cable Qwiic si tienes uno

### Aparece una dirección distinta a 0x6B
- Si ves `0x6A`, la IMU está en su dirección alterna. Anótalo, porque los programas que usen la IMU deben apuntar a esa dirección
- Si ves otra, revisa si hay algún otro sensor conectado al mismo bus

### Aparece la dirección pero WHO_AM_I no coincide
- Puede ser otro chip en esa dirección, o una variante de la IMU (el LSM6DS3 sin "TR-C" devuelve `0x69`)

### No se ve nada en el Monitor Serial
- Usa **115200 baud**
- Presiona el botón de reset del IdeaBoard después de abrir el monitor

---

## 🌟 Ideas de mejora

- Usar el **NeoPixel** para indicar si la IMU respondió (verde) o no (rojo)
- Reconocer por nombre otros sensores comunes según su dirección
- Detenerse al encontrar la IMU y escribir un mensaje final
- Probar con un segundo sensor I2C conectado en cadena por Qwiic
