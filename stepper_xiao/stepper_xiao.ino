#include <Seeed_Arduino_FreeRTOS.h>
#include <AvatarTranstexhter_wire_core.h>

AvatarTranstexhter_wire_core myAvatar = AvatarTranstexhter_wire_core(&Wire, STEPPER_MODULE);
void receive(int howByte);
void request();

//ピン番号の設定
#define RESET_PIN 7 //リセットピン
#define STEPPER_X 0//X相
#define STEPPER_Y 2//Y相
#define STEPPER__X 1//_X相
#define STEPPER__Y 3//_Y相

TaskHandle_t Handle_sendReceiveinfo;
TaskHandle_t Handle_isReset;
TaskHandle_t Handle_stepper;

bool reset = false;
SemaphoreHandle_t resetMutex = NULL;
long speed;
SemaphoreHandle_t speedMutex = NULL;
long step;
SemaphoreHandle_t stepMutex = NULL;
long sentValue;

//通信タスク
void sendReceiveinfoTask(void* pvParameters) {
  myAvatar.init();
  Wire.onReceive(receive);
  Wire.onRequest(request);
  while(1){
    if(xSemaphoreTake(resetMutex, portMAX_DELAY) == pdTRUE){
      Serial.println(reset);
      Serial.print("speed:");
      Serial.println(speed);
      Serial.print("step:");
      Serial.println(step);
      xSemaphoreGive(resetMutex);
    }
    delay(1000);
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
  }
}

//ステッピング稼働タスク
void stepperTask(void* pvParameters) {
  //2相励磁のパルスパターン
  bool pulseUnipolar[4][4] ={
    //x,y,_x,_y
    {1, 1, 0, 0},
    {0, 1, 1, 0},
    {0, 0, 1, 1},
    {1, 0, 0, 1}
  };
  //ステッピングモーターピン出力設定
  pinMode(STEPPER_X, OUTPUT);
  pinMode(STEPPER_Y, OUTPUT);
  pinMode(STEPPER__X, OUTPUT);
  pinMode(STEPPER__Y, OUTPUT);
  while(1){
    goalStep
  }
}

void setup(){

  Serial.begin(115200);
  resetMutex = xSemaphoreCreateMutex();
  speedMutex = xSemaphoreCreateMutex();
  stepMutex = xSemaphoreCreateMutex();
  xSemaphoreGive(resetMutex);
  xSemaphoreGive(speedMutex);
  xSemaphoreGive(stepMutex);

  // xTaskCreate(sendReceiveinfoTask, "sendReceiveinfo Task", 256, NULL, tskIDLE_PRIORITY + 3, &Handle_sendReceiveinfo); 
  // xTaskCreate(isResetTask, "isReset", 256, NULL, tskIDLE_PRIORITY + 2, &Handle_isReset);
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
    if(xSemaphoreTake(stepMutex, portMAX_DELAY) == pdTRUE){
      step = value;
      xSemaphoreGive(stepMutex);
    }
  }else if(cmd.equals(GET_STEPPER_SPEED)){
    sentValue = speed;
  }else if(cmd.equals(GET_STEPPER_STEP)){
    sentValue = step;
  }
}

void request(){
  myAvatar.sentInfoStpper(sentValue);
}

void loop(){

}