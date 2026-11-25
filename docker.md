
# docker documentatie

---------------------

## Inleiding:

Voor dit project hebben we verschillende diensten nodig. Al deze diensten apart instaleren en draaien is veel werk en moeilijk te beheren. Met docker kan je met een bestand alle diensten instaleren, updaten, stoppen, starten en een poort toewijzen.

In dit document staan alle docker containers en hun doel beschreven.

## Docker configuratie

### Starten

#### Stack starten

```
cd ~/IOT_PROJECT/IoT_Project
docker compose up -d
```

#### Container starten

```
cd ~/IOT_PROJECT/IoT_Project
docker compose up -d <container naam>
```

```
CONTAINER ID   IMAGE                                    COMMAND                  CREATED      STATUS                PORTS                                         NAMES
d6fe55f01796   nodered/node-red:latest                  "./entrypoint.sh"        5 days ago   Up 2 days (healthy)   127.0.0.1:1880->1880/tcp                      ems-nodered
91236819f46c   grafana/grafana:latest                   "/run.sh"                6 days ago   Up 5 days             0.0.0.0:3000->3000/tcp, [::]:3000->3000/tcp   ems-grafana
1e30dd8fdef6   chirpstack/chirpstack:4                  "/usr/bin/chirpstack…"   6 days ago   Up 5 days             0.0.0.0:8080->8080/tcp, [::]:8080->8080/tcp   iot_project-chirpstack-1
4b26301e891c   timescale/timescaledb:latest-pg16        "docker-entrypoint.s…"   6 days ago   Up 5 days (healthy)   0.0.0.0:5433->5432/tcp, [::]:5433->5432/tcp   ems-postgres
27e3f69fb307   redis:7-alpine                           "docker-entrypoint.s…"   6 days ago   Up 5 days             6379/tcp                                      iot_project-redis-1
11e289a5a949   eclipse-mosquitto:2                      "/docker-entrypoint.…"   6 days ago   Up 5 days             0.0.0.0:1883->1883/tcp, [::]:1883->1883/tcp   mosquitto
447c871d92c8   chirpstack/chirpstack-rest-api:4         "/usr/bin/chirpstack…"   6 days ago   Up 5 days             0.0.0.0:8090->8090/tcp, [::]:8090->8090/tcp   iot_project-chirpstack-rest-api-1
b49b7f69e788   chirpstack/chirpstack-gateway-bridge:4   "/usr/bin/chirpstack…"   6 days ago   Up 5 days             0.0.0.0:1700->1700/udp, [::]:1700->1700/udp   iot_project-chirpstack-gateway-bridge-1
3758db5a4b41   chirpstack/chirpstack-gateway-bridge:4   "/usr/bin/chirpstack…"   6 days ago   Up 5 days             0.0.0.0:3001->3001/tcp, [::]:3001->3001/tcp   iot_project-chirpstack-gateway-bridge-basicstation-1
332e60bb8214   dpage/pgadmin4:latest                    "/entrypoint.sh"         6 days ago   Up 5 days             443/tcp, 127.0.0.1:5050->80/tcp               ems-pgadmin 
```

## Diensten

| dienst | omschrijving | poort |
| --- | --- | ---
| Grafana | | 3000
| Postgres |  | 5432
| Node-RED |  | 1880
| Mosquitto | | 1883
| Chirpstack | | 8080
| Chirpstack-rest-api | | 8090
| chirpstack-gateway-bridge |  | 1700

### Grafana

Grafana is analytische software, die wij gebruiken om data te visualiseren.
Grafana krijgt data binnen van de database waarna je het kan visualiseren met verschillende panelen en visualisaties.

![Grafana demo dasboard](./afbeeldingen/grafana/demo_dashboard.png)
*Grafana demo dasboard*

![Grafana paneel configuratie](./afbeeldingen/grafana/paneel_configuratie.png)
*Grafana paneel configuratie*



#### Configuratie

##### Provisioning

In ``grafana/provisioning/`` staan alle voorgeconfigureerde dashboards en datasources voor grafana. Deze kunnen niet worden aangepast via de grafana ui.

De verbinding met de postgres database is geconfigureerd in ``grafana/provisioning/datasources/postgres.yaml``.
En een voorbeeld dashboardis geconfigureerd in ``grafana/provisioning/dashboards/energie.json``.

#### Gebruik

Open een browser en ga naar ``<docker-machine-ip>:3000`` en login met admin, admin
Je komt nu op de welkom pagina terecht. Met een het voor geconfigureerde dasboard.

![Grafana welkom pagina](./afbeeldingen/grafana/welkompagina.png)

Click links boven het hamburger menu open, en click op "Connections" en dan op "View configured data sources" hier vindt je de geconfigureerde datasource uit ``postgresql.yaml`` terug.

Volg de [grafana postgresql](https://grafana.com/docs/grafana/latest/datasources/postgres/template-variables/) en [postgresql select](https://www.postgresql.org/docs/current/sql-select.html) documentatie om zelf nieuwe dashboards te maken.

### Postgres

PostgreSQL, ook gekend als Postgres, is een gratis en open-source relatie database management systeem.
Hier wordt alle sensor data opgeslagen, en later met SQL querys de data in grafana te visualiseren.

![postgres tabel](./afbeeldingen/postgres/ems_tabel.png)
*Postgres tabel*

#### Configuratie

##### init.sql

Alle commandos in ``database/init.sql`` worden uitgevoerd wanneer de server voor het eerst start. Hier maak je je eerste tabbellen en gebruikers aan.

#### Gebruik

...

Volg de [offciele postgresql documentatie](https://www.postgresql.org/docs/current/index.html) om aan de slag te gaan met postgresql.

### Node-RED

Node-RED wordt gebruikt om "flows" te maken die data van de sensor ontvangen, verwerken, valideren en dan naar de database sturen.

![Node-RED flow](./afbeeldingen/nodered/demo_flow.png)
*Node-RED flow*

#### Gebruik

...

Bekijk het voorbeeld en volg de [offciele Node-RED documentatie](https://www.postgresql.org/docs/current/index.html).


### Mosquitto

Mosquitto wordt gebruikt om sensor data vanuit LoRa naar Node-RED te sturen.

#### Configuratie

De configuratie bestanden staan in ``mosquitto/config``

```
listener 1883
allow_anonymous true
#acl_file /mosquitto/config/acl

persistence true
persistence_location /mosquitto/data/
log_dest stdout
```

##### mosquitto.conf

In ``mosquitto.conf`` staan de instellingen voor de broker zelf.


##### acl

In ``acl``(acces control list) staat wie, wat naar waar mag doen.
| gebruiker | machtingen | topic | beschrijving |
| --- | --- | --- | ---
| admin | lezen/schrijven | # | voor beheerder
| chirpstack | schrijven  | metingen/# | sensordata schrijven
| node-red | lezen/schrijven | metingen/# | sensordata lezen

```
user admin
topic readwrite #

user chirpstack
topic readwrite #

user nodered
topic read application/#
```




### Chirpstack

Chirpstack is een self-hosted LoRaWAN netwerk server. Dit wordt gebruikt om via een gateway LoRa berichten te ontvangen, om deze daarna naar een MQTT server te sturen zodat Node-RED ze kan ontvangen en verwerken.

Ga naar ``...:8080`` om chirpstack te gebruiken.

#### gateway-bridge

...

#### gateway-bridge-basicstation

...

#### rest-api

...

#### redis