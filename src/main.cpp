#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer_Generic.h>
#include <Wire.h>
#include <QMC5883LCompass.h>

const char* ssid = "TU_SSID";
const char* password = "TU_PASSWORD";

WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);  // Puerto WebSocket

QMC5883LCompass compass;

// Página HTML que se servirá
const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>QMC5883L Compass</title>
  <style>
    body { background: #111; color: #0f0; font-family: monospace; text-align: center; padding: 20px; }
    h1 { color: #0ff; }
  </style>
</head>
<body>
  <h1>QMC5883L Compass</h1>
  <p id="data">Esperando datos...</p>
  <script>
    const ws = new WebSocket(`ws://${location.hostname}:81`);
    ws.onmessage = (event) => {
      const data = JSON.parse(event.data);
      document.getElementById("data").innerText =
        `X: ${data.x}, Y: ${data.y}, Z: ${data.z}, Brújula: ${data.azimuth}°`;
    };
  </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);

  // Inicializa I2C y brújula
  Wire.begin(8, 9);  // Pines I2C para ESP32-C3
  compass.init();
  compass.calibrate();
  Serial.println("✅ QMC5883L inicializado.");

  // Conexión WiFi
  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n📶 Conectado a WiFi. IP: " + WiFi.localIP().toString());

  // Servidor Web para página HTML
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", htmlPage);
  });
  server.begin();

  // Servidor WebSocket
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
}

void loop() {
  compass.read();

  int x = compass.getX();
  int y = compass.getY();
  int z = compass.getZ();
  int azimuth = compass.getAzimuth();

  // Enviar por WebSocket en JSON
  String data = "{\"x\":" + String(x) + ",\"y\":" + String(y) + ",\"z\":" + String(z) + ",\"azimuth\":" + String(azimuth) + "}";
  webSocket.broadcastTXT(data);

  server.handleClient();
  webSocket.loop();

  delay(200);  // Ajustable
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_CONNECTED) {
    IPAddress ip = webSocket.remoteIP(num);
    Serial.printf("💻 Cliente conectado: %s\n", ip.toString().c_str());
  } else if (type == WStype_DISCONNECTED) {
    Serial.printf("❌ Cliente desconectado: %u\n", num);
  }
}
