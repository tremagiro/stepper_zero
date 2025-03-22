#include <Seeed_Arduino_FreeRTOS.h>
#include <AvatarTranstexhter_wire_core.h>
#include <FlashAsEEPROM.h>

AvatarTranstexhter_wire_core myAvatar = AvatarTranstexhter_wire_core(&Wire, STEPPER_MODULE);
void receive(int howByte);
void request();
bool whenReset(long* pointNowStep, long* pointGoalStep, bool enable);
void longWriteEEPROM(long value, int startAddress);
long longReadEEPROM(int startAddress);

//ピン番号の設定
#define RESET_PIN 7 //リセットピン
#define STEPPER_X 0//X相
#define STEPPER__X 1//Y相
#define STEPPER_Y 2//_X相
#define STEPPER__Y 3//_Y相
//EEPROMの保存先アドレス
#define SPEED_ADDRESS 0
#define GOALSTEP_ADDRESS 1
#define NOWSTEP_ADDRESS (GOALSTEP_ADDRESS + sizeof(long)) + 1

//ステッピングモーターの設定
const float STEP = 1.5; //1ステップ=3°(SPG27-1101)
//1ステップ＝(・SPG27-1601)

TaskHandle_t Handle_sendReceiveinfo;
TaskHandle_t Handle_isReset;
TaskHandle_t Handle_stepper;

bool reset = false;
SemaphoreHandle_t resetMutex = NULL;
long speed = 260; //単体タスク稼働用 //最高速度;
SemaphoreHandle_t speedMutex = NULL;
long goalStep;
SemaphoreHandle_t goalStepMutex = NULL;
long nowStep;
SemaphoreHandle_t nowStepMutex = NULL;
long sentValue;

//通信タスク
void sendReceiveInfoTask(void* pvParameters) {
  myAvatar.init();
  Wire.onReceive(receive);
  Wire.onRequest(request);
  Serial.println("sendReceiveInfoTask");
  while(1){
    static long localGoalStep;
    static long localNowStep;
    static long localSpeed;
    if(xSemaphoreTake(goalStepMutex, pdMS_TO_TICKS(10)) == pdTRUE){
      if(xSemaphoreTake(nowStepMutex, pdMS_TO_TICKS(10)) == pdTRUE){
        if(xSemaphoreTake(speedMutex, pdMS_TO_TICKS(10)) == pdTRUE){
          localGoalStep = goalStep;
          localNowStep = nowStep;
          localSpeed = speed;
          xSemaphoreGive(speedMutex);
        }
        xSemaphoreGive(nowStepMutex);
      }
      xSemaphoreGive(goalStepMutex);
    }
    Serial.print("speed:");
    Serial.println(localSpeed);
    Serial.print("goalStep:");
    Serial.println(localGoalStep);
    Serial.print("nowStep:");
    Serial.println(localNowStep);
    delay(500);
  }
}

//リセットピン検出タスク
void isResetTask(void* pvParameters) {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(RESET_PIN, INPUT_PULLUP);
  bool provisionalReset = false;
  bool localReset = false;
  while(1){
    provisionalReset = !digitalRead(RESET_PIN);
    digitalWrite(LED_BUILTIN, !provisionalReset);
    if(provisionalReset != localReset){
      localReset = provisionalReset;
      if(xSemaphoreTake(resetMutex, portMAX_DELAY) == pdTRUE){
        reset = localReset;
        xSemaphoreGive(resetMutex);
      }
    }
    delay(100);
  }
}

//ステッピング稼働タスク
void stepperTask(void* pvParameters) {
  //1-2相励磁のパルスパターン
  bool pulseUnipolar[8][4] ={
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
  //ステッピングモーターピン出力設定
  pinMode(STEPPER_X, OUTPUT);
  pinMode(STEPPER_Y, OUTPUT);
  pinMode(STEPPER__X, OUTPUT);
  pinMode(STEPPER__Y, OUTPUT);
  unsigned long startStepTime;
  long localGoalStep = 0;
  long localNowStep = 0;
  long delayMicroSpeed = 0;
  while(1){
    // //goalStepの値を取得する
    if(xSemaphoreTake(goalStepMutex, portMAX_DELAY) == pdTRUE){
      localGoalStep = goalStep;
      if(localGoalStep < 0){ //0未満は0で設定する
        localGoalStep = 0;
        goalStep = localGoalStep;
      }
      xSemaphoreGive(goalStepMutex);
    }
    //nowStepの値を取得する
    if(xSemaphoreTake(nowStepMutex, portMAX_DELAY) == pdTRUE){
      localNowStep = nowStep;
      xSemaphoreGive(nowStepMutex);
    }
    if(xSemaphoreTake(speedMutex, portMAX_DELAY) == pdTRUE){
      long localSpeed = speed;
      xSemaphoreGive(speedMutex);
      //1ステップあたりの待機時間を算出[μs]
      delayMicroSpeed = ((60 * pow(10, 6)) / localSpeed) / (360.0 / STEP);
    }
    bool negative = false;
    while(localGoalStep != localNowStep){
      if(whenReset(&localNowStep, &localGoalStep, negative) == true){
        startStepTime = micros();
        if((localGoalStep - localNowStep) > 0){
          localNowStep++;
          negative = false;
        }else{
          localNowStep--;
          negative = true;
        }
        // Serial.print("localNowStep:");
        // Serial.println(localNowStep);
        //localNowStepが正の値
        digitalWrite(STEPPER_X, pulseUnipolar[abs(localNowStep) % 8][0]);
        digitalWrite(STEPPER_Y, pulseUnipolar[abs(localNowStep) % 8][1]);
        digitalWrite(STEPPER__X, pulseUnipolar[abs(localNowStep) % 8][2]);
        digitalWrite(STEPPER__Y, pulseUnipolar[abs(localNowStep) % 8][3]);
        // Serial.print(pulseUnipolar[abs(localNowStep) % 8][0]);
        // Serial.print(pulseUnipolar[abs(localNowStep) % 8][1]);
        // Serial.print(pulseUnipolar[abs(localNowStep) % 8][2]);
        // Serial.println(pulseUnipolar[abs(localNowStep) % 8][3]);
        if(whenReset(&localNowStep, &localGoalStep, negative) == true){
          bool changedNowStep = false;
          while(changedNowStep == false && (micros() - startStepTime) < delayMicroSpeed){
            if(xSemaphoreTake(nowStepMutex, 10) == pdTRUE){
              nowStep = localNowStep;
              xSemaphoreGive(nowStepMutex);
              changedNowStep = true;
            }
          }
          while ((micros() - startStepTime) < delayMicroSpeed); //次のステップへ移行するまで待機
        }
      }
    }
    //ステッピングモーターの電源オフ
    digitalWrite(STEPPER_X, LOW);
    digitalWrite(STEPPER_Y, LOW);
    digitalWrite(STEPPER__X, LOW);
    digitalWrite(STEPPER__Y, LOW);
    //nowStep上書き
    if(xSemaphoreTake(nowStepMutex, portMAX_DELAY) == pdTRUE){
      nowStep = localNowStep;
      xSemaphoreGive(nowStepMutex);
    }
    //goalStep上書き
    if(xSemaphoreTake(goalStepMutex, portMAX_DELAY) == pdTRUE){
      goalStep = localGoalStep;
      xSemaphoreGive(goalStepMutex);
    }
    longWriteEEPROM(localNowStep, NOWSTEP_ADDRESS);
    longWriteEEPROM(localGoalStep, GOALSTEP_ADDRESS);
    EEPROM.commit();
    delay(200);
  }
}

void setup(){
  //シリアル通信の初期化
  Serial.begin(115200);
  //設定していた保存の読み込み
  if(EEPROM.isValid()){
    speed = EEPROM.read(SPEED_ADDRESS);
    goalStep = longReadEEPROM(GOALSTEP_ADDRESS);
    nowStep = longReadEEPROM(NOWSTEP_ADDRESS);
  }
  //ミューテックスの初期化
  resetMutex = xSemaphoreCreateMutex();
  speedMutex = xSemaphoreCreateMutex();
  goalStepMutex = xSemaphoreCreateMutex();
  nowStepMutex = xSemaphoreCreateMutex();
  xSemaphoreGive(resetMutex);
  xSemaphoreGive(speedMutex);
  xSemaphoreGive(goalStepMutex);
  xSemaphoreGive(nowStepMutex);
  //タスク生成
  xTaskCreate(sendReceiveInfoTask, "sendReceiveinfo Task", 512, NULL, tskIDLE_PRIORITY + 3, &Handle_sendReceiveinfo); 
  xTaskCreate(isResetTask, "isReset", 512, NULL, tskIDLE_PRIORITY + 2, &Handle_isReset);
  xTaskCreate(stepperTask, "stepper", 512, NULL, tskIDLE_PRIORITY + 1, &Handle_stepper);
  //タスク実行
  vTaskStartScheduler();

}

//I2C受信時の処理
void receive(int howByte){
  String cmd;
  long value;
  //Serial.println("receive");
  boolean result = myAvatar.receiveStepperModule(&cmd, &value);
  if(cmd.equals(SET_STEPPER_SPEED)){
    if(xSemaphoreTake(speedMutex, portMAX_DELAY) == pdTRUE){
      speed = value;
      EEPROM.write(SPEED_ADDRESS, speed);
      xSemaphoreGive(speedMutex);
    }
  }else if(cmd.equals(SET_STEPPER_STEP)){
    if(xSemaphoreTake(goalStepMutex, portMAX_DELAY) == pdTRUE){
      goalStep = value;
      longWriteEEPROM(goalStep, GOALSTEP_ADDRESS);
      xSemaphoreGive(goalStepMutex);
    }
  }else if(cmd.equals(GET_STEPPER_SPEED)){
    if(xSemaphoreTake(speedMutex, portMAX_DELAY) == pdTRUE){
      sentValue = speed;
      xSemaphoreGive(speedMutex);
    }
  }else if(cmd.equals(GET_STEPPER_STEP)){
    if(xSemaphoreTake(nowStepMutex, portMAX_DELAY) == pdTRUE){
      sentValue = nowStep;
      xSemaphoreGive(nowStepMutex);
    }
  }
  EEPROM.commit();
}

//I2C送信時処理
void request(){
  myAvatar.sentInfoStpper(sentValue);
}

//リセット検出時の処理
bool whenReset(long* pointNowStep, long* pointGoalStep, bool enable){
  bool localReset;
  if(xSemaphoreTake(resetMutex, portMAX_DELAY) == pdTRUE){
    localReset = reset;
    xSemaphoreGive(resetMutex);
  }
  if(enable == false){
    return true;
  }
  if(localReset == false){
    if(*pointNowStep <= 0){
      *pointNowStep = 8;
    }
    return true;
  }else{
    *pointNowStep = 0;
    *pointGoalStep = 0;
    return false;
  }
}

void longWriteEEPROM(long value, int startAddress){
  byte writeValues[sizeof(long)];
  memcpy(writeValues, &value, sizeof(long));
  for(int i =0;i<sizeof(long);i++){
    EEPROM.write(startAddress + i, writeValues[i]);
  }
}

long longReadEEPROM(int startAddress){
  long value;
  byte originalValue[sizeof(long)];
  for(int i =0;i<sizeof(long);i++){
    originalValue[i] = EEPROM.read(startAddress + i);
  }
  memcpy(&value, originalValue, sizeof(long));
  return value;
}

void loop(){

}