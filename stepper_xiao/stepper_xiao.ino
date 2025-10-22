#include "stepper_xiao.h"

// 初期化
void setup(){
  // シリアル通信の速度設定
  Serial.begin(115200);
  while(!Serial){
    delay(10);
  }
  // インスタンスの初期化
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  myStepper.init();
  // ファイル設定
  LittleFS.begin();
  initInfoSetting(&myStepper);
  // ピン初期化
  pinMode(LIMIT_SW, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(STEPPER_X, OUTPUT);
  pinMode(STEPPER__X, OUTPUT);
  pinMode(STEPPER_Y, OUTPUT);
  pinMode(STEPPER__Y, OUTPUT);
  pinMode(UP_SW, INPUT_PULLUP);
  pinMode(DOWN_SW, INPUT_PULLUP);
}

// 基本動作
void loop(){
  // 基準時間取得の有無
  static bool isBaseTime = false;
  // 基準時間
  static unsigned long baseTime = 0;
  // リミットスイッチの状態をLEDで表す
  digitalWrite(LED_BUILTIN, digitalRead(LIMIT_SW));
  // I2C通信の信号受信確認・目標値と回転速の更新
  if(myStepper.updateStepper() == false){
    // ボタンの確認
    // 上ボタンが押されている
    if(digitalRead(UP_SW) == LOW){
      // 目標値＋＋
      myStepper.setStep(myStepper.getStep() + 1);
    }
    // 下ボタンが押されている
    else if(digitalRead(DOWN_SW) == LOW){
      // 目標値--
      myStepper.setStep(myStepper.getStep() - 1);
    }
  }else{
    Serial.printf("Goal Step : %d, Now Step : %d\n", myStepper.getStep(), myStepper.getTmpStep());
  }
  // 目標値と現在の回転角度に差がある
  if(myStepper.getTmpStep() != myStepper.getStep()){
    // ステッピングモーター回転
    // Serial.printf("Goal Step : %d, Now Step : %d\n", myStepper.getStep(), myStepper.getTmpStep());
    // Serial.println("spin");
    writeStepper(&myStepper, &isBaseTime, &baseTime);
  }else{
    // 回転を経て目標値と現在値の差を無くしたか
    if(isBaseTime == true){
      // 内部ファイルに現在値を書き込み
      updateInfoSetting(&myStepper);
      // ステッピングモーターの解放
      digitalWrite(STEPPER_X, LOW);
      digitalWrite(STEPPER_Y, LOW);
      digitalWrite(STEPPER__X, LOW);
      digitalWrite(STEPPER__Y, LOW);
      baseTime = 0;
      isBaseTime = false;
    }
  }
  // Serial.printf("Goal Step : %d, Now Step : %d\n", myStepper.getStep(), myStepper.getTmpStep());
}

// ファイル初期設定
void initInfoSetting(AvatarTranstexhterStepperSlave* info){
  int infoSpeed = 0;
  int infoStep  = 0;

  // 初期値
  static int defaultSpeed = 230;
  static int defaultStep  = 0;

  JsonDocument infoJson;
  File f = LittleFS.open(saveStatusFileName, "r");
  if (f) {
    auto err = deserializeJson(infoJson, f);
    f.close();

    if (!err) {
      infoSpeed = infoJson["speed"].is<int>() ? infoJson["speed"].as<int>() : defaultSpeed;
      infoStep  = infoJson["step"].is<int>()  ? infoJson["step"].as<int>()  : defaultStep;
    } else {
      infoSpeed = defaultSpeed;
      infoStep  = defaultStep;
    }

  } else {
    // ファイルがない場合 → 作成
    infoSpeed = defaultSpeed;
    infoStep  = defaultStep;
    infoJson["speed"] = defaultSpeed;
    infoJson["step"]  = defaultStep;
    File nf = LittleFS.open(saveStatusFileName, "w");
    serializeJson(infoJson, nf);
    nf.close();
  }
  // インスタンスへコピー
  info->setSpeed(infoSpeed);
  info->setStep(infoStep);
  info->setTmpSpeed(infoSpeed);
  info->setTmpStep(infoStep);
  Serial.printf("Read file, initSpeed:%d, initStep:%d\n",info->getTmpSpeed(), info->getTmpStep());
}

// ステッピングモーター回転
void writeStepper(AvatarTranstexhterStepperSlave* info, bool* isBaseTimeFlug, unsigned long* saveBaseTime){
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
  // 右回転
  if(info->getStep() > info->getTmpStep()){
    info->setTmpStep(info->getTmpStep() + 1);
  }
  // 左回転
  else if(info->getStep() < info->getTmpStep()){
    info->setTmpStep(info->getTmpStep() - 1);
    // リミットスイッチがON
    if(digitalRead(LIMIT_SW) == LOW){
      // 目標値＝現在値＝0
      info->setStep(0);
      info->setTmpStep(0);
    // 現在値 <= 0 リミットスイッチがOFF  
    }else if(info->getTmpStep() <= 0){
      // 現在値=8
      info->setTmpStep(8);
    }
  }
  digitalWrite(STEPPER_X, pulseUnipolar[abs(info->getTmpStep()) % 8][0]);
  digitalWrite(STEPPER_Y, pulseUnipolar[abs(info->getTmpStep()) % 8][1]);
  digitalWrite(STEPPER__X, pulseUnipolar[abs(info->getTmpStep()) % 8][2]);
  digitalWrite(STEPPER__Y, pulseUnipolar[abs(info->getTmpStep()) % 8][3]);
  // 以前の処理開始時間の取得なし
  if(*isBaseTimeFlug == false){
    // 基準時間を取得する
    *saveBaseTime = micros();
  }
  // 回転速度に則した待機時間分待った
  int delayMicroSpeed = ((60 * pow(10, 6)) / info->getSpeed()) / (360.0 / STEP);
  while((micros() - *saveBaseTime) < delayMicroSpeed){
    // Serial.println("waiting delayMicroSpeed");
    delay(1);
  }
  // 基準時間を取得する
  *saveBaseTime = micros();
  *isBaseTimeFlug = true;
}

// 内部ファイルに現在値を書き込み
void updateInfoSetting(AvatarTranstexhterStepperSlave* info){
  Serial.println("save file");
  JsonDocument infoJson;
  infoJson["speed"] = info->getSpeed();
  infoJson["step"]  = info->getStep();
  LittleFS.remove(saveStatusFileName);
  File f = LittleFS.open(saveStatusFileName, "w");
  serializeJson(infoJson, f);
  serializeJson(infoJson, Serial);
  Serial.println("");
  f.close();
  delay(10);
  initInfoSetting(info);
}