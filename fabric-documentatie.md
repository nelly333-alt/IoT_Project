## WareHouse Documentatie
  # Toegang tot Fabric met een persoonlijke e-mailadres
     Fabric verwacht een werk of schoolidentiteit in een Microsoft Entra ID-tenant, 
     dus met een gewoon persoonlijk e-mailadres kun je niet rechtstreeksninloggen. 
     De oplossing is om een Azure-proefaccount aan te maken, een Entra- tenant te creeren en Fabric daarbinnen in te richten.
 
   1.**Azure-account aanmaken**: Kies op de pagina voor het gratis Azure-account *Try Azure for free* en registeer met je persoonelijke e-mailadres. Dit maakt een Azure-directory en tenant aan die aan dat persoonlijke e-mailadres gekoppeld is. De kaartcontrole geldt enkel voor de Azure-registratie. De Fabric-proefperiode zelf vraagt geen kaart.
   2.**Gebruiker aanmaken in Microsoft Entra ID**: Ga in de Azure-portal naar Microsoft Entra ID en dan Users -> New user -> Create new user.Stel een wachtwoord in. Rollen of andere eigenschappen zijn niet nodig. Kopieer de user principal name(UPN).
   3.**Inloggen bij Fabric met die UPN**: (´´naam@<tenant>.onmicrosoft.com´´), bij voorkeur in een privevenster en nier met je persoonlijke adres.
   4.**Fabric-proefperiode activeren**: via het profielmenu in de Fabric-portal.

# Opmerkingen:
   - Het gratis Azure-account loopt 30 dagen met tegoed.
   - Deze opzet is bedoeld om te testen. Voor het echte project zou DICT de tenant en capacitetiet voorzien.

   # Rol van Fabric in het project
      Daarmee kun je realtime events binnenbrengen, transformeren en naar verschillenden bestemmingen sturen zonder code te schrijven.
      # Bouwstenen
         > **Eventstream**: is het ingangpunt. Je voegt gegevensbronnen toe, kunt eventueel tranformatie toevoegen en stuurt de data door naar ondersteunde bestemmingen.
         > **Eventhouse/KQL-database**: is de analyse-engine voor het verwerken van data in beweging.
         > **Lakehouse of Warehouse**: is de optie als jij klassieke tabellen wil.
         > **PowerBI**: dashboards
   
   # De LoRaWAN-data binnenbrengen
      1. **Custom endpoint**: Kafka-clients 
      2. **MQTT-connector**
   # Architectuur
      ESP32+DHT11 -> LoRaWAN-gateway -> ChirpStack/TTN -> Node-RED -> Eventstream -> Eventhouse -> Grafana en PowerBI.
 
