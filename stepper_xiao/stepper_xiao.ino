#include <AvatarTranstexhter_wire_core.h>

// ステッピングモーター制御ピン
#define STEPPER_X 0
#define STEPPER__X 1
#define STEPPER_Y 2
#define STEPPER__Y 3
// I2C通信用ピン
#define SDA_PIN 4
#define SCL_PIN 5
// スイッチピン
#define LIMIT_SW 7
#define UP_SW 8
#define DOWN_SW 9
// 状態保持ファイル名
const char saveStatusFileName[] = "saveStepperInfo.json";

// 初期化
void setup(){
  // シリアル通信の速度設定
  // ファイル設定
  // インスタンスの初期化
  // ピン初期化
}

// 基本動作
void loop(){
  // リミットスイッチの状態をLEDで表す
  // I2C通信の信号受信確認
  // 目標値と回転速の更新
  // ボタンの確認
  // 上ボタンが押されている
  // 目標値＋＋
  // 下ボタンが押されている
  // 目標値--
  // リミットスイッチがON
  // 現在値 <= 0 リミットスイッチがOFF
  // 目標値と現在の回転角度に差がある
  // ステッピングモーター回転
  // 以前の処理開始時間の取得あり
  // 回転速度に則した待機時間分待った
  // 基準時間を取得する
  // 回転を経て目標値と現在値の差を無くしたか
  // 内部ファイルに現在値を書き込み
}