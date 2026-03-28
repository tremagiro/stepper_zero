#include <ArduinoJson.h>
#include <ArduinoJson.hpp>

class StepperObj{
  private:
    int stepper_a;
    int stepper__a;
    int stepper_b;
    int stepper__b;
    int limit_sw;
    int tmpStep = 0;
    int goalStep = 0;
  public:
    StepperObj(int a = 0, int aa = 0, int b = 0, int bb = 0, int sw = 0);
    void begin();
    void writeStepper(int aOut, int aaOut, int bOut, int bbOut);
    void stopStepper();
    bool isLimitSW();
    int getTmpStep();
    int getGoalStep();
    void setTmpStep(int step);
    void setGoalStep(int step);
    bool updateStepper();
};