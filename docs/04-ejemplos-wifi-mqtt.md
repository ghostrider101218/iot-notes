# Ejemplos con WiFi y MQTT

Los sketches de esta lista viven en `modest-iot-nano-framework-main/examples`. Ahí el dispositivo registra el gateway con `setTelemetryGateway`. La práctica no usa esa copia: `practice/libraries.txt` fija `Modest-IoT` en un hash de Wokwi. En esa librería el camino es otro: una subclase de `TelemetryPackage`, `enqueueTelemetryPayload` y `processQueuedTelemetryData`, que llama a `MqttGatewayClient::sendTelemetryRecord`. No copies las firmas de estos ejemplos al examen.

## MQTT con WiFi

- [SmartBandMqtt](../modest-iot-nano-framework-main/examples/SmartBandMqtt/SmartBandMqtt.ino): publica pulso, temperatura y humedad. Es el ejemplo más corto de `WiFiConnectivityDriver` más `MqttGatewayClient`.
- [AirQualityMonitor](../modest-iot-nano-framework-main/examples/AirQualityMonitor/AirQualityMonitor.ino): publica la lectura de gas.
- [CropMonitoringStation](../modest-iot-nano-framework-main/examples/CropMonitoringStation/CropMonitoringStation.ino): publica suelo, aire y luz.
- [HomeSecurityDevice](../modest-iot-nano-framework-main/examples/HomeSecurityDevice/HomeSecurityDevice.ino): publica el estado de la alarma.
- [RemoteLedController](../modest-iot-nano-framework-main/examples/RemoteLedController/RemoteLedController.ino): además de publicar, se suscribe a un topic y convierte el mensaje en un comando del dispositivo.
- [MqttTlsDevice](../modest-iot-nano-framework-main/examples/MqttTlsDevice/MqttTlsDevice.ino): el mismo cliente, con el socket TLS del driver.

## WiFi sin MQTT

- [OtaUpdateDevice](../modest-iot-nano-framework-main/examples/OtaUpdateDevice/OtaUpdateDevice.ino): solo `WiFiConnectivityDriver`, para esperar la conexión.
- [ClimateDataUploader](../modest-iot-nano-framework-main/examples/ClimateDataUploader/ClimateDataUploader.ino): WiFi y `HttpGatewayClient` (GET y POST), sin broker MQTT.

La carpeta [practice-mqtt](../practice-mqtt) es la práctica de ReefKeeper con el camino de `Modest-IoT`: el JSON del serial también se encola y lo publica `MqttGatewayClient`.

## Fecha y hora

Ningún sketch de la lista MQTT lee un reloj. El único ejemplo del framework que fija la hora es [WeatherStation](../modest-iot-nano-framework-main/examples/WeatherStation/WeatherStation.ino): llama a `TimeSynchronizationDriver::initialize` con zona horaria y un servidor NTP, y guarda ese instante en la memoria RTC del ESP32 para sobrevivir al deep sleep. No usa el chip DS1307, y `TimeSynchronizationDriver` no está en la copia de `Modest-IoT` que compila la práctica.

El caso pide el DS1307 (dirección I2C `0x68`, el mismo bus que la LCD) y `createdAt` como fecha y hora. Esa lectura, con `Wire` y sin librería extra, está en [practice-rtc](../practice-rtc).
