# Modelo mental de ModestIoT

Esta nota usa el código de `modest-iot-nano-framework-main` como referencia de estudio. En Wokwi la librería llega como un zip congelado (`ModestIoT@wokwi:…`). Si ese zip no es exactamente esta carpeta, algún nombre puede variar; la forma de pensar no cambia.

## La frase

Un enunciado de dispositivo se parte en cuatro cosas: entradas, salidas, estado y reglas.

El framework ya trae las entradas (`Sensor`) y las salidas (`Actuator`). La subclase de `Device` guarda el estado del caso y aplica las reglas. `loop()` no lee pines ni decide nada: cede el CPU con `vTaskDelay` y el trabajo ocurre en las tareas del framework.

## Las cinco piezas

| Pieza | Qué es | Dónde vive |
| :--- | :--- | :--- |
| `Event` | Un aviso. Lleva un número (`identifier`) y, si hace falta, quién lo originó (`sourceId`). | `src/Event.h` |
| `Command` | Una orden. Lleva un número y, a veces, un dato (`payload`: un ángulo, por ejemplo). | `src/Command.h` |
| `Sensor` | Una entrada. Mide cuando se lo piden y avisa al `Device`. | `src/Sensor.h` |
| `Actuator` | Una salida. Ejecuta la orden que recibe. No conoce las reglas del caso. | `src/Actuator.h` |
| `Device` | La aplicación. Arma sensores y actuadores, escucha eventos y manda comandos. | `src/Device.h` |

El valor medido no viaja dentro del `Event`. El evento solo dice “ya hay una lectura”. El número se consulta después, con el getter del sensor.

## El flujo

```mermaid
flowchart LR
  timer[Timer del Device]
  sensor[Sensor]
  device[Device.on]
  actuator[Actuator.handle]
  timer -->|"pide medir"| sensor
  sensor -->|"Event: ya medí o me pulsaron"| device
  device -->|"Command: enciende, escribe, mueve"| actuator
```

1. En el constructor se crean los sensores y actuadores y se les pasa `this`, para que sepan a quién avisar.
2. Cada sensor se registra en el scheduler.
3. Después se llama a `initializeAsynchronousEngine()`. El registro va antes: una vez arrancado el motor, el framework rechaza registros nuevos.
4. El timer pide medir (`MEASURE_DATA_REQUESTED`, id 21).
5. Si la lectura sale bien, el sensor avisa (`DATA_READ`, id 20) y `Device::on(Event)` corre las reglas.
6. La regla termina en `actuador.handle(comando)`.

`setup()` crea el dispositivo y lo arranca. Dos ejemplos del propio framework muestran ese molde, sin copiarlos aquí:

- `examples/StatusIndicator/StatusIndicator.ino`: un temporizador y un LED.
- `examples/AirConditioningDevice/AirConditioningDevice.ino`: DHT22, dos botones, LCD y servo. Es el patrón más cercano al acuario.

## Cómo traducir un párrafo del enunciado

Lee cada frase y clasifícala antes de escribir código.

- Si describe una medición (temperatura, distancia, hora, pulsación), es un sensor. Hay que registrarlo para que el scheduler lo despierte.
- Si describe algo que se enciende, se apaga, se muestra o se mueve, es un actuador. El `Device` le manda un comando; el actuador no decide cuándo.
- Si describe “cuando pasa esto, entonces haz aquello”, es una rama de `on(Event)`. Ahí se comparan lecturas, modos y umbrales.
- Si describe un valor que el usuario cambia y el sistema recuerda (la temperatura objetivo, el modo de operación), es un campo del `Device`.
- Si dos piezas iguales deben distinguirse (el botón + y el botón −), el evento trae `sourceId` con el pin. No hace falta un tipo de evento distinto para cada botón.
- Si algo debe ocurrir cada N segundos (el JSON de estado), es otro registro en el scheduler: el propio `Device` se anota para recibir un evento de reloj, como en `StatusIndicator`.

Varios botones comparten el mismo identificador (`BUTTON_PRESSED`, id 10). El pin en `sourceId` dice cuál fue.

## Mapa de ReefKeeper

Estas clases ya están en `src/ModestIoT.h`.

| En el enunciado | Clase | Cómo se usa |
| :--- | :--- | :--- |
| DHT22 | `DhtSensor` | Evento `DATA_READ` (20). Luego el getter de temperatura. |
| Botones + y − | `Button` | Evento `BUTTON_PRESSED` (10). `sourceId` distingue cuál. |
| LCD 1602 | `CharacterLcdDisplay` | Se escribe el texto y se manda actualizar. |
| LED azul y LED amarillo | `Led` | Un objeto por LED. |
| HC-SR04 | `UltrasonicSensor` | Otra entrada periódica, igual que el DHT. |
| Relay del calentador | `RelayActuator` | Encender o apagar. |
| Servo del alimento | `ServoMotor` | Llevarlo a un ángulo. |

Comandos que el framework ya nombró:

- LED: 100 encender, 101 apagar, 102 alternar.
- Servo: 150 al mínimo, 151 al máximo, 152 al ángulo guardado, 153 `DRIVE_TO_ANGLE` con el ángulo en `payload`.
- LCD: 200 actualizar texto, 201 backlight on, 202 backlight off.
- Relay: 300 on, 301 off, 302 alternar.

Las reglas del acuario (tolerancia de ±1 °C, modo de nivel de agua, alimento a las 8:00 y a las 18:00) son ramas de `on(Event)` y campos del `Device`. El framework no las trae hechas.

## Tres huecos para recordar

- El enunciado habla de Query Handlers. En este source no hay una clase con ese nombre. Consultar es llamar al getter del sensor cuando llega `DATA_READ`.
- No hay driver del DS1307. `TimeSynchronizationDriver` sincroniza la hora por NTP y la guarda en la memoria RTC del ESP32. El chip del caso es otra cosa y habrá que envolverlo en la práctica.
- El JSON cada 5 segundos por consola es un temporizador del `Device` y un `Serial.println`. La cola de telemetría (`enqueueTelemetryPayload`) es para un gateway MQTT o HTTP, que este caso no pide.

## Qué dejar para después

WiFi, MQTT, BLE, OTA, deep sleep, diagnósticos y `RulesEngine` existen en el framework y no hacen falta para traducir este enunciado. Cuando una práctica los use, se anota aquí en otra nota.
