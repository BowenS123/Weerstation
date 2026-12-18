# Metingen, omzetting en kalibratie

De HD0202-datasheet geeft **tegenstrijdige factoren** in de Chinese en Engelse tekst. Daarom is dit toestel zelf
gemeten. Hieronder staat wat er gemeten is en wat de firmware gebruikt. De waarden staan in
`firmware/include/config.h`.

| Grootheid | Engelse tekst | Chinese tekst | Standaard in firmware | **Gemeten** |
|---|---|---|---|---|
| Windmeter | 2,4 km/h per sluiting/s (= 0,667 m/s per Hz) | 0,33 m/s per sluiting | `WIND_KMH_PER_HZ = 2.4` | 2 sluitingen per omwenteling, km/h niet nagemeten (geen handwindmeter) |
| Regenmeter | 0,2794 mm per kanteling | 0,3 mm per kanteling | `RAIN_MM_PER_TIP = 0.2794` | niet bevestigd: 1 test, te snel gegoten (zie hieronder) |

Bij de windmeter is de ene waarde twee keer zo groot als de andere (0,667 en 0,33 m/s). Waarschijnlijk telt de ene
tekst één sluiting per omwenteling en de andere twee. Gemeten: 2 sluitingen per omwenteling.

## Meetintervallen en formules

| Meting | Methode | Interval |
|---|---|---|
| Windsnelheid | pulsen tellen via interrupt, elke seconde in een ringbuffer van 60 s. `v = pulsen / 60 s × WIND_KMH_PER_HZ` | gemiddelde over 60 s |
| Windstoot | hoogste 3 s-gemiddelde binnen de laatste 60 s | idem |
| Windrichting | elke seconde 64 ADC-metingen gemiddeld → weerstand → dichtste tabelwaarde, vectorgemiddelde (sin/cos) over 60 s, zodat 350° en 10° samen 0° geven en niet 180° | gemiddelde over 60 s |
| Neerslag | kantelingen tellen via interrupt × `RAIN_MM_PER_TIP` | — |
| Publicatie | naar seriële poort en Home Assistant | elke 15 s |

## Neerslag: periodes, resets en herstart

| Sensor | Periode | Reset | Na herstart / stroomonderbreking |
|---|---|---|---|
| Neerslag totaal | sinds ingebruikname | nooit (alleen bij wissen flash) | **blijft behouden** (NVS, na elke kanteling weggeschreven) |
| Neerslag vandaag | sinds 00:00 lokale tijd (Europe/Brussels) | om middernacht, zodra de klok via NTP gesynchroniseerd is | **blijft behouden** (dagstart in NVS). Herstart op een nieuwe dag zonder internet: telt verder tot de klok synchroniseert |
| Neerslagintensiteit | laatste 60 minuten, in mm/h | glijdend venster | gaat verloren (RAM), begint opnieuw bij 0 |
| Neerslag per dag/week/maand | in Home Assistant via de statistieken van "Neerslag totaal" (`total_increasing`) | — | geen verlies |

Zonder stroom telt het toestel geen kantelingen.
Het flashgeheugen slijt een beetje bij elke keer schrijven. De ESP32 verdeelt dat over het geheugen. Enkele duizenden
kantelingen per jaar zijn geen probleem.

## Hoe is er gekalibreerd?

### Windmeter
1. Met een tijdelijke meetversie van de firmware is elke sluiting van het contact met het tijdstip opgenomen.
2. De windmeter is met de hand 10 keer rondgedraaid, ongeveer 1 toer per seconde, en de sluitingen zijn geteld.
3. Met een elektrische luchtblazer is gecontroleerd dat de snelheid stabiel blijft en mee stijgt met de blazer
   (test 1.2 in het [testverslag](testverslag.md)).

De factor in km/h (`WIND_KMH_PER_HZ = 2.4`) komt uit het datablad. Die is niet vergeleken met een andere windmeter.

### Regenmeter
1. De trechter is opgemeten: 5,6 × 11,6 cm, dus een oppervlakte `A` van 65,0 cm².
2. Er is 100 ml water in de trechter gegoten. De kantelingen zijn geteld in de seriële log.
3. Neerslag in mm = `10 · V / A` (1 ml op 1 cm² = 10 mm). Per kanteling: `10 · V / (A · n)`.

### Windvaan
De ADC van de ESP32 heeft na kalibratie nog een fout tot ±60 mV (datasheet tabel 4-4). Het kleinste verschil
tussen twee richtingen is 30 mV. De tabel uit de datasheet is dus niet genoeg. Daarom is dit toestel zelf gemeten.
1. De vaan is in de standen gezet. Per stand zijn "Windvaan spanning" en "Windvaan weerstand" genoteerd
   (diagnosesensoren in Home Assistant en de seriële log).
2. De **gemeten** weerstanden staan in `VANE_OHM[]` in `sensors.cpp`. De firmware is daarna opnieuw geflasht.
3. Daarna is gecontroleerd dat de standen juist herkend worden. Op 18 december is dat nog eens gedaan, zie hieronder.

### Resultaten windvaan (17 december 2026)

| Stand | Datasheet (mV) | Dit toestel (mV) | In `VANE_OHM[]` (Ω) | Hoe? |
|---|---:|---:|---:|---|
| N | 2533 | 2622 | 38.680 | gemeten |
| NNO | 1308 | 1374 | 7.130 | gemeten |
| NO | 1487 | 1561 | 8.980 | gemeten |
| ONO | 270 | 300 | 1.001 | gemeten |
| O | 300 | 331 | 1.116 | gemeten |
| OZO | 212 | 241 | 787 | gemeten |
| ZO | 595 | 628 | 2.348 | gemeten |
| ZZO | 408 | 438 | 1.528 | gemeten |
| Z | 926 | 975 | 4.191 | gemeten |
| ZZW | 789 | 831 | 3.365 | gemeten |
| ZW | 2031 | 2121 | 17.980 | gemeten |
| WZW | 1932 | 2019 | 15.760 | berekend |
| W | 3046 | 3088 | 145.810 | gemeten |
| WNW | 2667 | 2742 | 49.190 | berekend |
| NW | 2859 | 2915 | 75.710 | gemeten |
| NNW | 2265 | 2355 | 24.910 | berekend |

- 13 standen zijn gemeten op de ESP32 zelf. N, O, Z en W zijn ook vergeleken met de letters op de windvaan.
- WZW, WNW en NNW zijn heel smal en niet gemeten. Ze zijn **berekend** uit de andere standen. Bij ZZO en OZO gaf dezelfde
  berekening een verschil van hoogstens 3 mV met de meting.
- De waarden in Ω zijn wat de ESP32 meet, met zijn eigen afwijking erbij. Een multimeter geeft dus andere waarden.
- Met de tabel uit de datasheet toonde dit toestel N als WNW, ONO als O en OZO als ONO. Met de nieuwe tabel zijn alle
  opgenomen metingen juist herkend.
- Controle op 18 december: de 8 hoofdstanden één voor één gezet, alle 8 juist herkend: N 2619 mV, NO 1559, O 330,
  ZO 626, Z 974, ZW 2118, W 3085, NW 2911. Dat is hoogstens 6 mV van de tabel, dus de tabel is niet aangepast.
  Ook ZZW, OZO en ZZO werden juist herkend.
- Deze tabel geldt alleen voor dit toestel. Kalibreer opnieuw als je de ESP32, R1 of de windvaan vervangt.

### Resultaten wind en regen

| Test | Referentie | Gemeten | Factor |
|---|---|---|---|
| Windmeter sluitingen per omwenteling (17 dec 2026) | 10 toeren met de hand | 20 sluitingen | 2 per omwenteling |
| Regenmeter, 100 ml (17 dec 2026, te snel gegoten) | 100 ml / 65,0 cm² (5,6 × 11,6 cm) = 15,4 mm | 48 kantelingen | 0,32 mm/kanteling |

Deze test is niet goed genoeg om de factor te veranderen. Het water werd te snel gegoten, tot ongeveer
1 kanteling per seconde. Dan loopt er water langs het bakje en telt het toestel te weinig. Met 0,2794 mm verwacht je
55 kantelingen, met 0,3 mm ongeveer 51. De firmware blijft op 0,2794 mm staan. De test is niet herhaald.

Bij de windmeter is elke sluiting met het tijdstip opgenomen. Een filtertijd van 5 tot 50 ms geeft telkens 20
sluitingen. De filter van 5 ms in de firmware is dus goed. Twee eerdere proeven met 20 toeren gaven ongeveer 45 in
plaats van 40 sluitingen. Waarschijnlijk zijn de toeren toen verkeerd geteld. De factor in km/h is niet vergeleken
met een andere windmeter.
