#define BLYNK_TEMPLATE_ID "TMPL20c4at-Nz"
#define BLYNK_TEMPLATE_NAME "Smart Irrigation2"
#define BLYNK_AUTH_TOKEN "-vJlCxtcx_fhujemafxJmlBTQix1S6Vq"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <HTTPClient.h>

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Nagham";
char pass[] = "23112005";

String firebaseHost = "https://smart-irrigation-system-67dc8-default-rtdb.firebaseio.com";

#define SOIL_PIN 36       
#define TDS_PIN 34        
#define LDR_PIN 35        
#define DHTPIN 4          
#define DHTTYPE DHT11     
#define RELAY_PIN 26      

DHT dht(DHTPIN, DHTTYPE);
BlynkTimer timer;

int systemMode = 1;       
int manualPumpState = 0;  

void sendSensorData() {
  int soilRaw = analogRead(SOIL_PIN);
  int tdsRaw = analogRead(TDS_PIN);
  int ldrRaw = analogRead(LDR_PIN);
  int lightPercent = map(ldrRaw, 0, 4095, 0, 100);

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // 1. التحديث على منصة Blynk
  Blynk.virtualWrite(V0, soilRaw);       
  Blynk.virtualWrite(V1, tdsRaw);        
  if (!isnan(temperature)) Blynk.virtualWrite(V2, temperature); 
  if (!isnan(humidity)) Blynk.virtualWrite(V4, humidity);    
  Blynk.virtualWrite(V5, lightPercent);  

  int currentPumpState = 0;

  if (systemMode == 1) {
    if (soilRaw > 3200) { 
      digitalWrite(RELAY_PIN, LOW);   
      currentPumpState = 1;
    } else if (soilRaw < 2700) {
      digitalWrite(RELAY_PIN, HIGH);  
      currentPumpState = 0;
    }
    Blynk.virtualWrite(V3, currentPumpState);
  } else {
    currentPumpState = manualPumpState;
    if (currentPumpState == 1) {
      digitalWrite(RELAY_PIN, LOW);   
    } else {
      digitalWrite(RELAY_PIN, HIGH);  
    }
    Blynk.virtualWrite(V3, currentPumpState);
  }

  // 2. إرسال البيانات مباشرة إلى Firebase عبر HTTP PUT (REST API)
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    String jsonData = "{";
    jsonData += "\"soilMoisture\":" + String(soilRaw) + ",";
    jsonData += "\"tds\":" + String(tdsRaw) + ",";
    jsonData += "\"airTemperature\":" + String(temperature) + ",";
    jsonData += "\"airHumidity\":" + String(humidity) + ",";
    jsonData += "\"lightIntensity\":" + String(lightPercent) + ",";
    jsonData += "\"pumpStatus\":" + String(currentPumpState) + ",";
    jsonData += "\"mode\":" + String(systemMode);
    jsonData += "}";

    String url = firebaseHost + "/Sensors.json"; 
    
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    int httpResponseCode = http.PUT(jsonData);

    if (httpResponseCode > 0) {
      Serial.print("HTTP Firebase Success, code: ");
      Serial.println(httpResponseCode);
    } else {
      Serial.print("HTTP Firebase Error code: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("WiFi Disconnected!");
  }
}

BLYNK_WRITE(V3) {
  if (systemMode == 0) { 
    manualPumpState = param.asInt();
  }
}

BLYNK_WRITE(V6) {
  systemMode = param.asInt();
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); 

  dht.begin();
  Blynk.begin(auth, ssid, pass);

  timer.setInterval(2000L, sendSensorData);
}

void loop() {
  Blynk.run();
  timer.run();
}
