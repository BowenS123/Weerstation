# Testverslag

Datum: 16, 17 en 18 december 2026 · Firmwareversie: 1.0.0, met aanpassingen in `netmgr.cpp`, D22/D23 en de gekalibreerde windvaan · Tester: Bowen Liang

Bij elke test staan het resultaat (✔/✘) en de gemeten waarde. ◐ = deels getest.

**Opstelling op 16 december:** ESP32-devkit zonder sensoren, print of behuizing. Wind en regen zijn nagedaan met
een draadje. Home Assistant en Mosquitto draaiden in Docker op een laptop. De firmware is tijdens de testdag nog
aangepast. Daarom zijn 2.2, 2.3, 2.4, 2.7, 2.10, 2.11 en 3.3 op 18 december herhaald met het afgewerkte toestel.

**Na deze test, op 17 december:** de print is gesoldeerd en de pinnen zijn veranderd naar D22 (wind) en D23 (regen).
De eerste test met de echte sensoren staat in de [testlog van 17 december](bewijs/testlog-2026-12-17.md).
Op dezelfde avond zijn de windvaan, de windmeter en de regenmeter gekalibreerd of gecontroleerd, zie
[kalibratie.md](kalibratie.md).

**18 december:** buitentest op het dak met een powerbank, zie de [testlog van 18 december](bewijs/testlog-2026-12-18.md).

Bewijs: de testlogs van [16](bewijs/testlog-2026-12-16.md), [17](bewijs/testlog-2026-12-17.md) en [18 december](bewijs/testlog-2026-12-18.md).

## 1. Sensoren

| # | Test | Verwacht | Resultaat |
|---|---|---|---|
| 1.1 | Windmeter: 1 omwenteling met de hand | aantal pulsen = aantal sluitingen per omwenteling (zie kalibratie) | ✔ 17 dec: 10 omwentelingen = 20 pulsen, dus 2 per omwenteling |
| 1.2 | Windmeter: constant draaien (boormachine met lage snelheid of ventilator) | stabiele waarde, geen sprongen | ✔ 18 dec, met een elektrische luchtblazer. Run 1 (22:43 – 22:46:30): gemiddelde stijgt rustig (het is een gemiddelde over 60 s) en blijft dan op 38,2 – 38,6 – 38,0 km/u. Na het uitzetten zakt het naar 0,0 km/u (22:48:05). Run 2, 3 min (22:48:35 – 22:51:20): na 1 min stabiel tussen 32,1 en 33,4 km/u (7 metingen na elkaar), zonder sprongen. Run 3, hogere stand (22:52 – 22:53:40, vroeg gestopt omdat de blazer begon te verschuiven): 64,0 – 66,6 – 67,8 km/u, dus de waarde gaat mee omhoog met de blazer. Run 1 en 2 stonden op dezelfde stand. Het verschil (38 en 33 km/u) komt waarschijnlijk doordat de blazer niet op precies dezelfde plek stond. De km/u-waarde zelf is niet gecontroleerd (geen handwindmeter) |
| 1.3 | Windmeter: stilstand | 0,0 km/h na max. 60 s | ✔ 17 dec: na blazen binnen ongeveer een minuut terug naar 0,0 km/h |
| 1.4 | Contactdender: windmeter traag laten draaien (1 omw./s) | pulsen niet dubbel geteld | ✔ 17 dec: 10 omwentelingen in ongeveer 10 s, 20 pulsen en geen dubbele |
| 1.5 | Regenmeter: 10× handmatig kantelen | `rain_tips` +10, totaal +10 × mm/kanteling | ✔ 17 dec: 10 kantelingen, totaal van 7,54 naar 10,34 mm (10 × 0,2794 mm) |
| 1.6 | Regenmeter: gekend volume (kalibratie.md) | afwijking < 5 % | ◐ 17 dec: 100 ml gaf 48 kantelingen, met 0,2794 mm verwacht je er 55. Te snel gegoten. Niet herhaald. De firmware gebruikt de waarde uit het datablad (0,2794 mm per kanteling). Het tellen zelf werkt (zie 1.5) |
| 1.7 | Windvaan: alle 16 standen | juiste richting in HA, spanning ±5 % van tabel | ✔ 17 dec: 13 van de 16 standen gemeten en gekalibreerd (zie [kalibratie](kalibratie.md)). WZW, WNW en NNW zijn berekend. 18 dec (23:25 – 23:30): de 8 hoofdstanden één voor één gezet, alle 8 juist herkend: N 2619 mV, NO 1559, O 330, ZO 626, Z 974, ZW 2118, W 3085, NW 2911 (hoogstens 6 mV van de tabel, ruim binnen ±5 %). Van de tussenstanden werden ZZW (829 mV), OZO (239) en ZZO (436) gevonden en juist herkend. WZW, WNW, NNW, NNO en ONO werden met de hand niet gevonden: die zijn maar een paar graden breed en de vaan sprong er telkens overheen. Er werd nooit een verkeerde stand of "?" getoond |
| 1.8 | Windvaan: stekker uittrekken | richting "?" / onbekend, geen crash | ✔ 17 dec: GND-draad van de windvaan zat los in de Wago. Richting "?", geen herstart |
| 1.9 | Herstart (stroom eraf) | neerslag totaal en vandaag behouden | ✔ 7,54 mm behouden na herstart (nagebootste regen) |
| 1.10 | Nieuwe dag (toestel start of komt online op een nieuwe dag) | neerslag vandaag → 0, totaal ongewijzigd | ✔ 17 dec: gelukt toen het toestel de dag erna online kwam. ✘ 18 dec: niet naar 0 gegaan: de klok was niet gelijk gezet, want de laptophotspot gaf geen werkende DNS. Firmware verbeterd (NTP-reserveservers op IP-adres, herstart NTP, sensor "Klok gesynchroniseerd"). ✔ 18 dec 18:24: klok binnen 30 s gelijk, vandaag → 0,0 mm, totaal 32,41 mm behouden |

## 2. Wifi en hotspot

| # | Test | Verwacht | Resultaat |
|---|---|---|---|
| 2.1 | Eerste gebruik (flash wissen: `pio run -t erase` en opnieuw flashen) | hotspot verschijnt meteen | ✔ hotspot meteen open bij eerste start zonder instellingen (flash niet vooraf gewist) |
| 2.2 | Configuratie met smartphone zonder mobiele data | pagina opent, instellingen opslaan lukt | ✔ 18 dec: met de mobiele data uit opent de configuratiepagina op de telefoon en werkt ze. Eerder (16 dec) opende de pagina niet altijd vanzelf als de mobiele data aan stond. Dan moest je `http://192.168.4.1` typen |
| 2.3 | Fout wifi-wachtwoord invullen | hotspot blijft/komt terug, opnieuw invullen lukt | ✔ 18 dec: fout wachtwoord voor de laptophotspot ingevuld: "could not connect", de hotspot van het weerstation bleef open. Daarna het juiste wachtwoord ingevuld: om 18:51:19 opgeslagen, om 18:51:24 online en MQTT verbonden |
| 2.4 | Geldige instellingen | hotspot sluit, toestel online | ✔ online na opslaan. 17 dec opnieuw: van thuiswifi naar laptophotspot gezet, meteen weer verbonden met Home Assistant. 18 dec: na 2.3 binnen 5 s online, hotspot gesloten, MQTT meteen verbonden |
| 2.5 | Herstart na configuratie | verbindt zonder hotspot | ✔ verbindt zonder hotspot |
| 2.6 | Router 1 min uit | geen hotspot, automatisch herstel | ✔ 60 s onderbroken, vanzelf hersteld, geen hotspot (laptophotspot i.p.v. router) |
| 2.7 | Router > 2 min uit | hotspot na 2 min. Na terugkomst van de router herstelt het toestel binnen ~5 min | ✔ 18 dec (laptophotspot i.p.v. router): uit om 18:51:59, wifi weg 18:51:57, hotspot van het weerstation open om 18:53:57 (na 2 min). Laptophotspot weer aan om 18:55:00, nieuwe poging om 18:58:58, online en MQTT verbonden om 18:59:02 (4 min na terugkomst) |
| 2.10 | BOOT-knop 3 s | hotspot opent, sluit na 10 min | ✔ 18 dec: hotspot open rond 19:06, sluit vanzelf om 19:16:07 (na 10 min). Wifi, internet en Home Assistant bleven de hele tijd verbonden, geen herstart. Eerdere poging (18:28) mislukt door een herstart toen de USB van de laptop wegviel (zie 4.2) |
| 2.11 | Hotspot zonder wachtwoord proberen | verbinding geweigerd | ✔ 18 dec: met de telefoon verbinden met een fout wachtwoord wordt geweigerd |

## 3. Home Assistant

| # | Test | Verwacht | Resultaat |
|---|---|---|---|
| 3.1 | Eerste koppeling | apparaat + alle sensoren verschijnen met juiste eenheden | ✔ alle 13 sensoren zichtbaar met eenheid |
| 3.2 | Dashboard | drie meetgrootheden zichtbaar en worden elke 15 s bijgewerkt | ✔ wind en regen live bijgewerkt (nagebootst). Windrichting onbekend, windvaan nog niet aangesloten |
| 3.3 | Toestel uitschakelen | sensoren *niet beschikbaar* binnen ~1 min | ✔ 18 dec: ESP via USB in reset gehouden om 18:39:46, sensoren *niet beschikbaar* om 18:40:21 (na 35 s). Na loslaten na 2 s terug |
| 3.4 | Home Assistant herstarten | sensoren komen terug zonder ingreep | ✔ toestel meldt zijn sensoren vanzelf opnieuw aan |
| 3.5 | Mosquitto-add-on stoppen en starten | toestel herverbindt binnen 10 s | ✔ na 10 s opnieuw verbonden (tweede poging) |

## 4. Hardware en montage

| # | Test | Verwacht | Resultaat |
|---|---|---|---|
| 4.1 | Voeding: spanning 3V3-lijn onder belasting | 3,2–3,4 V | ✔ 18 dec: 3,4 V gemeten met de multimeter tussen 3V3 en GND, met de ESP32 aan en verbonden met wifi |
| 4.2 | Stroomverbruik gemiddeld / piek | | niet gemeten. 17 dec: aan de USB van de laptop viel de verbinding 2 keer weg zodra de hotspot startte, en de ESP32 herstartte. Andere kabel of voeding nog te testen |
| 4.4 | Wifi-signaal in de behuizing op de eindlocatie | > −75 dBm | ◐ 17 dec: −68 dBm via de thuiswifi, binnen. 18 dec op het dak via de laptophotspot: gemiddeld −69 dBm, één keer −80 dBm |

## 5. Buitentest: vergelijking met het weermodel

Op 18 december stond het weerstation 5 uur op een plat dak (12:37 – 17:39). De metingen zijn per uur vergeleken met
het weermodel van Open-Meteo voor Diepenbeek (10 m hoogte, open terrein). Details: [testlog van 18 december](bewijs/testlog-2026-12-18.md).

| Meting | Weerstation | Weermodel | Beoordeling |
|---|---|---|---|
| Gemiddelde wind | 2–4 km/h | 13–19 km/h | ✘ veel lager |
| Windstoten | 16–29 km/h | 25–39 km/h | ◐ 60–100 % van het model |
| Windrichting | meestal O/ONO (67°–133°) | Z/ZZO (148°–179°) | ✘ ongeveer 80° verschil |
| Regen | 0 kantelingen | 0,1 mm (minder dan 1 kanteling) | ✔ |
| Werking | 5 uur zonder herstart, wifi gemiddeld −70 dBm | — | ✔ |

### Conclusie

De elektronica en de software werken betrouwbaar buiten: geen herstarts, geen gaten in de data en een stabiele
wifi-verbinding. De verschillen bij de wind komen waarschijnlijk vooral door **de plaats** van het weerstation:

- Het station stond vlak tegen de muur van het huis en laag boven het dak. Daar staat het in de luwte. Zo wordt het
  gemiddelde lager en geven wervelingen korte, sterke windstoten.
- Vlak bij een muur waait de wind langs de muur. De windvaan volgt die afgebogen wind en niet de echte richting.
- Daarnaast is nog niet gecontroleerd of de "N" van de windvaan naar het noorden wijst, en of de factor 2,4 km/h
  per Hz klopt.

### Advies

1. Zet het weerstation **verder van het huis**: minstens 2 keer de hoogte van de muur. Zet het ook **hoger**,
   bijvoorbeeld op een langere mast.
2. Richt de "N" van de windvaan met een **kompas** naar het noorden. Zet een overblijvend verschil recht met
   `VANE_OFFSET_DEG` in `config.h`.
3. Controleer de windsnelheid met een **handwindmeter** of een test in de auto.
4. Herhaal daarna de vergelijking met het weermodel.
