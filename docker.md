# Docker-documentatie

## Inleiding

Voor dit project hebben we verschillende diensten nodig. Elke dienst apart installeren en draaien is veel werk en moeilijk te beheren. Met Docker Compose beschrijf je alle diensten in één bestand (`docker-compose.yml`). Daarmee kan je ze installeren, updaten, starten, stoppen en van een poort voorzien.

Dit document beschrijft alle Docker-containers en hun doel.

## Docker-configuratie

### Beheer van de stack

Voer onderstaande commando's uit op de server (`10.160.10.2`), in de projectmap:

```bash
cd ~/IOT_PROJECT/IoT_Project
```

| Actie                        | Commando                               |
|------------------------------|----------------------------------------|
| Volledige stack starten      | `docker compose up -d`                 |
| Eén dienst starten           | `docker compose up -d <servicenaam>`   |
| Stack stoppen                | `docker compose down`                  |
| Status bekijken              | `docker compose ps`                    |
| Logs van een dienst bekijken | `docker compose logs -f <servicenaam>` |
| Alle servicenamen tonen      | `docker compose config --services`     |

> `<servicenaam>` is de naam van de dienst in `docker-compose.yml`, niet de containernaam. Met `docker compose config --services` zie je welke namen je kan invullen.

### Overzicht van de containers

Uitvoer van `docker ps` (ingekort):

```text
NAMES                                                    IMAGE                                    PORTS
ems-nodered                                              nodered/node-red:latest                  127.0.0.1:1880->1880/tcp
ems-grafana                                              grafana/grafana:latest                   0.0.0.0:3000->3000/tcp
iot_project-chirpstack-1                                 chirpstack/chirpstack:4                  0.0.0.0:8080->8080/tcp
iot_project-redis-1                                      redis:7-alpine                           6379/tcp
mosquitto                                                eclipse-mosquitto:2                      0.0.0.0:1883->1883/tcp
iot_project-chirpstack-rest-api-1                        chirpstack/chirpstack-rest-api:4         0.0.0.0:8090->8090/tcp
iot_project-chirpstack-gateway-bridge-1                  chirpstack/chirpstack-gateway-bridge:4   0.0.0.0:1700->1700/udp
iot_project-chirpstack-gateway-bridge-basicstation-1     chirpstack/chirpstack-gateway-bridge:4   0.0.0.0:3001->3001/tcp
```

## Diensten

| Dienst                                    | Omschrijving                                              | Poort (host)        |
|-------------------------------------------|-----------------------------------------------------------|---------------------|
| Grafana                                   | Visualisatie van data in dashboards                       | 3000                |
| Node-RED                                  | Verwerking en validatie van sensordata via flows          | 1880 (enkel lokaal) |
| Mosquitto                                 | MQTT-broker tussen ChirpStack en Node-RED                 | 1883                |
| ChirpStack                                | LoRaWAN-netwerkserver                                     | 8080                |
| ChirpStack REST API                       | REST-interface voor de ChirpStack-API                     | 8090                |
| ChirpStack Gateway Bridge                 | Ontvangt gatewaydata via UDP (Semtech packet forwarder)   | 1700/udp            |
| ChirpStack Gateway Bridge (Basic Station) | Ontvangt gatewaydata via Basic Station (WebSocket)        | 3001                |
| Redis                                     | Cache voor ChirpStack                                     | 6379 (intern)       |

> Diensten met "enkel lokaal" zijn gekoppeld aan `127.0.0.1` en dus niet rechtstreeks bereikbaar via het IP-adres van de server. Gebruik hiervoor de SSH-tunnel (zie de sectie *Toegang tot de services*).

### Grafana

Grafana is analysesoftware die we gebruiken om data te visualiseren. Grafana haalt data op uit de database en toont ze in verschillende panelen en visualisaties.

![Grafana demodashboard](./afbeeldingen/grafana/demo_dashboard.png)
*Grafana demodashboard*

![Grafana paneelconfiguratie](./afbeeldingen/grafana/paneel_configuratie.png)
*Grafana paneelconfiguratie*

#### Configuratie

##### Provisioning

In `grafana/provisioning/` staan alle voorgeconfigureerde dashboards en datasources. Deze kunnen niet via de Grafana-interface worden aangepast.

- De verbinding met de PostgreSQL-database staat in `grafana/provisioning/datasources/postgres.yaml`.
- Een voorbeelddashboard staat in `grafana/provisioning/dashboards/energie.json`.

#### Gebruik

1. Open een browser en ga naar `http://10.160.10.2:3000` (of `http://localhost:3000` via de SSH-tunnel).
2. Log in met de gebruikersnaam en het wachtwoord van het project (vraag ze aan het team).
3. Je komt op de welkomstpagina met het voorgeconfigureerde dashboard.

![Grafana welkomstpagina](./afbeeldingen/grafana/welkom_pagina.png)

Om de datasource te bekijken: klik linksboven op het hamburgermenu, kies **Connections** en daarna **View configured data sources**. Daar vind je de datasource uit `postgres.yaml` terug.

Volg de [Grafana PostgreSQL-documentatie](https://grafana.com/docs/grafana/latest/datasources/postgres/template-variables/) om nieuwe dashboards te maken.

### Node-RED

Node-RED wordt gebruikt om flows te maken die sensordata ontvangen, verwerken, valideren en doorsturen naar de volgende schakel in de keten.

![Node-RED flow](./afbeeldingen/nodered/demo_flow.png)
*Node-RED flow*

#### Gebruik

Node-RED is enkel bereikbaar via de SSH-tunnel:

1. Start de tunnel op je eigen computer: `ssh -N smartbuilding`.
2. Open `http://localhost:1880` in je browser.

De flow is opgebouwd uit vier stappen:

| Stap          | Node                  |                  Taak                                                                  |
|---------------|-----------------------|----------------------------------------------------------------------------------------|
| 1. Ontvangen  | `mqtt in`             | Luistert op de Mosquitto-broker naar de uplinkberichten van ChirpStack                 |
| 2. Decoderen  | `json` + `function`   | Zet het bericht om naar een JavaScript-object en haalt de meetwaarden eruit            |
| 3. Valideren  | `switch` / `function` | Controleert of de velden aanwezig zijn en binnen een geldig bereik liggen              |
| 4. Doorsturen | database-node         | Schrijft de gevalideerde meting in het gemeenschappelijke dataformaat naar de database |

**Instellingen van de MQTT-node:**

| Veld   | Waarde                                                       |
|--------|--------------------------------------------------------------|
| Server | `mosquitto` (containernaam, poort `1883`)                    |
| Topic  | `application/+/device/+/event/up`                            |
| QoS    | `0` of `1`                                                   |

> `+` is een wildcard voor één niveau. Dit topic ontvangt dus de uplinks van alle applicaties en devices. Voor één bepaald device vervang je de tweede `+` door de DevEUI.

Bekijk het voorbeeld en volg de [officiële Node-RED-documentatie](https://nodered.org/docs/).

### Mosquitto

Mosquitto is de MQTT-broker. ChirpStack publiceert de sensordata hierop, waarna Node-RED ze ontvangt.

#### Configuratie

De configuratiebestanden staan in `mosquitto/config`.

##### mosquitto.conf

In `mosquitto.conf` staan de instellingen voor de broker zelf:

```conf
listener 1883
allow_anonymous true
#acl_file /mosquitto/config/acl

persistence true
persistence_location /mosquitto/data/
log_dest stdout
```

##### acl

In het `acl`-bestand (access control list) staat wie wat op welk topic mag doen.

| Gebruiker  | Rechten         | Topic           | Beschrijving          |
|------------|-----------------|-----------------|-----------------------|
| admin      | lezen/schrijven | `#`             | Beheerder             |
| chirpstack | lezen/schrijven | `#`             | Sensordata publiceren |
| nodered    | lezen           | `application/#` | Sensordata ontvangen  |

```conf
user admin
topic readwrite #

user chirpstack
topic readwrite #

user nodered
topic read application/#
```

> **Let op:** de regel `acl_file` staat momenteel in commentaar en `allow_anonymous` staat op `true`. De ACL is dus niet actief en iedereen kan zonder login verbinden.

### ChirpStack

ChirpStack is een self-hosted LoRaWAN-netwerkserver. Via een gateway ontvangt ChirpStack LoRa-berichten en stuurt die door naar de MQTT-broker, zodat Node-RED ze kan ontvangen en verwerken.

Ga naar `http://10.160.10.2:8080` (of `http://localhost:8080` via de SSH-tunnel) om ChirpStack te gebruiken.

De keten binnen ChirpStack ziet er zo uit:

```text
Gateway → Gateway Bridge → Mosquitto (MQTT) → ChirpStack → Mosquitto (MQTT) → Node-RED
```

ChirpStack gebruikt PostgreSQL en Redis voor zijn eigen werking.

#### Gateway Bridge

De Gateway Bridge zet de berichten van de LoRaWAN-gateway om naar MQTT, zodat ChirpStack ze kan verwerken. Deze container ontvangt data via het **Semtech UDP packet forwarder-protocol**.

| Eigenschap | Waarde                                          |
|------------|-------------------------------------------------|
| Poort      | `1700/udp`                                      |
| Protocol   | Semtech UDP                                     |
| Output     | MQTT, naar Mosquitto                            |

**Gateway instellen:** vul in de packet forwarder van de gateway het IP-adres van de server (`10.160.10.2`) in als server address en gebruik poort `1700` voor zowel upload als download.

**Controleren of de gateway verbonden is:**

```bash
docker compose logs -f chirpstack-gateway-bridge
```

In ChirpStack zie je bij **Gateways** de laatst geziene tijd van de gateway.

#### Gateway Bridge (Basic Station)

Dit is een tweede Gateway Bridge, voor gateways die het **Basic Station-protocol** gebruiken. Dat protocol werkt via een WebSocket-verbinding in plaats van UDP, en ondersteunt beveiligde verbindingen.

| Eigenschap | Waarde                                          |
|------------|-------------------------------------------------|
| Poort      | `3001/tcp`                                      |
| Protocol   | LoRa Basics™ Station (WebSocket)                |
| Output     | MQTT, naar Mosquitto                            |

**Gateway instellen:** geef in de Basic Station-configuratie als LNS-URI `ws://10.160.10.2:3001` op.

Gebruik per gateway één van beide bridges, afhankelijk van het protocol dat de gateway ondersteunt.

#### REST API

De REST API is een proxy voor de gRPC-API van ChirpStack. Daarmee kan je ChirpStack automatisch beheren vanuit scripts of andere applicaties, zoals het aanmaken van devices of het opvragen van gateways.

| Eigenschap | Waarde                                      |
|------------|---------------------------------------------|
| Poort      | `8090`                                      |
| URL        | `http://10.160.10.2:8090`                   |
| Interface  | Swagger-pagina op de basis-URL              |

**Gebruik:**

1. Maak in ChirpStack een API-sleutel aan via **Network Server → API keys**.
2. Stuur de sleutel mee in de header van elke aanvraag:

```bash
curl -H "Grpc-Metadata-Authorization: Bearer <api-sleutel>" \
     "http://10.160.10.2:8090/api/gateways?limit=10"
```

#### Redis

Redis is een snelle in-memory database. ChirpStack gebruikt Redis voor tijdelijke gegevens, zoals device-sessies en het ontdubbelen van berichten die door meerdere gateways tegelijk worden ontvangen.

| Eigenschap | Waarde                                          |
|------------|-------------------------------------------------|
| Poort      | `6379` (enkel intern in het Docker-netwerk)     |
| Toegang    | Alleen ChirpStack, niet van buiten bereikbaar   |

Redis hoef je normaal niet te beheren. Bij problemen kan je de container herstarten:

```bash
docker compose restart redis
```
