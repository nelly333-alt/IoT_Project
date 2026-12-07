# Microsoft Fabric: documentatie

## 1. Inleiding

Dit document beschrijft hoe Microsoft Fabric wordt ingericht binnen het Smart Buildings-project, welke rol Fabric speelt in de dataflow van sensor tot dashboard en hoe Grafana met Fabric wordt verbonden.

## 2. Toegang tot Fabric met een persoonlijk e-mailadres

Fabric verwacht een werk- of schoolidentiteit in een Microsoft Entra ID-tenant. Met een gewoon persoonlijk e-mailadres kun je dus niet rechtstreeks inloggen. De oplossing is om een Azure-proefaccount aan te maken, daarmee een Entra-tenant te creëren en Fabric daarbinnen in te richten.

### Stappen

1. **Azure-account aanmaken**
   Kies op de Azure-pagina voor *Try Azure for free* en registreer met je persoonlijke e-mailadres. Dit maakt een Azure-directory en tenant aan die aan dat e-mailadres gekoppeld is. De kaartcontrole geldt enkel voor de Azure-registratie; de Fabric-proefperiode zelf vraagt geen kaart.

2. **Gebruiker aanmaken in Microsoft Entra ID**
   Open het Entra admin center:

   ![Entra admin center](./afbeeldingen/Entra/entra_admin_center.png)

   Ga vervolgens naar **Users → New user → Create new user**. Stel een wachtwoord in; rollen of andere eigenschappen zijn niet nodig. Kopieer de **user principal name (UPN)**.

3. **Inloggen bij Fabric met de UPN**
   Log in met de UPN (`naam@<tenant>.onmicrosoft.com`), bij voorkeur in een privévenster en niet met je persoonlijke adres.

4. **Fabric-proefperiode activeren**
   Activeer de proefperiode via het profielmenu in de Fabric-portal.

### Opmerkingen

- Het gratis Azure-account loopt 30 dagen met tegoed.
- Deze opzet is bedoeld om te testen. Voor het echte project zal DICT de tenant en de capaciteit voorzien.

## 3. Rol van Fabric in het project

Met Fabric kun je realtime events binnenbrengen, transformeren en naar verschillende bestemmingen sturen, zonder code te schrijven.

### Bouwstenen

| Component | Functie |
|---|---|
| **Eventstream** | Het ingangspunt. Hier voeg je gegevensbronnen toe, kun je eventueel transformaties toepassen en stuur je de data door naar ondersteunde bestemmingen. |
| **Eventhouse / KQL-database** | De analyse-engine voor het verwerken van data in beweging. |
| **Lakehouse of Warehouse** | De optie wanneer je klassieke tabellen wilt gebruiken. |
| **Power BI** | Dashboards en rapportering. |

## 4. De LoRaWAN-data binnenbrengen

Er zijn twee manieren om de data in de Eventstream te krijgen:

1. **Custom endpoint** (Kafka-clients)
2. **MQTT-connector**

## 5. Architectuur

```text
ESP32 + DHT11
      │
      ▼
LoRaWAN-gateway
      │
      ▼
ChirpStack / TTN
      │
      ▼
Node-RED
      │
      ▼
Eventstream  →  Eventhouse
                    │
                    ├──▶ Grafana
                    └──▶ Power BI
```

## 6. Grafana koppelen aan Fabric

Grafana leest de data rechtstreeks uit de KQL-database van het Eventhouse. Dat gebeurt via de **Azure Data Explorer data source**, want een Fabric-Eventhouse spreekt hetzelfde Kusto-protocol. Als authenticatie gebruiken we een **App Registration** (service principal) met een client secret.

### 6.1 Vereisten

- Een Eventhouse met een KQL-database waarin al data binnenkomt.
- Een Grafana-instantie met de plugin *Azure Data Explorer*. Dit is een Enterprise-plugin: ze vereist Grafana Cloud Pro/Advanced of een Grafana Enterprise-licentie (Grafana 11.6.11 of recenter). Azure Managed Grafana is een alternatief.
- Rechten om in Entra ID een App Registration aan te maken.

### 6.2 Query URI van het Eventhouse ophalen

1. Open in de Fabric-portal het **Eventhouse** (of de KQL-database).
2. Kopieer de **Query URI** (vorm: `https://<id>.<regio>.kusto.fabric.microsoft.com`).
3. Noteer ook de exacte **naam van de KQL-database**.

### 6.3 App Registration aanmaken in Entra

1. Open het Entra admin center en ga naar **App registrations → New registration**.
2. Geef een naam (bv. `grafana-fabric-reader`) en kies *Single tenant*.
3. Noteer op de overzichtspagina de **Application (client) ID** en de **Directory (tenant) ID**.
4. Ga naar **Certificates & secrets → New client secret** en kopieer de **Value** meteen. Ze wordt later niet meer getoond.

### 6.4 Toegang geven aan de App Registration in Fabric

De service principal moet de database mogen lezen. Zonder deze stap geeft Grafana de fout *"not authorized to read database"*.

**Optie A: via de workspace (aanbevolen)**

1. Open de Fabric-workspace die het Eventhouse bevat.
2. Ga naar **Manage access → Add people or groups**.
3. Zoek de App Registration op naam en geef de rol **Viewer**.

Vind je de app niet, vraag dan aan een Fabric-admin om in de Admin portal onder *Tenant settings* de instelling voor service principals (*Service principals can use Fabric APIs*) in te schakelen voor de app of voor een beveiligingsgroep waarvan de app lid is.

**Optie B: enkel op databaseniveau**

Open een KQL-queryset op de database en voer uit:

```kql
.add database <databasenaam> viewers ('aadapp=<client-id>;<tenant-id>')
```

### 6.5 Data source configureren in Grafana

1. Ga in Grafana naar **Connections → Data sources → Add new data source**.
2. Kies **Azure Data Explorer Datasource**.
3. Vul in:

| Veld | Waarde |
|---|---|
| **Cluster URL** | de Query URI uit stap 6.2 |
| **Authentication** | App Registration |
| **Azure Cloud** | Azure |
| **Directory (tenant) ID** | uit stap 6.3 |
| **Application (client) ID** | uit stap 6.3 |
| **Client Secret** | de secret Value uit stap 6.3 |
| **Default database** | de naam van de KQL-database |

4. Klik op **Save & test**. Bij succes toont Grafana een groene melding.

### 6.6 Een eerste panel maken

1. Maak een nieuw dashboard en kies de data source *Azure Data Explorer*.
2. Voer in de query-editor een KQL-query uit, bijvoorbeeld:

```kql
<tabelnaam>
| where $__timeFilter(Timestamp)
| project Timestamp, temperature, humidity
| order by Timestamp asc
```

   `$__timeFilter()` koppelt de query aan het tijdsbereik bovenaan het dashboard. Pas `<tabelnaam>` en de kolomnamen aan naar de echte tabel in jouw KQL-database.
3. Kies een visualisatie (bv. *Time series* voor temperatuur en luchtvochtigheid van de DHT11).

### 6.7 Probleemoplossing

| Probleem | Mogelijke oorzaak |
|---|---|
| *Not authorized to read database* (403) | De App Registration heeft nog geen toegang (stap 6.4). |
| *Save & test* mislukt | Verkeerde Cluster URL, tenant ID, client ID of secret. |
| Plots geen data meer | Het client secret is verlopen: maak een nieuw secret aan. |
| Panel is leeg | Tijdsbereik te klein, of de tabel- en kolomnamen in de query kloppen niet. |
