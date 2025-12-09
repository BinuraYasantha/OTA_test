#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <HTTPUpdate.h>

// --------------------------------------------------------------------------
// 1. CONFIGURATION
// --------------------------------------------------------------------------
const char* ssid        = "SLT-Fiber-2.4G-3F65";
const char* password    = "6eaddb2b1$";

// MQTT Broker Settings
const char* mqtt_server = "mqtt.protonest.co"; 
const int   mqtt_port   = 8883; // Secure MQTT Port
const char* device_id   = "device9988"; // Your unique Device ID

// Topics (Based on your images)
String topic_pending = String("protonest/") + device_id + "/ota/pending";
String topic_status  = String("protonest/") + device_id + "/ota/status/update";

// LED Settings
const int LED_PIN = 2;

// --------------------------------------------------------------------------
// 2. CERTIFICATES (Mutual TLS)
// Paste your PEM contents between the R"EOF( ... )EOF";
// --------------------------------------------------------------------------

// Root CA (Verifies the Broker)
const char* root_ca = R"EOF(-----BEGIN CERTIFICATE-----
MIIFuzCCA6OgAwIBAgIUP6hDm0kTftPsAJZ3iHImAhEwIS4wDQYJKoZIhvcNAQEL
BQAwbTELMAkGA1UEBhMCTEsxEDAOBgNVBAgMB1dlc3Rlcm4xEDAOBgNVBAcMB0Nv
bG9tYm8xEjAQBgNVBAoMCVByb3RvbmVzdDEMMAoGA1UECwwDSW9UMRgwFgYDVQQD
DA9Qcm90b25lc3RSb290Q0EwHhcNMjUxMDA2MDkyNTM3WhcNMzUxMDA0MDkyNTM3
WjBtMQswCQYDVQQGEwJMSzEQMA4GA1UECAwHV2VzdGVybjEQMA4GA1UEBwwHQ29s
b21ibzESMBAGA1UECgwJUHJvdG9uZXN0MQwwCgYDVQQLDANJb1QxGDAWBgNVBAMM
D1Byb3RvbmVzdFJvb3RDQTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIB
AOSQ67K/ftI9AoJLjaGw1w8QaI2DrwxS5lVvlxndu6MOR/fuPdeSLwQ0MxcXrDUq
e6kueOwXWOEJGLjeEnrYQ1AwdJzlfhiILtCO1CxNdSqH8xAVCypiES6w3GKupJu5
wy93M8mSvBzwHtcE3wMj6IAgAeXmh2IjVwp4qZwDNg2IuZWiLJe7tN//VTCvXmEX
WZbE0V6zKYr0dBoDBMUrbT9oU1KSdfDkeEBxpgAz7V1I44WAwb3/N3ofOErJl29R
9je8evp/yRZimXpQjSbvfHyPU9Q9yPBTFOsTnqqynhxLmC7qEy/wML/k+B9a9OMq
z0VKnTPr/kS+lEheVoY8vkwQ9jaHC74+v++nftSEIvyB7960VgV50KmZx6R1N75b
1kviBICw4DmaZJ8lRwpZ1xtUfgN2P8tQjWtEyNurnGzx/5oeA7Ixj94ubgsU9qVs
kVM8cviZhG4t0oyGJlOS1S3eZ17Zp1RND/L1ywzhRMtJ/CX5H5gU+55EmqE4F6K0
KC7YgLV2/425JtAO/dW7Nc8L9Q14OzwgSoRr3d5YS+MvXPGMvOH8pnbQ/dtZiILG
Nj67N2bhDzkjguIfpwn9ckgEA1lE5JqvAzeUQzWw7ooQXnfrJQUHqiZqVe/GJp1c
kLJu+wsAEMNi2A/RRTKkraNxhm21tqIev33IKwvDhXQjAgMBAAGjUzBRMB0GA1Ud
DgQWBBRgudlHiI91RAm9jPitRyeMimsSSTAfBgNVHSMEGDAWgBRgudlHiI91RAm9
jPitRyeMimsSSTAPBgNVHRMBAf8EBTADAQH/MA0GCSqGSIb3DQEBCwUAA4ICAQB4
61xtgPyDPtSgkq58CFDK8PkwiP3S+Amyvy/7XEOecjvmyclIOSZamNf7Q7Qlp8Th
gdyRf82LVYKfGIaurCkgnEZc/UuwmB70EOyZDkQ+olOaYvbxIRhZSmeCDCRgWbFK
SK7uAr3BzRVov5/cYlwoTOe4eYdufL3/FKFuS9KdJhmtg/WJ2pOlPlI32uqsrszO
hpTx1QhVdkEG2nWODrnuWWj4Ubyiz7vR8GDXa5vOvvEFSEyTEEziYorJKLfRDceu
PLMb6mx+yUx9McVqNVLiniH3o9v04G9HhFa6QFI+etmHwNujASQcENpta3rSSJ4g
ZF9KFM5/kNOR0EkgPEnN/rG/1yeiERlY+NJHzKbgJA4dA4vDC4svjvUqWkzPZx/F
9AQ55lB7bR583Tk410SJIOIDVynllPnokHkdhtiYbO66yryGSbvuqZPzaQqPdhm6
YfXGpRknFJIWKOelGRNc/Kn8qJyH2GCWwDPW547NnE0SVsZmlaZFvVZ+9+jTSv5J
XwJr2KO3nZD5YvF8lmb8byN6XVK3gGioOsWnX2KjhBz+snpcUZR2EEzEtBhS0a8u
A+LS3/fA6To+WVvgI7rdZKx/FhJSrwZ6LyS175nTQeHEFhHy3L2apLXNNNXi6NaI
LuO0ctJkBM9dySlYG1QFoS124nsNapvlGCh5SWWMvQ==
-----END CERTIFICATE-----)EOF";

// Client Certificate (Identifies this device)
const char* client_cert = R"EOF(-----BEGIN CERTIFICATE-----
MIIEWjCCAkKgAwIBAgIIRI8n+XRivoIwDQYJKoZIhvcNAQELBQAwbTELMAkGA1UE
BhMCTEsxEDAOBgNVBAgMB1dlc3Rlcm4xEDAOBgNVBAcMB0NvbG9tYm8xEjAQBgNV
BAoMCVByb3RvbmVzdDEMMAoGA1UECwwDSW9UMRgwFgYDVQQDDA9Qcm90b25lc3RS
b290Q0EwHhcNMjUxMTI4MDcxOTAxWhcNMzAxMTI3MDcxOTAxWjA2MRMwEQYDVQQD
DApkZXZpY2U5OTg4MRIwEAYDVQQKDAlQcm90b25lc3QxCzAJBgNVBAYTAkxLMIIB
IjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAyPXruHU/64Z1aE7FrW/q56x3
LYvegbS1uS6Pfbyzmia1j3v2FDsJYqt0Udl5mAN9FRNuJVXIIoBT9ifWAbamFs7Y
inJOoM7BBEjtp97eBIMktD99Q5lbvZ/hYz1shATwJiIJg0bEg1EmaFe6iwLsIfIP
9EJymRcefJ2ZBQpG+pAX2+ZOT/ASmCxpBicFb/9tDiJiw1HRhLyQ05S8BblTLDmb
cz/dMKL2Gt9CKN40r5yOUdKPzP6TXrnjMzSqzPLG7nDuSy0JSXTyyWWQ9H8FgS+F
Z/vNyRYoXnIUVAX1Fb7SukufKAzphnUiJHmEmFtAGgYIED/LG6INCMZ0gzqjNQID
AQABozUwMzAMBgNVHRMBAf8EAjAAMA4GA1UdDwEB/wQEAwIFoDATBgNVHSUEDDAK
BggrBgEFBQcDAjANBgkqhkiG9w0BAQsFAAOCAgEA2BYxHrAYJwLI6rOYY9iykgd8
o8ZuHBFs1tG7Nc/VRMaSWsguf1bKFmEokLJZT59rrFD1KhuiDrPb6H00eOTR22eB
kryAii7C7a8hg+xLaOYXwm/XmQkYav0gS6pfvDIOIs1O9Y3xGIdbhj+Q5HsctuLg
PQlOJ2pPMT8jyGuWQnlP4+uBrbBurmc4Ng115/8snQRblaFllEne86EIzXliJBTn
fNwEAiUVEQubuidqwmyi8/8rPHmaSHN1tCXEZzs6TTwGE2Ok2cagv6/pJR28dRPl
ZGYMDjv/nY1qUaXHoIKX+gBSSiDX9a825A3qPaMq3ylHvVfD4WkzjWjW7ZI3phth
ZW8MoRo5zZRNvRtVvJ8AAVYW+gIb/mSri0CrX72K5uIz/nWwmxkhHnw/y7rE/pzK
U+zWI5Kll/m0vgSwA4YMl2XPXXdQ+lW4ALH8BCz0wjN3NiuNBVJQ4mbwYjJZ7nrh
4LkYR2z+z1prnaE0nGywVmRUkxU1LB5mOXdtsXECmFiRfQjvzg09zxZEWYlteKpF
OHbuYn1BP/xykwhtwnY5BS6Fxr04FHUKoc7bvGry7fuDJhnYq8Jr4uUAOv93C/yC
GK61575Rk+ZKH6KbK43yeyY0bBWvtVGKVDACfvrsu3rjlTPFvrs+nf1uIcfRqz+c
fVITR7vwEB8NRHygS+o=
-----END CERTIFICATE-----)EOF";

// Client Key (Private key for this device)
const char* client_key = R"EOF(-----BEGIN PRIVATE KEY-----
MIIEuwIBADANBgkqhkiG9w0BAQEFAASCBKUwggShAgEAAoIBAQDI9eu4dT/rhnVo
TsWtb+rnrHcti96BtLW5Lo99vLOaJrWPe/YUOwliq3RR2XmYA30VE24lVcgigFP2
J9YBtqYWztiKck6gzsEESO2n3t4EgyS0P31DmVu9n+FjPWyEBPAmIgmDRsSDUSZo
V7qLAuwh8g/0QnKZFx58nZkFCkb6kBfb5k5P8BKYLGkGJwVv/20OImLDUdGEvJDT
lLwFuVMsOZtzP90wovYa30Io3jSvnI5R0o/M/pNeueMzNKrM8sbucO5LLQlJdPLJ
ZZD0fwWBL4Vn+83JFihechRUBfUVvtK6S58oDOmGdSIkeYSYW0AaBggQP8sbog0I
xnSDOqM1AgMBAAECgf9kT4Fsf2N69mwSSYjQifqlPDqKJjTYrkkr75HVH0n1A8sv
VAyTnuRr3CmPQ+yk4j17NW6Oxp5Wmm68XiYZa7cOYlYiMxExDye3V0IlLeM3FD8r
ufMD3XbbZ051cdg46WKtE+Krtt48G+pG4hXgBKe1JXpjhMeKozaCRrq/knQAL8FI
7Nan4KoVLWbUw3rn2FP3WZ0Tjx5BCMTTUYAOPB96Wp7wgUDtybD+dCy1ztSs4O5N
jUoKXcN98LBQq571nQqInH8tvNWOFJ4qARHcuJCvqTFKSbljACI2uBlbdnMC3EPW
1MIE98loLMUTTSAv54Fu40mqvf775oK02pMZECMCgYEA4i3wzl80ny1FDHAXlbzQ
yVXmOJ73SttkiVzC5LroVIstIJiSRBRLoCs8sEjWCSE0pCMltW4ZanaerssLBS6i
P3wASHKGmFnzHnAfeYRFWf+WtA4B/sGgt8XXZn3ynP/X/SQ5CaTDUepxce4eSpbl
d6Qgok0bfoqQOE/myKElJXcCgYEA43TJ5PKWv8SDXklQx8tt/hsLWhVpcpK3JIHz
GjpRkSnAlXRl8vcNiwhi1xdx+ss7V5LgnMwNeeWxz0xl4CvMBTh3dJzLntsScLFR
7ev+bikjuLGXCxDh3cdn01FNHQn6B0UsbuPay1/9nD/xymncSJJMszX9DN1njoii
uLcqV7MCgYBItnY9ElRre/U/y2V5qQsCPxBVUZ20vhVzJ5QsTn5Ud63ZVdNn+ZJa
eqv3DGNq6fbvcbE0w6F+HYZkMThowRY+DJJWuCLXJcvIFEm6GjDlfwqm9f3kNcGC
cyMNex4dJQ79/cAsfoCgfBtegivQ1PQOY4BuTRWyt78nq2BJTa0QfwKBgQDDKk2l
1gVFjG+P8maO2F2LoFbwN9kfxwXAHISkZ4/fd6zYUGS9wf/r4Qk2N9bD86f6b3us
7mVNx6n3Dj2HyOypOhc9huAscRr0eSGsfUb17PTKoA7THuw+6L+MkYESPqI7pL4I
dBgjUzz/2do07PpnhqirSNLVPBCEO3cr+XYqgwKBgDysju1u4kwIeWIeOqNtl4tM
ITq0yMIdQbcuFI3nUkqiV5aSGsK3YyM0ooWu+x2Df0NJS7NsFCvhqh4PNueVhnYM
hFesFL9AAPGAvI7WKTod0ozdjNDGkJsS+1yHSAsTcXBPLKYwj+I3fcGTacasgpnz
LuX7AsmjrINTRo4m+GiB
-----END PRIVATE KEY-----)EOF";

// --------------------------------------------------------------------------
// 3. OBJECTS
// --------------------------------------------------------------------------
WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

// Non-blocking blink variables
unsigned long previousMillis = 0;
const long interval = 500; 
int ledState = LOW;

// --------------------------------------------------------------------------
// 4. HELPER FUNCTIONS
// --------------------------------------------------------------------------

// Publishes status JSON back to the platform
void publishStatus(String status, String otaId) {
  // Create JSON Payload: {"status": "completed", "otaId": "33"}
  StaticJsonDocument<200> doc;
  doc["status"] = status;
  doc["otaId"]  = otaId;

  char buffer[200];
  serializeJson(doc, buffer);
  
  mqtt.publish(topic_status.c_str(), buffer);
  Serial.print("Published status: ");
  Serial.println(buffer);
}

// Executes the OTA Process
void execOTA(String url, String otaId) {
  Serial.println("Starting OTA Update...");
  
  // Note: We need a new secure client for the file download (HTTPS)
  // Reusing the MQTT client can cause connection drops.
  WiFiClientSecure otaClient;
  
  // CRITICAL: In production, you should use setCACert() for the FILE SERVER too.
  // For simplicity here, we assume the file server uses a public CA or we setInsecure.
  otaClient.setInsecure(); 
  
  // Set the LED to ON steady to indicate update in progress
  digitalWrite(LED_PIN, HIGH);

  // Use HTTPUpdate library to handle the stream and flash writing
  // This handles the "Downloading" step automatically
  t_httpUpdate_return ret = httpUpdate.update(otaClient, url);

  switch (ret) {
    case HTTP_UPDATE_FAILED:
      Serial.printf("HTTP_UPDATE_FAILED Error (%d): %s\n", httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
      publishStatus("failed", otaId);
      break;

    case HTTP_UPDATE_NO_UPDATES:
      Serial.println("HTTP_UPDATE_NO_UPDATES");
      publishStatus("failed", otaId);
      break;

    case HTTP_UPDATE_OK:
      Serial.println("HTTP_UPDATE_OK");
      // The device will restart automatically after this, 
      // so we try to publish success quickly before the reboot trigger.
      publishStatus("completed", otaId); 
      delay(1000); // Give time for MQTT packet to leave
      break;
  }
}

// MQTT Callback: Handles incoming messages
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");

  // 1. Convert payload to String
  String msg;
  for (int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  Serial.println(msg);

  // 2. Parse JSON
  // Expected: { "url": "https://...", "otaId": "33", ... }
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, msg);

  if (error) {
    Serial.print("deserializeJson() failed: ");
    Serial.println(error.c_str());
    return;
  }

  // 3. Extract Data
  const char* url = doc["otaUrl"];
  const char* otaId = doc["otaId"]; // Or "version" depending on your backend

  if (url && otaId) {
    // 4. Trigger OTA
    execOTA(String(url), String(otaId));
  }
}

void reconnect() {
  while (!mqtt.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect with Device ID
    if (mqtt.connect(device_id)) {
      Serial.println("connected");
      // Subscribe to the pending command topic
      mqtt.subscribe(topic_pending.c_str());
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqtt.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// --------------------------------------------------------------------------
// 5. MAIN SETUP & LOOP
// --------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  // 1. Connect WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // 2. Configure Secure Client (Mutual TLS)
  espClient.setCACert(root_ca);
  espClient.setCertificate(client_cert);
  espClient.setPrivateKey(client_key);

  // 3. Configure MQTT
  mqtt.setServer(mqtt_server, mqtt_port);
  mqtt.setCallback(callback);
  
  // Set buffer size if your JSON payloads are large
  mqtt.setBufferSize(1024); 
}

void loop() {
  if (!mqtt.connected()) {
    reconnect();
  }
  mqtt.loop();

  // Non-blocking Blink Logic
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    if (ledState == LOW) {
      ledState = HIGH;
    } else {
      ledState = LOW;
    }
    digitalWrite(LED_PIN, ledState);
  }
}