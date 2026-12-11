#include <Arduino.h>
#include <ModestIoT.h>
#include <Wire.h>

// Study copy of practice. The only added topic is the DS1307: the exam
// library has no clock class, and libraries.txt does not include RTClib.
// The chip shares I2C with the LCD (SDA 21, SCL 22) at address 0x68.

static const int ULTRASONIC_SENSOR_TRIGGER_PIN = 18;
static const int ULTRASONIC_SENSOR_ECHO_PIN = 19;
static const int TARGET_TEMPERATURE_UP_BUTTON_PIN = 26;
static const int TARGET_TEMPERATURE_DOWN_BUTTON_PIN = 27;
static const int HUMIDITY_AND_TEMPERATURE_SENSOR_PIN = 4;
static const int STATUS_DISPLAY_ADDRESS = 0x27;
static const int I2C_SDA_PIN = 21;
static const int I2C_SCL_PIN = 22;
static const int COLD_LED_PIN = 25;
static const int WARM_LED_PIN = 33;
static const int RELAY_PIN = 32;
static const int FOOD_DISPENSER_PIN = 16;

class Ds1307ClockSensor : public Sensor {
  public:
    static constexpr int I2C_ADDRESS = 0x68;
    static constexpr int CLOCK_DATA_READ_EVENT_IDENTIFIER = 30;
    static constexpr int REGISTER_COUNT = 7;

  private:
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    bool readingIsValid;

    static int decodeBcd(uint8_t encoded) {
      return ((encoded >> 4) * 10) + (encoded & 0x0F);
    }

    bool readRegisters() {
      Wire.beginTransmission(I2C_ADDRESS);
      Wire.write(0x00);
      if (Wire.endTransmission() != 0) {
        return false;
      }
      if (Wire.requestFrom(I2C_ADDRESS, REGISTER_COUNT) != REGISTER_COUNT) {
        return false;
      }
      second = decodeBcd(Wire.read() & 0x7F);
      minute = decodeBcd(Wire.read() & 0x7F);
      hour = decodeBcd(Wire.read() & 0x3F);
      Wire.read();
      day = decodeBcd(Wire.read() & 0x3F);
      month = decodeBcd(Wire.read() & 0x1F);
      year = 2000 + decodeBcd(Wire.read());
      return true;
    }

  protected:
    void processEvent(Event& event) override {
      if (event.identifier != Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER || !readRegisters()) {
        event.identifier = -1;
        readingIsValid = false;
        return;
      }
      readingIsValid = true;
      event.identifier = CLOCK_DATA_READ_EVENT_IDENTIFIER;
      event.sourceId = I2C_ADDRESS;
    }

  public:
    Ds1307ClockSensor(EventHandler* parentHandler)
        : Sensor(I2C_SDA_PIN, parentHandler),
          year(0), month(0), day(0), hour(0), minute(0), second(0),
          readingIsValid(false) {
      Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    }

    bool hasValidReading() const { return readingIsValid; }
    int getYear() const { return year; }
    int getMonth() const { return month; }
    int getDay() const { return day; }
    int getHour() const { return hour; }
    int getMinute() const { return minute; }
    int getSecond() const { return second; }
};

class ReefKeeperDevice : public Device {
  private :

    UltrasonicSensor ultrasonicSensor;
    Button targetTemperatureUpButton;
    Button targetTemperatureDownButton;
    DhtSensor temperatureSensor;
    Ds1307ClockSensor clockSensor;

    CharacterLcdDisplay statusDisplay;
    Led coolLed;
    Led warmLed;
    Led relay;
    ServoMotor foodDispenser;

    static const int NORMAL_MODE = 1;
    static const int NIVEL_AGUA_ALERT = 2;
    static constexpr float TEMP_DIFF = 0.5;
    static constexpr float MAX_TEMP = 28;
    static constexpr float MIN_TEMP = 22;
    static constexpr float MIN_DIST = 25;
    static constexpr int STATUS_REPORT_EVENT_IDENTIFIER = 1000;
    static constexpr int MORNING_FEEDING_HOUR = 8;
    static constexpr int EVENING_FEEDING_HOUR = 18;
    static constexpr int FEEDING_WINDOW_IN_SECONDS = 3;
    static constexpr int FOOD_DISPENSE_ANGLE_IN_DEGREES = 90;
    static constexpr int FOOD_REST_ANGLE_IN_DEGREES = 0;

    float currentTemperature;
    float targetTemperature;
    float currentDistance;
    int operationMode;
    char* temperatureStatus;
    long long lastStatusReportTime;
    long long lastToggleTime;
    int clockHour;
    int clockMinute;
    int clockSecond;
    char createdAtText[20];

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
      clockSensor(this),
      statusDisplay(lcdAddr, 16, 2, this),
      coolLed(coldLedPin, false, this),
      warmLed(warmLedPin, false, this),
      relay(relayPin, false, this),
      foodDispenser(foodDispenserPin, 0, this),
      currentTemperature(0.0f),
      currentDistance(0.0f),
      targetTemperature(0.0f),
      operationMode(NORMAL_MODE),
      temperatureStatus(""),
      lastStatusReportTime(0),
      lastToggleTime(0),
      clockHour(-1),
      clockMinute(0),
      clockSecond(0) {
        createdAtText[0] = '\0';
        initializeAsynchronousEngine(8);

        appendSensorToScheduler(&temperatureSensor,  Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(&ultrasonicSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(&targetTemperatureUpButton,     Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(&targetTemperatureDownButton,   Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(&clockSensor, Sensor::MEASURE_DATA_REQUESTED_EVENT_IDENTIFIER);
        appendSensorToScheduler(this, STATUS_REPORT_EVENT_IDENTIFIER);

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
      if(event.identifier == Ds1307ClockSensor::CLOCK_DATA_READ_EVENT_IDENTIFIER) {
        clockHour = clockSensor.getHour();
        clockMinute = clockSensor.getMinute();
        clockSecond = clockSensor.getSecond();
        snprintf(createdAtText, sizeof(createdAtText), "%04d-%02d-%02d %02d:%02d:%02d",
            clockSensor.getYear(), clockSensor.getMonth(), clockSensor.getDay(),
            clockHour, clockMinute, clockSecond);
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
      void moveFoodDispenserTo(int angleInDegrees) {
        foodDispenser.setTargetAngleBufferInDegrees(angleInDegrees);
        foodDispenser.handle(ServoMotor::DRIVE_TO_BUFFERED_ANGLE_COMMAND);
      }
      void evaluateFoodDispenserOperationState(){
        if(operationMode == NIVEL_AGUA_ALERT || clockHour < 0) {
          moveFoodDispenserTo(FOOD_REST_ANGLE_IN_DEGREES);
          return;
        }
        bool feedingWindowIsOpen =
            (clockHour == MORNING_FEEDING_HOUR || clockHour == EVENING_FEEDING_HOUR) &&
            clockMinute == 0 &&
            clockSecond < FEEDING_WINDOW_IN_SECONDS;
        moveFoodDispenserTo(feedingWindowIsOpen
            ? FOOD_DISPENSE_ANGLE_IN_DEGREES
            : FOOD_REST_ANGLE_IN_DEGREES);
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
          root["CreatedAt"] = createdAtText;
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
