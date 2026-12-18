# Handleiding weerstation

Voor wie het weerstation instelt en gebruikt. Technische uitleg staat in
[netwerk-en-hotspot.md](netwerk-en-hotspot.md) en [home-assistant.md](home-assistant.md).

## Wat heb je nodig?

- Het weerstation met de firmware erop (zie [README](../README.md))
- Een USB-voeding van 5 V, minstens 1 A, en een goede USB-kabel
- Een **2,4 GHz**-wifinetwerk. De ESP32 ziet geen 5 GHz-netwerken.
- Home Assistant met een MQTT-broker (Mosquitto), bereikbaar vanaf **hetzelfde netwerk**
- Een smartphone of laptop om de instellingen in te vullen

Hou deze gegevens klaar:

| Gegeven | Waar vind je het? |
|---|---|
| Wachtwoord van de hotspot | `AP_PASSWORD` in `firmware/include/secrets.h` |
| Naam en wachtwoord van je wifi | je router |
| IP-adres van de MQTT-broker | het toestel waarop Mosquitto draait |
| MQTT-gebruiker en -wachtwoord | zelf gekozen bij het instellen van Mosquitto |

## Eerste keer instellen

1. Sluit de voeding aan. Zonder opgeslagen wifi opent het weerstation meteen zijn hotspot en knippert de led snel.
2. Verbind je smartphone met **`Weerstation-XXXXXX`** en vul het hotspotwachtwoord in. Meldt je smartphone
   "geen internet", kies dan om toch verbonden te blijven.
3. De configuratiepagina opent soms vanzelf. Gebeurt dat niet, typ dan in de browser **`http://192.168.4.1`**
   (dus `http`, niet `https`).
4. Kies **Configure WiFi**, selecteer je netwerk en vul het wifi-wachtwoord in.
5. Vul de MQTT-gegevens in: broker (IP-adres), poort `1883`, gebruiker en wachtwoord.
6. Kies **Save**. Lukt de verbinding, dan sluit de hotspot en verdwijnt de pagina. Dat is normaal.
7. Kijk in Home Assistant bij **Instellingen → Apparaten & diensten → MQTT**. Daar staat nu **Weerstation**.

![Voorbeeld van de configuratiepagina: startpagina en invulscherm](fotos/configuratiepagina-voorbeeld.png)

*Dit is een voorbeeld, gemaakt met de HTML uit de code. De namen van de netwerken zijn verzonnen. Op je eigen
smartphone kan de pagina er iets anders uitzien.*

Hoe je het dashboard toevoegt, lees je in deel 5 van [testopstelling.md](testopstelling.md).

![Dashboard van het weerstation in Home Assistant](fotos/dashboard.png)

*Eerste versie van het dashboard, tijdens een test op 16 december 2026. Wind en regen zijn nagedaan met een draadje. De windvaan
was nog niet aangesloten. Daarom is de windrichting onbekend.*

## Hoe werkt de configuratiepagina (captive portal)?

Een captive portal is een pagina die vanzelf verschijnt als je met een wifinetwerk verbindt, zoals in een hotel.
De pagina staat **op de ESP32 zelf** en heeft dus geen internet nodig.

1. De ESP32 maakt een eigen wifinetwerk en krijgt daarin het adres `192.168.4.1`.
2. Na het verbinden controleert je smartphone of er internet is. Hij vraagt daarvoor een bekende testpagina op.
3. De **DNS-server** op de ESP32 beantwoordt elke naam met zijn eigen adres. De vraag komt dus bij de ESP32 uit.
4. De **webserver** op de ESP32 stuurt de smartphone door (HTTP 302) naar `http://192.168.4.1`.
5. De smartphone merkt dat hij niet het verwachte antwoord kreeg en toont de aanmeldpagina of een melding.

```mermaid
sequenceDiagram
    participant S as Smartphone
    participant D as DNS-server op ESP32
    participant W as Webserver op ESP32
    S->>D: Waar is de testpagina?
    D-->>S: Op 192.168.4.1
    S->>W: Geef de testpagina
    W-->>S: Ga naar http://192.168.4.1 (HTTP 302)
    S->>S: Toont de configuratiepagina
```

De smartphone beslist zelf of hij de pagina toont. Soms doet hij dat niet, bijvoorbeeld door mobiele data, een VPN
of privé-DNS. Ook als je eerder koos om "toch verbonden" te blijven, kan de pagina wegblijven. Typ dan zelf `http://192.168.4.1`. Met `https` werkt het niet, want de
ESP32 heeft geen certificaat.

Na **Save** bewaart de ESP32 de gegevens in zijn flashgeheugen en probeert hij te verbinden. Lukt dat, dan sluit de
hotspot. Lukt het niet, dan blijft de hotspot open om het opnieuw te proberen.

Dit gebeurt met de bibliotheek [WiFiManager](https://github.com/tzapu/WiFiManager). Wanneer de hotspot opent en
sluit, staat in [netwerk-en-hotspot.md](netwerk-en-hotspot.md).

## Instellingen later wijzigen

1. Houd de knop **BOOT** 3 seconden ingedrukt terwijl het weerstation werkt. De hotspot opent.
2. Volg de stappen 2 tot 6 hierboven. Laat je het MQTT-wachtwoord leeg, dan blijft het oude bewaard.

Werkt de wifi, dan sluit deze hotspot vanzelf na 10 minuten.
Het weerstation onthoudt **één** wifinetwerk: een nieuw netwerk vervangt het vorige.

## Knoppen en led

| Knop | Gevolg |
|---|---|
| **BOOT**, 3 s | opent de configuratiepagina |
| **EN/RST**, kort | herstart, alle instellingen en de regenteller blijven bewaard |

| Led | Betekenis |
|---|---|
| traag knipperen | verbinden met wifi |
| snel knipperen | hotspot is open |
| aan | verbonden, internet werkt |
| aan, om de 4 s kort uit | verbonden, maar geen internet |

## Wat gebeurt er bij een storing?

| Situatie | Gedrag |
|---|---|
| Wifi korter dan 2 minuten weg | verbindt vanzelf opnieuw, geen hotspot |
| Wifi langer dan 2 minuten weg | hotspot opent. Om de 5 minuten een nieuwe poging, zolang niemand met de hotspot verbonden is |
| Internet langer dan 15 minuten weg | hotspot opent. Home Assistant krijgt nog metingen als de broker op hetzelfde netwerk staat |
| Broker weg | nieuwe poging om de 10 seconden |
| Stroom weg | neerslagtotaal en instellingen blijven bewaard |

Het weerstation blijft altijd meten. De wind tijdens een storing stuurt het later niet meer door.

## Problemen oplossen

| Probleem | Oplossing |
|---|---|
| Je wifi staat niet in de lijst | Het netwerk zendt alleen op 5 GHz uit. Zet 2,4 GHz aan. |
| `Weerstation-XXXXXX` is niet zichtbaar | Houd BOOT 3 s ingedrukt, of wacht een halve minuut: bij een nieuwe poging is de hotspot ongeveer 20 s weg. |
| Verbinden met de hotspot mislukt | Laat je smartphone het netwerk vergeten en typ het wachtwoord opnieuw. |
| De pagina opent niet | Zet mobiele data en VPN uit en typ `http://192.168.4.1` zelf in. |
| Online, maar niets in Home Assistant | Controleer het IP-adres van de broker, de MQTT-gegevens en de firewall (poort 1883). Broker en weerstation moeten op hetzelfde netwerk zitten. |
| Thuiswifi werkt, maar Home Assistant niet | Misschien heb je twee routers met dezelfde wifinaam. Begint het adres van het weerstation anders dan dat van de broker (bv. `192.168.0.x` en `192.168.1.x`), dan zitten ze in een ander netwerk. Gebruik de laptophotspot, of verbind de broker met de eerste router. |
| Sensoren zijn *niet beschikbaar* | Het weerstation of de broker staat uit, of de wifi is weg. |
| "Neerslag vandaag" gaat niet naar 0 om middernacht | Kijk naar "Klok gesynchroniseerd" op het tabblad Toestand. Staat die op *uit*, dan kan het weerstation de tijd niet ophalen. Controleer of het netwerk internet heeft. |
| Windrichting is *onbekend* | De windvaan is niet (goed) aangesloten, zie [bedrading.md](bedrading.md). |
| Het toestel herstart of USB valt weg, vooral als de hotspot start | Gebruik een kortere USB-kabel en een voeding van minstens 1 A. Steek de kabel rechtstreeks in de laptop, niet in een hub. |

## Alles wissen

Dit wist wifi, MQTT-gegevens **en de regenteller**. Doe dit ook als je regen hebt nagedaan met een draadje.
Voer deze commando's uit in de map `firmware`. Stel het weerstation daarna opnieuw in.

```
pio run -t erase
pio run -t upload
```

De kalibratie van de windvaan staat in de code, dus die blijft. De oude metingen staan nog wel in Home Assistant.
Wis die in Home Assistant bij **Ontwikkelaarshulpmiddelen → Statistieken**, of begin met een nieuwe Home Assistant.

## Plaatsen en ophangen

1. Zet de print vast in de doos en trek zacht aan elke draad. Geen enkele mag loskomen.
2. Draai de wartels vast. Laat ze naar beneden of opzij wijzen, zodat er geen regen in loopt.
3. Richt de **N** van de windvaan naar het noorden, met een kompas. Lukt dat niet, zet de afwijking dan in
   `VANE_OFFSET_DEG` in `firmware/include/config.h` (bv. 90 als de "N" naar het oosten wijst) en flash opnieuw.
4. Zet de regenmeter waterpas. Boven de opening mag niets hangen, ook de windvaan of de arm niet: kijk recht van
   boven en zorg dat je de hele opening ziet. Anders houdt de vaan regen tegen, of druppelt er extra water in.
5. Kijk in Home Assistant naar **Wifi-signaal**. Het moet beter zijn dan **−75 dBm** (−60 is goed, −80 te zwak).

## Testen zonder eigen Home Assistant (Docker)

In [homeassistant/docker](../homeassistant/docker/compose.yaml) staat een testopstelling met Mosquitto en
Home Assistant voor op een pc. Het volledige stappenplan staat in [testopstelling.md](testopstelling.md).

- In Home Assistant is de broker `mosquitto`. Op het weerstation vul je het **IP-adres van de pc** in.
- Via de mobiele hotspot van een Windows-laptop is dat adres normaal `192.168.137.1`. Zet de hotspot op
  **2,4 GHz** en schakel de energiebesparing ervan uit.
- Gebruik dit alleen om te testen. Het werkt niet als de pc uitstaat of slaapt.
- Laat de laptop niet slapen zolang hij aan de lader hangt: `powercfg /change standby-timeout-ac 0`.
  Zet het daarna terug, bijvoorbeeld op 5 minuten: `powercfg /change standby-timeout-ac 5`.
- Stop Home Assistant met `docker compose down`, **zonder** `-v`. Met `-v` wis je ook alle metingen.
