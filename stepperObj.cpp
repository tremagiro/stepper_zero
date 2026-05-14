#include "StepperObj.h"

// StepperObjのコンストラクタ
StepperObj::StepperObj(int a, int aa, int b, int bb, int sw){
  stepper_a = a;
  stepper__a = aa;
  stepper_b = b;
  stepper__b = bb;
  limit_sw = sw;
  Serial.printf("Set stepper obj, pinA : %d, pinAA : %d, pinB : %d, pinBB : %d, limit SW : %d\n", a, aa, b, bb, sw);
}
// 初期化
void StepperObj::begin(){
  pinMode(stepper_a, OUTPUT);
  pinMode(stepper__a, OUTPUT);
  pinMode(stepper_b, OUTPUT);
  pinMode(stepper__b, OUTPUT);
  pinMode(limit_sw, INPUT_PULLUP);
}
// ステッピングモーターを回転するための信号を出力する
void StepperObj::writeStepper(int aOut, int aaOut, int bOut, int bbOut){
  digitalWrite(stepper_a, aOut);
  digitalWrite(stepper__a, aaOut);
  digitalWrite(stepper_b, bOut);
  digitalWrite(stepper__b, bbOut);
}
// ステッピングモーターを回転するための信号を停止する
void StepperObj::stopStepper(){
  digitalWrite(stepper_a, LOW);
  digitalWrite(stepper__a, LOW);
  digitalWrite(stepper_b, LOW);
  digitalWrite(stepper__b, LOW);
}
// リミットスイッチの確認
bool StepperObj::isLimitSW(){
  return digitalRead(limit_sw);
}
// tmpStepの値取得用メソッド
int StepperObj::getTmpStep(){
  return tmpStep;
}
// goalStepの値取得用メソッド
int StepperObj::getGoalStep(){
  return goalStep;
}
// tmpStepの値更新用メソッド
void StepperObj::setTmpStep(int step){
  tmpStep = step;
}
// goalStepの値更新用メソッド
void StepperObj::setGoalStep(int step){
  goalStep = step;
}