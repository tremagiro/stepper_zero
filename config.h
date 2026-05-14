// ステッピングモーター制御ピン
// ステッピングモーターA
#define STEPPER_X_A D29
#define STEPPER__X_A D28
#define STEPPER_Y_A D27
#define STEPPER__Y_A D26
#define LIMIT_SW_A D10
// ステッピングモーターB
#define STEPPER_X_B D15
#define STEPPER__X_B D14
#define STEPPER_Y_B D13
#define STEPPER__Y_B D12
#define LIMIT_SW_B D11
// I2C通信用ピン
#define SDA_PIN D0
#define SCL_PIN D1
// スイッチピン
#define DOWN_SW D6
#define UP_SW D5
#define MODE_SW D7
// LEDピン
#define LED_A D9
#define LED_B D8
#define RGBLED D16
//ステッピングモーターの設定
const float STEP = 1.5; //1ステップ=3°(SPG27-1101)
// データの保存アドレス
#define SPEED_ADDRESS 0
#define STEP_ADDRESS 4
// ステップ最大値
#define MAXIMUM 3000
// 切り替えスイッチの待機時間
#define WAIT_SW 100