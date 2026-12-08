# Dependencias de terceros

## VRM4U

Autor: ruyo / Haru. Versión v1.2026.12.06, paquete `VRM4U_5_7_20261207.zip` y recursos/contenido del mismo tag.

- https://github.com/ruyo/VRM4U/releases/tag/v1.2026.12.06
- Licencia MIT: `Plugins/VRM4U/LICENSE`.
- Assimp: `Plugins/VRM4U/LICENSE_assimp` y `Plugins/VRM4U/ThirdParty/assimp/LICENSE`.
- Se conservan los avisos de los headers y demás archivos del proveedor.
- No se modifican los fuentes de VRM4U; se compilan para el motor del usuario.

## OpenCV

Versión 4.12.0. Se incluyen los headers, `opencv_world4120.lib`, `opencv_world4120.dll` y `opencv_videoio_ffmpeg4120_64.dll` procedentes del plugin original. No se reconstruyeron esas bibliotecas en esta migración.

- Proyecto y fuente de la versión: https://github.com/opencv/opencv/tree/4.12.0
- Licencia: `Licenses/OpenCV-4.12.0-LICENSE.txt`.
- Avisos e instrucciones de FFmpeg del proveedor: `Licenses/OpenCV-FFmpeg-readme.txt`.
- Copyright y licencia LGPL de FFmpeg: `Licenses/OpenCV-FFmpeg-LICENSE.txt`.
- Clasificador Haar: `Plugins/VTuber_API/Data/haarcascade_frontalface_default.xml`; su aviso se conserva dentro del XML.
- OpenCV integra componentes adicionales; se conservan los avisos de sus headers. Consultar el fuente oficial y los avisos de FFmpeg antes de redistribuir un producto empaquetado.

## No distribuidos

Unreal Engine y Visual Studio deben instalarse por separado bajo sus respectivas condiciones. OpenSeeFace, MediaPipe, modelos de terceros y avatares personales no se incluyen. Cada avatar puede imponer condiciones propias de uso y redistribución.
