# Ejemplo de la pregunta 1

La pregunta pide un solo paso de los 12: *Definition of application service layer requirements*. El inciso que nombra es la interfaz de usuario de cada servicio. Esta nota es un ejemplo para el caso BlueTide. La pregunta 2 (el sketch) no se responde aquí.

El caso no pide una app web ni un móvil. El dueño está frente al acuario, así que la interfaz de los servicios de cuidado es el panel del dispositivo. El registro cada 5 segundos es una consola. Inventar otra pantalla no suma: la rúbrica pide que cada interfaz coincida con lo que el caso necesita.

## 1. Consultar el estado del acuario

Quién lo usa: el dueño, mirando el tanque.

Interfaz: panel local. Pantalla LCD 16x2. No hace falta consola para este servicio.

Qué muestra:

- Arriba a la izquierda, la temperatura actual del agua en °C, leída del DHT22.
- Abajo a la izquierda, la temperatura objetivo.
- Arriba a la derecha, el estado térmico: `CALIENTE`, `OPTIMAL` o `FRIO`.

Esos tres textos son de la pantalla. No son los del JSON.

## 2. Ajustar la temperatura objetivo

Quién lo usa: el dueño.

Interfaz: el mismo panel. Dos pulsadores, marcados + y −. La LCD es la confirmación: el valor de abajo cambia en el momento.

Reglas que la interfaz tiene que respetar, porque si no el control miente:

- Rango de 22.0 °C a 28.0 °C.
- Cada pulsación suma o resta 0.5 °C.
- Fuera de ese rango el valor no se mueve.

No hay teclado, ni campo de texto, ni otra pantalla para este servicio.

## 3. Ver el estado del calentador

Quién lo usa: el dueño, sin tocar nada. El servicio es de solo lectura.

Interfaz: panel local. La esquina superior derecha de la LCD y dos LED.

| Condición | LCD | LED azul | LED amarillo | Calentador |
| :--- | :--- | :--- | :--- | :--- |
| Más de 1.0 °C por debajo del objetivo | `CALIENTE` | apagado | encendido | encendido |
| Dentro de ±1.0 °C | `OPTIMAL` | encendido | apagado | apagado |
| Más de 1.0 °C por encima del objetivo | `FRIO` | apagado | apagado | apagado |

El amarillo encendido fijo significa “está calentando”. El parpadeo no pertenece a este servicio: es el de nivel de agua.

## 4. Alertar nivel de agua bajo

Quién lo usa: el dueño.

Interfaz: el mismo panel, en un modo que reemplaza a los servicios 1 y 3 mientras dure la alerta.

Entra cuando la distancia del HC-SR04 a la superficie es mayor a 25 cm. Sale cuando vuelve a ser menor a 25 cm.

Mientras está activo, la interfaz queda así:

- La LCD muestra `NIVEL AGUA ALERT` y deja de mostrar temperaturas y `CALIENTE` / `OPTIMAL` / `FRIO`.
- El LED amarillo parpadea.
- El LED azul permanece apagado.
- El calentador se apaga y no se vuelve a evaluar la temperatura hasta salir del modo.
- El dispensador no se mueve, aunque sean las 8:00 o las 18:00.

Al volver el agua, regresan la pantalla normal, los LED y el calentador según la tabla del servicio 3.

## 5. Dispensar alimento

Quién lo usa: nadie lo dispara. El reloj lo hace.

Interfaz: no hay botón ni pantalla para pedir comida. El único rastro visible es el servo: a las 8:00 y a las 18:00, hora del DS1307, va a 90° durante 3 segundos y regresa a 0°. Si el servicio 4 está activo, este no corre.

Una pantalla extra para “alimentar ahora” no está en el caso.

## 6. Registrar el estado de operación

Quién lo usa: quien verifica el prototipo (la consola del simulador).

Interfaz: consola. Cada 5 segundos, una línea JSON. Este servicio no usa la LCD.

Campos, con los nombres del caso:

| Campo | Qué lleva |
| :--- | :--- |
| `deviceMacAddress` | MAC del ESP32, con el prefijo de los 4 últimos dígitos del código de estudiante |
| `operationMode` | `NORMAL_MODE` o `NIVEL_AGUA_ALERT` |
| `targetTemperature` | Objetivo en °C |
| `currentTemperature` | Lectura actual en °C |
| `nivelAgua` | Distancia en cm |
| `EstadoCalentado` | `CALENTANDO`, `OPTIMO` o `ENFRIANDO` |
| `createdAt` | Fecha y hora del DS1307, no el tiempo desde el arranque |

`EstadoCalentado` no repite el texto de la LCD. `CALIENTE` en pantalla corresponde a `CALENTANDO` en la consola, `OPTIMAL` a `OPTIMO`, y `FRIO` a `ENFRIANDO`.

Al arrancar, la misma consola muestra el nombre de la empresa y el del desarrollador. Eso es el membrete de la ejecución, no un séptimo servicio.
