#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

/* Konfiguracja wyświetlacza OLED */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

/* Konfiguracja czujnika DHT11 */
#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

/* Konfiguracja przycisku do zmiany trybu */
#define BUTTON_PIN 3

/* Parametry bufora wykresu */
#define NUM_READINGS 60

float tempHistory[NUM_READINGS];
bool bufferFull = false;
int readingIndex = 0;

/* Stan aplikacji */
enum DisplayMode { MODE_CLASSIC, MODE_GRAPH };
DisplayMode currentMode = MODE_CLASSIC;

/* Zmienne do obsługi czasu i przycisku */
unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 2000; // Odczyt co 2 sekundy

int lastButtonState = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

float currentTemp = 0.0;
float currentHum = 0.0;
bool sensorError = false;

void renderClassicMode();
void renderGraphMode();
void updateSensorReadings();
void handleButton();

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("Błąd alokacji SSD1306"));
    for (;;);
  }

  for (int i = 0; i < NUM_READINGS; i++) {
    tempHistory[i] = 0.0;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  handleButton();
  updateSensorReadings();

  display.clearDisplay();
  
  if (sensorError) {
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print(F("Błąd odczytu DHT11!"));
  } else {
    if (currentMode == MODE_CLASSIC) {
      renderClassicMode();
    } else if (currentMode == MODE_GRAPH) {
      renderGraphMode();
    }
  }

  display.display();
}

/* Obsługa przełączania trybów przyciskiem z debouncingiem */
void handleButton() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;

      if (buttonState == LOW) { // Naciśnięcie do masy
        currentMode = (currentMode == MODE_CLASSIC) ? MODE_GRAPH : MODE_CLASSIC;
      }
    }
  }

  lastButtonState = reading;
}

/* Nieblokujący odczyt danych z czujnika */
void updateSensorReadings() {
  if (millis() - lastSensorRead >= sensorInterval) {
    lastSensorRead = millis();

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      sensorError = true;
      return;
    }

    sensorError = false;
    currentHum = h;
    currentTemp = t;

    /* Aktualizacja bufora wykresu */
    for (int i = 0; i < NUM_READINGS - 1; i++) {
      tempHistory[i] = tempHistory[i + 1];
    }
    tempHistory[NUM_READINGS - 1] = currentTemp;

    if (readingIndex < NUM_READINGS) {
      readingIndex++;
    } else {
      bufferFull = true;
    }
  }
}

/* Widok 1: Klasyczna stacja pogodowa */
void renderClassicMode() {
  display.setTextSize(1);
  display.setCursor(20, 0);
  display.print(F("STACJA POGODOWA"));
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 22);
  display.print(F("Temp: "));
  display.setTextSize(2);
  display.setCursor(45, 18);
  display.print(currentTemp, 1);
  display.setTextSize(1);
  display.print((char)247);
  display.print(F("C"));

  display.setTextSize(1);
  display.setCursor(0, 46);
  display.print(F("Wilg: "));
  display.setTextSize(2);
  display.setCursor(45, 42);
  display.print(currentHum, 1);
  display.print(F("%"));
}

/* Widok 2: Wykres temperatury w czasie z osiami i etykietami */
void renderGraphMode() {
  /* Offset osi dla zapewnienia miejsca na etykiety i ramkę */
  const int GRAPH_LEFT_X = 26;   // Margines lewy (miejsce na etykiety min/max)
  const int GRAPH_RIGHT_X = 127;  // Prawa krawędź obszaru wykresu
  const int GRAPH_TOP_Y = 16;     // Górna krawędź obszaru wykresu
  const int GRAPH_BOTTOM_Y = 62;  // Dolna krawędź obszaru wykresu

  int activeReadings = bufferFull ? NUM_READINGS : readingIndex;
  
  /* Pasek nagłówkowy z aktualną temperaturą i wilgotnością */
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("T:"));
  display.print(currentTemp, 1);
  display.print((char)247);
  display.print(F("C "));

  display.print(F("H:"));
  display.print((int)currentHum);
  display.print(F("%"));

  display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  if (activeReadings == 0) return;

  /* Wyznaczenie zakresu min/max do autoskalowania */
  float minTemp = tempHistory[NUM_READINGS - activeReadings];
  float maxTemp = tempHistory[NUM_READINGS - activeReadings];

  for (int i = NUM_READINGS - activeReadings; i < NUM_READINGS; i++) {
    if (tempHistory[i] < minTemp) minTemp = tempHistory[i];
    if (tempHistory[i] > maxTemp) maxTemp = tempHistory[i];
  }

  if (maxTemp == minTemp) {
    maxTemp += 1.0;
    minTemp -= 1.0;
  }

  /* 1. Rysowanie osi Y oraz osi X (subtelne linie ramiące) */
  display.drawFastVLine(GRAPH_LEFT_X, GRAPH_TOP_Y, GRAPH_BOTTOM_Y - GRAPH_TOP_Y + 1, SSD1306_WHITE);
  display.drawFastHLine(GRAPH_LEFT_X, GRAPH_BOTTOM_Y, GRAPH_RIGHT_X - GRAPH_LEFT_X + 1, SSD1306_WHITE);

  /* Znaczniki (tiki) na osi Y (góra, środek, dół) */
  display.drawFastHLine(GRAPH_LEFT_X - 2, GRAPH_TOP_Y, 2, SSD1306_WHITE);
  display.drawFastHLine(GRAPH_LEFT_X - 2, (GRAPH_TOP_Y + GRAPH_BOTTOM_Y) / 2, 2, SSD1306_WHITE);
  display.drawFastHLine(GRAPH_LEFT_X - 2, GRAPH_BOTTOM_Y, 2, SSD1306_WHITE);

  /* 2. Etykiety zakresu skali Y (min i max) po lewej stronie osi */
  display.setTextSize(1);
  display.setCursor(0, GRAPH_TOP_Y);
  display.print((int)maxTemp);
  display.print((char)247);

  display.setCursor(0, GRAPH_BOTTOM_Y - 7);
  display.print((int)minTemp);
  display.print((char)247);

  /* 3. Subtelna linia kropkowana w tle (poziom średniej wartości) */
  int midY = (GRAPH_TOP_Y + GRAPH_BOTTOM_Y) / 2;
  for (int x = GRAPH_LEFT_X + 2; x <= GRAPH_RIGHT_X; x += 4) {
    display.drawPixel(x, midY, SSD1306_WHITE);
  }

  /* 4. Rysowanie wykresu liniowego */
  int availableWidth = GRAPH_RIGHT_X - GRAPH_LEFT_X;
  int startX = GRAPH_RIGHT_X - (activeReadings * (availableWidth / (float)NUM_READINGS));

  for (int i = 0; i < activeReadings - 1; i++) {
    int arrayIdx = (NUM_READINGS - activeReadings) + i;

    /* Mapowanie wartości temperatury na oś Y wewnątrz zdefiniowanego obszaru */
    int y1 = GRAPH_BOTTOM_Y - (int)((tempHistory[arrayIdx] - minTemp) / (maxTemp - minTemp) * (GRAPH_BOTTOM_Y - GRAPH_TOP_Y));
    int y2 = GRAPH_BOTTOM_Y - (int)((tempHistory[arrayIdx + 1] - minTemp) / (maxTemp - minTemp) * (GRAPH_BOTTOM_Y - GRAPH_TOP_Y));

    int x1 = GRAPH_LEFT_X + (int)(i * ((float)availableWidth / NUM_READINGS));
    int x2 = GRAPH_LEFT_X + (int)((i + 1) * ((float)availableWidth / NUM_READINGS));

    display.drawLine(x1, y1, x2, y2, SSD1306_WHITE);
  }
}