# Pines del ESP32 en Wokwi

Esta nota es para el ESP32 DevKit V4 (`board-esp32-devkit-c-v4`), el de la práctica. El número del GPIO del diagrama tiene que ser el mismo que el constructor del sketch. Si el LED está en el pin 32 del diagrama y el código dice 33, Wokwi no lo enciende.

## Qué pin sirve para qué

Un GPIO del ESP32 no es intercambiable con cualquier otro. Antes de cablear, mira si la pieza escribe en el pin o solo lo lee.

| Uso | Pines | Qué no hacer |
| :--- | :--- | :--- |
| Entrada y salida | 4, 13, 14, 16, 17, 18, 19, 23, 25, 26, 27, 32, 33 | — |
| Solo entrada | 34, 35, 36, 39 | `digitalWrite`, LED, servo, TRIG, botón con pull-up |
| I2C por defecto | 21 SDA, 22 SCL | Poner ahí un LED o el dato del DHT |
| No usar | 6 a 11 | Están unidos a la memoria flash |
| Monitor serie | 1 TX, 3 RX | El diagrama ya los conecta a `$serialMonitor` |
| Arranque delicado | 0, 2, 5, 12, 15 | El chip lee su nivel al encender. Evítalos en el examen |

El PWM del servo puede ir en cualquier pin de la primera fila. No puede ir en uno de solo entrada.

Los pines 34, 35, 36 y 39 no tienen pull-up interna. Un botón a GND necesita esa pull-up, así que tampoco sirven para los pulsadores del `Button`.

## El diagrama de la práctica

En [practice/diagram.json](../practice/diagram.json) esto ya está bien:

- LCD I2C: SDA en GPIO 21, SCL en GPIO 22.
- Botones en GPIO 26 y 27, el otro lado a GND. `Button` pone el pin en `INPUT_PULLUP` y cuenta la pulsación cuando baja a LOW.
- DHT22 en GPIO 4.
- Servo: PWM en GPIO 16, V+ a 5 V.
- HC-SR04: TRIG en GPIO 18, ECHO en GPIO 19, VCC a 5 V.
- LED rojo del calentador en GPIO 32, con resistencia de 220 Ω entre el cátodo y GND.

Esto no funciona: el LED amarillo está en GPIO 34 y el azul en GPIO 35. Esos pines solo leen. `digitalWrite` no los mueve y el LED no enciende. Muévelos a pines de salida que sigan libres: 13, 14, 17, 23, 25 o 33.

El rótulo `dht1:SDA` de Wokwi es el cable de datos del DHT22. No es el SDA del I2C y no comparte el GPIO 21 de la pantalla.

Falta el DS1307. No pide un GPIO nuevo: se cuelga de los mismos 21 y 22. La pantalla y el reloj se distinguen por dirección, no por pin. La LCD con adaptador I2C suele ser `0x27`. El DS1307 es `0x68`.

## Componentes con cableado raro

### HC-SR04: TRIG y ECHO

Son dos pines distintos y no se pueden cruzar.

- TRIG es salida del ESP32. El chip manda un pulso corto.
- ECHO es entrada del ESP32. El sensor responde con un pulso cuyo ancho es la distancia.

El constructor del framework es `UltrasonicSensor(trigger, echo, this)`. En este diagrama eso es `(18, 19, this)`. Si inviertes los argumentos, el código dispara el pin que está escuchando.

ECHO puede ir en un pin de solo entrada (34, 35, 36, 39). TRIG no: tiene que escribir. En hardware real el ECHO sale a 5 V y el ESP32 trabaja a 3,3 V. En Wokwi el cable directo alcanza.

### DHT22

Un solo cable de datos, más VCC y GND. En Wokwi ese cable se llama `SDA` y aun así es un GPIO normal, no un bus I2C. Cualquier pin de entrada y salida sirve. El de la práctica es el 4.

### LCD y DS1307

Los dos hablan I2C por los mismos dos hilos: SDA y SCL. No se les asigna un GPIO por dispositivo. Se les asigna una dirección. Alimentación aparte: VCC y GND.

En el diagrama la LCD tiene que llevar `"pins": "i2c"`. Si se deja el modo paralelo, Wokwi muestra D4–D7 y el código I2C no coincide con el dibujo.

### Botón

Un lado al GPIO y el otro a GND. Sin resistencia externa: el framework activa la pull-up y espera un LOW. El GPIO tiene que poder tener pull-up, así que quedan fuera 34, 35, 36 y 39. Dos botones en el mismo pin no se pueden distinguir; `sourceId` es el número de GPIO.

### LED

El ánodo (pata A, la larga) va al GPIO. El cátodo (pata C) va a la resistencia y la resistencia a GND. El GPIO tiene que ser de salida. Con este cableado, encender el pin enciende el LED. 220 Ω es el valor que ya está en el diagrama.

### Servo

Tres cables: PWM (señal), V+ y GND. La señal es una salida con pulsos, así que el pin no puede ser de solo entrada. V+ del servo de Wokwi va a 5 V, no a 3,3 V.
