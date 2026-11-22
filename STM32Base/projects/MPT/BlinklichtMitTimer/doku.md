## Übung 4 : Blinklicht mit Timer

### Dokumentation zum Code

Die LED4 (PC1, low-aktiv) wird über TIM3 im Interrupt geschaltet, da PC1 keinen Timerausgang besitzt. TIM3 zählt als Upcounter von 0 bis ARR, die Frequenz ergibt sich aus PSC und ARR, das Tastverhältnis aus CCR1. TIM3_InitForCompareOutput() initialisiert die LEDs über LED_Initialize(), konfiguriert TIM3 mit Kanal 1 im Output-Compare-Mode und aktiviert den Update- und den Compare-Interrupt. In TIM3_IRQHandler() wird die LED beim Update-Event (Beginn einer Periode) mit LED_On() eingeschaltet und beim Erreichen von CCR1 mit LED_Off() ausgeschaltet. Blink_SetMode() schreibt die Werte des gewählten Modus in PSC, ARR und CCR1, übernimmt sie per Update-Event sofort und startet den Timer. Die Hauptschleife fragt alle 10 ms die Tasten ab und reagiert nur auf neu gedrückte Tasten.

Für die Feststellung der korrekten Funktionsweise habe ich die Clock beim Testen heruntergetaktet, und mit einer Stopuhr nachgezählt, ob das Verhältnis stimmt, für die Abgabe ist die Clock aber wieder standardmäßig auf 48Mhz eingestellt.

### Berechnung der Timer und Prescalerwerte

Timertakt: HCLK = PCLK = 48 MHz (APB-Prescaler = 1, daher f_TIM = PCLK).

Formeln:
```
f_cnt    = f_TIM / (PSC + 1)
f_blink  = f_cnt / (ARR + 1)
t_an     = CCR / f_cnt
Anteil an = CCR / (ARR + 1)
```

**USER0 – 2 Hz, 1:5 → Anteil an = 1/6**

```
PSC = 3999  -> f_cnt = 48 MHz / 4000 = 12 kHz
ARR = 5999  -> 12 kHz / 6000 = 2 Hz          (Periode 500 ms)
CCR = 1000  -> 1000 / 6000 = 1/6             (83,3 ms an / 416,7 ms aus)
```

**USER1 – 4 Hz (frei gewählt), 1:3 → Anteil an = 1/4**

```
PSC = 3999  -> f_cnt = 12 kHz
ARR = 2999  -> 12 kHz / 3000 = 4 Hz          (Periode 250 ms)
CCR = 750   -> 750 / 3000 = 1/4              (62,5 ms an / 187,5 ms aus)
```

**WAKEUP – 9 Hz, 3:2 → Anteil an = 3/5**

```
PSC = 999   -> f_cnt = 48 MHz / 1000 = 48 kHz
ARR = 5332  -> 48 kHz / 5333 = 9,0006 Hz     (Periode 111,1 ms)
CCR = 3200  -> 3200 / 5333 = 0,6000          (66,7 ms an / 44,4 ms aus)
```

### Fragen

**1. Welches maximale Zeitintervall bzw. minimale Frequenz ist mit Timer 3 bei HCLK = 48 MHz möglich, und wodurch wird dies eingestellt?**

TIM3 hat einen 16-Bit-Zähler und einen 16-Bit-Prescaler, eine Periode kann also höchstens 65536 · 65536 = 2^32 Timertakte lang sein. Der Timertakt kommt über den APB-Prescaler im RCC (RCC_CFGR.PPRE) und ist bei Prescaler 1 gleich PCLK, sonst doppelt so groß wie PCLK. Mit 48 MHz ergibt das maximal ca. 89,5 s bzw. minimal ca. 0,0112 Hz, mit APB-Prescaler 16 (Timertakt 6 MHz) maximal ca. 715,8 s bzw. ca. 0,0014 Hz. Eingestellt wird das Intervall über den APB-Prescaler, PSC und ARR.

**2. Welche Möglichkeiten gibt es, einen GPIO-Pin automatisch durch den Timer anzusteuern? Sind beliebige Kombinationen von GPIO-Pin und Timer möglich?**

Über die OCxM-Bits im CCMR-Register kann der Ausgang bei einem Compare-Match aktiv, inaktiv oder getoggelt werden, er kann dauerhaft auf aktiv oder inaktiv gezwungen werden, oder er erzeugt im PWM-Mode 1 bzw. 2 ein PWM-Signal. Zusätzlich lassen sich die Polarität und ein One-Pulse-Mode einstellen. Beliebig kombinierbar sind Pin und Timer nicht: Ein Timerkanal kann nur auf die Pins geschaltet werden, für die er im Datenblatt als Alternate Function vorgesehen ist, z. B. TIM3_CH1 auf PC6. Andere Pins können nur per Software in einer Timer-ISR geschaltet werden.
