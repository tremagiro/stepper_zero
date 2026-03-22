// #include <FlashAsEEPROM.h>
// #include <FlashStorage.h>
#include <AvatarTranstexhter_wire_core.h>

// ステッピングモーター制御ピン
#define STEPPER_X D29
#define STEPPER__X D28
#define STEPPER_Y D27
#define STEPPER__Y D26
// I2C通信用ピン
#define SDA_PIN D0
#define SCL_PIN D1
// スイッチピン
#define LIMIT_SW D10
#define DOWN_SW D7
#define UP_SW D6
//ステッピングモーターの設定
const float STEP = 1.5; //1ステップ=3°(SPG27-1101)
// データの保存アドレス
#define SPEED_ADDRESS 0
#define STEP_ADDRESS 4
// ステッピングモーターモジュールスレーブインスタンス
AvatarTranstexhterStepperSlave myStepper = AvatarTranstexhterStepperSlave(&Wire);

// ステッピングモーター回転
void writeStepper(AvatarTranstexhterStepperSlave* info, bool* isBaseTimeFlug, unsigned long* saveBaseTime);
// ファイル初期設定
void readInfoSetting(AvatarTranstexhterStepperSlave* info);
// 内部ファイルに現在値を書き込み
void updateInfoSetting(AvatarTranstexhterStepperSlave* info);

