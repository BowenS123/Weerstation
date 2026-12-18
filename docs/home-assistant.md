# Home Assistant

## Gekozen integratiemethode: MQTT met discovery

- **Waarom MQTT en niet ESPHome?** De hotspot moet ook openen als het *internet* lang weg is. Het toestel
  moet ook wifi, internet en Home Assistant apart controleren. ESPHome opent zijn hotspot alleen als de wifi weg is.
  Met eigen firmware bepalen we dat zelf.
- **Discovery:** de ESP32 meldt zelf al zijn sensoren aan. Geen YAML in `configuration.yaml` nodig.
- **Beschikbaarheid:** "Last Will" zet het apparaat op *niet beschikbaar* als het toestel wegvalt.

## Installatie

Deze stappen zijn voor Home Assistant OS. Gebruik je Docker, volg dan [testopstelling.md](testopstelling.md).

1. **MQTT-broker:** Instellingen → Add-ons → Add-on store → *Mosquitto broker* → installeren en starten.
2. **Gebruiker:** Instellingen → Personen → Gebruikers → nieuwe gebruiker, bv. `weerstation`
   (alleen voor MQTT, geen beheerder).
3. **Integratie:** Instellingen → Apparaten & diensten → *MQTT* wordt automatisch gevonden → Configureren.
4. **Toestel koppelen:** verbind met hotspot `Weerstation-XXXXXX` → "Configure WiFi" → wifi kiezen en bij
   *MQTT-broker* het IP-adres van Home Assistant invullen, poort `1883`, gebruiker en wachtwoord uit stap 2.
5. Na ±15 s verschijnt onder Instellingen → Apparaten → MQTT het apparaat **Weerstation** met alle sensoren.
6. **Dashboard:** zie `homeassistant/dashboard.yaml` (instructies bovenaan het bestand).

## Sensoren

| Entity-id | Eenheid | Opmerking |
|---|---|---|
| `sensor.weerstation_windsnelheid` | km/h | gemiddelde 60 s, eenheid aanpasbaar naar m/s in de entiteitsinstellingen |
| `sensor.weerstation_windstoot` | km/h | hoogste 3 s-gemiddelde in 60 s |
| `sensor.weerstation_windrichting` | ° | 0 = N, 90 = O, *onbekend* als de vaan niet leesbaar is |
| `sensor.weerstation_windrichting_kompas` | — | N, NNO, NO, … |
| `sensor.weerstation_neerslag_vandaag` | mm | reset om middernacht |
| `sensor.weerstation_neerslag_totaal` | mm | basis voor dag/maand-statistieken |
| `sensor.weerstation_neerslagintensiteit` | mm/h | laatste 60 min |
| `binary_sensor.weerstation_internet` | — | diagnose |
| `binary_sensor.weerstation_klok_gesynchroniseerd` | — | diagnose: *aan* = de klok is gelijk gezet via NTP. Alleen dan gaat "Neerslag vandaag" om middernacht naar 0 |
| `sensor.weerstation_wifi_signaal` | dBm | diagnose |
| `sensor.weerstation_uptime` | s | diagnose, daalt naar 0 = herstart |
| `sensor.weerstation_windvaan_spanning` / `_weerstand` | mV / Ω | diagnose, voor kalibratie |
| `sensor.weerstation_regenmeter_kantelingen` | — | diagnose, voor kalibratie |

Heten de entity-id's anders (bv. `_2` achteraan na een herinstallatie), pas ze aan in `dashboard.yaml`.

## Gedrag bij verbindingsverlies en herstel

| Gebeurtenis | Wat zie je in HA |
|---|---|
| Toestel valt uit / wifi weg | na max. ~45 s (keepalive 30 s × 1,5) worden alle sensoren *niet beschikbaar* |
| Internet weg, wifi en HA ok | metingen blijven binnenkomen, "Internet" = *los* |
| Herstel | binnen 10 s na wifi-herstel opnieuw verbonden, sensoren weer beschikbaar |
| Home Assistant herstart | toestel stuurt discovery opnieuw zodra HA "online" meldt |
| Broker-adres gewijzigd | via de hotspot (knop 3 s) opnieuw invullen |

Handmatige test van de MQTT-berichten: Instellingen → Apparaten & diensten → MQTT → Configureren →
"Luisteren naar een topic": `weerstation/#`.

## Wat bewaart Home Assistant?

Home Assistant bewaart de metingen in een database. In de testopstelling met Docker staat die in het volume
`homeassistant_config` op de pc, niet in GitHub.

| Wat | Hoe lang (standaard) |
|---|---|
| Alle metingen (om de 15 s), in **Geschiedenis** | 10 dagen |
| Statistieken per uur (gemiddelde, minimum, maximum, regen per dag/maand) | altijd |

Staat Home Assistant uit, dan komt er niets binnen. Het weerstation bewaart in die tijd alleen de regen.
