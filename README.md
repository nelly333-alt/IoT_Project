# Smart Building - Provincie Antwerpen

Sensor en metadata verzameld, opgeslagen, gevisualiseerd en gerapporteerd, met het oog op EPBD/BACS-conformiteit.

## Doel

- Een architectuur uitwerken die als **Standaard** in meerdere gebouwen kan worden uitgerold.
- Die architectuur vertalen naar een werkende **PoC** met de bestaande LoRaWAN-gateway en sensoren.
- Alle data in een uniform dataformat opslaan, zodat Grafana en Power BI dezelfde bron gebruiken.
 
### Datastroom in het kort

1. **Sensoren** sturen hun meetwaarden via LoRa naar de LoRaWAN-gateway.
2. De gateway stuurt de data door naar **The Things Network (TTN)/ Chirpstack**, dat de LoRaWAN-berichten beheert.
3. **Node-RED** ontvangt de data van TTN/Chripstack via MQTT, decodeert en valideert ze en zet ze om naar het gemeenschappelijke dataformaat.
4. **Ms Fabric** leest uit Nodered om dan in de warehouse KQL data te bewaren.
5. **Grafana** Leest uit de warehouse voor operationele dashboards en alarmen.
6. **Power BI** maakt daarop de management en EPBD-rapporten.

### Scope van de PoC
| Onderdeel | Status |
|--- |---| 
|LoRa-sensoren en ESP32 -> gateway -> Chirpstack/TTN -> Node-RED -> Fabric -> Grafana  | werkend | 


## Team

| Naam          |        Rol                          |
|   ---         |        ---                          |
| [Kelvin]      | [hardware/firmware ESP32]           |
| [Nelly]       | [Ms Fabric] | 
| [Samuel]      | [Grafana en Nodered]                |
| [Jesse-James] | [Power BI]                          |
