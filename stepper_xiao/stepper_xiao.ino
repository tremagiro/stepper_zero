#include <Seeed_Arduino_FreeRTOS.h>

TaskHandle_t Handle_serialTask;
TaskHandle_t Handle_LEDTask;

void serialThread(void* pvParameters) {
  Serial.begin(115200);
  while(1){
    Serial.println("test");
    delay(1000);
  }
}

void ledThread(void* pvParameters) {
  pinMode(LED_BUILTIN, OUTPUT);
  while(1){
    digitalWrite(LED_BUILTIN, HIGH);
    delay(250);
    digitalWrite(LED_BUILTIN, LOW);
    delay(250);
  }
}

void setup(){
  xTaskCreate(serialThread, "Serial Task", 256, NULL, tskIDLE_PRIORITY + 1, &Handle_serialTask); 
  xTaskCreate(ledThread, "LED Task", 256, NULL, tskIDLE_PRIORITY + 2, &Handle_LEDTask);

  vTaskStartScheduler();

  while(1){};
}

void loop(){

}