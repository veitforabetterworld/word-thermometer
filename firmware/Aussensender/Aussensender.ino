/*
 * Wort-Thermometer v2 – Aussensender
 * Arduino Nano + DS18B20 + 433-MHz-Sender (FS1000A). Sendet etwa jede Minute die Temperatur
 * (Bibliothek FunkTelegramm: 3 Kopien, CRC-8, Laufnummer, Status, Versorgungsspannung).
 *
 * Hardware (Nano ohne Stiftleisten im Aussengehaeuse eingeklipst):
 *   D3  <-> DS18B20 DQ (gelb), 4,7 kOhm von DQ nach 5V; rot 5V, schwarz GND (wasserdichter Fuehler)
 *   D12  -> FS1000A DATA, VCC 5V, GND. Antenne: 17,3 cm Draht an ANT, nach unten aus dem Gehaeuse
 *   5V ueber USB-Netzteil (Kabel unten ins Gehaeuse)
 *
 * Effizienz: Zwischen den Messungen schlaeft der Nano (Power-Down, Watchdog weckt alle 8 s).
 * Ausfallsicherheit: Watchdog setzt den Nano zurueck, falls er haengt (8 s). Sensorfehler (-127 / 85
 * beim Einschalten) werden erkannt, wiederholt und als Status gemeldet statt falscher Werte.
 *
 * Bibliotheken: OneWire, DallasTemperature, VirtualWire, FunkTelegramm
 */
#include <OneWire.h>
#include <DallasTemperature.h>
#include <FunkTelegramm.h>
#include <avr/sleep.h>
#include <avr/wdt.h>

#define PIN_ONEWIRE   3
#define PIN_TX        12
#define SENSOR_ID     0x54          // muss zur Anzeige passen
#define INTERVALL_8S  7             // 7 x 8 s Schlaf + Messung/Senden ca. 1 s => etwa jede Minute
#define VCC_TIEF_MV   4300
// #define DEBUG                    // serielle Ausgabe (kostet Strom und Zeit)

OneWire oneWire(PIN_ONEWIRE);
DallasTemperature sensoren(&oneWire);
FunkSender funk(PIN_TX, SENSOR_ID);
bool ersteMessung = true;

ISR(WDT_vect) {}                    // nur aufwecken

// Power-Down fuer 8 s, Watchdog im Interrupt-Modus, danach wieder Reset-Modus
void schlafe8s() {
  cli();
  wdt_reset();
  MCUSR &= ~(1 << WDRF);
  WDTCSR = (1 << WDCE) | (1 << WDE);
  WDTCSR = (1 << WDIE) | (1 << WDP3) | (1 << WDP0);   // 8 s, nur Interrupt
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();
  sei();
  sleep_cpu();
  sleep_disable();
  wdt_enable(WDTO_8S);                                // Reset-Modus fuer die aktive Phase
}

// Versorgungsspannung ueber die interne 1,1-V-Referenz messen
uint16_t vccMillivolt() {
  ADMUX = (1 << REFS0) | (1 << MUX3) | (1 << MUX2) | (1 << MUX1);
  delay(2);
  ADCSRA |= (1 << ADSC);
  while (ADCSRA & (1 << ADSC));
  uint16_t adc = ADC;
  return adc ? (uint16_t)(1125300UL / adc) : 0;
}

bool messen(int16_t &centi) {
  for (uint8_t versuch = 0; versuch < 3; versuch++) {
    sensoren.requestTemperatures();                 // 12 bit: ca. 750 ms
    float t = sensoren.getTempCByIndex(0);
    bool einschaltwert = (t == 85.0f && ersteMessung && versuch == 0);
    if (t != DEVICE_DISCONNECTED_C && t > -55.0f && t < 125.0f && !einschaltwert) {
      centi = (int16_t)(t * 100.0f + (t >= 0 ? 0.5f : -0.5f));
      return true;
    }
    wdt_reset();
    delay(100);
  }
  return false;
}

void setup() {
  wdt_disable();
#ifdef DEBUG
  Serial.begin(9600);
#endif
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  // unbenutzte Pins als Eingang mit Pull-up (spart Strom)
  for (uint8_t p = 2; p <= 13; p++)
    if (p != PIN_ONEWIRE && p != PIN_TX && p != LED_BUILTIN) pinMode(p, INPUT_PULLUP);
  sensoren.begin();
  sensoren.setResolution(12);
  funk.begin();
  wdt_enable(WDTO_8S);
}

void loop() {
  int16_t centi = 0;
  uint8_t status = 0;
  if (!messen(centi)) status |= FT_STATUS_SENSOR_FEHLER;
  if (ersteMessung) status |= FT_STATUS_NEUSTART;
  uint16_t vcc = vccMillivolt();
  if (vcc < VCC_TIEF_MV) status |= FT_STATUS_SPANNUNG_TIEF;
  wdt_reset();
  funk.senden(centi, status, vcc);
  ersteMessung = false;
#ifdef DEBUG
  Serial.print(centi / 100.0); Serial.print(F(" C, Status ")); Serial.print(status, HEX);
  Serial.print(F(", ")); Serial.print(vcc); Serial.println(F(" mV"));
  Serial.flush();
#endif
  // Schlafen, mit zufaelliger Verlaengerung (0/1 Zyklen), damit sich Kollisionen mit anderen
  // 433-MHz-Geraeten nicht jede Minute wiederholen
  uint8_t n = INTERVALL_8S + (random(2));
  for (uint8_t i = 0; i < n; i++) schlafe8s();
}
