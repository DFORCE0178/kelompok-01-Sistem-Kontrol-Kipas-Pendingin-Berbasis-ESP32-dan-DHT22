
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

// PIN COMPONENT
#define DHT_PIN 15
#define DHT_TYPE DHT22

#define RELAY_PIN 26
#define BUZZER_PIN 27
#define LED_PIN 4

// BATAS SUHU
#define SUHU_ON 30.0
#define SUHU_OFF 28.0

#define RELAY_ACTIVE_LOW false

DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// STRUKTUR DATA SENSOR
struct DataSensor {
  float suhu;
  float kelembapan;
  bool valid;
};

// STATUS SMARTFAN
struct StatusFan {
  float suhu;
  float kelembapan;
  bool kipasAktif;
  bool sensorValid;
};

// FREERTOS OBJECT
QueueHandle_t antrianSensor;
SemaphoreHandle_t mutexStatus;

StatusFan statusFan = {0, 0, false, false};

// TASK SENSOR
void TaskSensor(void *parameter) {
  DataSensor data;

  while (true) {
    data.suhu = dht.readTemperature();
    data.kelembapan = dht.readHumidity();

    data.valid = !isnan(data.suhu) &&
                 !isnan(data.kelembapan);

    xQueueOverwrite(antrianSensor, &data);

    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

// TASK KONTROL KIPAS DAN BUZZER
void TaskKontrol(void *parameter) {
  DataSensor data;

  bool kipasAktif = false;
  bool alarmSudahBunyi = false;

  while (true) {

    if (xQueueReceive(antrianSensor, &data, portMAX_DELAY) == pdTRUE) {

      if (!data.valid) {
        kipasAktif = false;
        alarmSudahBunyi = false;

        digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW);
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN);

        Serial.println("Sensor DHT22 Error!");
      }

      else {

        // KIPAS MENYALA
        if (!kipasAktif && data.suhu >= SUHU_ON) {
          kipasAktif = true;

          digitalWrite(
            RELAY_PIN,
            RELAY_ACTIVE_LOW ? LOW : HIGH
          );

          digitalWrite(LED_PIN, HIGH);

          // BUZZER BERBUNYI SATU KALI
          if (!alarmSudahBunyi) {
            tone(BUZZER_PIN, 2000, 500);
            alarmSudahBunyi = true;
          }
        }

        // KIPAS MATI
        else if (kipasAktif && data.suhu <= SUHU_OFF) {
          kipasAktif = false;

          digitalWrite(
            RELAY_PIN,
            RELAY_ACTIVE_LOW ? HIGH : LOW
          );

          digitalWrite(LED_PIN, LOW);

          noTone(BUZZER_PIN);

          // RESET ALARM
          alarmSudahBunyi = false;
        }

        Serial.printf(
          "Suhu: %.1f C | Kelembapan: %.0f %% | Kipas: %s\n",
          data.suhu,
          data.kelembapan,
          kipasAktif ? "ON" : "OFF"
        );
      }

      // MEMPERBARUI STATUS BERSAMA
      if (xSemaphoreTake(mutexStatus, portMAX_DELAY) == pdTRUE) {

        statusFan.suhu = data.suhu;
        statusFan.kelembapan = data.kelembapan;
        statusFan.kipasAktif = kipasAktif;
        statusFan.sensorValid = data.valid;

        xSemaphoreGive(mutexStatus);
      }
    }
  }
}

// TASK LCD
void TaskLCD(void *parameter) {
  StatusFan dataLCD;

  while (true) {

    if (xSemaphoreTake(mutexStatus, portMAX_DELAY) == pdTRUE) {
      dataLCD = statusFan;

      xSemaphoreGive(mutexStatus);
    }

    lcd.setCursor(0, 0);

    if (dataLCD.sensorValid) {
      lcd.print("T:");
      lcd.print(dataLCD.suhu, 1);
      lcd.print("C H:");
      lcd.print(dataLCD.kelembapan, 0);
      lcd.print("%   ");

      lcd.setCursor(0, 1);

      if (dataLCD.kipasAktif) {
        lcd.print("KIPAS: ON  PANAS");
      } else {
        lcd.print("KIPAS: OFF  OK  ");
      }
    }

    else {
      lcd.print("Sensor Error!   ");
      lcd.setCursor(0, 1);
      lcd.print("Cek DHT22       ");
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void setup() {
  Serial.begin(115200);

  // INISIALISASI PIN
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  digitalWrite(
    RELAY_PIN,
    RELAY_ACTIVE_LOW ? HIGH : LOW
  );

  digitalWrite(LED_PIN, LOW);
  noTone(BUZZER_PIN);

  // INISIALISASI SENSOR DAN LCD
  dht.begin();

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("SmartFan");
  lcd.setCursor(0, 1);
  lcd.print("FreeRTOS Start");

  delay(2000);
  lcd.clear();

  // MEMBUAT QUEUE DAN MUTEX
  antrianSensor = xQueueCreate(1, sizeof(DataSensor));
  mutexStatus = xSemaphoreCreateMutex();

  if (antrianSensor == NULL || mutexStatus == NULL) {
    Serial.println("Gagal membuat Queue/Mutex!");
    while (true) {
      delay(1000);
    }
  }

  // MEMBUAT TASK FREERTOS
  xTaskCreatePinnedToCore(
    TaskSensor,
    "TaskSensor",
    4096,
    NULL,
    2,
    NULL,
    1
  );

  xTaskCreatePinnedToCore(
    TaskKontrol,
    "TaskKontrol",
    4096,
    NULL,
    2,
    NULL,
    1
  );

  xTaskCreatePinnedToCore(
    TaskLCD,
    "TaskLCD",
    4096,
    NULL,
    1,
    NULL,
    1
  );

  Serial.println("SmartFan FreeRTOS Aktif");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
