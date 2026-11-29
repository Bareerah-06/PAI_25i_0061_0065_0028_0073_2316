#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Motor pins
#define PWMA 25
#define AIN1 26
#define AIN2 27

#define PWMB 33
#define BIN1 32
#define BIN2 14

#define STBY 13

// IR sensor
#define IR_PIN 19
#define OBSTACLE LOW

// Motor speeds
#define DRIVE_SPEED 150
#define TURN_SPEED 210

// Movement timing
#define REVERSE_TIME 600
#define TURN_TIME 1000
#define EXTRA_TURN_TIME 300

// Servo configuration
#define SERVO_1 0
#define SERVO_2 1

#define SERVO_LEFT 900
#define SERVO_RIGHT 2100
#define SERVO_INTERVAL 800

bool servoRight = false;

unsigned long servoTimer = 0;
unsigned long explorationTimer = 0;
unsigned long explorationInterval = 5000;


// ==============================
// MOTOR MOVEMENT
// ==============================

void forward()
{
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);

  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, HIGH);

  analogWrite(PWMA, DRIVE_SPEED);
  analogWrite(PWMB, DRIVE_SPEED);
}

void backward()
{
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);

  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);

  analogWrite(PWMA, DRIVE_SPEED);
  analogWrite(PWMB, DRIVE_SPEED);
}

void right()
{
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);

  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);

  analogWrite(PWMA, TURN_SPEED);
  analogWrite(PWMB, TURN_SPEED);
}

void stopMotors()
{
  analogWrite(PWMA, 0);
  analogWrite(PWMB, 0);
}


// ==============================
// SERVO MOVEMENT
// ==============================

void moveServos()
{
  if (servoRight)
  {
    pwm.writeMicroseconds(SERVO_1, SERVO_RIGHT);
    pwm.writeMicroseconds(SERVO_2, SERVO_LEFT);
  }
  else
  {
    pwm.writeMicroseconds(SERVO_1, SERVO_LEFT);
    pwm.writeMicroseconds(SERVO_2, SERVO_RIGHT);
  }
}

void updateServos()
{
  if (millis() - servoTimer >= SERVO_INTERVAL)
  {
    servoTimer = millis();

    servoRight = !servoRight;

    moveServos();
  }
}

void movementDelay(unsigned long duration)
{
  unsigned long start = millis();

  while (millis() - start < duration)
  {
    updateServos();
    delay(1);
  }
}


// ==============================
// IR OBSTACLE DETECTION
// ==============================

bool obstacleDetected()
{
  // Confirm obstacle with 3 readings
  for (int i = 0; i < 3; i++)
  {
    if (digitalRead(IR_PIN) != OBSTACLE)
      return false;

    movementDelay(10);
  }

  return true;
}

bool pathClear()
{
  // Require 5 consecutive clear readings
  for (int i = 0; i < 5; i++)
  {
    if (digitalRead(IR_PIN) == OBSTACLE)
      return false;

    movementDelay(30);
  }

  return true;
}


// ==============================
// OBSTACLE AVOIDANCE
// ==============================

void avoidObstacle()
{
  Serial.println("Obstacle detected!");

  stopMotors();
  movementDelay(200);

  // Move away from obstacle
  backward();
  movementDelay(REVERSE_TIME);

  stopMotors();
  movementDelay(150);

  // Commit to one turning direction
  Serial.println("Turning right");

  right();
  movementDelay(TURN_TIME);

  // Continue turning right until clear
  for (int i = 0; i < 8; i++)
  {
    stopMotors();
    movementDelay(100);

    if (pathClear())
    {
      // Turn slightly further to avoid the edge
      right();
      movementDelay(EXTRA_TURN_TIME);

      stopMotors();
      movementDelay(100);

      if (pathClear())
      {
        Serial.println("Path clear!");

        forward();
        return;
      }
    }

    right();
    movementDelay(400);
  }

  // Stop if no clear direction is found
  stopMotors();

  Serial.println("No clear path found");
  movementDelay(1000);
}


// ==============================
// NATURAL EXPLORATION
// ==============================

void explore()
{
  int action = random(0, 4);

  switch (action)
  {
    case 0:

      Serial.println("Exploring right");

      right();
      movementDelay(random(800, 1300));

      break;

    case 1:

      Serial.println("Inspecting surroundings");

      stopMotors();
      movementDelay(random(400, 800));

      break;

    case 2:

      Serial.println("Changing direction");

      right();
      movementDelay(random(400, 700));

      break;

    case 3:

      Serial.println("Continuing forward");

      break;
  }
}


// ==============================
// SETUP
// ==============================

void setup()
{
  Serial.begin(115200);

  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);

  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  pinMode(STBY, OUTPUT);
  pinMode(IR_PIN, INPUT);

  digitalWrite(STBY, LOW);

  stopMotors();

  // PCA9685
  Wire.begin(21, 18);

  if (!pwm.begin())
  {
    Serial.println("PCA9685 not detected!");

    while (true)
      delay(100);
  }

  pwm.setPWMFreq(50);

  pwm.setPWM(SERVO_1, 0, 4096);
  pwm.setPWM(SERVO_2, 0, 4096);

  randomSeed(micros());

  Serial.println("Starting in 5 seconds");

  delay(5000);

  digitalWrite(STBY, HIGH);

  servoTimer = millis();
  explorationTimer = millis();

  moveServos();

  Serial.println("WORM-E STARTED!");
}


// ==============================
// MAIN LOOP
// ==============================

void loop()
{
  updateServos();

  // Obstacle avoidance has priority
  if (obstacleDetected())
  {
    avoidObstacle();

    explorationTimer = millis();

    return;
  }

  // Occasional exploration
  if (millis() - explorationTimer >= explorationInterval)
  {
    explore();

    explorationInterval = random(3000, 7000);
    explorationTimer = millis();

    return;
  }

  // Normal forward movement
  forward();

  delay(10);
}
