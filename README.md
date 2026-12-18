# Slim weerstation – ESP32 + Home Assistant

Dit weerstation meet wind, windrichting en regen met de sensoren van de HD0202-set. Een ESP32 leest de sensoren
uit en stuurt de metingen via MQTT naar Home Assistant. Is er geen verbinding, dan opent het toestel een eigen
wifi-hotspot met een wachtwoord. Daar stel je de wifi opnieuw in.

```mermaid
flowchart LR
    S["Sensoren HD0202<br/>windmeter, windvaan, regenmeter"] --> E[ESP32]
    E -- "wifi + MQTT" --> B["MQTT-broker<br/>(Mosquitto)"]
    B --> H["Home Assistant<br/>(dashboard)"]
    E -. "geen verbinding" .-> P["Eigen hotspot<br/>met configuratiepagina"]
    P -. "smartphone stelt wifi in" .-> E
```

De waarden van de sensoren komen uit de datasheet `HD0202_all.pdf`. Die staat niet in deze repository.

## Mappenstructuur

| Map | Inhoud |
|---|---|
| `firmware/` | PlatformIO-project (Arduino-framework). Code en commentaar in het Engels |
| `homeassistant/` | dashboard (`dashboard.yaml`), testopstelling met Docker (`docker/`) |
| `hardware/` | schema (`schema.svg`), layout gaatjesprint, BOM (`BOM.xlsx`, ook als `.csv`/`.md`) |
| `docs/` | documentatie, zie de tabel hieronder |

**Gaatjesprint.** De print is een gaatjesprint. De ESP32-ontwikkelmodule zit op vrouwelijke pinheaders op de print.
Daarom zijn er geen Gerber- of boorbestanden. Om de print na te maken gebruik je [schema.svg](hardware/schema.svg),
[layout-gaatjesprint.svg](hardware/layout-gaatjesprint.svg) en de [BOM](hardware/BOM.md). De SVG-bestanden zijn
bewerkbaar met bijvoorbeeld Inkscape of een teksteditor.

## Documentatie

| Document | Voor wie | Waarover |
|---|---|---|
| [Handleiding](docs/handleiding.md) | gebruiker | instellen, led en knoppen, storingen, problemen oplossen |
| [Bedrading](docs/bedrading.md) | wie het nabouwt | print, pinnen, RJ11-aansluitingen, voeding |
| [Kalibratie](docs/kalibratie.md) | wie het nabouwt | formules, windvaantabel, gemeten waarden |
| [BOM](hardware/BOM.md) | wie het nabouwt | onderdelenlijst |
| [Netwerk en hotspot](docs/netwerk-en-hotspot.md) | technisch | wanneer de hotspot opent en sluit, toestandsdiagram |
| [Home Assistant](docs/home-assistant.md) | technisch | MQTT, sensoren, wat Home Assistant bewaart |
| [Testopstelling](docs/testopstelling.md) | tester | testen zonder sensoren, met Docker op een pc |
| [Testverslag](docs/testverslag.md) | tester | alle testen en hun resultaat |
| [Testlogs](docs/bewijs/) | tester | de logs achter het testverslag (16, 17 en 18 december) |

## Snel starten

Nog geen sensoren? Volg [docs/testopstelling.md](docs/testopstelling.md) om de ESP32 met Home Assistant te testen.

1. **Bedrading:** volg [docs/bedrading.md](docs/bedrading.md). Controleer eerst de RJ11-pinnen met een multimeter.
2. **Firmware bouwen en flashen** ([PlatformIO](https://platformio.org/), VS Code-extensie of CLI):
   ```
   cd firmware
   cp include/secrets.example.h include/secrets.h   # hotspotwachtwoord invullen
   pio run -t upload
   pio device monitor
   ```
   Op Windows kan de build mislukken door te lange paden. Zet het project dan in een korte map (bv. `C:\ws\`).
3. **Home Assistant:** installeer de Mosquitto-add-on en MQTT-integratie, zie [docs/home-assistant.md](docs/home-assistant.md).
4. **Wifi + MQTT instellen:** verbind met de hotspot `Weerstation-XXXXXX` en vul wifi en MQTT-broker in,
   zie [docs/handleiding.md](docs/handleiding.md). Alleen 2,4 GHz-wifi.
5. **Dashboard:** plak [homeassistant/dashboard.yaml](homeassistant/dashboard.yaml) in de ruwe configuratie-editor.
6. **Kalibreren en testen:** [docs/kalibratie.md](docs/kalibratie.md) en [docs/testverslag.md](docs/testverslag.md).

## Afhankelijkheden (vastgepind in `platformio.ini`)

| Onderdeel | Versie |
|---|---|
| PlatformIO platform `espressif32` | 6.9.0 (Arduino-ESP32 2.0.17) |
| tzapu/WiFiManager | 2.0.17 |
| knolleary/PubSubClient | 2.8 |
| Bord | ESP32-WROOM-32 devkit (`esp32dev`), 4 MB flash |

## Ontwerpkeuzes in het kort

- **MQTT en niet ESPHome:** de hotspot moet ook openen als het *internet* lang weg is en de wifi nog werkt. Het
  toestel moet wifi, internet en Home Assistant ook apart controleren. ESPHome kan dat niet standaard.
- **Meten zonder netwerk:** de ESP32 telt de pulsen met interrupts. De regenteller staat in het flashgeheugen (NVS).
- **Geen wachtwoorden in Git:** de wifi- en MQTT-gegevens vul je in via de hotspot. Het wachtwoord van de hotspot
  staat in `secrets.h`. Git slaat dat bestand over.

## Bekende problemen

- Is het internet weg, dan kan de controle van het internet het meten enkele seconden ophouden. De pulsen gaan niet
  verloren, maar de windstoot kan dan te hoog zijn.
- Op 17 december viel de USB-verbinding met de laptop telkens weg zodra de hotspot startte, en de ESP32 herstartte.
  Waarschijnlijk zakt de voeding dan even in. De oorzaak is nog niet zeker. Gebruik een korte, goede USB-kabel en
  een voeding van minstens 1 A.

## Status

| Onderdeel | Status |
|---|---|
| Firmware compileert | ✔ |
| Getest op ESP32 zonder sensoren | ✔ wifi, hotspot en Home Assistant, zie [testverslag](docs/testverslag.md) |
| Getest met sensoren | ✔ wind, regen en windvaan werken, zie [testverslag](docs/testverslag.md) |
| Kalibratie eigen toestel | deels: windvaan klaar. Windmeter geeft 2 pulsen per toer, km/h nog niet vergeleken. Regenmeter gebruikt de waarde uit het datablad, de test met water is niet herhaald (zie [kalibratie](docs/kalibratie.md)) |
| Gaatjesprint gesoldeerd | ✔ gemeten en getest met de sensoren (zie [bedrading](docs/bedrading.md)) |
| Montage in behuizing | deels: de print past, zie [foto](docs/fotos/print-in-behuizing.jpg) |
| Buitentest | ✔ 18 december, 5 uur op het dak met een powerbank, zie [testlog 18 december](docs/bewijs/testlog-2026-12-18.md) |
