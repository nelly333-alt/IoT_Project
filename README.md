Teams repository: https://apbe.sharepoint.com/:f:/s/IOTProject-SmartbuildingsIoT/cgqH7ZlqUGrgRJcgrsyIpJznEgUBQhUMucb9oKH4v6UxDygk9A
# Smart Building – Provincie Antwerpen

Proof of Concept voor het verzamelen, opslaan, visualiseren en rapporteren van sensordata en metadata van gebouwen, met het oog op conformiteit met **EPBD** (Energy Performance of Buildings Directive) en **BACS** (Building Automation and Control Systems).

## Doelstellingen

- Een architectuur uitwerken die als **standaard** in meerdere gebouwen kan worden uitgerold.
- Deze architectuur vertalen naar een werkende **PoC** met de bestaande LoRaWAN-gateway en sensoren.
- Alle data opslaan in een **uniform dataformaat**, zodat Grafana en Power BI dezelfde bron gebruiken.

## Architectuur

```mermaid
flowchart LR
    A[LoRa-sensoren<br/>en ESP32] -->|LoRa| B[LoRaWAN-gateway]
    B --> C[ChirpStack]
    C -->|MQTT| D[Node-RED]
    D --> E[(Microsoft Fabric<br/>Data Warehouse)]
    E --> F[Grafana]
    E --> G[Power BI]
```

### Datastroom

1. **Sensoren** sturen hun meetwaarden via LoRa naar de LoRaWAN-gateway.
2. De **gateway** stuurt de data door naar **ChirpStack**, dat de LoRaWAN-berichten beheert.
3. **Node-RED** ontvangt de data van ChirpStack via MQTT, decodeert en valideert ze en zet ze om naar het gemeenschappelijke dataformaat.
4. **Microsoft Fabric** haalt de data op uit Node-RED en bewaart ze in het data warehouse.
5. **Grafana** leest uit het warehouse en toont operationele dashboards en alarmen.
6. **Power BI** bouwt daarop de management- en EPBD-rapporten.

## Team

| Naam          |        Rol                          |
|   ---         |        ---                          |
| [Kelvin]      | [hardware/firmware ESP32]           |
| [Nelly]       | [database/TimeScaleDB en Ms Fabric] | 
| [Samuel]      | [Grafana en Nodered]                |
| [Jesse-James] | [Power BI en EPBD/BACS conformiteit]                          |
| Naam        | Rol                   |
|-------------|-----------------------|
| Kelvin      | Hardware              |
| Nelly       | Data Warehouse        |
| Samuel      | Grafana en Node-RED   |
| Jesse-James | Power BI              |

# Toegang tot de services

Alle services draaien op de server (`10.160.10.2`) en zijn bereikbaar via één SSH-tunnel. Dankzij `LocalForward` open je ze daarna op `localhost`.

> **Vereiste:** `10.160.10.2` is een privé-IP. Je moet op het schoolnetwerk zitten of via VPN verbonden zijn.

## 1. SSH-config instellen

Voer uit in PowerShell op je eigen computer:

```powershell
mkdir $env:USERPROFILE\.ssh -ErrorAction SilentlyContinue
notepad $env:USERPROFILE\.ssh\config
```

Bestaat het bestand nog niet, kies dan **Ja** om het aan te maken. Controleer dat het bestand `config` heet en niet `config.txt`.

Voeg dit toe:

```ssh-config
Host smartbuilding
    HostName 10.160.10.2
    User root
    IdentityFile ~/.ssh/id_ed25519
    ServerAliveInterval 30
    ExitOnForwardFailure yes

    # Grafana
    LocalForward 3000 localhost:3000
    # Node-RED
    LocalForward 1880 localhost:1880
    # ChirpStack
    LocalForward 8080 localhost:8080
    # MQTT (optioneel)
    LocalForward 1883 localhost:1883
```

## 2. Tunnel starten

```powershell
ssh -N smartbuilding
```

Laat dit venster open staan zolang je de services gebruikt. Stoppen kan met `Ctrl + C`.

> Een tweede sessie openen met `ssh smartbuilding` mislukt. De poorten zijn dan al bezet en `ExitOnForwardFailure yes` breekt de verbinding af. Gebruik voor een gewone shell:
> `ssh -o ClearAllForwardings=yes smartbuilding`

