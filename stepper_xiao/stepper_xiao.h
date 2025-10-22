#include <ArduinoJson.h>
#include <ArduinoJson.hpp>
#include <AvatarTranstexhter_wire_core.h>
#include <LittleFS.h>

// ステッピングモーター制御ピン
#define STEPPER_X D0
#define STEPPER__X D1
#define STEPPER_Y D2
#define STEPPER__Y D3
// I2C通信用ピン
#define SDA_PIN D4
#define SCL_PIN D5
// スイッチピン
#define LIMIT_SW D7
#define DOWN_SW D8
#define UP_SW D9
//ステッピングモーターの設定
const float STEP = 1.5; //1ステップ=3°(SPG27-1101)
// 状態保持ファイル名
const char saveStatusFileName[] = "/saveStepperInfo.json";
// ステッピングモーターモジュールスレーブインスタンス
AvatarTranstexhterStepperSlave myStepper = AvatarTranstexhterStepperSlave(&Wire, 115200);

// ファイル初期設定
void initInfoSetting(AvatarTranstexhterStepperSlave* info);
// ステッピングモーター回転
void writeStepper(AvatarTranstexhterStepperSlave* info, bool* isBaseTimeFlug, unsigned long* saveBaseTime);
// 内部ファイルに現在値を書き込み
void updateInfoSetting(AvatarTranstexhterStepperSlave* info);

