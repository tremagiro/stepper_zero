#include "stepper_zero.h"
#include "config.h"
#include <Adafruit_NeoPixel.h>

// LED点灯用メソッド
void updateLED(Adafruit_NeoPixel *pixel, AvatarTranstexhterStepperSlave *slave);

// 初期化
void setup(){
  // インスタンス・変数
  AvatarTranstexhterStepperSlave slave = AvatarTranstexhterStepperSlave(&Wire);
  StepperObj stepperA = StepperObj(STEPPER_X_A, STEPPER__X_A, STEPPER_Y_A, STEPPER__Y_A, LIMIT_SW_A);
  StepperObj stepperB = StepperObj(STEPPER_X_B, STEPPER__X_B, STEPPER_Y_B, STEPPER__Y_B, LIMIT_SW_B);
  DualStepper dualStepper = DualStepper(&slave, &stepperA, &stepperB, STEP, MAXIMUM);
  Adafruit_NeoPixel pixels(1, RGBLED, NEO_GRB + NEO_KHZ800);
  bool finishStep = false; 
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
        while(digitalRead(MODE_SW) == LOW){
          delay(10);
        }
        dualStepper.updateTarget();
      }
    }
    else{
      // Serial.printf("Mode : %d, Goal Step : %d\n", dualStepper.getMode(), dualStepper.getGoal());
    }
    // 最終目標値と現在値に差分があればステッピングモーターを動かす
    if(dualStepper.diffStep() == true){
      Serial.println(dualStepper.diffStep());
      // ステッピングモーターを回転
      dualStepper.writeStepper();
      finishStep = true;
    }
    // ステッピングモーターを動かして位置を変えたか
    else if(finishStep == true){
      // 内部ファイルに現在値を書き込み
      dualStepper.updateInfo();
      // ステッピングモーターを解放
      dualStepper.stopStepper();
      finishStep = false;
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