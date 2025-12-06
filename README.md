# 📡 ESP32 Matrix Controller - Guía de Instalación

**Proyecto Final - Sistemas Operativos**  
Universidad de Antioquia  
Wanerge Almanza Velasquez

---

## 📋 Índice

1. [Componentes Necesarios](#componentes-necesarios)
2. [Conexiones de Hardware](#conexiones-de-hardware)
3. [Instalación del Firmware ESP32](#instalación-del-firmware-esp32)
4. [Instalación de la App Android](#instalación-de-la-app-android)
5. [Pruebas y Uso](#pruebas-y-uso)
6. [Protocolo de Experimentación](#protocolo-de-experimentación)
7. [Solución de Problemas](#solución-de-problemas)

---

## 🔧 Componentes Necesarios

### Hardware

- ✅ ESP32 Dev Board (30 pines)
- ✅ Módulo MAX7219 con 4 matrices LED 8×8 en cascada (32×8 total)
- ✅ 5 Cables Dupont macho-macho
- ✅ Cable USB para programar ESP32
- ✅ Fuente de alimentación 5V 2A (o USB)
- ⚠️ **Opcional**: Protoboard para conexiones más limpias

### Software

- Arduino IDE 2.x o superior
- Android Studio (para compilar la app)
- Librerías Arduino:
  - `WiFi` (incluida)
  - `WebSocketsServer` por Links2004
  - `MD_MAX72XX` por MajicDesigns
  - `ArduinoJson` por Benoit Blanchon

---

## 🔌 Conexiones de Hardware

### Diagrama de Conexión

```
ESP32 (30 pines)          MAX7219 (4 matrices)
----------------          --------------------
GPIO23 (D23)    -------->  DIN (Data In)
GPIO18 (D18)    -------->  CLK (Clock)
GPIO5  (D5)     -------->  CS  (Chip Select)
5V              -------->  VCC
GND             -------->  GND
```

### Foto de Referencia

```
                 ┌─────────────┐
    ┌────────────┤   ESP32     ├────────────┐
    │            │  30 pines   │            │
    │            └─────────────┘            │
    │                                       │
    │  GPIO23 ──────────┐                  │
    │  GPIO18 ──────┐   │                  │
    │  GPIO5  ───┐  │   │                  │
    │  5V   ───┐ │  │   │                  │
    │  GND ──┐ │ │  │   │                  │
    │        │ │ │  │   │                  │
    │      ┌─┴─┴─┴──┴───┴─┐                │
    │      │ GND VCC CS CLK DIN            │
    │      │                │               │
    │      │  MAX7219 × 4   │               │
    │      │  (32 × 8 LEDs) │               │
    │      └────────────────┘               │
    └──────────────────────────────────────┘
```

### Pasos de Conexión

1. **Apaga el ESP32** (desconecta USB)
2. Conecta los cables en este orden:
   - ⚫ **GND** primero (seguridad)
   - 🔴 **VCC** (5V)
   - 🟡 **CS** → GPIO5
   - 🟢 **CLK** → GPIO18
   - 🔵 **DIN** → GPIO23
3. Verifica que **NO haya cortos** entre VCC y GND
4. Conecta USB al ESP32

---

## 💾 Instalación del Firmware ESP32

### Paso 1: Instalar Arduino IDE

1. Descarga Arduino IDE 2.x desde [arduino.cc](https://www.arduino.cc/en/software)
2. Instala el soporte para ESP32:
   - `File → Preferences`
   - En "Additional Board Manager URLs" agrega:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - `Tools → Board → Boards Manager`
   - Busca "esp32" e instala "esp32 by Espressif Systems"

### Paso 2: Instalar Librerías

En Arduino IDE:

- `Tools → Manage Libraries`
- Instalar las siguientes librerías (buscar por nombre):

| Librería    | Autor           | Versión |
| ----------- | --------------- | ------- |
| WebSockets  | Links2004       | 2.3.6+  |
| MD_MAX72XX  | MajicDesigns    | 3.3.0+  |
| ArduinoJson | Benoit Blanchon | 6.21.0+ |

### Paso 3: Configurar el Código

1. Abre `ESP32_FreeRTOS_Matrix.ino`
2. **IMPORTANTE**: Edita estas líneas (líneas 28-29):

```cpp
const char* ssid = "TU_WIFI";           // ← Cambiar por tu red WiFi
const char* password = "TU_PASSWORD";   // ← Cambiar por tu contraseña
```

3. Verificar pines (líneas 18-20):

```cpp
#define CLK_PIN   18  // ← Confirmar que coinciden con tu conexión
#define DATA_PIN  23
#define CS_PIN    5
```

### Paso 4: Subir el Firmware

1. Conecta el ESP32 por USB
2. En Arduino IDE:
   - `Tools → Board → ESP32 Arduino → ESP32 Dev Module`
   - `Tools → Port → COMx` (Windows) o `/dev/ttyUSB0` (Linux/Mac)
   - `Tools → Upload Speed → 115200`
3. Presiona el botón **Upload** (→)
4. Espera a que diga "Done uploading"

### Paso 5: Verificar Funcionamiento

1. Abre el **Serial Monitor** (`Tools → Serial Monitor`)
2. Configura baud rate a **115200**
3. Presiona el botón **RESET** en el ESP32
4. Debes ver:

```
=== ESP32 Matrix Controller ===
Conectando WiFi.....
WiFi conectado!
IP: 192.168.1.XXX  ← ¡ANOTA ESTA IP!
Sistema iniciado - Esperando conexiones...
```

5. **¡COPIA la IP mostrada!** La necesitarás para la app.

---

## 📱 Instalación de la App Android

### Método 1: Compilar desde Android Studio (Recomendado)

1. Instala [Android Studio](https://developer.android.com/studio)
2. Crea un nuevo proyecto:

   - **Empty Activity**
   - Nombre: `MatrixControl`
   - Package: `com.udea.matrixcontrol`
   - Lenguaje: **Kotlin**
   - Minimum SDK: **API 23**

3. Agrega la dependencia de OkHttp en `build.gradle (Module: app)`:

```gradle
dependencies {
    implementation 'com.squareup.okhttp3:okhttp:4.11.0'
    implementation 'androidx.cardview:cardview:1.0.0'
    // ... otras dependencias
}
```

4. Agrega permisos en `AndroidManifest.xml`:

```xml
<uses-permission android:name="android.permission.INTERNET" />
<uses-permission android:name="android.permission.ACCESS_NETWORK_STATE" />
```

5. Reemplaza los archivos:

   - `MainActivity.kt` → con el código proporcionado
   - `activity_main.xml` → con el layout proporcionado

6. Conecta tu teléfono Android:

   - Habilita **Opciones de Desarrollador**
   - Habilita **Depuración USB**
   - Conecta por USB

7. Click en **Run** (▶️) en Android Studio

### Método 2: APK Pre-compilado

_(Si tienes el APK)_

1. Transfiere `MatrixControl.apk` a tu teléfono
2. Habilita "Instalar desde fuentes desconocidas"
3. Instala el APK

---

## 🎮 Pruebas y Uso

### Primera Conexión

1. **Asegúrate** de que ESP32 y teléfono estén en la **misma red WiFi**
2. Abre la app **Matrix Control**
3. Ingresa la IP del ESP32 (ej: `192.168.1.100`)
4. Presiona **Conectar**
5. Debe decir "Conectado ✓" en verde

### Funciones Disponibles

| Función             | Cómo Usar                            |
| ------------------- | ------------------------------------ |
| **Dibujar pixel**   | Toca un LED en la cuadrícula         |
| **Dibujo continuo** | Mantén presionado y arrastra         |
| **Borrar**          | Presiona LED encendido para apagarlo |
| **Limpiar todo**    | Botón "🗑️ Limpiar Matriz"            |
| **Parpadeo**        | Botón "✨ Parpadeo"                  |
| **Ola**             | Botón "🌊 Ola"                       |
| **Lluvia**          | Botón "☔ Lluvia"                    |

### Pruebas Básicas

#### Test 1: Pixel Individual

1. Toca un LED en la app
2. Verifica que se encienda **inmediatamente** en la matriz física
3. Toca de nuevo para apagar

#### Test 2: Dibujo Continuo

1. Mantén presionado en la esquina superior izquierda
2. Arrastra hacia la derecha
3. Debe dibujar una línea

#### Test 3: Animaciones

1. Presiona "✨ Parpadeo"
2. La matriz debe parpadear 3 veces
3. Prueba las otras animaciones

---

## 🧪 Protocolo de Experimentación

### Objetivo

Medir latencia, estabilidad y rendimiento del sistema bajo diferentes cargas.

### Métricas a Recolectar

| Métrica               | Unidad       | Objetivo |
| --------------------- | ------------ | -------- |
| Latencia media        | ms           | < 100 ms |
| Latencia percentil 95 | ms           | < 150 ms |
| Tasa de éxito         | %            | > 99%    |
| Pérdida de paquetes   | paquetes/min | < 5      |
| Memoria libre (heap)  | KB           | > 100 KB |

### Experimento 1: Latencia de Actualización

**Procedimiento:**

1. Abrir Serial Monitor del ESP32
2. En la app, presionar 30 veces diferentes LEDs
3. Registrar timestamps en ambos lados:
   - App: `timestamp` en JSON
   - ESP32: Log "Latencia: Xms"
4. Calcular estadísticas

**Código para análisis (Python):**

```python
import numpy as np

latencias = [45, 52, 48, 61, 55, ...]  # Datos del serial monitor

print(f"Media: {np.mean(latencias):.2f} ms")
print(f"Mediana: {np.median(latencias):.2f} ms")
print(f"Percentil 95: {np.percentile(latencias, 95):.2f} ms")
print(f"Desv. Est: {np.std(latencias):.2f} ms")
```

### Experimento 2: Prueba de Estrés

**Procedimiento:**

1. Dibujar patrones complejos durante 2 minutos
2. Monitorear memoria libre en Serial Monitor
3. Contar errores/desconexiones
4. Verificar sincronización app-matriz

**Comandos para monitoreo:**

```cpp
// Ya incluido en el firmware (línea 174):
Serial.printf("Heap libre: %d KB\n", ESP.getFreeHeap() / 1024);
```

### Experimento 3: Resiliencia

**Procedimiento:**

1. Conectar normalmente
2. Apagar WiFi del ESP32 por 10 segundos
3. Encender WiFi
4. Verificar reconexión automática
5. Probar que la matriz responde

---

## 🐛 Solución de Problemas

### El ESP32 no se conecta a WiFi

**Síntomas:** En Serial Monitor sale "Conectando WiFi....." sin parar

**Soluciones:**

1. Verifica que `ssid` y `password` sean correctos
2. Asegúrate de que la red sea de 2.4 GHz (ESP32 NO soporta 5 GHz)
3. Acércate más al router
4. Prueba con un hotspot móvil

### La matriz no enciende

**Síntomas:** LEDs permanecen apagados

**Soluciones:**

1. Verifica las conexiones:
   ```
   Multímetro: VCC debe tener ~5V
   ```
2. Cambia `HARDWARE_TYPE` en línea 17:

   ```cpp
   #define HARDWARE_TYPE MD_MAX72XX::PAROLA_HW  // Prueba otros tipos
   ```

   Tipos disponibles: `FC16_HW`, `PAROLA_HW`, `GENERIC_HW`, `ICSTATION_HW`

3. Prueba el ejemplo básico de la librería:
   - `File → Examples → MD_MAX72XX → MD_Test`

### Los LEDs se encienden al revés

**Síntomas:** Tocas arriba pero se enciende abajo

**Solución:** Modifica la función `setPoint` en línea 174:

```cpp
// Invertir Y
mx.setPoint(MATRIX_HEIGHT - 1 - cmd.y, cmd.x, cmd.state);
```

### La app no se conecta

**Síntomas:** "Error: Connection refused"

**Soluciones:**

1. Verifica que ESP32 y teléfono estén en la misma red
2. Ping desde la PC:
   ```bash
   ping 192.168.1.XXX
   ```
3. Verifica que el puerto 81 esté abierto
4. Desactiva firewall temporalmente

### Latencia muy alta (> 200ms)

**Causas posibles:**

1. Red WiFi congestionada
2. Distancia al router
3. Interferencias

**Soluciones:**

1. Acércate al router
2. Usa canal WiFi menos congestionado
3. Reduce prioridad de otras tareas FreeRTOS

---

## 🎓 Recursos Adicionales

### Documentación Oficial

- [ESP32 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf)
- [MAX7219 Datasheet](https://datasheets.maximintegrated.com/en/ds/MAX7219-MAX7221.pdf)
- [FreeRTOS Documentation](https://www.freertos.org/Documentation/RTOS_book.html)
- [RFC 6455 - WebSocket](https://datatracker.ietf.org/doc/html/rfc6455)

### Librerías Utilizadas

- [MD_MAX72XX](https://github.com/MajicDesigns/MD_MAX72XX)
- [WebSockets](https://github.com/Links2004/arduinoWebSockets)
- [ArduinoJson](https://arduinojson.org/)
- [OkHttp](https://square.github.io/okhttp/)

---

## 📧 Contacto y Soporte

**Autor:** Wanerge Almanza Velasquez  
**Curso:** Sistemas Operativos y Laboratorio  
**Universidad:** Universidad de Antioquia

Para dudas o problemas, revisa el código comentado o consulta los ejemplos de las librerías.
