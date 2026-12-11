# Leer un componente que ya existe

En el examen hay 120 minutos y el repositorio está abierto. Si el enunciado nombra una pieza y en `src/ModestIoT.h` ya hay una clase, no se reimplementa. Se lee lo justo para construirla, registrarla y usarla.

Presupuesta unos 5 minutos por componente desconocido. El `.cpp` se abre solo si el header no dice qué evento emite o qué comando espera.

## Dónde mirar, en este orden

1. `src/Nombre.h`, sección `public`. Ahí están el constructor, los comandos o eventos con nombre, y los getters.
2. Busca el nombre de la clase en `examples/`. El comentario `@par` del `.ino` dice con qué método se registra. Copia ese uso, no el protocolo interno.
3. El `.cpp` (`processEvent` en un sensor, `executeCommand` en un actuador) solo para resolver una duda concreta: “¿este comando usa `payload`?” o “¿si la lectura no cambia, avisa igual?”.

Los tests y las constantes de temporización privadas no cambian la forma de usar la clase.

## Sensor desconocido

Responde estas cuatro preguntas en el header:

- **Constructor.** Qué pines o dirección recibe, y el `EventHandler*` final. Ese último argumento es el `Device`: se le pasa `this`.
- **Qué avisa.** Casi todos responden a `Sensor::MEASURE_DATA_REQUESTED` (id 21) y, si hay lectura, dejan el evento en `DATA_READ` (id 20). El número medido no viaja en el evento.
- **Getter.** El método `get…` público es la lectura. Se llama desde `Device::on` cuando llega `DATA_READ`.
- **Cómo se despierta.** En el ejemplo que lo usa:
  - `appendSensorToScheduler(...)` si mide cada cierto tiempo (DHT, ultrasonido, humedad).
  - `appendSensorToTriggeringScheduler(...)` si reacciona a un flanco (botón, PIR).

El registro va antes de `initializeAsynchronousEngine()`.

Si hay dos sensores de la misma clase, los dos emiten el mismo `DATA_READ`. Se distinguen con `event.sourceId`, que el sensor rellena con el pin que le pasaste al constructor.

Ejemplo ya resuelto en el repo: el HC-SR04. El header declara `UltrasonicSensor(trigger, echo, handler)` y `getDistanceInCentimeters()`. `examples/DriverAssistantDevice/DriverAssistantDevice.ino` lo registra con `appendSensorToScheduler` y el evento `MEASURE_DATA_REQUESTED`. El comentario de la clase también menciona el scheduler por interrupción; si el header y el ejemplo no coinciden, manda el ejemplo.

## Actuador desconocido

Responde estas tres:

- **Constructor.** Pin (o bus I2C y dirección) y el `CommandHandler*` final, otra vez `this`.
- **Comandos.** Las constantes `static constexpr Command …` o los identificadores `…_COMMAND_IDENTIFIER`. Se mandan con `actuador.handle(Led::TURN_ON_COMMAND)`. No hace falta inventar el número.
- **Dato extra.** Si el comando se llama `DRIVE_TO_ANGLE` o el comentario dice “payload”, el ángulo va en el `Command`: `Command(ServoMotor::DRIVE_TO_ANGLE_COMMAND_IDENTIFIER, 90)`. Si antes del comando hay un setter (`setLineBuffer`, `setTargetAngleBufferInDegrees`), se llama ese setter y después `handle`.

`CharacterLcdDisplay` es de este segundo tipo: `setLineBuffer(fila, texto)` y luego `UPDATE_TEXT_COMMAND`. `Led` no necesita setter: `TURN_ON_COMMAND`, `TURN_OFF_COMMAND` y `TOGGLE_LED_COMMAND` bastan. `ServoMotor` ofrece los dos caminos: `LOCK_TO_MINIMUM_LIMIT_COMMAND` / `LOCK_TO_MAXIMUM_LIMIT_COMMAND` para 0° y 180°, o el id 153 con el ángulo en `payload`.

El actuador no se registra en el scheduler. Quien lo despierta es `on(Event)`, cuando una regla del caso decide actuar.

## Qué no hacer con el tiempo

- No leer el `.cpp` entero de un sensor I2C para “entender el chip”. El enunciado pide el comportamiento, y la clase ya lo encapsula.
- No crear otra clase si `ModestIoT.h` ya incluye esa. Una subclase propia es para el componente que no está, como el DS1307.
- No copiar WiFi, MQTT ni telemetría del ejemplo si el caso solo pide consola. Del ejemplo se toma la construcción, el registro y la llamada al getter o al comando.
