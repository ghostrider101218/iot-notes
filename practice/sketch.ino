#include <Arduino.h>
#include <ModestIoT.h>


static const int ULTRASONIC_SENSOR_TRIGGER_PIN = 18;
static const int ULTRASONIC_SENSOR_ECHO_PIN = 19;
static const int TARGET_TEMPERATURE_UP_BUTTON_PIN = 26;
static const int TARGET_TEMPERATURE_DOWN_BUTTON_PIN = 27;
static const int HUMIDITY_AND_TEMPERATURE_SENSOR_PIN = 4;
static const int STATUS_DISPLAY_ADDRESS = 0x27;
static const int COLD_LED_PIN = 25;
static const int WARM_LED_PIN = 33;
static const int RELAY_PIN = 32;
static const int FOOD_DISPENSER_PIN = 16;
class ReefKeeperDevice : public Device {
  private :

  // sensors
    UltrasonicSensor ultrasonicSensor;
    Button targetTemperatureUpButton;
    Button targetTemperatureDownButton;
    DhtSensor temperatureSensor;

  // actuators
    CharacterLcdDisplay statusDisplay;
    Led coolLed;
    Led warmLed;
    // TO DO
    // Real Time Clock
    Led relay;
    ServoMotor foodDispenser;

    // constants
    static const int NORMAL_MODE = 1;
    static const int NIVEL_AGUA_ALERT = 2;
    static constexpr float TEMP_DIFF = 0.5;
    static constexpr float MAX_TEMP = 28;
    static constexpr float MIN_TEMP = 22;
    static constexpr float MIN_DIST = 25;
    static constexpr int STATUS_REPORT_EVENT_IDENTIFIER = 1000;

    // Internal Application State Context
    float currentTemperature;
    float targetTemperature;
    float currentDistance;
    int operationMode;
    char* temperatureStatus;
    long long lastStatusReportTime;
    long long lastToggleTime;
  
  public :
    ReefKeeperDevice(
      int ultraTriggerPin, int ultraEchoPin,
      int upPin, int downPin,
      int dhtPin, uint8_t lcdAddr,
      int coldLedPin, int warmLedPin,
      int relayPin, int foodDispenserPin
      ) : Device(50, 0),
      ultrasonicSensor(ultraTriggerPin, ultraEchoPin, this),
      targetTemperatureUpButton(upPin, 200, this),
      targetTemperatureDownButton(downPin, 200, this),
      temperatureSensor(dhtPin, 22, this),
      statusDisplay(lcdAddr, 16, 2, this),
      coolLed(coldLedPin, false, this),
      warmLed(warmLedPin, false, this),
      relay(relayPin, false, this),
      foodDispenser(foodDispenserPin, 0, this),
      currentTemperature(0.0f),
      currentDistance(0.0f),
      targetTemperature(0.0f),
      operationMode(NORMAL_MODE),
      lastStatusReportTime(0),
      lastToggleTime(0) {
        initializeAsynchronousEngine(8);

        appendSensorToScheduler(&temperatureSensor,  Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(&ultrasonicSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(&targetTemperatureUpButton,     Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(&targetTemperatureDownButton,   Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(this, STATUS_REPORT_EVENT_IDENTIFIER);
        
        // Initial state evaluation
        updateStatusDisplay();
        evaluateTemperatureHandlerOperationState();
        evaluateFoodDispenserOperationState();
      }

    void on(Event event) override {
      if(event.identifier == UltrasonicSensor::DATA_READ_EVENT_IDENTIFIER) {
        currentDistance = ultrasonicSensor.getDistanceInCentimeters();
      }
      if(event.identifier == Button::BUTTON_PRESSED_EVENT_IDENTIFIER) {
        if(event.sourceId == TARGET_TEMPERATURE_UP_BUTTON_PIN) {
          targetTemperature += TEMP_DIFF;
          targetTemperature = constrain(targetTemperature, MIN_TEMP, MAX_TEMP);
        }
        if(event.sourceId == TARGET_TEMPERATURE_DOWN_BUTTON_PIN) {
          targetTemperature -= TEMP_DIFF;
          targetTemperature = constrain(targetTemperature, MIN_TEMP, MAX_TEMP);
        }
      }
      if(event.identifier == DhtSensor::DATA_READ_EVENT_IDENTIFIER) {
        currentTemperature = temperatureSensor.getTemperatureInCelsius();
      }
      if(event.identifier == STATUS_REPORT_EVENT_IDENTIFIER) {
        reportStatus();
      }
      checkOperationMode();
      evaluateTemperatureHandlerOperationState();
      evaluateFoodDispenserOperationState();
      updateStatusDisplay();
    }

    private :
      void checkOperationMode() {
        if(currentDistance <= MIN_DIST) {
          operationMode = NIVEL_AGUA_ALERT;
          setWaterAlarm();
        } else {
          operationMode = NORMAL_MODE;
        }
      }
      void setWaterAlarm(){
        statusDisplay.setLineBuffer(0, "ALARM LOW WATER");
        statusDisplay.handle(CharacterLcdDisplay::UPDATE_TEXT_COMMAND);
      }
      void updateStatusDisplay(){
        char currentMeasureBufferA[17], currentMeasureBufferB[17];
        snprintf(currentMeasureBufferA, sizeof(currentMeasureBufferA), "Cur: %.1fC  %s",
            currentTemperature, temperatureStatus);
        snprintf(currentMeasureBufferB, sizeof(currentMeasureBufferB), "Tgt: %.1fC",
            targetTemperature);

        statusDisplay.setLineBuffer(0, currentMeasureBufferA);
        statusDisplay.setLineBuffer(1, currentMeasureBufferB);
        statusDisplay.handle(CharacterLcdDisplay::UPDATE_TEXT_COMMAND);
      }
      void evaluateTemperatureHandlerOperationState(){
        if(operationMode == NIVEL_AGUA_ALERT) {
          relay.handle(Led::TURN_OFF_COMMAND);
          coolLed.handle(Led::TURN_OFF_COMMAND);
          if(millis() - lastToggleTime > 1000) {
            lastToggleTime = millis();
            warmLed.handle(Led::TOGGLE_LED_COMMAND);
          }
          foodDispenser.handle(ServoMotor::LOCK_TO_MINIMUM_LIMIT_COMMAND);
        }
        if(operationMode == NORMAL_MODE) {
          if(currentTemperature + 1 < targetTemperature) {
            relay.handle(Led::TURN_ON_COMMAND);
            coolLed.handle(Led::TURN_OFF_COMMAND);
            warmLed.handle(Led::TURN_ON_COMMAND);
            temperatureStatus = "CALIENTE";
          }
          else if(currentTemperature - 1 > targetTemperature) {
            relay.handle(Led::TURN_OFF_COMMAND);
            coolLed.handle(Led::TURN_OFF_COMMAND);
            warmLed.handle(Led::TURN_OFF_COMMAND);
            temperatureStatus = "FRIO";
          }
          else{
            relay.handle(Led::TURN_OFF_COMMAND);
            coolLed.handle(Led::TURN_OFF_COMMAND);
            warmLed.handle(Led::TURN_OFF_COMMAND);
            temperatureStatus = "OPTIMAL";
          }
        }
      }
      void evaluateFoodDispenserOperationState(){
        //TODO: Evaluate the food dispenser operation state;
      }
      void reportStatus(){
        if(millis() - lastStatusReportTime > 5000) {
          lastStatusReportTime = millis();
          JsonDocument root;
          root["deviceMacaddress"] = WiFi.macAddress();
          root["operationMode"] = operationMode == NORMAL_MODE ? "NORMAL" : "NIVEL_AGUA_ALERT";
          root["currentTemperature"] = currentTemperature;
          root["targetTemperature"] = targetTemperature;
          root["nivelAgua"] = currentDistance;
          root["EstadoCalentado"] = temperatureStatus;
          root["CreatedAt"] = millis();
          serializeJson(root, Serial);
          Serial.println();
        }
      }
};

static ReefKeeperDevice* reefKeeperController = nullptr;

void setup() {
  Serial.begin(115200);

  reefKeeperController = new ReefKeeperDevice(
    ULTRASONIC_SENSOR_TRIGGER_PIN, ULTRASONIC_SENSOR_ECHO_PIN,
    TARGET_TEMPERATURE_UP_BUTTON_PIN, TARGET_TEMPERATURE_DOWN_BUTTON_PIN, 
    HUMIDITY_AND_TEMPERATURE_SENSOR_PIN, STATUS_DISPLAY_ADDRESS,
    COLD_LED_PIN, WARM_LED_PIN,
    RELAY_PIN, FOOD_DISPENSER_PIN
  );
  Serial.println("Sergio Sebastián Iglesias Pérez");

}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(60000));
}
