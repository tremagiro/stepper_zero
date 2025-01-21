#include <Seeed_Arduino_FreeRTOS.h>

TaskHandle_t Handle_sendReceiveinfo;
TaskHandle_t Handle_isReset;
TaskHandle_t Handle_stepper;

void sendReceiveinfoTask(void* pvParameters) {
}

void isResetTask(void* pvParameters) {
}

void stepperTask(void* pvParameters) {
}

void setup(){
  xTaskCreate(sendReceiveinfoTask, "sendReceiveinfo Task", 256, NULL, tskIDLE_PRIORITY + 1, &Handle_sendReceiveinfo); 
  xTaskCreate(isResetTask, "isReset", 256, NULL, tskIDLE_PRIORITY + 1, &Handle_isReset);
  xTaskCreate(stepperTask, "stepper", 256, NULL, tskIDLE_PRIORITY + 2, &Handle_stepper);

  vTaskStartScheduler();

  while(1){};
}

void loop(){

}