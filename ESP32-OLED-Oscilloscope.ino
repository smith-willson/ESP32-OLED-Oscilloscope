#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define ADC_PIN    34    // Probe input (junction of R1 100kΩ & R2 27kΩ)
#define TEST_PIN   25    // Always-on 500 Hz, 50% duty test signal
#define BUTTON_PIN 18    // Mode toggle button to GND (or 0 for onboard BOOT button)

// Hardware divider & verified calibration
#define PROBE_SCALE 4.70
#define CAL_SLOPE   1.035
#define CAL_OFFSET  0.74

// Graph area layout
#define GRAPH_TOP    22
#define GRAPH_BOTTOM 63
#define GRAPH_HEIGHT (GRAPH_BOTTOM - GRAPH_TOP)

Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int NUM_SAMPLES = 128;
const int SAMPLE_DELAY_US = 50;
int rawSamples[NUM_SAMPLES];
float voltSamples[NUM_SAMPLES];

bool showGraph = false;              // Starts in Reading Mode; press button for Graph
bool lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;

float readCalibratedVoltage(int rawAdc) {
  float rawV = (rawAdc / 4095.0) * 3.3 * PROBE_SCALE;
  if (rawV > 0.05) {
    return (rawV * CAL_SLOPE) + CAL_OFFSET;
  }
  return 0.0;
}

void checkToggleButton() {
  bool reading = digitalRead(BUTTON_PIN);
  if (reading == LOW && lastButtonState == HIGH && (millis() - lastDebounceTime > 200)) {
    showGraph = !showGraph;
    lastDebounceTime = millis();
  }
  lastButtonState = reading;
}

void setup() {
  delay(200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);
  Wire.setClock(100000);
  analogReadResolution(12);

  display.begin(0x3C, true);
  display.clearDisplay();
  display.display();

  // Permanent 500 Hz test signal on GPIO 25
  // (If using ESP32 Core v2.x, replace with ledcSetup / ledcAttachPin)
  ledcAttach(TEST_PIN, 500, 8);
  ledcWrite(TEST_PIN, 128);
}

void loop() {
  checkToggleButton();

  // 1. Sample input
  unsigned long startTime = micros();
  for (int i = 0; i < NUM_SAMPLES; i++) {
    rawSamples[i] = analogRead(ADC_PIN);
    delayMicroseconds(SAMPLE_DELAY_US);
  }
  unsigned long totalTimeUs = micros() - startTime;

  // 2. Compute stats
  float vMin = 999.0, vMax = 0.0;
  float vSum = 0.0, vSqSum = 0.0;

  for (int i = 0; i < NUM_SAMPLES; i++) {
    float v = readCalibratedVoltage(rawSamples[i]);
    voltSamples[i] = v;
    if (v < vMin) vMin = v;
    if (v > vMax) vMax = v;
    vSum += v;
    vSqSum += v * v;
  }

  float vAvg = vSum / NUM_SAMPLES;
  float vRms = sqrt(vSqSum / NUM_SAMPLES);
  float vpp  = vMax - vMin;
  float vNow = voltSamples[NUM_SAMPLES - 1];

  // 3. Frequency & Duty Cycle
  float freq = 0.0;
  float duty = 0.0;
  if (vpp > 0.5) {
    float mid = (vMax + vMin) / 2.0;
    int highCount = 0;
    int risingEdges = 0;
    bool wasHigh = voltSamples[0] > mid;

    for (int i = 1; i < NUM_SAMPLES; i++) {
      bool isHigh = voltSamples[i] > mid;
      if (isHigh) highCount++;
      if (isHigh && !wasHigh) risingEdges++;
      wasHigh = isHigh;
    }
    duty = (highCount / (float)NUM_SAMPLES) * 100.0;
    freq = (risingEdges / (totalTimeUs / 1000000.0));
  }

  // 4. Render Display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  if (!showGraph) {
    // Reading Mode
    display.setCursor(0, 0);
    display.print("V   : "); display.print(vNow, 2); display.println(" V");
    display.setCursor(0, 11);
    display.print("Vpp : "); display.print(vpp, 2);  display.println(" V");
    display.setCursor(0, 22);
    display.print("Vrms: "); display.print(vRms, 2); display.println(" V");
    display.setCursor(0, 33);
    display.print("Vavg: "); display.print(vAvg, 2); display.println(" V");
    display.setCursor(0, 44);
    display.print("Freq: ");
    if (freq > 0) { display.print(freq, 0); display.println(" Hz"); }
    else { display.println("DC"); }
    display.setCursor(0, 55);
    display.print("Duty: "); display.print(duty, 1); display.print(" %");
  } else {
    // Graph Mode
    display.setCursor(0, 0);
    display.print("V:"); display.print(vAvg, 2);
    display.setCursor(66, 0);
    display.print("Vpp:"); display.print(vpp, 2);

    display.setCursor(0, 10);
    display.print("F:");
    if (freq > 0) { display.print(freq, 0); display.print("Hz"); }
    else { display.print("DC"); }
    display.setCursor(66, 10);
    display.print("D:"); display.print(duty, 0); display.print("%");

    display.drawFastHLine(0, 20, SCREEN_WIDTH, SH110X_WHITE);

    // Dotted grid
    int midY = (GRAPH_TOP + GRAPH_BOTTOM) / 2;
    for (int x = 0; x < SCREEN_WIDTH; x += 4) {
      display.drawPixel(x, GRAPH_TOP, SH110X_WHITE);
      display.drawPixel(x, midY, SH110X_WHITE);
      display.drawPixel(x, GRAPH_BOTTOM, SH110X_WHITE);
    }
    for (int x = 32; x < SCREEN_WIDTH; x += 32) {
      for (int y = GRAPH_TOP; y <= GRAPH_BOTTOM; y += 4) {
        display.drawPixel(x, y, SH110X_WHITE);
      }
    }

    // Auto-scale for waves, fixed 0-12V for DC
    float plotMin = 0.0;
    float plotMax = 12.0;
    if (vpp > 0.5) {
      plotMin = max(0.0f, vMin - 0.5f);
      plotMax = vMax + 0.5f;
    }
    float range = max(0.1f, plotMax - plotMin);

    for (int x = 0; x < NUM_SAMPLES - 1; x++) {
      int y1 = GRAPH_BOTTOM - (int)(((voltSamples[x]     - plotMin) / range) * GRAPH_HEIGHT);
      int y2 = GRAPH_BOTTOM - (int)(((voltSamples[x + 1] - plotMin) / range) * GRAPH_HEIGHT);
      display.drawLine(x, constrain(y1, GRAPH_TOP, GRAPH_BOTTOM),
                       x + 1, constrain(y2, GRAPH_TOP, GRAPH_BOTTOM), SH110X_WHITE);
    }
  }

  display.display();
  delay(80);
}