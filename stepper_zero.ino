#include "dualStepper.h"
#include "config.h"
#include <Adafruit_NeoPixel.h>

// LED点灯用メソッド
void updateLED(Adafruit_NeoPixel *pixel, AvatarTranstexhterStepperSlave *slave);

// 回転方向を表す列挙体
enum DIRECTION_ROTATION {FORWARD, REVERSE};

// 初期化
void setup(){
  // インスタンス・変数
  AvatarTranstexhterStepperSlave slave = AvatarTranstexhterStepperSlave(&Wire);
  StepperObj stepperA = StepperObj(STEPPER_X_A, STEPPER__X_A, STEPPER_Y_A, STEPPER__Y_A, LIMIT_SW_A);
  StepperObj stepperB = StepperObj(STEPPER_X_B, STEPPER__X_B, STEPPER_Y_B, STEPPER__Y_B, LIMIT_SW_B);
  DualStepper dualStepper = DualStepper(&slave, &stepperA, &stepperB, STEP, MAXIMUM);
  Adafruit_NeoPixel pixels(1, RGBLED, NEO_GRB + NEO_KHZ800);
  // ステッピングモーターが回転し切ったかどうかを判定する変数
  bool finishStep = false; 
  // 処理開始時間の有無を判定する変数
  bool isBaseTimeFlug = false;
  // ステッピングモーターの待機時間を保持
  long saveBaseTime = 0;
  // 初期化
  Serial.begin(115200);
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  dualStepper.begin();
  pinMode(LED_A, OUTPUT);
  pinMode(LED_B, OUTPUT);
  pixels.begin();
  pinMode(DOWN_SW, INPUT_PULLUP);
  pinMode(UP_SW, INPUT_PULLUP);
  pinMode(MODE_SW, INPUT_PULLUP);
  // 情報取得
  dualStepper.readInfo();
  // 基本動作
  while(1){
    // ステータスをLEDで表す
    updateLED(&pixels, &slave);
    //　外部からの通信があるか確認する
    // I2C通信の信号受信確認・目標値と回転速の更新
    if(dualStepper.updateStepper() == false){
      // ボタンの確認
      // 上ボタンが押されている
      if(digitalRead(UP_SW) == LOW){
        // 目標値＋＋
        dualStepper.setStep(dualStepper.getStep() + 1);
      }
      // 下ボタンが押されている
      else if(digitalRead(DOWN_SW) == LOW){
        // 目標値--
        dualStepper.setStep(dualStepper.getStep() - 1);
      }
      // モード切り替えボタンが押されている
      else if(digitalRead(MODE_SW) == LOW){
        delay(WAIT_SW);
        // しばらくスイッチを押し続けているかつ回転していない時
        if(digitalRead(MODE_SW) == LOW && dualStepper.diffStep() == false){
          while(digitalRead(MODE_SW) == LOW){
            delay(10);
          }
          // モード変更
          dualStepper.updateTarget();
          delay(WAIT_SW);
        }
      }
    }else{
      // I2C経由で動作指示があった
      // I2C経由の指示は割り込み処理で更新される
    }
    // 目標値と現在値に差がある
    if(dualStepper.diffStep() == true){
      // 以前の処理開始時間の取得なし
      if(isBaseTimeFlug == false){
        // 基準時間を取得する
        saveBaseTime = micros();
      }
      // ステッピングモーターを回転
      dualStepper.writeStepper();
      // 回転速度に則した待機時間分待機する
      long delayMicroSpeed = ((60 * pow(10, 6)) / slave.getSpeed()) / (360.0 / STEP);
      while((micros() - saveBaseTime) < delayMicroSpeed){
        delay(1);
      }
      // 基準時間を取得する
      saveBaseTime = micros();
      isBaseTimeFlug = true;
    }else if(isBaseTimeFlug == true){
      // ステッピングモーターの出力を止める
      dualStepper.stopStepper();
      switch(slave.getMode()){
        case DUAL:
          // 現在値を保存する
          dualStepper.writeInfo(slave.getStep(), slave.getSpeed());
          break;
        case A:
          // 全体の回転角に合わせる
          stepperA.setGoalStep(slave.getStep());
          stepperA.setTmpStep(slave.getStep());
          break;
        case B:
          // 全体の回転角に合わせる
          stepperB.setGoalStep(slave.getStep());
          stepperB.setTmpStep(slave.getStep());
          break;
      }
      // 基準時間取得フラグを解放する
      isBaseTimeFlug = false;
    }
  }
}

void loop(){}

// LED点灯用メソッド
void updateLED(Adafruit_NeoPixel *pixel, AvatarTranstexhterStepperSlave *slave){
  // リミットスイッチのLED点灯
  digitalWrite(LED_A, !digitalRead(LIMIT_SW_A));
  digitalWrite(LED_B, !digitalRead(LIMIT_SW_B));
  // Stepperの動作モード
  switch(slave->getMode()){
    case DUAL:
      pixel->setPixelColor(0, pixel->Color(50, 50, 0));
      break;
    case A:
      pixel->setPixelColor(0, pixel->Color(50, 0, 0));
      break;
    case B:
      pixel->setPixelColor(0, pixel->Color(0, 50, 0));
      break;
  }
  pixel->show();  
}