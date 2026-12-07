
# Smart Building – Provincie Antwerpen

Proof of Concept voor het verzamelen, opslaan, visualiseren en rapporteren van sensordata en metadata van gebouwen, met het oog op conformiteit met **EPBD** (Energy Performance of Buildings Directive) en **BACS** (Building Automation and Control Systems).

## Doelstellingen

- Een architectuur uitwerken die als **standaard** in meerdere gebouwen kan worden uitgerold.
- Deze architectuur vertalen naar een werkende **PoC** met de bestaande LoRaWAN-gateway en sensoren.
- Alle data opslaan in een **uniform dataformaat**, zodat Grafana en Power BI dezelfde bron gebruiken.

## Architectuur

### Scope van de PoC

LoRa-sensoren en ESP32 → LoRaWAN-gateway → ChirpStack → Node-RED → Microsoft Fabric → Grafana en Power BI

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

    # pgAdmin
    LocalForward 5050 localhost:5050
    # Grafana
    LocalForward 3000 localhost:3000
    # Node-RED
    LocalForward 1880 localhost:1880
    # ChirpStack
    LocalForward 8080 localhost:8080
    # PostgreSQL (DBeaver / psql)
    LocalForward 5433 localhost:5433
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

## 3. Services en logins

| Service    | URL                   | Gebruikersnaam / e-mail    | Wachtwoord       |
|------------|-----------------------|----------------------------|------------------|
| ChirpStack | http://localhost:8080 | `Admin`                    | `Smartbuilding`  |
| Grafana    | http://localhost:3000 | `admin`                    | `smartbuildings` |
| pgAdmin 4  | http://localhost:5050 | `smartbuildings@gmail.com` | `pgadmin4`       |
| Node-RED   | http://localhost:1880 | n.v.t.                     | n.v.t.           |

## 4. Databaseverbindingen

Grafana en pgAdmin draaien in Docker op de server. Ze gebruiken daarom de **containernaam** en de **interne poort 5432**. Vanaf je eigen computer (DBeaver, psql) gebruik je de tunnel via `localhost:5433`.

### Grafana → PostgreSQL

| Veld         | Waarde              |
|--------------|---------------------|
| Name         | `ems-postgres`      |
| Host URL     | `ems-postgres:5432` |
| Database     | `smartbuildings`    |
| User         | `admin`             |
| Password     | `admin`             |
| TLS/SSL mode | `disable`           |
| TimescaleDB  | `on`                |

### pgAdmin 4 → smartbuildings

| Veld                 | Waarde           |
|----------------------|------------------|
| Host                 | `postgres`       |
| Port                 | `5432`           |
| Maintenance database | `smartbuildings` |
| Username             | `admin`          |
| Password             | `admin`          |

### DBeaver / psql vanaf je eigen computer (via tunnel)

| Veld     | Waarde           |
|----------|------------------|
| Host     | `localhost`      |
| Port     | `5433`           |
| Database | `smartbuildings` |
| User     | `admin`          |
| Password | `admin`          |

## 5. Rechtstreeks in de database (psql)

Voer dit uit **op de server** (na het inloggen via SSH), niet op je eigen computer:

```bash
docker exec -it ems-postgres psql -U admin -d smartbuildings
```

Handige commando's in psql:

| Commando | Wat het doet                                   |
|----------|------------------------------------------------|
| `\dt`    | Tabellen weergeven                             |
| `\dx`    | Geïnstalleerde extensies tonen (o.a. TimescaleDB) |
| `\q`     | psql afsluiten                                 |

Continuous aggregates toon je met een query:

```sql
SELECT view_name, materialization_hypertable_name
FROM timescaledb_information.continuous_aggregates;
```
