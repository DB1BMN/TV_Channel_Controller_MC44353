# V5.1 Hardware-Regression - Referenz fuer V5.2

Vom Anwender auf realer SH_ADM-1 / WeMos D1 mini / ALPS MDLP3W104A Hardware bestaetigt:

- ESP8266-Core 3.1.2: Compile und Flash erfolgreich.
- Bootscreen V5.1 DEBUG und beide Channel-Plan-Sanity-Checks OK.
- ADC-Kalibrierung und Erkennung eines fehlenden Spannungsteilers OK.
- E36: N=2365 / 0x93D, C1=0xB6, C0=0x6C, FM=0x24, FL=0xF4; I2C-Decoder 0xCA B6 6C 24 F4; FFT ca. 591.232 MHz.
- E35: 0xCA B6 6C 24 74; FFT ca. 583.231 MHz.
- E37: 0xCA B6 6C 25 74; FFT ca. 599.230 MHz.
- S20 (B): Center 296.500 MHz, BW 7 MHz.
- S21 (G): Center 306.000 MHz, BW 8 MHz.
- Umschaltung CCIR B/G <-> OIRT D/K und Rueckkehr zum vorherigen Kanal OK.
- R36: System K, Audio Offset +6.500 MHz, Center 594.000 MHz, C0=0x7C.
- 6A / R6 System D korrekt; I2C/Registerausgabe konsistent.
- Einzelstep, Beschleunigung, 10er-Steps und Rollover in beide Richtungen OK.
- Schnelle Kanalwechsel 100% ACK.
- Modulator abgezogen -> NACK; wieder angeschlossen -> normale Operation ohne Controller-Neustart.
- Button/ADC-Verbindung abgezogen -> Runtime-Warnung; Wiederanschluss -> automatische Recovery.
- Absichtlich falscher G-Audio-Offset +6.000 MHz -> Warning, Eintrag bleibt nutzbar.
- User-Band-Eintrag mit freiem Bandnamen funktioniert.
- Doppelte Video-Carrier-Frequenz E36/TST -> Warning, beide Eintraege bleiben getrennt selektierbar.

Offene Beobachtung: Nach Abziehen und Wiederaufstecken des ESP8266 bei weiter versorgter SH_ADM-1 blieb das OLED in einem Test dunkel. Das ist kein V5.2-Fixpunkt und wird separat behandelt.
