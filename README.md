# Kompaktowa Stacja Pogodowa Arduino Uno z Czujnikiem DHT11 i Wyświetlaczem OLED

Repozytorium zawiera kod źródłowy projektu stacji pogodowej. Płytka Arduino Uno steruje układem. Czujnik DHT11 mierzy temperaturę i wilgotność. Wyświetlacz OLED SSD1306 pokazuje te dane. Użytkownik naciska przycisk, aby zmienić tryb ekranu. Układ ma tryb tekstowy i tryb wykresu.

## Elementy Układu

- Płytka Arduino Uno
- Czujnik temperatury i wilgotności DHT11 (model UCC-09301)
- Wyświetlacz OLED SSD1306 (128x64 pikseli, magistrala I2C)
- Przycisk stykowy SWT-00377
- Przewody połączeniowe
- Płytka stykowa

## Schemat Połączeń

Podłącz elementy do płytki Arduino Uno zgodnie z poniższą tabelą.

| Element | Pin Elementu | Pin Arduino Uno | Opis |
| :--- | :--- | :--- | :--- |
| **DHT11** | VCC | 5V | Zasilanie |
| | GND | GND | Masa |
| | DATA | Pin 2 | Cyfrowe wejście sygnałowe |
| **SSD1306 OLED** | VCC | 5V | Zasilanie |
| | GND | GND | Masa |
| | SDA | Pin A4 | Linia danych I2C |
| | SCL | Pin A5 | Linia zegarowa I2C |
| **SWT-00377** | Styk 1 | Pin 3 | Cyfrowe wejście przycisku |
| | Styk 2 | GND | Masa |

## Wymagane Oprogramowanie

Zainstaluj poniższe oprogramowanie przed wgraniem kodu:

1. Środowisko PlatformIO
2. Biblioteka Adafruit DHT sensor library
3. Biblioteka Adafruit SSD1306
4. Biblioteka Adafruit GFX Library

Jeśli używasz środowiska PlatformIO, dodaj nazwy bibliotek do pliku platformio.ini.

## Zasada Działania

1. **Inicjalizacja**: Po podłączeniu zasilania układ uruchamia wyświetlacz OLED i czujnik DHT11.
2. **Odczyt danych**: Czujnik DHT11 mierzy temperaturę i wilgotność co dwie sekundy.
3. **Wizualizacja**: Wyświetlacz OLED pokazuje aktualne wartości pomiarów lub wykres temperatury.
4. **Zmiana trybu**: Przycisk SWT-00377 zmienia tryb wyświetlania. Układ przełącza widok między danymi tekstowymi a wykresem temperatury.

## Schemat układu

![Schemat połączenia płytki Arduino Uno](scheme.png)