#if defined(ESP8266)
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#endif

#include "ema_filter.h"

// Налаштування Wi-Fi
const char *ssid = "";
const char *password = "";

// Піни HC-SR04 (ECHO підключати через дільник напруги 5V -> 3.3V!)
constexpr uint8_t TRIG_PIN = D5;
constexpr uint8_t ECHO_PIN = D6;

// Параметри фільтра EMA та вимірювань
constexpr float EMA_ALPHA = 0.25f;
constexpr unsigned long MEASURE_INTERVAL_MS = 200;
constexpr unsigned long ECHO_TIMEOUT_US = 30000; // ~5 м максимум
constexpr unsigned long WIFI_TIMEOUT_MS = 20000;

enum WifiState
{
  WIFI_CONNECTING,
  WIFI_CONNECTED_STATE
};

WifiState wifi_state = WIFI_CONNECTING;
unsigned long wifi_start_time = 0;
unsigned long last_measure_time = 0;

bool server_started = false;
EmaFilter ema_filter;

ESP8266WebServer server(80);

void printWiFiDiagnostics()
{
  Serial.print("IP: ");
  Serial.print(WiFi.localIP());
  Serial.print(" | RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.print(" dBm | Channel: ");
  Serial.println(WiFi.channel());
}

void startHttpServerOnce()
{
  if (server_started)
  {
    return;
  }

  server.on("/", []()
            { server.send(200, "text/plain; charset=utf-8", "ESP8266 HC-SR04 Prometheus Exporter. Use /metrics"); });

  server.on("/metrics", []()
            {
    String body;
    body.reserve(160);
    body += "# HELP distance_cm Smoothed measured distance in centimeters\n";
    body += "# TYPE distance_cm gauge\n";
    body += "distance_cm{place=\"livingroom\"} ";
    body += String(ema_filter.value, 2);
    body += "\n";

    server.send(200, "text/plain; version=0.0.4; charset=utf-8", body); });

  server.onNotFound([]()
                    { server.send(404, "text/plain; charset=utf-8", "Not Found"); });

  server.begin();
  server_started = true;
  Serial.println("HTTP server started on port 80");
}

float readDistanceCm()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration_us = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (duration_us == 0)
  {
    return -1.0f;
  }

  // Швидкість звуку ~0.0343 см/мкс, ділимо на 2 (туди і назад)
  return (duration_us * 0.0343f) * 0.5f;
}

void updateSensorEma(unsigned long now_ms)
{
  if (now_ms - last_measure_time < MEASURE_INTERVAL_MS)
  {
    return;
  }
  last_measure_time = now_ms;

  float raw_cm = readDistanceCm();
  if (raw_cm <= 0.0f)
  {
    return;
  }

  ema_filter.update(raw_cm);
}

void updateWifiStateMachine(unsigned long now_ms)
{
  switch (wifi_state)
  {
  case WIFI_CONNECTING:
    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.println("WiFi connected!");
      printWiFiDiagnostics();
      startHttpServerOnce();
      wifi_state = WIFI_CONNECTED_STATE;
    }
    else if (now_ms - wifi_start_time >= WIFI_TIMEOUT_MS)
    {
      Serial.println("WiFi connection timeout, retrying...");
      WiFi.disconnect();
      WiFi.begin(ssid, password);
      wifi_start_time = now_ms;
    }
    else
    {
      yield();
    }
    break;

  case WIFI_CONNECTED_STATE:
    if (WiFi.status() != WL_CONNECTED)
    {
      Serial.println("WiFi lost, reconnecting...");
      WiFi.reconnect();
      wifi_state = WIFI_CONNECTING;
      wifi_start_time = now_ms;
    }
    break;
  }
}

void setup()
{
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  ema_filter.alpha = EMA_ALPHA;

  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.begin(ssid, password);
  wifi_start_time = millis();

  Serial.println("Connecting to WiFi...");
}

void loop()
{
  unsigned long now_ms = millis();

  updateWifiStateMachine(now_ms);
  updateSensorEma(now_ms);

  if (server_started)
  {
    server.handleClient();
  }
}
