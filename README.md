# VTuberLab / VTuber_API — Unreal Engine 5.7.4

Proyecto inicial C++ para Windows x64 con **VTuber_API** (captura de cámara y seguimiento facial) y **VRM4U** (importación de avatares VRM). Incluye las dependencias necesarias para compilar; no requiere submódulos ni Git LFS.

## Modelos visuales de prueba

Incluye una marioneta 2D plana y otra 3D con boca, parpadeos y pose de cabeza. Abre `/Game/VTuberTests/L_ExpressionGallery` y pulsa Play. Las poses de la demo son sintéticas; también admite OpenSeeFace con `-VTuberLive`. Son modelos por componentes, no Live2D/VRM. Ver [guía de modelos y capturas](Docs/TestAvatars.md).

![Prueba 2D y 3D renderizada en Unreal](Docs/Images/02_wink_smile.png)

## Requisitos

| Requisito | Versión / detalle |
| --- | --- |
| Unreal Engine | **5.7.4**, instalado aparte; el motor no se distribuye aquí |
| Sistema | Windows x64 |
| Compilador | Visual Studio 2022, carga de trabajo Desarrollo de juegos con C++, MSVC v143 y Windows SDK |
| Entorno probado | MSVC 14.44.35228 y Windows SDK 10.0.22621.0 |
| OpenCV | **4.12.0**, headers, import library y DLL release Win64 incluidos |
| VRM4U | **v1.2026.12.06**, paquete para UE 5.7 más contenido del mismo tag, incluido |
| Python | 3.9+ opcional, solo para scripts de comprobación y el emisor UDP de ejemplo |
| Cámara | Opcional para Fake; necesaria para captura real. Permitir acceso a cámara a aplicaciones de escritorio en Windows |
| Avatar | Archivo `.vrm` propio, con permiso de uso; no se incluye un personaje listo para emitir |

Los plugins de Unreal que necesita VRM4U se declaran en su `.uplugin` y se resuelven desde la instalación del motor. No hace falta instalar un plugin Git adicional: Git gestiona el repositorio y Unreal puede usar su proveedor de control de versiones integrado.

## Descargar y compilar

```powershell
git clone https://github.com/Sparda15/VTuber-UE5.7.git
cd VTuber-UE5.7
python Scripts/verify_dependencies.py
powershell -ExecutionPolicy Bypass -File Scripts/Build.ps1 -EngineRoot "D:\Epic\UE_5.7"
```

Sustituye la ruta por la carpeta que contiene `Engine`. La primera compilación genera los binarios para **tu** instalación del motor. No se incluyen DLL de módulos Unreal ni carpetas Intermediate/Saved. Las DLL externas de OpenCV y Assimp sí están incluidas y son necesarias.

Abre `VTuberLab.uproject`. Si utilizas un motor compilado desde fuentes, selecciona tu instalación con **Switch Unreal Engine version** o abre el proyecto directamente con su `UnrealEditor.exe`. La asociación `5.7` del descriptor corresponde a la rama; la versión validada es 5.7.4.

## Primera prueba

Pulsa **Play** en el mapa inicial. `VTuberLabGameMode` crea un componente de seguimiento Fake y escribe `VTuberLab: smoke=PASS` en Output Log tras dos segundos. Es una prueba de datos simulados: no muestra un avatar ni abre una webcam.

También puede ejecutarse sin interfaz:

```powershell
powershell -ExecutionPolicy Bypass -File Scripts/SmokeTest.ps1 -EngineRoot "D:\Epic\UE_5.7"
```

## Usar el plugin en otro proyecto

1. Copia `Plugins/VTuber_API` a la carpeta Plugins de tu proyecto C++.
2. Para avatares VRM, copia también `Plugins/VRM4U`.
3. Habilita los plugins y recompila con UE 5.7.4. Conserva Content, Data, ThirdParty, Resources y Shaders donde existan.
4. Añade `CameraTrackingComponent` a un actor y elige Fake para comenzar. Consume `OnFaceFrameUpdated` o `GetLatestFaceFrame` desde Blueprint/C++.
5. Para cámara, añade `WebcamCaptureComponent` al mismo actor, selecciona el dispositivo y configura la captura. HaarDebug es detección básica de rostro, no seguimiento facial completo.
6. Importa tu `.vrm` con VRM4U y conecta explícitamente los valores de tracking a huesos/morph targets mediante tu Animation Blueprint. El proyecto no implementa automáticamente esa conexión.

## Expresiones OpenSeeFace (continuación)

Ya se leen JawOpen, Smile y parpadeos independientes; los alias BlinkLeft/Right se sincronizan con BlinkL/R. La pérdida de señal libera la pose tras FaceLostHoldTime y la recalibración usa datos crudos. Sigue la [guía paso a paso](Docs/OpenSeeFace.md) para probarlo desde Blueprint.

## OpenSeeFace, UDP y MediaPipe

- Para OpenSeeFace, ejecutar el tracker externo por separado: [OpenSeeFace](https://github.com/emilianavt/OpenSeeFace). Sus modelos y entorno Python no están incluidos.
- Añadir `VTuberUDPReceiverComponent` al mismo actor que CameraTrackingComponent, configurar `ListenAddress=127.0.0.1`, `ListenPort=11573` y seleccionar `OpenSeeFaceUDP`. Configurar el emisor con ese destino/puerto.
- El proveedor de tracking actual interpreta **paquetes binarios de OpenSeeFace**. La compatibilidad con un tracker/cámara real no está validada en esta entrega.
- `Plugins/VTuber_API/vtuber_udp_Test.py` emite JSON. Sirve para probar recepción de mensajes y `TryParseLatestFaceFrame`; **no alimenta directamente el proveedor binario de CameraTrackingComponent**.
- `MediaPipeUDP` utiliza actualmente el mismo proveedor binario. No constituye una integración nativa con MediaPipe: necesita un adaptador de protocolo o implementar el proveedor correspondiente.
- El receptor original escucha por defecto en `0.0.0.0`; usa loopback para trabajo local. Para otro equipo, configura dirección y firewall según tu red.

## Dependencias y licencias

Los archivos de dependencias están incluidos en Git y fijados mediante SHA-256 en `dependencies.lock.json`. Ver [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) para procedencia y licencias. No se han incluido ejecutables auxiliares, DLL debug ni PDB de OpenCV.

## Estado y límites

- La migración original de los módulos VTuber_API y VRM4U compila en Editor Win64 Development con UE 5.7.4.
- Ver [VALIDATION.md](VALIDATION.md) para los resultados del proyecto de este repositorio.
- Persisten advertencias de APIs obsoletas de VRM4U y wrappers Windows/OpenCV.
- Pendientes: cámara real, importación/render de un avatar, tracking externo, Blueprints heredados y empaquetado Shipping. No se anuncia soporte probado para Linux/macOS, UE 5.3 u otras versiones.
- Una prueba anterior en editor completo sin interfaz quedó bloqueada durante el cierre. La prueba automatizada actual usa modo `-game` y un tiempo máximo de 180 segundos.

## Licencia del código propio

Se conservan los avisos originales de VTuber_API. Aún no se ha seleccionado una licencia de redistribución para el código propio de este repositorio; su publicación pública no concede por sí misma una licencia de uso general. Las dependencias mantienen sus licencias independientes.
