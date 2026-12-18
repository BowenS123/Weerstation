# Testopstelling namaken (zonder sensoren)

Met deze stappen test je de ESP32 met Home Assistant zonder sensoren: ESP32 → wifi → MQTT → Home Assistant.
Wind en regen doe je na met een draadje. Hoe je de echte sensoren aansluit, staat in [bedrading.md](bedrading.md).

## Wat heb je nodig?

- ESP32-devkit (ESP32-WROOM-32) en een USB-**data**kabel
- Een jumperdraadje
- Een Windows-laptop met wifi, en een smartphone
- [Visual Studio Code](https://code.visualstudio.com/) met de extensie **PlatformIO IDE**
- [Docker Desktop](https://www.docker.com/products/docker-desktop/)

## 1. Firmware op de ESP32 zetten

1. Kopieer `firmware/include/secrets.example.h` naar `firmware/include/secrets.h`. Vul daarin een eigen
   hotspotwachtwoord van minstens 8 tekens in. Laat het voorbeeldbestand staan.
2. Open in VS Code de map **`firmware`** (de map met `platformio.ini`) en kies **Yes, I trust the authors**.
   In *Restricted Mode* werkt PlatformIO niet.
3. Sluit de ESP32 aan. Verschijnt er geen COM-poort, installeer dan de driver van de USB-chip (CH340 of CP210x).
4. Klik onderaan op **→** (Upload) en wacht op `SUCCESS`. De eerste keer duurt dit enkele minuten.
   Blijft het hangen op `Connecting...`, houd dan **BOOT** ingedrukt tot het schrijven begint.
5. Klik op het **stekkertje** (Serial Monitor) en druk op **EN/RST**.

Goed als je dit ziet: `[net] opening hotspot 'Weerstation-XXXXXX' (no WiFi credentials)`

## 2. Mosquitto en Home Assistant starten

1. Start Docker Desktop en wacht tot het draait. Poorten 1883 en 8123 moeten vrij zijn.
2. Open een terminal in de map `homeassistant/docker` en maak de MQTT-gebruiker aan. Kies zelf een wachtwoord:
   ```
   docker compose run --rm mosquitto mosquitto_passwd -c /mosquitto/data/passwd weerstation
   ```
3. Start alles:
   ```
   docker compose up -d
   ```
4. Open `http://localhost:8123`, kies **Create my smart home** en maak een account.
5. Ga naar **Settings → Devices & services → Add integration → MQTT** en vul in:

   | Veld | Waarde |
   |---|---|
   | Broker | `mosquitto` |
   | Port | `1883` |
   | Username | `weerstation` |
   | Password | het wachtwoord uit stap 2 |

   Laat de andere velden staan zoals ze zijn.

## 3. Laptop en ESP32 op hetzelfde netwerk

De ESP32 moet de laptop kunnen bereiken. Let op: met een tweede router in huis kunnen er twee netwerken zijn met
dezelfde naam (bijvoorbeeld `192.168.0.x` en `192.168.1.x`). Met de mobiele hotspot van de laptop heb je dat probleem niet:

1. **Instellingen → Netwerk en internet → Mobiele hotspot**.
2. Zet de netwerkband op **2,4 GHz** (niet op *Auto*) en schakel **energiebesparing** uit.
3. Zet de hotspot aan. De laptop heeft daarin normaal het adres `192.168.137.1`.
4. Windows Firewall moet inkomend verkeer op **TCP-poort 1883** toelaten.

## 4. ESP32 koppelen

1. Verbind je smartphone met `Weerstation-XXXXXX` (wachtwoord uit `secrets.h`) en zet mobiele data uit.
2. Open `http://192.168.4.1` en kies **Configure WiFi**.
3. Vul in en kies **Save**:

   | Veld | Waarde |
   |---|---|
   | Wifi en wachtwoord | die van de **laptophotspot** |
   | MQTT-broker | `192.168.137.1` |
   | MQTT-poort | `1883` |
   | MQTT-gebruiker | `weerstation` |
   | MQTT-wachtwoord | het wachtwoord uit deel 2 |

Goed als je in de log `[ha] MQTT connected` ziet, en daarna regels met `wifi=1 internet=1 ha=1`.
In Home Assistant staat nu onder **MQTT** het apparaat **Weerstation**.

## 5. Dashboard

1. **Settings → Dashboards → Add dashboard → New dashboard from scratch**, en open het.
2. **Potlood → drie puntjes → Raw configuration editor**.
3. Vervang alles door de inhoud van [dashboard.yaml](../homeassistant/dashboard.yaml) en kies **Save**.

Het dashboard heeft twee tabbladen:

| Tabblad | Wat zie je? |
|---|---|
| **Weer** | wind, windstoot, richting en regen van nu, grafieken van de laatste 24 uur, wind per uur (7 dagen), regen per uur en per dag |
| **Toestand** | internet, uptime en wifi-signaal (met de grens van −75 dBm) en de waarden voor de kalibratie |

De grafieken per uur en per dag gebruiken de statistieken van Home Assistant. Die zijn pas na ongeveer een uur gevuld.

## 6. Testen met een draadje

Verbind de pin telkens kort met **GND**. Gebruik nooit 5 V. Zit de ESP32 al in de print? Gebruik dan J1-1 (regen),
J1-2 (wind) en J1-4 (GND).

Op 16 december was de test nog met D25 en D26. Sinds 17 december gebruikt de firmware D22 en D23, zoals op de print.

| Pin | Doet dit na | Verwacht (binnen 15 s) |
|---|---|---|
| **D23** | regenmeter | ongeveer 0,28 mm per kanteling erbij |
| **D22**, meermaals snel | windmeter | windsnelheid en windstoot stijgen, en zakken na een minuut weer |

Een los draadje maakt bij elke tik vaak meerdere contacten (dender). De teller telt dan meer dan je tikt. De windrichting blijft onbekend of
toont een willekeurige waarde, want er is geen windvaan aangesloten.

![Dashboard tijdens de test met een draadje (16 december)](fotos/dashboard-16dec.png)

## Stoppen en wissen

- Stoppen, gegevens blijven bewaard: `docker compose down`
- De testregen wissen: zie "Alles wissen" in de [handleiding](handleiding.md).

Werkt iets niet? Kijk bij "Problemen oplossen" in de [handleiding](handleiding.md).
