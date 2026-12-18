# Netwerk, hotspot en herconfiguratie

## Drie aparte toestanden

| Toestand | Hoe gecontroleerd | Interval | Zichtbaar als |
|---|---|---|---|
| Wifi verbonden | `WiFi.isConnected()` | continu | seriële log `wifi=1`, statusled |
| Internet bereikbaar | TCP-verbinding naar 1.1.1.1:53, anders 8.8.8.8:53 (time-out 3 s) | elke 60 s | sensor "Internet" in HA, log `internet=1` |
| Klok gelijk gezet | NTP: pool.ntp.org, en als reserve twee servers op IP-adres (time.google.com 216.239.35.0, time.cloudflare.com 162.159.200.1) die ook zonder DNS werken. Na 5 min zonder tijd start NTP opnieuw | bij verbinden | sensor "Klok gesynchroniseerd" in HA |
| Home Assistant bereikbaar | MQTT-broker verbonden (broker draait op/naast HA). HA meldt eigen herstart via `homeassistant/status` | herverbinden elke 10 s | apparaat "beschikbaar" in HA, log `ha=1` |

Waarom geen ping? Voor een TCP-verbinding is geen extra bibliotheek nodig. Ze werkt ook op netwerken die pings
blokkeren. Het toestel probeert twee servers van verschillende bedrijven. Werkt één server niet, dan denkt het toestel
dus niet meteen dat het internet weg is.

## Wanneer verschijnt de hotspot?

| Situatie | Wachttijd | Gedrag |
|---|---|---|
| Eerste gebruik, geen wifi-instellingen | meteen | hotspot |
| Fout wachtwoord / netwerk onbekend | 30 s na opstart | hotspot |
| Wifi valt weg tijdens werking | 2 min (ESP32 probeert intussen zelf te herverbinden) | hotspot |
| Wifi werkt maar internet is weg | 15 min | hotspot, wifi-verbinding blijft actief (MQTT naar lokale HA blijft werken) |
| Configuratieknop (BOOT) 3 s ingedrukt | meteen | hotspot, sluit zelf na 10 min als wifi werkt |

Is de wifi korter dan 2 minuten weg, dan opent de hotspot dus **niet**.
Alle tijden staan in `firmware/include/config.h`.

## Hotspot

- Naam: `Weerstation-XXXXXX` (laatste 6 tekens van het MAC-adres)
- Wachtwoord: `AP_PASSWORD` uit `firmware/include/secrets.h` (niet in GitHub, standaardwaarde zie `secrets.example.h`)
- Configuratiepagina: verschijnt automatisch (captive portal) of via `http://192.168.4.1`. Werkt volledig
  zonder internet.
- Op de pagina: "Configure WiFi" → netwerk kiezen, wachtwoord invullen, MQTT-gegevens invullen → Save.
  Het MQTT-wachtwoord leeg laten = ongewijzigd laten.

## Na het opslaan / herstel

- Geldige instellingen → verbinding → **hotspot sluit**, instellingen staan in NVS en blijven na herstart.
- Ongeldige instellingen → hotspot **blijft open**, opnieuw proberen.
- Hotspot open omdat de wifi weg is → om de 5 minuten sluit de hotspot ongeveer 20 seconden. Het toestel probeert dan
  de opgeslagen wifi opnieuw. Is er een smartphone met de hotspot verbonden, dan gebeurt dit **niet**. Zo kun je
  rustig alles invullen.
- Tussen die pogingen zoekt de ESP32 niet naar wifi. Hij heeft maar één radio. Zoekt hij toch, dan kan een smartphone
  moeilijk verbinden met de hotspot.
- Hotspot open door internetverlies → sluit zodra internet weer bereikbaar is.

## Statusled (GPIO2)

De led toont in welke toestand het toestel is. Wat elk knipperpatroon betekent, staat in de
[handleiding](handleiding.md#knoppen-en-led).

## Toestandsdiagram

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Verbinden: opstart
    Verbinden --> Online: verbonden
    Verbinden --> Hotspot: 30 s mislukt
    Online --> Hotspot: storing of knop
    Hotspot --> Online: hersteld
    Hotspot --> Herpoging: elke 5 min
    Herpoging --> Online: verbonden
    Herpoging --> Hotspot: 20 s mislukt
```

| Pijl | Wanneer precies |
|---|---|
| Verbinden → Hotspot | na 30 s niet verbonden, of er zijn nog geen instellingen |
| Online → Hotspot | wifi langer dan 2 min weg, internet langer dan 15 min weg, of de knop 3 s ingedrukt |
| Hotspot → Online | geldige instellingen opgeslagen, internet terug (wifi bleef verbonden), of 10 min voorbij als de hotspot met de knop geopend is |
| Hotspot → Herpoging | elke 5 min, alleen als niemand met de hotspot verbonden is |

## Metingen bij netwerkproblemen

De ESP32 telt de pulsen met interrupts. Daarom blijft hij meten als het netwerk weg is. Je ziet de metingen dan nog in
de seriële log. De regen blijft geteld, want het totaal staat in het flashgeheugen (NVS). De wind tijdens een storing
komt niet in Home Assistant. Na de storing zie je weer de nieuwe waarden.

Bekend probleem: is het internet weg, dan kan de windstoot te hoog zijn. Zie de [README](../README.md).
