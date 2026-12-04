
#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// =====================================
// 1. CONFIGURATION DU WIFI
// =====================================

const char* ssid = "FORMATION D-CLIC 5G";
const char* password = "WenakLabs@2030";

// =====================================
// 2. CONFIGURATION DES COMPOSANTS
// =====================================

#define DHTPIN 4
#define DHTTYPE DHT22

#define LED_PIN 18
#define MOTOR_PIN 19

DHT dht(DHTPIN, DHTTYPE);

WebServer server(80);

// Seuil de temperature
const float SEUIL_TEMPERATURE = 30.0;

// Variables du systeme
float temperature = 0.0;
float humidite = 0.0;

bool ledEtat = false;
bool moteurEtat = false;
bool capteurValide = false;

// =====================================
// 3. LECTURE ET TRAITEMENT
// =====================================

void lireCapteur() {

  float nouvelleTemperature = dht.readTemperature();
  float nouvelleHumidite = dht.readHumidity();

  if (isnan(nouvelleTemperature) ||
      isnan(nouvelleHumidite)) {

    capteurValide = false;

    // Arret de securite
    digitalWrite(LED_PIN, LOW);
    digitalWrite(MOTOR_PIN, LOW);

    ledEtat = false;
    moteurEtat = false;

    Serial.println("Erreur de lecture du capteur !");
    return;
  }

  capteurValide = true;

  temperature = nouvelleTemperature;
  humidite = nouvelleHumidite;

  Serial.print("Temperature : ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Humidite : ");
  Serial.print(humidite);
  Serial.println(" %");

  // Comparaison avec le seuil de 30°C

  if (temperature > SEUIL_TEMPERATURE) {

    digitalWrite(LED_PIN, HIGH);
    digitalWrite(MOTOR_PIN, HIGH);

    ledEtat = true;
    moteurEtat = true;

    Serial.println("ALERTE : Temperature elevee !");
    Serial.println("LED ALLUMEE");
    Serial.println("MOTEUR EN MARCHE");

  } else {

    digitalWrite(LED_PIN, LOW);
    digitalWrite(MOTOR_PIN, LOW);

    ledEtat = false;
    moteurEtat = false;

    Serial.println("Temperature normale");
    Serial.println("LED ETEINTE");
    Serial.println("MOTEUR ARRETE");
  }
}

// =====================================
// 4. INTERFACE UTILISATEUR WEB
// =====================================

void afficherInterface() {

  String page = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <meta charset="UTF-8">
    <meta name="viewport"
    content="width=device-width, initial-scale=1">

    <title>Monitoring IoT</title>

    <style>
      body {
        font-family: Arial;
        text-align: center;
        background: #eef2f3;
        padding: 20px;
      }

      .container {
        background: white;
        padding: 25px;
        border-radius: 12px;
        max-width: 450px;
        margin: auto;
      }

      .temperature {
        font-size: 40px;
        color: #007bff;
      }

      .alerte {
        color: red;
        font-weight: bold;
      }

      .normal {
        color: green;
        font-weight: bold;
      }
    </style>
  </head>

  <body>

    <div class="container">

      <h2> SYSTEME IoT - ENTREPOT </h2>

      <h3>Temperature actuelle</h3>

      <div class="temperature">
        <span id="temperature">--</span> °C
      </div>

      <h3>Humidite</h3>
      <p><span id="humidite">--</span> %</p>

      <h3>Etat du systeme</h3>

      <p id="etat">Chargement...</p>

      <p>LED :
        <span id="led">--</span>
      </p>

      <p>Moteur :
        <span id="moteur">--</span>
      </p>

      <p>Seuil : 30 °C</p>

    </div>

    <script>

      function actualiserDonnees() {

        fetch('/donnees')
        .then(response => response.json())
        .then(data => {

          document.getElementById("temperature")
          .innerHTML = data.temperature;

          document.getElementById("humidite")
          .innerHTML = data.humidite;

          document.getElementById("led")
          .innerHTML = data.led;

          document.getElementById("moteur")
          .innerHTML = data.moteur;

          let etat = document.getElementById("etat");

          if (!data.capteur) {
            etat.innerHTML = "ERREUR CAPTEUR";
            etat.className = "alerte";
          }
          else if (data.alerte) {
            etat.innerHTML = "ALERTE : TEMPERATURE ELEVEE";
            etat.className = "alerte";
          }
          else {
            etat.innerHTML = "TEMPERATURE NORMALE";
            etat.className = "normal";
          }

        });
      }

      setInterval(actualiserDonnees, 2000);

      actualiserDonnees();

    </script>

  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", page);
}

// =====================================
// 5. ENVOI DES DONNEES
// =====================================

void envoyerDonnees() {

  String json = "{";

  json += "\"temperature\":";
  json += capteurValide ? String(temperature, 1) : "null";

  json += ",\"humidite\":";
  json += capteurValide ? String(humidite, 1) : "null";

  json += ",\"led\":\"";
  json += ledEtat ? "ALLUMEE" : "ETEINTE";

  json += "\",\"moteur\":\"";
  json += moteurEtat ? "EN MARCHE" : "ARRETE";

  json += "\",\"alerte\":";
  json += (capteurValide && temperature > SEUIL_TEMPERATURE)
          ? "true" : "false";

  json += ",\"capteur\":";
  json += capteurValide ? "true" : "false";

  json += "}";

  server.send(200, "application/json", json);
}

// =====================================
// 6. INITIALISATION DU SYSTEME
// =====================================

void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(MOTOR_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(MOTOR_PIN, LOW);

  dht.begin();

  Serial.println("Demarrage du systeme IoT...");

  // Connexion Wi-Fi

  WiFi.begin(ssid, password);

  Serial.print("Connexion au Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();

  Serial.println("Wi-Fi connecte !");

  Serial.print("Adresse IP : ");
  Serial.println(WiFi.localIP());

  // Configuration des routes Web

  server.on("/", afficherInterface);

  server.on("/donnees", envoyerDonnees);

  server.begin();

  Serial.println("Serveur Web demarre !");
}

// =====================================
// 7. BOUCLE PRINCIPALE
// =====================================

void loop() {

  server.handleClient();

  static unsigned long dernierTemps = 0;

  unsigned long tempsActuel = millis();

  if (tempsActuel - dernierTemps >= 2500) {

    dernierTemps = tempsActuel;

    lireCapteur();
  }
}
