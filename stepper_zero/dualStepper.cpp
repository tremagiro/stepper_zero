#include "stepper_zero.h"

// DualStepperのコンストラクタ
DualStepper::DualStepper(AvatarTranstexhterStepperSlave* pStepSlave, StepperObj* pStepA, StepperObj* pStepB,int st, int max){
  pStepperSlave = pStepSlave;
  pStepperA = pStepA;
  pStepperB = pStepB;
  // step = st;
  // speed = sp;
  minimulStep = st;
  maximum = max;
}
// 初期化
void DualStepper::begin(){
  pStepperSlave->init();
  pStepperA->begin();
  pStepperB->begin();
}
// ステッピングモーターを稼働させるメソッド
void DualStepper::writeStepper(){
  //1-2相励磁のパルスパターン
  static bool pulseUnipolar[8][4] ={
    //x,y,_x,_y
    {1, 0, 0, 0},
    {1, 0, 0, 1},
    {0, 0, 0, 1},
    {0, 0, 1, 1},
    {0, 0, 1, 0},
    {0, 1, 1, 0},
    {0, 1, 0, 0},
    {1, 1, 0, 0}
  };
  do{
    // どのステッピングモーターを動作するか選択する
    setDoStep(pStepperSlave->getMode(), doStepper);
    // 右回転
    if(doStepper->getGoalStep() > doStepper->getTmpStep()){
      // 最大値を超えていないか
      if(doStepper->getTmpStep() < maximum){
        doStepper->setTmpStep(doStepper->getTmpStep() + 1);
      }else{
        // 最大値を目標値とする
        doStepper->setTmpStep(maximum);
      }
    }
    // 左回転
    else if(doStepper->getGoalStep() < doStepper->getTmpStep()){
      doStepper->setTmpStep(doStepper->getTmpStep() - 1);
      // リミットスイッチがON
      if(doStepper->isLimitSW() == LOW){
        // 目標値＝現在値＝0
        doStepper->setGoalStep(0);
        doStepper->setTmpStep(0);
      // 現在値 <= 0 リミットスイッチがOFF  
      }else if(doStepper->getTmpStep() <= 0){
        // 現在値=8
        doStepper->setTmpStep(8);
      }
    }
    doStepper->writeStepper(
      pulseUnipolar[abs(doStepper->getTmpStep()) % 8][0],
      pulseUnipolar[abs(doStepper->getTmpStep()) % 8][1],
      pulseUnipolar[abs(doStepper->getTmpStep()) % 8][2],
      pulseUnipolar[abs(doStepper->getTmpStep()) % 8][3]
    );
  }while(isDoStep(pStepperSlave->getMode()));
  // フラグのリセット
  isStepperA = false;
  isStepperB = false;
  // 以前の処理開始時間の取得なし
  if(isBaseTimeFlug == false){
    // 基準時間を取得する
    saveBaseTime = micros();
  }
  // 回転速度に則した待機時間分待った
  long delayMicroSpeed = ((60 * pow(10, 6)) / pStepperSlave->getSpeed()) / (360.0 / minimulStep);
  while((micros() - saveBaseTime) < delayMicroSpeed){
    // Serial.println("waiting delayMicroSpeed");
    delay(1);
  }
  // 基準時間を取得する
  saveBaseTime = micros();
  Serial.printf("tmpStep : %d, speed : %d \n", doStepper->getTmpStep(), pStepperSlave->getSpeed());
  isBaseTimeFlug = true;
}
// ステッピングモーターの出力ピンを解放する
void DualStepper::stopStepper(){
  mode_stepper mode = pStepperSlave->getMode();
  switch(mode){
    case DUAL:
      pStepperA->stopStepper();
      pStepperB->stopStepper();
    break;
    case A:
      pStepperA->stopStepper();
    break;
    case B:
      pStepperB->stopStepper();
    break;
  }
}
// 以前設定した情報を読み込む
void DualStepper::readInfo(){
  LittleFS.begin();
  int step, speed;
  JsonDocument doc;
  File f = LittleFS.open(saveFile, "r");
  // ファイルがある場合
  if(f.isFile() == true){
    DeserializationError error = deserializeJson(doc, f);
    step = doc[STEP_KEY];
    speed = doc[SPEED_KEY];
  }else{
    step = INIT_STEP;
    speed = INIT_SPEED;
  }
  // インスタンスに値を代入
  matchValue(step, 230);
  f.close();
}
// 現在のステッピとスピードをファイルに保存する
void DualStepper::updateInfo(){
  // 現在の値をJSON形式で保存
  JsonDocument doc;
  doc[STEP_KEY] = pStepperSlave->getStep();
  doc[SPEED_KEY] = pStepperSlave->getSpeed();
  // String型でJSON内容を保持
  String stringJson;
  serializeJson(doc, stringJson);
  // マイコン内のファイルシステムで保存
  LittleFS.begin();
  File f = LittleFS.open(saveFile, "w");
  f.write(stringJson.c_str());
  f.close();
}
// ステッピングモーター動作モードを切り替える
void DualStepper::updateTarget(){
  mode_stepper mode = pStepperSlave->getMode();
  switch(mode){
    case DUAL:
      pStepperSlave->setMode(A);
      Serial.println("set mode : A");
    break;
    case A:
      pStepperSlave->setMode(B);
      Serial.println("set mode : B");
    break;
    case B:
      pStepperSlave->setMode(DUAL);
      Serial.println("set mode : DUAL");
    break;
  }
}
// 速度を取得
void DualStepper::setSpeed(int sp){
  pStepperSlave->setSpeed(sp);
}
// 速度をセットする
int DualStepper::getSpeed(){
  return pStepperSlave->getSpeed();
}
void DualStepper::setStep(int st){
  mode_stepper mode = pStepperSlave->getMode();
  switch(mode){
    case DUAL:
      pStepperSlave->setStep(st);
    break;
    case A:
      pStepperA->setGoalStep(st);
    break;
    case B:
      pStepperB->setGoalStep(st);
    break;
  }
}
// 回転角を取得
int DualStepper::getStep(){
  mode_stepper mode = pStepperSlave->getMode();
  switch(mode){
    case DUAL:
      return pStepperSlave->getStep();
    break;
    case A:
      return pStepperA->getGoalStep();
    break;
    case B:
      return pStepperB->getGoalStep();
    break;
  }
  return 0;
}
// I2C更新の有無を確認
bool DualStepper::updateStepper(){
  return pStepperSlave->updateStepper();
}
// 現在のモードを取得する
mode_stepper DualStepper::getMode(){
  return pStepperSlave->getMode();
}
// tmpと差分があるか確認する
bool DualStepper::diffStep(){
  mode_stepper mode = pStepperSlave->getMode();
  switch(mode){
    case DUAL:
      if(pStepperSlave->getStep() != pStepperSlave->getTmpStep()){
        return true;
      }else{
        return false;
      }
    break;
    case A:
      if(pStepperA->getGoalStep() != pStepperA->getTmpStep()){
        return true;
      }else{
        return false;
      }
    break;
    case B:
      if(pStepperB->getGoalStep() != pStepperB->getTmpStep()){
        return true;
      }else{
        return false;
      }
    break;
  }
  return false;
}


// 次に稼働するステッピングモーターを指定するメソッド
void DualStepper::setDoStep(mode_stepper mode, StepperObj* obj){
  switch(mode){
    case DUAL:
      if(isStepperA == false){
        obj = pStepperA;
        isStepperA = true;
      }else{
        obj = pStepperB;
        isStepperB = true;
      }
    break;
    case A:
      obj = pStepperA;
      isStepperA = true;
    break;
    case B:
      obj = pStepperB;
      isStepperB = true;
    break;
  }
}
// 設定した動作モードに対して全てのステッピングモーターが稼働し切ったか確認するメソッド
bool DualStepper::isDoStep(mode_stepper mode){
  switch(mode){
    case DUAL:
      if(isStepperA == false || isStepperB == false){
        return false;
      }else{
        return true;
      }
    break;
    case A:
      if(isStepperA == false){
        return false;
      }else{
        return true;
      }
    break;
    case B:
      if(isStepperB == false){
        return false;
      }else{
        return true;
      }
    break;
  }
  return false;
}
// 値を合わせる
void DualStepper::matchValue(int st, int sp){
  // クラス内で合わせる
  // step = st;
  // speed = sp;
  // 通信用コンストラクタと合わせる
  pStepperSlave->setTmpStep(st);
  pStepperSlave->setStep(st);
  pStepperSlave->setTmpSpeed(sp);
  pStepperSlave->setSpeed(sp);
  // 各オブジェクトで整合する
  pStepperA->setTmpStep(st);
  pStepperA->setGoalStep(st);
  pStepperB->setTmpStep(st);
  pStepperB->setGoalStep(st);
}