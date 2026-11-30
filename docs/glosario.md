# Glosario

Estas definiciones fijan el sentido de los términos utilizados en la documentación.
Las unidades y validaciones concretas pertenecen a los [contratos de API](api.md).

| Término | Significado en el SDK |
| --- | --- |
| Aplicación consumidora o anfitriona | Programa que enlaza la biblioteca y administra ventana, eventos, contexto, reloj y fuentes de datos. |
| ENC | *Electronic Navigational Chart*: cartografía náutica vectorial. En este SDK se leen celdas S-57. |
| Celda base | Archivo S-57 `.000` con una región cartográfica. Las actualizaciones numeradas se aplican sobre esa base. |
| Escena | Estado de una instancia `Viewer`: cartas decodificadas, cámara, presentación, capas e informes. |
| Mosaico | Composición de celdas según cobertura y escala para evitar superposiciones de información. |
| Presentación | Decisiones visuales: categorías, colores, símbolos, detalle, etiquetas y escala. En las cabeceras se usan `Presentation` y `PortrayalRule`. |
| S-52 | Especificación IHO de contenido y presentación para ECDIS. El SDK no implementa una biblioteca S-52 completa. |
| ECDIS | Sistema de información y visualización de cartas electrónicas sujeto a requisitos operativos y de conformidad. No es sinónimo de un visor ENC. |
| WGS84 | Referencia geográfica utilizada por las posiciones públicas; se expresan longitud y latitud en grados. |
| Antimeridiano | Línea de ±180° de longitud. En `Bounds`, `west > east` expresa una región que la cruza. |
| Píxel lógico | Unidad de entrada y disposición del mapa. Puede corresponder a varios píxeles físicos en una pantalla HiDPI. |
| Framebuffer / FBO | Destino físico del renderizado OpenGL. Un FBO permite usar un destino fuera de pantalla. |
| Contexto de compatibilidad | Contexto OpenGL de escritorio que ofrece las funciones utilizadas por el renderizador; un perfil core no las proporciona. |
| CCRP | *Consistent Common Reference Point*: referencia común del buque para la solución de posición, medidas relativas y presentación. |
| Crujía | Línea longitudinal central del buque. El desplazamiento transversal se mide desde ella. |
| Brazo de sensor / offset | Desplazamiento rígido entre el CCRP y la ubicación de una medición. Se obtiene restando dos coordenadas de instalación. |
| GNSS | Sistema global de navegación por satélite; una de las posibles fuentes de posición propia. |
| HDG | *Heading*: dirección de la proa respecto del norte verdadero. Orienta casco y sensores. |
| COG | *Course over ground*: dirección de la velocidad sobre el fondo. Puede diferir de HDG. |
| SOG | *Speed over ground*: magnitud de la velocidad sobre el fondo, en nudos. |
| ROT | *Rate of turn*: tasa de giro, en grados/minuto, positiva a estribor. |
| NU / HU | Norte arriba (*north-up*) y proa arriba (*head-up*). Modos de orientación de la carta. |
| Movimiento verdadero | Presentación en la que el buque se desplaza sobre la carta hasta que se reencuadra la vista. |
| AIS | Sistema de identificación automática. La API recibe informes ya decodificados por la aplicación. |
| Contacto radar | Blanco seguido por una fuente externa. Es distinto de los ecos que se presentan en el PPI. |
| PPI | *Plan Position Indicator*: representación radar en planta, con alcance y barrido. |
| Clutter | Retornos no deseados, por ejemplo de mar o lluvia. El generador de ejemplos puede simularlos; el SDK recibe los ecos resultantes. |
| CPA / TCPA | Distancia mínima calculada entre buques y tiempo hasta ella, bajo el modelo de velocidad constante. |
| APP-6 / MIL-STD-2525 | Familias de simbología militar. El SDK incorpora un catálogo naval de las ediciones D; [alcance y uso](simbologia-militar.md). |
| SIDC | Código de identificación de un símbolo militar. Su interpretación requiere conocer estándar y edición. |
| Afiliación | Identidad militar declarada, como amigo, neutral, desconocido u hostil; independiente de fuente y peligro de colisión. |
| Vector verdadero / relativo | Proyección de la velocidad de un contacto sobre el fondo / diferencia entre esa velocidad y la propia. |
| LRU | Política de caché que expulsa primero las entradas utilizadas menos recientemente. |
| Revisión de carga | Número que vincula una solicitud de `ChartStreamer` con su resultado e impide aplicar trabajo obsoleto. |
| ABI | Interfaz binaria de la biblioteca compilada. No se garantiza estabilidad entre versiones o toolchains. |
