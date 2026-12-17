# Actions_in_Cpp — Wemos D1 mini HC-SR04 Prometheus Exporter

Prometheus-експортер відстані на базі **Wemos D1 mini (ESP8266)** та ультразвукового датчика **HC-SR04** із згладжуванням вимірювань за допомогою фільтра експоненційного ковзного середнього (**EMA**), ізольованими нативними юніт-тестами та CI/CD-пайплайном у **GitHub Actions**.

## Основні можливості

- Зчитування відстані з датчика HC-SR04 через `TRIG`/`ECHO` з таймаутом ехо-сигналу (`30000` мкс, ~5 м).
- Згладжування показників за допомогою фільтра EMA (`alpha = 0.25`).
- Вбудований HTTP-сервер на порту `80` з ендпоінтами:
  - `/` — базова інформаційна сторінка;
  - `/metrics` — метрики у форматі Prometheus (`distance_cm{place="livingroom"}`).
- Моніторинг і правила алертів у Prometheus (`WemosHcSr04TargetDown`, `WemosHcSr04CloseObject`).
- Розділені середовища PlatformIO:
  - `d1_mini` — збірка та прошивка під ESP8266;
  - `native` — запуск юніт-тестів (`test_ema`) без апаратних залежностей.
- Автоматична перевірка збірки та тестів у GitHub Actions (`ubuntu-latest`).

## Схема підключення (HC-SR04 → Wemos D1 mini)

| HC-SR04 | Wemos D1 mini | Примітка |
| :--- | :--- | :--- |
| VCC | 5V | Живлення датчика |
| GND | GND | Спільна земля |
| TRIG | `D5` | Керуючий імпульс |
| ECHO | `D6` | **Обов'язково через дільник напруги 5V → 3.3V** |

## Структура проєкту

```text
Actions_in_Cpp/
├── .github/workflows/
│   └── platformio.yml     # CI-пайплайн (збірка d1_mini + тести native)
├── include/
│   └── ema_filter.h       # Платформонезалежна логіка EMA-фільтра
├── src/
│   └── main.cpp           # Прошивка ESP8266 (Wi-Fi, HC-SR04, HTTP /metrics)
├── test/
│   └── test_ema/
│       └── test_ema.cpp   # Нативні юніт-тести Unity для EMA-фільтра
├── alerts.yml             # Правила алертів Prometheus
├── prometheus.yml         # Конфігурація збору метрик Prometheus
└── platformio.ini         # Конфігурація середовищ d1_mini та native
