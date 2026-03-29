#include "dualStepper.h"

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
  // ステッピングモーターインスタンスを初期化する
  pStepperSlave->init();
  pStepperA->begin();
  pStepperB->begin();
  // ファイルシステムを使えるようにしておく
  LittleFS.begin();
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
  isStepperA = false;
  isStepperB = false;
  while(setDoStep(pStepperSlave->getMode(), doStepper)){
    Serial.printf("doStepper GoalStep : %d, TmpStep : %d\n", doStepper->getGoalStep(), doStepper->getTmpStep());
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
      pulseUnipolar[abs(doStepper->getTmpStep()) % 8][2],
      pulseUnipolar[abs(doStepper->getTmpStep()) % 8][1],
      pulseUnipolar[abs(doStepper->getTmpStep()) % 8][3]
    );
    // doseDoStep(pStepperSlave->getMode());
  }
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
  int step, speed;
  JsonDocument doc;
  File f = LittleFS.open(saveFile.c_str(), "r");
  // ファイルがある場合
  if(f.isFile() == true){
    DeserializationError error = deserializeJson(doc, f);
    step = doc[STEP_KEY];
    speed = doc[SPEED_KEY];
    f.close();
    Serial.printf("%s open. (step : %d, speed : %d)\n", saveFile.c_str(), step, speed);
  }else{
    Serial.printf("%s not open.\n", saveFile.c_str());
    step = INIT_STEP;
    speed = INIT_SPEED;
    f.close();
    writeInfo(step, speed);
  }
  // インスタンスに値を代入
  Serial.printf("Reade value. (step : %d, speed : %d)\n", step, speed);
  matchValue(step, speed);
}
// 現在の情報を書き込む
void DualStepper::writeInfo(int step, int speed){
  // 変数を保持
  JsonDocument doc;
  doc[STEP_KEY] = step;
  doc[SPEED_KEY] = speed;
  // ドキュメントを開く
  File f = LittleFS.open(saveFile.c_str(), "w");
  if (!f) {
    Serial.printf("%s open failed\n", saveFile.c_str());
    return;
  }
  serializeJson(doc, f);
  Serial.printf("%s saved. (step : %d, speed : %d)\n", saveFile.c_str(), step, speed);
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
// 回転角をセットする
void DualStepper::setStep(int st){
  // 値を範囲内で設定するように調整する
  if(st > maximum){
    st = maximum;
  }else if(st < 0){
    st = 0;
  }
  mode_stepper mode = pStepperSlave->getMode();
  switch(mode){
    case DUAL:
      pStepperSlave->setStep(st);
      pStepperA->setGoalStep(st);
      pStepperB->setGoalStep(st);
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
  bool result = false;
  switch(mode){
    case DUAL:
      if(pStepperSlave->getStep() != pStepperA->getTmpStep()){
        pStepperA->setGoalStep(pStepperSlave->getStep());
        result = true;
      }if(pStepperSlave->getStep() != pStepperB->getTmpStep()){
        pStepperB->setGoalStep(pStepperSlave->getStep());
        result = true;
      }
      return result;
    break;
    case A:
      if(pStepperA->getGoalStep() != pStepperA->getTmpStep()){
        // pStepperA->setGoalStep(pStepperSlave->getStep());
        result = true;
      }
    break;
    case B:
      if(pStepperB->getGoalStep() != pStepperB->getTmpStep()){
        // pStepperB->setGoalStep(pStepperSlave->getStep());
        result = true;
      }
    break;
  }
  return result;
}


// 次に稼働するステッピングモーターを指定するメソッド
bool DualStepper::setDoStep(mode_stepper mode, StepperObj*& obj){
  Serial.printf("mode : %d \n", mode);
  switch(mode){
    case DUAL:
      if(isStepperA == false && isStepperB == false){
        obj = pStepperA;
        isStepperA = true;
        return true;
      }else if(isStepperB == false){
        obj = pStepperB;
        isStepperB = true;
        return true;
      }else{
        return false;
      }
    break;
    case A:
      if(isStepperA == false){
        obj = pStepperA;
        isStepperA = true;
        return true;
      }else{
        return false;
      }
    break;
    case B:
      if(isStepperB == false){
        obj = pStepperB;
        isStepperB = true;
        return true;
      }else{
        return false;
      }
    break;
  }
  return false;
}
// ステッピングモーターの動作フラグを変更する
void DualStepper::doseDoStep(mode_stepper mode){
  switch(mode){
    case DUAL:
      if(isStepperA == true && isStepperB == true){
        isStepperA = false;
      }else if(isStepperB == true){
        isStepperB = false;
      }
      else{
        isStepperA = false;
        isStepperB = false;
      }
    break;
    case A:
      isStepperA = false;
    break;
    case B:
      isStepperB = false;
    break;
  }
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