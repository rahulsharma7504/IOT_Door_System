#include <Arduino.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"

const int SERVO_PIN = 19;
const int BUTTON_PIN = 4;
const int BUZZER_PIN = 2;

// Objects for the LCD, Servo, and WebServer
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo doorServo;
WebServer server(80);
bool doorOpen = false;

// Function to handle the root URL
void handleRoot()
{
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Smart Door Control</title>
</head>
<body style="font-family:Arial; text-align:center;">

<h2>Smart Door Control</h2>

<button onclick="doorOpen()" style="font-size:20px;padding:15px 30px;">
OPEN
</button>

<br><br>

<button onclick="doorClose()" style="font-size:20px;padding:15px 30px;">
CLOSE
</button>

<script>
function doorOpen() {
  fetch('/open');
}

function doorClose() {
  fetch('/close');
}
</script>

</body>
</html>
)rawliteral";

  server.send(200, "text/html", page);
}

void handleOpen()
{
  for (int pos = 0; pos <= 180; pos += 1)
  {                       // goes from 0 degrees to 180 degrees
    doorServo.write(pos); // tell servo to go to position in variable 'pos'
    delay(10);
    digitalWrite(BUZZER_PIN, HIGH); // turn on buzzer
    delay(20);
    digitalWrite(BUZZER_PIN, LOW); // turn off buzzer
  }
  doorOpen = true;
  digitalWrite(BUZZER_PIN, HIGH);
  delay(100);
  digitalWrite(BUZZER_PIN, LOW);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Door Open");

  server.send(200, "text/plain", "Door Opened");
}

void handleClose()
{
  for (int pos = 180; pos >= 0; pos -= 1)
  {                       // goes from 180 degrees to 0 degrees
    doorServo.write(pos); // tell servo to go to position in variable 'pos'
    delay(10);
    digitalWrite(BUZZER_PIN, HIGH); // turn on buzzer
    delay(20);
    digitalWrite(BUZZER_PIN, LOW); // turn off buzzer
  }

  doorOpen = false;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Door Close");

  server.send(200, "text/plain", "Door Closed");
}

//

void setup()
{
  Serial.begin(115200);
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  // LCD Connect code Here start
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("System Ready");

  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());
  // LCD Connect code Here end

  // Start the web server and define routes
  server.on("/", handleRoot);
  server.on("/open", handleOpen);
  server.on("/close", handleClose);
  server.begin();

  // Print the server start message to the serial monitor

  Serial.println("HTTP Server Started");

  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // doorServo.setPeriodHertz(50);
  doorServo.attach(SERVO_PIN);

  doorServo.write(0);
  delay(2000);

  Serial.println("Smart Door Test Started");
}

void loop()
{
  server.handleClient();

  if (digitalRead(BUTTON_PIN) == LOW)
  {
    delay(20);

    if (digitalRead(BUTTON_PIN) == LOW)
    {
      if (!doorOpen)
      {
        Serial.println("Door Open");
        for (int pos = 0; pos <= 180; pos += 1)
        {                       // goes from 0 degrees to 180 degrees
          doorServo.write(pos); // tell servo to go to position in variable 'pos'
          delay(10);
          digitalWrite(BUZZER_PIN, HIGH); // turn on buzzer
          delay(20);
          digitalWrite(BUZZER_PIN, LOW); // turn off buzzer
        }

        doorOpen = true;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Door Opened");
      }
      else
      {
        Serial.println("Door Close");
        doorServo.write(0);
        doorOpen = false;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Door Closed");
        for (int pos = 180; pos >= 0; pos -= 1)
        {                       // goes from 180 degrees to 0 degrees
          doorServo.write(pos); // tell servo to go to position in variable 'pos'
          delay(10);
          digitalWrite(BUZZER_PIN, HIGH); // turn on buzzer
          delay(20);
          digitalWrite(BUZZER_PIN, LOW); // turn off buzzer
        }
      }

      while (digitalRead(BUTTON_PIN) == LOW)
      {
        delay(10);
      }
    }
  }
}