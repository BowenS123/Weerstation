# Bedrading en pinbezetting

> ⚠️ Controleer de RJ11-pinbezetting van het eigen toestel met een multimeter voordat je iets aansluit
> (zie "Controle met multimeter" onderaan). De datasheet is op meerdere punten onduidelijk.

## Overzicht

Zo is de print gebouwd op 17 december 2026.

Schema: [hardware/schema.svg](../hardware/schema.svg) · layout: [hardware/layout-gaatjesprint.svg](../hardware/layout-gaatjesprint.svg) · onderdelen: [hardware/BOM.xlsx](../hardware/BOM.xlsx)

| Signaal | ESP32-pin | Schakeling | Waarom deze pin |
|---|---|---|---|
| Windmeter (anemometer) | GPIO22 (D22) | reedcontact tussen GPIO22 en GND, **interne pull-up** | gewone I/O met interrupt en interne pull-up, geen strapping-pin |
| Regenmeter | GPIO23 (D23) | reedcontact tussen GPIO23 en GND, **interne pull-up** | idem |
| Windvaan | GPIO34 (D34, ADC1_CH6) | R1 10 kΩ naar 3V3, windvaan naar GND, C1 100 nF naar GND | ADC1: ADC2 is onbruikbaar zolang wifi actief is |
| Configuratieknop | GPIO0 (BOOT) | ingebouwde knop | 3 s indrukken opent de hotspot |
| Statusled | GPIO2 | ingebouwde led | |

Alles werkt op **3,3 V**. Nooit 5 V op de sensoren zetten: de ESP32-ingangen zijn niet 5 V-tolerant.

## Foto's van de print

![Componentkant met de klemmen en de gebruikte pinnen](fotos/print-componentkant.jpg)

![Soldeerkant met de draden](fotos/print-soldeerkant.jpg)

*De foto's zijn rechtgezet en scherper gemaakt, en er zijn labels toegevoegd. Aan de print zelf is in het beeld niets
veranderd. R1 en C1 zitten onder de ESP32 en zijn daarom niet te zien.*

## Print in de behuizing

![De print, de klemmen en de Wago in de behuizing](fotos/print-in-behuizing.jpg)

*De print past in de behuizing. De USB-kabel en de sensorkabels gaan door een wartel. De foto is lichter en scherper
gemaakt, en er zijn labels toegevoegd.*

## Schema

```mermaid
flowchart LR
    V3[3V3] --- R1[R1 10 kΩ] --- K(( ))
    K --- G34[GPIO34]
    K --- C1[C1 100 nF] --- GA[GND]
    K --- WV[windvaan] --- GB[GND]
    G22["GPIO22 (interne pull-up)"] --- WM[windmeter] --- GC[GND]
    G23["GPIO23 (interne pull-up)"] --- RM[regenmeter] --- GD[GND]
```

Het volledige schema staat in [schema.svg](../hardware/schema.svg).

### Onderbouwing componentwaarden

- **R1 10 kΩ (windvaan):** de windvaan is alleen een variabele weerstand (688 Ω – 120 kΩ). Met R1 vormt
  ze een spanningsdeler, zodat de ADC een spanning kan meten. 10 kΩ is de waarde uit de datasheet en
  verdeelt de 16 standen over het bereik (zie tabel).
- **ADC van de ESP32** (ESP32 Series Datasheet v5.3, §4.9.1 en tabel 4-3/4-4/5-3):
  - 12-bit SAR-ADC, DNL ±7 LSB, INL ±12 LSB (tabel 4-3).
  - Bij de gebruikte demping (atten = 3, "11/12 dB") is het effectieve meetbereik **150–2450 mV**, met een
    totale fout na eFuse-kalibratie van **±60 mV** (tabel 4-4). Boven ±2450 mV is de nauwkeurigheid slechter.
  - Zonder kalibratie verschillen chips onderling tot ±6 %.
  - Ingangsspanning op een GPIO: maximaal VDD + 0,3 V = 3,6 V (tabel 5-3). Daarom wordt de deler op 3,3 V gevoed.
  - **Gevolg:** de fout (±60 mV) is groter dan het kleinste verschil tussen twee richtingen (30 mV, ONO/O).
    Met de theoretische tabel kan de ESP32 die twee dus verwarren. De fout is bij
    dezelfde chip wel bijna altijd gelijk. Daarom moet je de windvaan **op je eigen toestel kalibreren**. Zet de
    gemeten weerstanden in de tabel `VANE_OHM[]` (zie [kalibratie.md](kalibratie.md)).
  - N, WNW, NW en W (2533–3046 mV) liggen boven 2450 mV, maar die richtingen liggen 134–192 mV uit elkaar.
  - Op dit toestel geeft de ADC hoogstens **3139 mV**. W gaf 3088 mV en ligt daar dus net onder.
  - C1 (100 nF) en het middelen van 64 metingen volgen de aanbeveling van Espressif (ESP-IDF ADC-calibratiepagina:
    bypass-condensator op de ingang en multisampling).
- **C1 100 nF:** houdt de ADC-spanning stabiel (ruis van de wifi en de kabel). Met R1 geeft dat τ ≈ 1 ms,
  ruim snel genoeg voor één meting per seconde.
- **Interne pull-ups (~45 kΩ) voor wind- en regenmeter:** de reedcontacten trekken de pin naar GND. De
  firmware onderdrukt contactdender (5 ms windmeter, 150 ms regenmeter). Hoogste windmeterfrequentie bij
  150 km/h ≈ 62 Hz, dus ruim binnen bereik.
- **Uitbreiding bij storing** (lange kabels, extra pulsen in de log): per puls-ingang een externe 10 kΩ
  pull-up naar 3V3 en 100 nF naar GND (τ = 1 ms). Dat werkt zonder aanpassing van de firmware.
  De datasheet toont 100 kΩ + 10 pF. Die RC-tijd (1 µs) is te klein om dender te onderdrukken.

### Verwachte windvaanspanningen (10 kΩ naar 3,3 V)

| Graden | Richting | Weerstand (Ω) | Verwacht (mV) |
|---:|---|---:|---:|
| 0 | N | 33.000 | 2533 |
| 22,5 | NNO | 6.570 | 1308 |
| 45 | NO | 8.200 | 1487 |
| 67,5 | ONO | 891 | 270 |
| 90 | O | 1.000 | 300 |
| 112,5 | OZO | 688 | 212 |
| 135 | ZO | 2.200 | 595 |
| 157,5 | ZZO | 1.410 | 408 |
| 180 | Z | 3.900 | 926 |
| 202,5 | ZZW | 3.140 | 789 |
| 225 | ZW | 16.000 | 2031 |
| 247,5 | WZW | 14.120 | 1932 |
| 270 | W | 120.000 | 3046 |
| 292,5 | WNW | 42.120 | 2667 |
| 315 | NW | 64.900 | 2859 |
| 337,5 | NNW | 21.880 | 2265 |

Formule: `U = 3300 · R / (R + 10000)` en omgekeerd `R = 10000 · U / (3300 − U)`.

De krapste paren zijn ONO/O (270 vs 300 mV) en WZW/ZW (1932 vs 2031 mV). Een open kring (sensor los)
geeft in theorie ~3300 mV. Op dit toestel meet de ADC dan 3139 mV, zijn maximum. Dat ligt te ver van elke stand,
dus de richting wordt toch "ongeldig" (`?`). Dat is getest op 17 december.

De spanningen die dit toestel echt meet, staan in [kalibratie.md](kalibratie.md). Ze liggen 3 tot 14 % hoger dan
deze tabel.

## Schroefklem J1

| Klem | Draad | Kleur | Naar |
|---|---|---|---|
| J1-1 | regenmeter, draad 1 | rood/roze | D23 |
| J1-2 | windmeter, draad 1 | geel | D22 |
| J1-3 | windvaan, draad 1 | groen | D34 (met R1 naar 3V3 en C1 naar GND) |
| J1-4 | draad van de Wago-klem | blauw | GND |

Deze kleuren gelden voor dit toestel. Bij een ander toestel kunnen ze anders zijn. Meet dus altijd eerst.

J1 bestaat uit 2 schroefklemmen van 2 polen. J1-1 zit het dichtst bij D23, zie de foto van de componentkant.

### Wago-klem voor GND

Elke sensor heeft 2 draden, samen zijn dat er 6. Van elke sensor gaat draad 2 naar de Wago-klem. De Wago verbindt die
3 draden met elkaar. Daarna gaat één draad van de Wago naar J1-4.

De sensoren hebben geen plus en min. Je kiest dus zelf welke draad van een sensor naar GND gaat. Zet nooit beide draden
van dezelfde sensor in de Wago.

### Meten voor je de ESP32 in de print steekt

Meet met de multimeter, zonder ESP32 en zonder sensoren:

| Meet tussen | Goed als |
|---|---|
| 3V3 en GND | geen doorgang |
| 3V3 en D34 | ongeveer 10 kΩ (R1) |
| D34 en GND | geen doorgang |
| 3V3 en D25 | geen doorgang (de 3V3-draad zit vlak naast D25) |
| klemmen naast elkaar | geen doorgang |
| elke klem en zijn pin | wel doorgang |

De metalen klemmen zitten dicht bij de antenne. Test daarom de wifi op de plek waar het weerstation komt.

## RJ11-aansluitingen (volgens datasheet)

Pinnummering: RJ11-stekker met het klipje naar beneden, contacten naar je toe, pin 1 links.
Bij de 4-polige RJ11 van de HD0202 zijn de "binnenste" geleiders pin 2 en 3.

| Kabel | Pin 1 | Pin 2 | Pin 3 | Pin 4 |
|---|---|---|---|---|
| Wind (vaan + meter, gedeelde kabel) | windvaan | windmeter | windmeter | windvaan |
| Regen | – | regenmeter | regenmeter | – |

De sensoren geven zelf geen spanning. Verbind één kant met GND en de andere kant met de signaalpin.

### Controle met multimeter (verplicht vóór aansluiten)

1. **Windmeter:** meet doorgang tussen pin 2 en 3 en draai langzaam aan de cups. Tel het aantal
   sluitingen per omwenteling (noteer dit – nodig voor kalibratie.md). Bij dit toestel: 2 per omwenteling.
2. **Windvaan:** meet weerstand tussen pin 1 en 4 en draai de vaan in de 16 standen. Vergelijk met de tabel.
3. **Regenmeter:** meet doorgang tussen pin 2 en 3 en kantel de bak. Eén korte sluiting per kanteling.

## Voeding

- ESP32-devkit via USB (5 V, voeding van minstens 1 A). De regelaar op het devkit maakt 3,3 V.
- Verbruik: ca. 80–120 mA gemiddeld met wifi, pieken tot ~350 mA. Dat is een schatting, nog niet gemeten.
- Bij het starten van de hotspot viel de USB-verbinding met de laptop 2 keer weg, en de ESP32 herstartte.
  Gebruik daarom een korte, goede kabel en een voeding van minstens 1 A.
