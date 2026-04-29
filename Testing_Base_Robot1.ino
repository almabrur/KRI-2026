#include <Ps3Controller.h>
#include <ESP32Servo.h>

//UPDATE LEDC
const int freq = 5000;
const int resolution = 8;

#define CH_W1 0
#define CH_W2 1
#define CH_W3 2
#define CH_W4 3
#define CH_LIFTER 4


Servo servo;       // nama servo (capit)

// ===================== WHEEL =====================
// W1 = depan kiri (m2 depan)
#define W1_PWM 18
#define W1_IN1 23
#define W1_IN2 5

// W2 = depan kanan (m1 depan)
#define W2_PWM 19
#define W2_IN1 25
#define W2_IN2 4

// W3 = belakang kiri (m2 belakang)
#define W3_PWM 21
#define W3_IN1 13
#define W3_IN2 14

// W4 = belakang kanan (m1 belakang)
#define W4_PWM 22
#define W4_IN1 26
#define W4_IN2 27

// ===================== LIFTER =====================
#define m3_in3 17
#define m3_in4 16
#define m3_EnB 10

// ===================== SERVO =====================
#define servoPin 32

// ===================== KECEPATAN =====================
int speed = 150;
int lastSpeed = -1;

// ===================== SISTEM GERAK =====================
enum Gerak { STOP, MAJU, MUNDUR, KANAN, KIRI, MAJUKANAN, MAJUKIRI, MUNDURKANAN, MUNDURKIRI, PUTARKANAN, PUTARKIRI};
Gerak lastGerak = STOP;

// ===================== SISTEM MILLIS =====================
unsigned long lastLoop = 0;
const int loopInterval = 10;

unsigned long lastServo = 0;
const int servoInterval = 35;

// ===================== SERVO =====================
int pos = 0;
int stepBuka = 8;
int stepTutup = 8;

void setup() {
  Ps3.attach(notify);
  Ps3.begin("DC:1E:E7:07:70:00");

  pinMode(W1_PWM, OUTPUT);   pinMode(W2_PWM, OUTPUT);   pinMode(m3_in3, OUTPUT);
  pinMode(W1_IN1, OUTPUT);   pinMode(W2_IN1, OUTPUT);   pinMode(m3_in4, OUTPUT);
  pinMode(W1_IN2, OUTPUT);   pinMode(W2_IN2, OUTPUT);   pinMode(m3_EnB, OUTPUT);
  pinMode(W3_IN1, OUTPUT);   pinMode(W4_IN1, OUTPUT);
  pinMode(W3_IN2, OUTPUT);   pinMode(W4_IN2, OUTPUT);
  pinMode(W3_PWM, OUTPUT);   pinMode(W4_PWM, OUTPUT);

  servo.attach(servoPin);
  servo.write(pos);

  //UPDATE LEDC

  ledcSetup(CH_W1, freq, resolution);
  ledcSetup(CH_W2, freq, resolution);
  ledcSetup(CH_W3, freq, resolution);
  ledcSetup(CH_W4, freq, resolution);
  ledcSetup(CH_LIFTER, freq, resolution);

  ledcAttachPin(W1_PWM, CH_W1);
  ledcAttachPin(W2_PWM, CH_W2);
  ledcAttachPin(W3_PWM, CH_W3);
  ledcAttachPin(W4_PWM, CH_W4);
  ledcAttachPin(m3_EnB, CH_LIFTER);
}

void loop() {
  if(millis()-lastLoop>=loopInterval) {
    lastLoop = millis();
    if (!Ps3.isConnected()) return;
  }
}

void notify() {
  // Speed control
  if (Ps3.data.button.l1) speed = 255; 
  else if (Ps3.data.button.r1) speed = 100;
  else speed = 150;

  int ly = Ps3.data.analog.stick.ly;
  int rx = Ps3.data.analog.stick.rx;
  int deadzone = 63;

  Gerak now = STOP;

  if (ly < -deadzone && rx > deadzone) now = MAJUKANAN;
  else if (ly < -deadzone && rx < -deadzone) now = MAJUKIRI;
  else if (ly > deadzone && rx > deadzone) now = MUNDURKANAN;
  else if (ly > deadzone && rx < -deadzone) now = MUNDURKIRI;
  else if (ly < -deadzone) now = MAJU;
  else if (ly > deadzone) now = MUNDUR;
  else if (rx > deadzone) now = KANAN;
  else if (rx < -deadzone) now = KIRI;
  else now = STOP;

  if (Ps3.data.button.r2) now = PUTARKANAN;
  else if (Ps3.data.button.l2) now = PUTARKIRI;

  if (now != lastGerak || speed != lastSpeed) {

    switch(now) {

      case MAJU:
        applyMotor(LOW,HIGH, LOW,HIGH, HIGH,LOW, HIGH,LOW, speed);
        break;

      case MUNDUR:
        applyMotor(HIGH,LOW, HIGH,LOW, LOW,HIGH, LOW,HIGH, speed);
        break;

      case KANAN:
        applyMotor(HIGH,LOW, LOW,HIGH, LOW,HIGH, HIGH,LOW, speed);
        break;

      case KIRI:
        applyMotor(LOW,HIGH, HIGH,LOW, HIGH,LOW, LOW,HIGH, speed);
        break;

      case MAJUKANAN:
        applyMotor(LOW,LOW, LOW,HIGH, LOW,LOW, HIGH,LOW, speed);
        break;

      case MUNDURKANAN:
        applyMotor(HIGH,LOW, LOW,LOW, LOW,HIGH, LOW,LOW, speed);
        break;

      case MAJUKIRI:
        applyMotor(LOW,HIGH, LOW,LOW, HIGH,LOW, LOW,LOW, speed);
        break;

      case MUNDURKIRI:
        applyMotor(LOW,LOW, HIGH,LOW, LOW,LOW, LOW,HIGH, speed);
        break;

      case PUTARKANAN:
        applyMotor(HIGH,LOW, HIGH,LOW, HIGH,LOW, HIGH,LOW, speed);
        break;

      case PUTARKIRI:
        applyMotor(LOW,HIGH, LOW,HIGH, LOW,HIGH, LOW,HIGH, speed);
        break;

      case STOP:
        motorStop();
        break;
    }

    lastGerak = now;
    lastSpeed = speed;
  }

  // Lifter
  if (Ps3.data.button.triangle) lifterNaik();
  else if (Ps3.data.button.cross) lifterTurun();
  else lifterStop();

  // Servo
  if (Ps3.data.button.square) servoCapit();
  else if (Ps3.data.button.circle) servoLepas();    
}

// ===================== MOTOR =====================
void applyMotor(
  int w1_1,int w1_2,
  int w2_1,int w2_2,
  int w3_1,int w3_2,
  int w4_1,int w4_2,
  int spd
) {
  // roda 1
  digitalWrite(W1_IN1, w1_1);
  digitalWrite(W1_IN2, w1_2);

  // roda 2
  digitalWrite(W2_IN1, w2_1);
  digitalWrite(W2_IN2, w2_2);

  // roda 3
  digitalWrite(W3_IN1, w3_1);
  digitalWrite(W3_IN2, w3_2);

  // roda 4
  digitalWrite(W4_IN1, w4_1);
  digitalWrite(W4_IN2, w4_2);

  ledcWrite(CH_W1, spd);
  ledcWrite(CH_W2, spd);
  ledcWrite(CH_W3, spd);
  ledcWrite(CH_W4, spd);

}

void motorStop() {
  applyMotor(LOW,LOW,  LOW,LOW,  LOW,LOW,  LOW,LOW, 0);
}
// ===================== LIFTER =====================
void lifterNaik() {
  digitalWrite(m3_in3,HIGH);
  digitalWrite(m3_in4,LOW);
  ledcWrite(CH_LIFTER, 255);
}

void lifterTurun() {
  digitalWrite(m3_in3,LOW);
  digitalWrite(m3_in4,HIGH);
  ledcWrite(CH_LIFTER, 255);
}

void lifterStop() {
  digitalWrite(m3_in3,LOW);
  digitalWrite(m3_in4,LOW);
  ledcWrite(CH_LIFTER, 0);
}

// ===================== SERVO =====================
void servoCapit() {
  if(millis()-lastServo>=servoInterval) {
    lastServo=millis();
    if(pos>0) pos-=stepBuka;
    servo.write(pos);
  }
}

void servoLepas() {
  if(millis()-lastServo>=servoInterval) {
    lastServo=millis();
    if(pos<180) pos+=stepTutup;
    servo.write(pos);
  }
}

