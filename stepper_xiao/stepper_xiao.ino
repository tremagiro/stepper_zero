#include <Seeed_Arduino_FreeRTOS.h>
#include <AvatarTranstexhter_wire_core.h>

AvatarTranstexhter_wire_core myAvatar = AvatarTranstexhter_wire_core(&Wire, STEPPER_MODULE);
void receive(int howByte);
void request();

//ピン番号の設定
#define RESET_PIN 7 //リセットピン
#define STEPPER_X 0//X相
#define STEPPER__X 1//Y相
#define STEPPER_Y 2//_X相
#define STEPPER__Y 3//_Y相

//ステッピングモーターの設定
const float STEP = 1.5; //1ステップ=3°(SPG27-1101・SPG27-1601)

TaskHandle_t Handle_sendReceiveinfo;
TaskHandle_t Handle_isReset;
TaskHandle_t Handle_stepper;

bool reset = false;
SemaphoreHandle_t resetMutex = NULL;
long speed;
SemaphoreHandle_t speedMutex = NULL;
long goalStep;
SemaphoreHandle_t goalStepMutex = NULL;
long nowStep;
SemaphoreHandle_t nowStepMutex = NULL;
long sentValue;

//通信タスク
void sendReceiveinfoTask(void* pvParameters) {
  myAvatar.init();
  Wire.onReceive(receive);
  Wire.onRequest(request);
  // while(1){
  //   if(xSemaphoreTake(resetMutex, portMAX_DELAY) == pdTRUE){
  //     // Serial.println(reset);
  //     // Serial.print("speed:");
  //     // Serial.println(speed);
  //     // Serial.print("step:");
  //     // Serial.println(step);
  //     xSemaphoreGive(resetMutex);
  //   }
  //   delay(1000);
  // }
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
  }
}

//ステッピング稼働タスク
void stepperTask(void* pvParameters) {
  //2相励磁のパルスパターン
  bool pulseUnipolar[8][4] ={
    //x,y,_x,_y
    {1, 0, 0, 0},
    {1, 1, 0, 0},
    {0, 1, 0, 0},
    {0, 1, 1, 0},
    {0, 0, 1, 0},
    {0, 0, 1, 1},
    {0, 0, 0, 1},
    {1, 0, 0, 1}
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
  // delay(5000);
  // Serial.println("task start");
  while(1){
    localGoalStep = 100 * (360.0 / STEP); //100回転
    if(xSemaphoreTake(nowStepMutex, portMAX_DELAY) == pdTRUE){
      localNowStep = nowStep;//100 * (360.0 / STEP);//nowStep;
      xSemaphoreGive(nowStepMutex);
    }
    Serial.print("localGoalStep:");
    Serial.println(localGoalStep);
    Serial.print("localNowStep:");
    Serial.println(localNowStep);
    if(localGoalStep != nowStep){
      if(xSemaphoreTake(speedMutex, portMAX_DELAY) == pdTRUE){
        long localSpeed = speed;
        xSemaphoreGive(speedMutex);
        //1ステップあたりの待機時間を算出[μs]
        delayMicroSpeed = ((60 * pow(10, 6)) / localSpeed) / (360.0 / STEP);
        // Serial.print("delayMicroSpeed:");
        // Serial.println(delayMicroSpeed);
      }
    }
    while(localGoalStep != localNowStep){
      startStepTime = micros();
      if((localGoalStep - localNowStep) > 0){
        localNowStep++;
      }else{
        localNowStep--;
      }
      Serial.print("localNowStep:");
      Serial.println(localNowStep);
      //localNowStepが正の値
      digitalWrite(STEPPER_X, pulseUnipolar[abs(localNowStep) % 8][0]);
      digitalWrite(STEPPER_Y, pulseUnipolar[abs(localNowStep) % 8][1]);
      digitalWrite(STEPPER__X, pulseUnipolar[abs(localNowStep) % 8][2]);
      digitalWrite(STEPPER__Y, pulseUnipolar[abs(localNowStep) % 8][3]);
      Serial.print(pulseUnipolar[abs(localNowStep) % 8][0]);
      Serial.print(pulseUnipolar[abs(localNowStep) % 8][1]);
      Serial.print(pulseUnipolar[abs(localNowStep) % 8][2]);
      Serial.println(pulseUnipolar[abs(localNowStep) % 8][3]);
      while ((micros() - startStepTime) < delayMicroSpeed){ //次のステップへ移行するまで待機
        // Serial.print("time:");
        // Serial.println(micros() - startStepTime);
      }
    }
  }
}

void setup(){

  Serial.begin(115200);
  resetMutex = xSemaphoreCreateMutex();
  speedMutex = xSemaphoreCreateMutex();
  goalStepMutex = xSemaphoreCreateMutex();
  nowStepMutex = xSemaphoreCreateMutex();
  xSemaphoreGive(resetMutex);
  xSemaphoreGive(speedMutex);
  xSemaphoreGive(goalStepMutex);
  xSemaphoreGive(nowStepMutex);

  // xTaskCreate(sendReceiveinfoTask, "sendReceiveinfo Task", 256, NULL, tskIDLE_PRIORITY + 3, &Handle_sendReceiveinfo); 
  // xTaskCreate(isResetTask, "isReset", 256, NULL, tskIDLE_PRIORITY + 2, &Handle_isReset);
  speed = 260; //単体タスク稼働用 //最高速度
  xTaskCreate(stepperTask, "stepper", 256, NULL, tskIDLE_PRIORITY + 1, &Handle_stepper);

  vTaskStartScheduler();

  while(1){};
}

void receive(int howByte){
  String cmd;
  long value;
  //Serial.println("receive");
  boolean result = myAvatar.receiveStepperModule(&cmd, &value);
  if(cmd.equals(SET_STEPPER_SPEED)){
    if(xSemaphoreTake(speedMutex, portMAX_DELAY) == pdTRUE){
      speed = value;
      xSemaphoreGive(speedMutex);
    }
  }else if(cmd.equals(SET_STEPPER_STEP)){
    if(xSemaphoreTake(goalStepMutex, portMAX_DELAY) == pdTRUE){
      goalStep = value;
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
}

void request(){
  myAvatar.sentInfoStpper(sentValue);
}

void loop(){

}