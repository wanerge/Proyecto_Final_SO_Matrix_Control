/*
 * ESP32 + FreeRTOS + MAX7219 (4 matrices 8x8 en cascada)
 * Proyecto Final - Sistemas Operativos
 * Universidad de Antioquia
 * 
 * Matriz: 32 ancho x 8 alto (4 matrices horizontales)
 * Conexiones:
 *   GPIO23 -> DIN
 *   GPIO18 -> CLK
 *   GPIO5  -> CS
 */

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <MD_MAX72xx.h>
#include <ArduinoJson.h>

// ========== CONFIGURACIÓN ==========
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW  // Tipo de hardware
#define MAX_DEVICES 4                      // 4 matrices en cascada
#define CLK_PIN   18
#define DATA_PIN  23
#define CS_PIN    5

#define MATRIX_WIDTH  32  // 4 matrices × 8 columnas
#define MATRIX_HEIGHT 8

#define LED_STATUS 2      // LED integrado ESP32

// WiFi
const char* ssid = "Juan 2.4G";           // CAMBIAR
const char* password = "manolo1220";   // CAMBIAR

// ========== OBJETOS GLOBALES ==========
MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
WebSocketsServer webSocket = WebSocketsServer(81);

// FreeRTOS
QueueHandle_t commandQueue;
SemaphoreHandle_t matrixMutex;

// Estado de la matriz
bool matrixState[MATRIX_HEIGHT][MATRIX_WIDTH] = {false};

// ========== ESTRUCTURAS ==========
struct Command {
  char type[20];      // "setPixel", "clear", "animation"
  int x, y;
  bool state;
  char animType[20];  // "blink", "wave", "rain"
};

// ========== PROTOTIPOS ==========
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length);
void taskWebSocket(void *pvParameters);
void taskMatrix(void *pvParameters);
void taskStatusLED(void *pvParameters);
void updateMatrix();
void clearMatrix();
void animationBlink();
void animationWave();
void animationRain();

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32 Matrix Controller ===");
  
  // LED de estado
  pinMode(LED_STATUS, OUTPUT);
  
  // Inicializar MAX7219
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);  // Brillo medio (0-15)
  mx.clear();
  
  // Conectar WiFi
  WiFi.begin(ssid, password);
  Serial.print("Conectando WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Inicializar WebSocket
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  
  // Crear cola y mutex
  commandQueue = xQueueCreate(20, sizeof(Command));
  matrixMutex = xSemaphoreCreateMutex();
  
  if (commandQueue == NULL || matrixMutex == NULL) {
    Serial.println("ERROR: No se pudo crear cola/mutex");
    while(1);
  }
  
  // Crear tareas FreeRTOS
  xTaskCreatePinnedToCore(
    taskWebSocket,
    "WebSocket Task",
    8192,
    NULL,
    2,        // Prioridad alta
    NULL,
    0         // Core 0
  );
  
  xTaskCreatePinnedToCore(
    taskMatrix,
    "Matrix Task",
    4096,
    NULL,
    3,        // Prioridad muy alta (crítico)
    NULL,
    1         // Core 1
  );
  
  xTaskCreatePinnedToCore(
    taskStatusLED,
    "Status LED Task",
    2048,
    NULL,
    1,        // Prioridad baja
    NULL,
    0         // Core 0
  );
  
  Serial.println("Sistema iniciado - Esperando conexiones...");
  
  // Animación de inicio (invertir Y)
  for (int i = 0; i < MATRIX_WIDTH; i++) {
    int invertedY = (MATRIX_HEIGHT - 1) - 4;  // Y=4 invertido
    mx.setPoint(invertedY, i, true);
    delay(20);
  }
  delay(300);
  mx.clear();
}

// ========== LOOP (vacío, FreeRTOS maneja todo) ==========
void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}

// ========== WEBSOCKET EVENT ==========
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.printf("[%u] Desconectado\n", num);
      break;
      
    case WStype_CONNECTED: {
      IPAddress ip = webSocket.remoteIP(num);
      Serial.printf("[%u] Conectado desde %d.%d.%d.%d\n", 
                    num, ip[0], ip[1], ip[2], ip[3]);
      
      // Enviar confirmación
      webSocket.sendTXT(num, "{\"status\":\"connected\"}");
      break;
    }
    
    case WStype_TEXT: {
      Serial.printf("[%u] Recibido: %s\n", num, payload);
      
      // Parsear JSON
      StaticJsonDocument<256> doc;
      DeserializationError error = deserializeJson(doc, payload);
      
      if (error) {
        Serial.print("Error JSON: ");
        Serial.println(error.c_str());
        return;
      }
      
      // Crear comando
      Command cmd;
      strncpy(cmd.type, doc["cmd"] | "unknown", sizeof(cmd.type) - 1);
      
      if (strcmp(cmd.type, "setPixel") == 0) {
        cmd.x = doc["x"];
        cmd.y = doc["y"];
        cmd.state = doc["state"];
        
        // Validar coordenadas
        if (cmd.x >= 0 && cmd.x < MATRIX_WIDTH && 
            cmd.y >= 0 && cmd.y < MATRIX_HEIGHT) {
          xQueueSend(commandQueue, &cmd, 0);
        }
      }
      else if (strcmp(cmd.type, "clear") == 0) {
        xQueueSend(commandQueue, &cmd, 0);
      }
      else if (strcmp(cmd.type, "animation") == 0) {
        strncpy(cmd.animType, doc["animType"] | "blink", sizeof(cmd.animType) - 1);
        xQueueSend(commandQueue, &cmd, 0);
      }
      
      break;
    }
  }
}

// ========== TASK: WebSocket Server ==========
void taskWebSocket(void *pvParameters) {
  Serial.println("Task WebSocket iniciada en Core 0");
  
  while(1) {
    webSocket.loop();
    vTaskDelay(pdMS_TO_TICKS(10));  // 10ms = 100Hz
  }
}

// ========== TASK: Matrix Controller ==========
void taskMatrix(void *pvParameters) {
  Serial.println("Task Matrix iniciada en Core 1");
  Command cmd;
  
  while(1) {
    // Esperar comandos con timeout
    if (xQueueReceive(commandQueue, &cmd, pdMS_TO_TICKS(50)) == pdTRUE) {
      
      if (strcmp(cmd.type, "setPixel") == 0) {
        // Timestamp para medir latencia
        unsigned long t = millis();
        
        if (xSemaphoreTake(matrixMutex, portMAX_DELAY)) {
          matrixState[cmd.y][cmd.x] = cmd.state;
          
          // INVERTIR Y: 0→7, 1→6, 2→5, 3→4, 4→3, 5→2, 6→1, 7→0
          int invertedY = (MATRIX_HEIGHT - 1) - cmd.y;
          mx.setPoint(invertedY, cmd.x, cmd.state);
          
          xSemaphoreGive(matrixMutex);
        }
        
        Serial.printf("Pixel (%d,%d)=%d | Latencia: %lums\n", 
                      cmd.x, cmd.y, cmd.state, millis() - t);
      }
      else if (strcmp(cmd.type, "clear") == 0) {
        if (xSemaphoreTake(matrixMutex, portMAX_DELAY)) {
          clearMatrix();
          xSemaphoreGive(matrixMutex);
        }
        Serial.println("Matriz limpiada");
      }
      else if (strcmp(cmd.type, "animation") == 0) {
        Serial.printf("Animación: %s\n", cmd.animType);
        
        if (strcmp(cmd.animType, "blink") == 0) {
          animationBlink();
        }
        else if (strcmp(cmd.animType, "wave") == 0) {
          animationWave();
        }
        else if (strcmp(cmd.animType, "rain") == 0) {
          animationRain();
        }
      }
    }
    
    vTaskDelay(pdMS_TO_TICKS(5));  // 5ms entre checks
  }
}

// ========== TASK: Status LED ==========
void taskStatusLED(void *pvParameters) {
  Serial.println("Task Status LED iniciada en Core 0");
  
  while(1) {
    if (WiFi.status() == WL_CONNECTED) {
      // Parpadeo lento = WiFi OK
      digitalWrite(LED_STATUS, HIGH);
      vTaskDelay(pdMS_TO_TICKS(900));
      digitalWrite(LED_STATUS, LOW);
      vTaskDelay(pdMS_TO_TICKS(100));
    } else {
      // Parpadeo rápido = WiFi perdido
      digitalWrite(LED_STATUS, HIGH);
      vTaskDelay(pdMS_TO_TICKS(100));
      digitalWrite(LED_STATUS, LOW);
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
}

// ========== FUNCIONES AUXILIARES ==========
void clearMatrix() {
  mx.clear();
  for (int y = 0; y < MATRIX_HEIGHT; y++) {
    for (int x = 0; x < MATRIX_WIDTH; x++) {
      matrixState[y][x] = false;
    }
  }
}

void updateMatrix() {
  for (int y = 0; y < MATRIX_HEIGHT; y++) {
    for (int x = 0; x < MATRIX_WIDTH; x++) {
      // INVERTIR Y para sincronizar con app
      int invertedY = (MATRIX_HEIGHT - 1) - y;
      mx.setPoint(invertedY, x, matrixState[y][x]);
    }
  }
}

// ========== ANIMACIONES ==========
void animationBlink() {
  if (xSemaphoreTake(matrixMutex, portMAX_DELAY)) {
    // Guardar estado actual
    bool tempState[MATRIX_HEIGHT][MATRIX_WIDTH];
    for (int y = 0; y < MATRIX_HEIGHT; y++) {
      for (int x = 0; x < MATRIX_WIDTH; x++) {
        tempState[y][x] = matrixState[y][x];
      }
    }
    
    // Parpadear 3 veces
    for (int i = 0; i < 3; i++) {
      // Apagar todo
      mx.clear();
      vTaskDelay(pdMS_TO_TICKS(300));
      
      // Encender todo
      for (int y = 0; y < MATRIX_HEIGHT; y++) {
        for (int x = 0; x < MATRIX_WIDTH; x++) {
          // INVERTIR Y
          int invertedY = (MATRIX_HEIGHT - 1) - y;
          mx.setPoint(invertedY, x, true);
        }
      }
      vTaskDelay(pdMS_TO_TICKS(300));
    }
    
    // Restaurar estado original
    for (int y = 0; y < MATRIX_HEIGHT; y++) {
      for (int x = 0; x < MATRIX_WIDTH; x++) {
        // INVERTIR Y
        int invertedY = (MATRIX_HEIGHT - 1) - y;
        mx.setPoint(invertedY, x, tempState[y][x]);
      }
    }
    
    xSemaphoreGive(matrixMutex);
    Serial.println("Animación Blink completada");
  }
}

void animationWave() {
  if (xSemaphoreTake(matrixMutex, portMAX_DELAY)) {
    mx.clear();
    for (int x = 0; x < MATRIX_WIDTH; x++) {
      int y = 4 + 3 * sin(x * 0.5);
      if (y >= 0 && y < MATRIX_HEIGHT) {
        // INVERTIR Y
        int invertedY = (MATRIX_HEIGHT - 1) - y;
        mx.setPoint(invertedY, x, true);
      }
      vTaskDelay(pdMS_TO_TICKS(30));
    }
    vTaskDelay(pdMS_TO_TICKS(500));
    updateMatrix();
    xSemaphoreGive(matrixMutex);
  }
}

void animationRain() {
  if (xSemaphoreTake(matrixMutex, portMAX_DELAY)) {
    mx.clear();
    for (int frame = 0; frame < 20; frame++) {
      for (int i = 0; i < 5; i++) {
        int x = random(MATRIX_WIDTH);
        int y = random(MATRIX_HEIGHT);
        // INVERTIR Y
        int invertedY = (MATRIX_HEIGHT - 1) - y;
        mx.setPoint(invertedY, x, true);
      }
      vTaskDelay(pdMS_TO_TICKS(100));
      mx.clear();
    }
    updateMatrix();
    xSemaphoreGive(matrixMutex);
  }
}