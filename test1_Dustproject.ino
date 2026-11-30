// ===================== กำหนดขาที่นี่ =====================
#define PIN_PM25   26
#define PIN_PM10   25
#define PIN_LED    27
// =========================================================

#define LPO_THRESHOLD    2.0    // ฝุ่นเกินค่านี้ = LED ดับ
#define HYSTERESIS       0.3
#define SAMPLE_TIME_MS   30000
#define WARMUP_TIME_MS   60000

unsigned long lowPulseTime25 = 0;
unsigned long lowPulseTime10 = 0;
unsigned long startTime;
bool dustHigh = false;          // true = ฝุ่นเกินเกณฑ์

float calcConcentration(float ratio) {
  return 1.1 * pow(ratio, 3) - 3.8 * pow(ratio, 2) + 520 * ratio + 0.62;
}

float pcsToUgm3(float pcs) {
  const double density = 1.65 * pow(10, 12);
  const double radius  = 0.44 * pow(10, -6);
  const double volume  = (4.0 / 3.0) * PI * pow(radius, 3);
  const double mass    = density * volume;
  const double K       = 3531.5;
  return pcs * K * mass;
}

String airQualityLevel(float ugm3) {
  if (ugm3 <= 15)        return "ดีมาก";
  else if (ugm3 <= 25)   return "ดี";
  else if (ugm3 <= 37.5) return "ปานกลาง";
  else if (ugm3 <= 75)   return "เริ่มมีผลต่อสุขภาพ";
  else                   return "มีผลต่อสุขภาพ";
}

// ปกติ LED ติด / ฝุ่นเกิน LED ดับ
void updateLed() {
  digitalWrite(PIN_LED, dustHigh ? LOW : HIGH);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(PIN_PM25, INPUT);
  pinMode(PIN_PM10, INPUT);
  pinMode(PIN_LED, OUTPUT);
  updateLed();                  // เริ่มต้น LED ติด

  Serial.println("=== ESP32 + DSM501A Dust Sensor + LED ===");
  Serial.println("กำลังอุ่นเครื่อง sensor...");
  for (int i = WARMUP_TIME_MS / 1000; i > 0; i--) {
    Serial.printf("เหลืออีก %d วินาที\n", i);
    delay(1000);
  }

  Serial.println("พร้อมวัดค่า!\n");
  startTime = millis();
}

void loop() {
  lowPulseTime25 += pulseIn(PIN_PM25, LOW, 20000);
  lowPulseTime10 += pulseIn(PIN_PM10, LOW, 20000);

  if ((millis() - startTime) >= SAMPLE_TIME_MS) {
    float sampleUs = SAMPLE_TIME_MS * 1000.0;

    float ratio25 = (lowPulseTime25 / sampleUs) * 100.0;
    float ratio10 = (lowPulseTime10 / sampleUs) * 100.0;

    float conc25 = calcConcentration(ratio25);
    float conc10 = calcConcentration(ratio10);
    float ug25 = pcsToUgm3(conc25);
    float ug10 = pcsToUgm3(conc10);

    if (!dustHigh && ratio25 > LPO_THRESHOLD) {
      dustHigh = true;                          // ฝุ่นเกิน -> LED ดับ
    } else if (dustHigh && ratio25 < (LPO_THRESHOLD - HYSTERESIS)) {
      dustHigh = false;                         // กลับปกติ -> LED ติด
    }
    updateLed();

    Serial.println("---------------------------------");
    Serial.printf("PM2.5 : LPO = %.2f %% | %.0f pcs/283mL | %.1f ug/m3\n", ratio25, conc25, ug25);
    Serial.printf("PM1.0 : LPO = %.2f %% | %.0f pcs/283mL | %.1f ug/m3\n", ratio10, conc10, ug10);
    Serial.print("คุณภาพอากาศ: ");
    Serial.println(airQualityLevel(ug25));
    Serial.print("LED: ");
    Serial.println(dustHigh ? "ดับ (ฝุ่นเกินเกณฑ์!)" : "ติด (ปกติ)");
    Serial.println("---------------------------------\n");

    lowPulseTime25 = 0;
    lowPulseTime10 = 0;
    startTime = millis();
  }
}