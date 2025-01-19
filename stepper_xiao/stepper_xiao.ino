#include <Stepper.h>

#define STEPPER_X 0
#define STEPPER__X 1
#define STEPPER_Y 2
#define STEPPER__Y 3
#define LIMIT_SW 7

#define STEPS 120

boolean isLimited();
Stepper stepper(STEPS, STEPPER_X, STEPPER__X, STEPPER_Y, STEPPER__Y);

void setup() {
  stepper.setSpeed(120);
  pinMode(LIMIT_SW, INPUT_PULLUP);
  Serial.begin(115200);
}

void loop() {
  stepper.step(360);
  delay(1000);
}

boolean isLimited(){
  return !digitalRead(LIMIT_SW);
}
