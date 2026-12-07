# 🧭 PruebaIMU (ESP32): Giro, aceleración y golpes con el LSM6DS3TR-C

**Universidad CENFOTEC**

Este programa sirve para **probar la IMU del Sumobot**, el chip que combina un **acelerómetro** y un **giroscopio**.
Lee sus datos, calcula **cuántos grados ha girado el robot** y registra el **pico de un golpe**, todo en el **Monitor Serial**.

Con esos tres datos puedes comprobar que el robot sabe hacia dónde apunta, que el signo del giro es el correcto y qué valor usar para detectar un choque con el oponente.

---

## 🧠 ¿Qué hace este código?

1. Busca la IMU en la dirección `0x6B` (y en `0x6A` si no responde)
2. La configura a 833 Hz, con el giroscopio a ±1000 °/s y el acelerómetro a ±8 g
3. Con el robot quieto, mide el **sesgo** del giroscopio (promedio de 400 lecturas)
4. Lee los tres ejes cada 2 ms
5. Resta el sesgo y suma el giro para obtener el **ángulo** (`yaw`)
6. Guarda el mayor golpe registrado (`pico`)
7. Imprime todo 10 veces por segundo
8. Con el botón **BOOT** repite la calibración y pone el ángulo en cero

---

## 📚 Librerías utilizadas

Solo usa lo que ya viene con el framework de Arduino para ESP32:

```cpp
#include <Arduino.h>
#include <Wire.h>
```

No hace falta instalar nada.

---

## 🎯 Conceptos clave

### Giroscopio: velocidad de giro, sesgo y ángulo

El giroscopio no entrega un ángulo. Entrega la **velocidad de giro** en grados por segundo (°/s). Para obtener el ángulo, el programa va sumando esa velocidad multiplicada por el tiempo que pasó entre lecturas:

```cpp
yaw += giro * dt;
```

Con el robot quieto el giroscopio no da exactamente cero, tiene un pequeño **sesgo**. Si no se resta, el ángulo se va corriendo solo. Por eso el programa lo mide al iniciar y lo descuenta.

Aun así el ángulo **deriva un poco con el tiempo**. Para un combate de 90 segundos suele alcanzar, pero no sirve como brújula de largo plazo.

### Acelerómetro: gravedad y golpes

En reposo, el acelerómetro mide la gravedad. El módulo `|a|` debe dar cerca de **1.00 g** sin importar cómo esté inclinado el robot.

Un choque produce un pico por encima de ese 1 g. El programa guarda el mayor valor de `|a| - 1` en `pico`. Ese número te ayuda a elegir `UMBRAL_IMPACTO` en `sumobot_avanzado.ino`.

### Eje y signo

El giro del robot sobre el piso corresponde a un solo eje del chip, el que apunta hacia arriba. Depende de cómo esté montada la IMU en el chasis.

| Constante | Qué controla |
|-----------|--------------|
| `EJE_GIRO` | Qué eje se usa para el ángulo (0 = X, 1 = Y, 2 = Z) |
| `GIRO_SIGNO` | Signo del giro. Debe dar **positivo al girar a la izquierda** |

---

## 📟 Salida esperada

```text
Prueba de la IMU LSM6DS3TR-C
IMU en 0x6B, WHO_AM_I = 0x6A

Calibrando el giroscopio. No muevas el robot...
Sesgo medido: gx=0.35  gy=-0.12  gz=0.08 (°/s)
Listo. Presiona BOOT para calibrar de nuevo y poner el ángulo en cero.

a(g) x=  0.01 y= -0.02 z=  1.00 |a|=1.00 | g(°/s) x=    0.0 y=    0.0 z=    0.0 | yaw=    0.0° | pico=0.01 g
```

Los números son un ejemplo. Los tuyos serán distintos.

---

## 🧪 Cómo usar el programa (Arduino IDE)

1. Instala **Arduino IDE**
2. Conecta el ESP32 por USB
3. Abre `PruebaIMU.ino`
4. Selecciona:
   - **Tools → Board → ESP32**
   - **Tools → Port → tu puerto**
5. Presiona **Upload**
6. Abre **Serial Monitor** a **115200 baud**
7. Deja el robot **quieto sobre una superficie plana** mientras calibra

### Qué comprobar:

| Prueba | Qué debes ver |
|--------|---------------|
| Robot quieto | `g` cerca de 0, el módulo de la aceleración cerca de 1.00 y `yaw` casi sin cambiar |
| Girar el robot a mano **a la izquierda** sobre la mesa | El eje de giro marca un valor **positivo** y `yaw` **sube** |
| Girar el robot 90° a mano | `yaw` cerca de 90 |
| Dar un golpe suave al robot | `pico` sube |
| Presionar BOOT | Recalibra y `yaw` vuelve a 0 |

---

## ❗ Errores comunes

### La IMU no responde
- Corre primero `PruebaI2C` para ver si el chip aparece en el bus
- Revisa el cable **Qwiic**

### El `yaw` baja al girar a la izquierda
- Cambia `GIRO_SIGNO` a `-1`
- Haz el mismo cambio en `sumobot_avanzado.ino`

### Al girar sobre la mesa no se mueve el eje que esperas
- Mira cuál de `x`, `y` o `z` cambia mucho en `g(°/s)` y pon ese número en `EJE_GIRO`
- Si no es el eje Z, en `sumobot_avanzado.ino` también hay que cambiarlo, porque ahí está fijo en Z

### El `yaw` cambia con el robot quieto
- Se movió el robot durante la calibración. Presiona BOOT y no lo toques
- Una deriva de unos pocos grados por minuto es normal

### `|a|` no da cerca de 1.00 en reposo
- Revisa la escala configurada en `CTRL1_XL`
- Prueba otra posición del robot para descartar un sensor mal conectado

---

## 🌟 Ideas de mejora

- Avanzar en línea recta corrigiendo el rumbo con el ángulo de la IMU
- Usar el **NeoPixel** para mostrar la dirección del giro
- Mejorar la estimación del ángulo combinando giroscopio y acelerómetro
- Detectar que el robot fue levantado o volcado con el acelerómetro
