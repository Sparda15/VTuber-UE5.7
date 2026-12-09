# Siguiente paso: expresiones de OpenSeeFace

Este cambio continúa la etapa de tracking de cabeza que ya funcionaba. No modifica la orientación base: Invert Yaw/Pitch/Roll, multiplicadores y límites siguen disponibles en CameraTrackingComponent.

## Qué llega a Blueprint

| Campo de FVTuberFaceFrame | Resultado |
| --- | --- |
| JawOpen | `mouth_open` de OpenSeeFace, limitado a 0..1 |
| Smile | Media de elevación de las dos comisuras, limitada a 0..1; estimación, no clasificador de sonrisa |
| BlinkL / BlinkR | 0 = abierto, 1 = cerrado; cada ojo se procesa de forma independiente |
| BlinkLeft / BlinkRight | Alias compatibles con los mismos valores ya suavizados |
| bHasFace | Validez del seguimiento; pasa a false tras FaceLostHoldTime sin datos válidos |

OpenSeeFace manda apertura ocular derecha/izquierda en la cabecera y 14 features al final del registro de 1785 bytes. Se usa el primer rostro del datagrama. No se estiman vocales A/I/U/E/O a partir de una sola apertura de boca.

Referencia del formato: [facetracker.py de OpenSeeFace](https://github.com/emilianavt/OpenSeeFace/blob/master/facetracker.py), lista `features` y construcción de `packet`; [tracker.py](https://github.com/emilianavt/OpenSeeFace/blob/master/tracker.py) calcula las features. Los lados son los del tracker; una previsualización en espejo puede invertir la percepción visual.

## Comprobación pequeña en tu Blueprint

1. Recompila con el editor cerrado y abre tu actor de prueba.
2. Usa CameraTrackingComponent con TrackingSource = OpenSeeFaceUDP y un VTuberUDPReceiverComponent en el mismo actor. Emisor y receptor deben coincidir en dirección/puerto (habitualmente 127.0.0.1:11573).
3. Mantén Auto Start Capture = false en WebcamCaptureComponent. OpenSeeFace es quien abre la cámara; desconecta cualquier StartCapture del BeginPlay del Blueprint para esta prueba.
4. En OnFaceFrameUpdated, descompón el Frame y muestra JawOpen, Smile, BlinkL y BlinkR con Print String o controles de depuración.
5. Abre/cierra la boca y cada ojo por separado. Los valores deberían cambiar entre 0 y 1. La sonrisa es una aproximación y puede requerir calibración del tracker.
6. Mira al frente y ejecuta CalibrateNeutralPose una vez, por ejemplo con C Pressed o Enhanced Input Started. Se calibra respecto a la pose cruda para permitir repetir la calibración sin acumular errores.
7. Detén OpenSeeFace: tras FaceLostHoldTime (0.25 s por defecto), bHasFace debe ser false y las expresiones deben suavizarse hacia cero.

La prueba actual termina en los valores Blueprint. Para animar tu VRM, aún hay que asignarlos a sus morph targets y al hueso de cabeza con los nombres de ese modelo.

## Pruebas sin cámara

Después de compilar:

```powershell
powershell -ExecutionPolicy Bypass -File Scripts/TestParsers.ps1 -EngineRoot "D:\Epic\UE_5.7"
python Scripts/test_openseeface_udp.py --engine-root "D:\Epic\UE_5.7"
```

La segunda prueba usa el puerto local 11574, manda paquetes sintéticos durante tres segundos y verifica recepción, expresiones, recalibración y pérdida de señal. No valida precisión facial de una webcam ni un avatar. Los paquetes truncados o con valores no finitos se rechazan.
