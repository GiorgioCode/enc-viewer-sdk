# Alcance, requisitos y limitaciones

ENC Viewer SDK es una biblioteca de visualización y consulta cartográfica. Puede
formar parte de una aplicación de navegación, análisis o simulación, pero no
proporciona por sí sola las funciones operativas ni la certificación de un ECDIS.
Esta guía reúne las condiciones que deben evaluarse antes de adoptar la biblioteca.

## Entorno de integración

| Componente | Requisito |
| --- | --- |
| Lenguaje y compilación | C++17 y CMake ≥ 3.16. Los presets incluidos requieren CMake ≥ 3.21. |
| Cartografía y reproyección | GDAL ≥ 3.0, controlador S57 y soporte GEOS. |
| Gráficos | OpenGL de escritorio ≥ 2.1 con funcionalidad de compatibilidad y GLU. |
| Ventana y eventos | A cargo de la aplicación. Los ejemplos utilizan GLFW ≥ 3.3. |
| Pruebas gráficas automatizadas | EGL/Mesa en Linux; no es una dependencia del SDK. |
| Distribución | Biblioteca estática, cabeceras y paquete CMake `EncSDK`; target `enc::viewer`. |

El repositorio incluye un workflow para GCC/Clang y Mesa en Linux y se ha validado
localmente en macOS con contexto OpenGL 2.1. Esto no equivale a una matriz exhaustiva
de controladores y plataformas. Windows y otros entornos requieren validación
específica. OpenGL ES, WebGL y los contextos de perfil core quedan fuera del contrato.

## Funciones y límites

| Área | Funciones disponibles | Límite que afecta a la integración |
| --- | --- | --- |
| S-57 | Catálogo de bases `.000`, DSID, cobertura, geometrías, atributos y actualizaciones contiguas mediante GDAL. | Sin descarga, catálogo remoto ni actualización automática. El inventario JSON no es una caché recargable. |
| Carga | Operaciones síncronas transaccionales y `ChartStreamer` en segundo plano. | Cancelación entre celdas; una lectura GDAL en curso termina antes de cancelarse. |
| Memoria | Caché LRU CPU por región. | El presupuesto estima entradas de caché, no la memoria total. Sin almacenamiento persistente ni motor cartográfico por teselas. |
| Presentación | Mosaico, categorías, escala, reglas por clase, símbolos por atributos, etiquetas y paleta día/noche. | Subconjunto propio; sin biblioteca S-52 ni presentación condicional completas. |
| Profundidad | Umbrales, contorno disponible igual o más profundo y resaltado básico de peligros. | Sin marea, calado, margen bajo quilla, vigilancia de derrota ni evaluación de seguridad de navegación. |
| Texto | Atlas incorporado: latín extendido, griego, cirílico y puntuación. | Sin composición tipográfica compleja, CJK ni escritura de derecha a izquierda. Los caracteres no incluidos usan un glifo sustituto. |
| Luces | Asociación por referencias o posición y sectores esquemáticos. | Una luz asociada por estructura en el modelo actual; sin períodos ni alcance luminoso físico. |
| Cámara | Equirectangular local y Mercator, giro y antimeridiano. | Mercator se limita a ±85.05112878°. Sin proyección polar; la cámara no constituye un motor geodésico de navegación. |
| GeoTIFF | RGB/RGBA, grises, paletas, transparencia y reproyección a WGS84. | Previsualización de hasta 2048 píxeles por lado. Las imágenes que cruzan el antimeridiano deben dividirse. |
| Radar | Un PPI con barrido, anillos y ecos WGS84 externos. | Sin adquisición de vídeo, protocolos, detección de blancos ni generación de mediciones en el SDK. |
| Contactos | AIS, radar y asociados; estados, selección, vectores, historial y CPA/TCPA local. | El seguimiento y la asociación proceden de la aplicación. Sin decodificación AIS/NMEA, ARPA ni gestión de alertas de puente. |
| Simbología militar | 51 entidades navales APP-6(D)/MIL-STD-2525D, siete afiliaciones, presente/previsto, SIDC v10 y respaldo genérico. | Subconjunto de superficie/subsuperficie; sin catálogos completos, ediciones E, modificadores, contextos de ejercicio ni gráficos multipunto. Ver [catálogo](catalogo-militar.md). |
| Buque propio | Dimensiones, CCRP, sensores, norte/proa arriba y predicción a SOG/ROT constantes. | Sin fusión, selección automática de sensores ni control de antigüedad de informes propios. Sin dinámica de timón, inercia o corriente. |
| Recursos gráficos | Renderizado en el framebuffer activo y liberación explícita. | Una instancia utiliza un contexto a la vez. La aplicación garantiza su identidad y su hilo. |
| API binaria | API C++17 con implementación privada. | Serie 0.x en evolución; sin ABI estable entre versiones, compiladores o dependencias. Sin API C ni bindings. |

CPA/TCPA utiliza una aproximación local de velocidad constante; el predictor de
buque propio utiliza un modelo cinemático sobre una esfera. Son herramientas de
presentación y análisis, con supuestos distintos de los de un sistema anticolisión
validado. Ver [contactos](contactos.md) y [predicción](buque-propio.md#prediccion).

## Responsabilidades de la aplicación

La aplicación proporciona el contexto y framebuffer, serializa las llamadas a
cada instancia, transforma la entrada a coordenadas locales del mapa y entrega
el tiempo de actualización. Sus adaptadores resuelven transporte, sincronización,
calidad y vigencia de los datos de sensores. También define la interfaz, las
políticas de alerta y la distribución de dependencias nativas.

Los generadores de costa radar, ruido, tráfico y GPS/AIS del repositorio pertenecen
a los [ejemplos](../examples/README.md). No forman parte del target instalable.
Las cartas incluidas son datos de prueba; su presencia no acredita aptitud para navegación.

Para comenzar, continuar con la [guía de integración](integracion.md). Las licencias
y la procedencia de datos se documentan en [avisos de terceros](../THIRD_PARTY_NOTICES.md).
