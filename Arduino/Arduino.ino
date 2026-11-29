#include <DHT.h>
#include <SoftwareSerial.h>

#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

SoftwareSerial BT(10, 11);

int gasLED = 5;
int waterLED = 6;
int buzzer = 8;

int gasLimit = 450;
int waterLimit = 900;
float temperatureLimit = 50.0;

// Print to both USB and Bluetooth
void printBoth(String message)
{
  Serial.println(message);
  BT.println(message);
}

void setup()
{
  Serial.begin(9600);
  BT.begin(9600);

  dht.begin();

  pinMode(gasLED, OUTPUT);
  pinMode(waterLED, OUTPUT);
  pinMode(buzzer, OUTPUT);

  printBoth("-------------------------------");
  printBoth("     WORM-E SENSOR SYSTEM");
  printBoth("-------------------------------");
}

void loop()
{
  int gas = analogRead(A0);
  int water = analogRead(A1);

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  bool gasDetected = gas > gasLimit;
  bool waterDetected = water < waterLimit;

  bool highTemperature = !isnan(temperature) &&
                         temperature >= temperatureLimit;

  digitalWrite(gasLED, gasDetected ? HIGH : LOW);
  digitalWrite(waterLED, waterDetected ? HIGH : LOW);

  if (gasDetected || waterDetected || highTemperature)
  {
    tone(buzzer, 1000);
  }
  else
  {
    noTone(buzzer);
  }

  printBoth("");
  printBoth("========== LIVE STATUS ==========");

  printBoth("Gas Reading: " + String(gas));
  printBoth("Water Reading: " + String(water));

  if (gasDetected)
  {
    printBoth("!!! WARNING: GAS DETECTED !!!");
  }

  if (waterDetected)
  {
    printBoth("!!! WARNING: WATER DETECTED !!!");
  }

  if (!isnan(temperature) && !isnan(humidity))
  {
    printBoth("Temperature: " + String(temperature) + " C");
    printBoth("Humidity: " + String(humidity) + " %");

    if (highTemperature)
    {
      printBoth("!!! WARNING: HIGH TEMPERATURE !!!");
    }
  }
  else
  {
    printBoth("WARNING: DHT22 READING ERROR");
  }

  if (!gasDetected && !waterDetected &&
      !highTemperature && !isnan(temperature) &&
      !isnan(humidity))
  {
    printBoth("STATUS: NORMAL");
  }

  printBoth("----------------------------");

  delay(2000);
}
