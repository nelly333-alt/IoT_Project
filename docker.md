
# docker documentatie

---------------------

## Inleiding:

Voor dit project hebben we verschillende diensten nodig. Al deze diensten apart instaleren en draaien is veel werk en moeilijk te beheren. Met docker kan je met een bestand alle diensten instaleren, updaten, stoppen, starten en een poort toewijzen.

In dit document staan alle docker containers en hun doel beschreven.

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

#### Docker configuratie

| variabel | omschrijving | waarde |
| --- | --- | ---
| GF_SECURITY_ADMIN_USER | standaard admin gebruiker | admin
| GF_SECURITY_ADMIN_PASSWORD | standaard admin wachtwoord | admin
| POSTGRES_DB | postgres database | smartbuildings
| GRAFANA_DB_PASSWORD | grafana's postgres wachtwoord | admin

#### Container starten

Check met ``docker ps`` of grafana draait. Je zou iets zoals als dit moeten zien:
```
CONTAINER ID   IMAGE                                    COMMAND                  CREATED      STATUS                    PORTS                                         NAMES
91236819f46c   grafana/grafana:latest                   "/run.sh"                4 days ago   Up 3 days                 0.0.0.0:3000->3000/tcp, [::]:3000->3000/tcp   ems-grafana
```
Start grafana met het volgende commando:
```

cd ~/IOT_PROJECT/IoT_Project/docker-compose.yml
docker compose up -d grafana
```
Als grafana goed gestart is kan je verder naar de configuratie.

#### Eerste configuratie

Open een browser en ga naar ``<docker-machine-ip>:3000`` en login met admin, admin.
Je komt nu op de welkom pagina terecht. Met een het voor geconfureede dasboard.

![Grafana welkom pagina](./afbeeldingen/grafana/welkompagina.png)

Click links boven het hamburger menu open, en click op "Connections" en dan op "View configured data sources" hier vindt je de geconfireerde data source uit ``grafana/provisioning/datasources/postgresql.yaml`` terug.

volg de [grafana postgresql documentatie](https://grafana.com/docs/grafana/latest/datasources/postgres/template-variables/) om zelf nieuwe dashboards te maken.

services:
  postgres:
    image: timescale/timescaledb:latest-pg16
    container_name: ems-postgres
    restart: unless-stopped
    environment:
      POSTGRES_USER: ${POSTGRES_USER}
      POSTGRES_PASSWORD: ${POSTGRES_PASSWORD}
      POSTGRES_DB: ${POSTGRES_DB}
      TZ: UTC

      CHIRPSTACK_DB_PASSWORD: ${CHIRPSTACK_DB_PASSWORD}
      NODERED_DB_PASSWORD: ${NODERED_DB_PASSWORD}
      GRAFANA_DB_PASSWORD: ${GRAFANA_DB_PASSWORD}
      FABRIC_DB_PASSWORD: ${FABRIC_DB_PASSWORD}
    ports:
      - 5433:5432
    volumes:
      - postgres_data:/var/lib/postgresql/data
      - ./configuration/postgresql/initdb/10_chirpstack.sh:/docker-entrypoint-initdb.d/10_chirpstack.sh:ro
      - ./database/init.sql:/docker-entrypoint-initdb.d/20_ems_schema.sql:ro
      - ./database/roles.sh:/docker-entrypoint-initdb.d/30_roles.sh:ro
    healthcheck:
      test: ["CMD-SHELL", "pg_isready -h 127.0.0.1 -U ${POSTGRES_USER} -d ${POSTGRES_DB}"]
      interval: 5s
      timeout: 5s
      retries: 10

  pgadmin:
    image: dpage/pgadmin4:latest
    container_name: ems-pgadmin
    restart: unless-stopped
    environment:
      PGADMIN_DEFAULT_EMAIL: ${PGADMIN_EMAIL}
      PGADMIN_DEFAULT_PASSWORD: ${PGADMIN_PASSWORD}
    ports:
      - "127.0.0.1:5050:80"      # only reachable from the VM itself
    volumes:
      - pgadmin_data:/var/lib/pgadmin
    depends_on:
      postgres:
        condition: service_healthy

  nodered:
    image: nodered/node-red:latest
    container_name: ems-nodered
    restart: unless-stopped
    ports:
      - 127.0.0.1:1880:1880
    volumes:
      - nodered_data:/data
    depends_on:
      postgres:
        condition: service_healthy

  grafana:
    image: grafana/grafana:latest
    container_name: ems-grafana
    restart: unless-stopped
    environment:
      GF_SECURITY_ADMIN_USER: ${GRAFANA_ADMIN_USER}
      GF_SECURITY_ADMIN_PASSWORD: ${GRAFANA_ADMIN_PASSWORD}
      POSTGRES_DB: ${POSTGRES_DB}
      GRAFANA_DB_PASSWORD: ${GRAFANA_DB_PASSWORD}
    ports:
      - 3000:3000
    volumes:
      - grafana_data:/var/lib/grafana
      - ./grafana/provisioning:/etc/grafana/provisioning:ro
    depends_on:
      postgres:
        condition: service_healthy

  mosquitto:
    container_name: mosquitto
    image: eclipse-mosquitto:2
    ports:
      - "1883:1883"
    volumes:
      - ./mosquitto/config:/mosquitto/config:ro
      - ./mosquitto/data:/mosquitto/data
    restart: unless-stopped

  chirpstack:
    image: chirpstack/chirpstack:4
    command: -c /etc/chirpstack
    restart: unless-stopped
    volumes:
      - ./configuration/chirpstack:/etc/chirpstack
    depends_on:
      - postgres
      - mosquitto
      - redis
    environment:
      - MQTT_BROKER_HOST=mosquitto
      - REDIS_HOST=redis
      - POSTGRESQL_HOST=postgres
    ports:
      - "8080:8080"

  chirpstack-gateway-bridge:
    image: chirpstack/chirpstack-gateway-bridge:4
    restart: unless-stopped
    ports:
      - "1700:1700/udp"
    volumes:
      - ./configuration/chirpstack-gateway-bridge:/etc/chirpstack-gateway-bridge
    environment:
      - INTEGRATION__MQTT__AUTH__GENERIC__SERVERS=tcp://mosquitto:1883
      - INTEGRATION__MQTT__EVENT_TOPIC_TEMPLATE=eu868/gateway/{{ .GatewayID }}/event/{{ .EventType }}
      - INTEGRATION__MQTT__STATE_TOPIC_TEMPLATE=eu868/gateway/{{ .GatewayID }}/state/{{ .StateType }}
      - INTEGRATION__MQTT__COMMAND_TOPIC_TEMPLATE=eu868/gateway/{{ .GatewayID }}/command/#
    depends_on:
      - mosquitto

  chirpstack-gateway-bridge-basicstation:
    image: chirpstack/chirpstack-gateway-bridge:4
    restart: unless-stopped
    command: -c /etc/chirpstack-gateway-bridge/chirpstack-gateway-bridge-basicstation-eu868.toml
    ports:
      - "3001:3001"
    volumes:
      - ./configuration/chirpstack-gateway-bridge:/etc/chirpstack-gateway-bridge
    depends_on:
      - mosquitto

  chirpstack-rest-api:
    image: chirpstack/chirpstack-rest-api:4
    restart: unless-stopped
    command: --server chirpstack:8080 --bind 0.0.0.0:8090 --insecure
    ports:
      - "8090:8090"
    depends_on:
      - chirpstack

  redis:
    image: redis:7-alpine
    restart: unless-stopped
    command: redis-server --save 300 1 --save 60 100 --appendonly no
    volumes:
      - redisdata:/data

volumes:
  postgres_data:
  nodered_data:
  grafana_data:
  redisdata:
  pgadmin_data: