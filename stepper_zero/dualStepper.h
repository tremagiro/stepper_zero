#include <AvatarTranstexhter_wire_core.h>
#include <ArduinoJson.h>
#include <ArduinoJson.hpp>
#include <LittleFS.h>
#include "StepperObj.h"

// ステッピングモーター情報なし時のデフォルト設定値
#define INIT_STEP 0
#define INIT_SPEED 200
// JSONファイルのキー
const String STEP_KEY = "step";
const String SPEED_KEY = "speed";

class DualStepper{
  private:
    AvatarTranstexhterStepperSlave* pStepperSlave;
    StepperObj* pStepperA;
    StepperObj* pStepperB;
    const String saveFile = "/stepperInfo.json";
    int minimulStep;
    // int speed;
    bool isStepperA = false;
    bool isStepperB = false;
    StepperObj* doStepper;
    bool isBaseTimeFlug; 
    long saveBaseTime;
    int maximum;
    mode_stepper stepperMode;
    bool setDoStep(mode_stepper mode, StepperObj*& obj);
    void doseDoStep(mode_stepper mode);
    void matchValue(int st, int sp);
    void matchSpeed(int sp);
    void matchStep(int st);
  public:
    DualStepper(AvatarTranstexhterStepperSlave* pStepSlave, StepperObj* pStepA, StepperObj* pStepB, int st,int max);
    void begin();
    void writeStepper();
    void stopStepper();
    void readInfo();
    void writeInfo(int step, int speed);
    void updateInfo();
    void updateTarget();
    void setSpeed(int sp);
    int getSpeed();
    void setStep(int st);
    int getStep();
    bool updateStepper();
    mode_stepper getMode();
    bool diffStep();
    // int getSpeed();
    // void getspeed(int sp);
};

