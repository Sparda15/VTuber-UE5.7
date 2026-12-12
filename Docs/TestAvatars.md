# Modelos de prueba 2D y 3D

Dos robots mínimos, creados con geometría básica de Unreal. No requieren descargar un personaje ni instalar Blender. Sirven para comprobar visualmente el mismo `FVTuberFaceFrame` en un personaje plano y otro con volumen.

## Abrir la galería

1. Compila VTuberLabEditor con `Scripts/Build.ps1`.
2. Abre `Content/VTuberTests/L_ExpressionGallery` en el editor.
3. Pulsa Play. La galería crea ambos robots y alterna cada tres segundos neutral, guiño/sonrisa y boca abierta/giro.

Las poses de esta demostración son sintéticas y repetibles. No abren la webcam ni prueban precisión facial.

## Assets reutilizables

- `/Game/VTuberTests/BP_TestPuppet2D`: marioneta plana, con roll en su plano y pequeños desplazamientos para yaw/pitch.
- `/Game/VTuberTests/BP_TestPuppet3D`: cabeza con volumen que usa yaw/pitch/roll.
- `/Game/VTuberTests/Materials/M_Flat` y `M_Soft`: materiales de color parametrizado.

Ambos heredan de `VTuberTestAvatar`. Arrástralos a otro nivel y conecta `CameraTrackingComponent.OnFaceFrameUpdated` a `ApplyTrackingFrame` en cada actor. Usan BlinkL/BlinkR para cerrar cada ojo, JawOpen para escalar la boca y Smile para ensancharla. Se conservan los componentes separados para que puedas inspeccionarlos y cambiar sus proporciones.

Son rigs de prueba hechos con componentes: **no son Live2D, modelos VRM ni skeletal meshes con morph targets**. Su propósito es verificar el transporte y la aplicación visual de expresiones antes de integrar un avatar completo.

## OpenSeeFace en directo

Con el tracker externo enviando paquetes binarios a `127.0.0.1:11573`, inicia el mapa con `-VTuberLive`:

```powershell
& "D:\Epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\VTuberLab.uproject" /Game/VTuberTests/L_ExpressionGallery -game -VTuberLive
```

Ambos robots reciben el evento del mismo componente CameraTracking. Unreal no abre la cámara en este modo. Detener el tracker devuelve la cara a su estado neutral.

## Reproducir capturas

```powershell
powershell -ExecutionPolicy Bypass -File Scripts/CaptureGallery.ps1 -EngineRoot "D:\Epic\UE_5.7"
```

Usa render GPU fuera de pantalla a 1600×900. Guarda `01_neutral.png`, `02_wink_smile.png` y `03_mouth_pose.png` en `artifacts/VTuberGallery`. Necesita GPU/RHI; `-nullrhi` no sirve para estas capturas. La primera ejecución puede tardar mientras compila shaders.

El script `Scripts/create_test_avatars.py` permite regenerar materiales, Blueprints y mapa dentro del editor, habilitando PythonScriptPlugin y EditorScriptingUtilities. La geometría está definida en `Source/VTuberLab/VTuberTestAvatar.cpp`.

### Panel de seguimiento en la galería

Con el proyecto compilado, ejecuta desde la raíz en Windows y adapta las rutas.

```powershell
python Scripts/LiveGallery.py --engine-root "D:\Epic\UE_5.7" --tracker "D:\OpenSeeFace\Binary\facetracker.exe" --panel
```

![Controles dentro de Unreal](Images/Panel.png)

1. Elige la cámara en el desplegable. Usa **Actualizar** si conectas o desconectas dispositivos. Puedes añadir `--camera-name "Nombre exacto"` para preseleccionar una cámara.
2. Elige resolución y FPS. Son valores solicitados al controlador. Si quieres ver la imagen de OpenSeeFace en una ventana aparte, marca la vista previa.
3. Pulsa **Iniciar**. Si el índice cambia al comprobar la selección, revisa la cámara y pulsa de nuevo.
4. Cuando aparezca **Rostro detectado**, mira al frente y pulsa **Calibrar postura neutra**.
5. Pulsa **Detener** antes de cambiar los ajustes. El panel gestiona su propio proceso de OpenSeeFace. Evita ejecutar otro emisor en el mismo puerto.

El panel forma parte del plugin y la galería lo muestra con `--panel`. El modo Play habitual sigue mostrando las poses de demostración.

### Iniciar ambos programas juntos en Windows

Con Python 3 y el proyecto compilado, ejecuta desde la raíz del repositorio lo siguiente, ajustando las rutas.

```powershell
python Scripts/LiveGallery.py --engine-root "D:\Epic\UE_5.7" --tracker "D:\OpenSeeFace\Binary\facetracker.exe"
```

Usa `--list-cameras` para consultar la lista de OpenSeeFace sin activar vídeo. La lista se ordena por nombre y conserva los índices originales. Con varias cámaras el lanzador pide elegir. Con una sola la selecciona automáticamente.

- Para recordar una cámara aunque cambie el orden, añade `--camera-name "Nombre exacto"` al comando. Si falta o hay dos con ese nombre, el lanzador se detiene.
- Para distinguir nombres repetidos usa `--camera 1` con el índice actual. Puede cambiar al reconectar dispositivos.
- Añade `--check` para validar las rutas y la selección sin abrir la cámara.

Mantén la consola abierta. Al cerrar el juego el lanzador detiene OpenSeeFace. La galería recibe los datos por UDP local. Evita abrir la misma cámara desde el componente de captura de Unreal a la vez.

### Captura directa desde Blueprints en Windows

En `WebcamCaptureComponent`, pulsa **Refresh Camera List**, elige **Camera Selection** y usa **Test Selected Camera** o **Start Capture**. Solo estas dos últimas acciones abren la cámara. La lista es temporal. Al refrescar se conserva la selección. Cuando DirectShow proporciona una ruta de dispositivo, el selector añade una huella de esa ruta para diferenciar cámaras iguales. Si cambia la ruta, vuelve a elegir el dispositivo.

La enumeración y la captura usan DirectShow. Se elimina el intento previo con MSMF porque los índices pueden diferir. Los controladores exclusivos de MSMF requieren otra vía de captura. Las selecciones antiguas con formato `índice - nombre` se resuelven por nombre único. Si un Blueprint escribía `CameraIndex`, cambia ese nodo por una asignación de `CameraSelection` usando `DisplayName` de la lista. El índice es ahora un resultado de la selección.
