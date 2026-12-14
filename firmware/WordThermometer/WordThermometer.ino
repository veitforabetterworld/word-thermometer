/*
 * Wort-Thermometer v2 – Anzeige (12 x 7 Buchstaben, WS2812B-Snap-Panels, 20-mm-Raster)
 * Zeigt die Aussentemperatur, die der Aussensender per 433 MHz schickt (Bibliothek FunkTelegramm).
 *
 * Hardware (Arduino Nano, ohne Stiftleisten im Rueckdeckel eingeklipst):
 *   D6  -> DI der ersten LED (Reihe 1 links oben), 330 Ohm in Reihe
 *   D11 <- Daten des 433-MHz-Empfaengers (RXB6 empfohlen, XY-MK-5V geht auch), VCC 5V, GND
 *          Antenne: 17,3 cm Draht (Lambda/4), gerade
 *   A0  <- LDR gegen GND, 10 kOhm von A0 nach 5V
 *   5V-Netzteil (>= 2 A) an Panels und Nano
 *
 * Anzeige:
 *   normal            "ES HAT [MINUS] <ZAHL> GRAD", Farbe nach Temperatur (blau = kalt, rot = warm)
 *   Wert > 15 min alt  gedimmt, GRAD rot  (Funk gestoert, letzter Wert)
 *   kein Wert > 60 min "ES HAT" rot     (Funk ausgefallen / Sender ohne Strom)
 *   Sensorfehler      "ES HAT GRAD" orange (Sender meldet: DS18B20 defekt/abgesteckt)
 *
 * Bibliotheken: Adafruit NeoPixel, VirtualWire, FunkTelegramm (D:\Arduino\libraries\FunkTelegramm)
 * Serieller Monitor 9600 Baud: Empfangsstatistik
 */
#include <Adafruit_NeoPixel.h>
#include <FunkTelegramm.h>
#include <avr/wdt.h>

// ---------------- Einstellungen ----------------
#define PIN_LED      6
#define PIN_RX       11
#define PIN_LDR      A0
#define SENSOR_ID    0x54       // muss zum Aussensender passen

#define ROWS 7
#define COLS 12
#define NUMPIXELS (ROWS * COLS)
#define ERSTE_REIHE_NACH_RECHTS true

#define HELL_MAX     150
#define HELL_MIN     8
#define LDR_HELL     20
#define LDR_DUNKEL   300

#define VERALTET_MS  (15UL * 60 * 1000)
#define AUSFALL_MS   (60UL * 60 * 1000)

Adafruit_NeoPixel pixels(NUMPIXELS, PIN_LED, NEO_GRB + NEO_KHZ800);
FunkEmpfaenger funk(PIN_RX, SENSOR_ID);

// ---------------- Buchstabenfeld ----------------
//  0  E S V H A T G M I N U S
//  1  A C H T Z W E I V I E R
//  2  J D R E I N E U N U L L
//  3  E L F Ü N F S I E B E N
//  4  S E C H S Z E H N U N D
//  5  Z W A N Z I G Z W Ö L F
//  6  D R E I ß I G R G R A D
struct Wort { uint8_t r, c, len; };
const Wort EINSER[13] = {   // NULL .. ZWOELF
  {2, 8, 4}, {2, 3, 3}, {1, 4, 4}, {2, 1, 4}, {1, 8, 4}, {3, 2, 4}, {4, 0, 5},
  {3, 6, 6}, {1, 0, 4}, {2, 5, 4}, {4, 5, 4}, {3, 0, 3}, {5, 7, 5},
};
const Wort ZEHNER[3] = { {4, 5, 4}, {5, 0, 7}, {6, 0, 7} };   // ZEHN, ZWANZIG, DREISSIG
const Wort W_ES = {0, 0, 2}, W_HAT = {0, 3, 3}, W_MINUS = {0, 7, 5}, W_UND = {4, 9, 3}, W_GRAD = {6, 8, 4};

uint16_t pixelIndex(uint8_t r, uint8_t c) {
  bool rechts = ((r % 2) == 0) == ERSTE_REIHE_NACH_RECHTS;
  return (uint16_t)r * COLS + (rechts ? c : COLS - 1 - c);
}

void zeige(const Wort &w, uint32_t farbe, uint8_t len = 0) {
  if (len == 0) len = w.len;
  for (uint8_t i = 0; i < len; i++) pixels.setPixelColor(pixelIndex(w.r, w.c + i), farbe);
}

uint32_t farbeFuer(int t, uint8_t hell) {   // wie v1: blau (kalt) .. weiss (15 Grad) .. rot (warm)
  int d = t - 15;
  int r = hell + (d < 0 ? 8 * d : 0), g = hell - abs(8 * d), b = hell - (d > 0 ? 8 * d : 0);
  return pixels.Color(max(r, 0), max(g, 0), max(b, 0));
}

void zeigeTemperatur(int t, uint8_t hell, bool veraltet) {
  pixels.clear();
  uint32_t c = farbeFuer(t, veraltet ? hell / 3 + 1 : hell);
  zeige(W_ES, c);
  zeige(W_HAT, c);
  if (t < 0) zeige(W_MINUS, c);
  t = constrain(abs(t), 0, 39);
  bool kurz = (t == 16 || t == 17);                  // SECHZEHN, SIEBZEHN
  if (t > 12) {
    if (t % 10 && t >= 20) zeige(W_UND, c);          // EINUNDZWANZIG ...
    zeige(ZEHNER[t / 10 - 1], c);
  }
  if (t <= 12 || t % 10 != 0) {
    uint8_t e = t > 12 ? t % 10 : t;
    uint8_t len = EINSER[e].len - (kurz ? (e == 6 ? 1 : 2) : 0);
    zeige(EINSER[e], c, len);
  }
  zeige(W_GRAD, veraltet ? pixels.Color(hell / 2 + 1, 0, 0) : c);
  pixels.show();
}

void zeigeStatus(uint32_t c, bool grad) {
  pixels.clear();
  zeige(W_ES, c);
  zeige(W_HAT, c);
  if (grad) zeige(W_GRAD, c);
  pixels.show();
}

uint8_t helligkeit() {
  int v = constrain(analogRead(PIN_LDR), LDR_HELL, LDR_DUNKEL);
  return map(v, LDR_HELL, LDR_DUNKEL, HELL_MAX, HELL_MIN);
}

// Gerundete Anzeige mit Hysterese: Wechsel erst, wenn der Messwert 0,6 Grad vom angezeigten abweicht
int anzeigeWert(int16_t centi, int alt, bool erster) {
  int gerundet = (centi + (centi >= 0 ? 50 : -50)) / 100;
  if (erster || abs(centi - alt * 100) >= 60) return gerundet;
  return alt;
}

void setup() {
  wdt_disable();
  Serial.begin(9600);
  Serial.println(F("Wort-Thermometer v2"));
  pixels.begin();
  // LED-Test: alle Reihen nacheinander (prueft das Zickzack)
  for (uint8_t r = 0; r < ROWS; r++) {
    for (uint8_t c = 0; c < COLS; c++) pixels.setPixelColor(pixelIndex(r, c), pixels.Color(0, 0, 20));
    pixels.show();
    delay(80);
  }
  zeigeStatus(pixels.Color(0, 0, 15), false);       // wartet auf den ersten Wert
  funk.begin();
  wdt_enable(WDTO_4S);
}

void loop() {
  static int angezeigt = 0;
  static bool ersterWert = true;
  static uint8_t zustand = 0, letzterZustand = 255;    // 1 ok, 2 veraltet, 3 Ausfall, 4 Sensorfehler
  static uint8_t hell = HELL_MAX, letzteHell = 0;
  static int letzteAnzeige = -999;
  static unsigned long letzteLdr = 0;
  wdt_reset();

  if (funk.update()) {
    Serial.print(F("Temperatur ")); Serial.print(funk.wert() / 100.0);
    Serial.print(F(" C, Status ")); Serial.print(funk.status(), HEX);
    Serial.print(F(", Sender ")); Serial.print(funk.vccMillivolt()); Serial.print(F(" mV"));
    Serial.print(F(" | ok ")); Serial.print(funk.empfangen());
    Serial.print(F(", korrigiert ")); Serial.print(funk.korrigiert());
    Serial.print(F(", fehlerhafte Kopien ")); Serial.print(funk.fehlerhaft());
    Serial.print(F(", verloren ")); Serial.println(funk.verloren());
    if (!(funk.status() & FT_STATUS_SENSOR_FEHLER)) {
      angezeigt = anzeigeWert(funk.wert(), angezeigt, ersterWert);
      ersterWert = false;
    }
  }

  if (millis() - letzteLdr > 2000) {
    letzteLdr = millis();
    uint8_t h = helligkeit();
    if (abs((int)h - (int)hell) > 4) hell = h;
  }

  if (!funk.gueltig()) zustand = funk.alter() > AUSFALL_MS || millis() > AUSFALL_MS ? 3 : 0;
  else if (funk.alter() > AUSFALL_MS) zustand = 3;
  else if (funk.status() & FT_STATUS_SENSOR_FEHLER) zustand = 4;
  else zustand = funk.alter() > VERALTET_MS ? 2 : 1;

  // Nur bei Aenderung neu anzeigen: show() sperrt kurz die Interrupts und stoert sonst den Funkempfang
  if (zustand != letzterZustand || hell != letzteHell || (zustand <= 2 && angezeigt != letzteAnzeige)) {
    letzterZustand = zustand; letzteHell = hell; letzteAnzeige = angezeigt;
    switch (zustand) {
      case 0: zeigeStatus(pixels.Color(0, 0, hell / 8 + 1), false); break;
      case 1: zeigeTemperatur(angezeigt, hell, false); break;
      case 2: zeigeTemperatur(angezeigt, hell, true); break;
      case 3: zeigeStatus(pixels.Color(hell / 2 + 1, 0, 0), false); break;
      case 4: zeigeStatus(pixels.Color(hell / 2 + 1, hell / 5, 0), true); break;
    }
  }
}
