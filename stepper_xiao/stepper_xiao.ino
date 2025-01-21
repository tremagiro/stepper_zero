#include <Seeed_Arduino_FreeRTOS.h>

#define RESET_PIN 7

TaskHandle_t Handle_sendReceiveinfo;
TaskHandle_t Handle_isReset;
TaskHandle_t Handle_stepper;

bool reset = false;
SemaphoreHandle_t resetMutex = NULL;

void sendReceiveinfoTask(void* pvParameters) {
  // Serial.begin(115200);
  // while(1){
  //   if(xSemaphoreTake(resetMutex, portMAX_DELAY) == pdTRUE){
  //     Serial.println(reset);
  //     xSemaphoreGive(resetMutex);
  //   }
  //   Serial.println("test");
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

void stepperTask(void* pvParameters) {
}

void setup(){
  resetMutex = xSemaphoreCreateMutex();
  xSemaphoreGive(resetMutex);

  xTaskCreate(sendReceiveinfoTask, "sendReceiveinfo Task", 256, NULL, tskIDLE_PRIORITY + 1, &Handle_sendReceiveinfo); 
  xTaskCreate(isResetTask, "isReset", 256, NULL, tskIDLE_PRIORITY + 2, &Handle_isReset);

  vTaskStartScheduler();

  while(1){};
}

void loop(){

}