# Guía de usuario de RookStudio

Esta guía describe cada página, ajuste y archivo de RookStudio: motores que juegan torneos, y el estudio de partidas
(bases de datos, notación, el árbol de aperturas, repertorios, Lichess y un asistente local). El [README](../README.md)
explica qué es el programa, dónde descargarlo y cómo compilarlo. En el programa, F1 abre esta guía junto a la página, en
la sección de lo que está bajo el ratón, en el idioma de la interfaz (consulte [La ayuda del
programa](#la-ayuda-del-programa)).

## Inicio rápido
<!-- en: quick-start 92353f2c -->

### Estudiar sus partidas
<!-- en: studying-your-games 9a78e41c -->

1. **Una base de datos.** En la barra lateral, *Bases de datos*, luego *Nueva base de datos*, con su nombre escrito en
   el sitio, e *Importar un archivo…*: un archivo PGN, o un archivo `.zst`, `.gz` o `.zip` que contenga uno (soltar un
   archivo sobre la página hace lo mismo). Las partidas llegan en segundo plano y luego se construye el árbol de
   aperturas de la base de datos.
2. **Una partida.** Un clic en una partida de la lista la muestra al lado; Intro o un doble clic la abre en el
   *Tablero*. Ctrl+O abre allí un archivo PGN, Ctrl+V pega una partida o una FEN.
3. **Un motor.** El análisis necesita un motor: con la biblioteca vacía, la pestaña *Análisis* ofrece descargar Gaia con
   un clic (consulte [Motores populares](#motores-populares)). A inicia y detiene el análisis de la posición, G analiza
   la partida entera (Alt+A y Alt+G en el Tablero de estudio).
4. **Sus notas.** Intro escribe un comentario tras la jugada, `!` y `?` ponen símbolos, una jugada distinta de la de la
   partida abre una variante, el botón derecho dibuja flechas y casillas; Ctrl+S guarda la partida en su base de datos.

### Su primer torneo
<!-- en: your-first-tournament 75e9a891 -->

1. **Motores.** En la barra de la izquierda, *Motores*, luego *Añadir…*, y elija el programa de un motor (un
   ejecutable UCI o WinBoard): se arranca una vez para leer su nombre y sus opciones. *Importar…* > *Una lista de
   motores…* toma los motores de otro programa (cutechess, Banksia, Arena, ChessGUI), *Importar…* > *Todos los
   motores de una carpeta…* todos los programas de una carpeta. *Comprobar* indica si un motor funciona.
2. **Nuevo torneo.** *Torneos* > *Nuevo torneo*. Elija un *Formato* en su lista (*Todos contra todos*,
   *Gauntlet*…) y un *Ritmo de juego* (*10+0.1* para una primera prueba), y deje las demás filas como están.
3. **Participantes.** Haga doble clic en los motores de la *Biblioteca*, junto a los participantes, o seleccione
   varios y pulse Intro.
4. **Iniciar.** El torneo se abre en su espacio de trabajo: *Vista general* para la clasificación y el tiempo
   restante, *Directo* para las partidas en juego.

El resumen, a la derecha de la configuración, indica cuántas partidas se jugarán y cuánto durarán, y qué fallaría (un
programa no encontrado, demasiados hilos, un libro que falta), cada cosa con un botón que la arregla.

### Probar una nueva versión de un motor
<!-- en: testing-a-new-version-of-an-engine 300dc828 -->

1. Añada ambas versiones a la biblioteca.
2. *Nuevo torneo*, *Formato*: *SPRT mejora [0, 3]* (¿gana fuerza la nueva versión?) o *SPRT no regresión [-5, 0]*
   (¿no es más débil?).
3. Elija la nueva versión como **A** y la antigua como **B**, un ritmo de juego corto (*10+0.1*) y, en *Aperturas*,
   un libro de posiciones equilibradas (EPD); luego, **Iniciar**.

El match se detiene solo en cuanto el SPRT decide: H1 aceptada (A es más fuerte, según los límites) o H0 aceptada (no
lo es). La *Vista general* muestra el Elo, el LLR y sus límites a medida que llegan las partidas. La configuración se
conserva: la próxima vez, elija la siguiente versión como A y pulse **Iniciar**, o haga clic en *Relanzar con…* en el
match terminado.

### Qué leer después
<!-- en: where-to-go-next d21be582 -->

- [Nuevo torneo](#nuevo-torneo): todos los ajustes, y [consejos](#consejos-para-los-ajustes) para elegirlos;
- [Un torneo en curso](#un-torneo-en-curso): qué muestran las pestañas, pausar, modificar un torneo mientras se
  juega;
- [Clasificaciones](#clasificaciones): una lista de rating sobre todas las partidas jugadas;
- [Bases de datos](#bases-de-datos), [el Tablero de estudio](#el-tablero-de-estudio), [la página
  Aperturas](#la-página-aperturas), [la página Lichess](#la-página-lichess) y [el asistente](#el-asistente) para sus
  propias partidas;
- [Vistas](#vistas): las páginas de la barra lateral, como las quiera;
- [Retransmisión](#retransmisión): las partidas en directo en una página web, en TLCV o en lichess;
- [Solución de problemas](#solución-de-problemas) cuando algo va mal, y el [Glosario](#glosario) para las palabras de
  los testers.

## La ventana
<!-- en: the-window 3a5230d4 -->

### Las páginas
<!-- en: the-pages ea448d7c -->

Una barra de navegación a la izquierda lleva a las páginas de la [vista](#vistas) mostrada, en su orden:

| Página | Contenido |
|---|---|
| Inicio | La partida que retomar, lo que se puede empezar, las partidas recientes, sus bases de datos, Lichess y lo que está en marcha: tarjetas de las páginas de la vista (consulte [La página Inicio](#la-página-inicio)) |
| Torneos | Lo que está en marcha y lo que requiere atención, la cola, los últimos torneos terminados, todos los torneos del perfil, *Nuevo torneo* |
| Tablero | Una partida o una posición de cualquier procedencia, analizada por un motor de la biblioteca; en una vista para estudiar, la notación escrita en su sitio (consulte [El Tablero de estudio](#el-tablero-de-estudio)) |
| Bases de datos | Sus bases de datos de partidas: importación, la lista de partidas, las búsquedas, los temas de las partidas, los textos de una base de datos, las tablas cruzadas de sus torneos, los dosieres de los jugadores y la lista de la FIDE |
| Aperturas | Sus repertorios, su cobertura y sus huecos |
| Entrenamiento | El repaso del día, los ejercicios de Lichess, sus errores como ejercicios, adivinar las jugadas, finales contra las tablas, mates, visión del tablero (consulte [La página Entrenamiento](#la-página-entrenamiento)) |
| Jugar | Una partida contra un motor de la biblioteca o un rival de estilo humano con la fuerza que elija, con sus aperturas, un ritmo de juego, las reglas del ajedrez o las de una variante; un torneo propio entre motores; y sus partidas en Lichess, todas jugadas en la página Tablero (consulte [La página Jugar](#la-página-jugar)) |
| Lichess | Su cuenta de Lichess, las partidas de un jugador, las retransmisiones oficiales, lo que el análisis puede consultar a Lichess |
| Motores | La biblioteca de motores: opciones, comprobaciones, grupos, Elo de referencia, importación de las listas de otros programas, los motores populares |
| Libros | La biblioteca de libros de aperturas, y las aperturas de cada libro con lo que tienen de malo |
| Suites | Suites de tests (STS, WAC, ERET…): motores frente a las posiciones de un archivo EPD |
| Clasificaciones | Una lista de rating sobre todas las partidas de todos los torneos |
| Registro | La salida propia de fastchess y los mensajes del programa, e *Informar de un problema…* |
| Ajustes | Idioma, tema, tamaño de la interfaz, notificaciones, la apariencia de los tableros, las vistas, el asistente, las carpetas del perfil y de torneos, las máquinas remotas, el token de lichess, la versión, la forma en que se dibuja la ventana: primero las secciones de las páginas de la vista, las demás en *Otros ajustes* |

Un clic en el logotipo de arriba de la barra lateral la pliega, para tener más espacio: queda una franja estrecha con
un logotipo pequeño, y la página ocupa el ancho liberado. Un clic en la franja la despliega.
<kbd>Ctrl</kbd>+<kbd>B</kbd> hace las dos cosas, y Ctrl+K ofrece *Plegar la barra lateral* o *Desplegar la barra
lateral*. Plegada, las páginas siguen al alcance de sus teclas y de Ctrl+K, y un punto bajo el logotipo pequeño indica
que está en marcha algo que muestran los botones de la barra (el análisis del Tablero, las partidas de los torneos): su
descripción emergente dice qué. La barra queda como la dejó en el siguiente inicio, en todas las vistas; la pantalla
grande no tiene barra.

### Vistas
<!-- en: views 9c72e404 -->

Una vista es un conjunto de páginas a su medida: hasta tres, cada una con su nombre, su icono y su color, que se cambian
en lo alto de la barra lateral. Cada vista tiene allí su botón, relleno para la vista mostrada, y el nombre de la vista
mostrada se escribe debajo de ellos; un clic en un botón, o de Ctrl+1 a Ctrl+3, muestra esa vista, en la página en la
que estaba. Con una sola vista, el selector desaparece.

El primer inicio ofrece tres: *Pruebas* (Torneos, Motores, Libros, Tablero, Suites, Clasificaciones, Registro),
*Estudio* (Inicio, Tablero, Bases de datos, Aperturas, Entrenamiento, Jugar, Lichess, Motores) y *Todo* (todas las
páginas). Ajustes está en todas las vistas. Una página que llega con una versión nueva no se añade sola a una vista que
ya tiene: la página Inicio la ofrece una vez (consulte [La página Entrenamiento](#la-página-entrenamiento) y [La
página Jugar](#la-página-jugar)).

*Editar las vistas* abre la hoja de las vistas en lugar de la página: *Ajustes* > *Vistas*, ⋯ bajo el selector, un clic
derecho en un botón (la hoja se abre en su vista), o *Editar las vistas…* en Ctrl+K. Contiene:

- las vistas, en el orden de Ctrl+1 a Ctrl+3 (*Subir*, *Bajar*), *Nueva vista* (tres como máximo) y *Eliminar esta
  vista*;
- la vista elegida: su nombre (corto: se escribe bajo el selector), su icono entre doce, su color entre seis;
- su Tablero: *Para estudiar* (la notación escrita en su sitio, las flechas y casillas, las pestañas Árbol, Referencias
  y Preguntas: consulte [El Tablero de estudio](#el-tablero-de-estudio)) o *Para analizar con motores* (el Tablero de
  quienes prueban motores, tal como era);
- sus páginas, marcadas, en el orden de la barra lateral (↑ y ↓ junto a cada una la mueven; Ajustes queda la última);
  una página puede estar en varias vistas, y *también: …* nombra las demás;
- la barra lateral, tal como se verá.

Todo se ve en la barra lateral al momento. Ctrl+Z deshace cada cambio mientras la hoja está abierta, Intro guarda los
cambios, Esc deja las vistas como estaban. *Restaurar las vistas propuestas* recupera las tres del primer inicio.

Ctrl+K lista todas las páginas con la vista en la que se abren: elegir una página de otra vista cambia a esa vista. Una
página que no está en ninguna vista (un aviso puede llevar a ella) se abre en la vista mostrada, con *Añadirla a …*.

### El primer inicio
<!-- en: the-first-start 18171dec -->

En el primer inicio, RookStudio pregunta:

- el idioma de la interfaz;
- qué quiere hacer: las vistas propuestas, cada una marcada o no (*Pruebas*, *Estudio*, *Todo*), y cuál se muestra
  primero;
- cuando hay un perfil de fastchess-gui en la máquina, si copiarlo: sus motores, libros, torneos y ajustes.
  fastchess-gui se queda como está y puede seguir funcionando a su lado; *Empezar sin él* no lo toca.

Todo se puede cambiar después en *Ajustes* > *Vistas*.

### La ayuda del programa
<!-- en: help-in-the-program c08dbff5 -->

- **Descripciones emergentes.** Deje el ratón sobre un control para ver qué hace. La descripción emergente de un
  control que esta guía explica más a fondo termina con *F1: más en la guía*.
- **F1** abre esta guía en un panel a la derecha de la página, en la sección de lo que está bajo el ratón (una fila de
  la configuración, una tarjeta de la página Torneos, una pestaña, una columna de la clasificación); si no hay nada bajo
  el ratón, en la sección del último panel en el que se hizo clic, y si no, en la de la página. El **?** redondo junto
  al título de una página abre la sección de esa página. F1 otra vez, o Esc en el panel, lo cierra.
- **El panel de la guía** muestra una sección con sus subsecciones, y la página de al lado sigue funcionando: puede
  leer la explicación mientras cambia el ajuste. Su cabecera tiene *Atrás* y *Adelante* (también Alt+Izquierda y
  Alt+Derecha, o los botones laterales del ratón), *Índice* (todas las secciones), el campo de búsqueda (Ctrl+F en
  el panel) y *Abrir en el navegador* (esta guía en GitHub, para la versión en uso). La búsqueda encuentra todas las
  palabras escritas, en cualquier orden, sin distinguir mayúsculas ni acentos; los títulos van primero, y las
  coincidencias se resaltan. Los enlaces a otras secciones se abren en el panel, los enlaces a páginas web en el
  navegador, y un bloque de código tiene *Copiar*. Arrastre el borde izquierdo del panel para ensancharlo; su anchura
  se conserva.
- **Idiomas.** La guía está integrada en el programa, en todos los idiomas de la interfaz, y corresponde a la versión
  en uso; no se descarga nada de la red. Una sección cuya traducción falta o es más antigua que el texto en inglés se
  muestra en inglés, con una línea que lo indica. Los archivos comprimidos de cada versión también la incluyen
  (`guide.md`, y `guide.<language>.md` para cada traducción).
- **Ctrl+K**, la paleta de comandos, encuentra las secciones de la guía por sus títulos (*Guía: …*), y *Buscar «…»
  en la guía* busca en ella lo que se ha escrito.
- **Mensajes.** Un problema que el programa notifica nombra el motor, el archivo o el recurso, con su solución a
  mano; un **?** a su lado abre su entrada en [Solución de problemas](#solución-de-problemas).
- **Primeros pasos.** Hasta que se inicia un primer torneo, la página Torneos muestra los pasos del [Inicio
  rápido](#inicio-rápido), cada uno con su botón, marcado una vez hecho; *Ocultar* los quita de la vista.
- [Informe de un problema](#informar-de-un-problema) cuando el programa no haga lo que debería.

### La paleta de comandos
<!-- en: the-command-palette 14590459 -->

**Ctrl+K** abre la paleta de comandos: las páginas y pestañas, los motores de la biblioteca (abre su ficha), los libros,
los torneos de la página Torneos, las secciones de la guía y las acciones posibles en ese momento (*Pausa*, *Reanudar*,
*Pausar todo*, *Detener*, *Iniciar*, *Añadir a la cola*, *Relanzar … con…*, las entradas de *Importar…*, *Comprobar los
no comprobados*, *Exportar para una lista de rating…*, *Copiar* la clasificación, *Copiar la versión*, *Informar de un
problema…*, los colores del tablero y los juegos de piezas, los sonidos de las jugadas activados o desactivados…). Las
mayúsculas no importan y las letras escritas no tienen por qué ser contiguas («lr» encuentra *Lista de rating*); los
nombres que empiezan por ellas, o que tienen una palabra que empieza por ellas, van primero. Arriba y Abajo eligen,
Intro ejecuta, Esc cierra; Ctrl+K no abre la paleta mientras se escribe en un campo de texto.

### Idioma, tema y tamaño
<!-- en: language-theme-and-size 954fe416 -->

La interfaz está en inglés, francés, alemán, español, italiano, portugués de Brasil, ruso o chino simplificado. Al
iniciar sigue el primer idioma preferido del sistema (inglés si no hay traducción para él); se puede forzar en
**Ajustes**. El chino usa una fuente del sistema: Microsoft YaHei en Windows, Noto Sans CJK o WenQuanYi en Linux. El
tema es claro salvo que se elija el oscuro, o el del sistema, en **Ajustes**.

Las traducciones al español, italiano, portugués, ruso y chino son nuevas: las correcciones de jugadores de esos
idiomas son bienvenidas. Las de la interfaz son simples archivos `.po` en `gui/i18n`, que abren Poedit y programas
similares; las de esta guía son `docs/guide.<language>.md`.

Las páginas usan toda la ventana, sea cual sea su tamaño: los tableros de la pestaña Directo crecen con ella, el
formulario de nuevo torneo se divide en dos columnas en una ventana ancha, y la lista de las páginas Motores, Libros y
Clasificaciones puede ensancharse arrastrando su borde derecho. Todo (texto, botones, tableros) puede además hacerse
más grande o más pequeño, del 80 al 250 %: **Ajustes** > Tamaño de la interfaz, o Ctrl + rueda del ratón, Ctrl + y
Ctrl -, y Ctrl 0 para volver al 100 %. F11 pone la ventana a pantalla completa, y la devuelve a su tamaño.

Una insignia en la pestaña *Directo* y en el botón *Torneos* da el número de partidas en curso. Un campo numérico
acepta aritmética: `40*60`, `15+10`, con `+ - * /` y paréntesis, calculada al pulsar Intro o al salir del campo; Esc
devuelve al campo su valor anterior.

### Los tableros y sus botones
<!-- en: boards-and-their-buttons 1ed997f4 -->

Bajo cada tablero que muestra una partida (la reproducción de la pestaña *Partidas*, la partida en primer plano en
*Directo*, un tablero separado, la página Tablero), una fila de botones pequeños va a la posición inicial, a la
jugada anterior, a la siguiente y a la última, y gira el tablero; sus descripciones emergentes indican las teclas, que
hacen lo mismo: ← → Inicio Fin, y F para girar. Quien prefiera las teclas puede ocultar los botones con **Ajustes** >
*Apariencia* > *Botones de navegación bajo los tableros*, con un clic derecho sobre ellos o con la paleta de comandos
(*Ocultar los botones de navegación bajo los tableros*, y *Mostrar…* para recuperarlos). La rueda del ratón sobre una
lista de jugadas desplaza la lista, nunca las jugadas. **A** en cualquier tablero abre su posición en la página
[Tablero](#tablero) y la analiza.

### Versión y nuevas versiones
<!-- en: version-and-new-versions 33e764fb -->

La versión está en el título de la ventana y en **Ajustes**, cuyo *Copiar* la pone en el portapapeles junto con el
sistema, para un informe de error.

RookStudio puede actualizarse solo. El primer inicio pregunta qué hacer con las nuevas versiones, y **Ajustes** permite
cambiarlo:

- *No buscar nunca nuevas versiones*, la elección inicial: no se pregunta nada a GitHub;
- *Avisarme cuando salga una versión nueva*: al iniciar, una vez al día como máximo, se pregunta a GitHub por la última
  versión publicada. Cuando es más reciente, la página de inicio lo dice, con *Actualizar* y su tamaño, *Novedades* (sus
  notas) y *Ocultar* (hasta la próxima versión);
- *Descargar las nuevas versiones e instalarlas al salir*: ningún clic.

*Buscar una nueva versión*, en **Ajustes** y en Ctrl+K, pregunta al momento, sea cual sea la elección. La pregunta a
GitHub no contiene nada sobre usted.

*Actualizar* descarga la versión en segundo plano, con su progreso; puede cambiar de página y seguir trabajando. Tras un
corte, *Reanudar* continúa donde se detuvo. El archivo se comprueba antes de descomprimirlo: debe ser aquel con el que
se firmó la versión de RookStudio; si no, no se instala nada. Después, *Reiniciar ahora* la instala, o simplemente
cierre RookStudio.

Nunca se interrumpe nada: un torneo en curso, la partida del bot de Lichess u otra ventana de RookStudio aplazan la
instalación, y el aviso dice a qué espera. Durante sus partidas en directo en línea no se muestra ni se descarga nada;
un punto en *Ajustes* indica que hay una versión disponible.

Solo se reemplazan los archivos del programa. Su perfil, sus bases y todo lo que haya puesto en la carpeta de RookStudio
(el `data` del modo portátil, motores, libros) no se tocan. La versión anterior se conserva hasta la próxima
actualización: *Volver a la…*, en **Ajustes**, reinicia con ella. Una instalación cortada a medias (la corriente, un
fallo) se termina en el siguiente inicio.

Donde RookStudio no puede reemplazarse, dice por qué y ofrece la *Página de descarga*: una carpeta protegida por el
sistema (`C:\Program Files`), o en macOS una aplicación que sigue donde se descargó y que primero hay que mover a
*Aplicaciones*. Un RookStudio compilado desde sus fuentes, o instalado por un gestor de paquetes, se actualiza como se
instaló.

### Informar de un problema
<!-- en: reporting-a-problem 9ce2c705 -->

*Informar de un problema…* (en **Ajustes**, en la página **Registro**, en la paleta de comandos) muestra lo que se
enviaría antes de que salga nada: la versión, el sistema (sistema operativo, procesador, memoria, tarjeta gráfica y
controlador) y las últimas líneas del registro, cada cosa con su casilla, y una imagen de la ventana tal como estaba
cuando lo pidió. La imagen queda fuera mientras no diga *Sí*: arrastre para una flecha, un círculo, una parte que
ocultar o la parte que conservar, haga clic para una palabra; lo que se oculta ya no está en la imagen, y no bajo un
rectángulo que se pudiera levantar, y Ctrl+Z quita la última marca.

*Abrir el informe en GitHub* abre una nueva incidencia en el navegador, a partir del formulario de informe de errores,
ya rellenada. GitHub no acepta imágenes de un programa: está en el portapapeles, y usted la pega en el texto (Ctrl+V).
Lea el informe antes de enviarlo, quite lo que no quiera mostrar (rutas, nombres de motores) y explique qué hizo, qué
esperaba y qué ocurrió. El programa no envía nada por sí mismo. El mensaje de un fallo al iniciar abre el mismo
formulario, sin imagen. Las ideas van al mismo sitio: *New issue*, *Idea*.

### Tamaño y posición de la ventana
<!-- en: window-size-and-place 892d41c4 -->

La ventana se abre como se dejó: su tamaño, su posición en las pantallas, maximizada o no. Cuando la pantalla en la
que estaba ya no está (un monitor desconectado), se abre en el centro de la principal; cuando su tamaño ya no cabe en
la pantalla (una resolución menor), con el tamaño por defecto. Los paneles sacados de ella, como un tablero separado,
también vuelven a donde estaban (`layout.ini`), y a la ventana cuando su pantalla ya no está. Wayland no permite que
un programa elija la posición de su ventana: allí solo se recuperan el tamaño y el estado maximizado.

### Cómo se dibuja la ventana
<!-- en: drawing-the-window caff7bef -->

La ventana se dibuja con OpenGL 3.2. Donde no lo hay (una máquina virtual sin aceleración 3D, un escritorio remoto, un
servidor antiguo), el programa la dibuja en su lugar con el renderizador propio de SDL: Direct3D 11 en Windows,
OpenGL 2.1, o solo el procesador. El registro dice cuál, y por qué no se usó OpenGL; **Ajustes** > Renderizado
también lo muestra, con el nombre de la tarjeta gráfica cuando dibuja OpenGL. *Renderizado por software*, ahí (o
`--software` en la línea de comandos, para un solo inicio), hace que el procesador dibuje la ventana desde el próximo
inicio, para un controlador gráfico que falla o se cuelga. Usa más tiempo de procesador, solo vuelve a dibujar lo que
cambia (y lo que se mueve, como los relojes, 15 veces por segundo en lugar de 30 mientras el ratón y el teclado están
quietos), dibuja esquinas rectas, y los paneles del espacio de trabajo flotan dentro de la ventana principal en lugar
de ir a otra pantalla. En Wayland (y en macOS) la imagen del procesador se sigue mostrando a través del controlador
gráfico; si no lo hay, inicie el programa con `SDL_VIDEODRIVER=x11`. Cuando ninguna forma de dibujar funciona, un
mensaje lo indica antes de que el programa termine.

### Apariencia
<!-- en: appearance 0cb39a56 -->

**Ajustes** > *Apariencia* elige el aspecto de todos los tableros del programa (el mosaico en directo y la partida
seguida, los tableros separados, la pantalla grande, una partida reproducida en *Partidas*, la pestaña *Aperturas*,
las aperturas de un libro), con un pequeño tablero junto a las opciones que las muestra:

![Ajustes > Apariencia: el tablero marrón y las piezas Celtic](screenshots/appearance.png)

- **Tablero**: los colores de las casillas, para el tema claro y para el tema oscuro por separado (se dibuja el
  tablero del tema en uso). Un esquema predefinido (*Gris azulado*, los colores de las versiones anteriores;
  *Marrón*; *Azul*; *Verde*; *Gris*), o *Personalizado*: un clic en *Casillas claras*, *Casillas oscuras* o *Última
  jugada* abre un selector de color, y cambiar un color convierte el tablero en uno personalizado a partir de los
  colores que tenía. *Última jugada* se superpone a las dos casillas de la última jugada, con una transparencia que
  deja ver el color de la casilla.
- **Piezas**: un juego integrado en el programa (*Cburnett*, el predeterminado; *Chessnut*; *Celtic*; *Fantasy*;
  *Merida*; sus autores y licencias en la descripción emergente y en `ATTRIBUTION.md`), o *Su propia carpeta…*: una
  carpeta de 12 imágenes SVG llamadas `wK.svg`, `wQ.svg`, `wR.svg`, `wB.svg`, `wN.svg`, `wP.svg` y `bK.svg` … `bP.svg`
  (rey, dama, torre, alfil, caballo y peón, blancos y negros). Las imágenes se dibujan con nanosvg, como las integradas:
  formas simples, rellenos, trazos y degradados; sin texto, filtros ni imágenes incrustadas. Cuando un archivo falta,
  ocupa más de 1 MB o no es una imagen que se pueda dibujar, la página dice cuál y por qué, mientras tanto se dibujan
  las piezas por defecto, y *Volver a leer* lee la carpeta una vez arreglados los archivos. La página web de la
  retransmisión conserva las piezas por defecto.
- **Sonidos de las jugadas** (desactivados por defecto): *Un sonido por cada jugada* reproduce un golpe corto en cada
  jugada de la partida seguida, en *Directo* y en la pantalla grande, y uno más pesado en una captura; no en todas
  las partidas del mosaico. *Volumen*, y *Probar una jugada* / *Probar una captura* para oírlos. Los sonidos los
  genera el programa (ningún archivo de sonido); el dispositivo de sonido solo se abre mientras están activados, y
  cuando no hay ninguno el registro dice por qué y el programa permanece en silencio. En una vista para estudiar, una
  tabla de sonidos y lugares ocupa su lugar (consulte [Sonidos en sus partidas](#sonidos-en-sus-partidas)).

- **Figuras en la notación** (activado por defecto): las jugadas de la página Tablero, en su lista de jugadas y en las
  líneas de su análisis, se escriben con las piezas del juego elegido arriba (Nf3 pasa a ser un caballo y f3);
  desactivado, con letras.
- **Logotipos** (desactivado por defecto): *Los logotipos de los motores en Directo y en la pantalla grande* dibuja el
  logo de cada motor, elegido en su ficha (ver más abajo), junto a su nombre en *Directo*, en sus tarjetas y en la
  pantalla grande; desactivado, solo los nombres. La página web de la retransmisión los muestra en cualquier caso.

La paleta de comandos también tiene estas opciones (*Colores del tablero: Marrón*, *Piezas: Celtic*, *Activar los
sonidos de las jugadas*, *Mostrar los logotipos de los motores*…). Se guardan en `settings.json`, en el perfil; en el
modo portátil, la carpeta de piezas se guarda relativa a la carpeta del programa.

**Logos de los motores**: la ficha de un motor en la página **Motores** tiene *Logo* > *Elegir…*, una imagen PNG, JPEG o
SVG de 2 MB como máximo (4096 píxeles de lado como máximo), mostrada junto al nombre del motor en *Directo* y en la
pantalla grande cuando *Logotipos* está activado (arriba), y en la página web de la retransmisión. La imagen se copia en
la carpeta `logos` del perfil, así que el original puede moverse o borrarse y el perfil trasladarse entero; *Quitar* la
retira (y su copia, salvo que otro motor la tenga). El logo puede cambiarse mientras el motor juega. Mientras los
logotipos estén desactivados, la ficha lo dice, con *Mostrar los logotipos*.

### El aspecto del tablero y la entrada de jugadas
<!-- en: the-boards-display-and-input a1fb9c8e -->

En una vista para estudiar, *Apariencia* tiene las opciones propias del espacio Ajedrez para sus tableros (el Tablero
de estudio, las partidas jugadas en él, la presentación de una lista); los tableros del espacio Motores conservan sus
coordenadas en las casillas, y su entrada:

- **Coordenadas**: *Ninguna*, *En las casillas* (como antes) o *Alrededor del tablero*, las letras debajo de él y las
  cifras a su izquierda, con el tablero un poco más pequeño para dejarles sitio.
- **Barra de evaluación**: *Junto al tablero* (por defecto) u *Oculta*. La barra a la izquierda del Tablero muestra la
  evaluación del análisis, si no la de la última jugada que la tenga; oculta, su espacio pasa al tablero, y la pestaña
  Análisis, el gráfico y las flechas se quedan como están. Un clic derecho en la barra ofrece *Ocultar la barra de
  evaluación*, y Ctrl+K tiene *Ocultar la barra de evaluación* y *Mostrar la barra de evaluación*; recién ocultada, una
  línea bajo el tablero dice cómo volver a mostrarla, hasta la jugada siguiente. El Tablero del espacio Motores conserva
  su barra.
- **Jugadas**: una pieza se desliza hasta su casilla, *Sin animación*, *Rápido*, *Normal* (por defecto) o *Lento*: las
  jugadas hechas, las jugadas recorridas con las flechas, las del rival. Una pieza soltada con el ratón no vuelve a
  deslizarse.
- **Entrada**: *Basta un clic* juega, con un clic sobre ella, una pieza que tiene una sola jugada legal, y lleva a una
  casilla, con un clic sobre la casilla, la única pieza que puede llegar a ella. *Promover siempre a dama* convierte en
  dama un peón que llega a la última fila; con Alt pulsada al soltarlo se ofrecen las demás piezas. Ambas están
  desactivadas al principio.
- **Tablero**: tres tableros con veta junto a los colores lisos, *Madera clara*, *Nogal* y *Mármol*; la veta la dibuja
  el programa, así que no lleva ninguna imagen.
- **Notación**: las jugadas en *La fuente de la interfaz*, *Con serifas* (una fuente con serifas del sistema: DejaVu
  Serif, Noto Serif o Liberation Serif en Linux, Georgia o Times en Windows y macOS; sin ninguna, se usa la fuente de la
  interfaz, y la página lo dice) o *Ancho fijo*; al 90, 100, 115 o 130 % del tamaño de la interfaz; y sus piezas como
  las *Figuras* del juego, *Las letras de la interfaz*, o las letras de otro idioma (inglés K Q R B N, alemán K D T L
  S, francés R D T F C…), para leer un libro escrito en él. El PGN conserva las letras inglesas. *Diagramas*: los
  pequeños tableros en la notación, después de *Las marcadas*, después de estas y de los momentos clave de la revisión,
  o *Ninguno* (consulte [Las herramientas del comentarista](#las-herramientas-del-comentarista)).
- **Ortografía**: los diccionarios de los idiomas de los comentarios, cada uno con su tamaño y su licencia, que se
  descargan o se quitan aquí (consulte [Las herramientas del comentarista](#las-herramientas-del-comentarista)).

Cada opción se ve enseguida en el pequeño tablero de al lado y en la página Tablero.

### Sonidos en sus partidas
<!-- en: sounds-in-your-games 56ad76a2 -->

En una vista para estudiar, *Apariencia* > *Sonidos* reemplaza la línea de los sonidos de las jugadas por una tabla.
*Sonidos en sus partidas* los activa (desactivados al principio), con su *Volumen*; luego cada sonido se marca donde se
oye:

- los sonidos: *Una jugada* (un golpe), *Una captura* (más pesado), *Un jaque* (más seco), *El reloj con poco tiempo*
  (dos tics, una vez por partida, por debajo de una décima parte de su tiempo o de diez segundos; ni con un tiempo fijo
  por jugada, ni sin reloj) y *El final de la partida* (dos notas suaves descendentes); *Probar* reproduce cada uno;
- los lugares: *Directo, pantalla grande* (la partida seguida, como antes, y la partida de una retransmisión seguida en
  el Tablero), *Tablero de estudio* (las jugadas hechas y las recorridas hacia delante; desactivado al principio),
  *Contra un motor*, *En Lichess* y *Entrenamiento*.

Una jugada reproduce el más fuerte de sus sonidos que esté marcado: el final, un jaque, una captura, una jugada. *Un
sonido cuando el análisis da un vuelco* reproduce dos notas ascendentes cuando el análisis del Tablero de estudio cambia
un peón o más, o encuentra un mate, para que usted levante la vista a tiempo; nunca durante una partida. Los sonidos los
genera el programa; sin dispositivo de sonido, el registro dice por qué y el programa permanece en silencio. El
micrófono que escucha una lección también se elige ahí, en la fila *Micrófono* bajo la tabla: consulte [Una lección
grabada en el tablero](#una-lección-grabada-en-el-tablero). La última fila de la tabla, en cambio, anuncia las jugadas
en voz alta: consulte [Las jugadas anunciadas en voz alta](#las-jugadas-anunciadas-en-voz-alta).

### Las jugadas anunciadas en voz alta
<!-- en: the-moves-said-aloud bad77f5d -->

La voz anuncia las jugadas, para que una partida pueda seguirse sin mirar la pantalla: en un tablero electrónico, en una
partida a ciegas, desde el otro lado de la habitación. En *Apariencia* > *Sonidos*, la fila *Las jugadas anunciadas en
voz alta* bajo la tabla de los sonidos se marca donde la voz habla (sin marcar en ningún sitio al principio): *Directo,
pantalla grande*, *Tablero de estudio*, *Contra un motor*, *En Lichess* y *Entrenamiento*. *Sonidos en sus partidas*
debe estar activado; la voz sigue su *Volumen*, y una jugada anunciada sustituye a su sonido. *Probar* anuncia una
jugada tal como la oirá. <kbd>Ctrl</kbd>+<kbd>K</kbd> *Anunciar las jugadas en voz alta* marca o desmarca la fila del
lugar en el que está (en el Tablero durante una partida contra un motor: *Contra un motor*), y activa los sonidos si
estaban desactivados.

Una jugada se anuncia como la dicen los jugadores, en el idioma de la interfaz: una pieza, su captura, su casilla
(«Caballo toma e5, jaque»), la columna o la fila de la pieza cuando dos de ellas podrían ir allí («Torre uno a3»); un
peón solo por su casilla («e4»), por su columna cuando captura («d toma e5»); «Enroque corto», «Enroque largo»; una promoción, su casilla y luego la
pieza («e8, dama»); la captura al paso («d toma e6, al paso»); luego «jaque» o «jaque mate». Las letras de las casillas
se dicen por su nombre: «e cinco» en español, «ee five» en inglés. Nunca una evaluación, una amenaza o un consejo: solo
lo que muestra el tablero.

La tarjeta junto a la tabla, *La voz de las jugadas*:

- *La voz*: *Hombre* (por defecto) o *Mujer*; <kbd>Ctrl</kbd>+<kbd>K</kbd> *La voz: hombre*, *La voz: mujer*.
- *Qué se anuncia*: *La jugada del rival* (por defecto: la suya, la acaba de hacer usted) o *Las jugadas de ambos
  bandos*, la suya anunciada al hacerla, para las partidas a ciegas.
- *El final* (marcado): el resultado y su motivo cuando termina una partida: «Las negras abandonan. Ganan las blancas.»,
  «Tablas por repetición.»
- *El reloj* (marcado): su reloj, en una partida contra un motor o en Lichess: «Le queda un minuto» cuando baja de un
  minuto (en una partida que empezó con más), luego «Diez segundos»; cada aviso una vez, y de nuevo después de que un
  incremento haya devuelto el reloj por encima del doble. Sustituyen a los dos tics de *El reloj con poco tiempo*.
- *Lo que oirá*: la jugada que anuncia *Probar*, con las palabras y la voz elegidas.
- El idioma: el de la interfaz. Un idioma cuya voz no ha escuchado aún nadie que lo hable lo indica, *aún sin comprobar
  de oído*, junto a la voz, hasta que alguien lo haga.

Dónde habla, cada lugar solo cuando su casilla está marcada:

- *Contra un motor* (las partidas de la página Jugar, también las de un torneo): la jugada del motor en cuanto se juega,
  antes de que usted la haga por el motor en un tablero electrónico, cuya tarjeta dice entonces lo que se anunció, con
  *Anunciar otra vez*. También la suya con *Las jugadas de ambos bandos*. El final, y su reloj.
- *En Lichess*: las jugadas de su rival (también las suyas con ambos bandos), su reloj y el final; nada más, nunca (el
  juego limpio no cambia).
- *Directo, pantalla grande*: cada jugada de la partida seguida, a medida que llega, en *Directo*, en la pantalla grande
  y en la partida de una retransmisión seguida en el Tablero.
- *Tablero de estudio*: las jugadas hechas, y las recorridas hacia delante una a una. En el Tablero, una serie de
  jugadas (una flecha mantenida pulsada, la rueda: una jugada menos de un tercio de segundo después de la anterior) no
  anuncia nada, y corta la frase que se está diciendo.
- *Entrenamiento*: las jugadas del rival en los ejercicios, también los de sus errores, las del motor en una partida a
  ciegas de la [visión del tablero](#visión-del-tablero); también las suyas con ambos bandos.

Una frase se oye entera: una nueva, mientras se dice otra, espera a que termine, solo la más reciente, para que la voz
nunca vaya más de una jugada por detrás del tablero. <kbd>Alt</kbd>+<kbd>S</kbd> en el Tablero
(<kbd>Ctrl</kbd>+<kbd>K</kbd> *Anunciar otra vez la última jugada*) vuelve a anunciar al instante la última jugada del
tablero. Cuando las jugadas se anuncian, la tarjeta de la partida lo indica («Las jugadas del motor anunciadas en voz
alta, una voz de hombre») con un enlace a *Ajustes* › *Sonidos*, y la franja del jugador encima del tablero muestra las
palabras dichas junto a la jugada.

Una partida de una de las variantes de Lichess (revuelta, tres jaques…) no se anuncia: sus jugadas conservan sus
sonidos, pues una pieza colocada no tiene palabras. Las voces vienen con RookStudio: una de hombre y una de mujer en
cada uno de los ocho idiomas de la interfaz, hechas una vez por el proyecto con Qwen3-TTS, unos pocos megabytes en
total. No se descarga nada, nada sale de la máquina, nada se ejecuta en la tarjeta gráfica. Una voz se decodifica la
primera vez que habla, en segundo plano; las demás se quedan como vinieron. Sin dispositivo de sonido, sin voz para el
idioma de la interfaz, o en una compilación sin decodificador de vídeo, la tarjeta dice por qué, y las jugadas conservan
sus sonidos.

### El tablero 3D
<!-- en: the-3d-board cc0dd596 -->

**Ajustes** > *Apariencia* > *Tablero 3D* > *El tablero de la página Tablero en 3D* dibuja el tablero de la página
[Tablero](#tablero) en tres dimensiones, como la fotografía de un tablero real (desactivado por defecto; todos los
demás tableros siguen planos). La tarjeta gráfica lo calcula por trazado de caminos: la imagen se afina durante unos
segundos mientras nada se mueve, unos milisegundos de la tarjeta en cada fotograma, y luego la tarjeta descansa;
mientras el tablero gira, una imagen más tosca ocupa su lugar. El pequeño tablero de *Apariencia* se dibuja entonces
también en 3D, para que las opciones de al lado se vean a medida que cambian:

- la iluminación, como los fotógrafos iluminan un bodegón: *Estudio*, *Clave baja*, *Clave alta*, *Sala de
  exposición*, *Luz de ventana*, *Hora dorada* o *Sala de torneo*;
- *Exposición*: más claro o más oscuro de lo que lo deja la iluminación, en pasos, cada uno duplica o reduce a la
  mitad la luz;
- *Calidad*: las muestras de las que se compone la imagen antes de descansar, 512 por defecto; menos alivian los
  gráficos de un procesador durante los torneos;
- *Barniz*, de una madera encerada y mate a una capa en la que se ven las luces, y *Brillo*, de satinado a espejo;
- *Por defecto* devuelve la exposición, la calidad, el barniz y el brillo a como estaban; la iluminación se mantiene.

Lo que muestra el tablero plano está en él: la barra de evaluación, la última jugada, la pieza tomada y adónde puede ir,
un rey en jaque, las flechas del análisis, que se ven tenuemente a través de las piezas, la respuesta que esperaba el
motor que jugó la jugada, en trazos, el juicio de la jugada como insignia sobre su casilla, y el marco de una línea
mostrada en lugar de la partida. Un clic izquierdo elige una casilla como en el tablero plano, sobre una pieza o sobre
el tablero detrás de ella, y una pieza se puede arrastrar, con su fantasma siguiendo al puntero (ver
[Tablero](#tablero)). Si mantiene pulsado el botón derecho mientras mueve el ratón, la cámara gira alrededor del
tablero (un clic derecho sin moverse sigue soltando la pieza tomada), la rueda acerca, y un clic de la rueda devuelve la
vista; girar el tablero (F) hace que la cámara dé media vuelta.

El tablero 3D necesita OpenGL 3.3. Donde la ventana se dibuja sin él (el renderizador por software de
[Cómo se dibuja la ventana](#cómo-se-dibuja-la-ventana), algunas máquinas virtuales y escritorios remotos), los
tableros siguen planos y *Apariencia* dice por qué. Las piezas son las Staunton-Pieces de clarkerubber, bajo la
licencia MIT; *Apariencia* enlaza con ellas.

## Atajos de teclado
<!-- en: keyboard-shortcuts 5d80bbb4 -->

Estas son las teclas originales; en una vista para estudiar, *Ajustes* > *Teclas* las cambia (consulte [Sus teclas, y
restablecer los ajustes](#sus-teclas-y-restablecer-los-ajustes)).

| Teclas | Dónde | Qué hacen |
|---|---|---|
| <kbd>Ctrl</kbd>+<kbd>K</kbd> | En todas partes | La paleta de comandos |
| <kbd>Ctrl</kbd>+<kbd>1</kbd>, <kbd>Ctrl</kbd>+<kbd>2</kbd>, <kbd>Ctrl</kbd>+<kbd>3</kbd> | En todas partes | Mostrar la primera, la segunda, la tercera vista |
| <kbd>Ctrl</kbd>+<kbd>B</kbd> | En todas partes | Plegar la barra lateral; otra vez: desplegarla |
| <kbd>F1</kbd> | En todas partes | Esta guía, en la sección de lo que está bajo el ratón; otra vez: la cierra |
| <kbd>F11</kbd> | En todas partes | Pantalla completa, y vuelta atrás (la ventana propia de un tablero separado cuando tiene el teclado) |
| <kbd>Ctrl</kbd>+rueda, <kbd>Ctrl</kbd>+<kbd>+</kbd>, <kbd>Ctrl</kbd>+<kbd>-</kbd> | En todas partes | Tamaño de la interfaz; <kbd>Ctrl</kbd>+<kbd>0</kbd>: volver al 100 % |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | Un campo numérico | Calcular el valor; devolver al campo su valor anterior |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | El panel de la guía | Atrás, adelante |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | El panel de la guía | Buscar en la guía |
| <kbd>Esc</kbd> | El panel de la guía | Cerrarlo |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Re Pág</kbd> <kbd>Av Pág</kbd> | La paleta de comandos | Elegir |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | La paleta de comandos | Ejecutar, cerrar |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Inicio</kbd> <kbd>Fin</kbd> | Un tablero que muestra una partida | Jugada anterior, jugada siguiente, inicio, última jugada |
| <kbd>F</kbd> | Un tablero | Girarlo |
| <kbd>A</kbd> | Un tablero | Abrir la posición en la página Tablero y analizarla; en la página Tablero: iniciar o detener el análisis |
| <kbd>Fin</kbd> | La partida en primer plano en *Directo* | Volver a la jugada actual |
| <kbd>Ctrl</kbd>+<kbd>V</kbd> | La página Tablero | Pegar una FEN, una línea EPD, un PGN o una lista de jugadas |
| <kbd>G</kbd> | La página Tablero | Analizar la partida, pasada tras pasada; otra vez: detenerlo |
| <kbd>X</kbd> | La página Tablero | Mostrar u ocultar la amenaza |
| <kbd>Alt</kbd>+<kbd>P</kbd> | El Tablero de estudio | Fijar el primer motor en la posición mostrada; otra vez: vuelve a seguir el tablero (en una arena de Lichess: la pausa de la arena) |
| <kbd>Alt</kbd>+<kbd>E</kbd> | El Tablero de estudio | Todas las jugadas legales sopesadas por el primer motor; otra vez: la tabla se cierra |
| <kbd>Alt</kbd>+<kbd>S</kbd> | El Tablero de estudio | Anunciar otra vez la última jugada (consulte [Las jugadas anunciadas en voz alta](#las-jugadas-anunciadas-en-voz-alta)) |
| <kbd>N</kbd>, <kbd>Mayús</kbd>+<kbd>N</kbd> | La página Tablero | La jugada siguiente, la anterior que marcó el análisis |
| <kbd>↓</kbd>, <kbd>↑</kbd> | El Tablero de estudio | Entrar en la variante de la jugada siguiente (otra vez: en la siguiente), volver a salir de ella |
| <kbd>Ctrl</kbd>+<kbd>G</kbd> | El Tablero de estudio | Ir a una jugada por su número |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | El Tablero de estudio | Buscar una jugada o una palabra de los comentarios; <kbd>Intro</kbd>, <kbd>Mayús</kbd>+<kbd>Intro</kbd>: la siguiente, la anterior |
| <kbd>=</kbd> <kbd>+</kbd> <kbd>-</kbd> <kbd>~</kbd> | El Tablero de estudio | El símbolo de la posición tras la jugada: `=`, `+=`, `+/-`, `+-` y los de las negras, `~` poco clara |
| <kbd>Ctrl</kbd>+<kbd>L</kbd> | Un comentario que se está escribiendo | Un enlace: una partida que citar, una página web o una imagen; <kbd>←</kbd> <kbd>→</kbd> de uno a otro |
| <kbd>Alt</kbd>+<kbd>L</kbd> | Un comentario que se está escribiendo | El idioma siguiente del comentario; en el último: el inglés, o si no la lista de idiomas |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>Esc</kbd> | La lista de idiomas de un comentario | Elegir un idioma; añadirlo (o el código escrito); volver al comentario |
| <kbd>Esc</kbd> | La página Tablero | Devolver la partida tras mostrar una línea; soltar la pieza cogida; una partida seguida desde un mosaico: volver al mosaico |
| <kbd>Ctrl</kbd>+<kbd>O</kbd>, <kbd>Ctrl</kbd>+<kbd>N</kbd> | Una vista para estudiar | Abrir un archivo PGN en la página Tablero; una partida nueva allí (en la página Bases de datos, con una base de datos elegida: un texto nuevo de esta) |
| <kbd>Ctrl</kbd>+<kbd>Tab</kbd>, <kbd>Ctrl</kbd>+<kbd>Mayús</kbd>+<kbd>Tab</kbd> | Una vista para estudiar | Las partidas recientes; al soltar Ctrl se abre la elegida |
| <kbd>Intro</kbd> | La página Inicio | Retomar la partida en el tablero; con un torneo propio en espera: su tarjeta en la página Jugar |
| Una letra de una jugada | El Tablero de estudio | Escribir la jugada: se ofrecen las jugadas legales que empiezan así, con las letras del idioma de la interfaz o con las inglesas; <kbd>↑</kbd> <kbd>↓</kbd> eligen, Intro la juega |
| <kbd>@</kbd>, la letra de una pieza y luego <kbd>@</kbd> | Una partida de revuelta en el Tablero | Escribir una colocación: `@d6` un peón, `N@d4` un caballo, también con las letras de la interfaz (C@d4) |
| Una cifra | El Tablero de estudio | El campo de jugada, para un tiempo de reloj tras la jugada (`1:12`, `+3:40`) o el resultado (`1-0`, `0-1`, `1/2`) |
| <kbd>Tab</kbd> | El campo de jugada, *No es una jugada legal aquí* | Conservar la jugada tal como está escrita, al final de una línea: queda en espera en naranja para repararla |
| <kbd>Intro</kbd>, <kbd>1</kbd> … <kbd>4</kbd>, <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | El panel de reparación de las jugadas en espera | Aceptar la jugada elegida; elegir una; dejarlas en espera; revertir la reparación |
| <kbd>Intro</kbd>, <kbd>Mayús</kbd>+<kbd>Intro</kbd> | El Tablero de estudio | Un comentario tras la jugada, antes de ella |
| <kbd>!</kbd> <kbd>?</kbd> | El Tablero de estudio | El símbolo de la jugada; dos signos seguidos: `!!`, `??`, `!?`, `?!` |
| <kbd>Supr</kbd> | El Tablero de estudio | Borrar las jugadas desde la mostrada |
| <kbd>Alt</kbd>+<kbd>↑</kbd> | El Tablero de estudio | Promover la variante un nivel, hasta la línea principal |
| <kbd>Alt</kbd>+<kbd>V</kbd>, <kbd>Alt</kbd>+<kbd>Mayús</kbd>+<kbd>V</kbd> | El Tablero de estudio | Plegar o desplegar la variante en la que está; plegar todas las variantes salvo la línea en la que está |
| <kbd>Ctrl</kbd>+<kbd>D</kbd> | El Tablero de estudio | Marcar un diagrama después de la jugada mostrada; otra vez: quitarlo |
| <kbd>Alt</kbd>+<kbd>0</kbd> | El Tablero de estudio | Una jugada nula: el bando al que le toca pasa |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Ctrl</kbd>+<kbd>Y</kbd> | El Tablero de estudio | Deshacer, rehacer |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Mayús</kbd>+<kbd>S</kbd> | El Tablero de estudio | Guardar la partida; guardar una copia en otro sitio |
| <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | El Tablero de estudio | La partida anterior, la siguiente de la lista de la que vino |
| <kbd>Ctrl</kbd>+<kbd>Intro</kbd>, <kbd>Ctrl</kbd>+<kbd>←</kbd>, <kbd>Ctrl</kbd>+<kbd>→</kbd> | Una partida de un evento en el Tablero de estudio | Guardarla y abrir la siguiente por escribir; la partida anterior, la siguiente, por orden de ronda y tablero |
| <kbd>Ctrl</kbd>+<kbd>Mayús</kbd>+<kbd>C</kbd> | El Tablero de estudio | El diagrama de la posición al portapapeles, como imagen |
| <kbd>Alt</kbd>+<kbd>H</kbd> | El Tablero de estudio | Desplegar las cabeceras de la partida (durante un ejercicio o una partida contra un motor: la siguiente pista) |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | El Tablero de estudio | Las pestañas Notación, Análisis, Árbol, Referencias, Preguntas y Finales |
| <kbd>Alt</kbd>+<kbd>C</kbd> | El Tablero de estudio | El asistente comenta la jugada |
| <kbd>Alt</kbd>+<kbd>C</kbd> | Mientras se graba una lección | Un capítulo nuevo; <kbd>Intro</kbd> conserva su título, <kbd>Esc</kbd> su nombre por defecto |
| <kbd>Alt</kbd>+<kbd>O</kbd>, luego <kbd>1</kbd> … <kbd>8</kbd> | El Tablero de estudio | La barra de capas; activar o desactivar cada capa |
| <kbd>Alt</kbd>+<kbd>L</kbd> | El Tablero de estudio | Partidas como esta, en lugar de las pestañas; otra vez, o Esc: las pestañas |
| <kbd>Espacio</kbd> | El Tablero de estudio | Reproducir la partida automáticamente; otra vez: detenerla (con un vídeo o una lección junto a la partida: reproducirlo o pausarlo) |
| <kbd>Espacio</kbd>, <kbd>Mayús</kbd>+<kbd>←</kbd>, <kbd>Mayús</kbd>+<kbd>→</kbd> | Un vídeo o una lección junto a la partida | Reproducir o pausar; diez segundos atrás, adelante |
| <kbd>→</kbd> | Un vídeo sincronizado con las jugadas | Ir a la jugada siguiente y marcarla en el tiempo del vídeo |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | La tarjeta de un vídeo que adjuntar | Adjuntarlo; cancelar, o detener la copia |
| <kbd>Ctrl</kbd>+<kbd>R</kbd> | El Tablero de estudio | Grabar una lección, o continuar la de la partida; otra vez: detener |
| <kbd>Alt</kbd>+<kbd>←</kbd>, <kbd>Alt</kbd>+<kbd>→</kbd> | Una lección reproducida | El capítulo anterior, el siguiente |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | La tarjeta de una lección | Abrir los ajustes de sonido, conservar la grabación interrumpida, quitar la lección; cerrar, más tarde, cancelar |
| <kbd>Esc</kbd> | La imagen ampliada de un comentario | De vuelta a las jugadas |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>Esc</kbd> | La hoja *Fusionar una partida…* | Elegir una partida; fusionar; de vuelta a las jugadas (mientras se fusionan partidas: cancelar) |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>F3</kbd>, <kbd>Mayús</kbd>+<kbd>F3</kbd>, <kbd>Esc</kbd> | Dos partidas comparadas | Recorrer la columna elegida; la diferencia siguiente, la anterior; de vuelta a A, luego el fin de la comparación |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | La hoja *Anotar con partidas anteriores…* | Escribirlo todo; de vuelta a las jugadas (mientras se leen las partidas: cancelar) |
| <kbd>Espacio</kbd>, <kbd>→</kbd>, <kbd>Esc</kbd> | La presentación de una lista | Pausa, la partida siguiente, fin de la presentación |
| <kbd>Alt</kbd>+<kbd>Intro</kbd> | La paleta de comandos | Una tecla propia para el comando elegido |
| <kbd>Alt</kbd>+<kbd>Q</kbd> | El Tablero de estudio | ¿Por qué no? La jugada probada frente a la de la partida, o la de la partida frente a la mejor de la revisión |
| <kbd>Espacio</kbd>, <kbd>Intro</kbd>, <kbd>Alt</kbd>+<kbd>Q</kbd>, <kbd>Esc</kbd> | La visita guiada | «No lo sé», el siguiente momento, por qué no otra jugada, detener |
| <kbd>Alt</kbd>+<kbd>F</kbd>, <kbd>Alt</kbd>+<kbd>A</kbd>, <kbd>Alt</kbd>+<kbd>X</kbd>, <kbd>Alt</kbd>+<kbd>G</kbd>, <kbd>Alt</kbd>+<kbd>N</kbd>, <kbd>Alt</kbd>+<kbd>Mayús</kbd>+<kbd>N</kbd> | El Tablero de estudio | Lo que hacen F, A, X, G, N y Mayús+N en el Tablero de los motores (aquí las letras escriben jugadas) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>*</kbd> | La pestaña Árbol | Elegir una jugada, jugarla, marcarla en el repertorio activo |
| <kbd>Alt</kbd>+<kbd>R</kbd> | El Tablero de estudio | Poner la partida en un repertorio, en un panel sobre las pestañas |
| <kbd>-</kbd> <kbd>+</kbd>, <kbd>Intro</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | El panel *Al repertorio* | Una jugada menos o más; añadirla; revertirla; cerrar el panel |
| <kbd>Intro</kbd>, <kbd>Esc</kbd>, flechas | La hoja *Nuevo repertorio…* | Crearlo, o adoptar el repertorio para empezar elegido; volver a la página; elegir un repertorio para empezar |
| <kbd>Ctrl</kbd>+<kbd>Av Pág</kbd>, <kbd>Ctrl</kbd>+<kbd>Re Pág</kbd> | Un repertorio en la página Aperturas | La pestaña siguiente, la anterior |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Intro</kbd>, <kbd>I</kbd> | El árbol de un repertorio | Elegir una fila, plegar o desplegar su rama, mostrarla en la página Tablero, marcar su jugada como importante |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La página Aperturas | Revertir la última marca de una jugada importante, o si no el repertorio recién creado |
| <kbd>Tab</kbd>, luego <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Intro</kbd>, <kbd>Esc</kbd> | *Entrenar desde aquí* | Las teclas al panel: el modo, las veces, empezar; las teclas de vuelta al árbol |
| <kbd>Intro</kbd> | La pestaña *Entrenamiento* de un repertorio | Iniciar el entrenamiento del repertorio mostrado |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>→</kbd> <kbd>←</kbd>, <kbd>Intro</kbd> | El catálogo de aperturas | Elegir una familia o una variante; abrir la familia, volver a las familias; mostrar la variante en la página Tablero |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | El catálogo de aperturas | Buscar un nombre o jugadas; quitar las jugadas añadidas al repertorio |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espacio</kbd>, <kbd>Esc</kbd> | Una sesión de entrenamiento | La siguiente pista, «No lo sé», detener |
| <kbd>Intro</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Una sesión de entrenamiento | La siguiente posición, o de nuevo tras una respuesta equivocada; quitar una jugada añadida al repertorio |
| <kbd>Intro</kbd> | La página Entrenamiento | Repasar todo; o iniciar los ejercicios una vez que se ha hecho clic en una de sus opciones |
| <kbd>Intro</kbd> | Los cursos de la página Entrenamiento | Reanudar el último curso empezado |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | La pregunta de un curso | La siguiente pista (primero la del autor), detener |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Fin</kbd> | La pregunta de un curso | Recorrer las jugadas leídas antes de ella; volver a la pregunta |
| <kbd>Intro</kbd>, <kbd>←</kbd> <kbd>→</kbd> | La respuesta de un curso | La siguiente pregunta; recorrer la variante del comentarista mostrada, o la partida |
| <kbd>Intro</kbd>, <kbd>Esc</kbd>, <kbd>Supr</kbd> | Una pregunta que se escribe en la notación | Conservarla; dejar la jugada como estaba; quitar la pregunta (sin ningún campo en escritura) |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espacio</kbd>, <kbd>Esc</kbd> | Una serie de ejercicios | La siguiente pista, «No lo sé», detener |
| <kbd>Intro</kbd>, <kbd>→</kbd> | Una serie de ejercicios | El siguiente ejercicio, o de nuevo tras una respuesta equivocada; la solución jugada a jugada |
| <kbd>Intro</kbd>, <kbd>Retroceso</kbd>, <kbd>Ctrl</kbd>+<kbd>Intro</kbd> | Cálculo, las candidatas | Añadir la jugada escrita; quitar la última; las candidatas están listas |
| <kbd>Tab</kbd>, <kbd>Mayús</kbd>+<kbd>Tab</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Cálculo, las líneas | La línea siguiente, la anterior; el veredicto al final de la línea |
| <kbd>Mayús</kbd> pulsada, <kbd>Ctrl</kbd>+<kbd>Intro</kbd> | Cálculo, las líneas | La posición al final de la línea con el foco (una pulsación breve: 2 segundos); comprobar |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Cálculo | El momento, luego la idea; detener (mientras el motor comprueba: volver a las líneas) |
| <kbd>Intro</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Inicio</kbd> | Cálculo, el veredicto | Otro ejercicio; recorrer la línea mostrada; volver al ejercicio |
| <kbd>Intro</kbd> | La parte Colecciones | Abrir la colección elegida |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | La página de una colección | Resolver sus ejercicios (solo los fallados, si se eligió); volver a las colecciones |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | El panel *Extraer ejercicios…* | Iniciar la búsqueda en segundo plano; cerrar el panel |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Espacio</kbd>, <kbd>Esc</kbd> | Un ejercicio de sus errores | La siguiente pista, «No lo sé», detener |
| <kbd>Intro</kbd> | Un ejercicio de sus errores | El siguiente ejercicio, o de nuevo tras una respuesta equivocada |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | Adivinar las jugadas | La partida sigue enseguida tras una puntuación; detener |
| <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>P</kbd> | Adivinar las jugadas | La siguiente pista; una pausa para analizar, otra vez (o Esc): volver a la pregunta |
| <kbd>Intro</kbd>, <kbd>Espacio</kbd> | Adivinar las jugadas, un intento que vale 0 o 1 | Un segundo intento; mostrar la jugada de la partida |
| <kbd>Mayús</kbd>+<kbd>Alt</kbd>+<kbd>G</kbd> | El Tablero que sigue una partida en directo | Adivinar su siguiente jugada, activar o desactivar |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd> | Los finales de la página Entrenamiento | Elegir un final una vez que se ha hecho clic en uno; jugarlo |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd>, <kbd>Esc</kbd> | Un final contra las tablas | Deshacer una jugada, la siguiente pista (la jugada correcta en el último paso), detener |
| <kbd>Intro</kbd> | Un final contra las tablas | Tras un fallo: deshacerlo; al final: otra vez, o el siguiente |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | Visión del tablero | Empezar, continuar; detener |
| <kbd>Intro</kbd> | La página Jugar | Jugar una partida contra el motor elegido; descargar Maia-3 o Fairy-Stockfish cuando la página los ofrece |
| <kbd>←</kbd> <kbd>→</kbd> | La página Jugar, como un humano | El rating de Maia-3, en pasos de 50 |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Intro</kbd>, <kbd>Esc</kbd> | El historial de su rating contra motores | Elegir una partida que cuenta en el gráfico; abrirla en el Tablero; volver a la página Jugar |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Alt</kbd>+<kbd>H</kbd> | Una partida contra un motor | Deshacer su última jugada; la siguiente pista |
| <kbd>P</kbd> | Una partida contra un motor | Ponerla en pausa, con ambos relojes detenidos; otra vez: reanudarla (también una partida guardada en pausa) |
| <kbd>Alt</kbd>+<kbd>M</kbd> | Una partida contra un motor | Hacer que el motor juegue ya, mientras busca |
| <kbd>Intro</kbd> | Una partida contra un motor | Confirmar *Abandonar…*; reanudar una partida guardada al cerrar RookStudio; cuando ha terminado, revisarla (con un objetivo: jugar otra vez la posición; una partida de un torneo: la siguiente partida) |
| <kbd>↓</kbd> <kbd>↑</kbd>, <kbd>Intro</kbd> | El final de una partida que le deja tácticas | Elegir una táctica que le dejó; abrir su posición en el Tablero |
| <kbd>Esc</kbd>, <kbd>Intro</kbd> | Una jugada retenida por el aviso | Pensarlo otra vez; jugarla de todos modos |
| <kbd>Esc</kbd> | Una posición jugada con un objetivo | Abandonar el objetivo |
| <kbd>Intro</kbd> | La página Jugar, un torneo propio | Iniciar el torneo propuesto; jugar su siguiente partida (volver a ella, o reanudarla) |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | Retirarse de un torneo propio | Retirarse; seguir jugando |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | La página Jugar, en Lichess | Aceptar el desafío recibido, si no buscar una partida; retirar la búsqueda o el desafío |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | Una partida en Lichess | Enviar la jugada por correspondencia en espera, confirmar *Abandonar…*; retirar la jugada en espera o anticipada |
| <kbd>Intro</kbd> | La página Jugar, los torneos de Lichess | Unirse a la arena o al torneo suizo mostrado (la primera vez: autorizarlo en Lichess) |
| <kbd>Alt</kbd>+<kbd>P</kbd> | En todas partes, en una arena de Lichess | Pausa en la arena, con las ayudas de vuelta; otra vez: volver a la arena |
| Una letra y luego una cifra | Las coordenadas, *¿Dónde está…?* | Nombrar una casilla |
| <kbd>Mayús</kbd> pulsada, <kbd>F2</kbd> | A ciegas | Las piezas visibles 2 segundos, tres veces por partida; *¿Dónde está…?* |
| <kbd>N</kbd>, <kbd>n</kbd>, <kbd>-</kbd> | Una línea leída mentalmente | La pieza como la escribe la FEN (un caballo blanco, uno negro), o ninguna |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd> | Una lista de partidas | Recorrer la lista, abrir la partida |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>7</kbd> | La lista de una base de datos | Las pestañas Partidas, Torneos, Jugadores, Comentaristas, Fuentes, Equipos y Temas |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | Una lista de partidas | Archivar las partidas elegidas, si no la que está bajo el cursor, en un tema suyo |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | El Tablero de estudio | Archivar la partida mostrada, una partida de sus bases de datos, en un tema suyo |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>Esc</kbd> | El cuadro de <kbd>Ctrl</kbd>+<kbd>T</kbd> | Elegir un tema; archivar en él las partidas (en un tema nuevo cuando el nombre escrito es nuevo); salir |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd> | La pestaña Temas | Elegir un tema; abrir sus partidas en la lista; buscar con él |
| <kbd>N</kbd>, <kbd>F2</kbd>, <kbd>Supr</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La pestaña Temas, sus temas | Un tema nuevo; renombrar el elegido; quitarlo (se muestra antes: <kbd>Intro</kbd> lo quita, <kbd>Esc</kbd> lo conserva); restaurarlo |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>E</kbd>, <kbd>Alt</kbd>+<kbd>↑</kbd> <kbd>Alt</kbd>+<kbd>↓</kbd>, <kbd>Esc</kbd> | Los textos de una base de datos, en su tarjeta | Elegir un texto; leerlo; editarlo; moverlo en la lista; no elegir ninguno |
| <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La tarjeta de una base de datos | Restaurar el texto que se acaba de eliminar |
| <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Intro</kbd>, <kbd>Mayús</kbd>+<kbd>Intro</kbd>, <kbd>E</kbd>, <kbd>Esc</kbd> | Un texto que se lee | Buscar palabras en él; la siguiente, la anterior; editarlo; cerrar la búsqueda, luego el texto |
| <kbd>Ctrl</kbd>+<kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>L</kbd> | Un texto que se escribe | La posición del Tablero como diagrama; un enlace a la partida elegida en la lista, si no a la del Tablero |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | Un texto que se escribe | Guardarlo; deshacer; salir (con cambios: se pregunta antes, <kbd>Intro</kbd> guarda y sale, <kbd>Esc</kbd> sigue escribiendo) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | La página Bases de datos | El panel de búsqueda |
| <kbd>Esc</kbd> | La página Bases de datos | Cerrar el panel de búsqueda, luego la lista |
| <kbd>Intro</kbd>, <kbd>Esc</kbd>, <kbd>Tab</kbd> | La hoja de las partidas de un evento | Crear las partidas (<kbd>Ctrl</kbd>+<kbd>Z</kbd> las revierte mientras ninguna tenga jugadas); salir de la hoja; completar el nombre de un jugador |
| <kbd>Ctrl</kbd>+<kbd>Av Pág</kbd>, <kbd>Ctrl</kbd>+<kbd>Re Pág</kbd> | El dosier de un jugador | La pestaña siguiente, la anterior |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>6</kbd> | El dosier de un jugador | Sus pestañas: Vista general, Aperturas, Rating y estructuras, Su estilo, Sus jugadas, Lichess |
| <kbd>Esc</kbd> | Una lista de partidas que mostró un dosier | Volver al dosier |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>D</kbd>, <kbd>Intro</kbd> | Sus jugadas (una tabla cruzada, un informe, un dosier) | Elegir la línea de un jugador; su dosier; iniciar el análisis propuesto |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | El dosier de un jugador | Elegir entre homónimos, guardar la elección; deshacerla |
| <kbd>Esc</kbd> | El dosier de un jugador | Volver a la página desde la que se abrió |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd> | Los torneos de una base de datos | Elegir un torneo, abrir su tabla cruzada |
| <kbd>M</kbd> | Los torneos de una base de datos | Los lugares de juego, en un mapa en lugar de la lista; otra vez: la lista |
| <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | La tabla cruzada de un torneo | Volver a los torneos; deshacer su último cambio en la base de datos |
| <kbd>Alt</kbd>+<kbd>1</kbd>, <kbd>Alt</kbd>+<kbd>2</kbd> | La tabla cruzada de un torneo | Las pestañas Tabla cruzada y Sus jugadas |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>5</kbd> | La tabla cruzada de un torneo por equipos | Las pestañas Equipos, Encuentros, Tableros, Jugadores y Sus jugadas |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Re Pág</kbd> <kbd>Av Pág</kbd>, <kbd>Intro</kbd> | Equipos y Encuentros de un torneo por equipos | Elegir un equipo o una partida; abrir la partida |
| <kbd>Alt</kbd>+<kbd>1</kbd> … <kbd>Alt</kbd>+<kbd>3</kbd> | La tabla cruzada de una eliminatoria | Las pestañas Cuadro, Jugadores y Sus jugadas |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Intro</kbd> | El cuadro de una eliminatoria | Un match de la ronda; el match del que vienen sus jugadores o al que van; su primera partida en la página Tablero |
| <kbd>Intro</kbd> | Una ficha FIDE | Pedir a Lichess el rating del jugador mes a mes |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Re Pág</kbd> <kbd>Av Pág</kbd>, <kbd>Inicio</kbd> <kbd>Fin</kbd> | Explorar la lista de la FIDE | Recorrer los jugadores |
| <kbd>Intro</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>F</kbd>, <kbd>Esc</kbd> | Explorar la lista de la FIDE | La ficha FIDE del jugador; su dosier; buscar un nombre; vaciar el nombre, luego volver |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | El ECO y la apertura completados, su vista previa | Escribir en las cabeceras; salir sin escribir |
| <kbd>Ctrl</kbd>+<kbd>Av Pág</kbd>, <kbd>Ctrl</kbd>+<kbd>Re Pág</kbd> | Un informe de apertura | La sección siguiente, la anterior |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd> | Las jugadas de un informe de apertura | Elegir una jugada, jugarla en la página Tablero |
| <kbd>Esc</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Un informe de apertura | Volver a la posición; quitar las jugadas añadidas al repertorio |
| <kbd>←</kbd> <kbd>→</kbd>, <kbd>Intro</kbd>, <kbd>Esc</kbd> | La hoja *Novedades* | El tiempo; iniciar la búsqueda; volver |
| <kbd>Espacio</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | Una búsqueda de novedades | Pausarla o reanudarla; elegir una candidata |
| <kbd>Intro</kbd>, <kbd>R</kbd>, <kbd>D</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd> | Una búsqueda de novedades | La candidata en la página Tablero, al repertorio, buscada más a fondo; sacarla de nuevo del repertorio |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | La hoja Exportar | Guardar el archivo (un PDF: abrirlo para imprimir); volver a la página |
| <kbd>Ctrl</kbd>+<kbd>P</kbd> | La hoja Exportar, un PDF | Abrirlo en el lector del sistema, para imprimir |
| <kbd>Ctrl</kbd>+<kbd>Av Pág</kbd>, <kbd>Ctrl</kbd>+<kbd>Re Pág</kbd> | La hoja Exportar | El formato siguiente, el anterior |
| <kbd>←</kbd> <kbd>→</kbd> <kbd>Inicio</kbd> <kbd>Fin</kbd>, <kbd>F</kbd> | Una página HTML hecha por RookStudio | Recorrer las jugadas; girar el tablero |
| <kbd>←</kbd> <kbd>→</kbd> | La pantalla grande | La partida anterior o la siguiente |
| <kbd>+</kbd> <kbd>-</kbd> | La pantalla grande | Texto más grande o más pequeño |
| <kbd>Esc</kbd> | La pantalla grande | Salir de ella |
| <kbd>Tab</kbd>, flechas, <kbd>Intro</kbd>, <kbd>Espacio</kbd> | Nuevo torneo | Moverse entre las filas, listas y botones; abrir una fila o una lista |
| <kbd>Ctrl</kbd>+<kbd>↑</kbd>, <kbd>Ctrl</kbd>+<kbd>↓</kbd> | Los participantes | Llevar los participantes seleccionados al principio, al final |
| <kbd>Alt</kbd>+<kbd>↑</kbd>, <kbd>Alt</kbd>+<kbd>↓</kbd> | Los participantes | Moverlos un puesto |
| <kbd>Supr</kbd> | Los participantes | Quitarlos |
| <kbd>Menú</kbd>, <kbd>Mayús</kbd>+<kbd>F10</kbd> | Los participantes | Abrir el menú del participante (sus ajustes propios) |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | La biblioteca de la configuración | Ir a su filtro |
| <kbd>Intro</kbd> | La biblioteca de la configuración | Añadir los motores seleccionados, o el primero mostrado |
| <kbd>Ctrl</kbd>+<kbd>A</kbd> | La biblioteca de la configuración | Seleccionar todos los motores mostrados |
| <kbd>Ctrl</kbd>+clic, <kbd>Mayús</kbd>+clic | Listas | Seleccionar varios |
| <kbd>Supr</kbd> | La página Motores | Quitar el motor seleccionado (tras una confirmación) |
| <kbd>↑</kbd> <kbd>↓</kbd>, <kbd>Intro</kbd>, <kbd>←</kbd> <kbd>→</kbd>, <kbd>Retroceso</kbd> | El editor de un libro | Elegir una jugada, entrar en ella; a lo largo de la línea; volver |
| <kbd>M</kbd>, <kbd>N</kbd>, <kbd>Supr</kbd>, un número y luego <kbd>Intro</kbd>, <kbd>+</kbd> | El editor de un libro | La jugada elegida principal, nunca jugada, quitada con su rama; su peso; una jugada que añadir |
| <kbd>Ctrl</kbd>+<kbd>S</kbd>, <kbd>Ctrl</kbd>+<kbd>Z</kbd>, <kbd>Esc</kbd> | El editor de un libro | Escribir el libro; deshacer el último cambio; volver a sus detalles |
| <kbd>Intro</kbd> | La ficha de un motor, con su bot de Lichess listo | Conectar el bot |
| <kbd>Intro</kbd> | La ficha de un motor, con *En lichess.org, para el análisis* abierto | Ofrecerlo a Lichess (la primera vez: autorizarlo en Lichess); *Reanudar* el servicio detenido |
| <kbd>Intro</kbd>, <kbd>Esc</kbd> | Convertir una cuenta en bot de Lichess, con su nombre escrito | Convertirla en bot; cancelar |
| <kbd>Intro</kbd>, <kbd>↑</kbd> <kbd>↓</kbd> | La consola de un motor | Enviar la línea; recuperar las líneas anteriores |
| <kbd>Ctrl</kbd>+<kbd>C</kbd> | El modo sin interfaz gráfica | Detenerse tras las partidas en juego |

### Sus teclas, y restablecer los ajustes
<!-- en: your-keys-and-settings-back-to-their-defaults 9478624c -->

En una vista para estudiar, **Ajustes** > *Teclas* enumera los comandos cuya tecla se puede cambiar, según dónde actúan
(*En todas partes*, *El Tablero*, *La lista de partidas*, *Mientras se graba una lección*), con una búsqueda por nombre
o por tecla. Las teclas de *Mientras se graba una lección* sustituyen a las del Tablero mientras se graba una lección:
Alt+C empieza ahí un capítulo nuevo, y en otro caso comenta la jugada en el Tablero. *Cambiar* y luego una tecla se la
da al comando; Esc la deja como estaba. Una tecla del sistema (copiar, pegar, cortar, seleccionar todo,
deshacer, rehacer, Esc, Intro, Tab, las flechas) se rechaza, y también una letra o una cifra sola para el Tablero, donde
empieza una jugada escrita: mantenga pulsada Alt o Ctrl con ella, o elija una tecla de función. Cuando la tecla ya es de
otro comando, en el mismo lugar o en todas partes, la página dice de cuál antes de que nada cambie: *Quitársela*, o
*Cancelar*. *Original* devuelve a un comando su tecla original, *Sin tecla* se la quita. La tabla de arriba es la de las
teclas originales.

A cualquier comando de Ctrl+K también se le puede dar una tecla: *Una tecla para un comando de Ctrl+K…* lo encuentra
por unas pocas letras, o Alt+Intro en Ctrl+K sobre el comando elegido; Ctrl+K muestra entonces su tecla. Una tecla así,
en una página donde su comando no puede actuar, lo dice en la parte inferior de la ventana. *Copiar la lista* pone todas
las teclas en el portapapeles, *Guardar la lista como página…* escribe una página para imprimir. Las teclas se guardan
en `keys.json`, en el perfil.

*Restablecer todos los ajustes por defecto…* arriba de **Ajustes**, *Restablecer la apariencia por defecto…* y
*Restablecer las teclas originales…* enumeran primero lo que cambia, de qué a qué; nada cambia antes de *Restablecer*.
Los motores, las bases de datos, las vistas y los torneos nunca se tocan. *Recuperar los míos* (o Ctrl+Z en la página
Ajustes) devuelve sus ajustes una vez.

## La página Inicio
<!-- en: the-home-page 2d6b4ff4 -->

La página **Inicio** de una vista reúne en tarjetas las páginas de la vista, primero lo que está en marcha:

- **La arena** en la que está desde RookStudio, arriba del todo: su nombre, su puesto y sus puntos, el tiempo que
  queda, *Volver a la arena* y *Pausa* (Alt+P); un torneo suizo al que se unió, su ronda (consulte [Arenas y torneos
  suizos](#arenas-y-torneos-suizos)).
- **Retomar donde lo dejó**, cuando la vista tiene el Tablero: la partida del tablero en su jugada, en un tablero
  pequeño, de dónde viene (su base de datos y su número, su lugar en un filtro, o su archivo), sus comentarios, y si
  tiene cambios aún sin guardar. *Reanudar* (Intro) vuelve a ella (mientras espera un torneo propio, Intro lleva en su
  lugar al torneo); Ctrl+Tab lista las partidas recientes.
- Lo que se puede empezar, cada cosa con su tecla: *Abrir un PGN…* (Ctrl+O), *Pegar una partida o un FEN* (Ctrl+V),
  *Nueva partida* (Ctrl+N), *Importar a una base de datos…*, *Jugar contra un motor* (la página Jugar), *Nuevo torneo*:
  los de las páginas de la vista.
- Los torneos en marcha, como en la página Torneos, cuando la vista tiene Torneos.
- **Recientes**: las partidas abiertas en el tablero; un clic vuelve a abrir una con sus cambios.
- **Mis bases de datos**: cada una con sus partidas y el estado de su árbol de aperturas, la importación en curso, *+
  Importar…*, y los torneos leídos sin copia (consulte [Bases de datos](#bases-de-datos)).
- **Contra motores**: su rating contra motores, a partir de 5 partidas que cuentan, junto a los ratings de Lichess
  cuando la tarjeta de Lichess los muestra, si no solo; un clic abre su historial (consulte [Su rating contra
  motores](#su-rating-contra-motores)).
- **Lichess**: la cuenta, las partidas de un jugador con *Sincronizar*, las partidas nuevas contadas si lo eligió, las
  retransmisiones en directo (consulte [La página Lichess](#la-página-lichess)).
- **En curso**: una partida en Lichess jugada desde RookStudio (*Volver a la partida*) y los desafíos recibidos
  (consulte [En Lichess](#en-lichess)), los torneos propios en espera, cómo va cada uno, con Intro llevando al primero
  (consulte [Un torneo propio](#un-torneo-propio)), su bot de Lichess en línea y su partida (consulte [Un bot de
  Lichess](#un-bot-de-lichess)), sus motores al servicio del tablero de análisis de lichess.org (consulte [Su motor en
  lichess.org](#su-motor-en-lichessorg)), el análisis de la partida, el de la posición, una importación, el asistente (su
  descarga, su modelo cargado, *Liberar*), una serie de ejercicios, una sesión de ejercicios, un curso, un ejercicio de
  cálculo, una partida que se adivina, un final o un ejercicio de visión en curso, la búsqueda de ejercicios en una base
  de datos, y lo que el repaso del día tiene pendiente, en una sola cifra; un clic lo repasa todo (consulte [El repaso
  del día](#el-repaso-del-día)); debajo, una vez, un nivel de un logro obtenido hoy (consulte [Logros](#logros)).

El botón de búsqueda de arriba, o Ctrl+K, encuentra un comando, una partida, una base de datos.

## La página Torneos
<!-- en: the-tournaments-page 24bc6c3a -->

La página **Torneos** es una sala de control: primero lo que está en marcha y lo que necesita de usted, después el resto.

- **Primeros pasos**, hasta que se inicia un primer torneo: los pasos del [Inicio rápido](#inicio-rápido) (añadir
  motores, configurar un torneo, iniciarlo), cada uno con su botón y marcado una vez hecho, y *Leer el inicio
  rápido*, que lo abre en el panel de la guía. *Ocultar* quita la tarjeta de la vista.
- **Pausar todo**, junto a *Abrir una carpeta…* y *Nuevo torneo*, pone en pausa los torneos en marcha (no empieza
  ningún par de partidas nuevo, las partidas en curso se juegan hasta el final) y retiene la cola: ningún torneo en
  cola empieza hasta **Reanudar todo**, que los reanuda y deja que la cola siga, de inmediato si mientras tanto
  terminó un torneo.
- **Núcleos**: los hilos de hardware de la máquina, y los que ocupan las partidas en juego, el resto libres. Una partida
  ocupa los `Threads` de aquel de sus dos motores que tiene más, ya que los dos motores piensan por turnos; la barra
  muestra el nombre de cada torneo y su número (también los motores de la página Tablero, la partida del bot de
  Lichess y las peticiones de sus motores en lichess.org), y el cursor, los detalles.
- **Requiere atención**, cuando algo lo requiere, cada cosa con su solución a mano: un motor que no arranca (consulte
  [Un motor que no arranca](#un-motor-que-no-arranca): *Reintentar*, *Retirar…*, *Reemplazar…*, *Registro del
  motor*); el torneo que un error o un motor detuvo, con lo que lo detuvo, *Abrir el motor*, *Abrir el registro*,
  *Reanudar*, *Abrir* y *Ocultar*; una unidad demasiado llena para una noche de partidas (menos de 1 GB libre, o menos
  del 2 % en una unidad de menos de 500 GB), la de la carpeta de torneos o la de un torneo en marcha, comprobada cada
  minuto, con *Abrir la carpeta* y *Cambiar la carpeta de torneos…* (donde van los torneos nuevos, como en
  **Ajustes**).
- **En curso**: una tarjeta por cada torneo en marcha: su nombre, formato, ritmo de juego y estado, una barra de
  progreso con las partidas jugadas de las previstas y las partidas en juego, cuándo termina, y quién va en cabeza: el
  primero de la clasificación con su rating frente al conjunto de rivales y sus puntos (una eliminatoria: los
  jugadores que quedan; un encuentro por equipos: el marcador de los equipos y su Elo), el motor que va por delante en
  un match con su Elo y el marcador, o el LLR de un SPRT con sus límites, y luego el Elo y el marcador. *Abrir* va a
  su espacio de trabajo, *Pausa* lo pone en pausa. Un torneo que se puede reanudar aparece en cambio bajo
  *Interrumpido*, con *Reanudar*. Consulte [Varios torneos a la vez](#varios-torneos-a-la-vez) para los pesos y los
  núcleos de cada uno.
- **Su bot de Lichess**, mientras está en línea: su motor, su partida en curso con *En el Tablero*, *Su ficha* y
  *Desconectar*; rechaza los desafíos con *más tarde* mientras los torneos necesitan los núcleos (consulte [Un bot de
  Lichess](#un-bot-de-lichess)).
- **Sus motores en lichess.org**, mientras dan servicio: cada uno con su estado, *La ficha del motor* y *Detener el
  servicio*; solo toman los hilos que los torneos dejan libres (consulte [Su motor en
  lichess.org](#su-motor-en-lichessorg)).
- **Cola**: los torneos en espera, cada uno con su duración y cuándo empieza, y cuándo termina todo (consulte
  [Cola y relanzamiento](#cola-y-relanzamiento)).
- **Últimos terminados**: los cinco últimos torneos terminados, con su resultado: el marcador de un match, la
  decisión del SPRT, el ganador de una eliminatoria (de su final), el marcador de un encuentro por equipos, o el
  primero de la clasificación con sus puntos sobre sus partidas. *Relanzar con…* para un match, *Clonar* (ver
  [Cola y relanzamiento](#cola-y-relanzamiento)) y *Abrir*.
- **Fiabilidad**: los cuelgues o bloqueos, las pérdidas por tiempo y las jugadas ilegales de las últimas 24 horas,
  la memoria libre e instalada, y los procesos de motor en ejecución; luego los motores que perdieron esas partidas,
  los tres con más, con *Abrir el motor* y *Abrir la carpeta* (la carpeta `logs` del torneo guarda el registro del
  motor de cada partida que terminó mal). Una pérdida por tiempo antes de la jugada 20 se distingue aparte: se debe
  más a menudo a un motor mal configurado (demasiados hilos, un hash demasiado grande para reservarlo a tiempo, una
  red cargada en cada partida, un arranque lento) que a su gestión del tiempo.
- **Todos los torneos**: todos los torneos del perfil, del más reciente al más antiguo, con *Abrir*, *Clonar*, *Carpeta*
  y *Eliminar…*; su título lo pliega. El resultado de uno terminado aparece bajo el cursor, sobre su estado. *Eliminar…*
  dice lo que se va (las partidas, los resultados y los ajustes: la carpeta del torneo) y la mueve a la papelera del
  sistema, desde donde se puede recuperar; cuando la papelera no la acepta (una unidad extraíble o de red en Windows),
  ofrece eliminarla definitivamente. Un torneo en marcha, aquí o en otro programa, no se elimina.

La paleta de comandos también tiene estas acciones: *Pausar todo*, *Reanudar todo*, *Relanzar … con…* para los
últimos matches terminados, *Clonar …* para el torneo mostrado y los últimos terminados, *Abrir la carpeta de
torneos* y *Cambiar la carpeta de torneos…*.

## Motores
<!-- en: engines 4f15155a -->

La página **Motores** es la biblioteca de motores: la lista a la izquierda, la ficha del motor elegido a la derecha.

### Añadir y comprobar motores
<!-- en: adding-and-checking-engines ab788a8b -->

**Añadir…** registra un ejecutable UCI. El motor se arranca una vez para leer su nombre, su autor y sus opciones.
Las opciones se editan en una tabla: los valores modificados se resaltan, y solo los valores que difieren del valor
por defecto del motor se envían con `setoption` una sola vez por proceso del motor. `Threads` y `Hash` van primero.

- **Duplicar** crea una segunda entrada para el mismo binario, con otras opciones (otro `Hash`, un nivel de juego,
  otro archivo de red…). Las entradas reciben el nombre del `id name` UCI al añadirse por primera vez y pueden
  renombrarse.
- **Comprobar** arranca el motor, mide lo rápido que responde a `uci` y a `isready`, y le hace jugar una jugada;
  luego ejecuta los pasos de conformidad UCI de fastchess (`id name` e `id author`, posiciones desde una FEN y con
  jugadas, `go` con cada reloj, líneas info con una puntuación entera…), hasta el primero que falle. El resultado (✓
  o el error) queda junto al motor con su fecha, e *Informe de conformidad UCI* lista los pasos, con lo que escribió
  el motor tras uno fallido. Un motor al que se habla en xboard solo pasa por la primera parte.
- En UCI, el último paso pide una jugada legal tras 150 jugadas completas. El signo `!` indica avisos sobre
  versiones, Hash (256 MB), valores predeterminados o límites. En local también se indican las DLL adicionales
  para Windows y los procesos activos dos segundos después de `quit`. Los avisos no hacen fallar la
  comprobación.
- **Consola…** habla con el motor, fuera de cualquier torneo: se arranca con el programa, los argumentos y la
  carpeta de trabajo de la biblioteca, y un motor UCI recibe `uci` y luego los valores de opciones de la biblioteca.
  Las líneas escritas se envían tal cual (Intro; Arriba y Abajo recuperan las anteriores), y el registro muestra cada
  línea con su hora, las enviadas marcadas con `>` y la salida de error con `!`. Unos botones envían los comandos
  habituales (`isready`, `position startpos`, `go depth 10`, `go infinite`, `stop`…; los de WinBoard para un motor
  WinBoard, al que se habla en su propio protocolo salvo que se marque *Por el adaptador*) y la posición de la página
  Tablero. *Copiar* y *Guardar…* conservan el registro. La consola aparece en lugar de los ajustes del motor
  (*Ajustes* vuelve a ellos, con la consola aún abierta); *Cerrar* detiene el motor. Mientras se juega un torneo, lo
  que el motor busca quita núcleos a sus partidas: la consola lo indica. Su motor no es uno de los procesos del
  torneo: el final de un torneo no lo detiene.
- **Prueba rápida** juega un match corto contra el propio motor u otro: 10 partidas desde 5 posiciones (una
  con una captura al paso), con el mismo código que un torneo, mostrado en su espacio de trabajo mientras se
  juega. El resultado queda junto al motor: su puntuación, sus pérdidas por tiempo, cuelgues y jugadas
  ilegales, y el tiempo usado. Sus PV de mate se comprueban (consulta *Comprobar las PV de mate* en [PGN y
  otros](#pgn-y-otros)). Solo se guarda la última prueba rápida, en `tests/` en el perfil (con los registros
  del motor de sus partidas que terminaron mal).
- Elige 10+0.1 (porcentaje del tiempo usado) o 40 jugadas en 20 segundos por periodo (total en segundos).
  Contra sí mismo se cuentan los fallos y el tiempo de ambas copias y se muestra la puntuación de la primera.
  **Copiar informe** copia ambos resultados con fecha y los detalles de la comprobación. Revisa las rutas
  privadas antes de compartirlo.

### Una biblioteca grande
<!-- en: a-large-library d118bc02 -->

- **Grupos**: etiquetas libres separadas por comas (`pool A`, `list 40/15`…). La lista puede filtrarse por grupo o
  buscarse, y un grupo puede añadirse a un torneo en un clic. *Notas*: cualquier cosa que recordar sobre el motor.
  *Logo*: una imagen mostrada junto a su nombre en *Directo* y en la pantalla grande cuando los logotipos están
  activados, y en la página web de la retransmisión (consulte [Apariencia](#apariencia)).
- **Búsqueda y filtros**: toda búsqueda de motores (la biblioteca, y las listas de motores de las demás páginas)
  encuentra un nombre, el nombre que comunica el motor, su autor, la ruta de su programa o sus notas; el filtro de
  estado muestra los motores que funcionan, que fallaron o cambiaron, que nunca se comprobaron, que han perdido su
  programa, que hablan WinBoard o que están inactivos. Ctrl o Mayús clic selecciona varios motores: *Comprobar* (uno
  tras otro, nunca mientras se juega un torneo), *Añadir a un grupo…*, *Quitar…*. *Más…* comprueba los que nunca se
  comprobaron (*Comprobar los no comprobados*) y quita los programas ausentes. Una opción de texto que contiene un
  archivo o una carpeta (`EvalFile`, `SyzygyPath`…) tiene un botón *…*.
- **Inactivo** (en la ficha, o desde el clic derecho para todos los motores seleccionados): el motor sigue en la
  biblioteca, atenuado, pero queda fuera de los selectores de motores (configuración, suites, prueba rápida,
  relanzamiento, añadir un motor a un torneo en curso) y de *Comprobar los no comprobados*. Un torneo o una
  configuración que ya lo tiene lo conserva.
- **Usa una GPU** (en la ficha): un motor de red neuronal que juega en una tarjeta gráfica, como Lc0. No juegan a la
  vez más motores así que las *GPU* de **Ajustes**, en un torneo y entre torneos (consulte [Varios torneos a la
  vez](#varios-torneos-a-la-vez)); a partir del siguiente torneo en el que entre.
- **Elo de referencia**: el rating del motor en una lista en la que confía. Un torneo o la lista de rating pueden
  anclarse en él, y las partidas de un torneo lo llevan en sus etiquetas `WhiteElo` y `BlackElo` (copiado cuando el
  motor se incorpora). *Importar…* > *Una lista de rating, para el Elo de referencia…* lo fija para muchos motores a
  la vez (consulte [Importar motores y ratings](#importar-motores-y-ratings)).

### Motores populares
<!-- en: popular-engines 31f079db -->

*Motores populares…*, junto a *Añadir…*, lista los motores más fuertes cuyos autores publican compilaciones para Linux,
Windows y macOS en GitHub (Gaia, Stockfish, Triumviratus, Reckless, PlentyChess, pawnocchio, Coda, Cinder, Stormphrax,
Viridithas), y Fairy-Stockfish, que juega las variantes de Lichess (para Linux y Windows; consulte [Variantes del
ajedrez](#variantes-del-ajedrez)), cada uno en su última versión, con el archivo que ejecuta este procesador (la más
rápida de sus compilaciones que admite el procesador: AVX2, BMI2, AVX-512, una compilación hecha para su generación
Zen…), su tamaño y su licencia. *Añadir* lo descarga de la versión publicada por su autor, lo verifica con el hash
SHA-256 que publica GitHub (o con el del catálogo, cuando GitHub no da ninguno), lo extrae de su archivo comprimido,
lo arranca una vez (`uci`) y lo añade a la biblioteca, cada versión en una carpeta propia dentro de la carpeta `engines`
del perfil; un archivo que no arranca se sustituye por la siguiente compilación. *Cancelar* detiene una descarga, y el
siguiente intento continúa desde donde se detuvo. La lista viene de un catálogo mantenido en el repositorio de
RookStudio, que se vuelve a leer una vez al día; si no, se usa la copia del propio programa. Lo que sale de la máquina:
el catálogo, una petición a api.github.com por motor (guardada un día) y el archivo elegido; solo mientras la página
está abierta o se añade un motor.

Debajo de los motores, la tarjeta de Maia-3, el rival de estilo humano (consulte [Un rival de estilo
humano](#un-rival-de-estilo-humano)): sus dos modelos, el 5M (21 MB, el que se ofrece por defecto) y el 23M (92 MB, algo
más cercano a los jugadores, más lento), cada uno con lo que aporta y *Descargar*, o *Descargado · en uso* para el más
grande de su perfil, *Descargado* para uno más pequeño; sus autores (CSSLab, University of Toronto) y su licencia
(AGPL-3.0). Si una versión anterior descargó las redes de Maia 1, una tarjeta debajo indica que ya no se usan;
*Quitarlas…* muestra sus archivos y su tamaño, y *Moverlas a la papelera* las lleva allí.

Un motor añadido así sigue sus nuevas versiones: se buscan una vez al día al abrir la página Motores (o solo al abrir
*Motores populares…*, en *Ajustes*), y se muestran encima de la lista con *Actualizar*. La nueva versión va a una
carpeta propia y el motor la adopta en cuanto ha respondido a `uci`; *Conservar también …* conserva la versión anterior
como motor aparte, para un match entre ellas. Un torneo que no ha terminado conserva los archivos con los que empezó;
la versión anterior se borra cuando terminan los torneos que la juegan (consulte [Las versiones de un
motor](#las-versiones-de-un-motor)).

Donde se necesita un motor por primera vez (el análisis de la página Tablero, sus preguntas y su revisión) y la
biblioteca no tiene ninguno, una tarjeta ofrece Gaia, que se descarga con un clic (o Intro) y pasa a ser el motor del
análisis y del asistente; los demás motores populares y un motor del disco también están allí a un clic.

### Las versiones de un motor
<!-- en: an-engines-versions 8c733556 -->

Cada versión de un motor tomado de *Motores populares…* se queda en una carpeta propia dentro de la carpeta `engines`
del perfil. Cuando una actualización ha reemplazado una versión en la biblioteca, su carpeta se borra cuando ya no la
juega ningún torneo sin terminar (en juego, en pausa o detenido): enseguida si no la juega ninguno, si no al final del
último, ya que RookStudio vuelve a mirar al final de cada torneo. Un aviso en la esquina de la ventana lo dice: *Se
borró Gaia 4.4.3: «Night Gaia» ha terminado · 118 MB liberados*, con *La ficha del motor*.

Cuando el motor tiene en el disco más versiones que la de su biblioteca, su ficha las lista bajo *Sus versiones en el
disco*, cada una con su estado:

- la de la biblioteca: la que usan el análisis, los torneos nuevos, el bot y el servicio para Lichess;
- una que juega un torneo sin terminar, con ese torneo y en qué punto está (*jugando, partida 212 de 400*), que se borra
  a su final cuando una actualización la reemplazó; *Conservar también …* la conserva para siempre, como motor aparte;
- una conservada a propósito (*Conservar también …*, aquí o en la actualización), que nunca se borra; *Dejar de
  conservarla* (un segundo clic) saca su motor de la biblioteca, y su carpeta se va cuando ya no la juega ningún torneo
  sin terminar;
- una que quedó de antes, nunca reemplazada por una actualización desde entonces: se conserva hasta *Borrarla* (un
  segundo clic);
- una borrada que un torneo sin terminar vuelve a pedir (reanudado desde una carpeta en la que RookStudio no miró):
  *Volver a descargarla* la toma de su versión publicada en GitHub, comprobada con el hash que tenía, en el mismo lugar.

### Arrancar los motores
<!-- en: starting-engines 09d107ba -->

- **La lectura de las opciones** nunca bloquea un inicio. *Reanudar* empieza de inmediato: un torneo juega con los
  motores copiados en su carpeta. *Iniciar*, la cola y la prueba rápida solo esperan a la lectura de un motor que
  juegan, que se lee primero; cualquier otra lectura o comprobación se interrumpe y se vuelve a hacer más tarde. Un
  inicio que espera lo indica en su botón (*Esperando a …*, con *Cancelar*), y mientras tanto se rechaza otro inicio.
  Un inicio también espera a una suite de tests en curso, y una suite de tests no empieza mientras se ejecuta la
  prueba rápida o espera un inicio. Las lecturas, las comprobaciones y las suites de tests se ejecutan junto a los
  torneos, que se juegan en procesos propios. Un motor en cola puede leerse a continuación desde su menú.
- *Reiniciar el motor en cada partida* arranca un proceso nuevo para cada partida en lugar de reutilizarlo. Si no,
  un torneo mantiene un proceso en espera por cada motor al que aún le quedan partidas por jugar, hasta 32 (más dos
  por partida en juego), y cierra un motor tras su última partida: en una eliminatoria, en cuanto pierde su match; en
  un suizo, cuando ya no le queda ninguna partida en la última ronda.
- *Tiempo de arranque (s)* (60 por defecto) es el tiempo que se da a un motor para responder `uciok` cuando arranca
  e `isready` al inicio de cada partida; un motor lento en arrancar (una red grande que cargar) necesita más. Un motor
  que no logra arrancar se vuelve a intentar tres veces, con 10 s de intervalo, con el mismo tiempo límite; una pausa
  retiene los intentos, sin gastarlos. Después, sus partidas se apartan y las demás continúan (consulte [Un motor que
  no arranca](#un-motor-que-no-arranca)). Un torneo creado después copia este tiempo límite en sus participantes.

### Programas recompilados
<!-- en: rebuilt-programs 549daa6e -->

- **Programas movidos o recompilados**: la biblioteca recuerda cada programa (tamaño, fecha, CRC32). Un programa que
  ya no está se marca con **!** y *Localizar…*, y un torneo no empieza con él. Un programa que cambió (una nueva
  compilación, u otro archivo en la misma ruta) vuelve a leer sus opciones automáticamente.
- **Qué cambió una nueva compilación**: cuando la nueva lectura difiere de la anterior, el motor se marca con **Δ** y
  su ficha lista las diferencias hasta *Cerrar*: su nuevo `id name` (con *Renombrarlo* cuando el motor llevaba el
  nombre del antiguo) y su autor, cada opción cuyo valor por defecto, límites o valores posibles cambiaron (antes y
  ahora), las opciones nuevas y desaparecidas, y su valor de cada una (el valor de una opción desaparecida se
  descarta; uno que la nueva compilación ya no acepta aparece en naranja). Para una opción cuyo valor por defecto
  cambió, o cuyo valor ya no encaja, elija *Conservar mi valor* (o *Conservar el antiguo por defecto* si no tenía
  ninguno: juega como antes) o *Usar el nuevo por defecto*; *Conservar mis valores* y *Usar los nuevos por defecto*
  eligen para todas. El aviso desaparece una vez hechas todas las elecciones, salvo que tenga algo más que decir.
  Varias compilaciones antes de cerrarlo dan un solo aviso, comparado con la lectura anterior a la primera. *Con fallo
  o modificado* en el filtro de estado también muestra estos motores, y la paleta de comandos tiene *Qué cambió*,
  *Conservar mis valores*, *Usar los nuevos por defecto* y *Cerrar el aviso de cambios* para cada uno.
- **Los programas de los torneos**: cada torneo registra los programas con los que se inició. El resumen de la
  configuración avisa de un motor cuyo programa cambió desde su último torneo (el más reciente de la carpeta de
  torneos que jugó este programa), con *Qué cambió* cuando su ficha tiene un aviso. Reanudar un torneo con un
  programa recompilado o desaparecido desde entonces lo indica en su cabecera, con *Continuar* (el aviso se cierra) y
  *Pausa*; el torneo no se detiene por sí solo.

### Importar motores y ratings
<!-- en: importing-engines-and-ratings 63154f3f -->

**Importar…** > *Una lista de motores…* lee la lista de motores de otro programa: ChessGUI (`ChsGUI_Eng.TXT`, con
las opciones de `ChsGUI_Cfg.ini` a su lado), cutechess y Banksia (`engines.json`), Arena (`ArenaENG.cfg`, en la
carpeta de Arena: el programa, los argumentos y el protocolo de cada motor y, para los motores UCI, los valores de las
opciones fijados en Arena) y otras listas de estilo INI. Una lista que no da ningún motor lo indica, con los formatos
leídos y *Todos los motores de una carpeta…* para probar en su lugar.

*Todos los motores de una carpeta…* toma todos los programas encontrados en una carpeta, y recuerda la carpeta:
*Actualizar: los motores nuevos de la carpeta* ofrece entonces solo los motores añadidos a ella desde entonces. Los
motores encontrados se listan primero, para desmarcar los que hay que dejar fuera; los motores que ya están en la
biblioteca (mismo programa y argumentos) se omiten; se leen las opciones de los demás; los motores WinBoard también
se importan.

*Importar…* > *Una lista de rating, para el Elo de referencia…* lee una lista de rating, pegada o abierta: la
versión de texto de una lista de rating o su página web (guardada o copiada), la salida de Ordo (texto o CSV), o un
CSV de líneas `name,elo`. Un nombre de la lista es un motor de la biblioteca con el mismo nombre, o el único cuyo
nombre es el mismo sin contar mayúsculas ni espacios (como para los jugadores de los archivos PGN importados,
consulte [Clasificaciones](#clasificaciones)). La vista previa muestra el Elo de referencia de cada motor, antiguo y
nuevo, marcado para fijarlo, y los nombres de la lista que no son ningún motor de la biblioteca. Los nombres de una
lista suelen llevar su compilación (`64-bit 4CPU`): renombre los motores para que coincidan si hace falta.

### Motores WinBoard
<!-- en: winboard-engines ff0920db -->

Los **motores WinBoard** (protocolo xboard, CECP) se juegan como los demás. El *Protocolo* de un motor se averigua
al añadirlo (*Automático*), o se elige: UCI o WinBoard. fastchess solo habla UCI: un motor WinBoard se arranca a
través de una traducción integrada en RookStudio (`rookstudio --wb2uci ENGINE [ARGS]`, que fastchess arranca en
lugar del motor), y sus opciones, `memory`, `cores` y la ruta de Syzygy se convierten en opciones UCI. Maneja el
motor como lo hace WinBoard: features del protocolo 2, o protocolo 1 para los motores que no envían ninguna;
posiciones con `setboard`, o modo de edición; jugadas en coordenadas o en SAN; `level`, `time`/`otim`, `st`, `sd`,
`nps`; salida de pensamiento, abandono. Los motores marcados con ↔ en la lista son motores WinBoard.

- Un motor de protocolo 1 sin `setboard` ni modo de edición (TSCP, por ejemplo) solo puede empezar desde la posición
  inicial: dele las aperturas como jugadas (un libro PGN), no como posiciones (EPD).
- Chess960 para un motor con la variante `fischerandom`: `variant fischerandom`, posiciones en X-FEN, enroque como
  `O-O`/`O-O-O`, tal como los envía WinBoard.
- *Scores from White's side*, entre las opciones del motor: para los motores antiguos que dan sus puntuaciones desde
  el punto de vista de las blancas en lugar de desde el del bando al que le toca mover, como pide el protocolo; sus
  puntuaciones con negras se invierten.
- Un motor que pide que se lo vuelva a arrancar en cada partida (`feature reuse=0`) recibe *Reiniciar el motor en
  cada partida* marcado al añadirlo.
- `FCG_WB2UCI_LOG=FILE` en el entorno escribe en `FILE` cada línea intercambiada con los motores WinBoard.

### Un bot de Lichess
<!-- en: a-lichess-bot 5ae494c4 -->

La ficha de un motor tiene una línea **En Lichess, como bot**: *Convertirlo en un bot de Lichess…* prepara el motor para
jugar en Lichess con una cuenta de bot, a través de la Bot API de Lichess (donde se permiten los motores), aceptando los
desafíos que elija mientras RookStudio está abierto. La línea se convierte en una parte de la ficha, que guía por los
pasos siguientes.

- **La cuenta del bot** es una segunda cuenta de Lichess, aparte de la suya: nueva, con un nombre propio y sin ninguna
  partida jugada. RookStudio no crea cuentas: *Crear la cuenta en lichess.org* abre la página de Lichess. *Vincular la
  cuenta del bot…* abre la página de Lichess que pide un solo permiso, *jugar como bot* (`bot:play`): inicie sesión allí
  con la cuenta del bot, no con la suya (una ventana privada del navegador evita cerrar su sesión). O pegue un token de
  la cuenta del bot creado en lichess.org (*Crear un token en lichess.org* abre la página con ese permiso marcado) y
  pulse *Comprobarlo*. Su propia cuenta sigue vinculada aparte, para el resto de RookStudio; el bot tiene su propio
  token, guardado en `lichess-bot.json` del perfil, legible solo por usted.
- **Las comprobaciones**, antes de pedir nada que cambie la cuenta: su nombre y cuándo se creó, las partidas que ha
  jugado (ninguna), si ya es un bot (entonces sirve tal cual), y que no es su propia cuenta vinculada. Su propia cuenta
  nunca se guarda (el token que RookStudio obtuvo para ella se revoca de inmediato); una cuenta cerrada, o un token sin
  el permiso, tampoco. Una cuenta que ha jugado se rechaza, como haría Lichess: cree una nueva, no juegue ninguna
  partida con ella y luego vincúlela (*Vincular otra cuenta…*, *Desvincular esta*).
- **Convertirla en bot…** no se puede deshacer: la cuenta nunca vuelve a jugar como una persona, Lichess la marca como
  BOT, y solo juega desafíos (ni sala de espera ni torneos, salvo las arenas abiertas a bots). El paso lo advierte y
  pide el nombre de la cuenta: *Convertirla en bot* se activa cuando el nombre escrito es el suyo (Esc cancela). Lo que
  sale de la máquina: esa petición, con el token del bot. Un rechazo se indica con las palabras de Lichess; sin
  respuesta, no ha cambiado nada: inténtelo de nuevo.
- **Los desafíos que acepta**, en la ficha: los ritmos (bullet, blitz, rápidas, clásicas, correspondencia; nunca
  UltraBullet, que Lichess no deja jugar a los bots), partidas por puntos o solo amistosas, personas y bots, un
  intervalo de rating para el retador (0: sin límite), Chess960 cuando el motor lo conoce (`UCI_Chess960`), una partida
  a la vez. Al principio: solo amistosas, blitz y rápidas, ya que Lichess pide a los bots que jueguen amistosas mientras
  se prueban; amplíelos después. Un desafío por puntos de su propia cuenta se rechaza (Lichess prohíbe las partidas por
  puntos entre las cuentas de una misma persona); uno amistoso se juega. Los demás desafíos se rechazan con cortesía,
  con el motivo que Lichess muestra al retador: *demasiado rápido*, *demasiado lento*, *no con este control de tiempo*,
  *solo amistosas*, *solo ajedrez estándar*, *no esta variante*, *bots no*, *solo bots*, o *más tarde* mientras juega,
  se desconecta o un torneo necesita los núcleos.
- **Su juego**: el motor con sus opciones de la biblioteca (sus `Threads` y su `Hash` contados en el presupuesto de
  núcleos de la máquina mientras juega), un libro Polyglot de su biblioteca jugado mientras tenga jugada, las tablas de
  los torneos (`SyzygyPath`, para un motor que tiene la opción y no tiene ruta propia), y sin pensar en el tiempo del
  rival. Su reloj viene de Lichess en cada jugada, menos un margen para la red (la décima parte de su tiempo restante,
  entre 0,2 y 1 segundo); antes de que ambos bandos hayan jugado, juega dentro del tiempo que Lichess da para la primera
  jugada; por correspondencia, piensa 15 segundos por jugada. Acepta las tablas que le ofrecen cuando el motor está
  claramente peor, o no está mejor en una fase avanzada de la partida, rechaza las peticiones de deshacer jugada, y
  reclama la victoria cuando su rival lleva fuera el tiempo suficiente. Sus mensajes, dichos en el chat de los jugadores
  al principio y al final, los elige usted (vacíos: no se dice nada). Un motor que no arranca o que se detiene abandona la
  partida (la cancela antes de que ambos bandos hayan jugado), y la ficha dice por qué.
- **Conectar** (Intro) abre el flujo de eventos propio del bot (Lichess mantiene uno por token): llegan los desafíos,
  respondidos de inmediato según sus reglas. En línea, la ficha muestra el día del bot (partidas ganadas, en tablas y
  perdidas, desafíos rechazados), su partida en un tablero pequeño con la evaluación del motor, *En el Tablero*, sus
  últimas partidas y los desafíos rechazados, *Su página en lichess.org* y **Desconectar**: ningún desafío nuevo, la
  partida en curso se juega hasta el final y luego el flujo se cierra. Una partida por correspondencia espera en Lichess
  mientras el bot está desconectado; se reanuda cuando el bot vuelve a estar en línea. El bot solo juega mientras
  RookStudio está abierto: cerrar RookStudio durante una de sus partidas en directo pregunta antes (*Quedarse* · Esc,
  *Desconectarlo*, *Cerrar de todos modos*), ya que la partida se perdería por tiempo.
- **Su partida en el Tablero**: seguida jugada a jugada, el bando del bot abajo, los ratings y relojes de los jugadores
  en sus franjas, y sobre la columna su tarjeta: qué partida es, a quién le toca, la búsqueda del motor (su evaluación,
  profundidad y línea esperada: la suya propia, ya que es él quien juega la partida), *Abrir en lichess.org*, *Abandonar
  por él…* (con un segundo clic) y *Desconectar*. Las jugadas del tablero son solo del bot. Al terminar, la partida va a
  la base de datos *Lichess · su nombre*, creada si falta.
- **Dónde aparece**: en línea, el bot aparece donde aparece lo que está en marcha: en la página Inicio bajo *En curso*,
  y en la página Torneos, con su partida, *En el Tablero*, *Su ficha* y *Desconectar*.
- **Primero un torneo**: un desafío se rechaza con *más tarde* mientras un torneo que se juega en este ordenador
  necesita los núcleos que ocuparía el motor del bot. Una partida del bot que ya se esté jugando cuando empieza un
  torneo sigue hasta el final, con los hilos de su motor contados en el presupuesto de núcleos como los de los motores
  de la página Tablero; mientras tanto no se acepta ningún desafío nuevo.
- **Juego limpio**: las partidas del bot no son de usted, y no bloquean sus ayudas. Durante su propia partida en directo en
  Lichess, la búsqueda del bot no se muestra ni en su ficha ni en el Tablero (la ficha dice por qué); sus partidas
  continúan.
- **Desvincular el bot…** (con un segundo clic) revoca su token en Lichess y lo borra aquí; la cuenta sigue siendo un
  bot.
- Lo que sale de la máquina: las jugadas del motor, sus mensajes en el chat, sus respuestas a los desafíos, con el token
  del bot; nada de la cuenta de usted. Su perfil (nombre, descripción) se configura en lichess.org. Sus elecciones y sus
  últimas partidas se guardan en `bot/bot.json` del perfil.

La paleta de comandos tiene *Conectar el bot de Lichess*, *Desconectar el bot de Lichess*, *La partida del bot de
Lichess en el Tablero* y *La ficha del bot de Lichess*, y en la página Motores *Convertir … en un bot de Lichess…*.

### Su motor en lichess.org
<!-- en: your-engine-on-lichessorg 6bee0124 -->

La ficha de un motor tiene una línea **En lichess.org, para el análisis**: *Ofrecer a Lichess…* ofrece el motor al
tablero de análisis de lichess.org, a través de la API de motores externos de Lichess. Calcula aquí, en su máquina, y
sus líneas se muestran allí, solo para su cuenta, en el menú de motores del tablero de análisis, mientras RookStudio está
abierto. La API de Lichess para ello todavía está en fase alfa.

- **Cómo se ofrece**: su nombre en Lichess (de 3 a 200 caracteres; *Gaia 4.4.4 (RookStudio)* por defecto), la máquina
  (este ordenador, o una máquina remota de Ajustes > Máquinas donde el motor tiene su ruta, por SSH, con sus propios
  hilos), los hilos como máximo (Lichess pide de 1 a ese número para cada petición) y la memoria como máximo. Lichess
  ejecuta un motor así en el modo Chess960 (`UCI_Chess960`) para todas las partidas: un motor sin él no se puede
  ofrecer, y su línea lo dice en lugar de *Ofrecer a Lichess…*.
- **La primera vez**, Lichess pide dos permisos más, `engine:read` y `engine:write` (para registrar un motor para su
  cuenta, leerlo y retirarlo): *Autorizar en Lichess…* (Intro) abre la página de Lichess; su cuenta sigue vinculada, y el
  token que sustituye se revoca. Sin una cuenta vinculada, la ficha lo dice, con *Vincular la cuenta…*.
- **Después, sin pedir nada más**, RookStudio registra el motor en su cuenta (una petición, con su token) y un secreto
  generado aquí, que Lichess nunca vuelve a mostrar; RookStudio lo guarda en `lichess-engines.json` del perfil, legible
  solo por usted, y nunca lo muestra ni lo escribe en el registro. Luego espera trabajo en engine.lichess.ovh solo con ese
  secreto, sin su token: una espera larga, renovada mientras funciona el servicio. Cuando su tablero de análisis lo
  pide, llega una petición con la posición (una posición inicial y jugadas), los hilos, la memoria, de 1 a 5 líneas y un
  tiempo, una profundidad o unos nodos: el motor se configura (el modo Chess960, `UCI_AnalyseMode` cuando lo tiene, sus
  opciones de la biblioteca), y sus líneas (profundidad, multipv, puntuación, nodos, tiempo, pv) van a Lichess a medida
  que las encuentra, y luego su mejor jugada. Cuando pasa a otra cosa, Lichess cierra la petición y el motor se
  detiene.
- **En servicio**, la ficha muestra la petición que se está respondiendo (sus líneas, hilos, memoria, profundidad y
  velocidad), las peticiones y los minutos de análisis de hoy, la posición pedida con la mejor jugada del motor, *Abrir
  el tablero de análisis de Lichess* y **Detener el servicio**. La página Lichess lista los motores ofrecidos (*Sus
  motores en lichess.org*); la página Inicio (en *En curso*) y la página Torneos muestran los que están en servicio, y
  la barra de los núcleos, sus hilos.
- **Primero el torneo**: el servicio solo toma los hilos que dejan libres los torneos que se juegan en su máquina (los
  núcleos de Ajustes), y también primero la partida del bot de Lichess (consulte [Un bot de
  Lichess](#un-bot-de-lichess)); si no queda ninguno, se pone en pausa y lo dice, y las peticiones de Lichess esperan.
  Una petición en curso cuando un torneo necesita sus hilos se detiene ahí.
- **Juego limpio**: durante su propia partida en directo en Lichess, el servicio se pone en pausa hasta que termina la
  partida (las peticiones quedan sin respuesta), y luego se reanuda solo. Las posiciones de sus partidas por
  correspondencia nunca se analizan: una petición sobre una de ellas, sobre una línea que pase por ella o una jugada
  antes (comparada por las piezas y el bando que juega, como hace el bloqueo de [Juego limpio](#juego-limpio)) recibe
  una respuesta vacía. Lichess mismo solo ofrece un motor externo en sus páginas de análisis, nunca durante una partida.
- **Detener el servicio**: RookStudio deja de esperar trabajo; el motor sigue registrado en Lichess, sin responder;
  *Reanudar* (Intro) vuelve a darle servicio. *Cambiar…* lo registra de nuevo con otro nombre, otra máquina u otros
  límites. **Retirar de Lichess** borra el registro (una petición), y su secreto deja de usarse; *Ofrecer a Lichess…* lo
  rehace. Con RookStudio cerrado, el motor sigue en la lista de Lichess sin responder; en el siguiente inicio, el servicio
  se reanuda si estaba en servicio cuando cerró.
- **Cuando algo va mal**: si Lichess rechaza el secreto (401: el registro se retiró en lichess.org, o el secreto cambió),
  el servicio se detiene, con *Registrar de nuevo (un secreto nuevo)*; una respuesta de Lichess que RookStudio no sabe
  leer (la API está en fase alfa) lo detiene antes que responder mal, y lo dice, con *Ver si una versión de RookStudio
  la sigue*; sin conexión, el servicio espera a la red y se reanuda solo (tras demasiadas peticiones, el minuto de
  Lichess).
- Lo que sale de la máquina: en el registro, el nombre, los límites y el secreto, con su token; después, las líneas del
  motor para las posiciones que envía Lichess. Esas posiciones vienen de su propio navegador, a través de Lichess, que
  ve las líneas. Nada más de su máquina.

La paleta de comandos tiene *Ofrecer … a lichess.org…* en la página Motores, *Detener el servicio de … en lichess.org* y
*Reanudar el servicio de … en lichess.org*.

## Libros
<!-- en: books 7b74b24e -->

**Añadir…** registra un libro de aperturas (EPD, PGN o Polyglot `.bin`) con un nombre y una descripción; para un
libro PGN, el número de medias jugadas que se conservan y *Variantes como líneas propias* (consulte
[Aperturas](#aperturas)); para un libro Polyglot, la profundidad hasta la que se siguen sus líneas. La sección *Aperturas* de la configuración ofrece entonces los libros de la biblioteca por su nombre, con
su número de aperturas (aún se puede elegir cualquier otro archivo). *Quitar* saca un libro de la biblioteca y deja
el archivo intacto. Un libro Polyglot de la biblioteca se puede editar a mano, y puede aprender de sus partidas
(consulte [Editar un libro, y un libro que aprende](#editar-un-libro-y-un-libro-que-aprende)).

### Comprobar un libro
<!-- en: checking-a-book 8d3b230e -->

El libro elegido se lee en segundo plano, con los lectores propios de fastchess (así que sus aperturas son
exactamente las que juega un torneo), y se comprueba:

- **posiciones ilegales**: no exactamente un rey de cada color, peones en la primera o la última fila, el bando que no
  mueve en jaque;
- **duplicados**: la misma posición que una apertura anterior, transposiciones incluidas;
- **colores invertidos**: una apertura anterior con los colores intercambiados (un libro pensado para jugarse dos
  veces, con los colores invertidos, no necesita ambas);
- **partidas ya terminadas**: ninguna jugada legal, o material insuficiente para dar mate.

fastchess deja fuera de un torneo las aperturas cuya posición no se puede jugar (una línea FEN o EPD sin rey o mal
formada de otro modo, un rey que podría ser capturado, una partida PGN cuya etiqueta FEN no es válida), con un aviso
por libro; aquí se cuentan como posiciones ilegales. Una partida PGN cuyas jugadas dejan de poder analizarse (una
jugada mal formada o ambigua) conserva las jugadas anteriores. Las líneas de un libro PGN que empiezan por `%` (líneas
de escape, que el estándar PGN convierte en comentarios; los libros AVT tienen algunas) se ignoran, también en los
torneos, y la página Libros las cuenta (*líneas que empiezan por %, ignoradas*). Un libro PGN leído sin sus variantes
cuenta las que un torneo no jugaría (*variantes no jugadas*, y en cuántas partidas); con *Variantes como líneas
propias*, forman parte de sus aperturas y se comprueban como las demás.

Sus aperturas se listan debajo, todas o solo las que tienen algún problema, y se pueden buscar por parte de una FEN
o por jugadas (un libro PGN muestra sus jugadas en SAN); un clic muestra la posición en un tablero. *Usarlo en el
próximo torneo* lo pone en la configuración (con sus variantes como líneas propias si está marcado, y Chess960 para un
libro Chess960). *Guardar una copia limpia…*
escribe un libro EPD sin las posiciones ilegales, los duplicados ni las partidas terminadas (ni, si está marcado, las
posiciones con los colores invertidos), y lo añade a la biblioteca. *Ejecutar como suite de tests…* abre un libro EPD
en **Suites**.

### Crear libros
<!-- en: creating-books b9c072ab -->

**Crear…** escribe libros para la biblioteca (también en la paleta de comandos):

- *Generar un libro Chess324*: el Chess324 de Larry Kaufman. Los reyes y las torres se quedan en sus casillas
  habituales, así que el enroque es el habitual; la dama, los alfiles y los caballos de cada bando se barajan en las
  demás casillas de su primera fila (las columnas b, c, d, f y g), con los alfiles en casillas de distinto color. Eso
  da 18 disposiciones por bando, elegidas de forma independiente para las blancas y las negras: *Las 324
  posiciones*, o *Solo las 18 simétricas*, en las que las piezas negras están en las mismas columnas que las
  blancas. Son posiciones normales, escritas en un archivo EPD (propuesto junto a los libros de la biblioteca, o en
  `books/` en el perfil) y que cualquier motor juega, sin Chess960.
- *Construir un libro Polyglot…*: un libro Polyglot (`.bin`) a partir de las partidas de un archivo PGN, como hace
  `make-book` de Polyglot, con la conversión que transforma los libros PGN de los participantes en libros Polyglot.
  Su formulario, en lugar de los detalles del libro, pide el archivo PGN (el libro PGN elegido en la lista, si lo
  hay), la **profundidad** (las medias jugadas de cada partida que entran en el libro), el **mínimo de partidas** que
  necesita una jugada en su posición para conservarse (`-min-game` de Polyglot; las demás se descartan por jugarse
  demasiado poco), los **pesos**, *por puntos* (los puntos del bando que jugó la jugada: una victoria 2, unas tablas
  1, una derrota 0, como cuenta Polyglot; las partidas sin resultado se descartan, y también una jugada cuyas
  partidas se perdieron todas) o *por número* (el número de partidas que la juegan), y, si está marcado, un **Elo**:
  solo cuentan las jugadas de un jugador con al menos ese Elo, según la etiqueta `WhiteElo` o `BlackElo` de la
  partida (un jugador sin ella se descarta). *Construir…* pregunta dónde escribir el libro (junto al archivo PGN por
  defecto) y luego lee las partidas en segundo plano, con su progreso y *Cancelar*, junto al formulario y al final de
  la lista; el libro, ordenado por clave como exige el formato, se añade entonces a la biblioteca, con sus opciones
  en su descripción. La consola dice cuántas partidas entraron en él, cuántas descartaron las opciones y cuántas no se
  pudieron leer.

### Libros a partir de las aperturas con nombre
<!-- en: books-from-the-named-openings df5656f9 -->

*A partir de las aperturas con nombre de Lichess…*, en **Crear…**, crea un libro de posiciones iniciales a partir de la
tabla de aperturas con nombre de Lichess, que ya está en el programa (chess-openings, CC0): no se descarga nada. Su
formulario, en lugar de los detalles del libro, pide las **familias** (A aperturas de flanco, B aperturas semiabiertas,
C aperturas abiertas, D aperturas cerradas, E defensas indias), las **longitudes** de las líneas conservadas, en medias
jugadas (de 8 a 16 al principio), *Una posición por variante con nombre* (varias líneas comparten un nombre) y el
**número** de posiciones, repartidas por igual entre los códigos ECO cuando hay más candidatas. Dice cuántas posiciones
y aperturas contendría; *Crear el libro…* pregunta dónde escribir el archivo EPD, cada posición con su número de jugada
(`hmvc`, `fmvn`) y su apertura como `c0`, y lo añade a la biblioteca.

### Libros a partir de las posiciones evaluadas
<!-- en: books-from-the-evaluated-positions 82dd002c -->

*A partir de las posiciones evaluadas de Lichess…*, en **Crear…**, crea un libro con las posiciones que habían analizado
los jugadores de Lichess: las de las líneas de las aperturas con nombre y a una jugada de ellas, cada una con su
evaluación y su profundidad. Vienen de la base de datos de evaluaciones de Lichess (CC0, 22,5 GB y 418 millones de
posiciones): su tamaño se pregunta a database.lichess.org y se indica antes de descargar nada; *Descargar y leer* la lee
a medida que llega, y solo conserva las posiciones encontradas (unos pocos megabytes, en el perfil), no el archivo.
*Leer un archivo ya descargado…* lee en su lugar un `lichess_db_eval.jsonl.zst` del disco. De la máquina no sale nada
más que la petición del archivo. La lectura muestra cuánto se ha leído y conservado; *Cancelar*, un corte de red o el
cierre del programa conservan lo leído, y *Continuar* sigue desde ahí (un archivo que ha cambiado en el servidor desde
entonces se vuelve a leer desde el principio).

Una vez leída, el formulario pide la **evaluación** que se conserva, para las blancas (de +0.30 a +0.80 al principio),
la **profundidad** mínima (30), las **medias jugadas** desde el inicio (de 8 a 16), *Una posición por variante con
nombre* (primero la que está en la línea de la variante, luego la de evaluación más profunda, luego la más cercana al
centro del intervalo) y el **número** de posiciones, repartidas por igual entre los códigos ECO cuando hay más
candidatas. Dice cuántas posiciones y aperturas contendría y su evaluación media; *Crear el libro…* escribe el archivo
EPD, cada posición con su número de jugada, su evaluación para el bando que juega y su profundidad (`ce`, `acd`) y su
apertura (`c0`), y lo añade a la biblioteca. *Volver a leer* lee de nuevo la base de datos para sus evaluaciones más
recientes.

### Editar un libro, y un libro que aprende
<!-- en: editing-a-book-and-a-book-that-learns 85b7e316 -->

Un libro Polyglot de la biblioteca se puede cambiar a mano. *Editar…*, en sus detalles, abre **Libros › NOMBRE ›
Editar** en su lugar (también Ctrl+K *Editar el libro…*, para el libro elegido en la biblioteca, o para el libro que
muestra la pestaña Árbol del Tablero, en su posición; el botón derecho sobre el nombre de un libro entre las fuentes de
la pestaña Árbol también tiene *Editar este libro…*).

A la izquierda, un tablero muestra la posición, y debajo la línea que lleva a ella: ← y → se mueven a lo largo de ella,
Retroceso vuelve atrás, un clic en una jugada lleva a ella. Una jugada hecha en el tablero lleva a la posición
siguiente, y se añade al libro cuando el libro no la tiene.

*Las jugadas del libro aquí* lista las jugadas de la posición, incluidas las que no pesan nada:

- **Peso**: con qué frecuencia un motor juega la jugada frente a las demás (otros programas lo llaman la prioridad o el
  valor de la jugada), de 0 a 65.535. Un clic en él, o cifras escritas mientras su jugada está elegida, y luego Intro,
  le dan un peso nuevo.
- **Proporción**: la parte de su peso en el de la posición, que es la frecuencia con la que un motor la elige al azar.
- **Partidas**: las partidas de sus bases de datos con árbol de aperturas que la juegan, como las cuenta la pestaña
  Árbol.
- **Principal** (M) da a la jugada el doble del peso de la siguiente, para que un motor la juegue más. **Nunca** (N) lo
  pone a 0: un motor ya no la juega, y se queda en el libro como referencia.
- **+ una jugada**, bajo la lista (la tecla + lleva ahí), añade una jugada escrita en SAN, con el menor peso de las
  demás jugadas de la posición.

↑ y ↓ eligen una jugada, Intro entra en ella, Supr quita su rama, Esc vuelve a los detalles del libro.

Bajo la lista:

- *+ La línea del Tablero* añade cada jugada de la partida del Tablero que le falta al libro, para los dos bandos, cada
  una con el menor peso de las demás jugadas de su posición (1 cuando no tiene ninguna).
- *Quitar esta rama* quita la jugada elegida y todas las posiciones a las que solo se llega por ella. Una posición a la
  que llega otra línea del libro se queda.
- *Podar…* abre una hoja: las jugadas que pesan menos de un número, o jugadas en menos partidas de sus bases de datos
  que un número, se van con todas las posiciones a las que solo se llega por ellas. Las jugadas puestas a Nunca se
  quedan: se conservan a propósito. *Contar lo que quita* dice cuántas entradas y posiciones se irían antes de que
  *Podar* lo haga.
- *Incorporar…* abre una hoja: las partidas de un archivo PGN o de una de sus bases de datos, hasta una profundidad, las
  jugadas hechas por suficientes partidas, ponderadas por número o por puntos como las pondera *Construir un libro
  Polyglot…*; u otro libro Polyglot de la biblioteca. Una jugada presente en los dos libros pesa la suma de sus dos
  pesos (65.535 como máximo); las demás llegan con el suyo. *Contar lo que añade* dice cuántas jugadas añade y
  repondera antes de que *Incorporar* lo haga.

No se escribe nada enseguida. Cada cambio espera en la lista de cambios por escribir, bajo los botones; Ctrl+Z
(*Deshacer el último*) revierte el último, una poda o una incorporación entera. Ctrl+S (*Escribir el libro*) escribe el
libro con ellos; el libro tal como era se conserva a su lado, como `NAME.bin.1`, y *Volver a la versión anterior* lo
vuelve a poner en su sitio (el que reemplazó se conserva entonces a su vez como `NAME.bin.1`). Los cambios sin escribir
esperan mientras RookStudio funciona: salir del editor los conserva, y la biblioteca marca el libro con un lápiz. Un
libro que usa un torneo en curso, como libro propio de un participante o como sus aperturas, o la partida contra el
motor de la página Jugar, no se escribe mientras juegan: Ctrl+S lo dice, y el libro se escribe en cuanto terminan.

**Un libro que aprende.** Marcado (*Aprende de sus partidas*, en los detalles del libro y junto al editor), un libro
Polyglot aprende de las partidas que juega como libro propio de un participante de un torneo o como las aperturas del
motor en la página Jugar; otros programas lo llaman libro de aprendizaje. Tras cada partida, cada jugada que jugó
pierde un 10 % de su peso por una derrota y un 2 % por unas tablas, y gana un 5 % por una victoria; una jugada nunca
baja de 1, y una jugada puesta a Nunca se queda en 0. Un peso pequeño conserva su fracción, para que también aprenda.
Lo que aprendió se guarda aparte del libro, en el perfil (`book-learning/`), y se juega en lugar de los pesos propios
del libro dondequiera que RookStudio lo juegue: el propio archivo del libro nunca se reescribe al aprender. El editor
muestra el peso aprendido en la columna *Peso*, el propio del libro en su descripción emergente, y lista lo que aprendió
jugada a jugada («4.Nf3: 165 → 150, 3 derrotas»), primero los cambios más grandes. Un peso cambiado a mano reemplaza lo
que se aprendió de esa jugada. *Olvidar lo que aprendió* devuelve al libro sus propios pesos; Ctrl+Z lo deshace mientras
la página esté abierta.

Un torneo aprende con los libros que estaban marcados cuando se creó. Un libro sin marcar, el libro de una prueba
rápida y las aperturas de un torneo se quedan como están; un torneo jugado en otra máquina no enseña al libro. Nada sale
de la máquina.

Los libros CTG siguen siendo de solo lectura: *Para motores: crear un libro Polyglot…*, en sus detalles, da una copia
Polyglot que se puede editar.

### Libros CTG
<!-- en: ctg-books 38d39a96 -->

**Añadir…** también acepta un libro en formato CTG: un `.ctg` con su
`.ctb` y su `.cto` al lado, eligiendo cualquiera de los tres. Solo se lee, nunca se escribe. Su página dice cuántas
posiciones y jugadas contiene, y cuántas jugadas marcó su autor en verde (para jugar) y en rojo (para evitar). Para cada
posición, el libro tiene sus jugadas, cada una con su símbolo (!, ?, !?, jugada única…), su color, la evaluación de la
posición a la que lleva y las partidas que hay detrás: cuántas, cómo terminaron, el rating de los jugadores.

*Abrirlo en el árbol* lo muestra en la pestaña *Árbol* de la página Tablero, entre las fuentes: las jugadas de la
posición mostrada con sus partidas, su puntuación, el rating medio de los jugadores que las hicieron y su rendimiento,
y una columna *Libro* con su color y su símbolo. Las jugadas verdes van primero; las rojas se quedan en la lista, en
gris. Los años y las partidas de referencia vienen de las bases de datos, no del libro.

fastchess no lee libros CTG. *Para motores: crear un libro Polyglot…* escribe una copia Polyglot (`.bin`) y la añade a
la biblioteca, para la sección *Aperturas* de la configuración y los libros propios de los participantes: sus jugadas
rojas quedan fuera, y cada jugada pesa los puntos que obtuvieron sus partidas (dos por victoria, uno por tablas), el
doble para una jugada verde; una jugada que no puntuó nada queda fuera. *Comprobar el libro* sigue sus líneas desde la
posición inicial y dice cuántas posiciones alcanzó de las que contiene el libro, y si alguna jugada no se pudo leer.
Nada sale de la máquina.

## Tablero
<!-- en: board 0bbd00c9 -->

La página Tablero muestra una partida o una posición, de cualquier procedencia: **A** en cualquier tablero del programa
(una partida del mosaico de la pestaña *Directo* o la seguida, el tablero de la pestaña *Partidas*, el de la pestaña
*Aperturas*, el de una apertura de un libro) abre aquí su posición y la analiza; en la página Tablero, A inicia y
detiene el análisis. *Volver al torneo* (o *Volver*) regresa a la página de la que vino. Su tablero puede dibujarse en
3D: véase [El tablero 3D](#el-tablero-3d).

El tablero está a la izquierda, con los jugadores encima y debajo; a la derecha, de arriba abajo, el análisis, las
jugadas (con la tabla de las jugadas, la revisión de la partida y las partidas del archivo en pestañas) y el gráfico de
la partida. El subtítulo de la página dice qué partida es: su evento y su ronda, su resultado, su ritmo de juego, su
código ECO y su apertura, y cómo terminó.

Una jugada se hace en el tablero con el ratón: un clic en la pieza y luego otro en su casilla, o la pieza arrastrada
hasta allí. Mientras se arrastra, sigue al puntero y la casilla donde caería se tiñe; si se suelta en otro sitio,
vuelve, todavía tomada, para moverla con un clic. En el tablero 3D, un fantasma translúcido de la pieza sigue al
puntero, flotando sobre el tablero y pasando por detrás de las piezas que tiene delante, mientras la imagen se queda
como está; la pieza misma se mueve al soltarla.

### Abrir, pegar y preparar una posición
<!-- en: opening-pasting-and-setting-up-a-position 75b3ca00 -->

- **Abrir un PGN…** lee cualquier archivo PGN (también se puede soltar un archivo sobre la ventana), en segundo plano
  con una barra de progreso: un archivo de millones de partidas tarda unos segundos, y sus partidas se listan en una
  pestaña junto a las jugadas, filtradas por lo que se escribe (cada palabra debe encontrarse en los jugadores, el
  evento, el lugar, la fecha, la ronda, la apertura, el código ECO o el resultado). Un clic muestra una partida. Las
  evaluaciones de sus jugadas dibujan el gráfico: se leen los comentarios de cutechess y fastchess
  (`{+0.35/18 1.2s}`) y el `[%eval 0.35]` de lichess y ChessBase (desde el lado de las blancas, `#-3` para un mate),
  y también los relojes de `[%clk 0:01:23]`. Sus variantes se conservan (consulte [Variantes](#variantes)). Una
  partida cuya etiqueta FEN no se puede jugar se rechaza, y las jugadas de una partida se detienen en la primera que no
  se puede leer.
- **Pegar** (Ctrl+V en la página) lee el portapapeles: una FEN, o los cuatro campos de una línea EPD; un PGN de una
  o más partidas (listadas como las de un archivo); una lista de jugadas desde la posición inicial, en SAN con o sin
  números (`1. e4 e5 2. Nf3`) o en UCI (`e2e4 e7e5`). Una posición que no se puede jugar se rechaza indicando el
  motivo (falta un rey, un peón en la primera fila, el bando que no mueve en jaque). Unos derechos de enroque cuyo rey
  o torre no está en su casilla habitual, o escritos como columnas (`HAha`), la convierten en una posición Chess960.
  También se puede soltar un archivo `.fen` o `.epd`.
- **Editar la posición** prepara una posición en el tablero: un clic pone la pieza elegida (un segundo clic la
  quita), un clic derecho la quita; el bando al que le toca mover, el número de jugada, los derechos de enroque
  (ofrecidos solo cuando el rey y la torre están donde deben), la casilla al paso (solo detrás de un peón que acaba de
  avanzar dos casillas) y Chess960. La FEN de debajo sigue al tablero, y una FEN escrita ahí lo fija. *Listo* se
  ofrece en cuanto la posición se puede jugar, y la pone en el tablero.
- **Una partida de una variante** (su etiqueta `Variant` una de las siete de Lichess), o una FEN que solo escribe una
  variante, se abre con sus reglas en una vista para estudiar: consulte [Variantes del ajedrez](#variantes-del-ajedrez).
- *Copiar PGN* (a la derecha de las pestañas de las jugadas) copia la partida mostrada, con sus etiquetas, sus jugadas
  (las puntuaciones de los motores como comentarios cuando las tiene) y sus variantes. Ctrl+S, o *Guardar la partida
  como PGN…* en la paleta de comandos, escribe lo mismo en un archivo. Los comentarios, los símbolos ($1 o !?), las
  flechas y casillas de color, los relojes y las evaluaciones de un archivo PGN abierto se conservan, y se escriben tal
  como se leyeron.
- **El tablero**: los botones de debajo y ← → Inicio Fin recorren las jugadas, y F (o el último botón) lo gira; un
  clic en una pieza y en una casilla juega una jugada (un peón que corona pregunta por su pieza). *Copiar FEN* copia la
  posición.

### Los jugadores
<!-- en: the-players 1f4f551f -->

Encima y debajo del tablero, cuando la partida tiene jugadores: el nombre de cada uno, la evaluación de su última
jugada según su motor (la puntuación desde el lado de las blancas y la profundidad, en una etiqueta), la jugada que hizo
y el tiempo que tardó, o *le toca jugar*, y a la derecha su reloj tras su última jugada, enmarcado mientras tiene el
turno. Los relojes son los de los `[%clk]` de las jugadas cuando la partida los tiene; si no, se reconstruyen a partir
de su etiqueta `TimeControl` (`300+2`, `10+0.1`: segundos e incremento) y del tiempo de cada jugada, sin que las
jugadas de libro consuman ninguno.

### El análisis
<!-- en: the-analysis 84f8b79a -->

Un motor de la biblioteca busca en la posición mostrada y sigue al tablero (en una partida de una variante, un motor
que conoce la variante: consulte [Variantes del ajedrez](#variantes-del-ajedrez)). La tarjeta muestra su motor y luego
un botón con sus *Threads*, su *Hash* (0: el del motor) y sus *Líneas* (MultiPV), que se abre con un clic: los ajustes
propios del análisis, que se conservan para la próxima vez y no cambian ni el motor de la biblioteca ni ningún torneo
(los demás valores de opciones de la biblioteca se envían como los envía una partida). A la derecha, los hilos que usa
la página Tablero de los de la máquina, en el color de aviso mientras se juega un torneo (su descripción emergente
indica cuántos hilos ocupan las partidas del torneo: el análisis compite con ellas). En el espacio Motores, la tarjeta
empieza por *Analizar* (A); en el espacio Ajedrez, ese botón está entre las herramientas de la página.

La búsqueda se muestra en recuadros (profundidad y seldepth, nodos, velocidad, tiempo, accesos a tablas de finales, lo
lleno que está el hash), las probabilidades de victoria, tablas y derrota cuando el motor las da (`UCI_ShowWDL`), y cada
línea: su puntuación (desde el lado de las blancas, la mejor destacada), su profundidad y sus jugadas en dos renglones,
con figuras (consulte [Apariencia](#apariencia)). Pasar el ratón por una jugada de una línea muestra en el tablero,
enmarcado, la posición tras ella; un clic juega la línea hasta esa jugada. La primera jugada de cada línea se dibuja
como una flecha, la mejor más oscura (**Ajustes** > *Apariencia* > *Las flechas del análisis en la página Tablero* las
quita; las líneas siguen mostrando las jugadas).

**Amenaza** (X) hace que otro proceso del motor busque en la posición pasando el turno: la mejor jugada del rival si
volviera a mover, dibujada como una flecha roja y escrita bajo las líneas (ninguna mientras el bando al que le toca
mover está en jaque).

El análisis espera mientras se muestra otra página, y continúa cuando se vuelve a la página Tablero; *Detener el
análisis* (o A) lo detiene, y un punto en el botón *Tablero* de la barra indica cuándo está en marcha. Su motor no es
uno de los procesos del torneo: el final de un torneo no lo detiene. Detenido el análisis, su motor sigue iniciado para
la siguiente búsqueda, con su tabla hash (y la memoria de GPU de un motor de red neuronal): el botón de encendido junto
al motor, *Liberar el motor* (también en la paleta de comandos), lo cierra, y también el de la amenaza.

### Analizar una partida entera
<!-- en: analysing-a-whole-game 1d1efe43 -->

**Analizar la partida** (G, en la cabecera del gráfico; en el espacio Ajedrez, también en las herramientas de la
página) hace que el motor de análisis (sus hilos y su hash, una línea) busque en cada posición de la partida en
segundo plano, primero 20 ms cada una, luego de nuevo cuatro veces más en cada pasada (80 ms, 0,3 s, 1,3 s, 5 s…),
hasta el tiempo elegido con la flecha junto al botón o en la paleta de comandos (0,3 s, 1,3 s, 5 s, 20 s por posición,
o *hasta que lo detenga*): el gráfico aparece en un segundo o dos y se afina en cada pasada. Las posiciones van de la
última a la primera, lo que permite que el hash del motor guarde lo que viene después de una posición (medido:
alrededor de un 16 % más cerca de las búsquedas largas que de la primera a la última, con el mismo tiempo), empezando
por la posición del tablero. La cabecera del gráfico indica la pasada, el tiempo por posición y el progreso, y una
banda fina bajo su franja de tiempos lo que recibió cada posición; *Detener* (o G) lo detiene.

Cada jugada se juzga por las probabilidades de ganar que perdió quien la jugó, a partir de las puntuaciones del
análisis antes y después de ella (la medida de lichess: 50 % a 0.00, alrededor del 59 % a +1.00): 10 puntos perdidos
es una imprecisión (`?!`), 20 un error (`?`), 30 un error grave (`??`), marcados tras la jugada, en el gráfico y en el
tablero; la jugada que habría jugado el motor nunca se marca. Una jugada se juzga según la última pasada completa; una
marca que la última pasada cambió queda hueca hasta que la siguiente la confirma. N y Mayús+N (o los botones junto a la
navegación) van a la jugada marcada siguiente y a la anterior.

Cada pasada completa se guarda con la partida (en `analyses/` en el perfil): la misma partida, abierta de nuevo desde
cualquier sitio, la muestra de inmediato, y G continúa a partir de las pasadas hechas. El análisis se ejecuta en su
propio hilo con su propio proceso de motor, y sus hilos cuentan en el presupuesto de núcleos; el análisis del tablero
(A) lo pone en pausa, y cuando A busca en una posición de la partida durante más tiempo que la pasada, su valor ocupa
el lugar del de esa posición.

**Varios análisis**: *+ Motor* en la leyenda del gráfico hace que otro motor de la biblioteca analice también la
partida, el mismo tiempo en cada pasada. Cada análisis tiene su color en el gráfico y en el tablero (su mejor jugada
como una flecha mientras el análisis del tablero está detenido), su línea en *Esta jugada* y sus precisiones en la
revisión. Avanzan juntos pasada a pasada, todos a la vez cuando los núcleos lo permiten, uno tras otro si no. Un
análisis juzga las jugadas (el primero; un clic derecho en otro en la leyenda lo convierte en el juez, o lo quita); una
marca queda hueca cuando los análisis no juzgan todos igual la jugada. Las probabilidades de victoria comparan los
motores mejor que los centipeones, que difieren de un motor a otro: toman el WDL de cada motor cuando lo da.

### El gráfico de la partida
<!-- en: the-game-graph 14e02bad -->

Bajo las jugadas, el gráfico de la partida, el mismo que en *Directo* y en *Partidas*:

- **Evaluación**: el análisis que juzga como un área blanca y negra (la ventaja de las blancas por encima de la línea,
  la de las negras por debajo), cada motor que jugó como una curva de su color en sus propias jugadas, los demás
  análisis como curvas discontinuas; las jugadas marcadas sobre la curva; los valores más allá de ±6 dibujados a lo
  largo del borde en el color de aviso. Sin análisis, el área es la media de las evaluaciones de los dos motores.
- Las jugadas de libro rayadas, las fases bajo el eje (la apertura; el medio juego desde la primera posición con 10
  piezas como mucho sin contar los reyes y los peones, o menos de 4 en la primera fila de un bando; el final desde 6
  como mucho, como divide lichess una partida), la zona que conocen las tablas de finales coloreada, los números de
  jugada a lo largo de la parte inferior.
- Bajo el eje, el tiempo de cada jugada: el de las blancas hacia arriba, el de las negras hacia abajo.

Sus pestañas: *Posibilidades de victoria* (a partir del WDL cuando los motores lo dan, con la fórmula de lichess si
no), *V/T/D* (las proporciones que comunicaron los motores, con las victorias de las blancas abajo), *Tiempo* (con el
tiempo de decisión), *Profundidad* (con la seldepth), *Nodos*, *Velocidad*, *Accesos a tablas*, *Acuerdo* (cuánto se
separan las evaluaciones de los dos jugadores, cada jugada frente a la anterior, y las de los análisis en cada
posición) y *Coincidencia de PV* (cuántas medias jugadas de la PV de un motor repiten lo que predijo la del otro); las
que no tienen valores en la partida se omiten, y las que no caben van al menú `⋯`. Al pasar el ratón se ven la jugada
y lo que dijo cada motor; un clic o un arrastre lleva a la jugada. Un clic en una curva de la leyenda la oculta o la
muestra; la flecha de la derecha pliega el gráfico.

### Esta jugada
<!-- en: this-move 41d426ac -->

Bajo las jugadas, sobre la jugada mostrada: lo que dijo el motor que la jugó (su puntuación, profundidad y seldepth,
tiempo, nodos, velocidad, accesos a tablas de finales, según los tenga el PGN), la línea que esperaba tras ella, el
veredicto de cada análisis (la parte de las probabilidades de ganar perdida, el juicio, la mejor jugada y su
puntuación), y con las tablas de finales el resultado tras la jugada y si la jugada conservó el de antes. *Mostrar*
pone una línea en el tablero sin tocar la partida: la posición tras ella, el tablero enmarcado, lo que es, escrito
encima. ← → Inicio Fin y los botones bajo el tablero recorren entonces la línea; Esc, un clic en el tablero o en una
jugada de la partida devuelven la partida. En el tablero, el juicio de la jugada
es una insignia en su casilla, y la respuesta que esperaba su motor, una flecha discontinua.

### Variantes
<!-- en: variations 9c7bf428 -->

Una jugada hecha en el tablero donde la partida siguió otro camino empieza una variante: la partida se queda como llegó,
con sus análisis y su gráfico. Las jugadas muestran las variantes entre paréntesis tras la jugada que reemplazan,
anidadas y numeradas; un clic en una jugada lleva allí, y *Volver a la partida* regresa a la posición de la que sale la
variante. Un clic derecho en una jugada de una variante la promueve (pasa a ser la línea de la que parte, cuyas jugadas
a partir de ahí pasan a ser la variante), la borra junto con las que parten de ella, o la copia. *Copiar PGN* escribe
las variantes, y se leen las de un archivo PGN abierto, anidadas a cualquier profundidad, con sus comentarios y símbolos
(una jugada que no se puede jugar solo termina su variante). El gráfico, los análisis y los juicios son los de la
partida; en una variante, el gráfico marca dónde sale de la partida. En el Tablero de estudio, cada variante empieza en
una línea propia, en el color de su profundidad, y se pliega (consulte [Las herramientas del
comentarista](#las-herramientas-del-comentarista)). Otras partidas pueden pasar a ser variantes de esta, o leerse junto
a ella: consulte [Fusionar y comparar partidas](#fusionar-y-comparar-partidas).

### Las jugadas, la tabla y la revisión
<!-- en: the-moves-the-table-and-the-review 7880f8d8 -->

**Jugadas** escribe la partida como texto corrido: figuras (consulte [Apariencia](#apariencia)), las jugadas de libro
en gris y el final del libro marcado, los juicios en color, la jugada actual enmarcada; al pasar el ratón por una
jugada se ve lo que dijo su motor y su juicio. **Tabla** lista cada jugada con la puntuación de su motor (desde el lado
de las blancas), su profundidad y su tiempo, una barra para el tiempo, y las jugadas marcadas en color.

**Revisión**, una vez analizada la partida: para cada bando su precisión (la de lichess: la de cada jugada según las
probabilidades de ganar que perdió, pesando más las jugadas de los momentos tensos), sus imprecisiones, errores y
errores graves, su pérdida media en centipeones, la parte de sus jugadas que el análisis también jugaría, la
profundidad y el tiempo medios de su motor; su precisión en la apertura, el medio juego y el final; con varios
análisis, las precisiones que da cada uno. Luego los momentos clave, cada uno a un clic: el punto de inflexión (la
jugada que más perdió, con la mejor jugada), los demás errores y errores graves, dónde los dos motores discreparon en
1,5 peones o más durante dos jugadas seguidas, el comienzo del final y el de las tablas de finales. *Quién lo vio
primero* indica, para el punto de inflexión, en qué jugada cada motor que jugó y cada análisis dieron por primera vez
un peón o más al bando que gana. *Copiar el PGN con el análisis* escribe la partida con la evaluación de cada posición
(`[%eval]`), los juicios como NAG y, tras una jugada marcada, la línea que prefería el análisis; *Copiar como BBCode*
da la revisión para un foro.

### Tablas de finales en la página Tablero
<!-- en: tablebases-on-the-board-page 721b71dd -->

Con las carpetas Syzygy de la configuración (*Adjudicación* > tablas de finales), la página Tablero consulta cada
posición de la partida: el gráfico colorea la zona que conocen las tablas, *Esta jugada* indica el resultado tras la
jugada y si la jugada conservó el de antes o lo estropeó, y la revisión marca dónde toman el relevo las tablas. Cada
posición se consulta como si se acabara de hacer una captura o una jugada de peón, lo que es exacto salvo cuando la
regla de las 50 jugadas está cerca. Las tablas son las del proceso del programa: no se consultan mientras se juega un
torneo en él.

### Jugar una partida desde una posición
<!-- en: playing-a-game-from-a-position 8e660482 -->

**Jugar una partida…** juega una partida desde la posición del tablero entre dos motores de la biblioteca, o entre usted y
uno de ellos (ver *Humano* más abajo) (*Blancas* y *Negras*; `<->` los intercambia con sus relojes), con un reloj para
cada uno (minutos y un incremento en segundos; *El mismo para ambos*, o uno para cada uno para dar ventaja de tiempo) y,
si está marcado, una segunda partida con los colores invertidos. Los motores se arrancan con los valores de opciones de
la biblioteca, un motor WinBoard a través del adaptador. El tablero sigue la partida a medida que se juega (retroceder
en ella deja de seguirla hasta que se vuelve a alcanzar su final, o hasta que se hace clic en *Volver a la jugada
actual*), con los relojes, la búsqueda del bando al que le toca mover y *Detener*, que termina la partida sin resultado.
Una partida termina por mate, ahogado, material insuficiente, la regla de las 50 jugadas, una triple repetición, una
jugada ilegal, un motor que se detiene, o una pérdida por tiempo (con 0,1 s de margen en el reloj para que llegue la
jugada). Cada partida se añade, al terminar, a un archivo PGN en `games/` en el perfil (con el nombre de la fecha y de
los motores, y una etiqueta `Termination`), que *Abrir las partidas* lista en el tablero.

Las partidas las juega el cliente de motores propio de RookStudio, al margen de cualquier torneo: se juegan
mientras se juega uno, sin interferir con él. Sus hilos (los del motor que más tiene de los dos, ya que juegan por
turnos) cuentan en el presupuesto de núcleos; cuando las partidas de los torneos en marcha y el análisis ya llenan la
máquina, la tarjeta lo indica y ofrece *Jugar de todos modos* en lugar de *Jugar*. El análisis se detiene cuando
empieza una partida, ya que competiría con sus motores.

Para más de dos partidas, **Un torneo desde esta posición…**, en la misma tarjeta, hace de la posición las
aperturas del próximo torneo: las jugadas que llevan a ella se escriben en un libro PGN en `books/` del perfil, y la
página Nuevo torneo se abre con él en *Aperturas*, en orden, y los dos motores de la tarjeta como A y B de un match.
Cada apertura se juega dos veces, con los colores invertidos, tantas veces como diga el número de partidas del torneo.
Cuando se juegan jugadas desde la posición en la partida y sus variantes (las jugadas candidatas de un estudio, jugadas
en el tablero o leídas de un PGN), **Un torneo de sus N jugadas…** da a cada una una apertura propia: cada candidata
se juega tantas veces como las demás, y la pestaña *Aperturas* del torneo da los resultados de cada una. La paleta de
comandos ofrece ambos.

**Humano**, primero en las listas de *Blancas* y *Negras*, es usted: juega ese bando usted mismo; sus jugadas se hacen en
el tablero con el ratón, en el tablero plano como en el 3D (un peón que llega a la última fila pide su pieza). El
tablero se gira para dejar su bando abajo en cada partida (*Girar* lo sigue girando), solo toma sus piezas en su turno
(la tarjeta muestra *Le toca mover*), y un clic mientras mira una jugada anterior lo devuelve a la partida. Su reloj
corre como el de un motor, pérdida por tiempo incluida: dese más tiempo que al motor desmarcando *El mismo para ambos*.
Mientras juega, lo que piensa el motor se guarda aparte (su evaluación, su profundidad y su línea, y por tanto la barra
de evaluación y la curva del gráfico); la partida terminada lo tiene, lista para *Analizar la partida*. *Abandonar la
partida* la termina en cualquier momento, ganada por el motor; con una segunda partida, esta sigue, con su color
invertido. Sus partidas se guardan con su nombre de usuario, y solo el motor cuenta en el presupuesto de núcleos. No se
puede deshacer una jugada, y el motor juega a plena fuerza salvo que su tarjeta fije una menor (`UCI_LimitStrength` y
`UCI_Elo`, o `Skill Level`, si los tiene).

En una vista para estudiar, la tarjeta también lleva a la página Jugar: una partida suya contra un motor con la fuerza
que elija, con sus aperturas, una ventaja, jugadas deshechas y pistas, y sus ayudas ocultas hasta el final (consulte
[La página Jugar](#la-página-jugar)).

### El Tablero de estudio
<!-- en: the-study-board 165eb3bd -->

En una vista cuyo Tablero es *Para estudiar* (consulte [Vistas](#vistas)), la página Tablero es donde se leen y se
escriben las partidas. El tablero está a la izquierda; a la derecha, la franja de la partida y luego seis pestañas, de
Alt+1 a Alt+6:

- **Notación**: la línea de título de la partida y sus cabeceras (consulte [Cabeceras](#cabeceras)), luego las jugadas,
  sus comentarios, símbolos y variantes, escritos en su sitio (consulte [Notación](#notación)); la tabla de las jugadas
  y la revisión están en pestañas propias (consulte [La revisión de una partida](#la-revisión-de-una-partida));
- **Análisis**: hasta cuatro motores uno junto a otro (consulte [Varios motores uno junto a
  otro](#varios-motores-uno-junto-a-otro)), y la nube y las tablas de finales de Lichess cuando las eligió (consulte
  [En línea para el análisis](#en-línea-para-el-análisis)), con el gráfico de la partida;
- **Árbol**: las jugadas hechas desde la posición en sus bases de datos, sus libros y en Lichess (consulte [La pestaña
  Árbol](#la-pestaña-árbol));
- **Referencias**: las partidas más fuertes de la posición (consulte [Partidas de referencia](#partidas-de-referencia));
- **Preguntas**: el asistente (consulte [Preguntas](#preguntas));
- **Finales**: lo que dicen las tablas de finales de la posición, cuando quedan siete piezas o menos (consulte [La
  pestaña Finales](#la-pestaña-finales)).

La franja sobre las pestañas dice de dónde viene la partida y qué ha sido de ella: *Guardar* (Ctrl+S) con su estado
(*Modificada: 2 cambios*, luego *Guardada en «Mega»*), el lugar de la partida en la lista de la que vino,
con la partida anterior y la siguiente (Ctrl+← y Ctrl+→), y *Recientes* (consulte [Las partidas recientes y la
lista](#las-partidas-recientes-y-la-lista)). Con la biblioteca vacía, las pestañas Análisis, Preguntas y Revisión
ofrecen descargar Gaia con un clic. *Exportar…*, bajo el tablero, convierte la partida en una página para reproducir, un
diagrama, un GIF animado o un PDF; <kbd>Ctrl</kbd>+<kbd>Mayús</kbd>+<kbd>C</kbd> copia el diagrama de la posición
(consulte [Exportar e imprimir](#exportar-e-imprimir)).

Una jugada se puede escribir además de jugarla: su primera letra abre un campo sobre las pestañas, que ofrece las
jugadas legales que empiezan así, con las letras de las piezas del idioma de la interfaz: K Q R B N en inglés y en
chino, R D T F C en francés, K D T L S en alemán, R D T A C en español y en italiano, R D T B C en portugués de Brasil,
Кр Ф Л С К en ruso. Las letras inglesas también se leen siempre: `Ng` ofrece las mismas jugadas que el alemán `Sg`. Una
letra con dos sentidos ofrece los dos: en francés, español, italiano y portugués, R da primero las jugadas del rey y
luego las de la torre, marcadas *torre (en inglés)*; en ruso, К da las jugadas del caballo y las del rey, Кр solo las
del rey. Las casillas a las que van las jugadas ofrecidas se marcan con un punto en el tablero, con la flecha de la
primera dibujada: ↑ y ↓ eligen otra, Intro juega la elegida, un clic juega cualquiera de ellas, y `0-0` también es el
enroque. El mismo campo recibe las jugadas de los ejercicios de la página Entrenamiento (los ejercicios tácticos, sus
errores, adivinar las jugadas, los finales) y de las partidas de la página Jugar. La interfaz escribe las jugadas con
las mismas letras (la notación cuando *Figuras en la notación* está desactivado, las líneas de los motores, la
revisión); el PGN conserva la SAN inglesa, como la leen todos los programas, y los comentarios del asistente conservan
las letras de su propio idioma. Las letras del Tablero de los motores pasan entonces a Alt: Alt+F gira el tablero, Alt+A
inicia o detiene el análisis, Alt+X muestra la amenaza, Alt+G analiza la partida, Alt+N y Alt+Mayús+N van a la siguiente
y a la anterior jugada que marcó el análisis.

### Varios motores uno junto a otro
<!-- en: several-engines-side-by-side 43f5e1fe -->

En la pestaña Análisis del Tablero de estudio, hasta cuatro motores de la biblioteca analizan juntos la posición, cada
uno en una tarjeta: su color y su nombre, su evaluación (del lado de las blancas), su profundidad y su profundidad
selectiva, su velocidad y sus hilos, su mejor línea, y sus demás líneas plegadas en una (un clic las despliega). Al
pasar el ratón por una jugada de una línea, el tablero muestra la posición tras ella; un clic juega la línea hasta esa
jugada. **+ Un motor** lista los motores de la biblioteca, con los del análisis marcados (↑ ↓ eligen uno, Intro lo
añade), y *Descargar un motor…*, los motores populares de la página Motores; un motor añadido se pone a buscar al
momento. Alt+A, o *Analizar*, los inicia y los detiene todos, y los motores se conservan para la próxima vez.

En el tablero, la mejor jugada de cada motor es una flecha de su color: azul oscuro, naranja claro, verde azulado y
gris, del primer motor al cuarto, también con distinta luminosidad. Los motores que juegan la misma jugada comparten una
flecha, del color del primero de ellos, con su número junto a su inicio. La línea de arriba de la pestaña dice lo mismo
con palabras: qué motores coinciden, en qué jugada, y cuánto se separan sus evaluaciones (*7…Be7 según Stockfish y Gaia
· 7…Qb6 según Leela · sus evaluaciones en un margen de 0.11*), o el mate que ve un motor; no hace falta distinguir
ningún color. Con un solo motor, las flechas son las de sus líneas, como en el Tablero de los motores.

**Hilos**: el análisis tiene un único número de hilos, fijado desde el botón de arriba (*24 / 32 hilos*), repartido a
partes iguales entre sus motores. El menú de un motor (`…`) fija sus líneas, su hash y, a mano, sus hilos, que el
reparto de los demás deja entonces aparte. Un motor que busca en una tarjeta gráfica (*Usa una GPU* marcado en la
biblioteca, o un motor como Lc0 cuya opción *Backend* nombra un backend de GPU) conserva sus propios hilos, y el reparto
no los cuenta. Un torneo que se juega en este ordenador conserva sus núcleos: el análisis ocupa como máximo lo que dejan
sus partidas, y el botón dice cuántos ocupan estas. Estos ajustes son propios del análisis: ni el motor de la biblioteca
ni un torneo los ven.

**El primer motor** es el del análisis: lo usan la revisión de la partida (Alt+G), la amenaza (Alt+X, o el menú del
primer motor), las preguntas y los comentarios del asistente. Un motor arrastrado por su nombre sobre otro ocupa su
lugar, y arriba del todo pasa a ser el primero; *Hacerlo el primero*, en su menú, hace lo mismo. Cuando la partida tiene
un análisis del nuevo primer motor, ese análisis juzga las jugadas y dibuja la curva del gráfico de la partida. Las
evaluaciones de cada motor en las posiciones de la partida que buscó se muestran en el gráfico como una línea fina de su
color (*análisis en directo*), y las del primer motor como la curva mientras la partida no tiene análisis.

Mientras se juega en Lichess una de sus partidas, todos los motores se detienen al momento, y el Tablero de estudio no
muestra ninguna de sus flechas (consulte [Juego limpio](#juego-limpio)). *Liberar los motores del análisis*, en el
menú de un motor o en la paleta de comandos, termina sus procesos. Cada gesto de la pestaña está en la paleta de
comandos (Ctrl+K): un motor añadido, hecho el primero o quitado, sus ajustes, los hilos del análisis.

### Un motor fijado en una posición, la siguiente jugada, todas las jugadas
<!-- en: an-engine-kept-on-a-position-the-next-move-every-move fa85c1b2 -->

La tarjeta de cada motor, en la pestaña Análisis del Tablero de estudio, tiene tres gestos más. **Fijar aquí** (Alt+P
para el primer motor) deja el motor en la posición mostrada mientras usted recorre la partida: su tarjeta dice dónde
está (*Fijado: tras 7…Cfd7, juegan las blancas · el tablero está en otra parte*), sus líneas siguen siendo las de esa
posición, y **Volver** lleva allí el tablero, donde el motor vuelve a seguirlo; los demás motores siguen el tablero.
Mientras usted está en una arena de Lichess, Alt+P sigue siendo la pausa de la arena.

**Sin esta jugada**, bajo la mejor línea, deja esa jugada fuera de la búsqueda del motor (el *searchmoves* de UCI): su
tarjeta muestra la siguiente jugada y su línea, y cuánto queda por detrás de la mejor. Se pueden dejar fuera varias
jugadas seguidas; cada una vuelve desde su etiqueta (*sin 8.h4 ×*). Una búsqueda con jugadas excluidas no es el valor de
la posición: la barra de evaluación, los veredictos de los motores, el gráfico y los análisis guardados la dejan de
lado.

**Todas las jugadas** (Alt+E) busca todas las jugadas legales a la vez, un cuarto de segundo cada una (de 3 a 20
segundos), y luego vuelve a las líneas del análisis. Deja una tabla de las jugadas, la mejor primero, cada una con su
evaluación (la de las blancas) y lo que hace: una captura, un jaque, el enroque, una amenaza que crea (*amenaza
9.Axh7+*), una pieza que deja colgada (*deja el caballo colgado (8…Axg5)*) o la respuesta que la refuta. Un clic juega
una jugada. Alt+E otra vez la cierra.

**Copiar las líneas** pone las líneas del motor en el portapapeles, con el motor, la profundidad y la FEN, con las
letras de las piezas de la interfaz; *Copiar las líneas en inglés*, en el menú del motor, para un foro que se lee en
todas partes. Cada gesto está también en Ctrl+K.

### Lo aguda que es una posición
<!-- en: how-sharp-a-position-is 306d629e -->

Junto a las líneas de cada motor, una palabra dice lo difícil que es la posición de jugar para el bando al que le toca:
**tranquila** (aguantan cuatro jugadas o más, y la evaluación no se mueve), **técnica** (aguantan dos o tres),
**aguda** (solo aguanta una, o la evaluación se mueve 0,75 o más de una profundidad a la siguiente), **muy aguda**
(ambas cosas). Una jugada aguanta cuando queda a menos de 0,50 de la mejor, mantiene una evaluación ganadora o mantiene
el veredicto de las tablas. Las palabras que siguen dicen cuántas jugadas se contaron y cuáles: las líneas mostradas
(hacen falta al menos tres para contarlas), o todas las jugadas legales una vez que *Todas las jugadas* las ha
sopesado.

### Jugadas prácticas
<!-- en: practical-moves f40649fa -->

Bajo los motores, *Contra un humano de 1500, rápida* (el nivel y el ritmo se conservan de una vez para otra) busca la
jugada práctica: entre las jugadas que el primer motor sitúa a menos de 0,3 peones de su mejor jugada (o, cuando las
tablas conocen la posición, las que mantienen su veredicto), la que mejor puntúa contra un jugador de ese nivel, en las
partidas de ese nivel. Con una cuenta de Lichess vinculada, las partidas son las del explorador de Lichess en el grupo
de rating y el ritmo del nivel (*Lichess 1400–1600, rápida*); sin ella, las de sus bases de datos cuyos jugadores tienen
un rating medio dentro de la franja del nivel, sea cual sea su ritmo. La puntuación de una jugada cuenta a partir de 200
partidas a ese nivel; fuera de las partidas conocidas, la jugada práctica es la que deja al rival menos respuestas
buenas, según el motor: un motor propio, en un hilo, busca las respuestas a cada candidata, y la tabla dice cuántas
aguantan (*2 de 31*). Nunca una jugada perdedora.

La tabla da cada candidata, su evaluación según el motor (la de las blancas), su puntuación contra ese nivel y sus
partidas a ese nivel, con la mejor del motor marcada *mejor* y la jugada práctica *práctica*; una vez que Maia-3 está en
su perfil, una columna *Jugada a 1500* da la proporción de jugadores del rating de la página Jugar que harían cada
candidata (*46 %*: el 46 % de los jugadores de 1500 la jugaría; consulte [Un rival de estilo
humano](#un-rival-de-estilo-humano)), salvo en Chess960. En el tablero, la jugada práctica es la flecha azul, y la mejor
del motor, la gris. Una frase lo resume, ceñida a las cifras: *La jugada práctica: 4.Cg5 — a 0.13 de la mejor del motor,
y 58 % esperado a este nivel.* Cuando las partidas lo muestran, continúa con la respuesta más jugada a ese nivel a lo
largo de la línea y lo que la castiga, la respuesta del motor: *Tras 4…d5 5.exd5, la respuesta más jugada al nivel 1500
es 5…Cxd5? (46 % para las Negras), que 6.Cxf7 castiga.* Las jugadas prácticas necesitan el análisis en marcha (Alt+A).
Lo que sale de la máquina: con una cuenta vinculada, la posición y el nivel, al explorador de Lichess; sin ella, nada.
Se bloquea con la pestaña Análisis mientras se juega en Lichess una de sus partidas.

### La disposición de la página Tablero
<!-- en: the-board-pages-layout d2c56acd -->

*Disposición*, junto a *Recientes* encima de las pestañas (y en Ctrl+K, *Disposición: …*), organiza el Tablero de
estudio:

- *Una pestaña cada vez*: la notación es la primera de las seis pestañas, como antes;
- *Notación sobre el análisis*: la notación encima de las otras cinco pestañas, ambas a la vista;
- *Lado a lado*: la notación y las otras pestañas una junto a otra, a la derecha del tablero;
- *El tablero en el centro*: la notación a la izquierda del tablero, las otras pestañas a su derecha.

Los tiradores entre el tablero y los paneles, y entre la notación y las otras pestañas, se arrastran: el tablero crece o
se encoge, la notación ocupa más o menos sitio. La disposición y sus proporciones se guardan en la vista, así que cada
vista conserva la suya; una vista con la página Análisis empieza con la notación sobre el análisis, las demás con
pestañas. Una ventana demasiado estrecha para dos paneles junto al tablero vuelve a una pestaña cada vez, y lo dice,
hasta que sea más ancha. Ningún panel flota nunca aparte.

### Tableros electrónicos
<!-- en: electronic-boards f3eec68c -->

Un tablero DGT (también llamado e-board) sigue al Tablero de estudio: las jugadas hechas con sus piezas entran en la
partida como las del ratón, una jugada deshecha en el tablero retrocede también en la partida, y otra jugada hecha
entonces crea una variante.

- **Conectarlo.** Un tablero DGT por USB se ofrece en la esquina de la ventana en cuanto se conecta: *Usarlo* (Intro).
  Ningún otro puerto serie se abre nunca sin su clic: *Probar*, en *Ajustes › Tablero electrónico*, pregunta a un puerto
  si tiene detrás un tablero DGT. Un tablero DGT Bluetooth se empareja primero en los ajustes del sistema; aparece
  entonces como un puerto más (Linux: */dev/rfcomm…*; Windows: su puerto COM; macOS: */dev/cu.DGT…*).
- **En Linux**, el puerto del tablero pertenece a un grupo (*uucp* en Arch y Fedora, *dialout* en Debian y Ubuntu). Si
  el sistema lo niega, el Tablero dice qué grupo: añádase a él (`sudo usermod -aG uucp $USER`), y luego cierre la sesión
  y vuelva a abrirla. RookStudio nunca ejecuta sudo por sí mismo.
- **La pastilla** de la línea de título del Tablero indica de un vistazo el estado del tablero DGT: *Conectando…*,
  *DGT · 99 %* (su batería), o cuántas casillas difieren. Un clic abre su detalle en la columna: su número, firmware,
  puerto, batería, en qué sentido está colocado, *Dar la vuelta al tablero* y *Desconectar*.
- **Cuando los dos tableros difieren**, la pantalla muestra las casillas que hay que corregir: la pieza que hay que
  poner, dibujada tenue en un anillo verde discontinuo, un anillo rojo alrededor de una pieza que hay que quitar, uno
  naranja alrededor de otra pieza. No se toma ninguna jugada del tablero hasta que sus piezas estén como las de la
  pantalla; cuando lo están, un sonido breve y una línea verde lo indican. Tras un clic en otro punto de la partida, una
  jugada a la que se vuelve o una partida nueva, primero se vuelve a colocar el tablero. *Tomar la posición del
  tablero…* abre en su lugar el editor de posiciones con sus piezas; *Ocultar* (Esc) guarda el aviso en la pastilla.
- **Una jugada se toma** cuando las piezas han estado quietas 0,3 s (*Ajustes › Tablero electrónico*: al instante, o
  tras 1 s): una pieza deslizada por el tablero o sostenida sobre una casilla no hace ninguna jugada. El enroque
  funciona con el rey primero o con la torre primero, una captura con la pieza capturada retirada antes o después, y la
  pieza puesta en la última fila decide la promoción. Una jugada que las reglas prohíben se nombra, y nada entra en la
  partida.
- **Colocar una posición.** Mientras un tablero DGT está conectado, el editor de posiciones (*Editar la posición*) sigue
  sus piezas: póngalas en el tablero y la pantalla las muestra al instante. El tablero no sabe a quién le toca: N lo
  cambia. Un clic en el tablero del editor lo devuelve al ratón (*Fuente*: *El ratón*, *El tablero electrónico*). Intro
  es *Listo*, Esc *Cancelar*. *Tomar la posición del tablero…*, en el aviso de las diferencias, también lo abre.
- **Desconectado durante una partida**, el tablero deja que la partida siga en la pantalla; se vuelve a conectar solo
  cuando regresa, y su posición se compara con la de la partida. El último tablero usado se vuelve a conectar siempre
  que está ahí (salvo si *Volver a conectar este tablero* está desmarcado). Se avisa de su batería al 20 % y al 10 %.

- **Jugar contra un motor o en Lichess.** Sus jugadas hechas en el tablero se juegan como las juega un clic: al motor
  cuando le toca, a Lichess al instante (una partida por correspondencia sigue esperando Intro). La jugada del rival se
  muestra en grande encima de las pestañas, como flecha discontinua en el tablero y en la pastilla (*DGT · jugada del
  rival*), hasta que usted la haga por él en el tablero; otra jugada hecha en su lugar se nombra, y no se envía nada
  mientras los dos tableros difieran. Contra un motor, su reloj solo arranca una vez que la jugada del motor está en el
  tablero. Una jugada deshecha en el tablero no deshace nada en la partida: *Deshacer jugada* (Ctrl+Z) sí, contra un
  motor. El bloqueo del juego limpio en Lichess no cambia: el tablero muestra la posición de la partida, nada más.
- **Un reloj DGT** (DGT 3000) conectado al tablero muestra los relojes de la partida contra un motor o en Lichess, y la
  jugada del rival con un pitido hasta que usted la haga en el tablero. Póngalo primero en su opción 25 (enciéndalo,
  elija 25 con + y −, confirme con el botón central): fuera de ella, rechaza los tiempos, y el Tablero lo indica. El
  tiempo de las blancas está a su izquierda (*Ajustes › Tablero electrónico*, o Ctrl+K *Reloj DGT: intercambiar los
  lados de las blancas y las negras*). En una partida introducida en el tablero, con el reloj contando por sí solo
  (cualquier opción salvo la 25), cada pulsación de su palanca escribe el tiempo restante del bando que la pulsó en la
  jugada recién hecha ([%clk]). El detalle del tablero muestra los tiempos del reloj.

### Notación
<!-- en: notation 18ec258b -->

La notación se escribe en su sitio, sin ningún cuadro de diálogo:

- **Comentarios**: Intro escribe un comentario tras la jugada mostrada, Mayús+Intro uno antes de ella; Intro lo guarda,
  Esc lo descarta. Un clic en un comentario lleva a su jugada, un doble clic lo corrige. Un comentario se puede escribir
  en varios idiomas (consulte [Un comentario en varios idiomas](#un-comentario-en-varios-idiomas)).
- **Símbolos**: `!` y `?` escritos ponen el símbolo de la jugada, y un segundo signo justo después forma el par (`!!`,
  `??`, `!?`, `?!`); `=`, `~` y pares como `+=`, `=+`, `+/-`, `-/+`, `+-`, `-+` ponen el de la posición (igualada, poco
  clara, ventaja de las blancas o de las negras, ligera, clara o decisiva). La barra sobre las jugadas tiene todos los
  símbolos estándar en tres grupos: la jugada (también jugada única y novedad), la posición (también con compensación)
  y el juego, plegado bajo *Más…*: la iniciativa, el ataque, el contrajuego, la ventaja de espacio, la ventaja de
  desarrollo, el zugzwang, los apuros de tiempo, con la idea, dirigido contra, mejor es, peor es. Un símbolo de un bando
  va al bando que acaba de jugar (el zugzwang: al bando que juega), y Mayús+clic al otro; la descripción emergente de
  cada uno da su nombre y su número estándar, y Ctrl+K lo encuentra por su nombre (*Símbolo: con iniciativa*). *Mejor
  es*, *con la idea* y los de su clase se muestran delante de su jugada, como los imprimen los libros, y se escriben
  tras ella en el PGN. Un símbolo puesto otra vez se quita; al pasar el ratón por una jugada se nombran sus símbolos.
- **Enlaces**: Ctrl+L mientras se escribe un comentario abre una tarjeta debajo: una partida que citar (la elegida en la
  lista de una base de datos, o una reciente), una página web con su texto y su dirección, o una imagen (consulte [Una
  imagen en un comentario](#una-imagen-en-un-comentario)), con ← → para pasar de una a otra. En la notación, una
  partida citada es una pastilla con sus jugadores, su evento y su año: al pasar el ratón dice su fecha, su ronda y su
  base de datos, y un clic la abre en el Tablero en su jugada, y Ctrl+Tab vuelve; una partida que su base de datos ya no
  tiene con su número se busca por sus jugadores, su fecha y su ronda en sus bases de datos. Una página web es una
  pastilla con su sitio, cuya dirección se lee al pasar el ratón antes de que un clic la abra en su navegador. En el
  PGN, una página web es su texto seguido de la dirección entre corchetes angulares, y una partida citada su texto con
  un comando `[%rs game …]`, legible en cualquier programa.
- **Variantes**: una jugada distinta de la de la partida, hecha en el tablero o escrita, abre una variante. Con Mayús
  pulsada al hacer la jugada se reemplazan las jugadas siguientes, y con Ctrl se pregunta: una variante, una nueva línea
  principal, o las jugadas siguientes reemplazadas (Esc no juega nada). *Preguntar qué hacer con una jugada que se
  aparta de la partida* (*Ajustes* > *Apariencia*) pregunta cada vez.
- **Supr** borra las jugadas desde la mostrada; **Alt+↑** promueve la variante un nivel, hasta llegar a la línea
  principal.
- **Una planilla**: una jugada escrita que no se puede hacer se conserva tal como está escrita con Tab, y queda en
  espera en naranja con las siguientes hasta que se repara (consulte [Una planilla transcrita, y las partidas de un
  evento](#una-planilla-transcrita-y-las-partidas-de-un-evento)).
- **Partidas largas comentadas**: las variantes en un color por profundidad y plegadas, los diagramas (Ctrl+D), las
  jugadas nulas (Alt+0), la partida que empieza en una jugada posterior y la ortografía de los comentarios (consulte
  [Las herramientas del comentarista](#las-herramientas-del-comentarista)).
- **Por una partida larga**: ↓ entra en la variante que reemplaza a la jugada siguiente, ↓ otra vez en la siguiente
  junto a ella, y ↑ vuelve a la línea de la que sale (la línea elegida de la pestaña Árbol conserva ↑ ↓). **Ctrl+G** va
  a una jugada por su número: `34` la de las blancas, `34…` o `34b` la de las negras, en la línea mostrada. **Ctrl+F**
  busca una jugada tal como la escribe la notación (con las letras de su idioma, Dc2, o con las inglesas, `Qc2`) o una
  palabra de los comentarios, también en las variantes: Intro la siguiente, Mayús+Intro la anterior, Esc cierra la
  búsqueda. *La rueda del ratón sobre el tablero recorre las jugadas* (*Ajustes* > *Apariencia*) hace que la rueda las
  recorra.
- **Ctrl+Z** deshace cada cambio (una jugada, un comentario, un símbolo, una marca, una cabecera) y **Ctrl+Y** lo
  rehace; una línea bajo la notación dice qué se hizo y cómo deshacerlo.

*Figuras en la notación* (*Ajustes* > *Apariencia*) muestra las piezas como figuras. Los comentarios del asistente se
distinguen de los suyos, en gris azulado y en cursiva, tras un bocadillo, o en un recuadro bajo su nombre tras un
comentario que ya estaba (consulte [Los comentarios del asistente](#los-comentarios-del-asistente)). Cuando sus estudios
de teoría comentan la posición mostrada, *Teoría · 3* sobre las jugadas lleva a sus notas en la pestaña Árbol (consulte
[Estudios de teoría](#estudios-de-teoría)).

**La partida de un torneo**, en cualquiera de los dos estilos de su PGN (el de fastchess `{+0.35/18 1.234s, n=…}` o el
estilo ChessBase `[%eval]`, `[%clk]` y `[%emt]`), tanto si se abre desde su archivo como desde una base de datos que la
importó o desde un torneo leído como base de datos, muestra condensados los comentarios de sus motores: junto a cada
jugada, en gris y en pequeño, la evaluación que dio su motor (para las blancas, como la barra y la curva) y su
profundidad, *+1.44/22*, con el final del libro marcado. Al pasar el ratón por una jugada se ve el resto: su motor y su
bando, la evaluación también desde su lado, la profundidad y la profundidad selectiva, el tiempo y cuándo se decidió por
la jugada, los nodos y la velocidad, los accesos a las tablas de finales, sus posibilidades de victoria, tablas y
derrota, y la línea que esperaba tras ella, escrita en jugadas. El botón derecho sobre la jugada muestra esa línea en el
tablero, la convierte en variante desde donde la partida la dejó (Ctrl+Z la quita), o copia el comentario del motor tal
cual. La línea bajo las jugadas elige lo que se muestra junto a ellas: la evaluación y la profundidad, también el
tiempo, o nada (también con Ctrl+K). El PGN no cambia: Ctrl+S y *Copiar PGN* vuelven a escribir el comentario de cada
motor tal como se leyó, con todos sus campos, mientras los datos de la jugada sigan siendo los mismos.

### Un comentario en varios idiomas
<!-- en: a-comment-in-several-languages d057e37d -->

Un comentario se puede escribir en varios idiomas, para los lectores de cada uno (otros programas los llaman comentarios
multilingües). No se traduce nada: cada texto es el que alguien escribió.

- **Lectura.** La notación muestra el comentario en el idioma de la interfaz, o si no en inglés, o si no en el primer
  idioma en que se escribió; un texto escrito sin idioma se muestra a todos los lectores, antes que él. Unas pequeñas
  pastillas tras el comentario (*EN FR DE*) nombran sus idiomas, con el mostrado enmarcado: un clic en otro lo muestra,
  para ese comentario, hasta que se cierre RookStudio. Al pasar el ratón por una pastilla se nombra su idioma.
- **Escritura.** Intro sobre la jugada abre el comentario como antes, con *+ un idioma* sobre su campo: el comentario
  tiene entonces ahí una pestaña por idioma, con la del idioma en que se escribe enmarcada, y un clic en otra lleva a
  ella. **Alt+L** pasa a la pestaña siguiente; en la última añade el inglés cuando el comentario no lo tiene, y si no
  abre la lista de idiomas: los ocho del programa por sus propios nombres, y cualquier otro por su código (`nl`, `pl`,
  `pt-br`), ↑ ↓ e Intro, Esc de vuelta al comentario. Cuando un segundo idioma se une a un comentario escrito sin
  pestaña, ese texto toma el idioma de la interfaz. Ctrl+K *Comentario en otro idioma…* abre el comentario de la jugada
  mostrada con la lista. Una pestaña vaciada quita su idioma cuando Intro guarda el comentario; si el único idioma que
  queda es el de la interfaz, el comentario vuelve a ser uno normal. Fuera del comentario, Alt+L sigue siendo *Partidas
  como esta*.
- **En el PGN**, cada idioma es un comentario propio, abierto por su marca:
  `18. Rxf2! {[%lang en] The only move…} {[%lang fr] Le seul coup…} 18... Qxf2`. Otro programa los muestra uno tras
  otro; RookStudio los vuelve a leer tal como estaban, y escribir lo que se leyó no cambia nada. Un comentario escrito
  en un solo idioma sin pestaña sigue siendo un comentario normal.
- **Los comentarios del asistente** se marcan con el idioma en que están escritos (francés o inglés). Una vez corregido,
  el comentario del asistente pasa a ser suyo, en el mismo idioma. *Anotar la partida* añade sus frases a un comentario
  normal como texto normal, y a un comentario en varios idiomas en el de la interfaz.
- **Un texto normal junto al idioma de la interfaz.** Un comentario de otra procedencia puede contener un texto sin
  marca junto a un texto en el idioma de la interfaz: su pestaña se llama *Sin marca*, y todos los lectores lo ven.
  Cuando se añade otro idioma, se une al texto de la interfaz, delante de él.
- **Importaciones.** Una base de datos CBH o 2CBH importada conserva los idiomas de sus textos, cada uno en el suyo; un
  texto de cualquier idioma queda como texto normal.
- **La búsqueda** en una base de datos y **Ctrl+F** en la partida buscan en todos los idiomas. Las notas de teoría de la
  pestaña Árbol y las tarjetas de entrenamiento del repertorio muestran el de la interfaz.
- **Exportaciones.** La página HTML de una partida muestra el idioma del navegador del lector, y los demás a un clic en
  sus pastillas. El PDF imprime los comentarios en el idioma de la interfaz, o en todos, cada uno tras su código:
  *Comentarios en* en la hoja Exportar, que se muestra cuando la partida tiene comentarios en varios idiomas. Los
  archivos PGN, *Copiar PGN* y Ctrl+S conservan todos los idiomas. Un estudio de Lichess recibe todos los idiomas, un
  comentario por cada uno; Lichess muestra sus textos sin las marcas.

### Limpiar una partida
<!-- en: cleaning-a-game b53bc027 -->

*Limpiar la partida…* (Ctrl+K) muestra una hoja en lugar de las jugadas: toda la partida, o lo que viene tras la
jugada mostrada, y una casilla de verificación por cada parte con cuántas tiene la partida: sus comentarios, los del
asistente, las variantes, los símbolos, las flechas y casillas, las evaluaciones, los tiempos de reloj, las preguntas
de entrenamiento, las posiciones críticas, y una línea que corta las variantes a una longitud (consulte [Las
herramientas del comentarista](#las-herramientas-del-comentarista)). Lo que se quita se dice antes de que Intro lo
quite; Ctrl+Z lo recupera. Las casillas de verificación recuerdan su última elección.

Las partidas de una base de datos se limpian de la misma manera: **N** en la barra de las partidas elegidas (o Ctrl+K,
*Limpiar las partidas elegidas…*) muestra la hoja en lugar de la lista, para las partidas elegidas, las del filtro o
las de toda la base de datos. Lo que contienen se cuenta en segundo plano, y la limpieza también se hace en segundo
plano, con su progreso y *Cancelar*; Ctrl+Z la deshace, y por encima de 1.000 partidas antes se guarda una versión de
la base de datos (consulte [Copias de seguridad y versiones](#copias-de-seguridad-y-versiones)). La exportación PGN
tiene las mismas partes bajo *Qué conserva*, sin cambiar la base de datos.

### Las herramientas del comentarista
<!-- en: the-annotators-tools 1f6ff6a1 -->

Las partidas largas comentadas tienen sus propias herramientas en el Tablero de estudio. Cada cambio que hacen se
deshace con Ctrl+Z; plegar no cambia nada en la partida.

- **Variantes plegadas.** Cada profundidad de variante tiene su color y su sangría: azul, verde, violeta, y otra vez
  azul; cada una empieza en una línea propia, y la línea de la que sale continúa debajo. Un clic en **▾** pliega una
  variante, en **▸** la despliega. Plegada, muestra su primera jugada y lo que oculta: *18.Kg1? … (13 jugadas, 2
  variantes dentro)*. **Alt+V** pliega o despliega la variante en la que está (en las jugadas de la partida, la primera
  tras la jugada mostrada); **Alt+Mayús+V** pliega todas las variantes salvo la línea en la que está. *Plegar todo*,
  *Todo salvo esta línea* y *Desplegar todo* están sobre la notación, junto a *Variantes*, y en Ctrl+K (*Plegar todas
  las variantes*, *Plegar todo salvo esta línea*, *Desplegar todas las variantes*). Entrar en una variante plegada (un
  clic, las flechas, Ctrl+G, Ctrl+F) la despliega. El plegado se guarda con la partida mientras RookStudio está abierto
  (Ctrl+Tab, las partidas recientes), y nunca se escribe en el PGN. Otros programas lo llaman contraer y expandir las
  variantes.
- **Análisis largos cortados.** *Limpiar la partida…* tiene una línea más: *Variantes cortadas a [6] medias jugadas*.
  Una variante más larga se corta tras ellas, y las variantes que salen de ella después del corte se van con ella; los
  comentarios y símbolos de las jugadas conservadas se quedan. La hoja lo cuenta primero (*1 línea cortada, 2 jugadas
  quitadas (18.Kg1… termina en 20…Nfxd3+)*), en toda la partida o tras la jugada mostrada, y en las partidas de una base
  de datos en segundo plano, como las demás partes.
- **Un diagrama.** **Ctrl+D**, o **⊞** al final de la primera fila de símbolos, marca un diagrama después de la jugada
  mostrada, y lo vuelve a quitar. Se escribe `$220` en el PGN, que el PDF dibuja como un diagrama. La notación dibuja un
  pequeño tablero después de la jugada, desde el lado desde el que se muestra el tablero, con la jugada y sus flechas;
  un clic sobre él lleva a la jugada. *Ajustes* > *Apariencia* > *Notación* > *Diagramas* elige cuáles: las marcadas,
  las marcadas y los momentos clave de la revisión (sus errores y errores graves), o ninguno. Solo se dibujan los
  diagramas a la vista.
- **Una jugada nula.** **Alt+0** (o Ctrl+K *Hacer una jugada nula*, o `--` escrito en el campo de jugada) deja pasar al
  bando al que le toca, para que el otro bando juegue dos veces y muestre su amenaza. Se muestra como **—** en la
  notación y se escribe `--` en el PGN, como lo leen otros programas (también se lee `Z0`). Se rechaza en jaque: el
  bando al que le toca debe responder primero al jaque.
- **La partida empieza aquí.** El botón derecho sobre una jugada de la partida: *La partida empieza aquí* quita las
  jugadas anteriores a ella y la propia jugada; la posición después de ella pasa a ser el inicio de la partida (las
  etiquetas SetUp y FEN), el comentario de la jugada pasa a ser el primero de la partida, y sus flechas las de la
  posición inicial. Las variantes que dejaban la partida antes de ella se van, y las jugadas posteriores conservan sus
  notas. Solo en las jugadas de la partida, no dentro de una variante.
- **Las jugadas de una variante en la partida.** El botón derecho sobre una variante: *Insertar sus jugadas en la
  partida* (*Insertar sus jugadas en la línea que deja* para una variante dentro de otra) pone sus jugadas antes que las
  de la línea que deja, que se vuelven a jugar después de ellas. Una jugada que ya no encaja queda en espera en naranja
  con las siguientes, y el panel de reparación ofrece lo que más probablemente se quería escribir (consulte [Una
  planilla transcrita, y las partidas de un evento](#una-planilla-transcrita-y-las-partidas-de-un-evento)); una línea
  bajo la notación dice cuántas jugadas entraron y cuántas quedan en espera. Las variantes propias de la variante siguen
  a sus jugadas. *Promover la variante* sigue ahí cuando las jugadas que reemplaza deben quedarse, como variante.
- **Ortografía.** Mientras se escribe un comentario, las palabras que el diccionario de su idioma no conoce se subrayan
  con una onda roja: el idioma de la pestaña en la que escribe (consulte [Un comentario en varios
  idiomas](#un-comentario-en-varios-idiomas)), el de la interfaz para un comentario normal. Las jugadas y sus números,
  las casillas, los números, los símbolos, las direcciones web, los comandos `[%…]`, las palabras en mayúsculas y los
  nombres de los jugadores nunca se subrayan. El botón derecho sobre una palabra subrayada ofrece las palabras más
  cercanas (un clic pone una en su lugar), *Añadir al diccionario* (guardado en su perfil, para ese idioma) e *Ignorar
  aquí* (hasta que se cierre RookStudio). Cada idioma tiene un diccionario libre de alrededor de 1 MB (el ruso y el
  portugués, más), que solo se descarga cuando usted lo pide: la primera vez que escribe en un idioma que no lo tiene,
  una línea bajo el campo lo ofrece, y un clic muestra su licencia y su tamaño antes de *Descargar*. El inglés, el
  francés, el alemán, el español, el italiano, el portugués (Brasil) y el ruso tienen uno; el chino, que no se escribe
  en palabras separadas por espacios, no tiene ninguno. *Ajustes* > *Apariencia* > *Ortografía* lista los diccionarios,
  con un botón para descargar o quitar cada uno.

### Fusionar y comparar partidas
<!-- en: merging-and-comparing-games cb42492c -->

Otras partidas de la misma apertura, o dos copias comentadas de una misma partida, se pueden poner en la partida del
Tablero de estudio, o leer junto a ella.

**Fusionar.** Ctrl+K *Fusionar una partida…* muestra una hoja en lugar de las jugadas, *Fusionar partidas en esta*: las
partidas recientes (las de Ctrl+Tab) y el portapapeles, cuando contiene un PGN de una partida o de varias, para elegir
con ↑ ↓. En la lista de Bases de datos, elija partidas y use Ctrl+K *Fusionar en la partida del Tablero*; cuando el
Tablero no tiene partida, la primera elegida se abre allí y las demás se fusionan en ella. Lo que se añade se muestra en
azul en una vista previa de la notación, con un resumen debajo: *3 partidas: 2 variantes nuevas y 1 subvariante, 129
jugadas añadidas*, y lo que pasó con cada partida. **Intro** fusiona, **Esc** vuelve atrás. Ctrl+Z lo revierte todo de
una vez, y la partida solo se escribe en su base de datos con Ctrl+S, como siempre.

- **Cada partida pasa a ser una variante donde deja la línea**, entera, con sus jugadores, su año y su resultado en un
  comentario al final: *(6.Be2 cxd4 7.cxd4 Nh6 … 15.Na4 Qa5 Sorel – Vidal, 2019, ½-½)*. Sus propios comentarios,
  símbolos y flechas en esas jugadas se conservan, y sus variantes que parten de ellas, como subvariantes. Marque *cada
  variante cortada 10 medias jugadas después de la desviación* para conservar solo las diez primeras medias jugadas
  después de que deje la línea, con *…* antes de sus jugadores; la casilla dice cuántas jugadas añade eso.
- **Una partida que sigue una variante y la deja** pasa a ser una subvariante de esa variante: cuentan las partidas que
  ya están en el árbol, incluidas las fusionadas antes que ella, y una partida va donde deja la línea más profunda que
  siguió.
- **Una partida que nunca deja la línea** no añade nada, y el resumen lo dice. Una que sigue una línea hasta su final y
  continúa se añade tras la última jugada de esa línea.
- **Las partidas se siguen por sus jugadas, no por sus posiciones.** Una partida que llega a una posición de la línea
  por otro orden de jugadas (una transposición) se fusiona donde sus jugadas dejan la línea.
- **Una partida que empieza desde otra posición** no se fusiona, y el resumen lo dice.

**Dos copias de una misma partida.** Una partida con las mismas jugadas (o las primeras jugadas de la otra), o con los
mismos jugadores y la misma fecha y cuyas jugadas solo difieren cerca del final, es una copia: las notas de ambas se
conservan en las jugadas que comparten. Los símbolos, las flechas y las casillas se unen, sin repetir los mismos. Un
comentario que solo tiene una copia se conserva tal cual; dos comentarios distintos en una misma jugada quedan uno tras
otro, el segundo tras el nombre de su comentarista (*Prepara b4. Moreau: Preparando b4.*); un comentario idéntico se
conserva una sola vez. Un comentario en varios idiomas sigue la misma regla en cada idioma (consulte [Un comentario en
varios idiomas](#un-comentario-en-varios-idiomas)). El comentarista es la etiqueta Annotator de la copia, o si no su
base de datos y su número, o si no *Copia 2*. Las variantes de la copia se fusionan donde parten, y un final distinto
pasa a ser una variante. Las cabeceras de la partida siguen siendo las suyas.

Más de 50 partidas se leen y se fusionan en segundo plano, con su progreso; Esc cancela. Otros programas lo llaman
fusionar o unir partidas.

**Comparar.** Ctrl+K *Comparar con…* ofrece las partidas recientes, la partida elegida en la lista de Bases de datos y
la partida del portapapeles; en la lista de Bases de datos, Ctrl+K *Comparar con la partida del Tablero* toma la
elegida. La pestaña Jugadas muestra entonces las dos partidas una junto a otra, alineadas jugada a jugada: los números
de jugada, A (la partida del Tablero) y B. Las jugadas en las que las posiciones difieren están en naranja. Una banda
dice dónde se separan: *Se separan en 11.Bh3 (A) / 11.h5 (B), y no vuelven a encontrarse. B juega Bh3 1 jugada después.*
Cuando B llega a una posición posterior de A por otro orden de jugadas, dice dónde vuelven a encontrarse. Al pasar el
ratón por una jugada se ven su comentario y sus símbolos.

El Tablero sigue mostrando A, una partida a la vez. Un clic en una jugada de B muestra la posición de B, con *B* en la
línea sobre el tablero, y A sin cambios; un clic en el tablero o Esc devuelve A. ← → recorren la columna elegida; **F3**
va a la diferencia siguiente (donde se separan, donde una sigue sola, una jugada en la que una tiene notas que a la otra
le faltan), **Mayús+F3** a la anterior. El análisis se queda en la posición de A: *Intercambiar A y B* hace de B la
partida del Tablero, y A pasa a las partidas recientes. *Tomar B aquí como variante* añade las jugadas de B desde donde
deja A como una variante de A, como lo haría una fusión. Para dos copias, la banda dice lo que cada una tiene que a la
otra le falta (*Las mismas jugadas: B tiene 4 comentarios, 2 variantes y 3 símbolos que A no tiene*), un punto azul
marca esas jugadas, y *Fusionar* une las notas de B a las de A. *Cerrar* o Esc termina la comparación. Otros programas
lo llaman comparar partidas.

Ni la fusión ni la comparación son posibles durante su propia partida en Lichess: cada una espera a su final.

### Una planilla transcrita, y las partidas de un evento
<!-- en: a-score-sheet-typed-and-an-events-games 6343c533 -->

Una partida copiada de una planilla de papel se escribe jugada tras jugada en el campo de jugada (una letra o una cifra
lo abre, Intro hace la jugada). Una planilla tiene sus despistes, y una jugada que no se puede hacer ya no detiene la
escritura:

- **Una jugada conservada tal como está escrita.** Cuando el campo de jugada dice *No es una jugada legal aquí*, **Tab**
  conserva la jugada tal como está escrita, al final de una línea, y la planilla sigue. Queda en espera en naranja tras
  la última jugada de la línea, enmarcada, con todas las jugadas escritas después de ella: en cuanto una jugada queda en
  espera, las siguientes también, hasta que se repara. Una línea bajo la notación dice cuántas quedan en espera. No se
  pierde nada: se guardan con la partida (Ctrl+S, y en su PGN como un comando `[%rs pending "…"]` tras la última jugada
  de la línea, que se vuelve a leer tal como estaba), se conservan entre las partidas recientes (Ctrl+Tab) y en cada
  deshacer.
- **El panel de reparación**, bajo el campo de jugada, dice por qué no se puede hacer la primera jugada en espera
  (*14.Nd3 no se puede jugar: no hay caballo que vaya a d3*, una pieza clavada, un jaque al que responder, dos piezas
  que van allí, un signo de captura sin nada que tomar…) y ofrece las jugadas que más probablemente se querían escribir:
  una letra mal leída (*la letra B leída como N*), una casilla mal leída (*la casilla d2 leída como d3*), el signo de
  captura escrito u olvidado, otra pieza del mismo tipo, la jugada intercambiada con la siguiente del mismo bando, o un
  par de jugadas olvidado antes de ella. Cada una dice hasta dónde se pueden hacer entonces las jugadas en espera:
  *todas las 46, hasta 37.c7* u *11 jugadas, se detiene en 20.Qh5*, con una barra. Se ordenan por esa cuenta; a
  igualdad, va primero la línea que menos cuesta justo después de la reparación (el material dos medias jugadas después:
  una jugada que regala la dama a cambio de nada va detrás), luego una letra o una casilla antes que el signo de
  captura, otra pieza o un intercambio de jugadas, y un par al final. Un par solo se ofrece cuando permite seguir con la
  planilla al menos tan lejos como la mejor de las demás, para las tres jugadas del otro bando, como máximo, que
  permiten llegar más lejos. La jugada elegida se muestra como una flecha en el tablero, y el ratón sobre una candidata
  muestra sus jugadas.
- **Sus teclas**: **Intro** acepta la jugada elegida (un campo de jugada vacío también la acepta), **1** a **4** eligen,
  *Corregir a mano* pone la primera jugada en espera en el campo de jugada para escribirla como debería leerse, **Esc**
  deja las jugadas en espera para más tarde (*Reparar* o Ctrl+K *Reparar las jugadas en espera* vuelve a mostrar el
  panel), **Ctrl+Z** revierte una reparación. Tras una reparación, las jugadas en espera se vuelven a jugar: las que se
  pueden hacer pasan a ser jugadas, y si otra no se puede hacer, el panel vuelve a mostrarse para ella.
- **Un par olvidado.** Cuando solo una jugada del otro bando permite hacer la jugada en espera, el panel lo dice:
  *21…Qh4 es la única jugada tras la cual Qxh4 sigue hasta tan lejos*. Cuando las jugadas olvidadas se hacen en el
  tablero antes de ella, las jugadas en espera se hacen enseguida. Las jugadas del bando al que le toca que encajan
  antes de ella las ordena su motor de análisis (una búsqueda corta de unos segundos en segundo plano, nunca durante una
  de sus partidas jugadas en línea), o si no las partidas de los árboles de sus bases de datos, o si no el orden
  alfabético; se ofrece la primera, y *Otra jugada antes de ella…* toma la que tiene su planilla.
- **Ctrl+V** de una planilla entera que se detiene en una jugada hace las jugadas hasta ella; el resto queda en espera
  en naranja, y se repara de la misma manera. Abrir un archivo PGN lo lee como antes: una línea se detiene en su primera
  jugada ilegal.
- **Un par insertado o quitado.** El botón derecho sobre una jugada de la notación ofrece *Insertar dos jugadas antes
  de…* (el campo de jugada recibe las dos jugadas, una de cada bando: `Rf1 Qh4`) y *Quitar esta jugada y su respuesta*.
  En ambos casos el resto de la línea se vuelve a jugar, con sus comentarios y sus tiempos; una jugada que ya no encaja
  queda en espera en naranja, con el mismo panel, y una variante de una jugada que ya no se puede hacer se va.
  *Reescribir esta jugada…* (o un doble clic en una jugada) abre el campo de jugada sobre ella: otra jugada ocupa su
  lugar y el resto se vuelve a jugar. Ctrl+Z deshace cada una de estas acciones.

**Tiempos de reloj.** Un tiempo escrito tras la jugada, en el mismo campo, se escribe con ella: `Bd3 1:12` es el tiempo
restante después de la jugada (`[%clk]` en el PGN), `Bd3 +3:40` el tiempo que le llevó (`[%emt]`). `1:12` se lee como
horas y minutos cuando el TimeControl de la partida da una hora o más, o ninguno, y como minutos y segundos por debajo
de una hora; `1:12:30` son siempre horas, minutos y segundos, y el tiempo empleado es `+m:ss` o `+h:mm:ss`. Un tiempo
solo (`1:12`) va a la jugada mostrada. Un tiempo imposible (`1:72`) se indica en el campo, y no se juega nada.
Cuando la partida tiene tiempos, escritos o leídos, se muestran en pequeño y en gris tras cada jugada (no junto a la
evaluación del motor de un torneo, que dice su propio tiempo), y en las barras de los jugadores como en las partidas
jugadas en línea. `1-0`, `0-1` o `1/2` escrito en el campo de jugada, e Intro, es el resultado de la partida.

**Las partidas de un evento.** Ctrl+K *Preparar las partidas de un evento…* muestra una hoja en lugar de la lista de la
base de datos elegida: el evento, su lugar, la fecha de la primera ronda y el intervalo entre rondas (todas en un día,
cada día, cada semana), el control de tiempo como lo escriben los jugadores (`90 min + 30 s`, `90+30`) o como lo hace el
PGN (`5400+30`), y los jugadores, uno por línea con su Elo (`Martin, Paul 1920`; Tab completa un nombre con los de la
base de datos). Los emparejamientos son un todos contra todos, según las tablas de Berger de la FIDE (con un número
impar de jugadores, uno descansa en cada ronda; todas las partidas se crean a la vez), o ronda a ronda, como un suizo:
la ronda 1 propuesta por Elo (la mitad superior contra la mitad inferior) o según el orden de la lista de jugadores (el
primero contra el segundo…), con un clic en dos jugadores para intercambiarlos y ⇄ para los colores de un tablero;
Ctrl+K *Añadir una ronda a …* añade la ronda siguiente, propuesta por puntuación, que se cambia de la misma manera. La
vista previa muestra los tableros de una ronda y cuántas partidas se crearán. **Intro** las crea, vacías, cada una con
sus cabeceras: Event, Site, la Date de su ronda, Round, Board, White, Black, sus Elo, TimeControl y Result `*`, en una
sola escritura en la base de datos; **Ctrl+Z** las revierte mientras ninguna tenga jugadas; **Esc** sale de la hoja.

Ctrl+K *Escribir la siguiente partida de …* abre en el Tablero la primera partida sin jugadas. Una franja sobre la
notación dice dónde está: *Campeonato del club 2024 · ronda 3, tablero 2 · Garcia – Martin · 9 de 28 escritas*.
**Ctrl+Intro** (*Guardar y siguiente*) guarda la partida en la base de datos y abre la siguiente sin jugadas, por orden
de ronda y tablero; **Ctrl+←** y **Ctrl+→** van a la partida anterior y a la siguiente. *Rondas* despliega bajo la
franja la cuadrícula de rondas y tableros: en gris una partida escrita, resaltada la que está en el Tablero, normal una
por escribir; un clic la abre.

### Flechas y casillas
<!-- en: arrows-and-squares a46e6347 -->

El botón derecho dibuja en el Tablero de estudio: un clic colorea una casilla, un arrastre de una casilla a otra dibuja
una flecha, y lo mismo otra vez la quita. Verde por defecto, rojo con Mayús, azul con Alt, amarillo con ambas. Un clic
con el botón izquierdo en una casilla vacía borra las marcas de la jugada. Las marcas pertenecen a la jugada mostrada y
se guardan con la partida (como `[%cal]` y `[%csl]` en el PGN). En el tablero 3D, el botón derecho dibuja sobre el
tablero y, fuera de él, gira la cámara; el botón central también la gira.

### Capas: lo que ataca y lo que defiende
<!-- en: overlays-what-attacks-and-defends e519e88e -->

Alt+O abre una barra de capas encima del Tablero de estudio; cada capa es un botón y una cifra, del 1 al 8, mientras la
barra está abierta, y pueden estar activadas varias a la vez:

1. *Atacadas*: las piezas que ataca un rival, en naranja cuando están defendidas, en rojo cuando están colgadas (sin
   defensa, o atacadas por una pieza de menor valor);
2. *Indefensas*: las piezas que nada de su bando defiende, atacadas o no, con un disco gris en su esquina;
3. *Control*: cada casilla del color del bando que la controla, azul para las blancas y naranja para las negras, más
   intenso cuanto más la controla;
4. *Movilidad*: cuántas jugadas tiene cada pieza, en su esquina;
5. *Casillas débiles*: los agujeros delante de cada campo, casillas que ya ningún peón propio puede defender;
6. *Peones*: los peones aislados, doblados y pasados;
7. *Recorrido*: las casillas por las que pasó en la partida la pieza bajo el ratón, desde donde empezó;
8. *Pieza tomada*: una pieza tomada, cada casilla a la que puede ir teñida según el análisis en marcha, verde buena,
   amarillo jugable, rojo mala (las jugadas de sus líneas; nada sin análisis).

Las capas activadas se guardan en la vista. Durante una partida jugada en línea la barra aparece en gris y no se dibuja
nada (juego limpio); durante una partida contra un motor o un ejercicio, el veredicto de la pieza tomada está
desactivado. Cada capa está también en Ctrl+K.

### Un tablero libre, Chess960, espejo y colores
<!-- en: a-free-board-chess960-mirror-and-colours 4b6ba736 -->

El editor de posiciones (*Editar la posición*) tiene, en una vista para estudiar:

- *Transformar*: *Reflejar de izquierda a derecha* (la columna a pasa a ser la columna h), *De arriba abajo, colores
  invertidos* (la misma posición vista desde el otro lado, y con ella el bando que juega) y *Colores invertidos* (cada
  pieza cambia de color donde está). El enroque y la captura al paso siguen, o se quitan cuando ya no encajan, y el
  editor lo dice;
- *Chess960*: una posición inicial por su número, de 0 a 959 (518 es la posición habitual), con *Colocar*, o *Al
  azar*; el enroque es entonces como en Chess960;
- *Tablero libre*: *Listo* lleva entonces la colocación tal como está, incluso una imposible (*Conservar como
  diagrama*), a la página Tablero.

En un tablero libre (Ctrl+K *Tablero libre* abre uno con la posición mostrada) las piezas se mueven a mano sin turnos ni
reglas: un clic toma una y otro la deja, capturando lo que haya allí; una pieza arrastrada fuera del tablero, o con un
clic derecho, desaparece. Nada se escribe en la notación, que conserva la partida. *Copiar el diagrama* (Ctrl+Mayús+C)
pone la colocación en el portapapeles como imagen; *Editar la posición* la devuelve al editor; *Jugar desde esta
posición* empieza una partida desde ella una vez que es posible (si no, la comprobación del editor dice por qué);
*Volver a la partida* sale del tablero libre. *Reflejar*, *De arriba abajo*, *Colores invertidos* y *Posición inicial
de Chess960 al azar* también están en Ctrl+K.

### Reproducir una partida automáticamente
<!-- en: replaying-a-game-by-itself 6418a088 -->

En el Tablero de estudio, Espacio o el botón de reproducción junto a los botones de navegación reproduce la partida
desde la jugada mostrada, una jugada cada 1, 2, 4 u 8 segundos (se elige junto al botón, y se conserva); una jugada
comentada se queda el doble. Esc, una tecla de jugada o un clic en el tablero la detienen, y se detiene al final de la
línea. Mientras hay un vídeo o una lección junto a la partida, Espacio lo reproduce y lo pausa en su lugar (consulte [Un
vídeo junto a la partida](#un-vídeo-junto-a-la-partida)).

Las partidas de la lista de una base de datos se reproducen una tras otra como presentación: en la lista, Ctrl+K
*Reproducir estas partidas como presentación* toma las partidas elegidas, si no la lista tal como está filtrada. El
tablero llena la página con los jugadores encima y debajo de él, la jugada y el lugar de la partida en la lista; no hay
nada que pulsar. Espacio pone en pausa, la flecha derecha pasa a la partida siguiente, Esc termina la presentación; tras
la última partida vuelve a empezar, salvo que se haya elegido Ctrl+K *La presentación: detenerse tras la última
partida*. Ni la reproducción ni la presentación empiezan durante una partida jugada en línea o contra un motor.

### Un vídeo junto a la partida
<!-- en: a-video-beside-the-game 170d4ac4 -->

Un vídeo hecho en otro sitio (una lección filmada en el club, una retransmisión, un comentario grabado con otro
programa) se puede adjuntar a la partida del Tablero de estudio y reproducir junto a ella, al compás de sus jugadas.

**Adjuntarlo.** Ctrl+K *Adjuntar un vídeo…*, o *Adjuntar un vídeo…* en el menú de una jugada (clic derecho en la
notación), abre el diálogo de archivos del sistema. RookStudio reproduce archivos MP4, MOV, MKV, WebM y Ogg cuyas
imágenes están en H.264, HEVC, VP8, VP9 o AV1 y cuyo sonido está en AAC, MP3, Opus, Vorbis o FLAC; otro archivo se
rechaza indicando en qué está. Una tarjeta en la página muestra entonces su nombre, su tamaño y su duración, y dos
opciones:

- *Copiarlo junto a la base de datos* (por defecto): la carpeta multimedia de la partida guarda una copia propia, que se
  mueve con la base de datos. Un archivo grande se copia en segundo plano, con su progreso; Esc detiene la copia.
- *Dejarlo donde está*: no se copia nada, y la partida enlaza con el archivo donde está. Si el archivo se mueve o se
  borra, el panel del vídeo lo dice y ofrece *Buscarlo…*.

Intro lo adjunta, Esc cancela. La partida tiene entonces una etiqueta `[Media "…"]`, que otros programas ignoran; Ctrl+S
la guarda con la partida, como cualquier cambio.

**Dónde se guarda.** Junto a la base de datos, en una carpeta propia: *Club 2024.fcgdb.media/k3v9x2qd/* (las letras son
las de la partida, elegidas una vez). Una partida de un archivo PGN guarda sus archivos multimedia junto al archivo
(*games.pgn.media/…*). Una partida que aún no está guardada en ningún sitio los guarda en su perfil hasta que se guarda
en una base de datos, adonde se mueven; un archivo PGN en el que se guarda recibe una copia junto a él. La carpeta
contiene el vídeo (cuando se copia) y `media.json`, que dice dónde está el vídeo y cuándo se llega a cada jugada.

**Verlo.** El vídeo se sitúa sobre las pestañas de la columna, al ancho de la columna, sin superar alrededor del 40 % de
la altura de la ventana, y más bajo cuando las jugadas necesitan el sitio: debajo, la notación conserva unas ocho líneas
de jugadas, una cuarta parte de la ventana en una más grande. Cuando el vídeo quedaría por debajo de 120 píxeles, las
barras de símbolos de la pestaña Jugadas y su párrafo de teclas dejan sitio a las jugadas: *Símbolos ▸* vuelve a mostrar
las barras, y las teclas están en la descripción emergente de *(?)* a su lado, y con F1. En una ventana demasiado
pequeña incluso para eso, el vídeo se pliega solo hasta su título, mientras su sonido y el seguimiento del tablero
continúan; su flecha lo muestra igualmente a 120 píxeles. La flecha a su izquierda lo pliega (su sonido continúa) y × lo
cierra (Ctrl+K *Mostrar el vídeo* lo vuelve a abrir). El tablero se queda donde está: una partida a la vez. Bajo el
tablero:

- *−10 s*, *▶ 06:40 / 18:05* (reproducir o pausar), *+10 s*, y *1× · 1.5×*: a 1.5× la voz conserva su tono;
- la línea de tiempo: un clic o un arrastre lleva allí; una marca señala cada jugada sincronizada con él.

<kbd>Espacio</kbd> reproduce y pausa mientras el vídeo está ahí (si no, reproduce la partida automáticamente),
<kbd>Mayús</kbd>+<kbd>←</kbd> y <kbd>Mayús</kbd>+<kbd>→</kbd> van diez segundos atrás y adelante; estas teclas se pueden
cambiar (consulte [Sus teclas, y restablecer los ajustes](#sus-teclas-y-restablecer-los-ajustes)). El vídeo se pausa al
salir del Tablero.

**Sincronizarlo con las jugadas.** Active *Sincronizar con las jugadas* sobre el vídeo, y reprodúzcalo: cuando se llega
a una jugada en el vídeo, haga clic en ella en la notación, o pulse <kbd>→</kbd> para ir a la jugada siguiente. La
jugada se marca en el tiempo del vídeo: *▶ 6:40* en azul y en pequeño delante de ella. Un clic derecho en la marca, o en
la jugada, ofrece *Quitar su tiempo*. Desactive *Sincronizar con las jugadas* para mirar.

**Reproducirlo.** Con la sincronización desactivada y el vídeo en marcha, el tablero va a la última jugada marcada cuyo
tiempo ya ha pasado, y la notación la muestra. Un clic en una jugada marcada, o en su *▶ 6:40*, lleva a su momento en el
vídeo; una jugada sin marca no le hace nada al vídeo. Una marca se queda en su jugada sea lo que sea lo que se añada, se
borre o se comente en otro lugar de la partida; solo se pierde cuando cambia una jugada que lleva a ella.

**Copias y borrados.** Una partida guardada como copia en otra base de datos (Ctrl+Mayús+S), o copiada allí desde la
página Bases de datos, se lleva una copia de su carpeta multimedia: las dos partidas no comparten nada. Una copia en la
misma base de datos recibe una carpeta propia. Borrar una partida deja su carpeta multimedia junto a la base de datos,
incluso después de compactar la base de datos: borre usted mismo la carpeta cuando ya no la quiera.

**La página de la partida.** *Exportar…*, *Página HTML*: una partida con un vídeo se guarda como una carpeta,
`index.html` y el vídeo junto a ella (copiado, aunque estuviera enlazado). En el navegador, el tablero sigue el vídeo
como en RookStudio, y un clic en una jugada marcada lleva a su momento; Espacio reproduce y pausa. Una partida sin vídeo
sigue siendo un solo archivo. El PDF imprime la partida, sin el vídeo.

Durante su propia partida en Lichess, el panel del vídeo permanece cerrado. Otros programas lo llaman adjuntar
multimedia a una partida, o sincronización de vídeo.

### Una lección grabada en el tablero
<!-- en: a-lesson-recorded-on-the-board f8c28c33 -->

Un entrenador explica una partida en voz alta. En el Tablero de estudio, RookStudio graba la voz y el tablero a la vez:
las jugadas hechas, las flechas y casillas dibujadas, y las idas y venidas por la partida, cada cosa en su momento. Al
reproducirla, el tablero sigue la voz, y un clic en una jugada lleva al momento en que se mostró. Nada sale del
ordenador.

**El micrófono.** *Ajustes* > *Apariencia* > *Micrófono*, bajo los sonidos: el predeterminado del sistema, o un
micrófono por su nombre (↻ busca uno recién conectado). *Probar el micrófono* muestra su nivel mientras habla; no se
graba nada, y la prueba se detiene cuando sale de la página. En macOS, el sistema pregunta una vez si RookStudio puede
usar el micrófono; en Windows, un micrófono vedado a las aplicaciones de escritorio se permite en *Configuración ›
Privacidad y seguridad › Micrófono* de Windows. Si el micrófono no se encuentra o no se puede abrir, Ctrl+R muestra una
tarjeta que dice cuál y dónde se elige, y *Abrir el ajuste Micrófono* lleva allí.

**Grabar.** <kbd>Ctrl</kbd>+<kbd>R</kbd> en el Tablero empieza. Bajo el tablero, la barra de grabación: un punto rojo
mientras el micrófono escucha, *Grabando 04:12*, el capítulo (*capítulo 2 · El plan de las negras*), el nombre del
micrófono y su nivel. Mientras tanto, en una partida que ya tiene un vídeo o una lección, el panel sobre las pestañas de
la columna lista los capítulos de la lección hasta ahora; el vídeo espera al final de la grabación. Luego explique, y
use el tablero como siempre:

- las jugadas que hace entran en la partida donde las hace, como variantes cuando se apartan de ella;
- las flechas y casillas que dibuja (botón derecho: Mayús rojo, Alt azul, ambas amarillo) se graban a medida que las
  dibuja;
- las idas y venidas (las flechas, un clic en una jugada) también se graban: la reproducción las sigue.

*Pausa* detiene la voz y su reloj; *Reanudar* continúa. *Capítulo nuevo* (<kbd>Alt</kbd>+<kbd>C</kbd> mientras se graba)
empieza un capítulo en ese momento: su título se escribe en el sitio e Intro lo conserva; Esc conserva su nombre por
defecto, *Capítulo 3*, que la barra muestra entonces solo (*capítulo 3*, y *capítulo 2 · El plan de las negras* una vez
nombrado). Puede escribir comentarios mientras tanto; se conservan, pero no se graban. Deshacer y borrar jugadas se
rechazan durante la grabación, porque reescribirían lo que la lección ya ha dicho. <kbd>Ctrl</kbd>+<kbd>R</kbd> otra vez
(o *Detener*) termina la grabación; el panel la reproduce entonces, o vuelve a mostrar el vídeo si antes mostraba uno,
con la lección a un clic en *Lección · Vídeo*. Después, <kbd>Ctrl</kbd>+<kbd>Z</kbd> revierte de una vez todas las
jugadas que añadió la grabación; la voz y lo que mostró en el tablero se quedan, y los momentos que muestran una jugada
que ya no está en la partida se saltan al reproducirla, lo que se dice una vez.

Una partida tiene una sola lección. <kbd>Ctrl</kbd>+<kbd>R</kbd> en una partida que ya tiene una la continúa por su
final, en un capítulo nuevo, y la barra lo dice.

**Dónde se guarda.** En la carpeta multimedia de la partida, junto a su base de datos (consulte [Un vídeo junto a la
partida](#un-vídeo-junto-a-la-partida)): la voz (Ogg Opus, unos 11 MB por hora), y lo que mostró en el tablero, momento
a momento, con sus capítulos en `media.json`. La partida nombra su carpeta en su etiqueta `[Media "…"]`; guarde la
partida (Ctrl+S) como con cualquier cambio. La voz y los cambios del tablero se escriben a medida que llegan: si
RookStudio o el ordenador se detienen durante una grabación, se pierden como mucho unos segundos, y la próxima vez que
la partida está en el Tablero una tarjeta ofrece *Una grabación se interrumpió en 12:40*: *Conservarla* (sus jugadas
vuelven a la partida) o *Quitarla*, con los archivos que se borran nombrados antes.

**Reproducirla.** El panel reproduce la lección con los controles del vídeo: *−10 s*, *▶ 06:40 / 18:05*, *+10 s*, *1× ·
1.5×*, y la línea de tiempo, con una marca en cada capítulo. En lugar de una imagen, los capítulos: *1 · El avance en la
Francesa (0:00)*, *Capítulo 2 (4:00)* para uno que conservó su nombre por defecto…, el actual en azul, cada uno a un
clic. El tablero sigue la voz: sus posiciones, flechas y casillas tal como estaban. Un clic en una jugada lleva al
primer momento en que la lección la mostró (su descripción emergente dice cuándo); una jugada que nunca mostró no hace
nada. *▶ 6:40* delante de una jugada marca, con moderación, la primera jugada de cada capítulo y las jugadas en las que
la lección se detiene diez segundos o más la primera vez que las muestra, donde la voz habla de ellas.
<kbd>Espacio</kbd> reproduce y pausa, <kbd>Mayús</kbd>+<kbd>←</kbd> y <kbd>Mayús</kbd>+<kbd>→</kbd> van diez segundos
atrás y adelante, <kbd>Alt</kbd>+<kbd>←</kbd> y <kbd>Alt</kbd>+<kbd>→</kbd> van al capítulo anterior y al siguiente
(también en Ctrl+K). Sus propios gestos en el tablero pausan la lección y actúan como siempre; ▶ continúa desde donde
estaba. Una partida con un vídeo y una lección los reproduce de uno en uno: *Lección · Vídeo* en el título del panel, y
un clic en el otro lo elige.

**Quitarla.** Ctrl+K *Quitar la lección…*, o la misma línea en el menú de una jugada: una tarjeta muestra su duración,
sus capítulos, cuántos cambios en el tablero contiene, y los archivos que se borran; Intro los quita. Las jugadas que
añadió se quedan en la partida, y un vídeo adjunto también se queda.

**La página de la partida.** *Exportar…*, *Página HTML*: una partida con una lección se guarda como una carpeta,
`index.html`, la voz y las imágenes junto a ella. En el navegador la lección se reproduce como en RookStudio: el tablero
sigue la voz (jugadas, flechas, casillas), los capítulos se listan, un clic en una jugada lleva a su momento, y Espacio
y Mayús+flechas funcionan. El PDF imprime la partida y sus imágenes, no la lección.

No hay grabación, ni panel de reproducción, durante su propia partida en Lichess. Otros programas lo llaman una
grabación de pantalla, una voz en off o un comentario de audio.

### Una imagen en un comentario
<!-- en: a-picture-in-a-comment a019012d -->

Una foto de la sala del torneo, un escaneo de una planilla, un dibujo: un comentario puede mostrar una imagen debajo.

Mientras escribe un comentario, <kbd>Ctrl</kbd>+<kbd>L</kbd> abre la tarjeta de los enlaces: elija *Una imagen…*,
escriba su leyenda si quiere (puede no tener ninguna), y luego *Elegir la imagen…*: el diálogo de archivos del sistema
toma un archivo JPEG o PNG. RookStudio la copia en la carpeta multimedia de la partida (*pictures/*), y el comentario
conserva un comando que la nombra, `[%rs picture "pictures/round3.jpg" "caption"]`, que otros programas descartan. Intro
guarda el comentario.

La imagen se muestra bajo el comentario en la notación, de unos 96 píxeles de alto, con su leyenda debajo. Un clic la
amplía sobre la notación; un clic o Esc devuelve las jugadas. Un clic derecho ofrece *Sacar la imagen del comentario*
(su archivo se queda en la carpeta). Una imagen cuyo archivo falta muestra su nombre y *Buscarlo…*, que pone el archivo
que usted elija donde el comentario lo espera.

La página de la partida (*Exportar…*, *Página HTML*) pasa a ser una carpeta con sus imágenes, y un clic las amplía en la
página; el PDF las imprime bajo sus comentarios.

### Cabeceras
<!-- en: headers 4e8fbaae -->

La línea de título, arriba de la notación, da los jugadores, su Elo, el evento, la ronda, la fecha y el resultado; un
clic en ella, o Alt+H, despliega las cabeceras en su sitio. Tab pasa al campo siguiente y completa un nombre entre los
de la base de datos; una fecha que no lo es se señala (`YYYY.MM.DD`, con `??` para lo que no se sabe); el resultado se
elige con un clic; el código ECO se propone a partir de las jugadas (los nombres de aperturas de Lichess) y se escribe
solo al guardar cuando falta. Las demás cabeceras se muestran tal como las tiene la partida, y se añade una más por su
nombre. Cada campo modificado es un cambio (Ctrl+Z); Intro pliega las cabeceras, Esc devuelve al campo su valor.

### Guardar una partida
<!-- en: saving-a-game d955858a -->

Ctrl+S guarda la partida donde le corresponde: una partida abierta desde una base de datos vuelve a ella, con su número;
una partida de un archivo PGN vuelve al archivo, en su sitio (el archivo se reescribe al momento, con sus otras partidas
tal como están). Cualquier otra partida abre un menú bajo *Guardar*, donde Intro toma la primera línea: una de sus bases
de datos (primero la de la última vez), un archivo PGN nuevo, o el final de un archivo PGN. Ctrl+Mayús+S guarda una
copia de cualquier partida en otro sitio. Una partida sin jugadores abre primero sus cabeceras. Los archivos multimedia
de una partida (su vídeo, su lección, las imágenes de sus comentarios) van con ella, y una copia se lleva una copia de
ellos: consulte [Un vídeo junto a la partida](#un-vídeo-junto-a-la-partida).

Una base de datos en la que escribe otro programa queda mientras tanto en solo lectura: la partida sigue modificada aquí
hasta que se pueda guardar.

### Posiciones y partidas a Lichess
<!-- en: positions-and-games-to-lichess 1fc6bb1d -->

**lichess.org…**, bajo el tablero, envía la posición o la partida a Lichess; cada acción dice lo que envía. *Abrir la
posición en lichess.org* abre con ella el tablero de análisis de Lichess en el navegador: la posición va en la
dirección, nada más. *Compartir la partida* la importa en Lichess sin cuenta y copia su dirección: quien tenga la
dirección ve la partida, también los nombres de sus jugadores. *Hacer jugar la posición*, con un control de tiempo (de
3+2 a 30+20, o días por jugada), crea un desafío abierto desde la posición: un enlace para cada bando, para enviárselo a
su jugador; una partida así es amistosa, no por puntos. *Añadir la partida a sus marcadores de Lichess*, para una
partida que viene de allí, la pone en sus marcadores: envía el id de la partida con su token, y pide una vez a Lichess
el permiso para cambiar sus preferencias. *A un estudio de Lichess…* envía la partida a uno de sus estudios o a uno
nuevo (consulte [Sus estudios de Lichess](#sus-estudios-de-lichess)).

Mientras juega una partida en Lichess, ninguna de ellas toca su línea: una posición en el camino hacia su posición, o
la partida que pasa por ella, no sale de la máquina (consulte [Juego limpio](#juego-limpio)). Lo demás sigue siendo
posible.

### Las partidas recientes y la lista
<!-- en: recent-games-and-the-list ba602f73 -->

Ctrl+Tab muestra las partidas recientes, primero la del tablero (doce como máximo): Ctrl+Tab otra vez baja por la lista,
Ctrl+Mayús+Tab sube, y al soltar Ctrl se abre la partida elegida, con su lista, su archivo, sus cambios y su historial
de deshacer. Una partida con cambios sin guardar se conserva tal cual hasta que vuelva a ella. *Recientes*, en la
franja, también las lista: un clic abre una, y el botón derecho en una modificada descarta sus cambios (Ctrl+Y los
rehace).

Una partida abierta desde la lista de una base de datos conserva su lugar en ella: Ctrl+← y Ctrl+→ abren la partida
anterior y la siguiente de la lista, o de su filtro, en la misma jugada cuando la partida pasa por la posición mostrada.

### La pestaña Árbol
<!-- en: the-tree-tab 33be3133 -->

La pestaña Árbol da las jugadas hechas desde la posición mostrada: sus partidas, las proporciones de victorias de las
blancas, tablas y victorias de las negras, la puntuación, el Elo medio, el rendimiento del bando que juega (según la
tabla de la FIDE) y el último año en que se jugó la jugada. Sus fuentes son botones sobre las jugadas:

- **Mis bases de datos**: sus bases de datos sumadas, jugada a jugada (el botón derecho elige cuáles; la parte de cada
  una se ve con el cursor sobre las partidas);
- cada base de datos cuyo árbol de aperturas está construido, y cada libro Polyglot de la biblioteca;
- **Maestros (Lichess)**, **Lichess** (el botón derecho elige sus ritmos y ratings) y el jugador cuyas partidas
  importó: el explorador de aperturas de Lichess, que necesita una cuenta vinculada (consulte [Vincular su
  cuenta](#vincular-su-cuenta)).

La jugada bajo el ratón, o elegida con ↑ ↓, se muestra como una flecha azul en el tablero; un clic o Intro la juega, y
`*` o su estrella la marca en el repertorio activo (consulte [La página Aperturas](#la-página-aperturas)). Cuando la
línea de la partida sale de la base de datos, la pestaña dice en qué jugada, y si esa jugada es una **novedad**, como
confirma una búsqueda por posición (*Ver la última posición conocida*). El árbol de una base de datos se construye tras
cada importación, y de nuevo en segundo plano después de guardar en ella una partida, con su progreso y *Cancelar*. Las
notas de sus estudios de teoría acompañan a las jugadas, sea cual sea la fuente: una columna *Teoría*, y *Lo que dicen
sus estudios* bajo las jugadas (consulte [Estudios de teoría](#estudios-de-teoría)). *Informe sobre esta posición*, a
la derecha de las partidas, abre su informe de apertura (consulte [El informe de apertura](#el-informe-de-apertura)); la
campana a su lado sigue la posición (consulte [En sus líneas y posiciones
seguidas](#en-sus-líneas-y-posiciones-seguidas)). La apertura de la posición, con los nombres de Lichess, se muestra
sobre las jugadas sea cual sea la fuente, y bajo el tablero; un clic la muestra en el catálogo (consulte [El catálogo de
aperturas](#el-catálogo-de-aperturas)).

### Partidas de referencia
<!-- en: reference-games 28f65a51 -->

La pestaña Referencias busca las partidas más fuertes de la posición en sus bases de datos, en segundo plano: primero
las más fuertes (según el rating medio de los jugadores), luego las más recientes; un clic abre una. Al principio de la
apertura, demasiadas partidas llegan a la posición para buscar las más fuertes: la pestaña Árbol dice más. *Todas las
partidas de la posición en «…»* las lista en la base de datos. Para escribirlas en la partida, consulte [Una partida
anotada con partidas anteriores](#una-partida-anotada-con-partidas-anteriores).

### La pestaña Finales
<!-- en: the-endgames-tab 330bcfca -->

La sexta pestaña del Tablero de estudio, Alt+6, dice lo que dicen las tablas de finales de la posición mostrada, cuando
quedan siete piezas o menos, u ocho con un peón de cada bando en una misma columna (las tablas op1 de Lichess);
atenuada más allá, lo explica cuando se elige. Arriba, el veredicto (*Blancas ganan*, *Tablas*, *Blancas ganan, pero la
regla de las cincuenta jugadas da tablas*), de dónde viene y a qué distancia está el final: las jugadas hasta el mate
hasta seis piezas (DTM, como lo llaman otros programas), con siete las jugadas hasta una captura o un movimiento de
peón (DTZ), con ocho las jugadas hasta la siguiente captura, promoción o mate (DTC). Luego las jugadas, agrupadas por el
resultado que dejan al bando que las juega, las mejores primero: *Mantener la victoria*, *Mantener las tablas*, *Echar a
perder la victoria: tablas*, *Perder*… Una jugada que estropea el resultado se indica con el porqué: la respuesta que la
refuta y lo que dicen entonces las tablas (*→ 52…Rxh7 · Negras ganan: mate en 19 jugadas*). Una jugada bajo el ratón
muestra su línea principal en el tablero; un clic la juega, como variante cuando la partida siguió otro camino, como en
el tablero. Cuando la partida continúa desde la posición, el asistente dice lo que hizo su jugada, instruido por las
tablas (*52.Rxh7 loses: after 52…Kxh7, the tables give Black mate in 19 moves. 52.g5 kept the theoretical draw (7-piece
tables).*), escrito solo a partir de sus veredictos: solo lo dice cuando ellas lo dicen.

Sus tablas en el disco responden primero (Syzygy, las que usan la adjudicación de los torneos y los finales de la página
Entrenamiento: su veredicto y las jugadas hasta una captura o un movimiento de peón, sin distancia al mate); las de
Lichess responden a las posiciones que les faltan, una vez autorizadas. La primera vez, la pestaña pregunta: para esta
posición, siempre, o ahora no (*Siempre* se puede cambiar en la página Lichess, en *En línea para el análisis*). Solo el
FEN de la posición va a tablebase.lichess.ovh, sin cuenta, una petición cada vez: la posición que mira, y las líneas
principales de sus jugadas, primero las que estropean el resultado y las demás al pasar el ratón. Cada respuesta se
guarda en su perfil y nunca se vuelve a pedir. La pestaña Análisis conserva el veredicto y su distancia, con un enlace a
esta pestaña. La pestaña se bloquea mientras se juega en Lichess una de sus partidas, como la pestaña Análisis, y se
oculta durante una partida contra un motor hasta que termina.

### Más sobre el explorador
<!-- en: the-explorer-more 1471aca0 -->

Con las fuentes de Lichess en la pestaña Árbol, **las partidas que nombra el explorador** aparecen bajo las jugadas: las
partidas de maestros que llegan a la posición (*Partidas de maestros*), o las partidas fuertes jugadas en Lichess; un
clic pide la partida a Lichess y la abre en el tablero, en la posición que mostraba el árbol.

Con la fuente *Lichess* (todos sus jugadores), *Cada jugada mes a mes* pregunta a Lichess, para cada jugada de la lista,
cuántas partidas la jugaron mes a mes: una línea de sus dos últimos años en la columna *Por mes*, verde cuando se juega
más últimamente, roja cuando menos; bajo el ratón, sus partidas de los últimos seis meses frente a las de los seis
anteriores. El resumen dice lo mismo de la posición. Cuesta una petición por jugada, así que sigue desactivado hasta que
lo pide; el explorador de los maestros no tiene meses.

### El informe de apertura
<!-- en: the-opening-report afcea637 -->

El **informe de apertura** de una posición reúne lo que sus bases de datos saben de ella. Se abre desde *Informe sobre
esta posición* de la pestaña Árbol, desde una línea de la página Aperturas (el botón derecho sobre un hueco: *Informe de
apertura*), desde el catálogo (*Su informe de apertura*) y desde Ctrl+K, *Informe de apertura*; se muestra en lugar de
la página Tablero, y Esc vuelve a la posición.
Se rehace cada vez que se abre, en segundo plano y con prioridad baja, sección a sección con su progreso y *Cancelar*:
una fracción de segundo para la mayoría de las posiciones, alrededor de un segundo para una de millones de partidas.

Arriba: la posición, su apertura (las aperturas con nombre de Lichess) y las jugadas que llevan a ella; luego sus
fuentes, las de la pestaña Árbol: sus bases de datos cuyo árbol de aperturas está construido (las que suma *Mis bases de
datos*), con sus partidas; **Maestros (Lichess)** y **Lichess** con los ritmos y ratings de la pestaña Árbol, marcadas
cuando la pestaña Árbol las muestra, o con un clic (piden la posición al explorador de Lichess, como hace la pestaña
Árbol, y necesitan una cuenta vinculada); y de dónde vienen las evaluaciones. *Al repertorio* añade la primera línea
principal al repertorio activo (Ctrl+Z la quita); *Imprimir…* convierte el informe en un PDF, con su resumen marcado
como del asistente, y *Página HTML* en una página propia cuyas líneas principales se reproducen en un tablero (consulte
[Exportar e imprimir](#exportar-e-imprimir)). Siguen seis secciones (Ctrl+Av Pág y Ctrl+Re Pág pasan de una a otra):

- **Líneas**: las jugadas hechas desde la posición con las cifras de la pestaña Árbol (partidas, victorias de las
  blancas, tablas y victorias de las negras, puntuación, Elo medio, rendimiento, último año) y una evaluación: la de
  Lichess, guardada sin conexión (consulte [Las evaluaciones de Lichess, sin
  conexión](#las-evaluaciones-de-lichess-sin-conexión)), si no la del motor del análisis (un millón de nodos en un hilo,
  para las cinco primeras jugadas que no la tienen); su fuente y su profundidad bajo el cursor. Un clic, o ↑ ↓ e Intro,
  juega la jugada en la página Tablero. Luego las **líneas principales**: las continuaciones más jugadas, mientras
  conserven una quinta parte de las partidas de su primera jugada, con las partidas que llegan a su final y la
  puntuación de las blancas; un clic muestra una en la página Tablero;
- **Planes y estructuras**: las estructuras de peones en la jugada 20 (diez jugadas más allá para una posición más
  avanzada) en las partidas de la posición, tal como las nombran los hechos del asistente, *ya en el tablero* cuando la
  posición ya tiene una; y lo que hacen los jugadores en las quince jugadas siguientes: los avances de peones (uno, o dos
  seguidos: *b4 y luego b5*) y los recorridos de las piezas (como sigue una pieza la búsqueda Maniobra) jugados en una
  décima parte de las partidas o más, tres por bando, con su proporción y la puntuación de las blancas. Un plan que
  conocen los hechos del asistente se nombra (*El ataque de minorías: b4 y luego b5*). Son frecuencias, no consejos;
  necesitan 50 partidas, y una posición de más de 20.000 partidas se cuenta en una muestra uniforme de ellas. Un clic
  muestra esas partidas en la lista;
- **Partidas clave**: la más fuerte (el rating medio más alto de los jugadores), la más reciente con 2500 o más de
  media, y la primera partida de una novedad repetida desde entonces, cada una con el porqué y el plan que juega;
  *Abrir* la muestra en la página Tablero en la posición (*Volver al informe* regresa);
- **Novedades**: a lo largo de las líneas principales, las jugadas hechas por primera vez en los últimos cinco años de
  sus bases de datos y repetidas desde entonces, con su primer año, cuántas veces se repitieron y su puntuación; y su
  propia partida que salió de sus bases de datos ahí (sus nombres son los de *Ajustes › Sus nombres*). El primer año de
  una jugada sale de los árboles, que contienen todas las partidas que llegan a su posición en sus primeras 60 medias
  jugadas; su partida se confirma con una búsqueda de la posición, como confirma una novedad la pestaña Árbol;
- **Carácter**: qué tipo de partidas da la posición, en cifras de sus partidas (consulte [El carácter de una
  apertura](#el-carácter-de-una-apertura));
- **Resumen**: el resumen del informe que hace el asistente, escrito por su modelo solo a partir de las cifras y los
  hechos del informe (consulte [El resumen del informe](#el-resumen-del-informe)).

Una posición a la que llegan menos de 50 partidas da sus jugadas y sus partidas, sin planes ni estructuras (*Añadir los
jugadores de Lichess como fuente*). Sin una base de datos cuyo árbol cubra sus partidas, el informe se hace con los
maestros de Lichess, con *Reconstruir el árbol de «…»* e *Importar una base de datos*. Sin conexión, responden sus
bases de datos y las evaluaciones guardadas sin conexión, y las fuentes de Lichess muestran las últimas cifras que el
informe guardó para la posición, con fecha. Sin motor ni evaluaciones de Lichess guardadas sin conexión, las
evaluaciones se quedan vacías y el resumen no dice nada de ellas (*Descargar Gaia…*). Mientras se juega en directo en
Lichess una de sus partidas, el informe se bloquea, y vuelve solo al final; en la posición de una partida por
correspondencia, las líneas y cifras de sus bases de datos se quedan (Lichess permite un libro y una base de datos), y
las evaluaciones, el explorador de Lichess y el resumen esperan. No sale nada de la máquina salvo lo que envía la
pestaña Árbol: las fuentes de Lichess marcadas.

### El carácter de una apertura
<!-- en: an-openings-character cb3e97a6 -->

La pestaña **Carácter** del informe de apertura dice a qué tipo de partidas lleva la posición, como cifras de sus
partidas, nunca como consejos. Cuenta las partidas en las que se cuentan los planes y las estructuras (todas, o una
muestra uniforme de 20.000), a partir de 50 partidas. Las jugadas se numeran desde el inicio de cada partida; para una
posición posterior a la jugada 15, las cifras se leen diez jugadas después de ella, y otras diez jugadas más tarde, y
los títulos dicen qué jugadas.

- **Partidas decisivas**: las partidas ganadas por cualquiera de los dos bandos, de las que tienen un resultado, con
  las victorias de las blancas, las tablas y las victorias de las negras;
- **Sin damas en la jugada 20**: las partidas en las que las dos damas han salido del tablero en la jugada 20, como sea
  que hayan salido;
- **Duración**: la duración media de las partidas en jugadas (la última jugada de las blancas, sola, cuenta como una),
  y la duración que no supera la mitad de ellas;
- **Llegan a la jugada 20 · jugada 30**: las partidas que siguen en juego en esas jugadas;
- **Rupturas de peones**: en las quince jugadas siguientes a la posición, las jugadas de peón que capturan un peón o
  vienen a atacar uno (una palanca: *…c5* contra d4, *cxd4*), cada una con la parte de las partidas que la juegan como
  una barra; las ocho más jugadas, en al menos una centésima parte de las partidas;
- **Intercambios en las primeras 20 jugadas**: una pieza tomada por una pieza del mismo tipo (un alfil por un
  alfil…), contada en cada partida y dividida entre las partidas;
- **Columnas abiertas en la jugada 20**: las columnas sin ningún peón de ninguno de los dos bandos, con su parte de las
  partidas que llegan ahí;
- **Los órdenes de jugadas que llegan a ella**: las jugadas desde el inicio habitual por las que las partidas llegan a
  la posición, incluida otra primera jugada, con sus partidas y su parte; las partidas de otros órdenes, o desde una
  posición preparada, se cuentan debajo;
- **Dónde están las piezas en la jugada 20**: para los caballos blancos, los alfiles blancos, los caballos negros o los
  alfiles negros, un tablero cuyas casillas son más oscuras donde está una pieza así en más partidas, la parte de una
  casilla bajo el cursor, y las seis casillas en las que está más a menudo;
- **Cuándo se mueve cada pieza por primera vez**: la jugada media en la que cada pieza se mueve por primera vez, según
  la casilla de la que parte, en las partidas en las que se mueve (el enroque mueve el rey y su torre);
- **Lo que queda en la jugada 30**: los caballos, alfiles, torres y damas de cada bando de media, en las partidas que
  llegan ahí.

Un clic en una ruptura de peones o en un orden de jugadas muestra esas partidas en la lista de su base de datos, como
hace un plan. Las cifras se imprimen con el informe, y en su página HTML, después de los planes y las estructuras.

### El resumen del informe
<!-- en: the-reports-summary a859f9a6 -->

El resumen se escribe por pasajes: la estructura de peones, los planes de cada bando, las jugadas hechas, la línea
principal, las evaluaciones. El modelo del asistente escribe cada uno solo a partir de las cifras de ese pasaje,
sujeto a una gramática que solo le deja nombrar las jugadas de la posición, las líneas del informe, sus casillas y sus
cifras; luego el verificador lee cada frase: una cifra debe ser una que el informe da de lo que nombra la frase, una
jugada una de la posición o de sus líneas, un plan o una estructura uno que el informe tiene y del bando que dice, y no
da consejos. Un pasaje rechazado se vuelve a escribir una vez; rechazado dos veces, se queda el pasaje de las
plantillas, y el cursor encima dice por qué. *En qué se basa* lista las cifras, los hechos y las evaluaciones usados;
una tarjeta dice lo que rechazó el verificador. *La versión de las plantillas* muestra el resumen de las plantillas,
*Reescribir* hace que el modelo lo escriba de otra manera, *Copiar* lo copia. Sin el modelo (sin descargar, otro
archivo GGUF, o mientras un torneo en esta máquina ocupa el procesador), las plantillas lo escriben a partir de las
mismas cifras, en inglés o en francés. En el procesador, un resumen tarda unos segundos por pasaje.

### La revisión de una partida
<!-- en: the-review-of-a-game 7c5c4437 -->

En el Tablero de estudio, la partida de un torneo muestra arriba de la pestaña *Revisión* lo que pensaban sus dos
motores, en cuanto se abre y sin ningún análisis: las posibilidades de las blancas a lo largo de la partida según cada
motor en sus propias jugadas (a partir de la proporción de victorias, tablas y derrotas que dio, invertida para las
negras, o si no a partir de su evaluación convertida como hace la revisión), el libro sombreado, y teñidos los tramos en
los que los dos motores veían partidas distintas; debajo, el tiempo de cada jugada, el de las blancas sobre la línea y
el de las negras debajo; el tiempo, la profundidad media y la velocidad de cada motor. Luego sus momentos, cada uno a un
clic: cómo veía cada motor la partida al salir del libro, dónde discreparon, dónde entraron las tablas de finales en una
búsqueda, dónde se vio un mate, y cómo terminó la partida. Una vez analizada la partida, la curva de la revisión se
dibuja sobre las suyas, más gruesa.

En el Tablero de estudio, la pestaña *Revisión*, junto a la notación, lee el análisis de la partida (Alt+G) como lo
haría un entrenador:

- arriba, las posibilidades de las blancas a lo largo de la partida, con los momentos clave como puntos (oscuros para
  una buena jugada, naranjas para un error); un clic lleva a la jugada;
- la teoría de la partida en una de sus bases de datos (la de la pestaña Árbol, si no la primera): sus jugadas de libro
  no se juzgan, y se nombra su novedad; el libro se detiene antes del primer error que ve el motor. Las jugadas que jugó
  el libro de aperturas de un torneo (`{book}` en el PGN) tampoco se juzgan;
- **Momentos clave**: las jugadas de los puntos, cada una con su veredicto (un error con las posibilidades que perdió y
  la mejor jugada, una jugada única con la siguiente mejor del motor: *Jugada única. Gaia: +0.62, la siguiente
  +0.31.*), y dónde empieza el final;
- **Los momentos clave, en palabras**, **La historia de la partida** y **En qué trabajar**, para cada bando, con las
  jugadas que lo muestran; un clic lleva a la jugada.

La misma partida recibe siempre la misma revisión: las mismas evaluaciones, símbolos, momentos clave y comentarios, haga
lo que haga la máquina. El análisis de la partida del Tablero de estudio cuenta nodos en lugar de tiempo: cada posición
se busca durante 20.000 nodos en la primera pasada, cuatro veces más en cada pasada, hasta lo elegido junto al botón
(320.000, 1.280.000, 5.120.000 o 20.480.000 nodos por posición, o *hasta que lo detenga*), con un solo hilo y con la
tabla hash vacía, para que el resultado de una posición dependa solo del motor y de la posición. Se buscan varias
posiciones a la vez, con un proceso del motor para cada una: tantas como hilos tiene el análisis, o la mitad de los
núcleos del procesador hasta cuatro cuando eso es más; menos mientras se juega un torneo en esta máquina, que conserva
sus núcleos. Donde la jugada hecha era la elegida por el motor y la posición no está decidida, una segunda búsqueda de
la posición con dos líneas da la siguiente mejor jugada: una jugada única se indica con ella.

Las posiciones del final con siete piezas o menos pueden juzgarse con exactitud con las tablas de Lichess, consultadas
una vez para esta partida o siempre. *Comentar los momentos clave* escribe un comentario del asistente en cada uno, en
segundo plano, junto al comentario que ya pueda tener una jugada (el análisis de Lichess, el de usted, el de un
comentarista), que nunca se reemplaza; *Anotar la partida* escribe las evaluaciones, los símbolos y las mejores líneas
en la notación. Ctrl+Z deshace cualquiera de los dos.

**La historia de la partida** la escribe el modelo del asistente cuando está disponible, en segundo plano, a partir de
los hechos de la revisión: sus veredictos y evaluaciones, los momentos clave, la apertura, el final y cómo terminó la
partida, con lo que dijeron las tablas de Lichess. El verificador de los comentarios ciñe cada pasaje a esos hechos:
cada jugada, evaluación y nombre que cita debe venir de la revisión. Un pasaje rechazado se escribe de nuevo; rechazado
dos veces, cede su sitio al de la plantilla. Una tarjeta del color del asistente dice que el modelo escribió la
historia y que se comprobó, y lo que rechazó el verificador. *La versión de las plantillas* muestra en su lugar la
historia de las plantillas, *Escribirla de nuevo* hace que el modelo la cuente de otra manera (también con Ctrl+K),
*Copiarla* copia la historia mostrada. Sin el modelo (no descargado, u otro archivo GGUF que no ha aprendido los
comentarios de RookStudio), o mientras un torneo en esta máquina ocupa el procesador, la historia es la de las
plantillas, como ella misma indica. Nada sale de la máquina.

### Lo difícil que fue jugar la partida
<!-- en: how-hard-the-game-was-to-play b5a22f0d -->

Una vez analizada una partida en el espacio Ajedrez (Alt+G), una pasada corta vuelve a buscar cada posición fuera de la
teoría, en segundo plano: cinco líneas, 200.000 nodos, un hilo, con la tabla hash vacía, para que el resultado sea el
mismo de una máquina a otra. Espera mientras el análisis del Tablero está en marcha, se guarda con la partida en el
perfil, y se vuelve a hacer cuando la partida cambia.

Bajo la curva de la revisión, una franja para cada bando muestra lo difícil que fue cada una de sus posiciones (la
teoría rayada, luego tranquila, técnica, aguda y muy aguda); la descripción emergente de una celda dice cuántas jugadas
aguantaban allí, y un clic lleva a ella. La pestaña Revisión añade, para cada bando, sus posiciones agudas, su precisión
en ellas, las jugadas que aguantaron allí, su tramo difícil más largo, y si su partida fue *fácil de jugar* (menos de un
tercio de sus posiciones agudas) o *exigente*, y luego una frase sobre quién tuvo la partida más difícil. Cada momento
clave dice cuántas jugadas aguantaban allí y si se jugó una de ellas. El dosier de un jugador añade su precisión en sus
posiciones agudas, a partir de sus partidas cuya dificultad se conoce.

### Lo que escribe la anotación
<!-- en: what-the-annotation-writes f27f84d4 -->

*Anotar la partida* escribe la revisión en la notación, cada palabra ceñida a las cifras del análisis:

- la evaluación tras cada jugada, y los símbolos ?!, ? y ??, □ para una jugada única, N para una novedad;
- tras un error, la línea que debió jugarse, terminada con su evaluación;
- **!** para una mejor jugada difícil de encontrar (la primera pasada de la revisión prefería otra, y supera a la
  siguiente en 10 puntos de puntuación esperada), **!!** para un sacrificio correcto o la única jugada ganadora, **!?**
  para un intento arriesgado que funciona (un sacrificio o un jaque, que no es la mejor, a menos de una imprecisión de
  ella, y cuya respuesta jugada pierde);
- tras una buena jugada, otra que vale lo mismo (*o 9…Rh8 …*);
- en los momentos clave, la jugada tentadora que con razón se evitó, una captura, un jaque o la elección de la primera
  pasada que pierde al menos lo que un error, con la respuesta que la refuta (*No 8.Axh7+? Rxh7 9.Cg5+ Axg5*): el motor
  del análisis sopesa como máximo tres por jugada;
- la nueva amenaza de una jugada, de mate o sobre una pieza (*amenazando 13.Dh7#*);
- unas palabras al principio de la partida para un bando que jugó al 90 % o más sin ningún error.

Lo que escribe se elige bajo su botón (▾), y se conserva para la próxima vez: la pérdida desde la que empieza una mejor
línea (la imprecisión, el error o el error grave) y su longitud, las evaluaciones, las alternativas, las marcas, las
jugadas tentadoras, las amenazas, el elogio, y ocho tipos de rasgos destacados, dichos en una palabra donde cada uno
aparece por primera vez (piezas colgadas, material no capturado, piezas atrapadas y clavadas, posiciones agudas,
amenazas de mate, peones pasados, ataques dobles, piezas fuertes), hasta una jugada. Una línea bajo el botón los
resume; *Los ajustes tal como venían* los restablece. La anotación se ejecuta en segundo plano; lo que escribió un
comentarista se queda (una jugada que juzgó conserva su símbolo), y Ctrl+Z deshace toda la anotación.

### Una partida anotada con partidas anteriores
<!-- en: a-game-annotated-with-earlier-games 6a909a6f -->

Ctrl+K *Anotar con partidas anteriores…* en el Tablero de estudio escribe en la partida lo que jugaron las partidas
anteriores de su línea. Una hoja ocupa el lugar de las jugadas: lo que se escribirá se muestra en azul en una vista
previa de la notación, con los ajustes al lado (debajo cuando la columna es estrecha), y una línea dice lo que se lee
(*Se lee en Mis bases de datos: 3 bases de datos, 2.400.000 partidas*). Las bases de datos se leen en segundo plano, con
las posiciones leídas hasta ahora; Esc cancela. **Intro** lo escribe todo, **Esc** vuelve atrás. Ctrl+Z lo revierte todo
de una vez, y *Limpiar la partida…* quita las variantes y los comentarios más tarde.

- **Las desviaciones, como variantes cortas** (propuesto). La línea de la partida se recorre desde su primera jugada
  hasta su novedad. En cada jugada en la que las partidas anteriores jugaron otra jugada más a menudo que la de la
  partida (un empate deja la partida en el camino principal: no se escribe nada), la partida más fuerte de otra jugada
  (el rating medio de los jugadores, luego la más reciente, como dice la pestaña Referencias), cuando su rating es
  superior al de los jugadores de la partida (cualquier partida cuando la partida no tiene ratings), tiene sus jugadas
  siguientes escritas como variante, seis medias jugadas por defecto, que terminan con sus jugadores, su año y su
  resultado: *(6.Be2 cxd4 7.cxd4 Nh6 8.b3 Nf5 Sorel – Vidal, 2019, ½-½)*. Las jugadas se cuentan en todas las fuentes,
  también los maestros de Lichess. Una por jugada como máximo. En la novedad, la partida más reciente que había llegado
  a la posición, sea cual sea su fuerza, *la última partida conocida aquí*. Una variante que la partida ya tiene,
  empezando por la misma jugada, se deja como está.
- **Las partidas seguidas, como comentarios.** Más corto de leer: donde la partida más fuerte que había seguido la línea
  hasta ahí deja de seguirla, su nombre tras la última jugada que compartían, *hasta aquí: Kovacs – Ibarra, 2022, 1-0*;
  luego la siguiente más fuerte que aún la sigue, hasta la novedad.

En ambos casos, la novedad recibe **N**: la primera jugada que ninguna partida anterior había jugado, salvo que una
partida anterior llegara a la posición posterior por otras jugadas, como dice la teoría de la revisión; una jugada que
ya tiene N conserva una. Un comentario antes de la primera jugada dice hasta dónde llegó la teoría: *Partidas anteriores
de Mis bases de datos: 1.860 partidas hasta 10…Kb8; la partida deja la teoría en 11.Bh3.* Una jugada de teoría es una
que jugaron al menos cinco partidas anteriores (un ajuste, de 1 a 100). Los comentarios se escriben como texto normal, o
en el idioma de la interfaz cuando el comentario ya tiene idiomas marcados (consulte [Un comentario en varios
idiomas](#un-comentario-en-varios-idiomas)). Un clic en los jugadores de una referencia abre su partida, cuando viene de
una de sus bases de datos.

**Anterior** significa jugada antes de la fecha de la partida, comparando lo que dicen ambas fechas: una partida del
mismo año sin su mes no se cuenta; una partida sin fecha cuenta como anterior, y una partida que anotar sin fecha toma
todas las partidas. La propia partida y sus copias nunca cuentan: su propio registro, una partida de su año que fue la
única en jugar su novedad y, para una partida sin fecha, una partida de los mismos jugadores y de la misma longitud. Al
principio de la apertura, las posiciones a las que llegan más de una décima parte de las partidas (o más de 50.000) no
tienen referencia: la partida más fuerte ahí jugó otra apertura, y la pestaña Árbol dice más.

**Leer en.** *Mis bases de datos* (cada una de sus bases de datos de la página Bases de datos), *Una base de datos
elegida…* (una más, o sola: la de un torneo, un archivo abierto, una de las suyas), y *Lichess · Maestros* una vez
vinculada su cuenta de Lichess, sin marcar por defecto. A los maestros se les pregunta con una petición por cada
posición de la línea y una más por cada referencia escrita, de una en una, y la hoja las cuenta (*Maestros de Lichess:
23 peticiones*). Solo el FEN de la posición va a Lichess, con su token, y nada de sus bases de datos; se cuentan las
partidas de maestros de los años anteriores al de la partida. Si Lichess deja de responder, la hoja dice dónde y por
qué, y sus bases de datos siguen solas. El comando se rechaza mientras se juega una de sus partidas en Lichess. Sin base
de datos, la hoja lo dice y ofrece elegir una. Los ajustes se guardan para la próxima vez; *Los ajustes tal como venían*
los restablece.

**Muchas partidas.** En la lista de Bases de datos, Ctrl+K *Anotar con partidas anteriores…* hace lo mismo para las
partidas elegidas, las del filtro o toda la base de datos, con los mismos ajustes, en segundo plano con su progreso y
*Cancelar*. Por encima de 1.000 partidas, antes se guarda una versión de la base de datos; Ctrl+Z lo deshace de una sola
vez. Lichess no se ofrece ahí: una petición por cada posición de cada partida serían demasiadas. Cuando la base de datos
anotada es una de las que se leen, cada partida cuenta las demás por su fecha, nunca a sí misma.

Otros programas llaman a estas partidas partidas de referencia, y a la primera jugada que ninguna partida anterior jugó,
novedad (TN).

### Cada jugada explicada
<!-- en: every-move-explained 5f600fec -->

*Explicar cada jugada*, en la pestaña *Revisión* (o Ctrl+K), da a cada jugada de la partida una línea, en la pestaña
*Explicaciones* junto a las jugadas; sin revisión, primero se analiza la partida (Alt+G), y sus jugadas se explican en
cuanto termina la revisión. Las líneas llegan en segundo plano, cada una en cuanto está escrita, con cuántas van hechas
y *Cancelar*; las escritas se quedan, y *Explicar el resto* las termina más tarde.

- **La teoría** se agrupa: una línea por cada nombre de apertura al que llegan sus jugadas, tres como máximo, con las
  partidas de sus bases de datos que llegaron a su última posición (*teoría, 61.204 partidas de sus bases de datos*).
- **Una jugada demasiado simple para más** se dice en una palabra: *Forced recapture.*, *The only legal move.*
- **Las demás** reciben una frase del modelo del asistente, escrita a partir de los hechos de la posición, con una
  gramática que solo le deja nombrar jugadas legales, y cada frase leída por el verificador; una frase que el
  verificador rechaza se sustituye por la de la plantilla, y al pasar el ratón por *plantilla: el verificador rechazó la
  frase del modelo* se ve por qué. Sin el modelo, las escriben las plantillas; cuando no tienen nada que decir, lo dicen
  las propias palabras de la revisión (*The engine preferred 14…Bf5.*).

Cada línea dice de dónde viene: la teoría, el modelo, una plantilla, una palabra, la revisión. *Todas las jugadas*, *Las
jugadas que importan* (las jugadas marcadas, las jugadas únicas, los puntos de inflexión, la novedad) y *Los momentos
clave* eligen cuáles se muestran; un clic va a la jugada. El resumen las cuenta y da el tiempo que tarda una jugada, con
los hechos reunidos y la frase del modelo comprobada: alrededor de un cuarto de segundo para la frase en una GPU, unos 3
segundos por jugada en un procesador compartido con otro trabajo (32 jugadas explicadas en un minuto y medio). Se
guardan con la revisión, junto a las jugadas, nunca en la partida: *Escribirlas en la partida* las convierte en
comentarios del asistente, marcados como suyos en el PGN, junto al comentario que ya tiene una jugada, que nunca se
reemplaza; Ctrl+Z los deshace todos. Nada sale de la máquina. Se bloquea mientras se juega en Lichess una de sus
partidas, y se oculta durante una partida contra un motor hasta que termina.

### La visita guiada y «¿Por qué no?»
<!-- en: the-guided-visit-and-why-not f67b11ea -->

*Visita guiada*, en la pestaña *Revisión* (o Ctrl+K), lo lleva por los momentos clave de la revisión uno tras otro (sus
jugadas marcadas cuando no tiene ninguno): el tablero muestra la posición antes de la jugada de la partida, y pregunta
*Antes de ver el porqué: ¿qué habría jugado?* Haga la jugada en el tablero o escríbala; no se muestra nada antes de su
respuesta, ni la evaluación, ni una flecha, ni la notación de la partida, y Espacio dice *No lo sé*. Luego su respuesta
se juzga como *Adivinar las jugadas* juzga un intento (consulte [Adivinar las jugadas](#adivinar-las-jugadas)): la
jugada del motor 3 puntos, una jugada igual de buena 2, una jugable 1, si no 0, según el motor del análisis, un segundo
para cada una; el tablero muestra su jugada en azul, la del motor en verde y la de la partida en naranja, con una
explicación ceñida a los hechos de la revisión y en qué se basa (el motor de la revisión y su línea, los hechos de las
posiciones). Intro pasa al siguiente momento, *Ver la línea* juega la línea del motor en el tablero, Esc detiene la
visita. Una respuesta equivocada, sin puntos o *No lo sé*, se convierte en una tarjeta del repaso de hoy, como sus
errores (consulte [Sus errores como ejercicios](#sus-errores-como-ejercicios)): la posición, con la jugada del motor por
encontrar.

**¿Por qué no?** (Alt+Q) hace al asistente la pregunta *Comparar* (consulte [Preguntas](#preguntas)) con una sola tecla,
dondequiera que se muestre una jugada: tras una jugada probada en el tablero (una variante, como siempre), compara la
jugada con la de la partida; en la propia jugada de la partida, la mejor de la revisión frente a ella; el botón derecho
sobre una línea de un motor en la pestaña Análisis, o sobre una jugada de la pestaña Árbol, ofrece *¿Por qué no …?*; en
la visita guiada, *¿Por qué no otra jugada?* compara su respuesta, o la jugada de la partida, con la del motor. La
respuesta llega en la pestaña Preguntas (en la visita, debajo de ella): el motor tras cada una de las dos jugadas (un
hilo, 300.000 nodos por posición), los hechos de ambas posiciones, las partidas y la puntuación de sus bases de datos, la
continuación; *Añadir a la notación* la escribe, como para cualquier pregunta. Sin conversación libre: el asistente
responde lo que establecen el motor, sus bases de datos y los hechos. Ambas se bloquean mientras se juega en Lichess una
de sus partidas, y se ocultan durante una partida contra un motor hasta que termina.

### Exportar e imprimir
<!-- en: exporting-and-printing c7485950 -->

*Exportar…* bajo el Tablero de estudio, junto a *Copiar FEN* y *lichess.org…*, abre la hoja Exportar en lugar de la
página; Esc vuelve a ella. Sus formatos son botones en lo alto, con el elegido la última vez ya seleccionado
(<kbd>Ctrl</kbd>+<kbd>Av Pág</kbd> y <kbd>Ctrl</kbd>+<kbd>Re Pág</kbd> los recorren); su izquierda muestra el archivo
tal como será, su derecha lo que entra en él, y cada formato conserva sus ajustes para la próxima vez. Intro guarda: el
diálogo del sistema se abre en la carpeta elegida la última vez. Todo lo hace RookStudio, en su disco: no se envía nada
a ninguna parte (compartir una partida en lichess.org es cosa de *lichess.org…*, consulte [Posiciones y partidas a
Lichess](#posiciones-y-partidas-a-lichess)).

- **Página HTML**: un solo archivo con todo dentro, que se abre sin Internet, también en un móvil, y se puede enviar
  tal cual. El tablero con los colores y las piezas de la aplicación, las jugadas, sus comentarios y variantes; un clic
  en una jugada la muestra, también en una variante, con las flechas y casillas dibujadas en esa jugada; <kbd>←</kbd>
  <kbd>→</kbd> <kbd>Inicio</kbd> <kbd>Fin</kbd> recorren las jugadas y <kbd>F</kbd> gira el tablero. Lo que contiene se
  marca: los comentarios, las variantes, las flechas y casillas, los comentarios del asistente (marcados como suyos), las
  evaluaciones y su curva, los relojes. Su peso se estima antes de guardarla. Desde la página Bases de datos, o desde la
  página Tablero cuando su partida se abrió desde la lista de una base de datos, la página contiene esta partida o las
  partidas del filtro, elegidas en una lista en lo alto (<kbd>Re Pág</kbd>, <kbd>Av Pág</kbd>); más allá de 200
  partidas sería demasiado pesada para abrirse, y la hoja pregunta: una página por partida en una carpeta, con su lista
  (`index.html`), o las 200 primeras. Una partida con un vídeo, una lección o imágenes en sus comentarios se guarda como
  una carpeta: la página, `index.html`, que reproduce la partida al compás de su vídeo o de su lección, y sus archivos
  multimedia junto a ella (consulte [Un vídeo junto a la partida](#un-vídeo-junto-a-la-partida), [Una lección grabada en
  el tablero](#una-lección-grabada-en-el-tablero)). Una partida con comentarios en varios idiomas muestra el idioma del
  navegador del lector.
- **Diagrama, PNG o SVG**: la posición mostrada, con las flechas y casillas dibujadas en esa jugada (el botón derecho),
  las coordenadas, un punto junto al borde del bando que juega, las negras abajo cuando les toca a las negras (si está
  marcado), la última jugada (si está marcado) y una leyenda bajo el tablero, que empieza como *Juegan las blancas* y se
  escribe como quiera (*Juegan las blancas y ganan*). Con los colores de la aplicación, o en blanco y negro para
  imprimir. El PNG tiene 480 píxeles de ancho, o el doble para una pantalla densa; el SVG no tiene tamaño y se dibuja
  nítido a cualquiera. *Copiar la imagen*, o <kbd>Ctrl</kbd>+<kbd>Mayús</kbd>+<kbd>C</kbd> desde cualquier lugar de la
  página Tablero (y *Copiar el diagrama* en la paleta de comandos), pone el PNG en el portapapeles, para un mensaje o un
  documento.
- **GIF o vídeo**. El GIF, corto, para un mensaje o un foro: la partida con los colores de la aplicación, de una jugada
  a otra (*Solo de … a …* para un pasaje), un fotograma por jugada a la velocidad elegida, con el último más largo; los
  nombres de los jugadores y el resultado en una banda, la jugada bajo el tablero, la última jugada marcada y las
  flechas de la partida, según lo marcado. Se hace en segundo plano, con su progreso y *Cancelar*, y su peso se estima
  antes: por encima de 2 MB, la hoja dice que es pesado para un mensaje o un foro, y ofrece un pasaje o un tamaño menor.
  El vídeo, un MP4: véase [Una partida en vídeo](#una-partida-en-vídeo).
- **Hoja de ejercicios**: posiciones para resolver, en papel (véase [Hojas de ejercicios y
  planillas](#hojas-de-ejercicios-y-planillas)).
- **Texto y Word**: la partida para un documento suyo (véase [Diseño de página, Word y códigos
  QR](#diseño-de-página-word-y-códigos-qr)).
- **Imprimir · PDF**: un PDF hecho por RookStudio, igual en todos los sistemas, con su vista previa como la página
  exacta. *Abrir para imprimir* (Intro, <kbd>Ctrl</kbd>+<kbd>P</kbd>) lo pasa al lector del sistema, que imprime;
  *Guardar el PDF…* lo guarda donde elija. El papel es A4 o Letter, según el idioma y el país del sistema, o según lo
  elegido. Una partida se imprime en una o dos columnas, con sus cabeceras en lo alto de la página, con diagramas en sus
  momentos clave (los errores de la revisión, si no las jugadas marcadas !!, ??, ? y !), en cada comentario con flechas
  o casillas (o `[#]`, o un diagrama marcado con Ctrl+D), cada 10 jugadas, o ninguno; los comentarios del asistente y
  las evaluaciones junto a las jugadas, si están marcados; las imágenes de los comentarios debajo de ellos; un
  comentario escrito en varios idiomas, en el idioma de la interfaz o en todos ellos (*Comentarios en*). Su texto se
  puede seleccionar y copiar: sus fuentes van incrustadas, Inter o Source Serif, y la fuente china del sistema cuando la
  página tiene caracteres chinos. Cuando el sistema no tiene lector de archivos PDF, el PDF se guarda y se abre su
  carpeta.
- **PGN**, desde la página Bases de datos: la partida elegida o las partidas del filtro. *Escribir los nombres en las
  partidas* (desactivado al principio, las partidas tal como se leyeron) escribe blancas y negras como los tiene la
  tabla de nombres de la base de datos (consulte [Nombres de los jugadores](#nombres-de-los-jugadores)), con los id FIDE
  y los títulos de los jugadores cuando los conoce; la base de datos misma no cambia. *Qué conserva* deja fuera los
  comentarios, las variantes, los símbolos, las flechas y casillas, las evaluaciones y los tiempos de reloj o las
  preguntas de entrenamiento (consulte [Limpiar una partida](#limpiar-una-partida)). Las partidas del filtro de una
  base de datos con introducción empiezan con ella, el comentario de una partida sin jugadas, mientras esté marcado *Su
  introducción primero, como una partida sin jugadas* (consulte [Los textos de una base de
  datos](#los-textos-de-una-base-de-datos)).

Lo que muestra una exportación nombra a los jugadores como lo hace la tabla de nombres, como los muestra la lista de
partidas. Las páginas HTML y los PDF terminan con el aviso de las piezas dibujadas (*Cburnett*, licencia BSD de 3
cláusulas; *Chessnut*, Apache 2.0; *Celtic* y *Fantasy*, MIT; *Merida*, GPL 2 o posterior); el PNG de un diagrama lo
lleva en su texto, y su SVG en un comentario.

*Imprimir…* también está donde hay algo que leer en papel: un repertorio en la página Aperturas (cada línea bajo la que
deja, un diagrama en cada bifurcación, sus notas, y su cobertura y sus huecos como anexo, cuando se han medido; un
repertorio vacío no tiene nada que imprimir: antes marque sus jugadas con estrella en la pestaña Árbol), el dosier de un
jugador, un informe de apertura y la tabla cruzada de un torneo (en páginas apaisadas, con todos los jugadores; la
clasificación, los encuentros, los tableros y los jugadores de un torneo por equipos, las rondas de una eliminatoria
match a match). El dosier, el informe y la tabla cruzada también tienen *Página HTML*: el mismo contenido como página
propia, con sus líneas reproducibles en un tablero junto al texto. Los textos de una base de datos se convierten en un
PDF o una página desde su tarjeta o desde un texto que se lee (*Exportar…*, *Imprimir…*): primero los textos, luego las
partidas que enlazan, cada enlace seguido del número de su partida en el documento (consulte [Los textos de una base de
datos](#los-textos-de-una-base-de-datos)). El Tablero del espacio Motores conserva sus propias exportaciones
(*Copiar PGN*, *Guardar la partida como PGN…*).

### Hojas de ejercicios y planillas
<!-- en: worksheets-and-score-sheets be47e50b -->

Una **hoja de ejercicios** imprime cuatro, seis, nueve o doce posiciones por página, con un título, una línea para el
nombre y la fecha, y dos líneas para responder. *Hoja de ejercicios…* está en una colección de ejercicios y en *Mis
errores* (véase [Colecciones de ejercicios](#colecciones-de-ejercicios) y [Sus errores como
ejercicios](#sus-errores-como-ejercicios)), y *Hoja de ejercicios*, entre los formatos de la hoja Exportar, toma los
diagramas marcados de una partida o las partidas del filtro. *Elegir…* conserva o descarta cada posición (un clic, o
Espacio). Vienen tal cual, las más fáciles primero, o mezcladas: *Mezclar de nuevo* da otra hoja con las mismas
posiciones, para un segundo grupo.

Las soluciones están en una página aparte al final, para guardar o para entregar más tarde; o en un código QR junto a
cada posición, que contiene la propia solución (un móvil la muestra sin Internet); o no se dan. Las posiciones sin
solución se cuentan, con *Descartarlas*.

*Diagrama, PNG o SVG* también guarda varios diagramas a la vez: los diagramas marcados de una partida, uno cada pocas
jugadas, o las partidas del filtro en la posición encontrada. Una carpeta nueva recibe las imágenes, numeradas en orden,
y no se sobrescribe nada; o bien *Un solo PDF, seis por página…*.

**Planillas**: *Planillas…* sobre la tabla cruzada de un torneo las imprime con los nombres de una ronda, o rellenas con
las jugadas; Ctrl+K *Planillas en blanco…* las imprime vacías. Dos en una página A4, para cortar, o una; 40, 60 o más
jugadas por planilla, con una columna para el tiempo si quiere. Una partida más larga que su planilla sigue en una
segunda.

### Diseño de página, Word y códigos QR
<!-- en: page-layout-word-and-qr-codes f01a17f4 -->

*Diseño de página*, entre los ajustes de un PDF, ofrece *Normal*, *Densa* y *Letra grande*. *Cambiar…* ajusta el papel,
la fuente (Inter, o Source Serif, con remates), el tamaño del texto, los márgenes, 10 mm más en el borde interior para
encuadernar, un encabezado suyo en cada página y los números de página; *Guardar este diseño con un nombre…* añade el
suyo a los demás (un clic derecho lo quita). Cada tipo de documento, una partida, un repertorio, una hoja de ejercicios,
conserva el suyo.

Un repertorio se imprime en variantes o **en una tabla**: una fila por variante, una columna por jugada, sin repetir una
jugada ya dada más arriba; una tabla por rama, o una sola, con sus notas en la última columna si quiere.

**Texto y Word** lleva una partida a un documento suyo:

- *Guardar el documento de Word…* escribe un `.docx`, que también abren LibreOffice, Pages y Google Docs: las cabeceras,
  las jugadas, los comentarios y diagramas en los momentos clave. Sus estilos tienen nombre: cambie *Ajedrez jugadas* en
  el documento y toda la partida lo sigue. Guardado como `.txt`, solo tiene el texto;
- *Copiar con el formato* pone lo mismo en el portapapeles, para pegarlo en un documento ya abierto (en Windows y
  Linux);
- *Copiar el texto*: solo el texto, para un mensaje.

Las piezas se escriben con sus letras, las inglesas, o como figurines.

**Un código QR**, junto a un diagrama (*de la posición* o *de la partida*), o impreso con una partida: un móvil la abre
en el tablero de lichess.org. Crearlo no envía nada: las jugadas están en la dirección, sin los nombres ni los
comentarios, y Lichess las ve cuando alguien escanea el código. Una partida larga da un código fino: imprímalo con 5 cm
de ancho como mínimo, o use el de la posición. Una partida que no empieza en la posición habitual solo tiene el de la
posición.

### Una partida en vídeo
<!-- en: a-game-as-a-video 856cb9c6 -->

*Vídeo, MP4*, en el formato *GIF o vídeo*, filma el tablero con los jugadores, la jugada, su comentario y las jugadas
anteriores. La imagen es ancha, cuadrada, o vertical para un móvil, de 720p a 2160p. El control bajo la vista previa
recorre las jugadas.

Una jugada se queda el tiempo fijado, más cuando tiene un comentario, lo que se tarda en leerlo; o la partida conserva
su propio ritmo, según sus relojes, en cinco minutos como máximo. Los comentarios, las flechas, la última jugada, la
barra de evaluación y un título se marcan. El vídeo es mudo, salvo que pida los sonidos de las jugadas, o las jugadas
dichas en voz alta cuando está la voz de su idioma.

El tablero puede ser el 3D, visto como lo muestra la página Tablero: quieto, o con la cámara girando despacio a su
alrededor. En este segundo caso la tarjeta gráfica dibuja de nuevo cada imagen, y tarda muchos minutos.

El vídeo se hace en su ordenador, en segundo plano: puede cerrar la hoja, y espera mientras se juega aquí un torneo. Si
se cancela, no deja ningún archivo.

## Bases de datos
<!-- en: databases e5980ed0 -->

La página **Bases de datos** reúne sus bases de datos de partidas: su lista a la izquierda, las partidas de la elegida a
la derecha. Una base de datos es una carpeta propia (`Name.fcgdb`), que se lee rápido incluso con millones de partidas.

### Importar partidas
<!-- en: importing-games 585f61e7 -->

*Nueva base de datos* crea una, con su nombre escrito en el sitio; *Añadir una base de datos…* lista una carpeta de base
de datos creada en otro sitio, y sus archivos se quedan donde están. *Importar a esta base de datos…* toma un archivo
PGN, o un archivo `.zst`, `.gz` o `.zip` que contenga uno; un archivo soltado sobre la página va a la base de datos
elegida, o a una nueva con su nombre, y *Pegar partidas* importa el texto PGN del portapapeles. La importación se hace
en segundo plano con baja prioridad (un torneo que se juegue al lado no pierde tiempo), con su progreso, su velocidad y
*Cancelar*. Las partidas ya guardadas se conservan si se detiene (cada 262.144 partidas, y al final), e importar de
nuevo el archivo solo añade las que faltan; las partidas que ya están en la base de datos se omiten.

Al final, un aviso sobre la base de datos dice lo que llegó: las partidas añadidas, las que ya estaban y las dañadas
entre las añadidas (una jugada que no se puede leer o es ilegal, un texto cortado, una posición inicial que no es
válida), cada una conservada hasta esa jugada con su texto tal como estaba; *Verlas en la lista*, o un clic en una,
muestra el archivo en su línea. Las partidas que ya estaban, de otra fuente, la misma partida con sus cabeceras escritas
de otra manera, se indican con *Fusionarlas* y *Verlas antes* (consulte [Partidas duplicadas](#partidas-duplicadas)).
Un disco lleno, una detención pedida u otro error dicen lo que se conserva y lo que hace falta, con *Reanudar la
importación* y *Abrir la carpeta de la base de datos*; un archivo que no se puede seguir leyendo dice por qué, y las
partidas leídas antes se conservan. Luego se construye el árbol de aperturas de la base de datos, en segundo plano.
Un archivo PGN que empieza con una introducción, el comentario de una partida sin jugadas, la ofrece como la de la base
de datos (consulte [Los textos de una base de datos](#los-textos-de-una-base-de-datos)), y los temas de las partidas
nuevas se buscan cuando se buscaron los de la base de datos (consulte [Temas de las partidas](#temas-de-las-partidas)).

Un archivo cuyos bytes no son texto (un programa, una imagen, un archivo comprimido que la importación no conoce) se
rechaza antes de leerlo como PGN: no se importa nada, y una base de datos nueva creada para él no se conserva.

Las partidas de las variantes de Lichess (su etiqueta `Variant`) se importan con sus reglas y conservan su variante:
consulte [Variantes del ajedrez](#variantes-del-ajedrez).

Un archivo EPD o FEN (`.epd`, `.fen`) también se acepta, importado o soltado: cada posición pasa a ser una partida que
empieza en ella, con sus operaciones conservadas: `id` como evento de la partida, los comentarios `c0` a `c9` y las
demás operaciones (`bm`, `am`…) en su primer comentario. Las líneas que no son posiciones se indican en el informe.

Una base de datos en la que escribe otro programa (otro RookStudio que importa en ella, por ejemplo) se abre en solo
lectura: la lista, el árbol y las búsquedas funcionan; la importación y el guardado de partidas esperan a que ese
programa haya terminado. *Quitar de la lista* deja los archivos de una base de datos donde están.

### Las bases de datos en sí
<!-- en: the-databases-themselves eb5ce57a -->

La lista de bases de datos se agrupa por tipo: *Borrador*, *Mis partidas*, *Partidas*, *Aperturas*, *Entrenamiento*, y
luego los torneos y archivos PGN *Leídas sin copia*. Una base de datos arrastrada a otro grupo cambia de tipo; *Tipo*,
bajo su nombre, hace lo mismo. La **base de datos de borrador** de la sesión está siempre arriba: las partidas llegan a
ella desde la lista (C, luego *Borrador*), desde el Tablero (Ctrl+K, *Poner esta partida en la base de datos de
borrador*) o desde una búsqueda, el tiempo de clasificarlas antes de que pasen a su base de datos; se conserva hasta que
usted la vacía.

F2, o *Renombrar* junto a su nombre, renombra en el sitio la base de datos elegida: Intro también renombra su carpeta,
cuando nada más la usa (una importación, el árbol de aperturas en construcción), y Esc conserva el nombre.
*Describirla* añade una línea que dice lo que contiene, mostrada bajo su nombre. Su tarjeta también lista sus textos,
una introducción y artículos guardados con sus partidas (consulte [Los textos de una base de
datos](#los-textos-de-una-base-de-datos)).

*Buscar bases de datos…* lee su carpeta personal y sus subcarpetas en segundo plano (sin las carpetas ocultas ni el
perfil del programa), u otra carpeta con *Otra carpeta…*; lista las bases de datos encontradas, en gris las que ya están
en la lista, y *Añadir las … elegidas* lista las marcadas, leídas donde están. *Añadir una base de datos…* lista una
carpeta de base de datos (`.fcgdb`) creada en otro sitio, o restaura una copia de seguridad (`.zip`, consulte [Copias de
seguridad y versiones](#copias-de-seguridad-y-versiones)).

*Eliminar…* (o Supr) muestra en el sitio lo que se va: sus partidas y su espacio en el disco van a la papelera del
sistema, desde donde puede recuperarla (y luego *Añadir una base de datos…*), y sale de la lista con sus versiones; las
partidas copiadas en otras bases de datos se quedan allí. Intro la mueve a la papelera, Esc la conserva. Cuando la
papelera la rechaza (una unidad de red, una memoria USB), se le dice por qué, la base de datos vuelve a la lista, y solo
*Eliminar definitivamente* borra sus archivos, que no se pueden recuperar.

### Copias de seguridad y versiones
<!-- en: backups-and-versions 304331ea -->

Una **versión** es la base de datos tal como estaba, guardada en su perfil antes de cada cambio grande: una importación,
una compactación, cabeceras editadas en más de 1.000 partidas. Se conservan las tres últimas, listadas bajo la base de
datos elegida con el cambio al que preceden y sus partidas; *Restaurar como base de datos nueva* lista una junto a ella,
sin tocar nunca la base de datos en sí. Una versión no ocupa espacio: sus archivos son los de la base de datos,
enlazados, ya que una base de datos nunca vuelve a escribir un archivo. Una base de datos en otro disco que el de su
perfil no tiene ninguna (sería una copia completa), y la página lo dice. *También una versión cada día que la base de
datos cambia* conserva además una al día, durante los siete últimos días.

*Copia de seguridad…* escribe la base de datos en un solo archivo `.zip`, en segundo plano con su progreso y
*Cancelar*, sin el árbol de aperturas (se vuelve a construir). El archivo se vuelve a abrir con *Añadir una base de
datos…*, o soltándolo sobre la página Bases de datos: se restaura como base de datos nueva, con su contenido comprobado,
sin tocar nunca el original. Ctrl+K tiene *Renombrar la base de datos*, *Eliminar la base de datos…*, *Hacer una copia
de seguridad de la base de datos…*, *Restaurar una copia de seguridad…* y *Buscar bases de datos…*.

### Los textos de una base de datos
<!-- en: a-databases-texts 6f42795c -->

Una base de datos guarda textos junto a sus partidas: una introducción, estudios de una apertura, lecciones, cada uno
enlazando a sus partidas y a sus posiciones. Son archivos de la carpeta de la base de datos (`texts/`, un archivo
Markdown por texto, con sus imágenes al lado), así que van adonde vaya la base de datos: una copia de su carpeta, un
cambio de nombre, una copia de seguridad y su restauración, una versión (consulte [Copias de seguridad y
versiones](#copias-de-seguridad-y-versiones)).

En la página Bases de datos, la tarjeta de la base de datos elegida los lista bajo *Sus textos · 3*: ↓ elige uno (↑ ↓
los recorren), Intro o un doble clic lo lee, **E** lo edita, **Alt+↑** y **Alt+↓** lo mueven en la lista, Esc no elige
ninguno (Intro vuelve entonces a abrir la lista de partidas). **Ctrl+N** (o *Texto nuevo… · Ctrl+N*, o Ctrl+K *Texto
nuevo en esta base de datos*) escribe uno nuevo (consulte [Escribir un texto](#escribir-un-texto)); en las demás
páginas, Ctrl+N sigue siendo una partida nueva. *Buscar palabras en sus textos* lista los textos que las contienen.
*Exportar…* los convierte en un PDF o una página HTML: primero los textos, luego las partidas que enlazan, cada enlace
seguido del número de su partida en el documento (*partida 3*, o *partida eliminada*), consulte [Exportar e
imprimir](#exportar-e-imprimir). Un texto eliminado se restaura con *Restaurarlo · Ctrl+Z* en la tarjeta.

**Leer** un texto lo muestra en lugar de la página; Esc, o *Volver*, vuelve atrás. Sus encabezados, párrafos, negritas y
cursivas, listas, tablas e imágenes se maquetan, sus diagramas se dibujan como tableros, y sus enlaces llevan más allá:

- un clic en un diagrama abre su posición en la página Tablero, con la pestaña Árbol sobre esta base de datos;
- un clic en una partida la abre en la página Tablero en su jugada, y *Volver al texto* regresa; una partida que la base
  de datos ya no tiene (eliminada, o con sus cabeceras cambiadas desde entonces) se queda en gris, *partida eliminada*;
- un clic en una posición la abre en la página Tablero.

Ctrl+F busca palabras en el texto (Intro la siguiente, Mayús+Intro la anterior, Esc cierra la búsqueda). *Editar · E*,
*Exportar…* e *Imprimir…* están en la línea de su título.

**La introducción**, como mucho un texto de la base de datos, se muestra plegada encima de su lista de partidas cuando
se abre la lista: su título y sus tres primeras líneas, *Leer más* la despliega, *Plegarla* la vuelve a plegar. *No
volver a mostrarla* deja de mostrarla allí, para esa base de datos: una elección de su perfil, la base de datos en sí se
queda como está; el texto se queda entre los demás, *Volver a mostrar la introducción encima de la lista* en la tarjeta
la recupera, y Ctrl+K *Leer la introducción* la lee.

**En un archivo PGN**, una introducción es el comentario de una primera partida sin jugadas, que otros programas
muestran tal cual. Una exportación PGN de las partidas del filtro empieza con ella cuando está marcado *Su introducción
primero, como una partida sin jugadas*. Un archivo PGN importado que empieza así (un comentario largo, o uno con un
encabezado o un diagrama) la ofrece en la tarjeta de la importación, y nunca se guarda sin su clic: *Guardarla como
introducción de la base de datos* (*Hacerla la introducción de la base de datos* cuando ya hay una, que entonces se
queda entre los textos), con la partida sin jugadas que la contenía marcada como borrada; *Dejarla como partida* la
conserva tal como llegó. Los textos de una base de datos ChessBase se cuentan al importarla y se dejan fuera (consulte
[Bases de datos ChessBase](#bases-de-datos-chessbase)).

Una base de datos en la que escribe otro programa tiene sus textos en solo lectura hasta que ese programa la libere; un
torneo o un archivo PGN leído sin copia no guarda ninguno (impórtelo primero).

### Escribir un texto
<!-- en: writing-a-text 724ff765 -->

Un texto se escribe en lugar de la página: *Texto nuevo… · Ctrl+N* en la tarjeta de la base de datos, **E** sobre un
texto elegido allí, o *Editar · E* mientras se lee. Arriba, su título (*Introducción* para el primer texto de una base
de datos), *La introducción de la base de datos* (marcada, pasa a ser la que se muestra encima de la lista, en lugar de
la anterior), *Guardar · Ctrl+S* y *Eliminar…*. El código fuente está a la izquierda, tal como lo escribe, y su vista
previa a la derecha, tal como se leerá.

Los botones sobre el código fuente escriben en el cursor:

- *Encabezado*: `## ` al principio de la línea;
- *Diagrama de la posición del Tablero · Ctrl+D*: la posición actual de la página Tablero, dibujada como un tablero
  donde está el cursor (en gris para una partida de una variante);
- *Enlace a la partida elegida · Ctrl+L*: la partida elegida en la lista de esta base de datos, si no la partida del
  Tablero cuando viene de esta base de datos, en la jugada mostrada; la línea bajo los botones la nombra (*La partida
  elegida: …*);
- *Enlace a la posición del Tablero*: palabras que abren la posición del Tablero, *esta posición*, que usted cambia en
  el código fuente por las suyas.

El texto es Markdown: `**bold**`, `*italic*`, `- ` al principio de una línea para una lista, `## ` para un encabezado,
`![A caption](picture.png)` para una imagen puesta en la carpeta `texts` de la base de datos. Los botones escriben tres
marcas propias de RookStudio, que otros programas muestran tal como están escritas:

```
[diagram 8/8/4k3/8/2K5/8/3P4/8 w - - 0 1]
[%rs game "the game of round 5" "Club 2026" 41 "Duval, Anne" "Lindqvist, Erik" "2026.03.14" "5" 23]
[%rs position "this position" "8/8/4k3/8/2K5/8/3P4/8 w - - 0 1"]
```

un diagrama en una línea propia, una partida (sus palabras, su base de datos, su número, sus jugadores, su fecha y su
ronda, la media jugada en la que se abre; una partida cuyo número cambió se vuelve a encontrar por sus cabeceras), y una
posición. Ctrl+Z deshace, incluido lo que escribieron los botones.

Ctrl+S guarda (*Guardado.*). Esc, o *Volver*, sale; con cambios sin guardar, pregunta antes en el sitio: *Guardar y
salir · Intro*, *Salir sin guardar* o *Seguir escribiendo · Esc*. *Eliminar…* también pregunta (*¿Eliminar «Planes de
la Najdorf»?*): *Eliminar · Intro* saca su archivo de la carpeta de la base de datos, *Conservarlo · Esc* lo conserva;
en la tarjeta de la base de datos, Ctrl+Z lo restaura.

### Archivos desde el gestor de archivos
<!-- en: files-from-the-file-manager b12bbff1 -->

Un doble clic en un archivo `.pgn`, `.fen` o `.epd` puede abrir RookStudio: una partida en el Tablero, varias en la
página Bases de datos, leídas sin copia (*Importar a una base de datos nueva* las copia en un solo gesto); varias
posiciones se importan en una base de datos nueva con el nombre del archivo. Los tipos se eligen en el primer inicio
(`.pgn` marcado), y luego en *Ajustes*, *Archivos*. En Windows, RookStudio se inscribe en la
configuración de su cuenta: pasa a ser el programa de los tipos que ningún otro programa tiene, y *Abrir con* lo ofrece
para los demás. En Linux, se declara a su escritorio (un archivo desktop en sus aplicaciones, los tipos FEN y EPD), y el
gestor de archivos lo ofrece: usted lo elige. En macOS, la propia aplicación declara los tipos. Un archivo dado en la
línea de comandos (`rookstudio game.pgn`) se abre del mismo modo.

### La lista de partidas
<!-- en: the-game-list 4351c6a6 -->

La lista da de cada partida su número, sus jugadores, su Elo, su resultado, el evento, la fecha, el código ECO y la
longitud; un clic en un encabezado la ordena. Las grafías de un jugador unidas en la tabla de nombres de la base de
datos (consulte [Nombres de los jugadores](#nombres-de-los-jugadores)) se muestran con el nombre del jugador, y bajo el
ratón el nombre dice cómo lo escribe la partida. El filtro rápido de arriba acepta palabras libres: jugadores, evento,
año, código ECO, resultado (`carlsen 2024 B90`). ↑ ↓ recorren la lista y la partida elegida se muestra al lado, en un
tablero pequeño con sus jugadas; Intro o un doble clic la abre en la página Tablero. Millones de partidas se desplazan y
se ordenan al instante. **Partidas**, **Torneos**, **Jugadores**, **Comentaristas**, **Fuentes**, **Equipos** y
**Temas**, junto al nombre de la base de datos sobre la lista (Alt+1 a Alt+7), alternan entre sus partidas, sus nombres
y los temas de sus partidas (consulte [Jugadores, comentaristas, fuentes y
equipos](#jugadores-comentaristas-fuentes-y-equipos), [Torneos y tablas cruzadas](#torneos-y-tablas-cruzadas) y [Temas
de las partidas](#temas-de-las-partidas)). La introducción de una base de datos se muestra plegada encima de su lista
(consulte [Los textos de una base de datos](#los-textos-de-una-base-de-datos)). *Exportar…*, tras el número de partidas, convierte la partida elegida o las
partidas del filtro en una página para reproducir, un GIF animado, un PDF o un archivo PGN, con los nombres de los
jugadores de la tabla de nombres escritos en ella si se pide (consulte [Exportar e imprimir](#exportar-e-imprimir)).
*Extraer ejercicios…*, en la barra de la lista, hace que el motor encuentre en segundo plano las posiciones de estas
partidas en las que una jugada gana o salva la partida, una colección que resolver (consulte [Ejercicios de una base de
datos](#ejercicios-de-una-base-de-datos)).

### Elegir partidas
<!-- en: choosing-games a168e0d6 -->

Ctrl+clic añade una partida a las elegidas o la quita, Mayús+clic elige todas las partidas desde la última en la que se
hizo clic, Espacio la partida bajo el cursor, Ctrl+A todas las partidas del filtro; una barra sobre la lista dice
cuántas hay elegidas. Lo que sigue actúa sobre las partidas elegidas, y si no sobre la partida bajo el cursor. **C** las
copia a otra base de datos (o a *Borrador*), **D** las mueve, en segundo plano con su progreso. **Supr** las borra: una
partida borrada se queda en la base de datos, en gris bajo el botón *Borradas* de la barra (que las muestra u oculta),
e Intro sobre ella la recupera; *Compactar la base de datos* elimina definitivamente las partidas borradas (consulte
[Mantenimiento](#mantenimiento)). **K** las marca, **E** edita sus cabeceras, **N** las limpia (consulte [Limpiar una
partida](#limpiar-una-partida)), **Ctrl+T** las archiva en un tema suyo (consulte [Sus propios
temas](#sus-propios-temas)). Ctrl+Z deshace el último de estos cambios, y las partidas copiadas se sacan de su nueva
base de datos.

### Columnas de la lista
<!-- en: columns-of-the-list 1411b757 -->

*Columnas…*, sobre la lista, muestra u oculta las columnas que no están por defecto: lugar, ronda, comentarista,
apertura, ritmo de juego, notas, Elo medio, la variante (consulte [Variantes del ajedrez](#variantes-del-ajedrez)), los
tres primeros temas de la partida (consulte [Temas de las partidas](#temas-de-las-partidas)). Cada base de datos conserva sus propias columnas, su orden y sus anchos, tal como usted los deja.

### Marcas y posiciones críticas
<!-- en: marks-and-critical-positions 538f0092 -->

Las **marcas** de una partida dicen lo que es para usted: mejor partida, partida decisiva, partida modelo, novedad,
teoría de aperturas, táctica, estrategia, final, y una bandera naranja. K abre su menú sobre las partidas elegidas, y
una cifra del 1 al 9 pone o quita una marca; la columna *Marcas* las muestra como puntos, y la vista previa las nombra.
Se escriben en el PGN de la partida como una etiqueta legible (`[Marks "model novelty"]`), y las medallas de una base de
datos ChessBase importada se leen en ella.

Una **posición crítica** se marca en el Tablero: Alt+K en la posición (Ctrl+K, *Marcar esta posición como crítica*).
Se guarda en la partida como sus flechas, y la vista previa de la lista de partidas lista las posiciones críticas de la
partida elegida.

### Jugadores, comentaristas, fuentes y equipos
<!-- en: players-annotators-sources-and-teams b0ec75c4 -->

La pestaña **Jugadores** lista los jugadores de la base de datos con sus partidas, su puntuación, sus ratings y sus
años; ↑ ↓ eligen uno, Intro muestra sus partidas en la lista, **D** abre su dosier, **F** su ficha FIDE, **N** une otra
grafía de su nombre en *Nombres de los jugadores* (consulte [Nombres de los jugadores](#nombres-de-los-jugadores)).
**Comentaristas**, **Fuentes** y **Equipos** listan esos nombres con sus partidas: Intro muestra las partidas; dos
grafías de un mismo nombre se eligen con Ctrl+clic o Espacio, y luego **F** las fusiona: cada partida de la otra grafía
se reescribe con la conservada (*Conservar la otra grafía* las intercambia), y Ctrl+Z lo deshace.

### Temas de las partidas
<!-- en: themes-of-the-games 2a9eea9f -->

**Temas**, la séptima pestaña sobre la lista de una base de datos (Alt+7, o Ctrl+K *Temas de esta base de datos*),
clasifica sus partidas según lo que ocurre en ellas: dieciocho temas que RookStudio encuentra solo a partir de las
jugadas, sin motor, y un árbol propio de usted (consulte [Sus propios temas](#sus-propios-temas)).

La primera vez que la pestaña muestra una base de datos, sus partidas se examinan en segundo plano, en los núcleos que
deja libres la máquina, con su progreso, *Pausa* y *Cancelar*; los temas encontrados se muestran a medida que llegan.
Un núcleo examina unas 165.000 partidas por segundo: una base de datos de cinco millones de partidas tarda alrededor de
medio minuto. Lo encontrado se guarda junto a la base de datos, como su tabla de nombres, y va con sus copias, sus
copias de seguridad y sus versiones; no se escribe nada en las partidas. Las partidas que una importación añade a una
base de datos cuyos temas ya se buscaron se examinan cuando termina; las sustituidas o restauradas, la próxima vez que
la pestaña muestre la base de datos; y cuando una versión nueva de RookStudio cambia las reglas, se vuelven a examinar
todas las partidas. Una ejecución cancelada conserva lo encontrado (*12.000 de sus 48.000 partidas examinadas*,
*Examinar las demás*). Una base de datos en la que escribe otro programa tiene sus temas buscados solo para la sesión.

A la izquierda, los temas por grupo, cada uno con sus partidas, y luego *Sus temas*; ↑ ↓ eligen uno, y la regla de un
tema se muestra en el cursor. En el centro, el tema elegido: sus partidas y su proporción en la base de datos, y luego
cómo puntuó el bando que lo tuvo frente a la puntuación de las blancas en la base de datos (*El bando que lo tuvo: +512
=401 −397, 54,4 % (la base de datos: 52,8 % para las blancas). Con blancas 56,1 %, con negras 51,9 %.*), o, para un
tema de todo el tablero (enroques opuestos, un centro abierto, un final…), la puntuación de las blancas en sus
partidas. Luego:

- *Abrir estas partidas · Intro*: la lista solo con estas partidas;
- *Buscar con este tema · Ctrl+F*: el panel de búsqueda con su criterio *Tema* puesto en él, para añadir otros
  criterios;
- *Árbol de estas partidas*: la pestaña Árbol del Tablero sobre estas partidas, sus jugadas desde su posición por año y
  por rating (consulte [El árbol de un filtro, por año y por Elo](#el-árbol-de-un-filtro-por-año-y-por-elo)).

| Grupo | Tema | Se encuentra cuando |
|---|---|---|
| El ataque | Ataque al rey | Tres piezas o más de un bando, entre ellas su dama, atacan las casillas alrededor del otro rey (donde está y junto a él) durante tres jugadas seguidas, entre las jugadas 9 y 40 |
| | Enroques opuestos | Las blancas se enrocaron en un flanco y las negras en el otro, con las damas aún en el tablero |
| Material entregado | Sacrificio ganador | Una captura o un jaque de un bando que va como mucho un peón por detrás, tras lo cual se queda dos peones o más por detrás durante las dos respuestas siguientes del rival (una pieza menor cuenta 3, una torre 5, una dama 9), seguida de un jaque propio en las dos jugadas siguientes, en una partida que ganó en menos de veinte jugadas |
| | Gambito | En sus diez primeras jugadas, un bando avanzó un peón que fue capturado enseguida, y cinco jugadas después seguía un peón o más por detrás |
| Los peones | Peón de dama aislado | Un peón en d4 (d5 para las negras) sin peón c ni e de su bando, sin peón d en el otro bando pero con un peón c o e, mantenido ocho jugadas seguidas entre las jugadas 12 y 30 |
| | Carlsbad | d4 frente a d5, el bando sin su peón c (con su peón e en su casilla inicial o avanzado una casilla) frente al bando sin su peón e (con su peón c en su casilla inicial o avanzado una casilla), durante cinco jugadas seguidas |
| | Cerrojo Maroczy | Peones en c4 y e4 sin peón d, frente a un peón d en d6 o d7, sin peón c y sin peón e más allá de e5, durante cinco jugadas seguidas |
| | Erizo | Peones en a6, b6, d6 y e6 (a3, b3, d3 y e3 para las blancas) sin peón c, frente a peones en c4 y e4 y sin peón d, durante cinco jugadas seguidas |
| | Ataque de minorías | Tras una estructura Carlsbad, el bando sin peón c lleva su peón b a b5 (b4 para las negras) mientras d4 sigue frente a d5 y el peón c del otro está en su casilla inicial o avanzado una casilla |
| Las piezas | Pareja de alfiles | Un bando conserva sus dos alfiles frente a un rival que no los tiene ambos, durante diez jugadas seguidas desde la jugada 11 |
| | Alfiles de distinto color | Cada bando tiene un alfil, en casillas de distinto color, durante cinco jugadas seguidas |
| | Fianchetto | Un alfil en la segunda casilla de su caballo (g2, b2, g7 o b7) detrás del peón de caballo avanzado una casilla, durante cinco jugadas seguidas |
| El centro | Centro abierto | Ningún peón en las columnas d y e, durante ocho jugadas seguidas entre las jugadas 9 y 40 |
| | Centro cerrado | Los peones d y e de las blancas bloqueados cada uno por un peón negro justo delante, durante ocho jugadas seguidas entre las jugadas 9 y 40 |
| Sin damas | Medio juego sin damas | Ninguna dama en el tablero desde antes de la jugada 26, cada bando con dos torres y una pieza menor o equivalente (13 en piezas), el material igualado a un peón, durante cinco jugadas seguidas |
| Los finales | Final de torres | Solo reyes, torres y peones, al menos una torre cada uno, durante dos jugadas seguidas o al final de la partida |
| | Final de piezas menores | Solo reyes, alfiles, caballos y peones, al menos una pieza menor cada uno, durante dos jugadas seguidas o al final de la partida |
| | Final de peones | Solo reyes y peones, durante dos jugadas seguidas o al final de la partida |

Las reglas piden que un tema dure, para que un error grave de una partida rápida no se lea como un plan: en un mes de
partidas de Lichess (CC0, sobre todo blitz), el ataque al rey se encontró en alrededor del 3 % de ellas, un sacrificio
ganador en el 6 %, un fianchetto en el 30 %. El ataque al rey, un sacrificio, un gambito, las formaciones de peones, la
pareja de alfiles y un fianchetto pertenecen al bando que los tuvo, y una partida puede tenerlos para ambos bandos; los
demás temas son de todo el tablero.

En otros sitios: la columna *Temas* de la lista (*Columnas…*) da los tres primeros temas de cada partida, primero los
encontrados y luego los suyos, y la vista previa de la partida elegida una línea *Temas:*. La pestaña **Cabeceras** de
la búsqueda tiene un criterio *Tema*: *Cualquiera*, un tema encontrado o uno suyo; para un tema de un bando, *en
cualquier caso*, *ganó el bando que lo tuvo* o *perdió el bando que lo tuvo*. Una búsqueda guardada lo conserva
(consulte [Buscar](#buscar)). El dosier de un jugador puntúa sus partidas por tema (consulte [El estilo de un
jugador](#el-estilo-de-un-jugador)).

### Sus propios temas
<!-- en: your-own-themes f107eada -->

Sus propios temas son un árbol guardado en la base de datos, con sus copias, sus copias de seguridad y sus versiones:
un tema es una carpeta de partidas, una partida puede estar en varios, y un tema puede contener otros.

**Ctrl+T** archiva partidas en uno de ellos: en la lista de partidas, las partidas elegidas, si no la que está bajo el
cursor (Ctrl+K *Archivar en un tema… · Ctrl+T*); en la página Tablero, la partida mostrada, cuando viene de una base de
datos suya (*Archivar esta partida en un tema… · Ctrl+T*). Un cuadro en el centro de la ventana pregunta en cuál:
escriba unas letras de uno de los suyos, o el nombre de uno nuevo (*Intro: un tema nuevo «Planes de la Najdorf»*); ↑ ↓
eligen, Intro las archiva, Esc sale. La página dice entonces cuántas fueron adónde, y Ctrl+Z (o *Deshacer · Ctrl+Z*)
las vuelve a sacar.

En la pestaña Temas, bajo *Sus temas*:

- **N** (o *+ Nuevo tema… (N)*) crea uno: su nombre, y luego Intro;
- **F2** (o *Renombrar · F2*) renombra el tema elegido;
- arrastrar un tema sobre otro lo mete dentro de él, y sobre *Sus temas* lo devuelve al nivel superior; *Un tema
  dentro* crea uno nuevo allí;
- **Supr** (o *Quitar · Supr*) muestra primero lo que se va (*¿Quitar «Planes de la Najdorf» y los 2 temas que
  contiene?*): Intro lo quita, Esc lo conserva; sus partidas se quedan en la base de datos, y Ctrl+Z restaura el tema;
- *Seguir una búsqueda guardada…* hace que sus partidas sean las que encuentra una búsqueda guardada en el panel de
  búsqueda (consulte [Buscar](#buscar)), buscadas de nuevo en cada importación, además de las archivadas a mano;
  *regla* se muestra junto a su número, y *Dejar de seguirla* lo termina. Los criterios de la búsqueda se copian en la
  base de datos, para que el tema vaya con ella.

El número de un tema es el de sus propias partidas, no el de los temas que contiene. *Abrir estas partidas*, *Buscar
con este tema* y *Árbol de estas partidas* funcionan como para los temas encontrados, y la puntuación del bando es la
de las blancas en sus partidas. Sus temas no son marcas: las marcas (mejor partida, novedad…) siguen siendo lo que son,
una columna y un criterio (consulte [Marcas y posiciones críticas](#marcas-y-posiciones-críticas)). Un torneo o un
archivo PGN leído sin copia, y una base de datos en la que escribe otro programa, no admiten temas suyos: sus temas se
quedan como están.

### Cabeceras de muchas partidas
<!-- en: headers-of-many-games b4a371d6 -->

**E** abre las cabeceras de las partidas elegidas (o de un torneo, desde la pestaña **Torneos**): cada campo se conserva
como está, se pone a un valor o se borra, y los ratings se pueden tomar de la tabla de jugadores (un rating de los doce
meses en torno a la partida) o borrar. Antes de que cambie nada, las 300 primeras partidas muestran en qué se
convertiría cada una; *Aplicar* las escribe en segundo plano, y Ctrl+Z lo deshace. Más de 1.000 partidas: antes se
guarda una versión de la base de datos (consulte [Copias de seguridad y versiones](#copias-de-seguridad-y-versiones)).

### El informe sobre una base de datos
<!-- en: the-report-on-a-database 5db2774c -->

*Informe*, bajo una base de datos o junto al filtro rápido de la lista (*Informe sobre este filtro*), muestra una página
en lugar de la lista: sus partidas por año, los resultados con sus porcentajes, el rating medio y su intervalo, la
longitud media, las aperturas más jugadas (su código ECO con su nombre), los jugadores y los eventos con más partidas.
Un clic en una apertura filtra la lista por su código ECO; un jugador o un evento abre la pestaña **Jugadores** o
**Torneos**. Debajo, *La calidad de las jugadas* de sus diez jugadores más presentes, a partir de sus partidas
analizadas, y el resto se analiza con su clic (consulte [La calidad de las jugadas](#la-calidad-de-las-jugadas); Ctrl+K
*Analizar las partidas de los jugadores de este informe*). *Exportar como PDF…* y *Página HTML…* lo convierten en un archivo (consulte [Exportar e
imprimir](#exportar-e-imprimir)); Esc vuelve atrás. Ctrl+K tiene *Informe sobre esta base de datos* y, con un filtro
escrito, *Informe sobre este filtro*.

### Fichas FIDE
<!-- en: fide-cards cdb94a31 -->

La **ficha FIDE** de un jugador (título, federación, año de nacimiento, id FIDE, ratings estándar, rápido y blitz) se
pide a Lichess, que mantiene la lista de la FIDE, sin cuenta y solo cuando lo pide: *Ficha FIDE de …*, en el menú del
clic derecho sobre un nombre de la lista de partidas o en la vista previa de la partida. Una partida que da el id FIDE
del jugador (*WhiteFideId*, como hacen las retransmisiones de Lichess) envía ese id; si no, se envía el nombre y, cuando
varios jugadores de la lista de la FIDE se llaman así, usted elige cuál es. La ficha se guarda en su perfil para ese
nombre: se muestra entonces bajo el ratón sobre el nombre, y en la vista previa. *En lichess.org* abre allí la página del
jugador, *Dosier de …* su dosier (consulte [El dosier de un jugador](#el-dosier-de-un-jugador)). Un jugador
identificado con la lista de rating de la FIDE en la tabla de nombres de la base de datos muestra en su lugar la ficha
de la lista, sin preguntar a Lichess. La ficha también ofrece la foto del jugador y su rating mes a mes, cada uno pedido
a Lichess cuando usted lo pide (consulte [La foto y el historial FIDE de un
jugador](#la-foto-y-el-historial-fide-de-un-jugador)).

### La foto y el historial FIDE de un jugador
<!-- en: a-players-photo-and-fide-history cad50461 -->

Una ficha FIDE (el clic derecho sobre un nombre, la vista previa de la partida, **F** en la pestaña Jugadores, Ctrl+K
*La ficha FIDE de …* en un dosier, Intro en la lista de la FIDE) tiene dos cosas más, cada una pedida a Lichess solo
cuando usted lo pide, sin cuenta, y nunca durante una partida suya en Lichess (consulte [Juego limpio](#juego-limpio)).

**La foto**: junto a las líneas de la ficha, *Mostrar la foto · Lichess, ~5 KB*. Un clic pide a Lichess la foto que
nombra su ficha FIDE: una petición, o dos para una ficha que vino de la lista de la FIDE o que guardó una versión
anterior (primero la ficha de Lichess, para la dirección de la foto, y luego la foto). Es una pequeña imagen WebP, de
unos 5 KB, guardada en su perfil junto a las fichas con su crédito debajo (*Foto: …*), y nunca se envía a ningún sitio.
*Sin foto en Lichess* cuando no hay ninguna. **Fotos de los jugadores**, en la propia ficha: *a petición* (el clic de
arriba), *siempre* (cada ficha mostrada pide por sí sola su foto a Lichess, una petición por jugador, nunca durante una
partida en Lichess) o *nunca* (no se muestra ni se pide ninguna foto; las guardadas se quedan en su perfil).

**Su rating FIDE, mes a mes**: una curva de su rating estándar (en el color de acento), rápido y blitz (más claros), con
los años debajo y los ratings de un mes bajo el ratón. *Pedir a Lichess · Intro* pide una vez a Lichess los meses que
guarda (una petición con el id FIDE); hasta entonces la curva tiene los meses de las listas FIDE de su perfil. Se
guarda, y se completa con cada lista FIDE que descargue después, sin que el mes de una lista sustituya nunca a uno que
dio Lichess (*De Lichess, pedido el …; completado con las listas FIDE que usted descargue*). Un mes del calendario de la
FIDE sin rating es un hueco en la curva, no una pendiente. Cuando Lichess no responde, la ficha lo dice con
*Reintentar*; *Lichess pide esperar un minuto* significa exactamente eso.

Lo que sale de la máquina: el id FIDE, o la dirección de la foto en el servidor de imágenes de Lichess, cuando usted
hace clic (o, con *siempre*, cuando se muestra una ficha); nada más, y nada sobre usted.

### El dosier de un jugador
<!-- en: a-players-dossier 479f9e23 -->

El **dosier** de un jugador reúne lo que sus bases de datos saben de él. Se abre desde su nombre: *Dosier de …* en el
menú del clic derecho sobre un nombre de la lista de partidas, en la vista previa de una partida o en una ficha FIDE;
Ctrl+K, *Dosier: Duval*; *Preparar una partida contra* de la página Lichess (consulte [Preparar una
partida](#preparar-una-partida)). Se muestra en lugar de la página, y Esc vuelve atrás. Se rehace cada vez que se abre, a
partir de sus bases de datos tal como están, en segundo plano y con prioridad baja, con su progreso y *Cancelar* (unos
segundos como mucho, incluso para un jugador con miles de partidas entre millones); no se guarda nada de él salvo la
muestra con la que se compara su estilo y los análisis de sus partidas, que vuelven a servir.

Sus partidas se encuentran a través de la tabla de nombres de cada base de datos (consulte [Nombres de los
jugadores](#nombres-de-los-jugadores)): todas las grafías de un jugador juntas, en todas sus bases de datos salvo las de
las partidas de una cuenta de Lichess o de chess.com (*Lichess · nombre*, *chess.com · nombre*: son las fuentes en
línea). Un jugador identificado con la lista de rating de la FIDE se distingue de sus homónimos por el id FIDE que dan
las partidas, y se dejan fuera las partidas jugadas antes de que pudiera jugar. Cuando la lista de la FIDE tiene varios
jugadores con ese nombre, el dosier pregunta cuál es, y propone primero aquel cuyo rating encaja con sus partidas: ↑ ↓
eligen, Intro guarda la elección en las tablas de nombres, y el dosier toma entonces solo las partidas de ese jugador
(Ctrl+Z lo deshace; *Ahora no* muestra todas las partidas con ese nombre).

Arriba: el título del jugador, su federación, su año de nacimiento y sus ratings FIDE cuando está identificado en la
lista, y con qué está hecho: sus bases de datos, con sus partidas y sus años, y Lichess y chess.com cuando están
marcados. *Sus partidas en la lista* las muestra en la página Bases de datos; *Imprimir…* convierte el dosier en un PDF
de unas pocas páginas, y *Página HTML* en una página propia cuyas líneas se reproducen en un tablero (consulte [Exportar
e imprimir](#exportar-e-imprimir)). Luego sus pestañas, de Alt+1 a Alt+6 (Ctrl+Av Pág y Ctrl+Re Pág pasan de una a
otra):

- **Vista general**: sus primeras jugadas con blancas y su puntuación, sus respuestas con negras a las primeras jugadas
  que más encuentra, su rating a lo largo de los años, sus resultados contra jugadores más fuertes y más débiles, sus
  estructuras de peones, y las partidas de usted contra este jugador (sus nombres son los de *Ajustes › Sus nombres*);
  luego sus últimas partidas. Un clic abre una en la página Tablero con el dosier como su lista: Ctrl+← y Ctrl+→
  recorren sus partidas, y *Volver al dosier* regresa. Debajo, los lugares donde jugó, en un mapa (consulte [Los lugares
  de juego](#los-lugares-de-juego));
- **Aperturas**: sus líneas con blancas y con negras, por código ECO, cada una con sus partidas, sus victorias, tablas y
  derrotas, su puntuación y el último año en que la jugó. Un clic abre la línea en la página Tablero, con su pestaña
  Árbol solo sobre sus partidas, desde su lado (*Duval, Anne con blancas*). Debajo, los huecos de sus repertorios contra
  este jugador: las líneas que juega tres veces o más que sus repertorios dejan sin respuesta, las más frecuentes
  primero;
- **Rating y estructuras**: su rating año a año, la media del Elo que dan sus partidas clásicas cada año (sin curva por
  debajo de tres años), el más alto y lo que dice la lista de la FIDE; sus estructuras de peones en la jugada 20, tal
  como las nombran los hechos del asistente (ninguna por debajo de cinco partidas), con un clic que muestra esas
  partidas en la lista y la búsqueda Estructura partiendo de sus peones; y cuando revisó partidas suyas (Alt+G), su
  precisión en cada fase y dónde caen sus errores claros;
- **Su estilo**: sus cifras frente a la media de las partidas de las bases de datos, en seis tarjetas, y luego su
  puntuación según la fuerza de los rivales, sus rivales y sus eventos (consulte [El estilo de un
  jugador](#el-estilo-de-un-jugador));
- **Sus jugadas**: su precisión, su pérdida y su acuerdo sobre sus partidas analizadas, dónde caen sus errores y lo que
  le costaron, y *Juega como* (consulte [La calidad de las jugadas](#la-calidad-de-las-jugadas) y [Juega
  como](#juega-como));
- **En línea**, con Lichess, chess.com o ambos marcados: sus líneas con blancas y con negras en esas partidas, un clic
  abre una como arriba; lo que juega sobre el tablero y en cada sitio, uno junto a otro, con su nivel allí; las partidas
  en línea de usted contra este jugador; y los huecos de los repertorios de usted en todas esas partidas. *Ritmos de
  juego* quita un ritmo, o lo vuelve a poner: cada sitio los cuenta a su manera (5 minutos y 5 segundos por jugada son
  blitz en chess.com, rápida en Lichess). Es la única pestaña de un jugador sin partidas en sus bases de datos.

Lo que muestra partidas del dosier en la lista (*Sus partidas en la lista*, una estructura, una fila de su estilo, un
país) pone *Dosier* en lugar de *Bases de datos* encima de la lista: ese botón, o Esc, vuelve al dosier.

*+ Lichess…* vincula su cuenta de Lichess con él, con el vínculo guardado en las tablas de nombres, y marca la fuente:
sus partidas del último año llegan como para una partida preparada contra él; un clic en el botón de la fuente la quita,
o la vuelve a poner. *+ chess.com…* hace lo mismo con su cuenta de chess.com y sus últimos doce meses. Un nombre que
solo se encuentra en las partidas de una cuenta, por ejemplo un rival de usted en chess.com, se toma por una cuenta de
ese sitio: el dosier se hace con las partidas que usted tiene, y *Sus últimos meses…* pide las demás al sitio. Por
debajo de veinte partidas, el dosier dice que da indicios más que tendencias. De un jugador sin ninguna partida en sus
bases de datos se dice así, con *Desde una fuente…*, *+ Lichess…* y *+ chess.com…* para traer algunas. Nada sale de la
máquina, salvo, una vez que usted marca un sitio, lo que envía la [preparación de una partida](#preparar-una-partida).
Sin conexión, las fuentes muestran las partidas que usted tiene. Mientras juega contra este jugador en Lichess, o por
correspondencia en chess.com, el dosier no muestra nada de él.

### El estilo de un jugador
<!-- en: a-players-style b6f18f34 -->

**Su estilo**, la cuarta pestaña del dosier (Alt+4, o Ctrl+K *El estilo de Duval*), da estadísticas de las partidas de
un jugador, sin motor, cada una junto a la media de las partidas de las bases de datos del dosier: en azul lo que se
aparta de ella más de lo que explicaría el azar, en gris lo que queda dentro. Se calcula en segundo plano una vez hecho
el dosier, con su progreso y *Cancelar*. Sus tarjetas:

- **Resultados y duración**: sus partidas decisivas, sus tablas en menos de 25 jugadas, la duración media de sus
  partidas, y sus victorias que llegaron a un final (seis piezas o menos aparte de los reyes y los peones, como dividen
  una partida las revisiones);
- **El riesgo**: sus sacrificios cada 10 partidas, tal como los encuentra la columna *Impacto* sin motor (material
  entregado, dos peones o más por detrás tras la respuesta y todavía tras la siguiente, consulte [Sacrificios y
  combinaciones](#sacrificios-y-combinaciones)); sus gambitos con blancas y los enroques opuestos, según las reglas de la
  pestaña Temas (consulte [Temas de las partidas](#temas-de-las-partidas)); sus derrotas en menos de 30 jugadas;
- **Los cambios y el rey**: las dos damas fuera del tablero antes de la jugada 25, su primer enroque corto o largo, su rey en
  el centro en la jugada 20 (sin enrocar, en la columna d o e);
- **Los finales**: con qué frecuencia llega a uno, su puntuación en ellos, y sus finales de torres, de piezas menores y
  de peones;
- **Su repertorio**: las aperturas (códigos ECO, tal como el dosier las nombra por sus posiciones) a las que llega el
  80 % de sus últimas 100 partidas con cada color, frente a jugadores de las mismas bases de datos con tantas partidas;
  la jugada en la que sus partidas salen de las partidas conocidas, de media: la primera tras la cual menos de otras
  cinco partidas de su base de datos llegan a la posición (su árbol de aperturas, contando sus otras partidas propias);
  las aperturas con nombre que jugó con un color por primera vez en los últimos doce meses (no se comparan);
- **Por tema**: su puntuación en las partidas de un tema de la pestaña Temas (*Enroques opuestos*, o *Peón de dama
  aislado, suyo* cuando lo tuvo), primero los temas cuya puntuación se aparta de la de sus otras partidas, luego los más
  frecuentes, cinco como mucho.

Debajo, **Según la fuerza del rival**: su puntuación contra rivales con 200 puntos o más por debajo, de 100 a 199 por
debajo, a menos de 100, de 100 a 199 por encima y 200 o más por encima, frente a la puntuación que la tabla de la FIDE
espera para la diferencia de rating de cada partida (B.02 8.1.2, sin su tope de 400 puntos), con un veredicto contra
rivales más fuertes y contra más débiles: *por encima de la puntuación esperada*, *según lo esperado*, *por debajo de la
puntuación esperada* o *demasiado pocas partidas para decirlo*. Las franjas siguen los ratings de cada partida en lugar
de unos fijos: se leen igual para un jugador de club y para un gran maestro, y no mezclan los años en que un jugador
era más débil con aquellos en que era más fuerte. Luego **Sus rivales y eventos**: los que más ha encontrado, sus
eventos, con las ediciones de un evento juntas (*Autumn Open · 6 veces · 54 partidas*).

Cada fila abre sus partidas en la lista de su base de datos (un menú pregunta cuál cuando están en varias), y Esc en esa
lista vuelve al dosier.

**La media** es la de una muestra de las partidas con reloj de las bases de datos: 5.000 de cada ritmo como mucho, de 3
millones de partidas examinadas como mucho, en un orden propio, el mismo en cada ejecución; se dejan fuera las partidas
del propio jugador, las partidas por correspondencia, las partidas desde una posición preparada y las partidas sin
jugadas. Se pondera según los ritmos y los colores de las partidas del jugador: una partida suya de blitz se compara
con partidas de blitz, sus cifras con blancas con las de las blancas. La muestra se hace una vez y se guarda para los
próximos dosieres de las mismas bases de datos; nada sale de la máquina.

**Azul o gris**: una cifra está en azul cuando su diferencia con la media es mayor que su margen al 95 %: un test de
proporciones para una proporción, un intervalo t para una media, ambos contando la incertidumbre propia de la muestra;
la amplitud del repertorio frente a un intervalo de predicción t de 10 a 60 jugadores de las mismas bases de datos. Por
debajo de 30 partidas con reloj no se compara nada: sus cifras se muestran solas. Sobre muchas partidas, una diferencia
pequeña se vuelve azul: el azul dice que una diferencia no es fruto del azar, no que sea grande.

**Una puntuación se compara con la suya propia**: las filas que son una puntuación (*Su puntuación en ellos*, *Por
tema*) se comparan con su puntuación en sus otras partidas a los mismos ritmos y colores (*69 %*, *otras partidas
78 %*), no con la media de las bases de datos, por encima de la cual está en todo un jugador fuerte. El test es un
intervalo t de la diferencia al 95 %, cada grupo con su propia dispersión, unas tablas contando medio punto, a partir de
30 partidas en cada grupo; la descripción emergente de la fila lo dice, con la media de las bases de datos a título
informativo. La puntuación de un sacrificio ganador se sigue comparando con la de las bases de datos: su regla la hace
del 100 %.

Mientras juega contra este jugador en Lichess, la pestaña no muestra nada de él, como el resto del dosier (consulte
[Juego limpio](#juego-limpio)).

### La calidad de las jugadas
<!-- en: the-quality-of-the-moves f82440ac -->

**Sus jugadas** resume las partidas analizadas de muchos jugadores: su precisión, su pérdida media, con qué frecuencia
jugaron la jugada del análisis, sus errores graves. Está en tres lugares del espacio Ajedrez:

- la tabla cruzada de un torneo: *Sus jugadas*, el selector junto a *Tabla cruzada* (Alt+2); la quinta pestaña de un
  torneo por equipos (Alt+5), la tercera de una eliminatoria (Alt+3);
- el informe sobre una base de datos o un filtro: su sección *La calidad de las jugadas*, para sus diez jugadores más
  presentes (consulte [El informe sobre una base de datos](#el-informe-sobre-una-base-de-datos));
- el dosier de un jugador: su quinta pestaña (Alt+5, o Ctrl+K *Sus jugadas: Duval*), con dónde caen sus errores y lo
  que le costaron.

Una línea por jugador, y ↑ ↓ eligen una: *Analizadas* (*7 de 9*, sus partidas de aquí con un análisis); *Precisión*, la
fórmula de Lichess tal como la da la revisión de una partida, la media de las de sus partidas; *Pérdida*, la pérdida
media por jugada en centésimas de peón; *Acuerdo*, la proporción de sus jugadas que son la primera elección del
análisis, sobre las jugadas para las que el análisis de un motor da una mejor jugada (las propias evaluaciones de una
partida no dan ninguna); *?? /100*, sus errores graves cada 100 jugadas (una jugada que pierde 30 puntos de
posibilidades de victoria, según la juzga la revisión, consulte [Analizar una partida
entera](#analizar-una-partida-entera)); y *Juega como* (consulte [Juega como](#juega-como)). Un clic en un nombre, o
**D** en la línea elegida, abre su dosier.

**Lo ya analizado sirve primero**: las revisiones guardadas en su perfil (las del Tablero, las de las colas, las de este
análisis: un solo almacén, para que una partida analizada aquí se abra revisada en el Tablero); luego las propias
evaluaciones de una partida (`[%eval]`: el análisis de Lichess, el de una retransmisión) cuando puntúan al menos 9 de
cada 10 de sus jugadas, contadas aparte (*11 a partir de sus propias evaluaciones*). Una partida con evaluaciones solo
en algunas jugadas la analiza el motor, dejando aparte las suyas. Las partidas que alguien pidió analizar a Lichess
suelen ser sus peores: medido en partidas de Lichess, de 0,7 a 3,8 puntos de precisión por debajo de las demás de los
mismos jugadores. Una cifra leída solo de ellas no favorecería a nadie. Se dejan fuera: las partidas en juego, sin
jugadas, de una variante o de Chess960; una partida que está en dos bases de datos cuenta una vez.

**El resto se analiza aquí**, con su clic: *Analizar las 42 partidas que no lo están · Gaia 4.5.1, 0,3 s por jugada, 8
núcleos · unos 12 min*, y luego *Empezar · Intro*. *Cambiar el motor o el tiempo…* elige el motor (al principio, el
motor de análisis del Tablero) y el tiempo por jugada: *0,3 s*, *1,3 s* o *5 s*, con las pasadas de la revisión hasta
320.000, 1.280.000 o 5.120.000 nodos por posición, un núcleo cada una (el tiempo indicado es el de un núcleo de mil
nodos por milisegundo). Se ejecuta en segundo plano, en los núcleos que dejan libres los torneos, como las colas, unas
pocas partidas a la vez, con *Pausa* y *Cancelar*: primero la lectura de Maia-3 para *Juega como*, la parte más barata,
y luego la del motor. Espera mientras usted juega una partida en Lichess, y mientras funciona el análisis del Tablero.
Las tablas se llenan a medida que llegan las partidas; cada análisis se queda, uno por partida, como una revisión, y lo
hecho se conserva tras *Cancelar*. Un solo análisis sirve para los tres lugares: las partidas de otro lugar se unen al
que está en curso (*Añadirle sus 12 partidas*). Ctrl+K también lo inicia: *Analizar las partidas de este torneo*, *de
este filtro*, *de los jugadores de este informe*.

**Dónde caen sus errores**, en el dosier, la precisión de sus jugadas en cada caso, con sus jugadas y sus partidas en el
cursor:

- *Por fase*: apertura, medio juego, final, como divide una partida la revisión;
- *Según la posición*: aguda (solo aguanta una jugada, o la evaluación oscila de una profundidad a la siguiente) o
  tranquila, medido solo donde la revisión del Tablero midió lo difícil que era la partida (consulte [Lo difícil que fue
  jugar la partida](#lo-difícil-que-fue-jugar-la-partida));
- *Contra*: jugadores más débiles o más fuertes, con 100 puntos de rating o más de diferencia en la partida;
- *Cuando tiene*: ventaja (+2,00 o más a su favor antes de su jugada), igualdad (de −0,50 a +0,50) o desventaja (−2,00
  o menos); las posiciones intermedias no están en ninguna.

**Lo que le costaron**: las partidas en las que tuvo +2,00 o más antes de una de sus jugadas y no ganó, y los puntos
perdidos así (½ por unas tablas, 1 por una derrota). *Verlas* las lista; un clic abre una en la jugada que más devolvió
de una posición ganadora, con las demás como lista del Tablero (Ctrl+← y Ctrl+→).

**Estadísticas, nunca una sospecha**: estas cifras no prueban nada sobre cómo se jugó una partida. El acuerdo con un
motor depende del motor, de su tiempo y del tipo de posiciones: el acuerdo de un jugador fuerte es alto en posiciones
tranquilas, donde las buenas jugadas son evidentes; ningún umbral separa el juego honesto de cualquier otra cosa; y unas
pocas partidas dicen poco (por debajo de 20, el dosier dice *indicios, no tendencias*). El acuerdo se muestra, nunca se
interpreta, y no se lee nada de una partida en línea en curso.

### Juega como
<!-- en: plays-like a54d0767 -->

**Juega como** estima el rating de un jugador a partir de sus jugadas: el rating al que Maia-3 (la red 5M, sea cual sea
la red que use la página Jugar) encuentra sus jugadas más probables, calibrado con partidas de Lichess de rating
conocido (la base de datos de Lichess, CC0, noviembre de 2026). Es una estimación, no una medida: siempre con su margen
al 95 %, su escala y sus partidas (*≈ 2280 ± 220, un rating de rápidas de Lichess, en 212 partidas*). No necesita ningún
análisis de motor.

Las partidas leídas: al menos 20 de una misma clase de ritmo; ajedrez estándar desde la posición inicial, 30 medias
jugadas o más; con el rating del rival conocido (Maia-3 lee una jugada con los ratings de ambos jugadores: una partida
sin él se cuenta, se indica y se deja fuera). El blitz (la base más 40 veces el incremento, de 179 a 478 s) da *un
rating de blitz de Lichess*; las partidas más lentas (desde 479 s, o sin ritmo de juego: sobre todo partidas sobre el
tablero) *un rating de rápidas de Lichess*; las partidas de bullet y por correspondencia no se estiman. Un jugador con
20 partidas de ambas clases obtiene las dos líneas.

**Su margen**: unos ± 390 en blitz; a un ritmo más lento, ± 250 con 20 partidas, bajando hasta ± 220 con 200 (los
jugadores de un mismo rating difieren todo eso, sea cual sea su número de partidas); una vez y media más ancho por
debajo de 1200. Más allá de los ratings medidos (de 600 a 2700 en blitz, de 700 a 2500 a un ritmo más lento) indica el
límite (*más de 2500*). **Sus límites**: medido en partidas en línea de jugadores que juegan mucho; las partidas sobre
el tablero, a un ritmo aún más lento, no se midieron; por encima de 2400 da unos 100 puntos de más, y se midieron pocos
jugadores fuertes a ritmos lentos.

**El 5M**: sin él, nada recurre a la precisión en su lugar. *Sus jugadas* del dosier ofrece su descarga allí mismo, la
de la página Jugar: 21 MB desde Hugging Face, con licencia AGPL-3.0, verificada al llegar, nunca descargada por sí sola
(consulte [Un rival de estilo humano](#un-rival-de-estilo-humano)). Lo que sale de la máquina: esa descarga, con su
clic; las partidas se leen en la máquina.

En una tabla cruzada, la columna aparece cuando un jugador tiene allí 20 partidas de una misma clase; si no, su dosier
(D) lo da sobre todas sus partidas. Cada bando de una partida cuesta unos 4,4 s de un núcleo (siete evaluaciones por
jugada), leído una vez y guardado junto al análisis de la partida, bajo el nombre de la red: otra red los vuelve a leer.

### Los lugares de juego
<!-- en: the-places-played 99ee55d8 -->

Dónde se jugaron las partidas de un jugador, o las de una base de datos, en un mapa dibujado por RookStudio:

- en el dosier de un jugador, una tarjeta de la *Vista general*: *Los lugares de juego*, sus países sombreados según
  sus partidas, con su lista al lado, los tres con más (*Francia 212 · Alemania 87 · España 40 · 9 países más*);
- en la pestaña *Torneos* de una base de datos, *Mapa · M* (o **M**) pone el mapa en lugar de la lista: sus partidas
  por país, con sus partidas y sus torneos; M otra vez devuelve la lista.

Ctrl+K tiene *Los lugares de juego* para ambos. Un país bajo el ratón dice sus partidas; un clic en él, en el mapa o en
la lista, muestra esas partidas en la lista de partidas (Esc vuelve al dosier cuando se llegó desde allí).

El país de una partida se lee de su `Site`: un código al final (*Paris FRA*, *London (ENG)*), primero las federaciones
de la FIDE, luego los códigos de país del mapa, si no el nombre de un país, en inglés o como lo escribe el propio país
(*España*, *Schweiz*); si no, de la etiqueta `EventCountry` de su evento. Inglaterra, Escocia y Gales cuentan como el
Reino Unido, FRG y GDR como Alemania; URS, TCH, YUG, SCG e INT no dan ninguno, porque esos países son hoy varios. Una
partida cuyo lugar no indica ningún país (en línea, o una ciudad sola) se cuenta aparte (*42 partidas sin país*).

El mapa es el de Natural Earth (dominio público), incluido con el programa: no se descarga ningún mosaico y no se pide
nada en línea. Los países demasiado pequeños para su escala son puntos en su capital.

### Torneos y tablas cruzadas
<!-- en: tournaments-and-crosstables 07feea90 -->

*Torneos*, junto a *Partidas* sobre la lista de una base de datos, muestra sus torneos: las partidas de un evento, su
lugar y su año (un torneo de diciembre a enero sigue siendo uno; el mismo evento en dos lugares, con jugadores propios,
hace dos). Las partidas en línea, que no comparten ningún evento con rondas indicadas, no están en ninguno: una base de
datos de ellas dice que no tiene torneos y ofrece *Partidas*. Cada torneo da su sistema, sus jugadores, sus rondas, el
Elo medio de sus jugadores y sus partidas, *286 de 288* en naranja cuando faltan partidas. La lista se ordena por Elo
medio; un clic en un encabezado la ordena de otra manera, y su filtro (Ctrl+L) acepta palabras del evento, del lugar o
del año. La lista de una base de datos grande se hace en segundo plano con su progreso (unos segundos para diez millones
de partidas), y se conserva hasta que la base de datos cambia. *Mapa · M* (o **M**) muestra las partidas de la base de
datos por país en lugar de la lista (consulte [Los lugares de juego](#los-lugares-de-juego)).

El sistema se deduce de las partidas: todos contra todos cuando cada uno jugó contra cada uno (a doble vuelta cuando
cada pareja se enfrentó dos veces), por equipos cuando sus partidas indican equipos que se enfrentan en encuentros
(consulte [Torneos por equipos](#torneos-por-equipos)), una eliminatoria cuando sus parejas juegan varias partidas en
una ronda (consulte [Eliminatorias](#eliminatorias)), suizo si no; *?* cuando no es seguro (una pareja se enfrentó más
veces de lo que permite su sistema, faltan partidas en un torneo tan pequeño como uno de todos contra todos). Un clic en
el sistema lo cambia, y se guarda para el torneo. Ctrl+K *Tabla cruzada de este torneo* abre la tabla cruzada del
torneo de la partida elegida en la lista, si no de la partida del Tablero.

Un clic en un torneo, o Intro, abre su **tabla cruzada** en lugar de la lista, y Esc vuelve atrás; Ctrl+K también abre
una (*Tabla cruzada: Autumn Open*). Sus jugadores son los de la tabla de nombres de la base de datos (consulte [Nombres
de los jugadores](#nombres-de-los-jugadores)): todas las grafías de un jugador juntas. Las partidas que llegaron dos
veces de dos fuentes (los mismos jugadores con los mismos colores, rondas que pueden ser una) se cuentan una vez, y la
ronda de cada partida se lee de su etiqueta Round (*9.2*: ronda 9, tablero 2).

- La tabla cruzada de un todos contra todos tiene una casilla por cada rival: 1, ½ o 0 (un resultado por ciclo a doble
  vuelta), + y − para una incomparecencia; luego los puntos, los desempates, las victorias, el rendimiento y la variación
  de rating.
- La de un suizo tiene los números iniciales, por rating, y luego una casilla por ronda: *4n½* son unas tablas contra el
  número 4, con negras; *descansa*, el único jugador sin emparejar en la ronda (los puntos de una victoria, la regla de la
  FIDE para un descanso asignado por el emparejamiento); *–*, una ronda sin partida. Se muestran los diez primeros, con
  sus partidas entre ellos en el color de acento; *Todos los jugadores* muestra a los demás.

Un clic en una partida la abre en la página Tablero, con las partidas del torneo como su lista (Ctrl+← y Ctrl+→,
*Volver a la tabla cruzada*); un clic en un nombre abre el dosier del jugador (consulte [El dosier de un
jugador](#el-dosier-de-un-jugador)). El rendimiento y la variación de rating dicen bajo el ratón cómo se contaron.
*Imprimir…* convierte la tabla cruzada en un PDF en páginas apaisadas, con todos los jugadores, y *Página HTML* en una
página propia (consulte [Exportar e imprimir](#exportar-e-imprimir)). *Sus jugadas*, junto a *Tabla cruzada* (Alt+1 y
Alt+2), muestra en su lugar la precisión, la pérdida y el acuerdo de los jugadores sobre las partidas del torneo
(consulte [La calidad de las jugadas](#la-calidad-de-las-jugadas)).

Sobre la tabla cruzada, una línea por cada fallo de los datos, con lo que lo arregla:

- **las partidas que faltan** (una pareja de un todos contra todos que no se enfrentó, dos jugadores de un suizo sin
  partida en una ronda) se cuentan como «?», y los puntos, los desempates y las variaciones de rating que las leen dicen
  «?». *Buscarlas en sus otras bases de datos* las encuentra con otras grafías, *Copiarla en este torneo* añade una, con
  su evento, su lugar y sus jugadores escritos como los del torneo (Ctrl+Z la vuelve a quitar); *Fijar los resultados a
  mano* da a cada una su resultado, como hace un clic en un «?», guardado con el torneo en su perfil, sin cambiar la base
  de datos;
- **un jugador con dos nombres**: dos nombres que pueden ser de un mismo jugador, nunca emparejados entre sí, con sus
  rondas separadas; *Unirlos* los une en la tabla de nombres (Ctrl+Z lo deshace);
- **las partidas que llegaron dos veces**: *Fusionarlas* conserva cada una como una sola partida, con sus campos más
  completos de cada fuente, como hacen los duplicados del mantenimiento (Ctrl+Z lo deshace); las que difieren en sus
  jugadas o sus resultados se muestran en cambio en la lista;
- **una incomparecencia**: un resultado decisivo sin jugadas (un PGN no tiene palabra para ello) cuenta en los puntos,
  no en el rendimiento ni en la variación de rating;
- **un sistema que no es seguro**: un clic lo elige.

Una retransmisión seguida también tiene su tabla cruzada: *Tabla cruzada*, junto a la clasificación en la columna del
mosaico, la muestra en lugar de los tableros (*El mosaico*, o Esc, los devuelve). Está hecha de las rondas que
RookStudio sigue y de las que guardó en la base de datos *Retransmisiones*: ● una partida en juego (un clic la sigue en
la página Tablero), · una partida por venir, los puntos, las partidas jugadas y la variación de rating hasta ahora. La
clasificación propia de Lichess se queda al lado, y no se pide nada más a Lichess para ella; una retransmisión por
equipos conserva la clasificación por equipos de Lichess, junto a las pestañas de un torneo por equipos o de una
eliminatoria cuando sus partidas forman uno.

### Torneos por equipos
<!-- en: team-events 040f9010 -->

Un torneo cuyas partidas indican los equipos de sus jugadores (`WhiteTeam` y `BlackTeam`) y forman encuentros, dos
equipos que se enfrentan en dos tableros o más en una ronda, sin que ninguno se enfrente a otro equipo en esa ronda, es
un **torneo por equipos**: la lista de torneos dice *por equipos*, y un clic en él, o Intro, abre su tabla cruzada en
lugar de la lista, y Esc vuelve atrás. Un abierto cuyas partidas indican los clubes de los jugadores no forma
encuentros y sigue siendo un suizo; un torneo por equipos mal leído se corrige con un clic en su sistema, como los demás
(consulte [Torneos y tablas cruzadas](#torneos-y-tablas-cruzadas)). Las grafías de los equipos se unen como las de los
jugadores.

El tablero de una partida es su etiqueta `Board`, si no se lee de su ronda (*5.2*: ronda 5, tablero 2), contado desde
el primer tablero del encuentro cuando los tableros siguen numerándose a lo largo de la ronda (*3.5* a *3.8* para un
segundo encuentro de cuatro tableros); una partida sin tablero toma el primero que queda libre. Un encuentro cuyos
resultados no se conocen todos solo está decidido cuando su ventaja es mayor que las partidas que faltan.

Su tabla cruzada tiene cuatro pestañas, de Alt+1 a Alt+4, y para un torneo de una base de datos una quinta, *Sus
jugadas* (Alt+5, consulte [La calidad de las jugadas](#la-calidad-de-las-jugadas)):

- **Equipos**: la clasificación, por puntos de encuentro (2 por encuentro ganado, 1 por empate, 0 por derrota; otros
  programas los llaman puntos de equipo), luego por puntos de tablero (los puntos de las partidas del equipo, también
  llamados puntos individuales), luego por el Sonneborn-Berger de los equipos (los puntos de encuentro de cada rival
  multiplicados por los puntos de tablero obtenidos contra él, la regla de la Olimpiada sin su corte); un empate que
  persiste comparte sus puestos, y *?* indica un encuentro aún sin decidir. El equipo elegido, con un clic o las
  flechas, muestra sus encuentros ronda a ronda y sus jugadores con sus partidas, sus puntos y su rendimiento; un clic
  en un encuentro lo abre en *Encuentros*;
- **Encuentros**: ronda a ronda, las partidas de cada encuentro tablero a tablero, el primer equipo (blancas en el
  primer tablero) a la izquierda, con un punto para el color de cada jugador; Intro o un clic abre la partida en la
  página Tablero, con las partidas del torneo como su lista;
- **Tableros**: los jugadores de cada tablero, el mejor rendimiento primero (el de la FIDE, sobre sus partidas contra
  rivales con rating);
- **Jugadores**: la tabla cruzada de los jugadores ronda a ronda (*4n½*: contra el número 4, con negras, tablas), con su
  equipo.

Un clic en el nombre de un jugador abre su dosier. Las partidas sin dos equipos se dejan fuera y se indican (*3
partidas sin equipo, fuera de la tabla cruzada*), y *Verlas* las muestra en la lista; se quedan en la tabla cruzada de
los jugadores. *Imprimir…* y *Página HTML* dan la clasificación, los encuentros tablero a tablero, los tableros y la
tabla cruzada de los jugadores (consulte [Exportar e imprimir](#exportar-e-imprimir)). Una retransmisión seguida cuyas
partidas forman un torneo por equipos muestra las mismas pestañas, con la clasificación por equipos de Lichess al lado.

### Eliminatorias
<!-- en: knockouts 71f1f5e7 -->

Un torneo cuyas parejas juegan varias partidas en una ronda es una **eliminatoria**: la lista de torneos dice
*eliminatoria*, y su tabla cruzada se abre en el sitio como las demás. Un match son las partidas de dos jugadores en una
ronda. Sus partes son sus ritmos de juego, uno más corto un desempate (*Partidas clásicas*, *Desempate rápido*,
*Desempate de blitz*), si no sus partidas principales y las de una subronda (*3.1.3* tras *3.1*), y luego un armagedón,
que se reconoce por la palabra *armageddon* en su evento o en su ronda, o por los relojes (el primer reloj de las
blancas por encima del de las negras en al menos 30 segundos y al menos una décima parte del tiempo de las blancas: las
partidas deben dar su `[%clk]`).

Quién se clasifica, en este orden: el jugador que va por delante en la primera parte que no está igualada; si no, las
negras de un armagedón en tablas; si no, el que juega una ronda posterior (*juega la ronda siguiente*). Un jugador cuyo
primer match llega después de la primera ronda *descansa* en las rondas anteriores, lo que también cubre un match cuyas
partidas no están en la base de datos (*Ninguna partida en esta ronda: un descanso, o sus partidas no están en la base
de datos.*); un match con resultados que faltan está *sin terminar*, y un match igualado sin más partidas, *igualado,
sin decidir*.

Su tabla cruzada tiene dos pestañas, Alt+1 y Alt+2, y para un torneo de una base de datos una tercera, *Sus jugadas*
(Alt+3, consulte [La calidad de las jugadas](#la-calidad-de-las-jugadas)):

- **Cuadro**: una columna por ronda (*Cuartos de final*, *Semifinales*, *Final* cuando los matches se reducen a la
  mitad en cada ronda, si no *Ronda 3*), una tarjeta por match con el marcador de cada parte, y el jugador clasificado
  en verde. ↑ ↓ eligen un match de la ronda, ← → van al match del que vienen sus jugadores o al que van, y un clic
  también elige uno. Bajo el cuadro, el match elegido: quién se clasifica y cómo, cada parte con su marcador y sus
  partidas (*partida 1*, *partida 2*…), y un clic abre una en la página Tablero; Intro abre su primera partida;
- **Jugadores**: la tabla cruzada de los jugadores ronda a ronda, con sus partidas de desempate.

Las partidas cuya ronda no dice nada se dejan fuera del cuadro y se indican, y *Verlas* las muestra. *Imprimir…* y
*Página HTML* dan sus rondas match a match. Una retransmisión seguida cuyas partidas forman una eliminatoria muestra las
mismas pestañas.

### Desempates, rendimiento y variación de rating
<!-- en: tie-breaks-performance-and-rating-change 18737372 -->

Los desempates ordenan a los jugadores empatados a puntos, uno tras otro: por defecto los de la FIDE, y la línea sobre
la tabla dice cuáles. El reglamento de desempates vigente de la FIDE (C.07, en vigor desde el 1 de marzo de 2026) no
recomienda ninguno para un sistema, así que RookStudio toma los de las propias competiciones de la FIDE: para un todos
contra todos, como el Torneo de Candidatos 2026, Sonneborn-Berger, las victorias, el encuentro directo; para un suizo,
como el Grand Swiss 2025, el rating medio de los rivales corte 1, Buchholz corte 1, Buchholz, el encuentro directo (sin
el rating medio cuando un jugador no tiene rating, como pide el C.07). Un clic en un desempate, en esa línea o en su
encabezado, lo pone primero, lo mueve, lo reemplaza o lo quita; *+* añade uno; *Los de la FIDE* vuelve a poner los
suyos. El orden se guarda para el torneo.

Son los de la FIDE: encuentro directo, victorias (cuentan las incomparecencias y los descansos que valen una victoria),
partidas ganadas, partidas con negras, victorias con negras, puntuación progresiva, Buchholz, Buchholz corte 1, Buchholz
mediano, Sonneborn-Berger, Koya, el rating medio de los rivales (también corte 1) y el rendimiento. En un suizo, una
ronda sin partida cuenta en el Buchholz y el Sonneborn-Berger como dice la FIDE (C.07, artículo 16): como contra un rival
con la misma puntuación que el jugador, como mucho unas tablas por ronda (como mucho la puntuación del rival previsto en
una incomparecencia), y las rondas de un jugador tras retirarse cuentan como tablas para sus rivales.

El **rendimiento** es el de la FIDE: el rating medio de los rivales con rating enfrentados sobre el tablero, más la
diferencia que la tabla de la FIDE da a la puntuación obtenida en esas partidas (redondeado a la centésima). La
**variación de rating** es la fórmula de la FIDE: por cada partida jugada sobre el tablero contra un rival con rating, la
puntuación menos la puntuación esperada según la tabla de la FIDE (con una diferencia contada como 400 como máximo, por
debajo de 2650), multiplicada por K. K es la propia del jugador según la lista de rating de la FIDE cuando está
identificado en ella en la tabla de nombres y la lista es del año del torneo o del siguiente (consulte [La lista de
rating de la FIDE](#la-lista-de-rating-de-la-fide)); si no, la dan las reglas de la FIDE: 40 hasta el final del año de
su 18.º cumpleaños mientras esté por debajo de 2300, 10 a partir de 2400, 20 en los demás casos, menor cuando se
superarían 700 sobre todas sus partidas. Un torneo de rápidas o de blitz sigue las reglas de rápidas y blitz de la FIDE.
Una incomparecencia solo cuenta en los puntos.

### Buscar
<!-- en: searching 1c0d083e -->

*Buscar* (Ctrl+F) abre el panel de búsqueda junto a la lista, en siete pestañas (Ctrl+Av Pág y Ctrl+Re Pág pasan de
una a otra); la lista sigue cada criterio a medida que se escribe:

- **Cabeceras**: un jugador y su color, el rival, el evento, los años, los códigos ECO, el Elo mínimo de ambos
  jugadores, el resultado, la variante (ajedrez estándar, Chess960 o una de las variantes de Lichess, consulte
  [Variantes del ajedrez](#variantes-del-ajedrez)); las palabras de los comentarios (*todas las palabras* o *una de
  ellas*, *Palabras completas* o no, sin contar acentos ni mayúsculas), las partidas *Con* comentarios, variantes o un
  símbolo elegido en la lista, el comentarista y la ronda, el mínimo y el máximo de jugadas, el *Elo medio* mínimo de
  los dos jugadores, *Sorpresas* (ganó el jugador de menor Elo, con al menos tantos puntos menos, 200 al principio), y
  el material *Al final* (un final de torres, de damas, de piezas menores o de peones, alfiles de distinto color); el
  *Tema* de las partidas, encontrado por el programa o suyo, con cómo le fue al bando que lo tuvo (consulte [Temas de
  las partidas](#temas-de-las-partidas)); *Solo partidas dañadas*;
- **Posición**: la posición de la página Tablero, o una preparada (*Colocar las piezas…*): sus partidas se encuentran en
  segundo plano, y las que no pueden llegar a ella (por sus peones, su material) se descartan sin reproducirlas; *Entre
  las jugadas* y *También en las variantes* (las escritas en las partidas comentadas; una partida encontrada en ellas
  se abre en la jugada de la que sale su variante), como para las piezas de un patrón;
- **Material**: uno predefinido (finales de torres, sin damas, la pareja de alfiles contra alfil y caballo, una dama
  contra dos torres) o las piezas de cada bando contadas (`2`, o `0-2`), durante un número mínimo de medias jugadas;
- **Patrón**: piezas colocadas en el tablero con el ratón (un clic pone la pieza elegida, otro clic la quita; Mayús y un
  clic, una casilla vacía; las demás casillas, cualquier cosa), *Las blancas solo tienen estos peones*, tres ejemplos, y
  condiciones más allá de ellos: qué ataca, defiende o clava qué, una línea de jugadas (consulte
  [Patrones](#patrones));
- **Maniobra**: el recorrido de una pieza, como un caballo que va por b1, d2, f1, g3 (consulte
  [Maniobras](#maniobras));
- **Estructura**: los peones de la página Tablero, exactamente o a uno o dos peones (consulte [Estructuras de
  peones](#estructuras-de-peones));
- **Carácter**: los peones y los alfiles de una posición, en un momento de la partida (consulte [El carácter de los
  peones y los alfiles](#el-carácter-de-los-peones-y-los-alfiles)).

Cada búsqueda da sus partidas y su tiempo; *Añadir al filtro* y *Quitar del filtro* las combinan, *Ver en la lista*
(Intro) muestra el resultado, *Borrar todo* vuelve a empezar. Las búsquedas fijadas se suman: un patrón, y un material,
y cabeceras. Una búsqueda que reproduce las partidas (un patrón, un recorrido, una estructura) sigue en segundo plano
con su progreso y *Cancelar*; las primeras partidas que encuentra ya están en la lista, y una búsqueda cancelada las
conserva, y *Reanudar (solo el resto)* busca en las partidas a las que no había llegado. Mientras se importa en la base
de datos, una búsqueda cubre las partidas ya guardadas, y se rehace sola al final.

La lista muestra entonces cada partida en la posición encontrada, en una columna *Encontrada en* (la jugada que llevó
allí): Intro o un doble clic abre la partida en esa jugada, y lo mismo hacen la partida siguiente o la anterior de la
lista desde la página Tablero.

*Guardar esta búsqueda…* le da un nombre a partir de sus criterios (un patrón, por el nombre de su predefinido). Se
guardan sus criterios, no sus partidas, para cualquier base de datos (sus partidas nuevas se encuentran la próxima vez);
las búsquedas guardadas aparecen arriba del panel, donde un clic aplica sus criterios y el botón derecho renombra o
elimina una, y en Ctrl+K (*Búsqueda: …*, o *Patrón: …* para un patrón solo).

### Patrones
<!-- en: patterns 5821a112 -->

La pestaña **Patrón** dice lo que se cumple en una posición: primero las piezas del tablero pequeño, luego condiciones,
una por fila, todas verdaderas a la vez. Un clic en una palabra de una fila la cambia: las piezas (un caballo blanco,
la dama negra o una torre negra, cualquier pieza negra, en casillas o en cualquier parte), el verbo (*está en*, *ataca*,
*defiende*, *clava … contra …*, *está en prise*, *es pasado*, y sus contrarios), el bando que juega, el jaque, el mate.
*+ Una condición* añade una, × la quita. *La misma pieza que en la fila 1*, en el menú de las piezas, hace que dos filas
hablen de una sola pieza: un caballo que ataca al rey, y el mismo caballo que ataca a la dama o a una torre, es un
ataque doble.

Los predefinidos fijan un patrón entero: *Ataque doble de caballo*, *Clavada contra el rey*, *Mate del pasillo*, *Ataque
doble de la dama*, *Sacrificio en h7*, *Peón pasado protegido*; también están en Ctrl+K (*Patrón: Ataque doble de
caballo*), sobre la base de datos elegida.

*Luego… (una línea)* añade una línea de posiciones tras la primera: cada paso una jugada («el alfil blanco captura en h7
con jaque») o una posición, en la media jugada siguiente o en un número máximo de medias jugadas (*cada paso en la media
jugada siguiente*, *en 3 medias jugadas como máximo*). Una jugada también se puede hacer en el tablero pequeño (*+ Un
paso*, *una jugada hecha en el tablero pequeño*: un clic en la pieza, y luego en su casilla). En cada partida, la
posición encontrada es la primera del patrón.

Lo que nunca se puede encontrar se dice antes de buscar, y no se inicia nada: un caballo en c7 y c7 vacía, que jueguen
las blancas y las negras, un peón en su primera fila; un clic quita una de las dos condiciones. Una búsqueda que
encuentra más de la mitad de las partidas lo dice (*Muy amplia*): *Añadir una condición*, o *Dejarla como está*.

### El lenguaje de los patrones
<!-- en: the-pattern-language af783ff9 -->

El mismo patrón es un texto bajo el constructor (*Texto*, o Alt+T): cambiar uno cambia el otro, y una búsqueda guardada
conserva su texto, que se puede copiar y compartir. Sus palabras son las de CQL, el lenguaje de consultas de ajedrez:

```
; Knight fork                       a comment (// also)
piece $n in N                       $n: one white knight, the same in every line
$n attacks k                        one condition a line, all true in the same position
$n attacks [qr]
btm

Bd3 Nf3 Qd1 Pe5 kg8 ph7 _f6         men on squares, side by side
line --> move from B to h7 capture check
     --> move from k to h7 capture
     --> .{0,2} --> move from N to g5 check
```

- Las piezas en letras FEN: K Q R B N P para las blancas, k q r b n p para las negras, A y a para cualquier pieza blanca
  o negra, `_` para una casilla vacía, `[qr]` para una de varias; las casillas tras la letra (`Nf3`, `R[a1,h1]`,
  `p[a-h7]`), o solas donde una palabra pide casillas (`move to [g5,h5]`).
- `attacks`, `defends`, `pin from … through … to …`, `en prise`, `passed`, `check`, `mate`, `stalemate`, `wtm` y `btm`
  (el bando que juega), `not`, `or`, `only P` (las blancas no tienen más peones que los nombrados en sus casillas).
- `line -->` y luego un paso tras cada flecha, en la media jugada siguiente: `move from … to … capture … promote …` y lo
  que se cumple tras la jugada, o una posición; `.{0,2}` antes de un paso deja que vengan antes dos medias jugadas
  cualesquiera.
- Dos nombres (`$n`, `$q`) son siempre dos piezas; un nombre sigue a su pieza a través de las jugadas de una línea.

Una línea que no se lee se indica, con la palabra a la que se parece («Línea 2: «atacks» no es una palabra conocida —
¿«attacks»?»); del resto de CQL se dice que no se lee. El constructor conserva la última versión que se leía, y no se
busca nada hasta que el texto vuelve a leerse.

### Maniobras
<!-- en: manoeuvres 9ac8f6fb -->

La pestaña **Maniobra** busca el recorrido de una pieza: un clic en una pieza del tablero pequeño (la posición de la
página Tablero), y luego un clic en cada casilla a la que va (b1, d2, f1, g3); Retroceso quita la última casilla. *Otras
jugadas entre medias* deja que el bando haga otras jugadas mientras tanto; *La misma pieza todo el tiempo* pide una sola
pieza, si no cualquier pieza de su tipo en cada casilla por turno; *En 15 jugadas como máximo* cuenta las jugadas del
bando desde la primera del recorrido hasta la última. *Desde cualquier posición*, o *Desde la posición de la página
Tablero*: el recorrido una vez que una partida llega a esa posición.

Los resultados dicen adónde fue después la misma pieza (a f5 en el 31 % de las partidas), y los recorridos vecinos, que
se separan de él tras su primera jugada (b1–d2–b3); un clic fija uno. La flecha gris del tablero es la continuación más
jugada, no una condición. Desde la página Tablero, Ctrl+K *Esta maniobra* toma la pieza bajo el ratón y sus jugadas en
la partida.

### Estructuras de peones
<!-- en: pawn-structures 5c6eb547 -->

La pestaña **Estructura** busca solo los peones de la página Tablero, dejando aparte las piezas: *Exactamente*, *A un
peón* o *A dos peones* (un peón más, menos o en otra casilla, en cualquiera de los dos bandos, es un peón), *Ambos
bandos*, o solo *Los peones blancos* o *Los peones negros*, *También con los colores invertidos*, mantenida al menos un
número de medias jugadas. *Volver a tomar los peones de la página Tablero* los toma de nuevo; *Colocar los peones…* los
cambia casilla a casilla. Su nombre se muestra cuando los hechos del asistente lo conocen (Carlsbad, Maroczy, erizo,
Stonewall, las cadenas de peones, Benoni, peón de dama aislado).

Los resultados dan las partidas que la mantienen exactamente y las cercanas, las aperturas que más llegan a ella, y las
variantes a un peón con sus partidas y la puntuación de las blancas («el peón b blanco en b4», «sin el peón a negro»);
un clic fija una. Desde la página Tablero, Ctrl+K *Partidas con esta estructura* busca sus peones de inmediato.

### El carácter de los peones y los alfiles
<!-- en: the-character-of-the-pawns-and-bishops c087d202 -->

La pestaña **Carácter** busca un tipo de posición más que una posición: los peones *En un flanco*, *En ambos flancos* o
*Simétricos*; el centro *Bloqueado* (un peón d o e frente a otro justo delante), *Abierto* (sin peón d ni e) o *En
tensión* (peones que pueden capturarse entre sí); para las blancas o las negras, peones *doblados*, *aislados* o
*pasados*, un *peón d aislado*, una mayoría en el flanco de dama o en el de rey; los alfiles *De distinto color*, *La
pareja contra caballos*, *Un alfil bueno* o *Un alfil malo* (malo cuando más de la mitad de sus propios peones están en
su color, uno de ellos bloqueado; bueno con un tercio como máximo); y *Cuándo*: *En algún momento*, *En la jugada…*, *Al
final*, o durante un número de *Jugadas seguidas*. Se ejecuta en segundo plano como las demás pestañas y se combina con
ellas («el peón d aislado de las negras, alfiles de distinto color al final»); cada partida encontrada se abre en la
primera posición que lo tiene.

### Partidas como la del Tablero
<!-- en: games-like-the-one-on-the-board c653e22d -->

Alt+L en el Tablero de estudio (o Ctrl+K *Partidas como esta*) muestra, en lugar de sus pestañas, las partidas de sus
bases de datos parecidas a la del tablero, según un parecido elegido con un clic:

- *El mismo final*: las mismas piezas que en la posición mostrada, los peones a unas pocas casillas de distancia como
  máximo;
- *El mismo ataque*: los reyes en flancos opuestos y los peones del mismo bando avanzando contra el otro rey;
- *Los mismos jugadores, esta apertura*: uno de los jugadores de la partida, pasando por su posición tras doce medias
  jugadas;
- *La misma estructura tras la apertura*: los peones de la jugada quince, a un peón como máximo;
- *Una curva de evaluación parecida*: las evaluaciones de la partida (las de una partida analizada) y las de las
  partidas, en diez puntos.

Cada base de datos se busca en segundo plano; las partidas encontradas se listan con lo que comparten, un clic abre una,
y *Abrirlas como una lista* las abre todas como una lista (Ctrl+← y Ctrl+→ pasan de una a la siguiente), cada una en su
momento. Cuando no se puede pedir un parecido (ningún ataque en el tablero, jugadores desconocidos, muy pocas
evaluaciones), el panel dice qué hacer. Esc devuelve las pestañas.

El final y el ataque son los de la posición mostrada: cuando otra jugada permanece un momento en el tablero, las bases
de datos se buscan de nuevo para ella. El panel dice cuántas partidas se han encontrado y lista las 200 primeras.

### Partidas rápidas desde una posición
<!-- en: fast-games-from-a-position 6fcc936b -->

Ctrl+K *Juzgar la posición con partidas rápidas* (o el menú de un motor en la pestaña Análisis) muestra, en lugar de
las pestañas del Tablero, partidas que un motor de la biblioteca juega contra sí mismo desde la posición mostrada: de 20
a 500 partidas, de 0,5 s a 10 s por partida más un incremento, unas cuantas a la vez (un hilo cada una, la mitad de los
núcleos que deja un torneo). Las 8 primeras medias jugadas se sortean entre las jugadas a menos de 0,30 de la mejor de
cuatro líneas, para que las partidas difieran; luego el motor juega su jugada con el reloj. El análisis del Tablero se
detiene mientras tanto.

A medida que llegan las partidas: la proporción de victorias, tablas y derrotas, la puntuación de las blancas y su
margen al 95 %, con qué frecuencia se alcanza un final y de qué tipo, la duración de las partidas, la jugada en la que
llegan las victorias de las blancas, y la puntuación según las dos primeras jugadas. *Detener* las termina: las
partidas terminadas cuentan, las que están en curso se descartan. *Abrirlas como una lista* las abre en el Tablero,
*Guardarlas en una base de datos* las pone en *Partidas de prueba*, *Copiar el resultado* copia las cifras. Esc
devuelve las pestañas.

### Mates y problemas
<!-- en: mates-and-problems d40f5799 -->

Ctrl+K *Resolver como problema* muestra, en lugar de las pestañas del Tablero, la posición resuelta por una búsqueda
propia de RookStudio, exhaustiva, no por el motor del análisis: un motor encuentra un mate, un problema los pide todos.
El enunciado se escribe (*#2*, *h#3*, *s#4*) o se elige: un **mate directo** (#N: el bando que juega da mate en N
jugadas haga lo que haga el otro), un **mate ayudado** (h#N: el bando que juega empieza, y ambos bandos cooperan para
que reciba mate con la N-ésima jugada del otro) o un **mate inverso** (s#N: el bando que juega obliga al otro a darle
mate en N jugadas).

Un mate directo da todas las claves (más de una: el problema está *demolido*), si es tranquila, su amenaza si el
defensor pasara (ninguna: un zugzwang), cada defensa con los mates que la contestan (más de uno: un *dual*), las
defensas contestadas como la amenaza, agrupadas, y los *intentos* que una o dos defensas refutan (*1.Dxg6+? Rxg6!*). Un
mate ayudado da sus soluciones, contadas; muchas indican la posición de una partida más que un problema. Un mate
inverso da sus claves. La búsqueda se ejecuta en segundo plano, con su progreso y *Cancelar*. Un clic en la clave la
muestra en el tablero; *Escribir la solución en la partida* añade la clave y cada defensa con su mate como variantes,
con la amenaza indicada junto a la clave (Ctrl+Z las quita); *Copiar* copia la solución.

### Sacrificios y combinaciones
<!-- en: sacrifices-and-combinations 2045d69b -->

En la página Bases de datos, Ctrl+K *Buscar los sacrificios y las combinaciones…* recorre las partidas elegidas de la
lista, si no su filtro: los candidatos de cada partida se encuentran en sus jugadas (un bando con dos peones o más de
desventaja durante al menos dos respuestas, sin recuperarlos enseguida; jaques y capturas seguidos que ganan material o
dan mate), y luego el motor del análisis examina cada uno durante dos segundos y conserva los que confirma (un
sacrificio que no pierde, una combinación que gana). Se ejecuta en segundo plano con su progreso y *Cancelar*, y la
página sigue libre. Un panel sobre la lista ordena lo encontrado según su impacto (el material entregado, durante
cuánto tiempo, cuán forzado, lo que encontró el motor): los sacrificios, las combinaciones o ambos; un clic abre la
partida en la jugada. Lo encontrado se guarda para la base de datos (en la carpeta `striking` del perfil).

La lista tiene dos columnas más que mostrar (*Columnas…*): *Interés*, de 0 a 100 a partir solo de las cabeceras (una
partida decidida, jugadores fuertes, una sorpresa, comentarios, una longitud razonable), para ordenar la lista por él, e
*Impacto*, la jugada de mayor impacto encontrada en la partida. En el Tablero, Ctrl+K *Marcar los sacrificios de la
partida* hace una pasada rápida (un segundo por candidato) y marca cada jugada que confirma con una etiqueta *sac.* en
la notación y con su símbolo cuando no tiene ninguno (!! para las de mayor impacto); Ctrl+Z quita las marcas.

### El árbol de un filtro, por año y por Elo
<!-- en: the-tree-of-a-filter-by-year-and-rating 97ba1ac1 -->

Cuando la lista de la página Bases de datos está filtrada o es el resultado de una búsqueda, la pestaña Árbol tiene una
fuente más: *La lista de …*, el árbol de sus partidas a través de la posición del Tablero, hecho en segundo plano
(indicando mientras tanto su progreso) y de nuevo cuando cambian la lista o la posición. Sobre la tabla, el Elo medio
de los jugadores elige una franja (*Cualquier Elo*, *Menos de 2200*, *De 2200 a 2400*, *De 2400 a 2600*, *2600 o
más*); la columna *Por año* tiene una barra por año (el último tercio en azul) y la tendencia de la jugada, *en alza*,
*en declive* o *estable*. Cuando la línea principal fue superada, una frase dice por qué jugada, desde cuándo y cuánto
puntúa cada una («8...Ae7, la línea principal hasta 2015, superada desde entonces por 8...h5»). Bajo la tabla, *Las
jugadas que llevan aquí* lista los órdenes de jugadas que llegan a la posición con sus partidas; un clic muestra uno en
el tablero como una línea. Ctrl+K *El árbol de esta lista* lo abre desde la página Bases de datos.

### Torneos y archivos PGN
<!-- en: tournaments-and-pgn-files 688ddcc2 -->

Los torneos del perfil, y el archivo PGN abierto en la página Tablero, aparecen bajo *Leídas sin copia* después de sus
bases de datos: sus partidas se listan y se buscan como las de una base de datos, y se actualizan en segundo plano al
mostrarse (las partidas que termina un torneo, un archivo que creció o cambió). No se importan ni se eliminan.

### Bases de datos ChessBase
<!-- en: chessbase-databases 969d4ed7 -->

Una base de datos ChessBase soltada en la página Bases de datos, o elegida con *Importar un archivo…*, se copia en una
base de datos de RookStudio: su .cbh o .2cbh (o cualquiera de sus archivos), o un archivo comprimido que la contenga,
.cbv o .cbz para un .cbh, .2cbv o .2cbz para un .2cbh. Una tarjeta dice primero lo que contiene, según sus cabeceras, lo
que entra y lo que queda fuera, adónde va y cuánto tarda aproximadamente; *Importar* (Intro) inicia la copia, *Ahora no*
(Esc) la cierra. Los archivos ChessBase solo se leen, no se escribe nada junto a ellos; un archivo comprimido se
descomprime mientras se lee. La contraseña de un .cbz o un .2cbz se escribe en la tarjeta (Intro en el campo inicia la
copia) y no se guarda; una incorrecta se indica allí al momento, para escribirla de nuevo, antes de copiar nada.

La copia conserva las jugadas y sus variantes, los comentarios antes y después de las jugadas (un texto en varios
idiomas conserva cada uno en el suyo, consulte [Un comentario en varios idiomas](#un-comentario-en-varios-idiomas)), los
símbolos, las casillas y flechas de colores, los relojes y el tiempo empleado, las evaluaciones de los motores, las
medallas (una etiqueta *Medals*), las posiciones críticas y los controles de tiempo. Las preguntas de entrenamiento, las
imágenes, sonidos y vídeos, los enlaces web, las partidas citadas, las estructuras de peones y los recorridos de piezas,
los colores de variante y los textos (artículos) quedan fuera: el informe del final los cuenta por tipo. Si se importa
de nuevo (con partidas nuevas añadidas a la base de datos desde entonces), solo entran las partidas nuevas. Los nombres
de los jugadores se escriben como los escribe la base de datos, «Apellido, Nombre».

### Bases de datos Scid
<!-- en: scid-databases dabf9889 -->

Una base de datos Scid, de formato 4 (.si4, .sn4, .sg4) o 5 (.si5, .sn5, .sg5), soltada en la página Bases de datos o
elegida con *Importar un archivo…* (cualquiera de sus tres archivos), se copia del mismo modo en una base de datos de
RookStudio: una tarjeta dice primero cuántas partidas tiene su índice, lo que entra y lo que queda fuera, adónde va y
cuánto tarda aproximadamente; *Importar* (Intro) inicia la copia, *Ahora no* (Esc) la cierra. Los archivos Scid solo se
leen, no se escribe nada junto a ellos.

Una base de datos que viene en un .zip o un .7z se lee del archivo comprimido tal como está, sin descomprimirlo antes:
suelte el propio archivo comprimido. Sus partidas se cuentan según llegan. Un .7z se descomprime en memoria antes de
leer sus partidas (hasta 4 GB); uno más grande se descomprime antes a mano, y luego se suelta cualquiera de sus
archivos.

La copia conserva las jugadas y sus variantes, los comentarios antes y después de las jugadas, los símbolos, todas las
etiquetas, y las casillas y flechas que Scid dibuja a partir de sus comentarios, que se convierten en casillas y flechas
de colores (en el más cercano entre rojo, verde, amarillo y azul); los relojes y las evaluaciones de los motores
escritos en los comentarios se leen como en un archivo PGN. Las marcas de Scid se convierten en una etiqueta
*ScidFlags*, con sus letras tal como las escribe Scid (W para las aperturas de las blancas, T para la táctica…). Las
partidas marcadas como borradas quedan fuera: el informe del final las cuenta. Si se importa de nuevo, solo entran las
partidas nuevas.

### TWIC
<!-- en: twic 56b70a1d -->

*Desde una fuente…* trae partidas de un sitio web, descargadas solo cuando lo pide. **TWIC**, The Week in Chess,
publica cada lunes un número con las partidas de la semana: su hoja pide a theweekinchess.com su lista de números y
muestra los últimos, con su lunes, sus partidas y si cada uno ya está en la base de datos elegida. Marque algunos, elija
la base de datos (*Una base de datos nueva, «TWIC»* al principio) y luego *Descargar y añadir*: el PGN de cada número
se descarga y luego se importa, uno tras otro, y la base de datos se puede leer todo el tiempo; *Cancelar* se detiene
tras lo añadido. Una partida que la base de datos ya tiene, con las mismas etiquetas y jugadas, no se añade dos veces.
Luego un informe da los torneos más fuertes de las partidas añadidas (por el rating medio de sus jugadores) y los
jugadores con mejor rating; un nombre abre sus partidas en la lista. Las partidas que ya estaban, de otra fuente (una
retransmisión seguida antes, por ejemplo), se indican ahí con *Fusionarlas*.

*Cada lunes, buscar un número nuevo* está desactivado hasta que lo marca. Marcado, RookStudio pide la lista de números
mientras está abierto, cuatro veces al día como máximo; un número nuevo aparece bajo la lista de bases de datos, en
*Fuentes seguidas*, y en la tarjeta *Mis bases de datos* de la página Inicio, con *Añadir a «…»*: nunca se añade sin usted.
Lo que sale de la máquina: la petición de la lista de números, y luego de los archivos PGN de los números elegidos, nada
más. TWIC es gratis para uso personal; nada de él se distribuye con RookStudio.

### Meses de Lichess
<!-- en: lichess-months 26060e4f -->

*Desde una fuente… › Retransmisiones de Lichess* añade un mes de las retransmisiones oficiales de Lichess
(database.lichess.org, CC BY-SA 4.0): su hoja pide la página de archivos del sitio y lista los últimos meses con su
tamaño y sus partidas. Elija uno y la base de datos (*Una base de datos nueva, «Retransmisiones de Lichess»* al
principio) y luego *Descargar y añadir*: el archivo del mes se descarga, con reanudación si se corta, y luego se
importa, y un informe da sus torneos más fuertes y sus jugadores con mejor rating. Una partida que la base de datos ya
tiene no se añade dos veces. Las partidas conservan su fuente, la página de la retransmisión en su etiqueta Site: lo
que comparta de ellas se comparte bajo la misma licencia. Lo que sale de la máquina: la petición de la página, y luego
del archivo del mes.

*Desde una fuente… › Partidas de Lichess* lee un mes de partidas por puntos de Lichess (CC0, unos 95 millones de
partidas y 30 GB comprimidos) a medida que se descarga, y solo conserva las partidas que pasan sus filtros: por defecto,
ambos jugadores con 2400 o más, sin bullet (un tiempo base más 40 incrementos por debajo de tres minutos). Solo las
partidas conservadas llegan al disco, añadidas por lotes a la base de datos elegida, que se puede leer todo el tiempo.
*Leer un archivo ya descargado…* lee en su lugar un `lichess_db_standard_rated_*.pgn.zst` del disco. *Cancelar*, un
corte de red o el cierre del programa conservan lo añadido, y *Continuar* sigue desde donde se detuvo, con los mismos
filtros; las partidas leídas de nuevo no se añaden dos veces.

### Un jugador de chess.com
<!-- en: a-chesscom-player d48f28fd -->

*Desde una fuente… › chess.com* añade las partidas de un jugador desde la API pública de chess.com, sin cuenta: escriba
su nombre y *Buscar* pide los meses en que jugó. Marque *Soy yo* si ese jugador es usted: sus partidas cuentan entonces
como suyas (vea [Sus nombres](#sus-nombres)). Elija los ritmos de juego deseados, bullet, blitz, rápida y por
correspondencia (días por jugada), y si vienen también las variantes que RookStudio sabe leer. *Descargar y añadir* pide
las partidas de cada mes, un mes tras otro, y las añade a la base de datos elegida (*Una base de datos nueva, «chess.com ·
nombre»* al principio) a medida que llegan: *Cancelar*, o un corte de la red, conserva las que ya están. El informe
cuenta las partidas añadidas y las excluidas; las de bughouse lo están siempre, porque chess.com no da sus jugadas. La
precisión que chess.com calculó para una partida, cuando la hay, se guarda en sus etiquetas *WhiteAccuracy* y
*BlackAccuracy*; la de RookStudio se calcula de otro modo.

Con *Seguir* marcado, el jugador aparece bajo la lista de bases de datos, en *Fuentes seguidas*: un clic en *Buscar
partidas nuevas* (o Ctrl+K, *Partidas nuevas de chess.com de …*) añade las partidas jugadas desde entonces. Se piden los
meses aún no añadidos y el más reciente, que chess.com no vuelve a enviar si nada ha cambiado. Una partida que ya está no
se añade dos veces. Si más tarde vuelve a marcar un ritmo de juego, *Descargar y añadir* pide de nuevo todos los meses.
Lo que sale de la máquina: el nombre del jugador y las peticiones de sus meses, a api.chess.com, solo cuando hace clic.

### Sus ratings de chess.com
<!-- en: your-chesscom-ratings afb711a1 -->

Una vez dado su nombre en chess.com (consulte [Sus nombres](#sus-nombres)), la página Inicio tiene una tarjeta
chess.com. *Mostrar mis ratings y mis partidas* pide a chess.com sus ratings públicos y sus partidas en curso (consulte
[Sus partidas en curso en chess.com](#sus-partidas-en-curso-en-chesscom)), sin cuenta; a partir de entonces los ratings
se piden al abrir la página Inicio, con diez minutos de intervalo como mínimo, y lo leído se guarda: cuando no se puede
acceder a chess.com, se muestra con su fecha.

- **Una casilla por ritmo de juego** que haya jugado: su rating, su número de partidas, su curva de los últimos seis
  meses y lo que ha ganado o perdido esta semana o este mes. chess.com no da ninguna curva: RookStudio la lee en sus
  partidas, cada una de las cuales lleva su rating después de ella, una vez que están en una base de datos (*Importar
  mis partidas…*, consulte [Un jugador de chess.com](#un-jugador-de-chesscom)). Un clic en una casilla muestra sus
  cifras.
- **Sus cifras**: su mejor rating con su fecha (*La partida* abre esa partida en la página Tablero cuando la tiene, si
  no en chess.com), sus victorias, tablas y derrotas, y el día de su última partida.
- **Partidas nuevas**: cuando chess.com señala una partida jugada desde la última búsqueda, *Añadirlas* añade lo nuevo,
  como *Buscar partidas nuevas* en la página Bases de datos.
- **Varias cuentas**: la tarjeta muestra una cada vez, elegida arriba; las demás no se piden.

*Preparar una partida contra*, en la misma tarjeta, se explica en [Preparar una partida](#preparar-una-partida).

### Sus partidas en curso en chess.com
<!-- en: your-games-in-progress-on-chesscom 1c668cf9 -->

La tarjeta chess.com de la página Inicio empieza por sus partidas por correspondencia en curso allí (las partidas
«daily» de chess.com), primero aquellas en las que le toca jugar, según el tiempo que queda; las cinco primeras, y luego
*Todas*. Una partida cuyo jugador está de vacaciones no tiene límite de tiempo y lo dice, igual que unas tablas que le
ofrecen. Se listan las partidas de todas sus cuentas, sea cual sea aquella cuyos ratings muestra la tarjeta.

- *En el Tablero* abre la partida en su posición, con sus jugadas; también Ctrl+K, *Partida en curso en chess.com contra
  …*. Puede mover las piezas, escribir notas y probar variantes: nada de ello va a chess.com.
- *chess.com* abre su página en el navegador: la jugada se hace allí, la API pública de chess.com no acepta ninguna.
  Cuando vuelve, la lista se lee de nuevo.

Mientras dura una partida, RookStudio se atiene a las reglas de juego limpio de chess.com: el motor, la nube, las tablas
y el asistente no miran ninguna de sus posiciones, ni anterior ni posterior a la que ha alcanzado, y el dosier de su
rival está bloqueado. El árbol de sus bases de datos, sus partidas de referencia y sus libros siguen abiertos: chess.com
permite un explorador de aperturas y libros en las partidas por correspondencia. En cualquier otra partida, todo
funciona. El bloqueo cubre también las partidas de variantes.

Las partidas se piden al abrir la página Inicio y cada diez minutos mientras haya una: una petición por cuenta, solo con
su nombre. La última lista se guarda, y el bloqueo con ella, cuando no se puede acceder a chess.com o antes de
preguntarle. Una partida que termina sale de la lista; la tarjeta señala entonces partidas nuevas que añadir, que
chess.com puede tardar en archivar. chess.com no informa de sus partidas en directo: RookStudio no puede bloquear sus
ayudas durante ellas, eso depende de usted.

### Lumbra's Gigabase
<!-- en: lumbras-gigabase 19d9d71f -->

*Desde una fuente… › Lumbra's Gigabase* explica cómo traerla: su sitio web le pide aceptar su licencia (CC BY-NC 4.0)
y demostrar que no es un robot, cosa que RookStudio no hace por usted. *Abrir su sitio web* lo abre en su navegador; una
vez descargado el archivo, *Importar el archivo descargado…* lo importa tal cual. Un archivo comprimido .7z (LZMA o
LZMA2) se lee a medida que se descomprime: sus archivos PGN uno tras otro, sus demás archivos omitidos, sin escribir en
el disco nada más que las partidas. Cualquier .7z de archivos PGN se puede importar, o soltar en la página, de la misma
manera.

### Mantenimiento
<!-- en: maintenance 25e01f30 -->

El ⋯ de una base de datos, junto a sus botones en la página Bases de datos, o un clic derecho sobre ella en la lista,
abre su mantenimiento en lugar de la página, en cuatro partes: *Partidas duplicadas*, *Nombres de los jugadores*,
*Lo que dicen las partidas*, *Comprobar y compactar*; Esc vuelve atrás. Ctrl+K tiene *Partidas duplicadas*, *Nombres
de los jugadores*, *Lista de rating de la FIDE*, *Lista FIDE* (la lista explorada), *Completar el ECO y la apertura…*,
*Comprobar la base de datos* y *Compactar la base de datos*. Cada tarea larga se hace en segundo
plano con prioridad baja, con su progreso y *Cancelar*, y la base de datos se puede leer todo el tiempo: un torneo que se
juegue al lado no pierde tiempo. Ctrl+Z deshace la última fusión, los últimos jugadores unidos o las partidas dañadas
apartadas. Una base de datos en la que escribe otro programa se abre en solo lectura: su mantenimiento espera a que ese
programa la suelte. La página Inicio solo habla del mantenimiento cuando encuentra algo: duplicados tras una
importación, partidas dañadas encontradas por una comprobación o al abrir una base de datos.

### Partidas duplicadas
<!-- en: duplicate-games f3c8990b -->

La misma partida puede llegar dos veces de dos fuentes, con sus cabeceras escritas de otra manera: una ronda seguida en
Lichess, y luego el número de TWIC del lunes. La importación omite una partida que la base de datos ya tiene exactamente
(las mismas etiquetas y jugadas), no estas. *Partidas duplicadas* las encuentra: los mismos jugadores (leídos en la
tabla de nombres; si no, sus apellidos e iniciales del nombre), el mismo año, rondas y fechas que no difieren, y las
mismas jugadas, o las jugadas de una como comienzo de las de la otra, sin terminar (una retransmisión interrumpida). Una
partida necesita al menos diez jugadas para distinguirse (veinte cuando no se conoce su día); dos partidas con una
dirección propia (la de Lichess) son dos partidas.

Las cuenta por tipo: las mismas jugadas con otras cabeceras; una más corta, una retransmisión interrumpida; resultados
que difieren, que quedan en sus manos. *Fusionar todo* (Intro) fusiona los dos primeros tipos: cada grupo pasa a ser una
sola partida con lo más completo de cada campo (un nombre completo antes que una inicial, el evento más largo, la ronda
que dice más, «9.2» antes que «9», una fecha que sabe más, los ratings, el código ECO, los id FIDE, las jugadas más
largas con sus comentarios, los relojes y las evaluaciones, un resultado antes que ninguno), y las demás partidas se
marcan como borradas. Un clic en un grupo lo compara campo a campo, cada fuente en una columna y la partida fusionada al
lado: un clic en una celda toma ese campo de esa fuente; luego *Fusionar* (Intro), *Conservar ambas* (dos partidas, que
nunca se vuelven a ofrecer) o *Grupo siguiente* (↓). La partida fusionada conserva el número de la más antigua; su
etiqueta *MergedFrom* dice de dónde vino cada campo, y la dirección de una retransmisión que deja su sitio se queda como
su *GameURL*. Ctrl+Z recupera las demás partidas. *Ver en la lista* muestra los duplicados en la lista de partidas,
donde *Mostrar todo* vuelve a mostrar todas las partidas.

Al final de una importación, las partidas que ya estaban, de otra fuente, se indican en su informe, con *Fusionarlas*:
nunca se fusionan sin su clic. Los informes de las fuentes (*Desde una fuente…*) también las indican.

### Nombres de los jugadores
<!-- en: players-names 6b9a8fcb -->

Un mismo jugador se escribe a menudo de varias maneras: «Lindqvist, Erik», «Lindqvist,E», «Erik Lindqvist». *Nombres de
los jugadores* une las grafías de un jugador en la tabla de nombres de la base de datos. Las partidas no cambian, pero
la lista de partidas muestra el nombre del jugador, y lo leen su filtro rápido, su búsqueda y sus ordenaciones, las
partidas de referencia del árbol de aperturas, los informes de las fuentes y los dosieres de los jugadores. Tres
recuentos dicen lo que se puede hacer:

- unidos de inmediato: las partidas dan el id FIDE del jugador (las retransmisiones de Lichess lo hacen), o la lista de
  rating de la FIDE tiene un solo jugador con ese nombre, o con ese nombre tal como lo escribe otro alfabeto
  («Kowalenko» por «Kovalenko») y con ratings cercanos a los de las partidas; *Unir los …* (Intro) lo hace;
- por confirmar: varios jugadores de la lista tienen ese nombre. Se propone primero aquel cuyo rating es el más cercano
  al de las partidas; ↑ ↓ eligen entre ellos o *Ninguno de ellos*, e Intro guarda la elección y pasa al siguiente;
- se quedan como están: un jugador que no está en la lista, un nombre de una sola palabra (el de una cuenta), o ninguna
  lista obtenida; dos grafías de un mismo apellido y nombre se unen a mano, con un clic derecho y *Unir*.

Un jugador identificado con la lista conserva en la tabla su id FIDE, su federación, su título, su año de nacimiento y
sus ratings, también cuando se quita la lista. Ctrl+Z lo deshace. La tabla forma parte de la base de datos: va con su
carpeta. Las partidas de una importación posterior se unen solas a sus jugadores cuando dan el id FIDE de un jugador o
escriben su nombre completo; otra grafía espera a esta página.

### Lo que dicen las partidas
<!-- en: what-the-games-say d2b9ed3e -->

*Lo que dicen las partidas* lee cada partida en segundo plano y agrupa lo que no cuadra. Un resultado que la posición
final contradice: un mate o un ahogado en el tablero con otro resultado (una corrección segura, marcada), o un bando con
cinco peones de material de ventaja, o más, con el resultado en su contra (una derrota por tiempo o un error al
escribirlo: supuesta). Una fecha que el mes no tiene (el 31 de abril). Un jugador dos veces en una misma ronda de un
evento (se indica, sin corrección). Un rating a más de 300 puntos de la mediana de las partidas del jugador en el mismo
mes (cuatro como mínimo). Una corrección supuesta nunca se marca sola; el número de cada línea abre la partida sola.
*Aplicar las … correcciones marcadas* las escribe en segundo plano, y Ctrl+Z las deshace; *Copiar el informe* pone los
hallazgos en el portapapeles.

### El ECO y la apertura completados
<!-- en: the-eco-and-the-opening-filled-in 0cf6583d -->

*Lo que dicen las partidas* tiene una tarjeta propia, *El ECO y el nombre de la apertura completados*. *Completar el ECO
y la apertura…* (también en Ctrl+K) busca en segundo plano las partidas sin código ECO o sin nombre de apertura, y
nombra cada una por sus posiciones con la tabla de aperturas de Lichess (CC0): la última posición con nombre entre sus
40 primeras medias jugadas, sea cual sea el orden de jugadas que llegó a ella. No se escribe nada antes de su vista
previa: las partidas sin ellos, las encontradas, algunas de ellas tal como se leerán (*Partida 12: B90 · Sicilian
Defense: Najdorf Variation*), y las dejadas aparte, con menos de cuatro jugadas, desde una posición preparada o sin
llegar a ninguna posición con nombre. *Escribir en las cabeceras · Intro* escribe solo lo que le falta a cada partida
(una partida que tiene su código ECO recibe solo su nombre), en segundo plano con su progreso y *Cancelar*; antes se
guarda una versión de la base de datos (consulte [Copias de seguridad y versiones](#copias-de-seguridad-y-versiones)), y
Ctrl+Z lo deshace todo de una vez. *Cancelar · Esc* sale sin escribir nada.

### La lista de rating de la FIDE
<!-- en: fides-rating-list deda0ea2 -->

La FIDE publica su lista de rating cada mes, unos dos millones de jugadores: sus id FIDE, nombres, federaciones,
títulos, ratings y años de nacimiento. RookStudio no la incluye, ya que la FIDE no le da ninguna licencia. *Descargar*,
en la parte *Nombres de los jugadores*, pide a ratings.fide.com su lista combinada (un zip de unos 43 MB) y la lee en
su perfil (unos 90 MB), donde se queda, sin enviarse nunca a ninguna parte; *Un archivo ya descargado…* lee uno que
tenga. Una descarga interrumpida se reanuda donde se detuvo (*Reanudar*). Cada mes siguiente, la página Inicio dice
que ha salido una lista nueva, con *Obtenerla*: nunca se obtiene sin su clic. *Buscar una lista más reciente* vuelve a
preguntar; *Quitarla* saca la lista de su perfil, y los jugadores unidos se quedan como están. Una lista cuyas columnas
cambiaron se rechaza, y la lista anterior sigue en servicio, con *Informar del problema*. Cuando una lista nueva
sustituye a la guardada, la sustituida se guarda en resumen (unos 5 MB) para los cambios de un mes, y los historiales de
rating de las fichas FIDE toman el mes de la lista nueva (consulte [Explorar la lista de la
FIDE](#explorar-la-lista-de-la-fide) y [La foto y el historial FIDE de un
jugador](#la-foto-y-el-historial-fide-de-un-jugador)). *Explorar* muestra sus jugadores clasificados. Lo que sale de la
máquina: la petición del archivo, cuando lo descarga.

### Explorar la lista de la FIDE
<!-- en: fides-list-browsed 811931a9 -->

*Explorar*, junto a la lista de rating de la FIDE en la parte *Nombres de los jugadores* del mantenimiento (o Ctrl+K
*Lista FIDE*), muestra la lista en lugar de la página, y Esc vuelve atrás (consulte [La lista de rating de la
FIDE](#la-lista-de-rating-de-la-fide)): *Lista de rating de la FIDE de noviembre de 2026*, sus jugadores activos con
rating en el ritmo elegido, el más alto primero. Los botones eligen a quién:

- su federación, o *Todas las federaciones*: la suya es la elegida con ▾ (guardada en su perfil), si no la de sus
  nombres (*Ajustes › Sus nombres*) cuando la lista tiene un solo jugador con ese nombre; cuando no se conoce ninguna de
  las dos, el botón dice *Su federación…* y abre la lista de federaciones;
- *Mujeres*;
- *Juveniles (20 años o menos)*, *Veteranos (50 años o más)*, *Veteranos (65 años o más)*, según la regla de la FIDE
  sobre el año de nacimiento: el año de la lista menos el año de nacimiento;
- *Las mayores subidas*: el cambio desde el mes anterior, excluidos los que entonces no tenían rating.

El menú del ritmo clasifica por *Estándar*, *Rápida* o *Blitz*. Las columnas: *Puesto*, *Nombre*, *Título*, *Nac.*, los
tres ratings (el del ritmo clasificado en claro, los demás en gris, *–* ninguno) y *Mes*, el cambio desde la lista
anterior en el ritmo clasificado (*nuevo* para un jugador que entonces no tenía rating, *–* mientras no se guarde ningún
mes anterior). El mes anterior se guarda en resumen (unos 5 MB, los ratings de cada jugador con rating) cuando la
próxima lista que descargue sustituya a esta: *Mes* y las subidas llegan entonces. Las filas de cada botón se calculan
en segundo plano, en unas pocas centésimas de segundo para los 800.000 jugadores con rating de la FIDE.

↑ ↓, Re Pág, Av Pág, Inicio y Fin recorren las filas. **Intro** abre la ficha FIDE del jugador a partir de la lista, sin
pedir nada (su foto y su historial se piden luego como en cualquier ficha, consulte [La foto y el historial FIDE de un
jugador](#la-foto-y-el-historial-fide-de-un-jugador)); **D** abre su dosier cuando sus bases de datos tienen partidas
suyas: por su id FIDE en una tabla de nombres, por su nombre tal como lo escribe la lista, o por un nombre para el que
se confirmó su ficha FIDE. **Ctrl+F** busca un nombre, sin distinguir mayúsculas ni acentos; Esc lo vacía, y luego
sale. Nada sale de la máquina.

### Comprobar y compactar
<!-- en: checking-and-compacting d17eb6df -->

*Comprobar* (Intro, o Ctrl+K *Comprobar la base de datos*) vuelve a leer del disco cada segmento de la base de datos y
reproduce cada partida: su firma y su clave (un hash de sus cabeceras y jugadas) se rehacen y se comparan con las
guardadas, y una partida que se lee de forma distinta a como se escribió está dañada. Dice *Íntegra*, o las partidas
dañadas y los archivos desde los que se importaron: *Conservar lo legible* las aparta (borradas; Ctrl+Z las recupera), y
*Volver a importar su archivo* las recupera desde su archivo cuando todavía existe. El árbol de aperturas también se
compara con las partidas.

Un segmento cuyos archivos ya no se leen al abrir la base de datos (cortados, perdidos o cambiados mientras RookStudio
estaba cerrado: un error de disco, una copia a medio hacer, una herramienta de sincronización) no impide que la base de
datos se abra. Sus demás segmentos funcionan: la lista, el árbol de aperturas y las búsquedas leen sus partidas, y las
partidas del segmento dañado conservan sus números. La página Inicio y la página Bases de datos lo indican, con
*Verlas*, y *Comprobar y compactar* lo dice enseguida: el segmento, cuántas partidas no se pueden leer, y los archivos
desde los que se importaron. *Conservar lo legible* reescribe ese segmento, con sus partidas apartadas (borradas, con sus
números conservados). Los jugadores, eventos y lugares importados por primera vez con él se conservan cuando su lista
de nombres todavía se lee; si no, las demás partidas que los usan muestran «?» en su lugar. Sus archivos dañados se
quedan hasta que se cierra RookStudio: hasta entonces, *Deshacer* (o Ctrl+Z) los vuelve a poner, mientras no se escriba
nada más en la base de datos. *Volver a importar su archivo* recupera sus partidas desde su archivo cuando todavía
existe. La compactación espera a que se resuelva un segmento así, y una base de datos abierta en solo lectura nunca se
modifica.

Las partidas borradas o reemplazadas, fusiones incluidas, conservan su espacio en los archivos. *Compactar* reescribe
sin ellas los segmentos que las contienen: cada partida conserva su número (una partida borrada, solo sus cabeceras), y
el árbol de aperturas sigue siendo válido. Los archivos antiguos se conservan hasta que se cierra RookStudio: *Deshacer
la compactación* los vuelve a poner hasta entonces, y el espacio se devuelve al cerrar. Las importaciones y los
guardados en la base de datos esperan mientras se compacta; la lista, el árbol y las búsquedas funcionan. Cuando el
disco no tiene espacio suficiente para la copia, *Compactar segmento a segmento* solo necesita el espacio de un
segmento, pero no se puede deshacer.

## La página Aperturas
<!-- en: the-openings-page 2a41e6b8 -->

Sus repertorios: cada uno es un archivo PGN del perfil (una partida y sus variantes, para las blancas o para las
negras), que la página Tablero abre y edita como una partida (*Abrir su archivo en el tablero*), e *Imprimir…* imprime
(consulte [Exportar e imprimir](#exportar-e-imprimir)). Uno está activo: la
estrella de la pestaña Árbol le añade la jugada mostrada, o se la quita, sea cual sea el bando que juega; la primera
estrella crea un repertorio cuando no hay ninguno. *Nuevo repertorio…* crea uno de cuatro maneras (consulte [Un
repertorio nuevo](#un-repertorio-nuevo)).

La **cobertura** del repertorio activo, en su pestaña *Cobertura*, se mide en sus bases de datos cuyo árbol de aperturas
está construido (*Medida en*: un botón para cada una; un clic la quita o la vuelve a poner), en segundo plano: la
proporción de las partidas que siguen el repertorio que encuentran respuesta hasta el final de sus líneas, o hasta la
jugada 10 o 15. Siguen sus **huecos**, los más frecuentes primero: una jugada del rival hecha con suficiente frecuencia
sin su respuesta, o una línea que termina en una jugada del rival. Un clic muestra la posición, con el árbol al lado; el
botón derecho también ofrece su informe de apertura (consulte [El informe de apertura](#el-informe-de-apertura)).

### Un repertorio nuevo
<!-- en: a-new-repertoire 631f2fe0 -->

*Nuevo repertorio…*, arriba a la derecha de la página Aperturas (Ctrl+K: *Nuevo repertorio…*), abre una hoja en lugar de
la página, con cuatro maneras de crear uno: *Propuesto a partir de sus bases de datos*, *Leído de sus partidas*, *Un
repertorio para empezar* y *Vacío, como antes*. Esc vuelve a la página. *Crearlo* (Intro) crea el repertorio con el
nombre mostrado, que puede cambiar: pasa a ser el activo, y la página lo muestra enseguida en su pestaña *Cobertura*,
con su cobertura y sus huecos. *Deshacer* bajo el título de la página, o Ctrl+Z, lo quita y borra su archivo. Ctrl+K
también tiene *Nuevo repertorio: propuesto a partir de mis bases de datos*, *… leído de mis partidas* y *… uno para
empezar*.

**Propuesto a partir de sus bases de datos.** Elija el bando; sus primeras jugadas (la elección del estilo, o 1.e4,
1.d4, 1.c4, 1.Nf3; con negras, contra todo o contra una primera jugada); el estilo; *Hasta la jugada*, la última jugada
suya (8 al principio); y *Al menos … partidas por jugada* (200 al principio). RookStudio sigue los árboles de aperturas
de las bases de datos bajo *Medida en*, los mismos botones que los de la cobertura. Dondequiera que juegue su rival,
cada respuesta jugada en el 5 % de las partidas o más recibe una respuesta; dondequiera que juegue usted, se elige una
jugada entre las jugadas en suficientes partidas, según la regla del estilo:

- *Sólida*: de la mitad de esas jugadas cuyas partidas son las menos decisivas (las menos ganadas por cualquiera de los
  dos bandos), la que mejor puntúa;
- *Aguda*: de la mitad cuyas partidas son las más decisivas, la que mejor puntúa;
- *Líneas principales*: la más jugada, salvo si puntúa 4 puntos o más por debajo de la mejor de ellas: entonces la
  siguiente más jugada que no lo haga;
- *Líneas secundarias*: la que mejor puntúa de las jugadas en un 2 a un 20 % de las partidas de la posición; si no hay
  ninguna, la regla de las líneas principales.

Una puntuación es la de su bando: una victoria cuenta 1, unas tablas ½. Donde ninguna de sus jugadas se juega en
suficientes partidas, la más jugada, cuando tiene 10 partidas o más, termina la línea: así cada línea termina en una
jugada suya, la cobertura al final de las líneas es alta, y *Jugada 10* o *Jugada 15* muestra lo que hay más allá. Una
respuesta tras la cual ninguna de sus jugadas tiene siquiera 10 partidas es un hueco: la línea termina en ella, y la
página la lista con los demás huecos. Una posición a la que llega otro orden de jugadas se responde una vez. La vista
previa da sus jugadas línea a línea, cada una con sus partidas, su puntuación y por qué se eligió (*la más jugada; Nc3
puntúa 52 %*, o *la más jugada, en 37 partidas (menos de 200): la línea termina aquí*); encima, las posiciones, las
líneas que terminan en una jugada de menos partidas, y los huecos, que están en naranja. Un clic en una fila muestra su
línea en el Tablero, con el árbol al lado. *Maestros (Lichess)* añade las partidas de maestros del explorador de Lichess
cuando su cuenta de Lichess está vinculada: una petición por posición, con su FEN y su token, nada de sus bases de
datos. Las respuestas se guardan durante la sesión; cuando Lichess pide una pausa, el resto de la propuesta sigue sin
ellas.

**Leído de sus partidas.** Un botón por cada base de datos que contiene partidas que usted jugó con sus nombres
(Ajustes › Sus nombres), con cuántas; las partidas en las que los dos jugadores son usted quedan fuera, y no hace falta
ningún árbol de aperturas. Elija el bando, *Hasta la jugada* y *Al menos … de sus partidas en una posición* (5 al
principio). En cada posición, su jugada más jugada; otra que juegue en una cuarta parte de sus partidas ahí se conserva
como variante; se siguen las jugadas de sus rivales encontradas en el 5 % de sus partidas ahí. No se inventa nada: una
posición a la que sus partidas no llegan con suficiente frecuencia sigue siendo un hueco. La vista previa da las
jugadas que hizo, con qué frecuencia y su puntuación; las posiciones en las que duda (ninguna jugada con tres cuartas
partes de sus partidas) están en naranja, *por decidir*.

**Un repertorio para empezar.** Seis repertorios escritos para RookStudio a partir de las aperturas con nombre de
Lichess y guardados en el programa: blancas y negras, para un principiante (hasta la jugada 6 o 7), un jugador de club
(hasta la jugada 10) y un jugador de torneo (hasta la jugada 14). Cada tarjeta dice lo que juega y su tamaño; las
flechas eligen uno. *Adoptarlo* (Intro, o un doble clic) crea una copia propia, que usted edita como cualquier
repertorio. Sus jugadas llevan los nombres de las aperturas como comentarios, que el entrenamiento muestra tras una
respuesta correcta.

**Vacío, como antes.** Un nombre y un bando; las jugadas vienen de la estrella de la pestaña Árbol, del informe de
apertura y del catálogo (*Al repertorio*).

### El árbol del repertorio y las jugadas importantes
<!-- en: the-repertoires-tree-and-important-moves 6a946da2 -->

El repertorio elegido tiene cuatro pestañas: *Árbol*, *Cobertura* (su cobertura y sus huecos, arriba), *Entrenamiento*
(la tarjeta *Entrenar*, consulte [Entrenar un repertorio](#entrenar-un-repertorio)) y *En sus líneas* (consulte [En sus
líneas y posiciones seguidas](#en-sus-líneas-y-posiciones-seguidas)). Ctrl+Av Pág y Ctrl+Re Pág pasan de una a otra.

La pestaña **Árbol** muestra las líneas del repertorio como filas, *Línea · su jugada al final*. Una fila va desde una
posición en la que su rival tiene varias respuestas preparadas, a lo largo de las jugadas que se siguen solas, y
termina en su jugada: «4.e5 c5 5.a3 Bxc3+ 6.bxc3 Ne7». Las filas de esas respuestas están debajo, sangradas. Donde
usted mismo tiene dos jugadas preparadas, cada una tiene su fila, con las mismas jugadas antes. Una fila que llega a
una posición que el árbol muestra en otro sitio, por otro orden de jugadas, dice dónde sigue su rama (*→ como 3.exd5
exd5 4.Nf3*); una línea que termina en la jugada de su rival está en naranja (*ninguna jugada suya*). *Posiciones*
cuenta sus posiciones en la rama, cada una una vez; *Entrenamiento* dice lo que tiene pendiente hoy (*2 por repasar*),
nunca entrenado (*3 nuevos*), o *al día*.

- **↑ ↓**: eligen una fila; **← →** pliegan y despliegan su rama.
- **Intro**, o un doble clic: la fila en la página Tablero, con el árbol al lado.
- **I**, o la estrella de la fila: su jugada marcada como importante, o ya no. Ctrl+Z revierte la marca.

Una **jugada importante** vuelve más a menudo en el entrenamiento: su posición se programa para un 95 % de
probabilidades de recordarla en lugar de un 90 %, y un error en ella la vuelve a preguntar el mismo día, dos horas
después de que la vuelva a acertar en la sesión. La marca se escribe en el PGN del repertorio como un comando del
comentario de la jugada, `[%imp]`, que otros programas pasan por alto y que RookStudio vuelve a leer. La estrella de
una fila marca su última jugada suya; una jugada anterior marcada como importante lleva una ★ detrás. En la página
Tablero, Ctrl+K *Marcar mi jugada como importante* marca la jugada que lleva a la posición mostrada cuando es suya en el
repertorio activo (*Mi jugada ya no es importante* le quita la marca).

**Entrenar desde aquí**, junto al árbol (debajo en una ventana estrecha, y en la pestaña *Entrenamiento*), entrena
desde la fila elegida:

- *Esta variante, 5 veces*: sus jugadas a lo largo de la variante que pasa por la fila, la primera elección de su
  repertorio donde su rival tiene varias respuestas, cinco veces seguidas (*Veces* lo cambia);
- *Toda la rama, una vez*: cada una de sus posiciones en la rama, una vez;
- *Primero sus jugadas importantes*: lo mismo, primero las marcadas con estrella.

*Iniciar · Intro · 25 preguntas* lo empieza en la página Tablero como una sesión del entrenamiento del repertorio: se le
pregunta su jugada, las jugadas de su rival se juegan siguiendo el árbol, Alt+H una pista, Espacio «No lo sé». Sus
respuestas cuentan en la repetición espaciada como las demás. Tab da al panel las teclas (↑ ↓ el modo, ← → las veces,
Intro empieza), Esc se las devuelve al árbol; un marco azul muestra qué parte las tiene.

Desde la página Tablero, Ctrl+K *Entrenar la línea desde aquí* en una posición de uno de sus repertorios abre su árbol
ahí, con *Esta variante, 5 veces* lista: Intro la empieza (*Entrenar toda la rama desde aquí* y *Entrenar primero las
jugadas importantes, desde aquí* eligen los otros modos). Después de que la estrella de la pestaña Árbol añada una
jugada, *Entrenar desde aquí* junto a su *Deshacer* hace lo mismo.

### Una partida al repertorio
<!-- en: a-game-into-the-repertoire c3151ba8 -->

**Alt+R** en la página Tablero pone la partida mostrada en un repertorio, en un panel sobre las pestañas. *Repertorio*
indica el repertorio en el que entra: el activo, o el primero suyo del bando con el que jugó en la partida (Ajustes ›
*Sus nombres*), o *Un repertorio nuevo para las blancas* o *para las negras*. *hasta* es su última jugada: al principio
la jugada en la que la partida deja la teoría de sus bases de datos, la primera jugada hecha en menos de 10 partidas de
sus árboles de aperturas (aquellos en los que se mide la cobertura, *Medida en*); sin árbol, la jugada 10. **−** y
**+**, los botones o las teclas, quitan una jugada o añaden una.

La *Vista previa* dice lo que añade antes de que cambie nada: «6…cxd4 7.cxd4 Nh6 8.Nc3: 4 posiciones más, sus jugadas
6…cxd4 y 7…Nh6, 2 respuestas preparadas». Las jugadas del bando del repertorio pasan a ser las suyas; las de su rival,
respuestas que prepara, junto a las que ya tiene. Donde su repertorio ya tiene otra jugada suya, la suya se queda: no se
toman la jugada de la partida ni las siguientes, y la vista previa lo dice en naranja («En 7…Nge7, usted juega
7…Nh6»). Una línea que termina en la jugada de su rival es un hueco, y la vista previa también lo dice.

*Añadir · Intro* lo añade al PGN del repertorio, cada jugada donde sus líneas llegan a su posición, sea cual sea el
orden de jugadas. **Ctrl+Z**, o *Deshacer*, lo revierte mientras se muestra el panel (un repertorio creado para ello se
quita); **Esc** cierra el panel. El botón derecho sobre una jugada de la notación, *Al repertorio hasta aquí*, lo abre
hasta esa jugada; también Ctrl+K *Añadir la partida al repertorio*. Solo una partida desde la posición inicial estándar
entra en un repertorio.

### Entrenar un repertorio
<!-- en: training-a-repertoire d0980d59 -->

Cada posición de un repertorio en la que le toca jugar, y en la que el repertorio tiene su jugada, es una posición que
entrenar. RookStudio se las pregunta una y otra vez, cada vez más espaciadas a medida que las sabe, con FSRS, la
repetición espaciada que usa Anki: una posición bien respondida vuelve a los pocos días, luego al cabo de semanas; una
que falla vuelve más tarde en la sesión, y luego al día siguiente (una jugada importante, el mismo día).

La tarjeta **Entrenar**, en la pestaña *Entrenamiento* de un repertorio en la página Aperturas, cuenta las posiciones
previstas para hoy, las nuevas de hoy, y las que sabe, previstas para más tarde. *Iniciar · N posiciones* (Intro)
pregunta las posiciones previstas y luego las nuevas de hoy; *Solo las nuevas* pregunta solo las nuevas. Las posiciones
nuevas llegan en el orden en que más las encuentran sus bases de datos, las más jugadas primero, 20 al día como máximo
(el botón de al lado, *20 al día*, lo cambia). Debajo: lo que vuelve mañana, en tres días y en una semana. *Entrenar
desde aquí*, bajo la tarjeta, entrena una variante o una rama del árbol del repertorio (consulte [El árbol del
repertorio y las jugadas importantes](#el-árbol-del-repertorio-y-las-jugadas-importantes)).

Una sesión ocupa la página Tablero, cuya columna pasa a ser la del entrenamiento; la partida que estaba en el tablero
espera entre las partidas recientes y vuelve después. RookStudio juega las jugadas de su rival siguiendo el repertorio
hasta cada posición, primero las que más juegan sus bases de datos donde el repertorio tiene varias. Haga su jugada en el
tablero, o escríbala (sus letras, luego Intro). Durante la pregunta, el árbol, los motores y sus notas se ocultan;
vuelven con la respuesta.

- **Alt+H**: la siguiente pista (consulte [Pistas, paso a paso](#pistas-paso-a-paso)): el momento (cuántas jugadas
  tiene aquí el repertorio), la idea, la pieza marcada con un círculo azul, la jugada (la H sola empieza una jugada del
  peón h).
- **Espacio**: «No lo sé», y se muestra la jugada.
- **Esc**: detener. Lo respondido se conserva; la siguiente sesión continúa con lo que aún esté pendiente.

Cada respuesta se califica sola, sin ningún botón que pulsar: correcta al primer intento, *bien*; correcta tras el
momento, la idea o la pieza de una pista, o tras más de 20 segundos, *difícil*; correcta después de mostrarse la jugada,
equivocada, o «No lo sé», *otra vez*. Una respuesta correcta muestra el
comentario del repertorio sobre la jugada y cuándo vuelve la posición; la siguiente llega con Intro, o sola tras un
segundo (el *…* de al lado lo cambia, y el ratón sobre la respuesta la retiene). Una equivocada muestra la jugada de su
repertorio en sus casillas, en verde: *Reintentar* (Intro) la vuelve a preguntar; *Ver el árbol aquí* muestra la
posición con la pestaña Árbol; *Añadir … al repertorio* hace de la jugada que hizo una segunda respuesta aceptada
ahí (Ctrl+Z la quita).

Al final: las cifras, las jugadas que falló (un clic muestra la posición, con la jugada de su repertorio) y *Repasar
ahora las … posiciones falladas*.

Los repasos se guardan en el perfil junto al repertorio (`Najdorf.training.json`, y `Najdorf.reviews.jsonl`, una línea
por respuesta): su PGN no cambia. Una jugada cambiada en el repertorio vuelve a hacer nueva su posición. Nada sale de la
máquina. Las posiciones pendientes cuentan en el repaso del día con los demás tipos (consulte [El repaso del
día](#el-repaso-del-día)); también Ctrl+K *Entrenar el repertorio*. Mientras se juega en directo en Lichess una de sus
partidas, el entrenamiento espera; las posiciones de la línea de una de sus partidas por correspondencia quedan fuera
hasta que termine.

### En sus líneas y posiciones seguidas
<!-- en: in-your-lines-and-followed-positions e76e07aa -->

La pestaña *En sus líneas* de un repertorio, junto a *Árbol*, *Cobertura* y *Entrenamiento*, lista las partidas
llegadas desde su última visita que pasaron por sus líneas, es decir, que jugaron ahí una de sus jugadas: una base de
datos importada, sus partidas de Lichess, una ronda guardada en *Retransmisiones*. Su etiqueta las cuenta. Se agrupan
por la línea del árbol en la que dejan sus líneas, con *Partidas* y *Dónde la dejan*:

- *un hueco*, en naranja: una jugada de su rival a la que no tiene respuesta, o tras la cual su línea termina sin su
  jugada;
- *preparada*: la jugada de su rival estaba en sus líneas, y el jugador de la partida de su bando tomó luego otro
  camino;
- *en sus líneas hasta el final*: las partidas siguieron la línea hasta su final; *hasta su última jugada*: terminaron
  en ella.

Los botones eligen la fuente: *Todas*, cada base de datos con partidas nuevas, y *Directo*, las partidas de las rondas
retransmitidas que sigue, a medida que se juegan. Un clic en una línea abre sus partidas en la lista de su base de
datos; un clic en *Dónde la dejan* muestra la posición en el Tablero, con el Árbol. Las partidas se miden en segundo
plano tras cada importación, sin ninguna red; *Cancelar* detiene una medición larga. Una visita de dos segundos o más
marca las partidas como vistas; *Volver a mostrar las últimas* muestra las llegadas desde la visita anterior. Una base
de datos que ninguna visita ha visto cuenta como nueva cuando se importó en las dos últimas semanas.

**Posiciones seguidas.** La campana de la pestaña Árbol de la página Tablero, o Ctrl+K *Seguir esta posición*, sigue la
posición mostrada; su botón derecho, o *Todas las posiciones de …* en la pestaña, sigue un repertorio entero. Cuando una
partida de una ronda retransmitida que sigue llega a una posición seguida, o deja las líneas de un repertorio que sigue,
un aviso en la esquina de la ventana lo dice («Lindqvist – Rossi acaba de jugar 6.Be2, una posición que sigue (Ronda
4)»): *Verlo* abre la partida en el Tablero en esa jugada, seguida en directo; con *Más tarde*, el mosaico de la
retransmisión conserva la partida marcada con una campana. Solo se leen las jugadas de las rondas que sigue: no se pide
nada más a Lichess. Durante una de sus partidas en directo en Lichess los avisos esperan a que termine, y no se da
ninguno sobre la posición de una de sus partidas en curso (juego limpio).

### Estudios de teoría
<!-- en: theory-studies 8ba97ca4 -->

La parte **Teoría** de la página Aperturas (junto a *Repertorios*, en la línea de su título) contiene sus estudios de
teoría: archivos PGN comentados, sus análisis o un libro en PGN, y estudios de Lichess. Sus notas se muestran en la
pestaña Árbol de la página Tablero, en cada posición que comentan, sea cual sea el orden de jugadas que lleve a ella.

*Añadir un PGN…*, o un PGN soltado en la página, añade un archivo: RookStudio lo lee donde está, en segundo plano, y lo
vuelve a leer solo cuando cambia en el disco. La teoría nunca escribe en él, y nada sale de la máquina. *Desde un
estudio de Lichess…* añade uno de sus estudios de Lichess leídos en esta máquina (consulte [Sus estudios de
Lichess](#sus-estudios-de-lichess)): se lee su copia en su perfil, y se vuelve a leer con el estudio.

Lo que pasa a ser una nota: cada posición comentada del archivo, variantes incluidas, con los comentarios antes y
después de la jugada, sus símbolos (!, ?!, ±…), una evaluación escrita (`[%eval]`) y sus flechas y casillas; el
comentario de una partida antes de su primera jugada es una nota sobre su inicio. Los comentarios del asistente no lo
son (consulte [Los comentarios del asistente](#los-comentarios-del-asistente)): tratan de la jugada de una partida, y el
asistente comenta cualquier posición cuando se le pide. Los comentarios de sus repertorios se muestran de la misma
manera, bajo sus nombres (*También los comentarios de sus repertorios*, bajo la lista).

Cada estudio muestra sus cifras: las posiciones con notas, los comentarios, los símbolos y las evaluaciones. *Mostrar
sus notas en el árbol* (activado al principio) las oculta, o las vuelve a mostrar. *Abrirlo en el Tablero* (Intro, o un
doble clic en la lista) abre allí sus partidas como copia: Ctrl+S guarda una partida en otro sitio, y el archivo se
queda como lo escribe su autor. *Quitarlo de la teoría* (Supr) deja el archivo donde está, y *Deshacer* lo vuelve a
poner. Un archivo que se ha movido lo indica, con *Buscarlo…*.

En la **pestaña Árbol**, la columna *Teoría* marca las jugadas que comentan sus estudios: sus símbolos, y cuántas notas
dicen más que un símbolo. Bajo las jugadas, **Lo que dicen sus estudios** lista las notas de la posición mostrada: la
fuente de cada una, dónde está (*tras 7.f4*, *en 7…Qb6*, o *encontrada por transposición* con sus propias jugadas
cuando llegan a la posición en otro orden), su texto y su línea, que un clic abre en el Tablero en su jugada. El ratón
sobre una nota de una jugada muestra la jugada como la flecha del árbol; sobre una nota acerca de la posición, sus
flechas y casillas en el tablero. En la pestaña **Notación**, *Teoría · 3* sobre las jugadas dice cuántas notas tiene
la posición, y lleva a la pestaña Árbol (Alt+3). Mientras se juega en directo en Lichess una de sus partidas, las notas
se ocultan con el árbol.

### El catálogo de aperturas
<!-- en: the-openings-catalogue 72f9fd45 -->

La parte **Catálogo** de la página Aperturas (junto a *Repertorios* y *Teoría*, en la línea de su título; Ctrl+K *El
catálogo de aperturas*) lista las 3.865 aperturas que nombra Lichess (su tabla, CC0), por familia, con sus nombres en
inglés tal como los escriben las cabeceras de las partidas.

A la izquierda, las familias, primero las que tienen más variantes con nombre, cada una con su número de variantes. Los
botones *Todas*, *A* … *E* conservan las familias con una línea de esa letra ECO. La búsqueda encima de ellas (Ctrl+F)
acepta palabras de un nombre (*french milner*, sin acentos ni apóstrofos si quiere), jugadas desde el inicio (*e4 e6 d4
d5*, numeradas o no), jugadas donde las pone su número (*3…c5 4.Nf3*), un código ECO o su comienzo (*C02*, *B9*), o
varias de estas cosas (*Sicilian Bb5*: las líneas de la Siciliana que juegan Bb5). Las familias listan entonces las que
encuentra, primero las que más, cada una con cuántas; Intro o ↓ va a las variantes encontradas, Esc la borra.

En el centro, las variantes de la familia elegida como un árbol: cada una bajo la variante de la que vienen sus jugadas
(Milner-Barry Gambit bajo Paulsen Attack, bajo Advance Variation), en el orden de sus códigos ECO, luego de sus jugadas.
Una fila da su código ECO, su nombre bajo el de su madre, sus jugadas tras las de su madre, y sus **partidas**: las de
sus bases de datos cuyo árbol de aperturas está construido (las que suma *Mis bases de datos* en la pestaña Árbol) que
llegan a la posición, por cualquier orden de jugadas, contadas en segundo plano. Sin una base de datos así la columna no
se muestra, y la parte lo dice con lo que construye una. La tabla nombra algunas posiciones según la variante en la que
están (Advance Variation en 3.e5, 3…c5, 4.c3 y 4…Nc6): son una variante, una fila. Durante una búsqueda, las variantes
encontradas se muestran con aquellas bajo las que están, en gris.

A la derecha, la variante elegida: su nombre, sus jugadas y su posición, y

- *En el Tablero* (Intro, o un doble clic en su fila): la posición y sus jugadas en la notación, con la pestaña Árbol
  abierta en ella; *Volver* regresa al catálogo;
- *Sus partidas (…) en la lista*: las partidas de sus bases de datos que llegan a ella, en la lista de la página Bases
  de datos (la base de datos elegida cuando varias tienen alguna);
- *Su informe de apertura* (consulte [El informe de apertura](#el-informe-de-apertura));
- *Al repertorio*: sus jugadas añadidas al repertorio activo, o, si no hay ninguno, a uno nuevo del bando que hace su
  última jugada; Ctrl+Z las quita.

Las teclas: ↑ ↓ eligen una familia, → (o Intro) la abre; ↑ ↓ eligen luego una variante, ← vuelve a las familias, Intro
muestra la variante en el Tablero. En Ctrl+K, *Apertura: …* encuentra cualquier apertura con nombre por sus palabras,
primero los nombres más cortos (*Milner*, luego Intro: el gambito de la Francesa en el Tablero).

El nombre de la apertura de la página Tablero se muestra bajo el tablero, a la derecha, y en la pestaña Árbol sobre las
jugadas, sea cual sea la fuente del árbol: la última posición de las jugadas de la partida que nombra la tabla (una
transposición también encuentra su nombre). Un clic la muestra en el catálogo.

## Proyectos de análisis
<!-- en: analysis-projects 38f83982 -->

Un proyecto de análisis deja una o varias posiciones a sus motores durante horas o días. Hacen crecer un árbol de
análisis de jugadas candidatas y respuestas, profundizan en las líneas que importan y guardan todo lo que encuentran; usted
recorre el árbol y lo dirige mientras crece. La página **Proyectos de análisis** está en la vista ya hecha *Análisis*
(Ctrl+3 cuando la añade: el Inicio la ofrece una vez, *Ahora no* deja sus vistas como están), en *Todo* y en Ctrl+K
*Proyectos de análisis*. Una cola de partidas y una búsqueda de novedades son dos tipos más (consulte [Una cola de
partidas](#una-cola-de-partidas) y [Novedades a lo largo de una línea](#novedades-a-lo-largo-de-una-línea)).

- **Un proyecto nuevo**: *Proyecto nuevo…*, o Ctrl+K *Analizar esta posición a fondo* desde el Tablero, abre su hoja en
  la página. Parte de la posición que muestra el Tablero, o de posiciones pegadas o leídas de un archivo (EPD o FEN, una
  por línea), cada una analizada entonces una vez y guardada, sin árbol. *Empezar* (Intro) lo inicia; Esc vuelve.
- **Ajustes ya hechos**: *Un vistazo* (10 minutos, 8 segundos por posición, un árbol estrecho), *Una noche* (8 horas, 15
  segundos, un árbol medio), *Una jugada por correspondencia* (hasta que lo detenga, 20 segundos o 28 medias jugadas),
  o *A medida*. *La forma del árbol* contiene el resto: la anchura, las alternativas como máximo para cada bando, el
  tiempo o la profundidad por posición, la longitud de las líneas, las jugadas temáticas siempre probadas donde son
  legales (*Nd5, g4*), los límites más allá de los cuales una línea está ganada o perdida y ya no se profundiza, y la
  comprobación de una jugada que parece mejor que todas, seguida enseguida seis medias jugadas más allá.
- **El lado preferido**: el bando que prepara. El árbol busca entonces su mejor jugada contra toda respuesta sensata,
  muchas menos posiciones para la misma confianza. Elegir un repertorio lo fija y pone las jugadas del repertorio en el
  árbol.
- **Lo que el árbol sabe desde el principio**: sus análisis guardados, las evaluaciones de Lichess sin conexión (dónde
  profundizar primero, nunca un valor; consulte [Las evaluaciones de Lichess, sin
  conexión](#las-evaluaciones-de-lichess-sin-conexión)), las jugadas de sus bases (primero las de los jugadores más
  fuertes), las tablas de finales (una línea que llega a sus piezas toma su resultado exacto) y las jugadas del
  repertorio. Si lo marca, también las jugadas de las personas, del explorador de Lichess (sus jugadores con 2000 o
  más): necesita su cuenta vinculada y pide una posición a la vez, primero las respuestas que sus rivales jugarán de
  verdad. Cada respuesta se guarda en el disco; no se pide nada mientras usted juega una partida en directo, ni para una
  posición de sus partidas en curso.
- **Los motores**: uno o varios de su biblioteca, aquí o en una máquina (consulte [Máquinas](#máquinas)), cada uno en
  tantas copias de tantos hilos. Cuando dos motores valoran una posición con más de 0,25 de diferencia, la posición se
  vuelve una tarea.
- **Los núcleos**: un proyecto comparte los núcleos que dejan los torneos y el Tablero con sus otros proyectos en
  marcha, según su parte. Un torneo que empieza va primero, y el proyecto sigue después.

La página muestra los proyectos a la izquierda, el árbol del elegido en el centro y su cola a la derecha.

- **El árbol**: el tablero de la posición que mira (el lado preferido abajo), las jugadas que el árbol tiene ahí con
  *Minimax* (lo que vale la jugada una vez jugadas las mejores respuestas que conoce el árbol), *Motor aquí* (la
  búsqueda de su posición sola), las posiciones de su rama, la opinión de cada motor, *Humanos* (la parte de la jugada
  en las partidas jugadas ahí: la respuesta del explorador de Lichess cuando está guardada, si no sus bases) y sus
  marcas. Las puntuaciones son las de las blancas. ↑ ↓ eligen una jugada, → o un doble clic entra en ella, ← vuelve; los
  botones sobre el tablero llevan a cualquier jugada de la línea.
- **Dirigir**: *Seguir* (S) solo analiza esa jugada en su posición, *Excluir* (E) ya no la analiza. Las jugadas hechas
  en el tablero se unen a la línea; *Analizar estas posiciones* (Intro) las manda al principio de la cola. *Una
  alternativa aquí*, *Jugar 10 jugadas desde aquí*, *Análisis infinito aquí* (hasta *Terminar* en la cola), *Hacerla
  raíz* (el tiempo del proyecto repartido entre sus raíces) y *Marcar…* (crítica, interesante, buena, dudosa, con su
  nota).
- **La cola**: la etapa (buscar alternativas o prolongar las líneas), las tareas como cuadrados (hechas en gris, en
  marcha en azul, pedidas por usted en naranja, en espera en claro), la posición, el motor y la línea de una tarea con un
  clic, con *Terminar*, *Quitar* y *Ver la posición*, y el tiempo que aún necesita la etapa. Cada tarea terminada se
  escribe en el disco al instante: un fallo o un corte de luz no hace perder nada, y el proyecto sigue donde estaba.
- **Exportar…**: la mejor línea en el Tablero (F4, como variante de la partida del Tablero cuando muestra la posición),
  al repertorio del proyecto, un libro Polyglot de las jugadas del árbol (en la carpeta `books` del perfil), un archivo
  EPD de sus posiciones con sus valores.

Toda búsqueda lo bastante profunda se guarda, también la del Tablero (20 medias jugadas o más): la pestaña Análisis dice
*Ya analizada* cuando una posición vuelve con cualquier orden de jugadas, con *Insertar la línea*, y la pestaña Árbol
gana una columna *Las suyas* con lo que vale cada jugada en sus análisis guardados. Se guardan en la carpeta
`kept-analyses` del perfil.

Juego limpio: un proyecto cuyo árbol llega a la posición de una de sus partidas en curso en Lichess espera a que esa
partida termine, con su árbol oculto mientras tanto; mientras usted juega una partida en directo, todos los proyectos
esperan y ninguno muestra su árbol.

### Una cola de partidas
<!-- en: a-queue-of-games 742b360f -->

Una cola deja partidas a sus motores durante una noche, como un tipo más de proyecto de análisis. En una lista de
partidas, Ctrl+K *Analizar estas partidas…* toma las partidas elegidas, o si no la lista tal como está filtrada; en el
Tablero, *Añadir la partida a la cola de análisis* añade la partida mostrada. La cola se abre en la página Proyectos de
análisis, en pausa: elija cuánto tiempo se busca cada posición, y luego *Empezar* (Intro).

Cada partida recibe la revisión que le da a mano el Tablero (Alt+G): las mismas pasadas en nodos, en un hilo cada una,
con la tabla hash vacía, hasta los nodos elegidos para la última pasada (320.000, 1,28 M, 5,12 M o 20,5 M por
posición, cada uno con su tiempo estimado). Se revisan unas cuantas partidas a la vez, según los núcleos. La tabla
muestra el estado de cada partida (en espera, su pasada en curso, hecha con la precisión de cada bando, saltada,
fallida), *Saltar* y *Reiniciar*; un doble clic abre una partida en el Tablero con su revisión. Cada pasada hecha se
guarda en el perfil, para que una cola siga donde estaba tras un reinicio. Espera mientras el análisis del Tablero está
en marcha, cede primero sus núcleos a un torneo, y se detiene durante una partida en directo; la página Inicio la
muestra en *En curso*.

Cuando está marcado, *En las partidas de la base de datos* escribe las evaluaciones ([%eval]) y la anotación, con los
ajustes de *Anotar la partida*, en las partidas de su base de datos a medida que se terminan, con una versión de la
base de datos tomada antes de la primera (Bases de datos › Versiones la devuelve). *Vista previa* abre en el Tablero la
primera partida hecha, anotada, sin escribir nada.

### Novedades a lo largo de una línea
<!-- en: novelties-along-a-line 7332ef18 -->

Una novedad es una buena jugada que sus bases de datos han visto rara vez o nunca; otros programas la llaman TN, una
novedad teórica. Buscarlas es un tipo más de proyecto de análisis. Ctrl+K *Buscar novedades a lo largo de esta línea*
toma la línea del Tablero hasta la posición que muestra; en la página Aperturas, el botón derecho sobre una fila del
árbol de un repertorio (*Buscar novedades en esta rama*, también en Ctrl+K) toma cada una de sus posiciones en su rama;
la página Proyectos de análisis también tiene *Buscar novedades…*. Se abre una hoja en la página:

- *La línea*, o *La rama*: las posiciones en las que juega su bando a lo largo de ella, desde la jugada 4 al principio
  (todas las buenas jugadas anteriores se han jugado; − y + mueven la primera), y *Su bando* para una línea del
  Tablero.
- *Una buena jugada*: a menos de 0,30 de la mejor. Un motor de su biblioteca busca juntas las seis mejores jugadas de
  cada posición (MultiPV 6).
- *Rara*: jugada en 5 partidas como máximo en sus bases de datos con árbol de aperturas. Marcado, *Y el explorador de
  Lichess* cuenta también las partidas de los jugadores de Lichess con 2000 o más: necesita su cuenta vinculada, cada
  posición se pide una vez y la respuesta se guarda en el disco.
- *El tiempo*: *profundidad 24 · ~1 min por posición*, o *una noche, la rama*: ocho horas repartidas entre las
  posiciones, de un minuto a media hora cada una. Al final de la noche la búsqueda se pone en pausa; *Reanudar*
  continúa.

← → eligen el tiempo, Intro empieza, Esc vuelve. Sin motor, la hoja lo dice y *Motores populares…* abre la lista de la
página Motores; la hoja sigue abierta mientras tanto.

La búsqueda funciona en segundo plano, en los núcleos que tienen los proyectos de análisis (una búsqueda en marcha
cuenta como un proyecto más); la página Inicio la muestra en *En curso* con su progreso y *Pausa*. Cada posición buscada
se guarda enseguida, en el perfil, para que una búsqueda siga donde estaba tras un reinicio, y en sus análisis
guardados: la pestaña Árbol del Tablero muestra lo que vale cada jugada en su columna *Las suyas*. No se busca nada
mientras usted juega una partida en directo, ni mientras una de sus partidas en curso está en una de sus posiciones.
Nada sale de la máquina salvo si *Y el explorador de Lichess* está marcado.

Cada posición se convierte en una tarjeta cuando termina su búsqueda: *Tras 3…c5, jugada 4 de las blancas*, y la jugada
de las partidas con su valor y sus partidas (*la jugada de las partidas: 4.c3, +0.27, 466 partidas*). Cuando dos
posiciones se leerían igual, sus títulos dan sus últimas jugadas hasta que difieren (*Tras 6.Bd3 cxd4 7.cxd4*), y la
descripción emergente de un título da la línea entera. Debajo, las candidatas: su valor (el de las blancas, juegue quien
juegue), sus partidas (*nunca jugada*, o cuántas) y a qué distancia están de la mejor (*a 0.22 de la mejor*). También
se lista una jugada rara hasta el doble de lejos, *fuera de la ventana, se conserva como referencia*. ↑ ↓ eligen una
candidata, y luego:

- *En el Tablero* (Intro): la posición con la jugada y la línea del motor tras ella, en una partida propia, con el
  Árbol al lado.
- *Al repertorio, como variante* (R): al repertorio de la rama, si no al activo de su bando, si no al primero de su
  bando (uno nuevo cuando no hay ninguno), donde sus líneas llegan a la posición por cualquier orden de jugadas, o si no
  con las jugadas anteriores. Ctrl+Z la revierte.
- *Profundizar esta candidata* (D): la jugada buscada sola, seis medias jugadas más a fondo, con su continuación, antes
  que las posiciones que quedan; la tarjeta dice entonces *buscada más tiempo: +0.05 a profundidad 30* y la línea.

Espacio pone en pausa y reanuda la búsqueda; *Eliminar…* la quita, y los análisis que hizo siguen guardados.

## La página Entrenamiento
<!-- en: the-training-page f8ae50c7 -->

La página **Entrenamiento** reúne lo que vuelve hoy, y luego los ejercicios por tipo. Está en la barra lateral entre
Aperturas y Lichess, en las vistas *Estudio* y *Todo*. Una vista que creó antes no cambia sola: la página Inicio
ofrece una vez añadir la página a la vista mostrada (*Añadirla a …*, o *Ahora no*), y mientras tanto Ctrl+K
*Entrenamiento* lleva allí.

Su título tiene diez partes: **Hoy** (el repaso del día, los tipos de ejercicios, los ejercicios que iniciar),
**Cursos** (partidas comentadas que preguntan qué jugaría usted, y las lecciones de finales, consulte
[Cursos](#cursos)), **Ejercicios** (la misma elección de ejercicios, la base de datos de Lichess guardada en su disco,
sus resultados por tema), **Cálculo** (sus jugadas candidatas y sus líneas enteras, consulte [Cálculo](#cálculo)),
**Colecciones** (sus propios ejercicios, consulte [Colecciones de ejercicios](#colecciones-de-ejercicios), y los
extraídos de las partidas de una base de datos, consulte [Ejercicios de una base de
datos](#ejercicios-de-una-base-de-datos)), **Mis errores** (consulte [Sus errores como
ejercicios](#sus-errores-como-ejercicios)), **Adivinar las jugadas** (consulte [Adivinar las
jugadas](#adivinar-las-jugadas)), **Finales** (consulte [Finales contra las tablas](#finales-contra-las-tablas) y
[Mates](#mates)), **Visión** (consulte [Visión del tablero](#visión-del-tablero)) y **Logros** (hitos que abarcan
todos los tipos, consulte [Logros](#logros)). Una tarjeta para cada tipo de ejercicio lleva a su parte; *Jugar una
posición*, tras la tarjeta de *Adivinar las jugadas*, lleva la posición de la página Tablero a la página Jugar, para
jugarla contra un motor con un objetivo (consulte [Jugar una posición](#jugar-una-posición)). Todos los ejercicios dan
sus pistas de la misma manera (consulte [Pistas, paso a paso](#pistas-paso-a-paso)). Todo funciona sin conexión; lo que
va a Lichess se indica donde lo elige.

### El repaso del día
<!-- en: the-days-review 7a6b13a2 -->

*Por repasar hoy* cuenta lo que cada tipo de entrenamiento tiene pendiente hoy, cada uno con su repetición espaciada
(FSRS), en una sola cola: los errores de sus partidas (consulte [Sus errores como
ejercicios](#sus-errores-como-ejercicios)), con las jugadas falladas en una visita guiada, las jugadas de *Adivinar las
jugadas* que se quedaron sin punto y las tácticas que un motor le dejó y usted falló (consulte [Tácticas por
encontrar](#tácticas-por-encontrar)), las posiciones de sus repertorios (su entrenamiento sigue en la página Aperturas,
consulte [Entrenar un repertorio](#entrenar-un-repertorio)), los ejercicios y los finales que falló, las preguntas de
los cursos que falló (consulte [Cursos](#cursos)), las posiciones en las que una partida jugada con un objetivo salió
mal (consulte [Jugar una posición](#jugar-una-posición)) y los ejercicios de cálculo que falló (consulte
[Cálculo](#cálculo)). *Repasar todo* (Intro) los toma uno tras otro en la página Tablero: sus errores pendientes, las
posiciones pendientes de cada repertorio, los ejercicios por repasar, los finales, las preguntas de los cursos, los
momentos de las posiciones jugadas, y luego los ejercicios de cálculo. Al final de cada tipo, *Siguiente: …* (Intro)
continúa y *Volver a la página Entrenamiento* (Esc) se detiene ahí; lo respondido se conserva. Junto al botón, el tiempo
que debería llevar, según el ritmo de sus respuestas; debajo, lo que vuelve mañana y en tres días. Cuando hay errores,
ejercicios o ejercicios de cálculo pendientes junto con otros tipos, *Solo mis errores*, *Solo los ejercicios* y *Solo
los ejercicios de cálculo* los repasan por separado.

*En curso*, en la página Inicio, tiene la misma cifra (*35 por repasar hoy · Repasar todo*), y un clic lo repasa todo;
también Ctrl+K *Repasar todo*.

### Pistas, paso a paso
<!-- en: hints-one-step-at-a-time ee946a99 -->

Un ejercicio que ofrece una pista la da como una escalera de cuatro pasos: **el momento**, lo crítica que es la posición
(*Su rival acaba de equivocarse: una jugada gana de forma decisiva.*, *Solo una jugada conserva la ventaja.*, *Hay un
mate en 2 jugadas.*); **la idea** (*Un ataque doble, con jaque.*); **la pieza**, con su casilla marcada con un círculo
azul en el tablero; **la jugada**, con sus dos casillas en azul (en un final y en una partida contra un motor, una
flecha verde). Alt+H, el botón (*Una pista · Alt+H*) o Ctrl+K *La siguiente pista* sube un paso; el botón nombra
entonces lo que da el siguiente (*Otra vez · Alt+H (la idea)*), y en lo alto de la escalera dice *Jugada mostrada*. Los
pasos mostrados se quedan en la columna, los que faltan solo con su título, en gris; debajo, lo que cuestan los pasos
siguientes. Un paso sin nada que decir se salta. La H sola empieza una jugada del peón h: la pista está bajo Alt.

Los pasos salen de lo que sabe cada ejercicio, nunca de un modelo de lenguaje: los temas de Lichess de un ejercicio, y
la captura que no hay que devolver enseguida, si no los hechos del comentario de su solución; la revisión de un error
(lo que costó su jugada en la partida, los hechos de la mejor línea de la revisión, si no su tipo en *En qué trabajar*);
las jugadas de un repertorio (cuántas tiene ahí, una jugada importante indicada, los hechos de la jugada, si no su nota
cuando no nombra la jugada); el veredicto de las tablas y cuántas jugadas lo mantienen, y luego la idea propia del
final; las líneas del motor de análisis, un segundo de búsqueda en un hilo, en una partida contra un motor y al adivinar
las jugadas.

Lo que cuestan los pasos depende del ejercicio:

- **Ejercicios y colecciones**: tras el momento o la idea, un ejercicio que resuelve cuenta como resuelto pero difícil,
  y su rating no sube (en una tanda de Lichess, su respuesta va sin puntuar); tras la pieza o la jugada, queda fallado.
  En el repaso del día, resuelto tras el momento o la idea, se califica *difícil*. Las carreras no tienen pista.
- **Woodpecker**: el momento y la idea dejan el ejercicio como acertado en el ciclo; la pieza y la jugada lo dejan
  fallado.
- **Sus errores y el entrenamiento de un repertorio**: el momento, la idea y la pieza hacen la respuesta *difícil*; la
  jugada la hace *otra vez*, y vuelve pronto.
- **Finales**: no hay paso de la pieza, ya que la jugada es la de las tablas; el momento y la idea son gratis, y la
  jugada hace que el final ya no cuente como hecho sin ayuda.
- **Una partida contra un motor**: tres pistas por partida; una posición donde abre la escalera cuenta como una, suba
  los pasos que suba en ella, y se escribe en la partida.
- **Adivinar las jugadas y los cursos**: un punto menos de los puntos de la jugada por cada paso mostrado, nunca por
  debajo de cero.
- **Cálculo**: solo el momento y la idea, nunca la pieza ni la jugada; cada uno quita un punto del total.

No se da ninguna pista mientras se juega en directo en Lichess una de sus partidas.

### Cursos
<!-- en: courses c23a50f8 -->

La parte **Cursos** convierte una partida comentada en una lección: la partida avanza con los comentarios y las
variantes de su comentarista, y se detiene en sus momentos para preguntar *¿Qué jugaría usted?* No juzga ningún motor:
se acepta cualquier jugada legal, y luego se muestran la jugada de la partida y lo que el comentarista dice de ella.

**Lo que hay.** *En curso* lista las partidas empezadas, la última primero, cada una con sus preguntas respondidas y sus
puntos (*4 preguntas de 9 · 6 puntos de 18*) y cuándo se jugó por última vez: *Reanudar* (Intro, para la última)
continúa donde se detuvo, *Volver a preguntar las falladas* hace de nuevo las preguntas falladas de una partida
terminada. *Incluidos con RookStudio* tiene tres libros de dominio público, con sus jugadas comprobadas, sus variantes
pasadas a notación algebraica y sus textos en inglés: *Morphy's Games of Chess*, comentado por Löwenthal (1860), *Chess
Fundamentals* de Capablanca (1921) y *Common Sense in Chess* de Lasker (1896); un clic continúa con la primera partida
no hecha. *Las lecciones de finales* explican una a una las posiciones de los dieciocho finales de la parte Finales,
tres partidas por lección, que luego se juegan allí contra las tablas; cada final de esa parte tiene su enlace *lección
›*. *Sus partidas comentadas*: *Un archivo o una base de datos…* estudia un archivo PGN (todas sus partidas, en orden),
una partida de una base de datos (el clic derecho sobre ella en la lista de partidas, *Estudiar como curso*) o la
partida de la página Tablero (Ctrl+K *Estudiar como curso*). La tarjeta de la parte Hoy reanuda el último curso
empezado.

**Dónde se detiene.** *Se detiene*: *en los momentos del comentarista* (una jugada de la partida con un comentario, un
símbolo !, ?, !!, ??, !? o ?!, una variante en su lugar, o una pregunta de su autor, consulte [Una pregunta suya en la
notación](#una-pregunta-suya-en-la-notación)), *en cada jugada de las blancas*, *en cada jugada de las negras*, o *solo
en las preguntas del autor*, que propone una partida con preguntas de su autor. Los comentarios del asistente no son los
de ningún comentarista. *Reloj*: *ninguno*, o *2 minutos por pregunta*; una pregunta del autor con reloj propio lo
conserva, y una pregunta cuyo tiempo se agota cuenta como fallada. Cambiadas durante un curso, las opciones valen para
sus partidas; en la parte, para los cursos siguientes.

**Una pregunta** ocupa la página Tablero, cuya columna pasa a ser la del curso, como hacen los ejercicios. La columna
lee las jugadas desde la última pregunta con sus comentarios (← y → las recorren en el tablero, Fin vuelve a la
pregunta, un clic en una jugada muestra su posición), y luego pregunta *¿Qué jugaría usted?*, con el bando que juega y
los puntos. Haga su jugada en el tablero, o escríbala. La jugada de la partida vale todos los puntos de la pregunta (2,
salvo que su autor diga otra cosa); la primera jugada de una de las variantes del comentarista en su lugar, la mitad
(redondeada hacia abajo), salvo que esté marcada ? o ??; cualquier otra jugada, nada. Una pista (Alt+H) da primero la
pista del autor cuando la pregunta la tiene, y luego la idea, la pieza y la jugada (consulte [Pistas, paso a
paso](#pistas-paso-a-paso)), cada una con un punto menos. El motor, el árbol y sus notas se ocultan durante la pregunta.

**La respuesta**: su jugada y la de la partida, los puntos, y lo que el comentarista dice de la jugada de la partida (el
texto de la solución del autor en su lugar). Cuando su jugada está en las variantes del comentarista, la columna lo
dice, y si está marcada como error; si no, *El comentarista no dice nada de su jugada*: se queda en el tablero en
naranja mientras la partida continúa con la suya, y *La jugada de la partida en el tablero* muestra esta. Bajo *Las
variantes del comentarista aquí:*, *Jugarla* juega cada una en el tablero, y ← y → la recorren. *Siguiente* (Intro)
continúa; *Volver a preguntar* hace la pregunta una vez más, para practicar, y se conservan los puntos de su primera
respuesta; Esc detiene, y lo respondido se conserva.

Al final de la partida: sus puntos, una tabla de sus preguntas con sus respuestas, sus puntos y sus pistas, y *Repasar
las 3 preguntas falladas* (tantas como falladas); *La partida siguiente* (Intro) cuando el curso tiene más. Una pregunta
que se queda sin punto vuelve en el repaso del día (consulte [El repaso del día](#el-repaso-del-día)), calificada según
sus puntos cuando se pregunta de nuevo: todos, *bien*; algunos, *difícil*; ninguno, *otra vez*. El progreso de cada
partida se guarda en la carpeta `courses` del perfil, un archivo por partida con su PGN, para que se reanude incluso sin
su origen; nada sale de la máquina. Ctrl+K tiene *Cursos*, *Estudiar como curso*, *Reanudar el curso: …*, *Lección de
finales: Lucena* y las demás lecciones, *Curso: …* para cada libro, y *Curso: un archivo PGN…*.

### Una pregunta suya en la notación
<!-- en: a-question-of-yours-in-the-notation e9fc7cb1 -->

En el Tablero de estudio, el clic derecho en una jugada de la partida (no de una variante) ofrece *Hacer una pregunta
aquí…*, o *Editar la pregunta…* cuando ya tiene una; también Ctrl+K. La jugada se convierte en una pregunta cuando la
partida se estudia como curso. Un recuadro bajo las jugadas da sus *Puntos* (2 de entrada, 99 como máximo); una *Pista
(cuesta un punto)*, mostrada antes de los pasos de la escalera; un *Texto de la solución*, mostrado tras la respuesta en
lugar del comentario de la jugada (vacío, el comentario es la solución); un *Reloj (segundos)* (vacío, el reloj del
curso, si lo hay). *Conservar* (Intro) la escribe, *Cancelar* (Esc) deja la jugada como estaba, *Quitar la pregunta*
(Supr, mientras no se escribe en ningún campo) la quita; Ctrl+Z deshace cada una de estas acciones. Un «?» azul delante
de la jugada la marca en la notación.

La pregunta se escribe en el comentario de la jugada, como `[%rs question 2 "The king is weak" time=60]`: los puntos, la
pista, y luego el texto de la solución (`solution="…"`) y el reloj, en cualquier orden. Otro programa la conserva en el
comentario, o la deja fuera; el PGN sigue siendo legible. Una partida con preguntas suyas propone *solo en las preguntas
del autor* cuando se estudia como curso (Ctrl+K *Estudiar como curso · las preguntas del autor*).

### Ejercicios
<!-- en: puzzles 51014db4 -->

Lichess publica cada mes sus ejercicios como base de datos (database.lichess.org, CC0): 6.193.530 ejercicios en
noviembre de 2026, cada uno con su rating, sus temas y, antes de la jugada 20, su apertura. RookStudio la guarda en su
disco y le da ejercicios de ella sin red.

**La base de datos.** *Descargar* trae el archivo (unos 295 MB) y lo lee a medida que llega en un almacén de unos 293 MB
en el perfil; el archivo en sí no se guarda. Una descarga interrumpida (*Cancelar*, la red, el programa cerrado)
continúa desde donde se detuvo: *Continuar*, o *Empezar de nuevo*. *Un archivo ya descargado…* lee en su lugar
`lichess_db_puzzle.csv.zst` de su disco. Una vez allí: *Actualizar* pregunta a database.lichess.org la fecha de su
archivo y lee uno más reciente mientras los ejercicios guardados siguen disponibles; *Quitar los ejercicios* libera el
disco (su rating, sus resultados y sus ejercicios por repasar se quedan, guardados aparte). Nada sale de la máquina
salvo la petición del archivo.

**La elección.** *Sin conexión* (la base de datos) o *En línea* (su cuenta de Lichess, consulte [Los ejercicios de
Lichess en línea](#los-ejercicios-de-lichess-en-línea)); un tema entre los primeros ofrecidos, cada uno con la
frecuencia con la que lo resuelve al primer intento, o entre *Todos los temas…*, que lista cada tema y cada apertura
con sus ejercicios (escriba unas letras para encontrar uno); y una dificultad, uno de los cinco niveles de Lichess: *Muy
fácil* (600 puntos por debajo de su rating), *Más fácil* (300 por debajo), *Su rating*, *Más difícil* (300 por encima),
*Muy difícil* (600 por encima). *Iniciar · 20 ejercicios* (Intro) empieza una serie cerca del rating elegido, nunca con
un ejercicio que ya haya visto; Ctrl+K tiene *Ejercicios: Ataque doble* y los demás temas, que inician una serie al
momento. La elección se guarda para la próxima vez. *Cómo* da una serie, una carrera (consulte [Carreras](#carreras)) o
ciclos Woodpecker (consulte [Woodpecker](#woodpecker)); *De dónde* *Una colección* toma sus propios ejercicios (consulte
[Colecciones de ejercicios](#colecciones-de-ejercicios)).

**Un rango de ratings.** Sin conexión, *Rango…* le deja elegir usted mismo el rating de los ejercicios, sea cual sea el
suyo: de 1400 a 1600, por ejemplo. Su control deslizante va de 400 (y menos) a 3000 (y más) de 50 en 50 puntos; detrás,
los ejercicios del tema elegido según su rating, con el rating de usted en línea discontinua. Arrastre un extremo, o
dele el foco (Tab, o un clic) y muévalo con ←/→ (50 puntos) o Re Pág/Av Pág (200); Intro o un doble clic permite escribirlo
exactamente. La línea de debajo dice cuántos ejercicios del rango no ha visto nunca. Una serie los toma al azar de todo
el rango y nunca de fuera: cuando tiene menos de 20, la serie es más corta, y la línea lo dice antes de empezar. Estos
ejercicios cuentan para su rating como los demás. En Ctrl+K, un rango escrito después del tema inicia una serie al
momento: «ejercicios ataque doble 1400-1600», «ejercicios 1800-2000». En línea, Lichess solo conoce sus cinco niveles:
un rango elegido sin conexión pide *Su rating* allí, y se mantiene para los ejercicios sin conexión.

**Una serie** ocupa la página Tablero, cuya columna pasa a ser la del ejercicio, como hace el entrenamiento de los
repertorios; la partida del tablero espera entre las partidas recientes y vuelve después. El tablero muestra la posición
desde su lado, con la jugada del rival recién hecha en verde claro. Haga su jugada en el tablero, o escríbala (sus
letras, luego Intro); RookStudio hace las respuestas del rival, el resto de la solución. Durante la pregunta, el motor,
el árbol y sus notas se ocultan, y también los temas del ejercicio.

- **Alt+H**: la siguiente pista (consulte [Pistas, paso a paso](#pistas-paso-a-paso)); tras el momento o la idea, el
  ejercicio resuelto cuenta como difícil y deja su rating como está; tras la pieza (su casilla marcada con un círculo
  azul) o la jugada, cuenta como fallado.
- **Espacio**: «No lo sé»; se muestra la solución y el ejercicio cuenta como fallado.
- **Esc**: detener; lo respondido se conserva.

Correcto: la solución en jugadas, el cambio de su rating y los temas del ejercicio; *Siguiente* llega con Intro, o por
sí solo tras un segundo (el ajuste del entrenamiento de los repertorios); *Analizar aquí* (Alt+A) pone el motor en la
posición; *La partida en lichess.org* abre la partida de la que viene el ejercicio. Cualquier jugada que da mate es
correcta, como en Lichess. Incorrecto: su jugada en naranja y la primera jugada de la solución como flecha verde;
*Reintentar* (Intro) lo vuelve a jugar, sin volver a contar; *La solución jugada a jugada* (→) la juega una jugada cada
vez; *Siguiente* continúa.

Al final: los ejercicios resueltos al primer intento, los fallados, el cambio de su rating, y la lista de los fallados
(un clic muestra la posición con la solución); *Repasar los 3 ahora* (tantos como fallados) los vuelve a preguntar sin
contar, y *Volver a la página Entrenamiento* sale.

**Su rating** es el propio de RookStudio, calculado con Glicko-2 como calcula Lichess sus ratings de ejercicios: un
ejercicio resuelto al primer intento, sin pista, se gana frente al rating del ejercicio; resuelto tras el momento o la
idea de una pista, deja el rating como está. Parte de su rating de ejercicios de Lichess cuando su cuenta está
vinculada, si no de 1500, y se mueve deprisa mientras es nuevo; los resultados de los ejercicios sin conexión no pueden
volver a Lichess. *Sus ejercicios*, la última tarjeta de la parte
Ejercicios, dice cómo le va en un periodo (consulte [Sus ejercicios](#sus-ejercicios)).

Un ejercicio que falla pasa a ser una tarjeta del repaso del día: vuelve mañana, y luego cada vez más espaciado cada
vez que lo resuelve; fallado de nuevo, más tarde en la misma serie, y luego al día siguiente. Todo ello se guarda en la
carpeta `puzzles` del perfil (`rating.json`, `results.jsonl` con una línea por ejercicio, `review.json`), y la base de
datos en `lichess-puzzles`.

### Los ejercicios de Lichess en línea
<!-- en: lichess-puzzles-online 299a9a40 -->

*En línea* da ejercicios de su cuenta de Lichess: ejercicios que nunca vio, a su rating de Lichess, cuyos resultados
vuelven a Lichess. Necesita su cuenta vinculada (consulte [Vincular su cuenta](#vincular-su-cuenta)); la primera vez,
Lichess pide dos permisos más, *puzzle:read* y *puzzle:write*: *Autorizar en Lichess…* abre su página, su cuenta sigue
vinculada mientras tanto, y el token que sustituye se revoca.

*Pedir una tanda · 50 ejercicios* pide a Lichess cincuenta ejercicios del tema y la dificultad elegidos. La tanda se
guarda en su disco: también se resuelve sin conexión, en tantas series como quiera (*Reanudar · quedan N*). *Por puntos*
o *Sin puntuar, para probar* se envía con cada respuesta; un ejercicio resuelto tras el momento o la idea de una pista
va sin puntuar. Al final de la tanda, sus respuestas van a Lichess en una sola petición; su rating de Lichess se mueve
entonces, y la página dice cuándo se aceptaron las últimas respuestas. Lichess pide a los programas que no descarguen su
colección con estas peticiones: para eso está la base de datos.

**Varios temas.** Cada tema conserva su propia tanda, diez como máximo: elija otro tema y pida su tanda, las demás le
esperan. *Sus tandas* las muestra todas, cada una con lo hecho, *Reanudar* y *Enviar N respuestas*, que no espera al
final de la tanda: su rating se mueve entonces, y la tanda continúa. A una tanda terminada no le sigue otra por sí sola:
*Pedir otra tanda* la solicita. La cruz (o Supr) abandona una tanda, tras confirmarlo; antes se envían sus respuestas.
En Ctrl+K, «Ejercicios de Lichess: ataque doble» retoma la tanda de ese tema, y «Enviar mis respuestas a Lichess» envía
las de todas las tandas.

Cuando Lichess no puede aceptar las respuestas, se quedan en el disco, indicando lo que hay que hacer: demasiadas
peticiones (429), se vuelven a enviar solas un minuto después, aunque RookStudio se haya cerrado mientras tanto; la red
caída, se vuelven a enviar un minuto después; el token rechazado, se envían cuando la cuenta vuelve a estar vinculada.
*Reintentar ahora* no espera. Lo que sale de la máquina: la tanda pedida (su tema o su apertura, su dificultad), y luego
el id de cada ejercicio con correcto o incorrecto, por puntos o no.

### Sus ejercicios
<!-- en: your-puzzles ccf626dc -->

La última tarjeta de la parte Ejercicios dice cómo le va con los ejercicios, a partir de sus respuestas guardadas en el
perfil, calculado en su equipo: nada sale de él.

- **El periodo**: *Hoy* (desde las 4 de la mañana, cuando empieza el día de entrenamiento), *7 días*, *30 días*, *90
  días* o *Todo*; primero 30 días, y su elección se guarda.
- **Las cifras**: los ejercicios jugados; la parte acertada al primer intento; el rendimiento, el rating con el que se
  esperaban esas respuestas frente a los ratings de los ejercicios, como el rendimiento de un torneo, dicho respecto a
  su rating (ninguno con menos de 5 ejercicios; todo acertado o todo fallado, 400 por encima del más difícil o por
  debajo del más fácil); su rating, su cambio y su curva en el periodo; los ejercicios del repaso del día, que un clic
  abre.
- **Por trabajar, puntos fuertes**: los temas con 5 ejercicios o más en el periodo, clasificados por su rendimiento. Por
  debajo de su rating, el más bajo primero, están por trabajar; por encima, el más alto primero, son sus puntos fuertes;
  cinco de cada. Cada barra va de su rating, la línea del medio, al rendimiento del tema, 300 puntos en sus extremos.
  Los temas que dicen la longitud de un ejercicio, su evaluación o su origen (*Ejercicio corto*, *Aplastante*, *Partidas
  de maestros*…) no se clasifican. Un clic en un tema lo elige en el bloque de arriba para su próxima serie, con su
  dificultad y su modo; Intro la empieza. *Por apertura* clasifica igual las familias de aperturas; un ejercicio tomado
  después de la jugada 20 no tiene.
- **Todos los temas**: cada tema del periodo en una tabla, ordenada con un clic en una columna; en gris, los que tienen
  menos de 5 ejercicios.
- **Los ejercicios del periodo**: los más recientes primero, *Solo fallados* si quiere, de 50 en 50. Un clic en uno
  muestra su posición, su jugada en naranja cuando lo falló, la solución en verde. *Jugarlo otra vez, sin contar*
  (Intro en la fila mostrada) lo plantea en el Tablero, sin tocar su rating ni estas cifras; *Analizar aquí* lo abre en
  el Tablero con el motor; *La partida en lichess.org* abre la partida de la que viene.

Lo que cuenta: los ejercicios de una serie sin conexión y de las tandas de Lichess resueltas aquí, acertados al primer
intento sin pista, como los cuenta su rating. El repaso del día plantea ejercicios ya vistos, y las carreras, los ciclos
Woodpecker y las colecciones llevan sus propias cifras: ninguno está en esta tarjeta.

Cada respuesta guarda ahora su ejercicio (su posición, sus jugadas, su apertura). Las guardadas antes, que no lo tienen,
encuentran el suyo una vez en la base, en segundo plano, cuando la tarjeta lo necesita (por apertura, o en la lista de
ejercicios del periodo): una línea lo indica a medida que avanza, *Cancelar* lo detiene. Sin la base en el disco, se
quedan sin su apertura ni su posición. Lo encontrado se guarda en el archivo `puzzles/past.json` del perfil.

*Su panel en lichess.org*, cuando su cuenta está vinculada, abre la propia página de Lichess en su navegador, para los
ejercicios resueltos allí; RookStudio no envía nada. En Ctrl+K, *Ejercicios: sus cifras* muestra la tarjeta, y
*Ejercicios: su tema más débil* empieza una serie del tema más alejado por debajo de su rating.

### Carreras
<!-- en: races 5ed5a248 -->

*Cómo*, en la parte Ejercicios, da tres carreras además de *Una serie*, con la base de datos sin conexión o con una
colección. Su rating se queda como está: la velocidad no es fuerza.

- **Contrarreloj**: 3 o 5 minutos; cinco aciertos seguidos suman 5 segundos, un error resta 10 y llega el siguiente
  ejercicio. En otros sitios, Puzzle Storm o un Puzzle Rush con reloj.
- **Sin fallos**: sin reloj, hasta el primer error; se puede saltar un ejercicio (Espacio). En otros sitios, Puzzle
  Streak.
- **Tres errores**: el tercer error la termina, sin reloj o con 3 o 5 minutos. En otros sitios, el Survival de Puzzle
  Rush.

Los ejercicios son cada vez más difíciles, uno tras otro: el primero, 400 puntos por debajo de su rating; luego, 30 más
cada uno, nunca dos veces el mismo en una carrera, y los vistos en el último mes en último lugar. Una carrera se juega
en la página Tablero: el siguiente ejercicio llega al momento, sin pista ni *No lo sé*, y el motor, el árbol y sus notas
callan hasta el final; Esc dos veces la detiene (el reloj sigue tras la primera). Al final: su puntuación frente al
récord del modo, el reloj y el tema (con el de hoy y el de esta semana al lado), los ejercicios fallados, el más difícil
resuelto, el tiempo por ejercicio, y todos los ejercicios en orden (un clic muestra su posición y su solución); *Otra*
(Intro), *Repasar los 4 ahora*, *Volver a la página Entrenamiento*. Un ejercicio fallado va al repaso del día; el que
corta el final del tiempo, no. Ctrl+K tiene *Carrera: contrarreloj, 3 min* y las demás. Las carreras se guardan en
`puzzles/races.jsonl`, en el perfil.

### Cálculo
<!-- en: calculation ca423fcb -->

La parte **Cálculo** pide líneas enteras donde los ejercicios piden la primera jugada: las jugadas que consideraría, sus
candidatas, y luego cada una calculada hasta el final, con las jugadas de ambos bandos escritas sin mover las piezas, y
lo que piensa de la posición allí; el motor de análisis lo comprueba todo al final.

**La elección.** *De dónde*: *Ejercicios de Lichess de 3 jugadas o más* (los ejercicios de la base de datos de su disco
cuya solución tiene 3 jugadas o más para usted, de los temas de Lichess *long* y *veryLong*, cerca de su rating de
ejercicios, nunca uno ya probado), *una colección* (consulte [Colecciones de ejercicios](#colecciones-de-ejercicios)) o
*sus errores* (consulte [Sus errores como ejercicios](#sus-errores-como-ejercicios)); sin la base de datos, la parte
indica que su descarga está en la parte Ejercicios. *Cómo*: *solo las candidatas*, *las candidatas y luego las líneas*
(propuesto), o *una línea a ciegas*, una sola línea desde el principio sin las candidatas. *Iniciar* (Intro). *Sus
ejercicios* cuenta los probados, los resueltos y los puntos, y lista los seis últimos. Ctrl+K tiene *Cálculo*, *Un
ejercicio de cálculo* y *Una línea a ciegas*.

**Un ejercicio** ocupa la página Tablero, con sus pasos nombrados en lo alto de la columna. El tablero muestra la
posición, con la última jugada del rival indicada encima; no acepta ninguna jugada, y el motor, el árbol y sus notas se
ocultan hasta el veredicto.

1. *¿Qué jugadas consideraría?* Escriba cada candidata (su primera letra abre el campo de jugada, con las letras de su
   notación o con las inglesas), con Intro tras cada una, cinco como máximo; un clic en una candidata la quita,
   Retroceso quita la última. *Mis candidatas están listas* (Ctrl+Intro).
2. *Calcule cada candidata hasta el final*: un campo para cada una, la línea entera, con las jugadas de ambos bandos una
   tras otra, sus números opcionales, y la candidata escrita de nuevo al principio o no. Tab y Mayús+Tab pasan de una
   línea a la siguiente (también Intro); ↑ y ↓ en un campo eligen el veredicto al final, *mate*, *ganan las blancas*,
   *igualdad* o *pierden las blancas* (los de las negras cuando juega con negras), y una línea que termina en `#` dice
   *mate* por sí sola. Una jugada que no se puede jugar se indica en su lugar (*34.Ne2 no se puede jugar aquí*, o qué
   pieza, cuando pueden dos) y retiene la comprobación; Esc sale de un campo, conservando su texto, y fuera de un campo
   detiene el ejercicio. El tablero no se mueve: Mayús pulsada sola muestra la posición al final de la línea con el foco
   mientras se mantiene, una pulsación breve la muestra dos segundos, y lo mismo hace *Mostrar el final de la línea ·
   Mayús*; la Mayús de una letra mayúscula no hace nada. *Comprobar* (Ctrl+Intro); *Volver a las candidatas*.
3. *El veredicto*. Mientras el motor comprueba, una barra indica por dónde va (*7 posiciones de 10 · quedan unos 3 s*);
   Esc vuelve a las líneas. Luego: las candidatas, cuántas de las buenas jugadas encontró y si la mejor está entre
   ellas, y las demás con lo que pierden; cada línea con su título en color (*correcta hasta el final*, *su línea se
   detiene en …*, *correcta, pero no su veredicto*) y sus puntos; donde se detuvo, la jugada mejor del motor y su línea
   (*Blancas no capturan: …*); su final y el veredicto del motor frente al suyo (*Usted pensaba: ganan las negras.*).
   *Al tablero* muestra la posición donde se sopesó una línea, *La línea del motor* juega la del motor; ← y → la
   recorren, Inicio vuelve al ejercicio. *Otro ejercicio* (Intro), *Volver a la página Entrenamiento* (Esc).

Con *solo las candidatas*, las líneas quedan fuera; con *una línea a ciegas*, la única línea se escribe desde el
principio, y su primera jugada se sopesa como una candidata.

**El juez** es el motor de análisis, en un hilo, en un proceso propio: dos segundos y cinco líneas en la posición del
ejercicio mientras escribe las candidatas, y luego un segundo por posición, aproximadamente. Cuando no se ha escrito
nada durante un momento, busca por adelantado las posiciones que necesitarán sus líneas, y no dice nada antes del
veredicto. Una buena jugada está a 0,3 peones o menos de la mejor; cuando la mejor da mate, una jugada que también da
mate. Una línea se sigue jugada a jugada, con sus jugadas buenas y las del rival la mejor defensa (a 0,3 peones o menos
de la mejor del motor; cuando la mejor conserva una victoria de 2 peones o más, cualquier respuesta que conserve una
victoria; cuando recibe mate, una defensa que dure lo mismo), hasta su primera jugada que no lo sea. Su veredicto se
sopesa al final de la línea, o donde se detuvo: *mate* necesita un mate; *ganan*, un mate o +1,00 y más; *igualdad*,
dentro de 2 peones y sin mate; *pierden*, un mate en contra o −1,00 y menos. Las evaluaciones son las del bando que
usted juega.

**Los puntos**: 1 por una buena jugada encontrada entre las candidatas, 1 más por la mejor (la primera jugada de una
línea a ciegas: 2 como máximo); por cada línea, 1 por jugada correcta, 3 como máximo, los 3 para una línea correcta
hasta un mate o un ahogado, y solo cuando su veredicto es correcto. Una pista (Alt+H, durante las candidatas o una línea
a ciegas) da solo el momento y la idea, nunca la pieza ni la jugada, y quita un punto del total. Un ejercicio con menos
de la mitad de sus puntos queda fallado: vuelve en el repaso del día a partir del día siguiente, otra vez como cálculo
(consulte [El repaso del día](#el-repaso-del-día)), calificado *otra vez* si se falla de nuevo, *difícil* con una pista
o con menos de tres cuartos de sus puntos, y si no *bien*. Cada ejercicio respondido es una línea del
`calculation/results.jsonl` del perfil, y las tarjetas de los fallados están en `calculation/cards.json`; nada sale de
la máquina.

### Colecciones de ejercicios
<!-- en: collections-of-exercises 810ebe55 -->

La parte **Colecciones** guarda sus propios ejercicios. *Importar ejercicios…* (Ctrl+O, un archivo soltado en la página
Entrenamiento, o Ctrl+K *Importar ejercicios…*) lee un archivo en segundo plano, con *Cancelar*:

- EPD: la posición, y bm (la jugada que hay que encontrar, o varias) o am (la jugada que hay que evitar); id y c0 dan el
  nombre y el comentario;
- PGN: cada partida, un ejercicio; su FEN, su posición; sus jugadas, la solución (RookStudio hace las del rival); una
  variante, otra jugada admitida;
- una lista de FEN (.txt, una por línea): sin solución, juzga el motor.

Antes de guardar nada, dice lo que leyó y las líneas que dejó fuera, con su número y el motivo (un bm ilegal, un rey que
falta): corríjalas en el archivo y vuelva a importarlo, y solo entran las posiciones nuevas. *Sus fallos van al repaso*
envía los ejercicios fallados al repaso del día; está desmarcado de entrada, para una suite de tests (marcado de
entrada para los ejercicios extraídos de una base de datos, consulte [Ejercicios de una base de
datos](#ejercicios-de-una-base-de-datos)). La lista da los ejercicios, los resultados y las tarjetas de cada colección;
su menú ⋯ la abre, la resuelve, la renombra (F2), la exporta como EPD o PGN, reinicia sus resultados o la elimina
(Supr): una barra dice lo que se va, y Ctrl+Z la recupera.

**La página de una colección** (Intro sobre ella, un doble clic, o *Abrir* en su menú ⋯) lista sus ejercicios en una
tabla de seis columnas: *Partida* (su número en su base de datos; un clic abre la partida en la página Tablero en la
jugada del ejercicio), *La jugada* que hay que encontrar, *Esta jugada…* (*gana claramente* o *salva la partida*), *La
mejor · la siguiente* (las dos evaluaciones, y la jugada siguiente), *En la partida* (*encontrada*, o *fallada:* y la
jugada que eligió el jugador) y *Temas*, como pequeñas etiquetas. Encima: la cifra (*931 ejercicios, la búsqueda
continúa* mientras su búsqueda está en marcha), *Resolver · Intro*, *Solo los fallados* (los que el jugador falló en la
partida: la tabla y *Resolver* solo toman esos) y *Exportar…*: EPD escribe cada jugada que hay que encontrar como bm y
las claves de los temas en c0 (en c1 tras un comentario); PGN escribe cada partida hasta la posición desde su base de
datos, la jugada hecha allí y la solución como su variante (solo la posición cuando la base de datos ya no está). Esc, o
*‹ Colecciones*, vuelve a la lista.

Una colección se resuelve desde la parte Ejercicios: *De dónde* *Una colección*, y luego *Cómo*: una serie de 20 en su
orden desde donde se detuvo, o una carrera, con sus ejercicios mezclados. Una solución escrita decide; sin ella, y para
am, juzga el motor de análisis: 2 segundos en la posición, 2 tras su jugada, y la jugada es correcta a 0,3 peones o
menos de la mejor (0,5 para am), como para sus errores. Una carrera con reloj deja fuera los ejercicios que juzga el
motor. Una pista cuesta como en los ejercicios (consulte [Pistas, paso a paso](#pistas-paso-a-paso)): tras el momento o
la idea, un ejercicio resuelto ya no cuenta como acertado al primer intento en los resultados de la colección; tras la
pieza o la jugada, queda fallado. Las colecciones no tocan su rating. Se guardan en la carpeta `puzzles/collections` del
perfil.

### Ejercicios de una base de datos
<!-- en: exercises-from-a-database a8514eca -->

Cualquier base de datos suya contiene ejercicios: posiciones de sus partidas en las que una jugada gana, o salva la
partida, encontradas por el motor en segundo plano y reunidas en una colección (consulte [Colecciones de
ejercicios](#colecciones-de-ejercicios)). *Extraer ejercicios…*, en la barra de la lista de partidas junto a *Informe*,
en la propia página de la base de datos, o en Ctrl+K en la página Bases de datos, abre un panel bajo la lista, que sigue
siendo suya mientras tanto. Toma las partidas elegidas en la lista, si no las del filtro, si no todas las partidas de la
base de datos (*Extraer ejercicios · las 1.240 partidas del filtro*). Una base de datos leída sin copia no tiene
ninguno: importe antes sus partidas en una. Esc cierra el panel.

- **Cuáles**: *Una jugada gana claramente*: la mejor +2 o más, la siguiente +0,5 como mucho, justo después de un error
  del rival que regaló 2 peones o más (la mejor del bando que juega ahora, frente a su visión de la posición antes de la
  jugada del rival). *Una jugada salva la partida*: la mejor −0,5 o más, la siguiente −2 como mucho, sin necesidad de
  error. Una jugada que gana sin un error justo antes no es ninguna de las dos, aunque todas las demás jugadas pierdan:
  prolonga lo que se ganó antes. Quedan fuera: una recaptura en la casilla que acaba de tomar la jugada del rival, y una
  salida del jaque con tres jugadas legales o menos.
- **En las partidas**: desde la jugada 10, *ambos bandos* o *el bando de sus nombres* (consulte [Sus
  nombres](#sus-nombres)).
- **Motor**: el motor de análisis con las opciones de su biblioteca, en procesos de un hilo cada uno, un hash de 64 MB,
  el modo de análisis activado, una partida nueva para cada partida. Cada posición pasa una criba a 100.000 nodos con
  dos líneas; las que la criba conserva se confirman a 1.000.000 de nodos, de nuevo con dos líneas. Sus hilos se eligen
  del reparto del equipo: los torneos, la página Tablero, un bot de Lichess, los proyectos de análisis y las búsquedas
  de novedades conservan primero sus núcleos, la búsqueda toma lo que dejan, y un proceso espera mientras no queda
  ninguno.
- **Lo que requiere**: una estimación a partir de la propia medida de RookStudio, 2,8 s por partida en un hilo y unos 90
  ejercicios por cada 100 partidas (54 que ganan y 36 que salvan en las 100 primeras partidas de la base de datos de
  Lichess de enero de 2013); el tiempo es para los hilos elegidos. Con solo el bando de sus nombres, cuentan solo sus
  partidas, y la mitad de ejercicios.
- **El resultado**: una colección con el nombre de la base de datos y de las partidas (*Ejercicios · Lichess, enero de
  2013 · Elo 1800*: las palabras del filtro, o cuántas partidas se eligieron), que se llena a medida que avanza la
  búsqueda. Sus ejercicios se resuelven como los de las demás colecciones, con la jugada del motor como la que hay que
  encontrar; sus fallos van al repaso del día (*Sus fallos van al repaso*, marcado de entrada).

*Iniciar, en segundo plano* (Intro) la empieza. Su tarjeta ocupa entonces el lugar del panel: *La búsqueda de ejercicios
está en marcha* (o *está en pausa*, *espera mientras el Tablero analiza*, *espera: se juega una partida en directo*,
*espera un núcleo libre*), una barra, las partidas hechas, los ejercicios encontrados y el tiempo restante (*1.240
partidas de 17.018 · 931 ejercicios · quedan unas 1 h 55 min*, según su propio ritmo una vez hechas unas cuantas
partidas), *Pausa* (luego *Reanudar*), *Cancelar (lo encontrado se queda)*, *Resolver los ya encontrados* y *La
colección*. *En curso*, en Inicio, tiene su línea, y un clic lleva de vuelta a la tarjeta, con *Cancelar*; Ctrl+K tiene
*La búsqueda de ejercicios: pausar* (o *reanudar*), *La búsqueda de ejercicios: cancelar* y *La búsqueda de ejercicios:
resolver los ya encontrados*.

La búsqueda espera mientras la página Tablero analiza (el análisis, o el de una partida), y mientras una de sus partidas
en Lichess bloquea las ayudas (consulte [Juego limpio](#juego-limpio)); en pausa, libera sus motores. Solo se ejecuta
una búsqueda a la vez: el panel de otra base de datos indica cuál está en marcha, con *Su colección* y *Cancelarla (lo
encontrado se queda)*. Cerrar RookStudio la detiene, y continúa donde estaba en el siguiente inicio, con la partida que
estaba en curso recorrida de nuevo, sin encontrar nada dos veces; su estado se guarda en el `exercise-hunt.json` del
perfil. Un motor que falla la pone en pausa, con el motivo; eliminar su colección la detiene. Al final, una notificación
dice cuántos ejercicios se encontraron y dónde, y el registro guarda las cifras tras cada filtro: las partidas y las
posiciones buscadas, aquellas en las que una jugada decide, las que quedan sin las recapturas ni las salidas forzadas,
las conservadas para la confirmación, los ejercicios (que ganan y que salvan) y los fallados en la partida, y el tiempo
del motor.

Cada ejercicio conserva su partida (su base de datos, su número, la jugada, los jugadores, el evento, la fecha y el
resultado), lo que hace su jugada, la evaluación de la mejor jugada y la de la siguiente con esa jugada, la jugada hecha
en la partida, la línea del motor, y cuatro temas como máximo, a partir de los hechos del comentario de la mejor jugada
y de su línea: los temas de ejercicios de Lichess cuando uno encaja (*Ataque doble*, *Clavada*, *Pieza colgada*, *Mate
en 2*…) y algunos propios de RookStudio (*Jaque*, *Dama ganada*, *Amenaza de mate*…), con el jaque primero. Nada sale de
la máquina.

### Woodpecker
<!-- en: woodpecker b20c5e45 -->

*Cómo* *Woodpecker* resuelve un juego fijo en ciclos, cada uno con el objetivo de la mitad del tiempo del anterior (el
método de Axel Smith y Hans Tikkanen, *The Woodpecker Method*). *Un nuevo juego…* lo forma una sola vez: ejercicios de
la base de datos por temas, ratings (se propone de su rating menos 200 a más 100) y tamaño (de 50 a 500, se proponen
100), primero los nunca vistos; o una colección, entera o sus primeros ejercicios. Hay un solo juego en curso a la vez.

El primer ciclo no tiene objetivo: mide. Cada ciclo mezcla el orden; su reloj cuenta el tiempo pasado en los ejercicios,
no las pausas: Esc lo pausa, y la línea de Inicio o la parte Ejercicios lo retoman donde se detuvo. Un ejercicio fallado
muestra su solución y vuelve en el próximo ciclo; no va al repaso del día. Alt+H da las pistas (consulte [Pistas, paso a
paso](#pistas-paso-a-paso)): su momento y su idea dejan un ejercicio como acertado en el ciclo, su pieza y su jugada lo
dejan fallado. Al final de un ciclo: los tiempos y los aciertos de los ciclos, y el siguiente objetivo (la mitad del
último, nunca menos de 10 segundos por ejercicio) tras dos días de descanso, propuestos y nunca impuestos; Inicio dice
cuándo está listo el siguiente ciclo. Un ciclo que cumple su objetivo con un 95 % de aciertos termina el juego. Los
juegos esperan en la parte Colecciones con sus ciclos: *Reanudar*, *Reiniciar* (un nuevo ciclo 1), *Eliminar…* (Ctrl+Z
lo recupera). Su rating se queda como está. Los juegos se guardan en la carpeta `puzzles/woodpecker` del perfil.

### Sus errores como ejercicios
<!-- en: your-mistakes-as-exercises 9d3a8305 -->

Los errores de sus propias partidas vuelven como ejercicios: la posición antes de su jugada, para encontrar algo mejor.
Sus partidas son aquellas en las que juega con uno de sus nombres (consulte [Sus nombres](#sus-nombres)), en sus bases
de datos. Cada una que tiene una revisión (consulte [La revisión de una partida](#la-revisión-de-una-partida)) da las
jugadas que la revisión marcó con **?** y **??** en su bando, donde hay una jugada mejor clara: la revisión buscó la
posición lo bastante a fondo para nombrar su mejor jugada (su tercera pasada como mínimo), y la partida no estaba
decidida de todos modos (la mejor jugada de la revisión lo mantiene en la partida; su jugada no conservaba una
victoria). Las imprecisiones (?!) quedan fuera: rara vez tienen una única buena respuesta.

La parte **Mis errores** cuenta los ejercicios y las partidas de las que vienen, los pendientes de hoy, los nuevos y los
que sabe, pendientes para más tarde. Sus tipos salen de *En qué trabajar* de cada revisión: ataques dobles, piezas
dejadas colgadas, finales de torres…; un botón para cada uno limita la lista y la sesión a ese tipo, y *Todos los tipos*
los toma todos. La lista da de cada ejercicio la partida, dónde y cuándo se jugó, su jugada y la de la revisión, y
cuándo vuelve. *Iniciar · N ejercicios* (Intro) pregunta los pendientes, y luego los nuevos de hoy (tantos al día como
las posiciones nuevas de los repertorios).

Sus últimas partidas sin revisión se indican bajo la lista: *Revisarlas · en segundo plano* las revisa una tras otra,
como la página Tablero revisa una partida (su motor, sus ajustes, los procesos que deja libres un torneo), y cada
revisión se guarda con su partida; sus ejercicios llegan partida a partida. Mientras tanto se muestran el progreso, el
tiempo que queda y *Cancelar*; las revisiones esperan mientras la página Tablero analiza.

**Un ejercicio** ocupa la página Tablero, cuya columna pasa a ser la del ejercicio, como hace el entrenamiento de los
repertorios: la partida hasta la posición, desde su lado, con la última jugada del rival en verde claro; bajo el
tablero, cuándo se jugó y lo que jugó entonces. Haga su jugada en el tablero, o escríbala. La mejor jugada de la
revisión es correcta al momento; cualquier otra jugada la busca el motor de la revisión con los ajustes de la revisión
(un hilo, su número de nodos, desde una tabla vacía), y es correcta cuando pierde como máximo 0,3 peones frente a la
mejor de la revisión, o conserva una victoria que la revisión no marcaría. El motor, el árbol y sus notas se ocultan
durante la pregunta.

- **Alt+H**: la siguiente pista (consulte [Pistas, paso a paso](#pistas-paso-a-paso)): el momento (lo que costó su
  jugada en la partida), la idea, la pieza marcada con un círculo azul, la jugada.
- **Espacio**: «No lo sé»; se muestra la jugada de la revisión.
- **Esc**: detener; lo respondido se conserva.

Cada respuesta se califica sola, como una posición del repertorio: correcta al primer intento, *bien*; correcta tras el
momento, la idea o la pieza de una pista, o tras más de 20 segundos, *difícil*; correcta después de mostrarse la jugada,
o equivocada, *otra vez*. Correcto: la línea de la revisión y la de su partida, lo que la revisión dijo de su jugada, y
cuándo vuelve el ejercicio; *Abrir la partida en esta jugada* la abre en la página Tablero. Incorrecto: su jugada en
naranja, la jugada de la revisión como flecha verde, y lo que el motor encontró tras su jugada; *Reintentar* (Intro) lo
vuelve a jugar sin volver a contar; un ejercicio fallado vuelve unos ejercicios más tarde, y luego al día siguiente.

Los ejercicios pendientes cuentan en el repaso del día (consulte [El repaso del día](#el-repaso-del-día)), y *Solo mis
errores* los repasa por separado; Ctrl+K tiene *Repasar mis errores* y *Ejercicios de mis errores*. Una posición que
entrena su repertorio no se toma aquí: se entrena en la página Aperturas. Una partida quitada de su base de datos se
lleva sus ejercicios. Los ejercicios y sus tarjetas se guardan en la carpeta `mistakes` del perfil (`exercises.json`, y
`answers.jsonl`, una línea por respuesta); sus partidas no cambian, y nada sale de la máquina. Lo que dicen sus partidas
también ordena los temas de los ejercicios de Lichess: los tipos de sus errores del último mes van primero entre ellos,
indicados bajo los botones.

### Sus nombres
<!-- en: your-names 439f57d6 -->

*Ajustes › Sus nombres* (o la parte *Mis errores*, antes de ningún nombre) lista los nombres con los que juega, tal como
los escriben sus bases de datos: una partida en la que juega uno de ellos es suya. Un nombre coincide por sus palabras
enteras, sin contar mayúsculas ni acentos: *Tester* es *Tester, Sam* y *TESTER, S.*, *Sam Tester* es *Tester, Sam*, pero
*Test* no es nadie. Haga clic en un nombre para quitarlo: los ejercicios de sus partidas se van, pero sus tarjetas se
conservan, y vuelven con ellos si añade de nuevo el nombre.

Los nombres de sus cuentas también cuentan, enteros: *erik* es el jugador *Erik*, no *Erikson, Erik*. El de su cuenta de
Lichess vinculada cuenta por sí solo. Su nombre en chess.com se escribe en el segundo campo, o se dice con *Soy yo* en la
ficha de [un jugador de chess.com](#un-jugador-de-chesscom); puede tener varios. Al lado, *Importar sus partidas…* abre
esa ficha, y *Sus partidas ›* su base de datos una vez que están. Escribir el nombre no pide nada a chess.com.

### Adivinar las jugadas
<!-- en: guessing-the-moves 2f61c9e2 -->

**Adivinar las jugadas** reproduce una partida de sus bases de datos desde un bando: en cada una de sus jugadas, adivina
la que se hizo. El motor puntúa cada intento frente a la jugada de la partida: *como en la partida*, 3 puntos; *igual de
buena* según el motor (como mucho 0,2 peones peor, o mejor), 2; *jugable* (como mucho 0,5 peones peor), 1; si no,
ninguno. Es el motor de análisis, con un hilo, un segundo por búsqueda: la posición de la pregunta (sus dos mejores
jugadas) y la jugada de la partida mientras piensa, y luego su intento.

*Una partida al azar* sortea una de la base de datos elegida, a través de un filtro: el filtro rápido de la lista de
partidas (jugadores, evento, un código ECO, un año) y el Elo de los jugadores. Elija su bando, y luego *Iniciar · una
partida al azar* (Intro). Las jugadas que hicieron muchas partidas de sus bases de datos (su árbol de aperturas) son
teoría: con *Las jugadas de teoría pasan solas* (que se conserva para la próxima vez), la adivinanza empieza donde la
partida se aparta de ellas; sin marcar, se preguntan igualmente, pero no cuentan (*teoría (en sus bases de datos): no
cuenta*). *La partida de la página Tablero* adivina la partida mostrada desde su posición, para el bando que juega:
Ctrl+K *Adivinar las jugadas* en la página Tablero.

La partida ocupa la página Tablero, cuya columna pasa a ser la de la adivinanza; la partida no se modifica, y sus
jugadas posteriores no se muestran. Tras cada intento: su jugada como flecha azul, la de la partida como flecha verde,
los puntos y las dos evaluaciones; la partida sigue sola tras un momento (con Intro, al instante), con la respuesta del
rival jugada, y la jugada siguiente es de usted. Debajo: cada intento y sus puntos; arriba, la puntuación hasta ahora y
su porcentaje.

**Un intento que vale 0 o 1** y que no es la jugada de la partida muestra por qué: el intento jugado, con sus casillas
en naranja, la respuesta del motor en rojo, y *Por qué:* esa respuesta y la línea que sigue, cuatro jugadas como máximo,
con la evaluación, y lo que pierde el intento cuando es un mate o material (*Por qué: 20…Qxf6 21.Kh1 Kf8 22.Rxd7
(−5.99)*). *Un segundo intento* (Intro) juega otra jugada en su lugar, que vale sus puntos menos uno, 2 como máximo; la
misma jugada otra vez se rechaza. *Mostrar la jugada* (Espacio) muestra la jugada de la partida, y el primer intento
conserva sus puntos. Una jugada que al final no vale nada, mostrada o tras un segundo intento fallido, vuelve en el
repaso del día como lo hace una jugada fallada en la visita guiada (consulte [El repaso del día](#el-repaso-del-día)):
la posición antes de la jugada de la partida, con la jugada de la partida u otra igual de buena por encontrar; una
posición que ya tiene su tarjeta la conserva.

**Una pista** (Alt+H) sube la escalera (consulte [Pistas, paso a paso](#pistas-paso-a-paso)), a partir de la búsqueda de
la pregunta: un punto menos para la jugada por cada paso mostrado. Cuando la jugada de la partida no es la mejor del
motor, la escalera lleva a la jugada de la partida, sin el momento. **Una pausa** (P, o *Pausa · analizar · P*) abre la
pestaña Análisis y el motor en la posición de la pregunta, con las jugadas siguientes de la partida aún ocultas; las
jugadas hechas mientras tanto son del análisis, no de la partida, y ← y → las recorren. P otra vez, o Esc, vuelve a la
pregunta (*Volver a la adivinanza · P*); el tiempo de la pausa no cuenta, y una partida suya en directo en Lichess la
termina.

Al final: el porcentaje de los puntos y su palabra, *Maestro* desde el 90 %, *Experto* desde el 80, *Jugador de club
fuerte* desde el 70, *Jugador de club* desde el 55, si no *Principiante* (ninguna estimación de Elo: los puntos no están
calibrados para ello); sus puntos, cuántos intentos fueron la jugada de la partida, los peones perdidos por jugada de
media, el tiempo, sin las pausas; las jugadas tácticas encontradas entre las que aparecieron, los errores perdedores,
los segundos intentos y cuántos tuvieron éxito (una jugada igual de buena que la de la partida, o la de la partida), las
pistas, y las jugadas de teoría sin contar; y luego las jugadas que más le costaron, entre ellas un primer intento
corregido por un segundo (un clic muestra su posición). Una jugada táctica es una jugada de la partida que es la mejor
del motor, con la siguiente mejor 1,5 peones peor o más, y que no es ni una recaptura en la casilla recién tomada ni una
salida del jaque con tres jugadas o menos: encontrada cuando su intento obtuvo 2 o 3. Un error perdedor es un intento
que pierde 2 peones o más frente a la jugada de la partida, o que convierte una victoria en tablas o unas tablas en
derrota. La partida entera está en el tablero, ← y → la recorren; Intro o Esc vuelve a la página Entrenamiento. Cada
partida adivinada se guarda en la carpeta `guess` del perfil con estas cifras; la página Entrenamiento muestra el
porcentaje y la palabra de la última.

### Adivinar la siguiente jugada de una partida en directo
<!-- en: guessing-a-live-games-next-move 484b6e8a -->

Mientras la página Tablero sigue una partida en directo (*Seguir en el tablero*, desde el mosaico de una retransmisión,
Lichess TV o las partidas de un jugador seguido), *Adivinar la siguiente jugada · Mayús+Alt+G* en su columna,
Mayús+Alt+G o Ctrl+K *Adivinar la siguiente jugada* activa la adivinanza. Una jugada hecha en el tablero en la última
posición de la partida es entonces su intento de la siguiente: se muestra en azul, nunca se introduce en la partida, y
se puede cambiar hasta que llega la jugada; una jugada en otra posición se rechaza (*primero Volver al directo*). Cuando
llega la jugada, el motor de análisis puntúa el intento en segundo plano con la escala de Adivinar las jugadas (como se
jugó 3, igual de buena 2, jugable 1), un segundo por posición aproximadamente, en un hilo (*Jugada: 12.Ng3 · usted:
12.Bc2 · igual de buena según el motor (12.Bc2 +0.11, 12.Ng3 +0.12) · 2 puntos*); un intento que era la jugada hecha
tiene sus 3 puntos sin el motor. Las jugadas que llegan más rápido de lo que el motor las sopesa esperan, cuatro como
máximo, y las más antiguas quedan fuera más allá; la franja lo indica.

La franja cuenta los intentos de esta partida, los que coinciden con la jugada hecha y sus puntos, y los intentos de la
ronda, guardados con la retransmisión en el `guess/live.json` del perfil. Un clic en *activado*, Mayús+Alt+G otra vez o
Ctrl+K *Dejar de adivinar la siguiente jugada* la desactiva; también el final del seguimiento, o una partida suya que
empieza en directo en Lichess. Necesita un motor de análisis; no se pide nada más a Lichess. Mayús+Alt+G es una tecla de
*Ajustes* > *Teclas*.

### Finales contra las tablas
<!-- en: endgames-against-the-tables 0d0bad40 -->

La parte **Finales** es un catálogo de finales que ganar o que aguantar, jugados contra las tablas de finales:
dieciocho, en cuatro grupos. *Mates elementales*: la dama, la torre, los dos alfiles, alfil y caballo. *Peones*: la
oposición, la regla del cuadrado, el peón pasado alejado, la maniobra de Réti. *Torres*: Lucena, Philidor, Vancura,
torre contra peón, torre y dos peones contra torre. *Piezas y dama*: dama contra torre, dama contra peón, el alfil del
color equivocado, torre contra alfil, alfil contra caballo. Cada uno dice lo que pide (*mate*, *victoria* o *mantener
las tablas*) y en qué punto está: *por hacer*, *hecho*, *hecho en 9 (las tablas: 7)* para un mate, *por repetir* tras un
fallo. Uno que las tablas disponibles no pueden responder aparece en gris, con sus piezas indicadas (consulte [Tablas
para los finales](#tablas-para-los-finales)); pase el ratón por uno para ver la idea que lo gana o lo aguanta. Un clic
lo juega; luego ↑ y ↓ eligen otro e Intro lo juega. *lección ›*, al final de cada fila, abre su lección en la parte
Cursos, con sus posiciones explicadas una a una (consulte [Cursos](#cursos)); la tarjeta de la parte en Hoy las cuenta
(*18 lecciones en Cursos*). Ctrl+K tiene *Final: Lucena* y los demás.

**Un final** ocupa la página Tablero, cuya columna pasa a ser la del final, como hacen los ejercicios; la partida del
tablero espera entre las partidas recientes. Juega desde su lado; las tablas responden a cada jugada con la que resiste
más tiempo (con las tablas Syzygy, la más larga hasta la siguiente captura o jugada de peón, y entre jugadas igual de
largas la que le deja menos buenas respuestas). Encima de la pregunta: el veredicto de las tablas ahora (*Tablas de
finales: ganan las blancas*), y a qué distancia: las jugadas hasta el mate cuando Lichess las conoce, si no las jugadas
como máximo antes de una captura o una jugada de peón.

La columna también ofrece el rival, que se conserva para los finales siguientes. Al defender un final que usted gana,
*El defensor*: *las tablas, la resistencia más larga*; *como un humano, Maia-3 a 1500*, las jugadas de los jugadores del
rating de la página Jugar, elegidas al azar con la misma frecuencia con que ellos las juegan, errores incluidos, para
que la victoria se juegue como contra una persona (Maia-3 en su perfil, consulte [Un rival de estilo
humano](#un-rival-de-estilo-humano); si no, defienden las tablas, y la tarjeta lo dice); o *posibilidades prácticas*,
entre las jugadas que mantienen el resultado de las tablas, la que le deja más respuestas que tiran la victoria. Al
atacar un final que usted aguanta, *El atacante*: *las tablas, las menos formas de aguantar*, o *posibilidades
prácticas*, la jugada que le deja más respuestas que pierden (consulte [Posibilidades
prácticas](#posibilidades-prácticas)). Las posibilidades prácticas sopesan cada respuesta en las tablas de su disco; con
las tablas en línea de Lichess, juegan las tablas.

- **Ctrl+Z**: deshacer su última jugada y la respuesta de las tablas.
- **Alt+H**: la siguiente pista (consulte [Pistas, paso a paso](#pistas-paso-a-paso)): el momento (el veredicto de las
  tablas y cuántas jugadas lo mantienen: *Una victoria: 3 jugadas la conservan.*), la idea del final, y luego la jugada
  correcta como flecha verde. El momento y la idea son gratis; tras la jugada, el final cuenta como hecho con ayuda.
- **Empezar de nuevo**: volver al inicio. **Esc**: detener.

Cada jugada se juzga al momento. Una que convierte una victoria en tablas, o unas tablas en derrota, es un fallo: las
tablas responden, y luego la columna lo indica (*1.Kd5? Ke7: ahora, tablas*) con las jugadas que mantenían el resultado
(*Mantenían la victoria: 1.Kd6!, 1.Kf6!*, con sus casillas en verde y su jugada en naranja) y la idea del final.
*Deshacer jugada* (Intro, o Ctrl+Z) la vuelve a jugar; *Ver la victoria* la deshace y escribe desde ahí la línea de las
tablas; *Continuar de todos modos* sigue jugando con el nuevo veredicto. Debajo, el veredicto al principio y cada jugada
que lo cambió.

Una victoria cuenta con el mate, o en cuanto un peón suyo se convierte en dama o el otro rey se queda solo, manteniendo
la victoria; en los mates elementales el propio mate es el objetivo, y sus jugadas se comparan con el mate de las tablas
desde el inicio. Unas tablas cuentan cuando una regla declara tablas (ahogado, material insuficiente, la triple
repetición, las cincuenta jugadas), o tras aguantar 15 jugadas. Al final: *Otra vez* (Intro), *Siguiente:* el siguiente
final aún no hecho, *Volver a la página Entrenamiento*.

La posición anterior a un fallo pasa a ser una tarjeta del repaso del día (consulte [El repaso del
día](#el-repaso-del-día)): vuelve mañana, con el final jugado de nuevo desde ella, y luego cada vez más espaciada cada
vez que lo gana o lo aguanta sin fallo (con ayuda, cuenta como difícil; con un fallo, como fallado). Ctrl+K *Repasar
los finales fallados*.

**De sus partidas** toma las posiciones de 7 piezas o menos entre sus errores (consulte [Sus errores como
ejercicios](#sus-errores-como-ejercicios)), donde la revisión de su partida vio escaparse la victoria, o las tablas.
*Iniciar* las juega una tras otra contra las tablas, cada una desde la posición anterior a su jugada; una que según las
tablas estaba perdida de todos modos queda fuera. Los resultados y las tarjetas se guardan en la carpeta `endgames` del
perfil (`record.json`).

### Tablas para los finales
<!-- en: tables-for-the-endgames 0e49bbca -->

Las tablas son las de su disco, las carpetas Syzygy de los torneos (*Adjudicación* > tablas de finales, consulte [Tablas
de finales en la página Tablero](#tablas-de-finales-en-la-página-tablero)), con las propias del perfil una vez
descargadas; para más piezas de las que tienen, las de Lichess en línea, hasta 7 piezas, con su consentimiento para las
tablas en línea (el de la página Tablero, consulte [En línea para el análisis](#en-línea-para-el-análisis)). Mientras un
torneo se juega en el proceso del programa, las tablas del disco son suyas: entretanto responden las de Lichess, o el
final espera.

Cuando un final necesita tablas que no tiene, la parte lo indica (*No hay tablas para «Lucena»*) y ofrece tres
opciones:

- **Descargar las tablas de 3 a 5 piezas** (290 archivos, 938 MB) del espejo de Lichess, un archivo tras otro, primero
  los más pequeños: los finales de 3 y 4 piezas están listos en unos segundos, los demás a medida que llegan sus
  archivos. Una descarga interrumpida continúa desde donde se detuvo (*Continuar*); cada archivo se comprueba (su tamaño
  y la marca de Syzygy). Las tablas van a la carpeta `syzygy` del perfil y, una vez completas, a las carpetas de los
  torneos.
- **Una carpeta de tablas ya en el disco…**: elegida también para los torneos.
- **Las de Lichess, en línea**: hasta 7 piezas, una petición por posición jugada; elegirlas da el consentimiento.

Sin tablas, los finales que las necesitan aparecen en gris, cada uno con lo que necesita; los demás ejercicios
funcionan. En línea, un corte deja el final en espera: su jugada se conserva, y se juzga cuando vuelve la red
(*Reintentar ahora* no espera); un 429 espera el minuto que pide Lichess. Lo que sale de la máquina: con las tablas del
disco, nada; con las de Lichess, cada posición jugada, como su FEN; para la descarga, la petición de cada archivo.

### Mates
<!-- en: mates 803d99bd -->

La tarjeta **Mates** (en la parte Finales, a la que lleva la tarjeta de la parte Hoy) inicia 20 ejercicios de mate de
Lichess (consulte [Ejercicios](#ejercicios)): de 1 a 5 jugadas, o por patrón (del pasillo, de la coz, de Anastasia,
árabe, de Boden, de los dos alfiles, del gancho), cada botón con la frecuencia con la que lo resuelve al primer
intento. Vienen de la base de datos de su disco, si no de una tanda de su cuenta de Lichess; sin ninguna de las dos, el
clic lleva a la parte Ejercicios. Los mates elementales contra las tablas están en el catálogo de arriba, con sus
jugadas contadas frente al mate de las tablas.

### Visión del tablero
<!-- en: board-vision dd34b350 -->

La parte **Visión** entrena a ver el tablero mentalmente. Nada sale de la máquina; los récords se guardan en el
`vision.json` del perfil.

**Coordenadas**: treinta segundos de casillas. *Encontrar la casilla*: se nombra una casilla, haga clic en ella en un
tablero sin sus letras ni sus cifras; *Nombrar la casilla*: se marca una casilla en azul, escriba su nombre (una letra,
luego una cifra). Visto desde las blancas, desde las negras, o *Al azar*, con el tablero girando casilla a casilla. Un
fallo muestra la casilla pedida en verde y la suya en naranja. Al final, su cifra y su récord para esa modalidad y ese
lado. Intro empieza, Esc detiene.

**A ciegas**: una partida contra el motor de la página Jugar, con la fuerza y las aperturas elegidas allí (*Cambiar en
la página Jugar*, consulte [Contra un motor](#contra-un-motor)). Juega con blancas, con negras o con cualquiera al
azar; el tablero oculta todas las piezas, todas las piezas tras la jugada 10, o todas salvo los peones, con la última
jugada marcada. Escriba sus jugadas, o hágalas en el tablero; las jugadas hasta ahora se escriben en la columna.
Mantenga pulsada Mayús un momento para ver las piezas 2 segundos, tres veces por partida; F2 pregunta *¿Dónde está…?*
por una pieza que sus palabras nombran sin ambigüedad (*el alfil negro de casillas oscuras*): haga clic en su casilla, o
escríbala. Su reloj es largo, el del motor corto; cada partida se añade al `games/blindfold.pgn` del perfil.

**Una línea leída mentalmente**: una posición de una apertura conocida, con las seis jugadas que siguen escritas al lado
sin mover las piezas, y luego una pregunta: ¿qué pieza hay en una casilla que cambiaron? Haga clic en la respuesta, o
escriba la pieza como la escribe la FEN (*N* un caballo blanco, *n* uno negro, *-* una casilla vacía); el tablero
muestra entonces la posición tras las jugadas. Diez líneas por serie.

### Logros
<!-- en: achievements ddf969e5 -->

La parte **Logros**, la última de la página Entrenamiento, convierte su entrenamiento en hitos que abarcan todos sus
tipos: once logros de tres niveles cada uno, *bronce*, *plata* y *oro*, cada uno una cifra que alcanzar (otros programas
los llaman insignias). Su título cuenta los niveles obtenidos (*12 logros de 33*, y luego los de cada medalla). Una fila
para cada uno da lo que cuenta, sus tres umbrales como medallas, rellenas una vez obtenidas (bajo el ratón, cuándo se
obtuvo, o lo que aún falta), y en qué punto está: una barra hasta el siguiente nivel y unas palabras (*mejor racha 19 ·
6 más para plata*, *12 de 18*, *aún no*), con lo que falta indicado una vez recorridas tres cuartas partes del camino.

- **Racha de ejercicios al primer intento** (10, 25, 50): su racha más larga de ejercicios de una serie, sin conexión,
  cada uno acertado al primer intento sin pista. Los ejercicios de Lichess en línea y el repaso del día se pasan por
  alto, y cualquier otra respuesta termina la racha; las carreras, las colecciones y Woodpecker llevan sus propias
  cifras.
- **Rating de ejercicios** (1600, 1900, 2200): el rating de RookStudio de sus ejercicios sin conexión tal como está
  ahora (consulte [Ejercicios](#ejercicios)), no su rating de Lichess.
- **Woodpecker** (1, 3, 7): los ciclos terminados, contando todos los juegos (consulte [Woodpecker](#woodpecker)).
- **Finales dominados** (6, 12, 18): los finales de la parte Finales ganados o mantenidos una vez contra las tablas sin
  fallo y sin ayuda (una jugada deshecha, la jugada de una pista, *Ver la victoria*), de sus dieciocho.
- **Mis errores comprendidos** (25, 100, 250): los ejercicios de sus errores que sabe.
- **Repertorio aprendido** (50, 200, 500): las posiciones de sus repertorios que sabe, contando todos los repertorios.
- **Partidas revisadas** (10, 50, 200): sus propias partidas, con sus nombres (consulte [Sus nombres](#sus-nombres)),
  que tienen una revisión, hecha en la página Tablero o en segundo plano, tal como las encuentra *Mis errores*.
- **Buen adivino** (1, 5, 20): partidas de *Adivinar las jugadas* con el 70 % de sus puntos o más: *Jugador de club
  fuerte*, *Experto* o *Maestro*.
- **Cursos terminados** (1, 5, 20): partidas de un curso con todas sus preguntas respondidas, también las de las
  lecciones de finales.
- **Cálculo** (10, 50, 200): ejercicios de cálculo resueltos, con la mitad de sus puntos o más; un ejercicio resuelto de
  nuevo cuenta una vez.
- **Constancia** (7, 30, 100): su racha más larga de días seguidos de entrenamiento. Un día de entrenamiento es el del
  repaso del día, de 4 a 4 de la mañana, con al menos una respuesta de cualquier tipo: ejercicios y carreras,
  colecciones, Woodpecker, finales, sus errores, sus repertorios, partidas adivinadas, cursos, cálculo, posiciones
  jugadas con un objetivo, visión del tablero. Su racha actual, indicada al lado, continúa mientras hoy todavía no tiene
  entrenamiento.

Un ejercicio o una posición que sabe es uno que ha respondido bien desde que era nuevo, o desde la última vez que lo
falló: superados sus primeros pasos de aprendizaje en la repetición espaciada. Fallado de nuevo, deja de contar como
sabido hasta que lo responda bien. Un nivel alcanzado se obtiene para siempre: nunca se retira, aunque su cifra baje (un
rating que cae). En el primer recuento, los niveles ya alcanzados se conceden al momento, sin decir nada.

**En la parte Hoy**, una franja bajo las tarjetas da el último nivel obtenido y cuándo (*Finales dominados · plata (12
sin fallo) · ayer*), *el más cercano*, el nivel del que está más cerca, según la parte del camino recorrida de su nivel
al siguiente (*el más cercano: Partidas revisadas, plata · 48/50*), y *12 de 33 · todos los logros*; un clic lleva a la
parte. **En la página Inicio**, un nivel obtenido hoy se anuncia una vez en *En curso* (*Nuevo logro: Finales dominados,
plata (12 sin fallo)*, con *· y 2 más* cuando llegaron varios el mismo día): un clic abre la parte y la línea se va; si
no, se va el siguiente día de entrenamiento. Sin sonido, sin ventana; espera mientras se juega en directo en Lichess una
de sus partidas.

*Ocultar los logros* los quita de la página Inicio y de la parte Hoy: se siguen contando, y la parte se queda, con
*Mostrar los logros* para recuperarlos. Ctrl+K tiene *Logros* y *Ocultar los logros*, o *Mostrar los logros*.

Todo se cuenta en su equipo, en segundo plano, a partir de los registros que su entrenamiento ya guarda, cada vez que la
página Entrenamiento o la página Inicio aparece a la vista; nada sale de la máquina, y no hace falta ninguna cuenta. El
`achievements.json` del perfil guarda los niveles obtenidos y cuándo, si están ocultos, lo que Inicio ya ha dicho, y los
días de entrenamiento vistos: un día contado una vez se queda, ya que algunos registros solo guardan su último día.

## La página Jugar
<!-- en: the-play-page 2d5c7900 -->

La página **Jugar** tiene tres partes: *Contra un motor*, una partida contra un motor de su biblioteca o un rival de
estilo humano, jugada en la página Tablero; *Un torneo*, un torneo propio entre motores (consulte [Un torneo
propio](#un-torneo-propio)); y *En Lichess*, sus partidas de Lichess jugadas desde RookStudio (consulte [En
Lichess](#en-lichess)) y las arenas y los torneos suizos de Lichess (consulte [Arenas y torneos
suizos](#arenas-y-torneos-suizos)); vuelve la última parte mostrada. Está en la barra lateral tras la página
Entrenamiento, en las vistas *Estudio* y *Todo*. Una vista que creó antes no cambia sola: la página Inicio ofrece una
vez añadirla a la vista mostrada (*Añadirla a …*, o *Ahora no*), y mientras tanto Ctrl+K *Jugar contra un motor* (o
*Jugar en Lichess*) lleva allí, igual que *Jugar contra un motor* en la página Inicio y *La página Jugar* en la tarjeta
*Jugar una partida…* de la página Tablero. Contra un motor, nada sale de la máquina: el motor funciona en ella. Mientras
se juega en directo en Lichess una de sus partidas, la página lo indica y no inicia ninguna partida contra un motor
(consulte [Juego limpio](#juego-limpio)).

### Contra un motor
<!-- en: against-an-engine 540fdca6 -->

La elección se conserva para la próxima partida: una vez hecha, basta con *Jugar* (Intro). El rival, su fuerza y sus
aperturas están a la izquierda; usted, el objetivo, la ventaja, las ayudas y su rating a la derecha, con *Jugar* debajo.

- **El rival**: un motor de su biblioteca, con las fuerzas que admite; uno que no juega las reglas elegidas aparece en
  gris, con el motivo (*Gaia 4.5.1 solo juega ajedrez y Chess960*).
- **Su forma de jugar**, con botones debajo: *Un motor*, la mejor jugada con su fuerza; *Como un humano*, Maia-3 en
  lugar del motor (consulte [Un rival de estilo humano](#un-rival-de-estilo-humano)); *Buscando posibilidades
  prácticas*, a fuerza máxima, la más difícil de sus buenas jugadas (consulte [Posibilidades
  prácticas](#posibilidades-prácticas)); *Dejándole tácticas*, con su fuerza, de vez en cuando una jugada que le deja
  una táctica (consulte [Tácticas por encontrar](#tácticas-por-encontrar)). Una forma que las reglas desactivan aparece
  en gris, con el motivo. Sin ningún motor en la biblioteca, los botones siguen ahí: *Como un humano* no necesita
  ninguno.
- **Su fuerza**. Elija cómo ajustar la fuerza del motor. Con `UCI_Elo` puede hacer que siga su rating (véase [Su
  rating contra motores](#su-rating-contra-motores)). *Nivel* usa la escala del motor. Por ejemplo, se desconoce el
  Elo equivalente al 60 % de `Strength (sop)`. Abra *Opción de fuerza…* y seleccione otra opción numérica en
  *Fuerza* en la ficha del motor. El valor elegido en Jugar se aplica solo a la partida.
  La profundidad limita la búsqueda en medias jugadas y los nodos limitan el trabajo por jugada. El reloj sigue en
  marcha en ambos casos. Vuelva a leer el motor WinBoard para detectar `nps`. Con un adaptador WB2UCI externo se
  ocultan ambos límites. *Tiempo por jugada* sustituye solo el reloj del motor. *Ajustes de los motores* conserva
  los valores de la ficha. *Fuerza máxima* elimina los límites elegidos aquí y desactiva `UCI_LimitStrength`. Maia-3
  usa su propio rating y tiempo de reflexión. Para las posibilidades prácticas el motor juega a fuerza máxima.
- **Su estilo: sus aperturas**, lo que juega antes de sus propias jugadas: *Las suyas* (sin libro); *Sus bases de datos*
  (las jugadas más frecuentes allí, en todas sus bases de datos con árbol de aperturas o en una de ellas); *Su
  repertorio* (las jugadas contra las que se preparó usted, y luego el motor; usted juega con el color del repertorio,
  que elegirlo fija); *Las partidas de un jugador* (las jugadas que un jugador hizo con el color del motor, de una base de
  datos llamada *Lichess · nombre*, como la que crea preparar una partida contra él, consulte [Preparar una
  partida](#preparar-una-partida)); *Un libro de la biblioteca* (un libro Polyglot o CTG de la página Libros, sin sus
  jugadas a evitar). *Variar* elige al azar entre las jugadas hechas al menos 5 veces, con la frecuencia con la que se
  hicieron (las de un libro con la frecuencia que indican sus pesos, las de un repertorio todas con la misma
  frecuencia); sin marcar, la jugada más frecuente, primero la jugada principal de un libro. Cuando sus aperturas no
  tienen jugada para la posición, el motor juega hasta el final. Su estilo son sus aperturas: los ajustes propios del
  motor se quedan en su ficha. Con una ventaja, las aperturas encuentran posiciones que no tienen, y el motor juega
  desde la primera jugada. En Chess960 y en las variantes, solo las suyas: ninguna base de datos ni ningún libro tiene
  sus inicios.
- **Usted**: blancas, negras o al azar; el ritmo de juego, un botón (*15 + 10*, *40 jugadas en 90 min, luego 30 min + 30
  s*, *10 s por jugada*…) u *Otro…*, *El mismo para ambos* o, sin marcar, uno propio del motor (tiempo desigual),
  consulte [Ritmos de juego](#ritmos-de-juego); *Piensa durante su tiempo (ponder)*, para *Un motor*, desactivado de
  entrada. **Desde**: *la posición inicial*, *la posición del Tablero*, o *una partida de peones*, reyes y peones en sus
  casillas habituales para la técnica de los finales de peones: *Ocho peones contra ocho*, *Seis contra seis, con el
  centro abierto*, *Tres contra tres en un flanco*, *Cuatro contra tres en un flanco*, *Cuatro contra tres, un peón en
  el otro flanco*. **Las reglas**: *Ajedrez*, *Chess960* (al azar en cada partida, o por su número), o una de las siete
  variantes de Lichess (consulte [Variantes del ajedrez](#variantes-del-ajedrez)).
- **La ventaja**: lo que el motor da al principio: nada, su peón f, su caballo b, su torre a (y con ella el enroque de
  ese lado) o su dama; una pieza que no tiene donde empieza aparece en gris, y Chess960 y las variantes no tienen
  ninguna. *Deshacer una jugada* (permitido salvo que se desmarque) y las *Pistas* (3 por partida) también son ventajas,
  y se cuentan.
- **El aviso**: *Avisarme antes de una jugada perdedora*, desactivado de entrada, retiene una jugada que pierde 2 peones
  o más frente a la mejor, o que cambia el resultado esperado, antes de que el motor la vea (consulte [La partida contra
  un motor](#la-partida-contra-un-motor)). Está en gris mientras se juega en Lichess una de sus partidas, y una partida
  en Lichess, por puntos o amistosa, nunca lo tiene (juego limpio). Ctrl+K *Avisarme antes de una jugada perdedora*, o
  *Dejar de avisarme antes de una jugada perdedora*.
- **Sus observaciones**: *Sus observaciones durante la partida*, desactivado de entrada, deja que el motor hable durante
  la partida (consulte [Las observaciones del rival](#las-observaciones-del-rival)).
- **El objetivo**: *Ninguno: una partida*, o una posición que jugar hasta el final con un objetivo, con cada una de sus
  jugadas calificada (consulte [Jugar una posición](#jugar-una-posición)).
- **Su rating contra motores**, sobre *Jugar*, y *Contar esta partida*: una partida que puede contar aparece marcada de
  entrada, con sus jugadas deshechas, pistas, aviso y observaciones entonces bloqueados, en gris en la tarjeta de la
  ventaja (consulte [Su rating contra motores](#su-rating-contra-motores)).

La partida cuenta en el presupuesto de núcleos (los hilos del motor, como en una partida jugada desde el tablero; el
único hilo de Maia-3); la línea junto a *Jugar* lo indica (*ocupados también durante su tiempo (ponder)* cuando hace
ponder), y la página indica cuándo la máquina está llena.

### Ritmos de juego
<!-- en: time-controls 017daaaa -->

La fila *Ritmo de juego* de la tarjeta **Usted** de la página Jugar tiene sus botones: *3 + 2*, *5 + 3*, *15 + 10*, *90
+ 30* (minutos, luego segundos añadidos por jugada), el clásico *40 jugadas en 90 min, luego 30 min + 30 s*, y *10 s por
jugada*. **Otro…** abre un editor debajo:

- **Periodos**, tres como máximo: *Periodo 1*, tantas *jugadas en* tantos minutos, más segundos por jugada; 0 jugadas,
  *(el resto) en*: el resto de la partida. *+ Un periodo* añade uno (el anterior pasa entonces a contar 40 jugadas, si
  duraba hasta el final), *Quitar* quita uno. Lo que sobra de un periodo pasa al siguiente; un último periodo que cuenta
  jugadas se repite.
- **Tras cada jugada**: *un incremento*, los segundos añadidos tras la jugada, o *un retardo*: el reloj espera esos
  segundos en cada jugada antes de descontar, y el tiempo no usado no se gana.
- **O** *un tiempo fijo por jugada · 10 s*, los segundos del campo de al lado: el motor emplea ese tiempo en cada
  jugada, ni más ni menos.

Lo que se ajusta ahí pasa a ser el primer botón, que se conserva para la próxima vez. *El mismo para ambos*, sin marcar,
da al motor un ritmo de juego propio: dos filas, *Su ritmo de juego* y *El del motor*, cada una con sus botones; el
tiempo desigual también es una ventaja. Con un tiempo fijo por jugada para ambos, *Usted también: 10 s por jugada (si
no, sin reloj)*: marcado, cada una de sus jugadas tiene ese tiempo, y una jugada que lo supera pierde por tiempo; sin
marcar, usted juega sin reloj.

Durante la partida, el reloj de cada bando está en su franja; un bando sin reloj no tiene ninguno, y un reloj detenido
aparece en gris. Con periodos o un retardo, una línea bajo el tablero dice en qué punto está: *Periodo 1: 40 jugadas en
1 h 30 · jugada 12, quedan 29 jugadas · luego 30 min + 30 s por jugada*, y el retardo cuando lo hay. Un reloj DGT sigue
la partida, detenido durante un retardo y durante la pausa (consulte [Tableros
electrónicos](#tableros-electrónicos)).

Al motor se le dice lo que UCI prevé: las jugadas que quedan hasta el próximo control (`movestogo`); con un retardo, su
tiempo restante más el retardo de esta jugada y sin incremento, que es lo que puede gastar antes de que caiga su
bandera; con un tiempo fijo, `movetime`. Un motor con un tiempo fijo por jugada nunca pierde por tiempo: si se retrasa,
se le pide que se detenga, y se toma su jugada.

*Piensa durante su tiempo (ponder)*, en la tarjeta **Usted** para *Un motor*, hace que busque sobre la respuesta que
espera mientras usted piensa: más fuerte al mismo ritmo de juego, con sus hilos ocupados mientras tanto. Su franja dice
*piensa durante su tiempo*, la tarjeta de la partida *Le toca mover · Gaia 4.5.1 piensa durante su tiempo*; lo que
espera y lo que encuentra nunca se muestran. Un motor sin ajuste `Ponder` no hace ponder, ni uno que no dice qué
respuesta espera (algunos no lo dicen a fuerza limitada). Maia-3 no busca: el ritmo de juego no lo hace ni más fuerte ni
más débil. Las posibilidades prácticas y las tácticas dejadas toman su tiempo del tiempo del motor, y ninguna hace
ponder.

La partida escribe su ritmo de juego como lo hace el estándar PGN: `TimeControl` `180+2`, `40/5400:1800+30` (periodos,
en segundos), `1/10` (un tiempo fijo por jugada), `-` para un bando sin reloj, `WhiteTimeControl` y `BlackTimeControl`
cuando los bandos difieren; `TimeDelay` `5` para un retardo (`0:30` cuando los retardos de los periodos difieren). Con
periodos o un retardo, cada jugada lleva su reloj (`[%clk]`), para que la partida terminada siga mostrando los relojes.
Un torneo propio usa los mismos botones para las partidas de usted (consulte [Un torneo propio](#un-torneo-propio)).

### Un rival de estilo humano
<!-- en: a-human-like-opponent 4a00eaba -->

*Como un humano*, entre las formas de jugar de la tarjeta del rival de la página Jugar, pone a Maia-3 en lugar del
motor: una red a la que sus autores (CSSLab, University of Toronto) enseñaron las jugadas de los jugadores de Lichess,
en todos los ratings de 600 a 2600. Juega como lo hacen los jugadores del rating elegido, errores incluidos: elige su
jugada al azar con las frecuencias de las jugadas de ellos, no siempre la más frecuente, de modo que la misma posición
no siempre trae la misma jugada. No busca: no hace falta ningún motor ni ninguna tarjeta gráfica, una jugada en unos 13
ms en un hilo con el modelo 5M, una red que lee y calcula el propio RookStudio. Lee las ocho últimas posiciones de la
partida, no solo la actual, como hacen los jugadores. Medido en partidas de Lichess, predice la jugada que eligió el
jugador entre 2 y 4,5 puntos porcentuales más a menudo que Maia 1, que RookStudio usaba antes.

- **Su rating**: un control deslizante de *600* a *2600* en pasos de 50, en lugar de la fuerza del motor; ← y → también
  lo mueven en pasos de 50, con el número mostrado en grande junto a *Su rating*. Son ratings de blitz de Lichess: los
  de los jugadores de cuyas partidas aprendió. *A su nivel*, bajo el control deslizante, lo ajusta a su rating contra
  motores redondeado al múltiplo de 50 más cercano (si no, a su rating de rápidas de Lichess, si no a 1500) y lo sigue
  tras cada partida que cuente; mover el control deslizante lo desactiva (consulte [Su rating contra
  motores](#su-rating-contra-motores)). Como no busca, el ritmo de juego no lo hace ni más fuerte ni más débil. Una
  partida contra Maia-3 cuenta para su rating contra motores por su fuerza medida contra motores, no por el rating que
  se le da: ajustado a 1900, el 5M cuenta como 1440 (consulte [Su rating contra motores](#su-rating-contra-motores)).
- **El rating de su rival**: Maia-3 también tiene en cuenta el rating del jugador al que se enfrenta, y juega de otra
  forma contra uno más fuerte. Se le da el de usted: su rating contra motores, si no su rating de rápidas de Lichess, si
  no el mismo que el de Maia-3; la tarjeta dice cuál.
- **Su tiempo de reflexión**: un jugador se toma su tiempo cuando la jugada es difícil de encontrar y juega al instante
  una jugada que cae por su peso. Maia-3 también: la parte de su reloj que le corresponde (el tiempo restante dividido
  entre las jugadas que faltan en su periodo, 30 cuando no se cuentan, más 0,8 veces su incremento), multiplicada por lo
  difícil que es la jugada (de 0,1 cuando está seguro de su jugada, una recaptura, a 1,7 cuando varias jugadas son igual
  de probables), por 0,4 durante las seis primeras jugadas y por un factor de 0,5 a 1,5 que varía de una jugada a otra;
  nunca más de una cuarta parte de su reloj, para que nunca pierda por tiempo. Con un tiempo fijo por jugada, 0,6 de ese
  tiempo; sin reloj, unos 3 s. La tarjeta da lo que eso supone con el ritmo de juego elegido (*A 15 + 10: unos 3,8 s
  para una jugada de la que está seguro, hasta 1 min 04 s cuando duda*). Mientras tanto su reloj corre, y *Jugar ya*
  (Alt+M) le hace jugar al instante. En un torneo propio, sus partidas en las que usted no juega se juegan al instante,
  sin tiempo de reflexión.
- **Sus modelos**: ninguno viene con el programa. Mientras no hay ninguno en su perfil, la página Jugar ofrece el 5M en
  su lugar, *Maia-3 necesita una sola descarga*: 21 MB, *Descargar · Intro*, y después Intro de nuevo inicia la partida;
  *Jugar* lo espera y dice por qué. Viene de la página de sus autores en Hugging Face (huggingface.co/UofTCSSLab), en la
  revisión que indica RookStudio, verificado por su SHA-256 y guardado en la carpeta `networks/maia3` del perfil; no se
  envía nada más. Su licencia es la AGPL-3.0, y por eso se descarga en lugar de venir con el programa: RookStudio lo
  calcula con su propio código. El 23M (92 MB, que predice la jugada de los jugadores de 0,5 a 2 puntos porcentuales más
  a menudo que el 5M, unos 50 ms por jugada) se ofrece en su tarjeta del selector de motores (consulte [Motores
  populares](#motores-populares)); juega el modelo más grande de su perfil.
- **Las redes de Maia 1**: las nueve redes de 1100 a 1900 que descargó una versión anterior ya no se usan. La tarjeta
  del selector de motores lo indica; *Quitarlas…* muestra sus archivos y su tamaño, y *Moverlas a la papelera* las lleva
  allí, desde donde se pueden recuperar. Sus partidas contra *Maia 1500* se quedan como están, también las contadas en
  su rating, con su ajuste. Una partida conservada contra Maia 1 continúa con Maia-3 al mismo rating, y lo mismo un
  torneo empezado con Maia 1, cuya tarjeta lo indica una vez; una partida que contaba cuando empezó sigue contando, con
  la fuerza medida de Maia-3.
- **En la partida**: sus aperturas según lo elegido (*Las suyas*: las jugadas de los jugadores de su rating desde la
  primera jugada). Si se le ofrecen tablas, las acepta cuando espera menos de un tercio del punto aproximadamente, o
  nada mejor que la igualdad tras 20 jugadas. Nunca hace ponder. La tarjeta de la partida dice *Contra Maia-3 1500 ·
  como un jugador de 1500*; la etiqueta `Strength` de la partida indica también el modelo, `Maia-3 5M 1500`; las
  partidas de Maia 1 decían `Maia 1500`.
- **En otros lugares**: en los finales del entrenamiento, el defensor de un final ganado puede ser *como un humano,
  Maia-3 a 1500* (consulte [Finales contra las tablas](#finales-contra-las-tablas)); las jugadas prácticas del Tablero
  ganan una columna *Jugada a 1500*, la proporción de jugadores del rating de la página Jugar que harían cada candidata
  (*46 %*: el 46 % de los jugadores de 1500 la jugaría), una vez que Maia-3 está en su perfil (consulte [Jugadas
  prácticas](#jugadas-prácticas)). Las posibilidades prácticas sopesan sus respuestas con él (consulte [Posibilidades
  prácticas](#posibilidades-prácticas)), y un torneo propio admite a Maia-3 a cualquier rating entre sus jugadores
  (consulte [Un torneo propio](#un-torneo-propio)). *Juega como* de un jugador lee sus jugadas con el 5M (consulte
  [Juega como](#juega-como)). Chess960 y las variantes lo desactivan: aprendió de partidas estándar.

Ctrl+K *Jugar contra un rival de estilo humano* abre la página Jugar con él. Lo que sale de la máquina: el archivo
descargado, cuando usted hace clic; nada durante una partida.

### Posibilidades prácticas
<!-- en: practical-chances eb04c9e6 -->

*Buscando posibilidades prácticas*, entre las formas de jugar de la tarjeta del rival, hace que el motor juegue a fuerza
máxima, pero que elija entre sus jugadas igual de buenas la más difícil de afrontar para usted: en un final igualado,
decenas de jugadas mantienen el 0,00, y juega la que le deja más respuestas que pierden.

- **Sus jugadas**: las que están a 0,10 peones o menos de su mejor, o, con 5 piezas o menos y tablas en su disco, las
  que mantienen el resultado de las tablas. Para cada una, se buscan sus respuestas: una que queda un peón o más por
  detrás de su mejor respuesta, o que cambia el resultado de las tablas, pierde.
- **Sus respuestas sopesadas**: con Maia-3 en su perfil (consulte [Un rival de estilo
  humano](#un-rival-de-estilo-humano)), cada respuesta cuenta por la proporción de jugadores de su rating (el de la
  página Jugar, *A su nivel* o elegido) que la harían; sin él, cada una cuenta uno, y una amenaza directa pesa demasiado
  (un peón que ataca a un caballo: toda respuesta salvo la jugada del caballo pierde). La tarjeta de fuerza ofrece
  entonces Maia-3 en su lugar, *Descargar · Intro*; si no, no se descarga nada para ello.
- **Mientras no esté peor** (−0,30 o mejor): ni repetición de una posición de la partida, ni tablas muertas (por las
  reglas, o por las tablas tras una captura), ni material devuelto, siempre que otra de sus jugadas lo evite. Peor,
  juega su mejor jugada; ganando (un mate, o una victoria según las tablas), también juega su mejor jugada, para que una
  victoria se convierta y no se alargue.
- **Su tiempo**: el que emplearía de todos modos en la jugada, un tercio para encontrar sus jugadas igual de buenas que
  su mejor (10 líneas como máximo), el resto para sopesar sus respuestas a 8 de ellas como máximo; con las tablas, un
  instante. No piensa durante su tiempo; *Jugar ya* juega la mejor elección sopesada hasta entonces.

Necesita un motor con un ajuste `MultiPV`: sin él, la tarjeta lo dice, y el motor juega su mejor jugada. Su fuerza es
su fuerza máxima: sin control deslizante, sin nivel que elegir al final, y la partida no cuenta para su rating; su
etiqueta `Strength` es `full, practical chances`. *Jugar esta posición contra el motor* conserva esta forma de jugar.
En los finales del entrenamiento, las posibilidades prácticas pueden ser el rival, con tablas en su disco: el defensor
de un final ganado (entre las jugadas que mantienen el resultado de las tablas, la que le deja más formas de tirar la
victoria) o el atacante de uno en tablas (la jugada que le deja más respuestas que pierden), consulte [Finales contra
las tablas](#finales-contra-las-tablas). Ctrl+K *Jugar contra un motor que busca posibilidades prácticas*.

### Tácticas por encontrar
<!-- en: tactics-left-to-find 207aed52 -->

*Dejándole tácticas*, entre las formas de jugar de la tarjeta del rival, hace que el motor juegue con su fuerza (se
aplica el control deslizante) y, de vez en cuando, una jugada de aspecto sólido que le deja una táctica: una sola
jugada suya gana. Nada dice cuándo durante la partida; la tarjeta de la partida solo dice que lo hace (*dejándole
tácticas: media, una por partida como máximo*).

- **La táctica**: *fácil*, la jugada ganadora captura una pieza sin defensa, o da mate; *media*, un jaque o una captura
  que inicia una combinación; *difícil*, una jugada tranquila. Solo se deja el tipo elegido.
- **Cuántas**: *como máximo una por partida*, o *siempre que pueda (una cada 8 jugadas como máximo)*.
- **Cuándo**: solo en una partida disputada (su evaluación a 2 peones o menos), de la jugada 10 a la jugada 40. Una de
  sus jugadas es apta cuando parece sólida a primera vista (a un peón o menos de la mejor, a una jugada de profundidad)
  y tras ella su mejor jugada gana 2 peones o más mientras la siguiente gana 0,5 como máximo. Ni una recaptura en la
  casilla recién tomada, ni la salida de un jaque con tres jugadas o menos: esas las encuentra cualquiera.
- **Su tiempo**: el motor de análisis comprueba sus jugadas, en un hilo (sin él, el propio programa del rival a su
  fuerza máxima), durante el tiempo del propio motor: como máximo la mitad del tiempo que tomaría la jugada, cargado a
  su reloj. No piensa durante su tiempo. Un motor para las comprobaciones sin ajuste `MultiPV` no puede sopesarlas: la
  partida sigue sin tácticas, y la tarjeta dice por qué.

Medido en 30 partidas de Lichess: 0,7 ocasiones por bando y partida, sobre todo difíciles o medias; una fácil es rara.
A un ritmo rápido las comprobaciones tienen menos tiempo, y llegan menos.

Al final, bajo el resultado: *Le dejó 2 tácticas: encontradas 1, falladas 1*, una fila para cada una (*Jugada*, *Jugó*,
*La jugada ganadora* y lo que gana, *Usted*: *encontrada*, o su jugada y su evaluación, *fallada*); un clic, o ↓ y luego
Intro, abre su posición en el Tablero, con la jugada ganadora como variante con su línea. Si no llegó ninguna del tipo
elegido: *No surgió ninguna ocasión de este tipo en esta partida.* Cada una fallada se convierte en una tarjeta del
repaso del día, como sus errores: su posición, donde una sola jugada gana (consulte [El repaso del
día](#el-repaso-del-día)). La partida guardada tiene un comentario tras cada una (*Dejada a propósito: 30.Txg6 ganaba
una pieza (+3.10).*), las líneas ganadoras de las falladas como variantes, y las etiquetas `Chances` y `ChancesFound`,
sus recuentos.

La partida no cuenta para su rating (se equivoca a propósito); sus resultados se cuentan aparte bajo el final (*1
partida dejándole tácticas, contada aparte: encontradas 1 de 2*). No se deja ninguna táctica en una posición jugada con
un objetivo, ni en una variante. Ctrl+K *Jugar contra un motor que le deja tácticas*.

### Las observaciones del rival
<!-- en: the-opponents-remarks c6f1a7e6 -->

*Sus observaciones durante la partida*, en la tarjeta de la ventaja de la página Jugar (desactivado de entrada), hace
que el rival hable durante la partida: frases cortas propias, bajo su nombre sobre el tablero.

- **La apertura**, una vez, en las quince primeras jugadas, cuando el catálogo le da nombre, y solo desde el inicio
  habitual: *Modern Defense: una elección combativa. Eso me gusta.*
- **Una buena jugada suya elogiada**: la única que aguanta (la siguiente mejor un peón o más peor, en una partida aún no
  decidida), un sacrificio que funciona (1,5 peones dados o más, con la evaluación a 0,3 o menos de la mejor), o una
  táctica que le dejó, encontrada (consulte [Tácticas por encontrar](#tácticas-por-encontrar)): *Bien visto, Cc7+: un
  ataque doble.* Nunca una recaptura, ni la salida de un jaque con tres jugadas o menos.
- **Su estado de ánimo**, tras su jugada, cuando su propia evaluación cruza un peón o tres, en un sentido u otro, a
  veces con un hecho de la posición: *Mi peón pasado en d3 podría llegar lejos. Las cosas me van bien.*
- **Un aviso**, tras su jugada, cuando las pistas están permitidas en la partida: una pieza suya que podría ganar, o un
  mate con el que amenaza; nombrando la pieza, nunca la jugada: *Cuidado, nada defiende su caballo en c3.*

Una cada tres de sus jugadas como máximo, ninguna mientras a su reloj le queden menos de 30 segundos; tras una jugada
que le deja una táctica, nada hasta que usted haya respondido. Una observación se queda bajo su nombre durante dos de
sus jugadas, o hasta la siguiente; la tarjeta de la partida conserva las tres últimas, cada una con su jugada y su tipo
(*12. su estado de ánimo*). Nada de ellas se escribe en la partida guardada, se dice en voz alta o suena. Ctrl+K
*Desactivar sus observaciones* (o *Activar sus observaciones*) actúa durante una partida a partir de su próxima jugada,
y marca también la casilla de la página Jugar.

Son una ayuda: *Contar esta partida* marcado las bloquea, y una partida que podía contar no cuenta con ellas (*No
cuenta: sus observaciones durante la partida son una ayuda.*; la tarjeta de la partida: *no cuenta: sus observaciones
son una ayuda*). Nunca mientras se juega en Lichess una de sus partidas, ni en una variante (sus frases se hacen con
hechos del ajedrez). Sin modelo de lenguaje: los hechos vienen de los detectores del comentario, el estado de ánimo de
la propia búsqueda del motor (de lo que Maia-3 espera de la partida), el elogio del motor de análisis, que sopesa sus
jugadas mientras usted piensa, en un hilo, 3 segundos como máximo; sin motor de análisis, solo se elogia una táctica
encontrada.

### La partida contra un motor
<!-- en: the-game-against-an-engine 5507f658 -->

*Jugar* lleva la partida a la página Tablero, en una vista para estudiar: el tablero girado hacia su lado, los relojes
en marcha en las franjas de los jugadores (la del motor con su fuerza), y sobre la columna la tarjeta de la partida: el
rival y su fuerza (*Contra Gaia 4.5.1 · Elo 1600*), el ritmo de juego y sus aperturas, a quién le toca, luego *Jugar ya
· Alt+M* mientras el motor busca, *Pausa · P*, *Ofrecer tablas*, *Abandonar…*, *Deshacer jugada · Ctrl+Z*, *Pista ·
Alt+H (quedan 3)*, *Detener*. Una partida de un torneo nombra el torneo y su ronda (*Torneo de diciembre · ronda 3*);
una partida que cuenta lo dice (*Cuenta para su rating contra motores: sin deshacer jugadas, sin pistas, sin aviso, sin
observaciones; las ayudas vuelven con el resultado.*).

- Haga sus jugadas en el tablero, o escríbalas: la primera letra de una jugada abre el campo, e Intro la juega.
- **Las ayudas están ocultas hasta el final**: las pestañas Análisis, Árbol, Referencias y Preguntas, el análisis
  (Alt+A), la amenaza, el análisis de la partida (Alt+G), las tablas de finales y el asistente. El motor tampoco muestra
  nada de su búsqueda: sus evaluaciones llegan con la partida terminada. *Mostrarlas*, en la tarjeta o en lugar de una
  pestaña, las devuelve durante la partida, que queda entonces marcada *con ayudas*; una partida que cuenta no tiene
  *Mostrarlas*.
- *Deshacer jugada* (Ctrl+Z) deshace su última jugada y la respuesta del motor, o su jugada mientras el motor piensa,
  con los relojes como estaban antes: se cuenta, y se escribe en la partida.
- *Pista* (Alt+H): cuando le toca, la escalera de pistas a partir de un segundo de búsqueda del motor de análisis
  (consulte [Pistas, paso a paso](#pistas-paso-a-paso)): el momento, la idea, la pieza marcada con un círculo azul, y
  luego la jugada como flecha verde, con Alt+H otra vez para cada paso. Tres posiciones por partida: los pasos subidos
  en una cuentan como una sola pista, escrita en la partida.
- **El aviso antes de una jugada perdedora**, cuando se eligió en la página Jugar: mientras piensa, el motor de análisis
  sopesa todas las jugadas legales, en un hilo, y se detiene mientras juega el motor. Una jugada que hace va al motor
  salvo que pierda 2 peones o más frente a la mejor, o que convierta una victoria en tablas o en derrota, o unas tablas
  en derrota (una victoria por encima del 90 % de las posibilidades, unas tablas entre el 30 y el 70 %, una derrota por
  debajo del 10 %, para que un cambio pequeño no cruce una línea); una jugada que conserva una victoria nunca se
  retiene. Una jugada retenida se queda como flecha naranja, y una banda sobre el tablero dice lo que pierde y la
  respuesta del motor (*12.Bg5 pierde una pieza: 12…hxg5.*): *Pensarlo otra vez · Esc* la deshace, y el aviso se cuenta;
  *Jugarla de todos modos · Intro* la juega, y la partida dice *Jugada pese al aviso.* tras ella. Una jugada hecha antes
  de que la búsqueda sea lo bastante profunda la espera 1,5 segundos como máximo (*Su jugada se sopesa antes de que el
  motor la vea…*), con su reloj corriendo. La tarjeta cuenta los avisos hasta ahora.
- *Jugar ya* (Alt+M, o Ctrl+K *Hacer que el motor juegue ya*), mientras el motor busca: detiene su búsqueda y juega
  enseguida la mejor jugada que encontró; el tiempo que empleó queda empleado.
- *Pausa* (P, o Ctrl+K *Pausar la partida*): ambos relojes se detienen, y una banda sobre el tablero dice desde cuándo
  (*En pausa · ambos relojes detenidos desde hace 4 s · P o Reanudar continúa*). La búsqueda del motor se detiene, y
  vuelve a empezar sobre la misma posición al reanudar, con su reloj como estaba: el tiempo que había usado, como el
  suyo, queda usado. Mientras tanto no se juega nada, ni se deshacen jugadas, ni hay pistas ni ofertas de tablas. P otra
  vez, *Reanudar · P* o Ctrl+K *Reanudar la partida* continúa. Una partida que cuenta oculta el tablero durante la
  pausa, como en una partida aplazada con jugada secreta (*Oculto durante la pausa*). La partida escribe cuántas pausas
  tuvo (`Pauses`).
- *Ofrecer tablas*: el motor responde con su próxima jugada. Acepta las tablas cuando va a recibir mate o está
  claramente peor, o cuando no está mejor tras 20 jugadas; una jugada de sus aperturas las rechaza. Maia-3 tiene su
  propia regla (consulte [Un rival de estilo humano](#un-rival-de-estilo-humano)).
- *Abandonar…* pide Intro, o un segundo clic, en unos segundos; *Detener* termina la partida sin resultado, guardada tal
  cual.
- Donde terminaron las aperturas del motor, la notación lo indica (*fin de su repertorio · luego el motor*).
- Con periodos o un retardo, la línea bajo el tablero dice en qué punto está su reloj (consulte [Ritmos de
  juego](#ritmos-de-juego)); las observaciones del rival se muestran bajo su nombre (consulte [Las observaciones del
  rival](#las-observaciones-del-rival)).

Cerrar RookStudio durante la partida la conserva: en el próximo inicio vuelve a la página Tablero, con sus relojes
esperando hasta que la reanude (*Reanudar*, Intro) o la detenga (*Detenerla*); una partida en pausa vuelve entonces en
pausa, y P o Intro continúa. Otra partida abierta mientras tanto en el tablero deja la suya en marcha, con su reloj
corriendo cuando le toca: *Volver a la partida* la recupera.

### Después de la partida
<!-- en: after-the-game a9e13ea6 -->

Al final, las ayudas vuelven, y la tarjeta dice cómo terminó la partida (*Tablas: triple repetición en la jugada 34*,
con la jugada contada desde el número propio del inicio), contra qué y cómo: la fuerza, su color, el ritmo de juego, las
jugadas deshechas, las pistas, los avisos, con o sin ayudas; el nuevo rating de una partida que cuenta bajo el resultado
(*1529 (−16)*, consulte [Su rating contra motores](#su-rating-contra-motores)). La partida se guarda en la base de datos
**Mis partidas contra motores**, creada con la primera partida, con sus ajustes en sus etiquetas: `Strength`
(`UCI_Elo 1800`, `nodes 1000`, `full`, `Maia-3 5M 1500`, `full, practical chances`), `Openings` (`repertoire Najdorf`,
`database Mine`, `databases`, `player Somebody`, `book Human`, `engine`), `Handicap` (`knight b8`, con la posición
inicial), `Takebacks`, `Hints`, `Warnings` (cuando el aviso estaba activado), `Aids`, `Pauses`; `WhiteElo` y `BlackElo`
para una partida que cuenta, `Variant` para la de una variante. Ctrl+S la vuelve a guardar allí tras un cambio.

- *Revisarla* (Intro): el análisis de la partida, como hace Alt+G (consulte [La revisión de una
  partida](#la-revisión-de-una-partida)); una vez revisada, sus errores en ella se convierten en ejercicios (consulte
  [Sus errores como ejercicios](#sus-errores-como-ejercicios)) cuando sus nombres dicen que la partida es suya (consulte
  [Sus nombres](#sus-nombres)). Una partida de una variante no tiene: la revisión solo conoce el ajedrez.
- *Revancha, con los colores invertidos*: la misma elección, el otro color.
- *Cambiar los ajustes*: la página Jugar.
- *Cerrar*: la partida se queda en el tablero como cualquier otra.

Una partida de un torneo tiene, en lugar de la revancha, cómo va usted en él y *Siguiente partida · Intro* (consulte [Un
torneo propio](#un-torneo-propio)). Contra un motor que le deja tácticas, las tácticas que le dejó aparecen bajo la
tarjeta (consulte [Tácticas por encontrar](#tácticas-por-encontrar)).

Debajo, **sus partidas contra ese motor a ese nivel**: ganadas, tablas y perdidas, las que tienen ayudas aparte y sin
contar, las que tuvieron una jugada retenida por el aviso, las posiciones jugadas con un objetivo y las partidas que le
dejan tácticas contadas aparte, las partidas de una variante aparte de las de ajedrez, y dónde perdió la última (*un
final de torres*), indicando si está entre sus ejercicios. El siguiente nivel se elige ahí o en la página Jugar: nada
sube solo. Tras una partida que cuenta, su rating contra motores en su lugar, con *A su nivel* para la próxima partida;
buscando posibilidades prácticas, no hay nivel que elegir. Cada partida es también una línea del `play/games.jsonl` del
perfil.

### Su rating contra motores
<!-- en: your-rating-against-engines 53ff01fd -->

Sus partidas contra motores pueden darle un rating propio, aparte del de Lichess y del de los ejercicios, solo en este
equipo. Sobre *Jugar*, la tarjeta **Su rating contra motores** lo muestra (*1540*, luego *± 72 · 30 partidas · −38 en
30 días* y su curva), o *aún ninguno: desde 1500* (*desde su rating de rápidas de Lichess (1620)* con una cuenta
vinculada), con *El historial ›*.

**Contar esta partida**, debajo, marcado de entrada, se ofrece cuando la partida puede contar, con lo que cuenta el
rival (*Gaia 4.5.1 cuenta como 1500, el Elo al que está ajustado (UCI_Elo).*); cuando no puede, aparece en gris y dice
por qué (*No cuenta: una partida con ventaja.*). Una partida cuenta cuando:

- su rival tiene una fuerza declarada: un motor ajustado por su Elo (`UCI_Elo`), o Maia-3 a un rating, que cuenta por
  su fuerza medida contra motores (más abajo);
- se juega desde la posición inicial, tal cual: sin objetivo, sin ventaja (sus aperturas de un libro o de una base de
  datos están bien);
- ambos bandos tienen el mismo ritmo de juego, 3 minutos por jugador como mínimo, medido como el tiempo para 40
  jugadas: la base más 40 veces el incremento (los periodos tal como llegan en esas 40 jugadas, un retardo como un
  incremento, un tiempo fijo por jugada 40 veces): 3 + 0 cuenta, 2 + 1 no;
- termina con un resultado: mate o tablas por las reglas, su abandono, tablas acordadas, una pérdida por tiempo de
  cualquiera de los dos bandos.

No cuentan: un motor a fuerza máxima o con nodos por jugada (su fuerza no se conoce en su escala), un modelo de Maia-3
que RookStudio no nombra (un archivo distinto de su 5M y su 23M: no medido), las posibilidades prácticas, las tácticas
dejadas, un objetivo, una ventaja, ritmos de juego desiguales, un bando sin reloj, Chess960, otro inicio (la posición
del Tablero, una partida de peones), una variante, una partida detenida, un motor que se detiene o hace una jugada
ilegal, una partida en la que usted no movió; ni nunca una partida en Lichess.

**Maia-3 cuenta por su fuerza medida contra motores**, no por su rating, que es uno de Lichess (*Maia-3 a 1900 juega
como jugadores de 1900 de rating; su partida cuenta como 1440 contra motores (su fuerza medida contra un motor ajustado
por su Elo).*). Cada ajuste de cada modelo jugó 100 partidas contra Gaia 4.5.1 ajustado por su Elo, a 15 + 10; la tabla
cuenta linealmente entre los ajustes medidos, redondeando a 10, y de nuevo entre dos de sus columnas para un ajuste en
pasos de 50:

| Maia-3 ajustado a | 600 | 1100 | 1500 | 1900 | 2200 | 2600 |
|---|---|---|---|---|---|---|
| El 5M cuenta como | 600 | 1230 | 1330 | 1440 | 1530 | 1570 |
| El 23M cuenta como | 600 | 1260 | 1360 | 1510 | 1610 | 1610 |

Cada valor se conoce con un margen de 40 a 50 puntos, 100 por debajo de 1100. Por encima de 2200 un ajuste más alto
añade poco: Maia-3 no busca, y se estanca cerca de 1600 contra motores. Stockfish ajustado por su Elo lo valora de 80 a
180 puntos más bajo: son fuerzas en la escala de Gaia, como los Elo de los motores lo son en la de sus autores. El
modelo contado es el que juega (el 5M mientras no se haya descargado ninguno). El valor contado se guarda con la partida
cuando termina, para que una tabla posterior no reescriba su rating. Las partidas jugadas contra Maia-3 mientras una
versión anterior no lo contaba siguen sin contar, incluida una partida conservada de entonces; sus partidas contadas
contra Maia 1 por una versión anterior se quedan en su rating con su ajuste, y una partida conservada contra Maia 1, que
contaba cuando empezó, la continúa Maia-3, contada según la tabla del modelo que juega su final.

**Marcado, las ayudas se bloquean** para la partida: sin deshacer jugadas, sin pistas, sin aviso antes de una jugada
perdedora, sin observaciones, sin *Mostrarlas*. La tarjeta de la ventaja las pone en gris (vuelven cuando se desmarca);
Ctrl+Z, Alt+H y Ctrl+K lo dicen (*bloqueado: una partida que cuenta*). El análisis, el árbol, las tablas y el asistente
vuelven con el resultado, como en cualquier partida, y la pausa oculta el tablero (consulte [La partida contra un
motor](#la-partida-contra-un-motor)). Cerrar RookStudio conserva la partida para el próximo inicio, y sigue contando;
*Detener* la termina sin resultado, sin contar.

**La escala** es Glicko-2, como su rating de ejercicios: empieza en su rating de rápidas de Lichess cuando hay una
cuenta vinculada, si no en 1500, ± 350, y el *±* indica lo seguro que es, amplio durante las primeras partidas. Cada
partida cuenta frente a lo que cuenta el rival, ± 50. Un motor ajustado a 1500 no es un jugador de 1500 (su
escala es la de sus autores, medida contra otros motores): por eso el rating se lee *contra motores*, aparte de sus
otros ratings. Se vuelve a calcular a partir de las partidas del `play/games.jsonl` del perfil; no se envía nada, y no
hace falta ninguna cuenta. Una partida que cuenta se guarda con `WhiteElo` y `BlackElo`: su rating antes de ella, y lo
que contó el rival.

**A su nivel**, un botón de la tarjeta de fuerza (*A su nivel · 1540*), ajusta el `UCI_Elo` del motor a su rating,
dentro del rango en que juega el motor (la tarjeta lo dice cuando su rating queda fuera), y sigue su rating tras cada
partida que cuente; el control deslizante, *Fuerza máxima* o un nivel elegido al final lo dejan. Como un humano, es
Maia-3 a su rating, redondeado al múltiplo de 50 más cercano. Sin rating todavía, toma su rating de rápidas de Lichess,
si no 1500.

**El historial**, desde *El historial ›*, el recuadro de Inicio, el final de una partida que cuenta o Ctrl+K *Su rating
contra motores*, ocupa el lugar de la página: el rating, su ±, las partidas contadas, ganadas, tablas y perdidas, la
variación en 30 días; un gráfico de *30 días* o de *todo el periodo*, una marca por partida (ganada en azul, tablas en
gris, perdida en naranja), sus detalles bajo el cursor; un clic en una marca, o las flechas y luego Intro, abre su
partida en el Tablero; las últimas partidas que cuentan (*Gaia 4.5.1 en 1550*, *Maia-3 1900, contado como 1440*), con
un clic en una fila que abre su partida; *Lo que cuenta*,
*La escala* y *A su nivel* (*Elegirlo · 1540*). Esc, o *‹ La página Jugar*, vuelve atrás.

Al final de una partida que cuenta, *1529 (−16)* bajo el resultado, con el ± y lo que contó el rival; bajo las partidas
del nivel, el rating tras ella y *A su nivel · 1529* para la próxima partida. A partir de 5 partidas que cuentan, la
página Inicio tiene un recuadro **Contra motores**, junto a los ratings de Lichess (si no, solo): el rating, las
partidas, la curva de las veinte últimas y la variación en 30 días, con un clic que abre el historial. Ctrl+K *Jugar una
partida que cuente a su nivel* ajusta un motor por su Elo a su nivel (en lugar de las posibilidades prácticas o de las
tácticas dejadas, que no cuentan, y de Maia-3, que cuenta pero se estanca cerca de 1600 contra motores) e inicia la
partida, salvo que otra cosa de la elección le impida contar: la
página Jugar dice entonces qué.

### Jugar una posición
<!-- en: playing-a-position 635fbacb -->

Una posición de sus partidas, de un estudio o de un libro puede jugarse hasta el final contra el motor con un objetivo,
con cada una de sus jugadas calificada al momento frente a la mejor del motor. Ctrl+K *Jugar esta posición contra el
motor* en la página Tablero, o la tarjeta *Jugar una posición* de la parte Hoy, abre la página Jugar con la posición de
la página Tablero, y usted juega con el bando al que le toca. Su tarjeta **El objetivo** propone uno una vez que el
motor de análisis ha mirado el inicio durante un segundo, en un hilo: desde +3 a su favor, *Ganar*; desde +1, *Conservar
la ventaja*; si no, *Mantener las tablas*. Un clic lo cambia, o cambia su duración (*Duración*), y *Ninguno: una
partida* juega una partida normal; *Jugar* (Intro) empieza. Un objetivo necesita un motor para el análisis, y Chess960
y las variantes no tienen ninguno: desde la partida de una variante, la página Jugar se abre con su variante y la
posición, sin objetivo (consulte [Variantes del ajedrez](#variantes-del-ajedrez)).

- **Ganar**: hasta el mate, o una victoria que confirman las tablas de su disco; se juega hasta el final. Fallado por
  unas tablas o una derrota, o cuando la evaluación se queda por debajo de +1 durante 3 de sus jugadas seguidas.
- **Conservar la ventaja**, durante 4, 8, 12 (propuesto) o 20 de sus jugadas, o hasta el final: alcanzado una vez hechas
  con la evaluación aún en +1 o más tras la última, o por una victoria antes; fallado por debajo de +1 durante 3 jugadas
  seguidas, por debajo de +1 al final, o por unas tablas o una derrota.
- **Mantener las tablas**, con las mismas duraciones: alcanzado por unas tablas, por regla o acordadas, por una
  victoria, o una vez hechas las jugadas con la evaluación aún en −1 o más tras la última; fallado por una derrota, por
  debajo de −1 durante 3 jugadas seguidas, o por debajo de −1 al final.

La evaluación es la del motor de análisis tras cada una de sus jugadas. Hasta el final, *Conservar la ventaja* se
alcanza con una victoria y *Mantener las tablas* con unas tablas o una victoria.

Se juega como cualquier partida contra un motor (consulte [La partida contra un motor](#la-partida-contra-un-motor)),
siempre con sus tres pistas, con el rival en la forma de jugar elegida (*Como un humano*, *Buscando posibilidades
prácticas*), salvo las tácticas dejadas, que un objetivo desactiva. Mientras piensa, el motor de análisis sopesa todas
las jugadas, en un hilo, nunca mientras juega el motor; una jugada hecha antes de que pudiera juzgarla la espera 1,5
segundos como máximo. La columna muestra el objetivo, por dónde va (*4 de 12 jugadas*), la evaluación al inicio, un
aviso mientras está por debajo de la línea (*por debajo de +1 en 2 de 3 jugadas*), y una fila para cada una de sus
jugadas: su calificación, *la mejor*, *excelente*, *buena*, *imprecisión*, *error* o *error grave*, y los peones que
perdió, con *La mejor: 11.O-O-O (+2.80)* a partir de una imprecisión; luego lo que cambió, y lo que cambió la respuesta
del motor, solo cuando cambia un hecho: una amenaza de mate, el material, un ataque doble, una amenaza de ganar una
pieza, una clavada hecha o deshecha, el enroque y el resguardo del rey, los peones pasados, aislados, doblados y
retrasados, una ventaja de desarrollo, una torre en una columna abierta o en la séptima fila, un caballo en un puesto
avanzado (*Clava el caballo de f6 contra la dama de e7.*). La calificación es el juicio de la revisión (consulte [La
revisión de una partida](#la-revisión-de-una-partida)): las posibilidades que una jugada cuesta frente a la mejor, 5
puntos una imprecisión, 10 un error, 15 un error grave, o lo que le cuesta a la posición; la propia jugada del motor es
la mejor, una jugada que pierde menos de 2 puntos es excelente, las demás buenas. Lo que cambió sale de los hechos del
comentario, sin modelo de lenguaje. Una jugada hecha antes de que el motor pudiera sopesarla queda *sin calificar*.
Ctrl+Z deshace una jugada, que se cuenta, y su calificación desaparece; Esc (*Abandonar el objetivo · Esc*, en lugar de
*Detener*) termina ahí la partida, guardada tal cual, con sus jugadas calificadas. Una vez decidido el objetivo, la
partida se detiene.

Al final: el objetivo alcanzado o no, y por qué (*por debajo de +1 durante 3 de sus jugadas seguidas (jugadas 9 a 11 del
objetivo)*); la evaluación al inicio y tras su última jugada; su precisión, tal como la mide la revisión de una partida;
la cifra de cada calificación, las pistas y las jugadas deshechas; *Lo que cambió, en resumen*; y *Por repasar*, sus
errores y errores graves. *Jugar otra vez desde aquí* (Intro) juega el mismo inicio con el mismo objetivo y la misma
duración contra el mismo motor, *Abrir la partida en el Tablero* cierra la pantalla final, *Revisarla* analiza la
partida. La partida se guarda con sus demás partidas contra motores, con las etiquetas `Goal`
(`keep the advantage, 12 moves`, `win, to the end`) y `GoalResult` (`reached`, `not reached`), y se cuenta aparte en los
resultados del nivel (*2 posiciones jugadas con un objetivo, contadas aparte: 1 con el objetivo alcanzado*); cerrar
RookStudio durante ella conserva su objetivo y sus calificaciones para el siguiente inicio.

La posición anterior a cada error o error grave pasa a ser una tarjeta del repaso del día (consulte [El repaso del
día](#el-repaso-del-día)), una por posición, guardada en el `play/positions.json` del perfil: vuelve en su día, jugada
desde ahí contra el motor con el mismo objetivo durante 4 jugadas (un *Ganar* se alcanza cuando la evaluación sigue en
+3 o más tras ellas), calificada *bien* cuando se alcanza el objetivo sin error ni pista, *difícil* con uno de los dos,
*otra vez* cuando no se alcanza.

### Variantes del ajedrez
<!-- en: chess-variants c2b3103a -->

La fila *Las reglas* de la página Jugar, en la tarjeta **Usted**, juega al ajedrez, al Chess960 o a una de las siete
variantes de Lichess contra un motor; el Tablero y las bases de datos leen, reproducen y conservan las partidas de esas
variantes.

- *Ajedrez*; *Chess960*, con su inicio *al azar* en cada partida o *por su número*, de 0 a 959 en la numeración de
  Scharnagl (518 el inicio habitual), indicado al lado (*Chess960 · posición 518*);
- *Tres jaques*: gana el tercer jaque dado;
- *Rey de la colina*: un rey que llega a d4, e4, d5 o e5 gana;
- *Reyes en carrera*: no se permite dar jaque; gana el primer rey que llega a la octava fila;
- *Horda*: los 36 peones de las blancas, sin rey, contra el ejército de las negras;
- *Antiajedrez*: las capturas son obligatorias; gana quien se queda sin nada;
- *Atómico*: una captura hace explotar las piezas de alrededor, no los peones;
- *Revuelta* (crazyhouse): una pieza capturada va a la reserva de quien la captura, y luego se coloca en el tablero en
  lugar de una jugada.

Al pasar el cursor, cada botón da el nombre de Lichess y la regla. Ctrl+K tiene *Jugar a tres jaques contra un motor*, y
lo mismo para Chess960 y cada una de las demás.

**El motor**: una variante se juega contra un motor que la conoce, uno cuyo ajuste `UCI_Variant` la ofrece (para
Chess960, uno con `UCI_Chess960`); los demás aparecen en gris en la tarjeta del rival, con el motivo. Cuando ningún
motor de su biblioteca juega la variante, la tarjeta ofrece Fairy-Stockfish en su lugar (*Fairy-Stockfish juega tres
jaques: ¿descargarlo (2.3 MB, GPL-3.0)?*): *Descargarlo* (Intro) lo toma de la versión publicada por su autor en GitHub,
verifica su SHA-256, lo prueba con `uci` y luego lo convierte en el rival de las variantes; su fuerza va de 500 a 2850
Elo. Su autor lo publica para Linux y Windows; en macOS no hay ninguno que descargar: uno que haya compilado usted, o
instalado con un gestor de paquetes, se añade con *Un motor de su disco…*. El rival elegido para las variantes se guarda
aparte del elegido para el ajedrez, y una forma de jugar que una variante desactiva vuelve con el ajedrez: de vuelta a
*Ajedrez*, sus elecciones están como las dejó.

**Lo que una variante desactiva**, en gris con el motivo: las formas de jugar salvo *Un motor* (Maia-3 aprendió de
partidas de ajedrez; las posibilidades prácticas y las tácticas dejadas sopesan posiciones de ajedrez); las aperturas
(sus bases de datos, repertorios y libros contienen ajedrez: el motor juega desde la primera jugada); el objetivo y la
ventaja; las pistas y el aviso antes de una jugada perdedora (vienen del ajedrez del motor de análisis); las
observaciones (hechas con hechos del ajedrez); y *Contar esta partida*, ya que su rating contra motores es un rating de
ajedrez. Lo que se queda: la fuerza, los ritmos de juego, deshacer una jugada, la pausa, *Jugar ya* y el ponder.
Chess960 solo desactiva Maia-3, las aperturas, el objetivo y la ventaja; sus partidas tampoco cuentan nunca para el
rating.

**Desde**: el inicio de la variante, o *la posición del Tablero* cuando el Tablero tiene una partida de esa variante;
una partida de peones es de ajedrez. Ctrl+K *Jugar esta posición contra el motor* en la partida de una variante abre la
página Jugar con su variante y esa posición, y usted juega con el bando al que le toca.

**La partida** se juega en el Tablero como cualquier partida contra un motor (consulte [La partida contra un
motor](#la-partida-contra-un-motor)), con la tarjeta nombrando la variante (*Contra Fairy-Stockfish · Elo 1600 · Tres
jaques*). Termina por la regla propia de la variante (*Ganó: el tercer jaque en la jugada 8*), y una caída de bandera es
tablas cuando el otro bando no puede ganar. Sus ayudas vuelven al final, con el análisis por un motor que conoce la
variante; *Revisarla* aparece en gris (*la revisión solo conoce el ajedrez*), y sus errores no dan ejercicios. Se guarda
en *Mis partidas contra motores* con su etiqueta `Variant`, con su recuento aparte del de las partidas de ajedrez (*Sus
partidas de tres jaques contra …*), y se conserva al cerrar RookStudio.

**En el Tablero**, una partida cuya etiqueta `Variant` nombra una de las siete de Lichess (con la grafía de Lichess, y
algunas otras) se abre con sus reglas, desde un archivo PGN, un pegado, una base de datos o las partidas recientes. Una
FEN pegada que solo escribe una variante se abre como posición de esa variante, y lo dice: una reserva de revuelta entre
corchetes (`[Pn]` tras las piezas), los jaques dados de tres jaques al final (`+1+0`).

- **Las jugadas**: un clic o un arrastre, como en el ajedrez; en antiajedrez, un peón puede convertirse en rey, lo que
  ofrece la promoción. Las reservas de la revuelta son filas encima y debajo del tablero, cada pieza con su número: un
  clic en una y luego en una casilla la coloca, o arrástrela allí; tecleado, `@d6` coloca un peón y `N@d4` un caballo,
  también con las letras de la interfaz (`C@d4` en francés, y también en español). Una pieza promocionada lleva un
  punto: si se captura, va a la reserva como peón.
- **Lo que se dibuja**: los jaques dados de tres jaques en las franjas de los jugadores (*jaques dados ●○○*); las cuatro
  casillas centrales del rey de la colina enmarcadas, y la distancia de cada rey (*rey a 2 casillas del centro*); la
  octava fila de reyes en carrera coloreada. Bajo el tablero, la variante, su resultado y por qué terminó (*Tres jaques
  · 1-0 · el tercer jaque*), y luego la regla. El tablero es plano: sin 3D, sin barra de evaluación.
- **La notación**: variantes, comentarios, símbolos y marcas como en el ajedrez; *Copiar FEN* y *Copiar PGN* escriben la
  posición y la partida como lo hace Lichess (la etiqueta `Variant`, la reserva entre corchetes, los jaques dados al
  final de la FEN), y Ctrl+S guarda la partida con su variante.
- **El análisis**: la pestaña Análisis de la partida de una variante funciona en cuanto un motor de su biblioteca la
  juega (A, o *Analizar*): sus líneas en la notación de la variante, las puntuaciones desde el lado de las blancas, la
  mejor jugada como flecha, una colocación dibujada tenue en su casilla. Si no, la pestaña dice cómo conseguir uno, y
  ofrece Fairy-Stockfish como lo hace la página Jugar.
- **Lo que queda desactivado**, con su motivo bajo el cursor: las pestañas Árbol, Referencias, Preguntas y Finales (el
  árbol, los nombres de las aperturas, el asistente y las tablas solo conocen el ajedrez), el editor de posiciones, el
  tablero libre, las partidas entre motores del Tablero (*Jugar una partida…*), la revisión de la partida, la amenaza,
  las exportaciones, lecciones y vídeos, el compartir, los estudios y la nube de Lichess, el entrenamiento, y un tablero
  electrónico (no muestra ni la reserva ni las reglas).

**En las bases de datos**, una importación lee las partidas de variantes de Lichess con sus reglas, y conservan su
variante. La columna *Variante* de la lista (*Columnas…*) la nombra, también Chess960, y la pestaña *Cabeceras* del
panel de búsqueda tiene un filtro *Variante*: ajedrez estándar, Chess960 o una de las siete. Las búsquedas que
reproducen las jugadas (una posición, el material, un patrón, una maniobra, una estructura), el árbol de aperturas, los
informes, los repertorios y las novedades son del ajedrez, y dejan de lado las partidas de variantes; los duplicados se
buscan entre partidas de la misma variante. Un RookStudio de una versión anterior muestra las partidas de variantes de
una base de datos así sin sus jugadas, y su *Comprobar* las señala como leídas de otra forma: ahí, no use nunca
*Conservar lo legible* en una base de datos así, ni edite las cabeceras de esas partidas, porque eso vaciaría sus
jugadas.

### Un torneo propio
<!-- en: a-tournament-of-your-own 0a444703 -->

La parte **Un torneo** de la página Jugar, entre *Contra un motor* y *En Lichess*, juega un torneo propio: usted contra
un grupo de motores y de Maia-3 a distintos ratings en torno a su nivel, sus partidas en el Tablero una a una y a su
ritmo, las de ellos entre sí jugadas en segundo plano. Ctrl+K *Empezar un torneo propio* abre su tarjeta nueva.

**La tarjeta nueva** lo propone todo; *Iniciar* (Intro) inicia el torneo, y su primera partida enseguida:

- **Nombre**: *Torneo de diciembre*, el `Event` de las partidas.
- **Sistema**: *todos contra todos* (cada jugador se enfrenta una vez a cada uno de los demás, emparejados por las
  tablas de Berger de la FIDE; con un número impar, cada uno descansa una vez, sin punto), *todos contra todos a doble
  vuelta* (las partidas de vuelta con los colores invertidos), o *Suizo, 5 rondas* (cada ronda se empareja según los
  resultados, los que tienen los mismos puntos entre sí, nunca dos veces la misma pareja mientras se pueda evitar; un
  jugador sin rival tiene un descanso, un punto), con sus rondas en el campo de al lado.
- **Los jugadores**: usted, con su rating contra motores (si no su rating de rápidas de Lichess, si no 1500), y 5
  rivales propuestos en torno a él, de −150 a +150: motores ajustados por su Elo y Maia-3 a un rating (una vez que está
  en su perfil), mezclados, primero el más débil; un motor puede aparecer dos veces, con dos fuerzas. El motor o Maia-3
  de cada fila y su fuerza se pueden cambiar (el rating de Maia-3 en pasos de 50, de 600 a 2600), *×* quita uno, *+ Un
  rival* añade uno: 3 jugadores como mínimo, 12 como máximo (un todos contra todos de 12 ya le pide 11 partidas).
  *Proponer de nuevo* propone de nuevo los rivales. Un motor sin `UCI_Elo` juega a su fuerza máxima, y sus partidas
  contra él no cuentan.
- **Ritmo de juego**: los botones de la página Jugar, *Otro…* incluido (consulte [Ritmos de juego](#ritmos-de-juego)),
  para las partidas de usted; las de ellos entre sí se juegan a 1 + 1.
- **Las reglas**: ajedrez, Chess960 (un inicio por ronda, al azar o por su número, igual para todas las partidas de la
  ronda), o una variante, que todos los rivales deben jugar (Maia-3 solo conoce el ajedrez), consulte [Variantes del
  ajedrez](#variantes-del-ajedrez).
- **La cuenta**: *Contar sus partidas para su rating (sin ayudas, como en la página Jugar)*, marcado, hace que cada
  partida cuente como cuenta una partida que cuenta de la página Jugar, frente a la fuerza declarada de su rival, con
  Maia-3 por su fuerza medida contra motores (consulte [Su rating contra motores](#su-rating-contra-motores)); sin
  marcar, sus partidas tienen las ayudas de la página Jugar. Sus partidas se juegan con las aperturas propias de los motores, sin
  ventaja ni objetivo.

**El torneo** tiene entonces su tarjeta en la parte, con un botón por torneo (*Torneo de diciembre · ronda 3 de 5*, y
*+ Un torneo nuevo*):

- su sistema, jugadores, ritmo de juego, reglas, ronda e inicio; un torneo empezado con Maia 1 indica una vez que sus
  jugadores Maia juegan ahora como Maia-3, con los mismos ratings;
- **la siguiente partida**: *Ronda 3: le toca a usted, contra Maia-3 1600, con blancas* y *Jugar · Intro* (*Volver a
  ella*, o *Reanudar* para una partida guardada); lo que espera la ronda (*las 2 otras partidas de la ronda han
  terminado (0-1, ½-½); la ronda 4 empieza tras la suya*); si cuenta (*Cuenta para su rating.*, o contra Maia-3
  *Cuenta para su rating: Maia-3 a 1600 cuenta como 1360 contra motores.*); las partidas de los motores en curso;
- **la clasificación**: puesto, jugador, fuerza, puntos, partidas, victorias, tablas y derrotas, *SB*, y *BH* en un
  suizo: ordenada por puntos, luego Sonneborn-Berger, luego las partidas entre los empatados; en un suizo, por puntos,
  luego Buchholz, luego Sonneborn-Berger;
- **la tabla cruzada**: un clic en un resultado abre esa partida en el Tablero; un clic en su partida por jugar la
  juega;
- **las rondas**: cada partida con su resultado, o *por jugar*, *en juego*, *en espera*; los descansos, con o sin
  punto, las partidas perdidas por retirada.

**Sus partidas** se juegan como cualquier partida contra un motor (consulte [La partida contra un
motor](#la-partida-contra-un-motor)), con la tarjeta nombrando el torneo y la ronda. Al final, la tarjeta dice cómo va
usted (*Torneo de diciembre · tras la ronda 3: es usted 3.º de 6, con 2½ puntos.*); *Siguiente partida · Intro* juega la
siguiente cuando la ronda lo permite, *El torneo ›* muestra su tarjeta; no hay revancha. Una partida que usted detiene
sin resultado espera a jugarse de nuevo desde su inicio.

**Sus partidas entre ellos** se juegan en segundo plano mientras usted juega las suyas, a 1 + 1, con el propio bucle de
partidas de RookStudio: un hilo cada una, 4 a la vez como máximo, dentro del presupuesto de núcleos (esperan su turno
cuando no alcanza), con las aperturas propias de los motores; Maia-3 juega como lo hace el rival de estilo humano, al
instante en lugar de usar su tiempo de reflexión. Pueden jugar la ronda siguiente por adelantado, con sus resultados
mostrados cuando esa ronda empieza, para que una ronda esté lista cuando usted termine la suya. Esperan mientras se
juega en Lichess una de sus partidas; una partida cortada por ello, o por cerrar RookStudio, se juega de nuevo desde su
inicio. Un motor que no arranca, se detiene o hace una jugada ilegal pierde su partida, como uno que ya no está en su
biblioteca; la línea de la ronda lo dice.

**A su ritmo**: el torneo espera entre sus partidas lo que haga falta, y cerrar RookStudio durante su partida la
conserva, como cualquier partida. *En curso* de la página Inicio dice cómo va cada uno (*Torneo de diciembre · ronda 3:
le toca a usted, contra Maia-3 1600*), con Intro llevando allí. Pueden esperar varios torneos; se juega una partida a la
vez. Ctrl+K tiene *Jugar su partida de «Torneo de diciembre»: ronda 3*.

**Retirarse**: *Retirarse del torneo…* (Ctrl+K *Retirarse de «…»…*) muestra primero lo que hace: sus partidas restantes
perdidas, anotadas *por retirada* en el torneo y en ninguna de sus bases de datos, sin contar para su rating; las
partidas de los motores aún sin jugar, y las rondas aún sin emparejar, nunca jugadas; la clasificación resultante.
*Retirarse · Intro* termina ahí el torneo, *Seguir jugando · Esc* vuelve atrás. Antes, su partida en el Tablero se
termina o se abandona.

**Lo que se conserva**: todas las partidas en *Mis partidas contra motores*, con `Event` (el nombre del torneo),
`Round`, `WhiteElo` y `BlackElo` (su rating antes de la partida cuando lo tiene, la fuerza declarada del rival, ninguno
a fuerza máxima), su `Variant` y su ritmo de juego; el torneo en la carpeta `play/tournaments` del perfil, que se vuelve
a leer en el próximo inicio. Un archivo que no se puede leer se aparta (`.unreadable`), y la parte lo dice.

### En Lichess
<!-- en: on-lichess 37d530b3 -->

La parte **En Lichess** de la página Jugar juega sus partidas de Lichess desde RookStudio, a través de la Board API de
Lichess, que está hecha para personas. Tiene dos mitades, *Partidas*, descrita aquí, y *Torneos* (consulte [Arenas y
torneos suizos](#arenas-y-torneos-suizos)); vuelve la última mostrada. Necesita su cuenta vinculada (consulte [Vincular
su cuenta](#vincular-su-cuenta)); la primera vez, Lichess pide un permiso más, *Jugar sus partidas* (`board:play`):
*Autorizar en Lichess…* (Intro) abre la página de Lichess, su cuenta sigue vinculada mientras tanto, y el token que
sustituye se revoca. RookStudio nunca hace una jugada que no haya hecho usted. Lo que sale de la máquina: sus búsquedas
y desafíos, sus jugadas, sus mensajes de chat, tablas y abandonos, con el token de su cuenta; las elecciones se guardan en
el `play/lichess.json` del perfil.

- **Buscar una partida**: rápida (10+0, 10+5, 15+10), clásica (30+0, 30+20) o por correspondencia (de 1 a 14 días por
  jugada), por puntos o no, contra rivales de cualquier rating o de un rating cercano al suyo a ese ritmo (±). Lichess
  reserva el blitz y el bullet para su sitio web: un programa no los busca, y el blitz sigue siendo posible como desafío
  directo. *Buscar un rival* (Intro) pone la búsqueda en la sala de espera de Lichess una vez abierto el flujo de
  eventos de Lichess, como pide Lichess, para no perderse el inicio de la partida. Una búsqueda en directo sigue viva
  mientras RookStudio la mantiene abierta: Esc la retira, y también cerrar RookStudio; la partida encontrada se abre en
  la página Tablero. Una búsqueda por correspondencia se queda en la sala de espera hasta que alguien la acepta (la API
  no puede retirarla; la sala de espera de lichess.org sí), y su partida aparece entre sus partidas en curso.
- **Desafiar a un jugador**: su nombre, el reloj (3+2, 5+3, 10+5, 15+10, 3 días, u *otro…*: minutos y segundos añadidos
  por jugada, o días por jugada; tres minutos como mínimo, contando el incremento cuarenta veces, ya que la Board API no
  juega bullet), por puntos o no, su color. Un desafío en directo espera la respuesta mientras se queda (Esc, o
  *Retirarlo*). Si lo rechaza, se indica el motivo de Lichess (*demasiado rápido para el rival*) con otros relojes a un
  clic (más lentos tras «demasiado rápido»); si lo acepta, la partida se abre en la página Tablero.
- **Un desafío recibido** aparece arriba de la parte (*Aceptar* · Intro, *Rechazar ▾* con los motivos de Lichess: *Ahora
  no*, *Más tarde*, *Demasiado rápido para mí*, *Demasiado lento para mí*, *Solo amistosas*, *Solo por puntos*), en la
  página Inicio bajo *En curso*, y en un aviso en la esquina de la ventana esté donde esté, con un sonido cuando los
  sonidos están activados; *Más tarde* aparta el aviso. Durante una partida en directo, espera al final de la partida.
  Una partida que la Board API no puede jugar (bullet, una variante que no sea Chess960) se juega en lichess.org.
- **Sus partidas en curso**: primero aquellas en las que le toca, con el tiempo que queda para jugar; un clic abre una
  en la página Tablero, donde se hace su jugada.

El flujo de eventos es el de [Juego limpio](#juego-limpio): Lichess abre uno por token, y comunica los inicios y finales
de las partidas, los desafíos recibidos y la suerte de los que envió.

### Una partida en Lichess
<!-- en: a-game-on-lichess 15ac0e49 -->

La partida se juega en la página Tablero, en una vista para estudiar: el tablero girado hacia su lado, los ratings y
relojes de los jugadores en sus franjas, y sobre la columna la tarjeta de la partida: qué es (*Por puntos · Rápida 10+5
contra …*), a quién le toca, *Ofrecer tablas*, *Abandonar…* (Intro, o un segundo clic, en unos segundos), *Proponer
deshacer la jugada*, *Cancelar partida* (antes de que ambos bandos hayan movido), *Chat* (el chat de los jugadores),
*Abrir en lichess.org*.

- En directo, sus jugadas se envían en cuanto se hacen, en el tablero o escritas (la primera letra de una jugada abre el
  campo, e Intro la juega). Una jugada hecha durante el turno de su rival espera al de usted (una flecha discontinua), y
  se hace entonces si es legal; Esc la retira. Antes de su primera jugada, la tarjeta cuenta el tiempo que da Lichess antes
  de cancelar la partida.
- Por correspondencia, una jugada espera su confirmación (*Su jugada: 10.g4 · aún no enviada*, una flecha en el
  tablero): *Enviar* (Intro), o *Retirarla* (Esc). La tarjeta lista sus otras partidas por correspondencia, a un clic.
- La oferta de tablas o la propuesta de deshacer jugada de su rival llegan a la tarjeta con *Aceptar* y *Rechazar*; las
  de usted esperan su respuesta. Si su rival sale de la partida, la tarjeta cuenta hasta que Lichess le deja reclamar la
  victoria (*Reclamar la victoria*, *Reclamar tablas*).
- **Las ayudas**: el bloqueo de [Juego limpio](#juego-limpio) se aplica, como en cualquier partida suya. En directo,
  todas las ayudas se bloquean en cualquier posición: las pestañas Análisis, Árbol, Referencias y Preguntas, el
  análisis, la amenaza, las tablas, la nube y el asistente. Por correspondencia, el motor, la nube, las tablas y el
  asistente se bloquean en la partida; el árbol de sus bases de datos y sus libros siguen abiertos, ya que Lichess
  permite ahí un libro.
- **Un corte**: la tarjeta lo indica (*su reloj corre en Lichess*) y lo vuelve a intentar sola, tras 1, 2, 3 y luego
  cada 5 segundos; la partida entera vuelve con la conexión, también el chat. Una jugada hecha mientras tanto no se
  envía: vuelva a hacerla cuando vuelva la conexión. *Abrir la partida en lichess.org* sigue a mano.
- **Cerrar RookStudio** durante una partida en directo pregunta antes (*Quedarse* · Esc, *Cerrar de todos modos*): la
  partida sigue en Lichess, con su reloj en marcha. En el próximo inicio, una partida que siga en juego vuelve a la
  página Tablero, y la página Inicio la muestra primero. Otra partida abierta mientras tanto en el tablero deja la suya
  en marcha: *Volver a la partida* la recupera.
- Al final, la tarjeta dice cómo terminó la partida y qué hizo con su rating; la partida entra en su base de datos de
  Lichess, con el análisis de Lichess cuando lo hay, y su revisión a un clic, como sus demás partidas terminadas
  (consulte [Sus partidas terminadas](#sus-partidas-terminadas)). *Otra partida* busca de nuevo con el mismo reloj.

### Arenas y torneos suizos
<!-- en: arenas-and-swiss-tournaments 042061fe -->

La mitad *Torneos* de la parte **En Lichess** de la página Jugar se une a una arena de Lichess, o a un torneo suizo de
uno de sus equipos, y juega sus partidas desde RookStudio. La tarjeta *Torneos de Lichess* de la página Lichess también
lleva allí, con *Unirse* en la línea de una arena (consulte [Torneos de Lichess](#torneos-de-lichess)).

- **Lo que permite Lichess.** Su Board API solo juega partidas rápidas, clásicas y por correspondencia, nunca blitz ni
  bullet en un torneo: esas arenas se siguen en el mosaico y se juegan en lichess.org, y su línea lo dice, con el
  enlace. La parte lista las arenas rápidas y clásicas que puede jugar.
- **La primera vez**, Lichess pide un permiso más, `tournament:write` (para unirse a un torneo, pausarlo y dejarlo);
  `board:play`, para jugar, ya está concedido. *Autorizar en Lichess…* (Intro) abre la página de Lichess; su cuenta
  sigue vinculada mientras tanto, y el token que sustituye se revoca.
- **Unirse a una arena**: sus condiciones según las juzga Lichess, cada una con sus cifras (*Al menos 20 partidas por
  puntos en Rápida (usted: 312)*), con una condición que falta indicada antes de unirse; sus reglas en una línea cada una,
  y *Las reglas completas en lichess.org*; *Unirse* (Intro). Un rechazo se dice con las palabras de Lichess: para una
  arena reservada a los miembros de un equipo, *Abrir el equipo en lichess.org*, ya que RookStudio no gestiona equipos.
- **Esperar una partida**: Lichess solo empareja durante un minuto a un jugador que no está en la página de la arena,
  así que RookStudio lo vuelve a inscribir cada minuto mientras espera; cerrado, ya no lo hace, y dejan de emparejarlo,
  y sus puntos se quedan. La próxima partida se abre sola en la página Tablero.
- **La línea de la arena**, sobre la parte y sobre la tarjeta de la partida: su puesto entre tantos, sus puntos, la
  racha (*la próxima victoria cuenta doble*), el tiempo que queda, y *Pausa* (Alt+P), que lo saca tras la partida en
  juego, y sus puntos se quedan; *Volver a la arena* (Alt+P) lo vuelve a inscribir. La página de la arena se consulta
  cada 15 segundos; tras un 429 (demasiadas peticiones), su clasificación espera un minuto y lo dice, y sus partidas
  continúan.
- **Jugar**: como cualquier partida en Lichess (consulte [Una partida en Lichess](#una-partida-en-lichess)), con
  *Berserk* donde la arena lo permite, solo antes de su primera jugada (la mitad de su reloj, un punto más si gana);
  Lichess no permite deshacer jugadas en una partida de torneo, ni cancelarla. Una partida de torneo cuya primera jugada
  no hace a tiempo se pierde, no se cancela, y la tarjeta lo dice. Bajo la tarjeta, la partida anterior al terminar:
  *Ganada en 34 jugadas · +2 puntos · empieza la racha*.
- **Las ayudas** siguen bloqueadas mientras está en la arena una vez empezada, también entre dos partidas, ya que la
  siguiente llega en segundos: el motor, el árbol, la nube, las tablas, el asistente y los informes (el dosier de un
  jugador, un informe de apertura, una tabla cruzada). *Pausa* las devuelve (consulte [Juego limpio](#juego-limpio)).
- **Su final**: su puesto y sus puntos; cada partida está en *Lichess · su nombre*, como sus partidas terminadas
  (consulte [Sus partidas terminadas](#sus-partidas-terminadas)), con su revisión ofrecida entonces: *Revisar la última
  partida*, *Sus partidas en la lista*. Cerrar RookStudio durante una arena pregunta antes: *Pausar y cerrar*, o
  *Quedarse* (Esc).
- **Un torneo suizo**, para los miembros de su equipo: su ronda de tantas, la clasificación tras su última ronda
  (puntos, desempate, rendimiento), las partidas de usted ronda a ronda, y la hora de la siguiente ronda. Dos minutos
  antes, un aviso en la esquina de la ventana lo dice esté donde esté; su partida se abre sola en la página Tablero, y una
  partida cuya primera jugada no hace a tiempo está perdida. *Sus partidas en el mosaico* muestra las partidas de la
  ronda de sus ocho primeros. Cuando termina, *Guardarlo en una base de datos…* lleva sus partidas, cada una con su
  ronda, y su clasificación (su archivo TRF) a *Torneos de Lichess* o a otra base de datos suya: la tabla cruzada de la
  base de datos la lee después, descansos e incorporaciones tardías incluidos (consulte [Torneos y tablas
  cruzadas](#torneos-y-tablas-cruzadas)), a un clic con *Abrir su tabla cruzada*.

Lo que sale de la máquina: al seguirlo, el torneo pedido y sus partidas, sin cuenta; al unirse, con su token, la
inscripción, la pausa y sus jugadas. Una petición cada vez, un minuto después de un 429. Ctrl+K tiene *Jugar una arena o
un torneo suizo en Lichess*, *Unirse a la arena: …*, *Pausa en la arena*, *Volver a la arena*, *Berserk* y *Guardar el
suizo en una base de datos…*.

## La página Lichess
<!-- en: the-lichess-page 0c6f9833 -->

Todo aquí es opcional: RookStudio funciona sin cuenta y sin Internet, y lo que se envía a Lichess se indica donde lo
decide. Su columna derecha contiene los servicios: las retransmisiones, los torneos de Lichess, Lichess TV, los
jugadores seguidos, las evaluaciones guardadas sin conexión, *Sus motores en lichess.org* cuando uno de sus motores se ha
ofrecido al tablero de análisis de lichess.org (consulte [Su motor en lichess.org](#su-motor-en-lichessorg)), y lo que
el análisis puede pedir en línea.

### Vincular su cuenta
<!-- en: linking-your-account 8b1bc649 -->

*Vincular la cuenta…* abre lichess.org en el navegador, donde autoriza a RookStudio sin darle ninguna contraseña.
Lichess devuelve el navegador a 127.0.0.1, a un puerto en el que solo escucha RookStudio mientras vincula; sin respuesta
en 5 minutos, la vinculación se detiene sola. Si no se abre ningún navegador, se muestra la dirección, para pegarla en
un navegador de esta máquina.

Una vez vinculada, la tarjeta da el nombre de la cuenta y cuándo caduca su token (un año después; *Renovar…* un mes
antes). RookStudio solo lee su nombre y sus datos públicos, y pide más cuando una función lo necesita: leer las
retransmisiones, por ejemplo. El token se guarda en su perfil, legible solo por usted; *Desvincular* lo revoca en Lichess y
lo borra aquí, y sus bases de datos se quedan. Una cuenta vinculada aporta el explorador de aperturas de Lichess en la
pestaña Árbol (los maestros, todos los jugadores, un jugador), y sus partidas sincronizadas más rápido, también las
privadas.

### Las partidas de un jugador
<!-- en: a-players-games 3d841cf1 -->

*Las partidas de un jugador* importa las partidas públicas de un jugador de Lichess, de usted o de otro, a una base de
datos (*Lichess · nombre*), también sin cuenta: *Importar*, luego *Sincronizar* para las partidas jugadas desde
entonces. Las partidas llegan por lotes, las más antiguas primero, y lo recibido se conserva si cancela. *Qué se pide*:
los ritmos (todos; blitz, rápidas y clásicas; clásicas y por correspondencia), desde cuándo (la primera partida, hace un año,
una fecha), solo ajedrez estándar y Chess960. Las partidas conservan su enlace a lichess.org, sus relojes y las
evaluaciones de Lichess. *Contar las partidas nuevas al abrir la página Inicio* consulta a Lichess como mucho una vez
por hora, con el nombre del jugador.

### Sus estudios de Lichess
<!-- en: your-lichess-studies 11bcbad8 -->

*Sus estudios*, en la página Lichess, lista los estudios de su cuenta vinculada, primero los modificados más
recientemente. La primera vez que se abre la tarjeta, RookStudio pide a Lichess el permiso para leer sus estudios
(*Autorizar en Lichess…*): con él, también se listan sus estudios privados y no listados; *Sin él*, solo los públicos.
La lista de Lichess da el nombre de cada estudio y cuándo cambió por última vez; sus capítulos se muestran una vez que
se ha leído, y su visibilidad para los estudios creados desde RookStudio. El estudio de otra persona llega por su
enlace (consulte [Enlaces de Lichess](#enlaces-de-lichess)).

Un clic en un estudio lo lee la primera vez: sus capítulos se muestran, y se quedan en su perfil, también sin conexión.
*Abrir un capítulo en el Tablero* (o un doble clic en él) lo abre, visto desde el lado desde el que lo muestra Lichess.
*Importar a una base de datos* pone cada capítulo en una base de datos como partida: *Estudios de Lichess*, creada si
falta, u otra elegida al lado. Si se repite, o con *Volver a leer* una vez importado, solo se reemplazan los capítulos
modificados desde entonces y se añaden los nuevos; una partida que borró allí sigue borrada. *Convertirlo en estudio
de teoría* muestra sus comentarios en la pestaña Árbol, y se vuelven a leer con el estudio (consulte [Estudios de
teoría](#estudios-de-teoría)); un estudio nunca leído se lee primero.

*Seguirlo*: cuando se abre la página Lichess (cada cinco minutos como máximo), RookStudio pregunta a Lichess si cada
estudio seguido ha cambiado, una petición por estudio, sin descargarlo. Un estudio que ha cambiado lo indica, en la
tarjeta y en su línea cuando la tarjeta está plegada, con *Volver a leer*: antes no se descarga nada. Tras una lectura,
se marcan los capítulos modificados desde la lectura anterior.

**Desde el Tablero**, *lichess.org…* › *A un estudio de Lichess…* abre una tarjeta junto al tablero que envía la partida
a uno de sus estudios (no se ofrece uno lleno, con 64 capítulos) o a uno nuevo, cuyo nombre y visibilidad se eligen
allí: privado, no listado o público, primero privado. El nombre del capítulo, el lado desde el que se ve y si van
también los comentarios del asistente (como comentarios normales tras los de la propia jugada) se eligen en la misma
tarjeta; Intro envía, Esc la cierra. Lo que se envía es la partida en PGN: sus cabeceras, jugadas y variantes, sus
comentarios y símbolos, sus flechas y casillas, sus relojes; los datos de los motores, las evaluaciones y todo lo demás
suyo se quedan aquí. El primer envío pide a Lichess el permiso para escribir en sus estudios. Una vez enviada, *Abrirlo
en lichess.org* o *Copiar su enlace*.

Más tarde, la franja sobre las jugadas dice *Enviada a Lichess · 2 cambios desde entonces*, con *Enviar los cambios*:
las jugadas, variantes y notas del capítulo se reemplazan en Lichess por las de la partida, y también sus etiquetas
cuando han cambiado. Nada se envía por sí solo. Un capítulo abierto desde sus estudios dice *De su estudio de Lichess*,
y envía sus cambios de la misma manera.

Límites de Lichess: 64 capítulos por estudio, 30 estudios nuevos al día.

### Retransmisiones oficiales
<!-- en: official-broadcasts 9c582d92 -->

Las retransmisiones oficiales en directo, las más conocidas primero (*Todas las retransmisiones en directo* para las
demás), y las próximas. *Seguir* abre una ronda en un mosaico en la página Lichess: la tarjeta de cada partida con los
nombres, los relojes, la última jugada, la barra de evaluación, y la puntuación y la línea del motor elegido en
*Análisis con*; a la derecha, la partida elegida con sus últimas jugadas, *Seguir en el tablero* y *Copiar el PGN*, y
luego la ronda. Las partidas se analizan en su máquina, con su motor, tantas a la vez como permitan los núcleos que
dejan libres los torneos, primero la partida elegida, y solo mientras se muestra el mosaico. En el tablero, la partida
avanza con cada jugada recibida; volver atrás para analizarla la deja avanzar por detrás, y *Volver al directo* la
recupera; *Volver al mosaico* (Esc) vuelve a la ronda.

Lichess permite seguir cuatro rondas a la vez sin cuenta, ocho con una. Desde agosto de 2026, ralentiza mucho una
retransmisión seguida sin una cuenta autorizada a leer retransmisiones: la primera vez, RookStudio pide ese permiso
(*Autorizar en Lichess…*, o *Seguir sin él*). Una ronda cuyas partidas han terminado todas pasa a la base de datos
*Retransmisiones*.

### Más sobre una retransmisión
<!-- en: more-of-a-broadcast 3d035f0f -->

A la derecha del mosaico de una retransmisión, bajo la ronda, **la clasificación**: el puesto, el título, el rating y
los puntos de cada jugador tal como los dan los organizadores (la federación, el equipo, el rendimiento y la variación
de rating bajo el ratón), los doce primeros o todos; en un evento por equipos, primero los equipos, por puntos de match
y luego por puntos de partida. Lichess los da sin cuenta; se vuelven a pedir cada dos minutos mientras se muestra el
mosaico.

*Todo el torneo*, junto al nombre de una ronda, sigue todas las rondas en curso del torneo, y cada una de las siguientes
en cuanto empieza: el mosaico muestra la ronda en directo, y **Las rondas**, encima, muestra otra (un clic en la que
está en directo vuelve a seguir las siguientes). Cada ronda pasa a la base de datos *Retransmisiones* al terminar.
*Tabla cruzada*, junto a la clasificación, muestra la tabla cruzada de las rondas seguidas en lugar de los tableros
(consulte [Torneos y tablas cruzadas](#torneos-y-tablas-cruzadas)).

**Buscar en las retransmisiones**, arriba de las retransmisiones oficiales, busca una reciente por su nombre: Lichess
solo responde a una cuenta con permiso para leer retransmisiones, que se pide la primera vez. *Volver a la lista*
muestra de nuevo las retransmisiones en curso.

### Enlaces de Lichess
<!-- en: lichess-links c975cfa4 -->

Una dirección de Lichess pegada con Ctrl+V en la página Tablero o en la página Bases de datos se reconoce sin preguntar
nada a Lichess: una partida (`lichess.org/abcd1234`, con `/white`, `/black` o una jugada tras `#`), un estudio o uno de
sus capítulos, una ronda o un torneo retransmitido, un torneo arena, un torneo suizo, un jugador (`lichess.org/@/name`)
o sus marcadores. Si RookStudio no conoce una dirección, lo dice, y no se pide nada.

Una tarjeta dice entonces qué es, adónde van sus partidas y qué se pide a Lichess; Intro lo hace, Esc la cierra:

- una partida o un capítulo se abre en el tablero, del lado y en la jugada que muestra la dirección, o va a una base de
  datos;
- un estudio, una retransmisión, un torneo arena, un torneo suizo o sus marcadores entran en una base de datos en
  segundo plano, con sus partidas contadas según llegan y *Cancelar*; luego *Abrir la base de datos*;
- una ronda en curso puede seguirse en directo en su lugar (consulte [Retransmisiones
  oficiales](#retransmisiones-oficiales));
- las partidas de un jugador van a su base de datos, mediante [su sincronización](#las-partidas-de-un-jugador).

La base de datos que se ofrece es la elegida en la página Bases de datos cuando el enlace se pegó allí; si no,
*Partidas de Lichess*, *Estudios de Lichess*, *Retransmisiones*, *Torneos de Lichess* o *Marcadores de Lichess*, creada
si falta; se puede elegir otra. Una partida se pide por su id, sin cuenta; un estudio privado, con su token; las
retransmisiones, con una cuenta con permiso para leerlas, que se pide una vez, como para seguir una ronda; sus
marcadores necesitan una cuenta vinculada.

### Juego limpio
<!-- en: fair-play 49031bc3 -->

Lichess prohíbe cualquier ayuda durante una partida. Con su cuenta vinculada, RookStudio lo respeta juegue donde
juegue, en el navegador o en un teléfono:

- mientras dura una de sus partidas en directo, la página Tablero bloquea sus pestañas Análisis, Árbol, Referencias y
  Preguntas, y ni el motor, ni la amenaza, ni las tablas, ni la nube, ni el asistente miran ninguna posición; los
  tableros no muestran ninguna flecha del análisis ni su evaluación, incluidas las de la búsqueda que detuvo el
  bloqueo. Una revisión en curso se detiene, conservando las pasadas hechas. Los torneos de motores continúan, sin
  análisis en su Tablero. Todo vuelve solo cuando termina la partida.
- una partida por correspondencia bloquea el motor, la nube, las tablas y el asistente en la partida del tablero que
  pasa por su posición, desde la primera jugada hasta lo que sigue, incluida una posición de esa partida mostrada desde
  una variante; Lichess permite ahí un libro y una base de datos, así que el árbol de sus bases de datos y sus partidas
  de referencia siguen abiertos. Antes de su primera jugada, solo bloquea la posición inicial: todas las partidas pasan
  por ella. En cualquier otra partida, todo funciona.
- mientras está en una arena desde RookStudio, todas las ayudas siguen bloqueadas también entre dos partidas, y con
  ellas los informes, hasta *Pausa* (Alt+P) o el final de la arena (consulte [Arenas y torneos
  suizos](#arenas-y-torneos-suizos)).

Sus partidas por correspondencia en chess.com bloquean las mismas ayudas una vez que la página Inicio las muestra;
RookStudio no recibe noticia de las partidas en directo de ese sitio (consulte [Sus partidas en curso en
chess.com](#sus-partidas-en-curso-en-chesscom)).

Un aviso en la página Tablero dice qué partida bloquea qué. La tarjeta Lichess de la página Inicio lista sus partidas en
curso, primero aquellas en las que le toca jugar, cada una con su reloj o el tiempo que queda para jugar, y *Abrir en
lichess.org*, o *En el Tablero* una vez que RookStudio puede jugar sus partidas (consulte [Una partida en
Lichess](#una-partida-en-lichess)). Las partidas de su bot de Lichess no son de usted y no bloquean nada; durante su
propia partida en directo, la búsqueda del bot no se muestra (consulte [Un bot de Lichess](#un-bot-de-lichess)). Lichess TV
nunca muestra sus propias partidas, ni siquiera destacadas, y los motores del mosaico descansan durante su partida en
directo (consulte [Lichess TV](#lichess-tv)). Su motor ofrecido al tablero de análisis de lichess.org se pone en pausa
durante su partida en directo, y nunca analiza las posiciones de sus partidas por correspondencia (consulte [Su motor en
lichess.org](#su-motor-en-lichessorg)).

Sus partidas en curso se piden con el token de su cuenta cuando se muestra la página Inicio, cada medio minuto mientras
dura una partida en directo y cada diez minutos mientras dura una por correspondencia. La página Lichess ofrece una vez
enterarse en su lugar de su inicio y su final, mientras RookStudio está abierto: un permiso más, leer sus desafíos; el
permiso para jugar sus partidas (consulte [En Lichess](#en-lichess)) se entera de ellos por el mismo flujo. RookStudio
solo lee las jugadas de las partidas que juega desde él, y solo hace las jugadas que hace usted. Sin ninguno de los dos
permisos, el bloqueo llega cuando se muestra la página Inicio.

### Sus partidas terminadas
<!-- en: your-finished-games 3109239c -->

Cuando termina una de sus partidas, RookStudio la trae a *Lichess · su nombre*, una base de datos creada si falta, con
sus relojes, su apertura y, cuando pidió a Lichess que la analizara, las evaluaciones de Lichess. Un aviso en la
página Tablero, y una línea en la página Inicio, dicen cómo terminó; *Revisarla* (Intro) vuelve a pedir a Lichess su
análisis, que puede haberse pedido mientras tanto, abre la partida y empieza su revisión. *Ahora no* (Esc) aparta el
aviso.

El análisis de Lichess se muestra entonces junto al de su motor: su curva en el gráfico, y la precisión de cada análisis
bajo las cifras de los dos bandos en la pestaña Revisión, con la misma fórmula para ambos. *Revisar al momento mis
partidas terminadas*, en la página Lichess, empieza la revisión sola, salvo si el Tablero tiene una partida con cambios
sin guardar o un trabajo en curso; entonces el aviso la ofrece. Las partidas de una arena llegan de la misma manera, con
su revisión ofrecida al final de la arena.

### Jugadores seguidos
<!-- en: followed-players 9a60f4cb -->

La tarjeta *Jugadores seguidos* de la página Lichess lista los jugadores que su cuenta sigue en Lichess y los que
añade por su nombre, cada uno con un punto: rojo mientras juegan, con el control de tiempo de la partida, verde cuando
están en línea. Su estado se pide cada quince segundos mientras se muestra la tarjeta o su mosaico, sin cuenta.

*Sus partidas en el mosaico* muestra las partidas que están jugando en el mosaico de las retransmisiones, cada una
analizada por su motor, ocho como máximo, como permite Lichess a una dirección, contando con ellas las rondas que sigue
y las partidas de Lichess TV; Lichess muestra sus jugadas con tres jugadas de retraso, a cualquiera. Una partida que
termina se queda con su resultado hasta que otra ocupa su lugar. Leer a quién sigue su cuenta necesita un permiso más,
que se pide la primera vez; *Sin él*, se siguen los jugadores añadidos por su nombre. Su propia cuenta y sus propias
partidas nunca aparecen ahí.

### Lichess TV
<!-- en: lichess-tv 820042bb -->

La tarjeta *Lichess TV* de la página Lichess lista los canales de ajedrez estándar: *Mejores jugadores*, *Bullet*,
*Blitz*, *Rápida*, *Clásica*, *UltraBullet*, *Bots* y *Ordenador* (jugadores contra la IA de Lichess); los canales de
las variantes no se muestran. Cada uno da la partida que Lichess destaca en él, sus dos jugadores con sus ratings, y su
reloj. La lista se vuelve a leer cuando se muestra la tarjeta, como mucho una vez cada 30 segundos.

*El mosaico* muestra las partidas en curso del canal en el mosaico de las retransmisiones, su tercera fuente: la línea
de arriba permite pasar de una a otra (*Retransmisiones*, *Jugadores seguidos*, *Lichess TV*, *Torneos de Lichess*), y
los canales son botones debajo de ella. Los mismos recuadros, un motor suyo para cada partida, la partida elegida a la derecha con *Seguir en el
tablero*. Lichess lista hasta 30 partidas por canal, y deja que una dirección siga 8 partidas a la vez, contando con
ellas las rondas que sigue (una cada una) y las partidas de los jugadores seguidos: el mosaico muestra lo que queda,
primero la partida destacada. Una partida terminada muestra su resultado unos segundos y luego deja su lugar a otra del
canal. Lichess muestra las jugadas con tres jugadas de retraso a cualquiera que mire, y el mosaico lo indica.

*El Tablero* (o un doble clic en un recuadro) abre la partida en el Tablero, que la sigue; la tarjeta sobre su columna
dice qué es: *Lichess TV · Blitz · la partida destacada, 3+0*. Cuando termina, el Tablero pasa solo a la siguiente
partida destacada del canal, y la partida que deja queda a un Ctrl+Tab de distancia; *Quedarse en esta partida* mantiene
el tablero en ella. *Guardar esta partida…* la guarda, al terminar, en una base de datos de su elección: *Lichess TV*,
creada si falta, u otra de las suyas; hasta entonces espera en su perfil, aunque RookStudio se cierre. *Volver al
mosaico* (Esc) vuelve al mosaico del canal.

En la página Motores, la ficha de un motor tiene *Lichess TV: Bots, Ordenador*: los mejores bots de Lichess, o jugadores
contra su IA, en el mosaico, con ese motor analizando cada partida.

Sus propias partidas nunca aparecen, ni siquiera destacadas: las de su cuenta vinculada y las de su bot de Lichess
(consulte [Un bot de Lichess](#un-bot-de-lichess)). Mientras dura una de sus partidas en directo, los motores del
mosaico descansan (consulte [Juego limpio](#juego-limpio)). Lo que sale de la máquina: el canal pedido y las partidas
seguidas, sin cuenta; no se guarda nada por sí solo. Ctrl+K tiene *Lichess TV*, cada canal en el mosaico (y en el
Tablero una vez leída la tarjeta), y, para la partida del Tablero, quedarse en ella o pasar a la siguiente partida del
canal, guardarla, y volver al mosaico.

### Torneos de Lichess
<!-- en: lichess-tournaments fe42cfa6 -->

La tarjeta *Torneos de Lichess* de la página Lichess lista las arenas de Lichess en curso y próximas, leídas sin cuenta:
*Rápida*, *Clásica* o *Todas*, cada línea con su nombre, su ritmo de juego, cuándo (*quedan 38 min*, *dentro de 40
min*), sus jugadores, *Seguir*, y *Unirse* o por qué no: *Blitz: en lichess.org* (un clic lo abre), *condición no
cumplida* (bajo el ratón, cuál, con sus cifras). Las arenas de variantes no se muestran; la lista se vuelve a leer
cuando se muestra la tarjeta, como mucho una vez por minuto.

*Los torneos suizos de sus equipos*, debajo, lista los de los equipos de los que es miembro: leer sus equipos necesita
un permiso más, `team:read`, que se pide una vez (*Leer mis equipos…*). Cada línea da sus rondas, su ritmo de juego,
cuándo, sus jugadores, y *Unirse*; *Seguir* mientras se juega; *Guardarlo en una base de datos…* cuando ha terminado.

*Seguir* muestra el torneo en el mosaico de las retransmisiones, su cuarta fuente junto a *Retransmisiones*, *Jugadores
seguidos* y *Lichess TV*: las partidas en curso de sus ocho primeros, tal como las da el torneo, y una partida terminada
deja su lugar a la siguiente; Lichess muestra sus jugadas con tres jugadas de retraso, y deja que una dirección siga
ocho partidas a la vez, contando con ellas las rondas y los jugadores que sigue; cada una analizada por su motor, como
hace el mosaico. A la derecha, su clasificación, pedida cada 15 segundos: el puesto, el rating, la hoja (los puntos de
cada partida, la más reciente al final como en lichess.org, los puntos dobles de una racha en naranja) y la puntuación
de cada jugador; la de un suizo, tras su última ronda. Un clic elige una partida, un doble clic la abre en la página
Tablero; su propia partida nunca se muestra. Un suizo no lista sus partidas en curso: se buscan por jugador, las de sus
ocho primeros, en cada ronda. Sin cuenta; no se guarda nada por sí solo. Ctrl+K tiene *Torneos de Lichess: arenas y
torneos suizos*, *Seguir la arena: …* (una vez que la tarjeta ha leído la lista) y el torneo seguido en el mosaico.

### Preparar una partida
<!-- en: preparing-a-game e92b6c53 -->

La tarjeta *Preparar una partida contra* de la página Lichess toma un nombre de Lichess y abre su dosier (consulte [El
dosier de un jugador](#el-dosier-de-un-jugador)) con su fuente Lichess marcada. Sus partidas del último año, blitz,
rápidas y clásicas, entran en una base de datos propia, *Lichess · nombre*, que se sincroniza de nuevo la próxima vez, y
su perfil público da su nivel. El dosier muestra entonces lo que juega en línea junto a lo que sus bases de datos tienen
de este jugador (el jugador cuya cuenta de Lichess es, una vez vinculada), las partidas entre ambos (con su cuenta
vinculada), y las líneas que juega a menudo a las que los repertorios de usted no responden, en las dos fuentes, las más
frecuentes primero; un clic en una la abre en el Tablero, con su pestaña Árbol sobre sus partidas. Solo su nombre y esos
filtros van a Lichess. Mientras se juega en Lichess una partida suya contra este jugador, el dosier no muestra nada de
él.

Para un rival que juega en chess.com, escriba su nombre en *Preparar una partida contra* de la tarjeta chess.com de la
página Inicio (aparece una vez dado el nombre de usted, consulte [Sus ratings de chess.com](#sus-ratings-de-chesscom)),
o tras Ctrl+K, *Preparar una partida contra un jugador de chess.com…*. Sus partidas de los últimos doce meses llegan mes
a mes a *chess.com · nombre*, sin bullet ni variantes; *Cancelar* conserva las que llegaron; la próxima vez solo se
piden los meses que faltan y el más reciente. Las partidas de chess.com de usted contra este jugador también cuentan,
cada una una vez. Solo su nombre va a chess.com, con las peticiones de sus meses y de sus ratings. Mientras juega allí
contra este jugador por correspondencia, su dosier está bloqueado y no se pide nada sobre él. RookStudio no puede ver
las partidas en directo de usted en chess.com: no prepare contra alguien durante una de ellas; respetar las reglas de
juego limpio del sitio depende de usted.

### Las evaluaciones de Lichess, sin conexión
<!-- en: lichesss-evaluations-offline e972bc19 -->

La tarjeta *Las evaluaciones de Lichess, sin conexión* guarda en su disco lo que los servidores de Lichess han calculado
para 418 millones de posiciones (database.lichess.org, CC0): para cada una, la evaluación, la profundidad y la primera
jugada de su búsqueda más profunda. Después no se pide nada a la red, y una evaluación se muestra al instante allí donde
Lichess tiene una.

- **Lo que se conserva**: todas las posiciones (unos 3,6 GB), o solo las aperturas (unos 1,5 GB), las posiciones con 24
  piezas o más en el tablero. El archivo de Lichess no da número de jugada: en las partidas de Lichess, 24 piezas o más
  son el 89 % de las posiciones de las 20 primeras jugadas y el 8 % de las posteriores. Las líneas de Lichess quedan
  fuera: ocuparían casi cinco veces más espacio, para lo que su motor vuelve a encontrar en un segundo.
- **Descargar y preparar** (Intro) lee el archivo de Lichess, unos 21 GB, mientras se descarga, y solo conserva lo que
  eligió; *Un archivo ya descargado…* lee en su lugar `lichess_db_eval.jsonl.zst` de su disco. Durante la preparación
  necesita algo más del doble del espacio de lo que conserva; la tarjeta dice cuánto espacio libre tiene su disco.
- Las posiciones leídas empiezan a responder por tandas de unos pocos millones, sin esperar al final. *Cancelar*, un
  corte de red o el cierre del programa: *Continuar* retoma el archivo donde se detuvo, *Empezar de nuevo* olvida lo
  leído.
- Una vez terminada la preparación, la tarjeta da las posiciones, el tamaño y la fecha del archivo. Lichess vuelve a
  publicar el archivo cada mes: *Actualizar* pregunta a database.lichess.org su fecha y lee un archivo más reciente,
  mientras las evaluaciones guardadas siguen respondiendo hasta que esté listo. *Quitarlas* libera el disco.

Se muestran en tres lugares:

- la pestaña Análisis: una línea encima del motor, *Lichess sin conexión · +0.31 · profundidad 46 · 6…e6*, con la
  evaluación del lado de las blancas (un clic muestra la jugada en el tablero);
- la revisión de una partida: una posición conocida a profundidad 30 o más se toma tal cual, sin búsqueda, y el motor
  busca las demás (su última pasada, 5 segundos por posición por defecto, rara vez llega más hondo);
- la pestaña Árbol: una columna *Eval.*, la evaluación tras cada jugada.

Lo que sale de la máquina: la petición del archivo a database.lichess.org, y nada más. Mientras se juega en Lichess una
de sus partidas, se ocultan como el motor (consulte [Juego limpio](#juego-limpio)).

### En línea para el análisis
<!-- en: online-for-the-analysis 1f447190 -->

Tres servicios: por cada uno se pregunta en su primer uso (para esta posición, siempre, o ahora no), y aquí se puede
cambiar:

- **La evaluación en la nube de Lichess**, en la pestaña Análisis: se envía la FEN de cada posición mostrada, sin
  cuenta, y Lichess responde con las líneas que sus servidores ya han calculado, cuando las tiene. Su propio motor responde
  siempre.
- **Finales en línea, hasta 7 piezas**: para una posición de siete piezas o menos que las tablas de su disco no conocen,
  se envía su FEN a las tablas de Lichess, sin cuenta. Dan el veredicto y a qué distancia está el final, en la pestaña
  Análisis, y cada jugada según su resultado en la pestaña Finales, con las líneas principales de sus jugadas (consulte
  [La pestaña Finales](#la-pestaña-finales)). Una victoria que la regla de las cincuenta jugadas convierte en tablas,
  una «cursed win» en palabras de las tablas, se dice «ganada, pero tablas por la regla de las cincuenta jugadas». Con
  ocho piezas y peones enfrentados, dan el veredicto y las jugadas hasta la siguiente captura, promoción o mate. La
  comprobación de los finales de un torneo terminado les pide unas pocas posiciones por partida, una vez autorizada para
  esa comprobación o siempre (consulte [Comprobar los finales con las
  tablas](#comprobar-los-finales-con-las-tablas)).
- **El explorador de Lichess**, en la pestaña Árbol: por cada posición se envían su FEN y el filtro elegido, con su
  token; necesita una cuenta vinculada. No se envía nada de sus bases de datos.

Las respuestas se guardan en su perfil: las de las tablas para siempre, las de la nube durante un mes. Cuando Lichess
pide una pausa (demasiadas peticiones en poco tiempo), se muestra la cuenta atrás; sin conexión, se indica lo que sigue
funcionando.

## El asistente
<!-- en: the-assistant d3ffeeba -->

El asistente comenta sus partidas y responde a sus preguntas sobre ellas, en su máquina. Se basa en lo que establecen su
motor, sus bases de datos y las tablas de finales, y lo dice con palabras; cuando nada lo establece, también lo dice.
Escribe en inglés o en francés (en inglés para los demás idiomas de la interfaz).

### Su modelo
<!-- en: its-model 1e5f4544 -->

El asistente necesita su modelo, *RookStudio commentary v11*, descargado una sola vez de huggingface.co (unos 2,7 GB en
el disco, y unos 3 GB de memoria mientras funciona), verificado al llegar; una descarga cortada se reanuda donde estaba.
Lo ofrece la primera tarjeta de la pestaña Preguntas, de *Comentar esta jugada* y de la revisión; *Un archivo GGUF del
disco…* toma otro modelo, que responde a las preguntas pero no ha aprendido los comentarios de RookStudio (esos siguen
siendo los de las plantillas). Solo la descarga del modelo pasa por Internet: sus partidas, sus preguntas y sus
respuestas se quedan en la máquina.

Funciona en un proceso propio, en la GPU cuando hay una disponible (un comentario en un cuarto de segundo
aproximadamente), si no en el procesador (unos 3 segundos). Se carga con la primera pregunta o el primer comentario, y
se libera tras un cuarto de hora sin uso, o con *Liberar* (en la página Inicio, en **Ajustes** o en Ctrl+K). Mientras un
torneo usa la GPU, responde en el procesador (*Usar la GPU de todos modos* si quiere); un controlador gráfico que falla
lo envía al procesador, y *Volver a probar la GPU* lo vuelve a intentar. *Ajustes* > *Asistente*: su modelo, la GPU o el
procesador, los minutos antes de liberarlo (0: se mantiene hasta *Liberar*).

Sin el modelo, todo lo demás funciona: el análisis, las cifras de la revisión, los comentarios de plantilla, el árbol.

### Preguntas
<!-- en: questions e1e09fc4 -->

La pestaña Preguntas (Alt+5) acepta una pregunta sobre la posición o la partida, escrita o elegida entre las
sugerencias: por qué la última jugada, cuál es la amenaza, la mejor jugada, quién jugó esta posición, qué apertura es
esta. Sabe explicar una jugada, dar la mejor jugada o la amenaza, probar una jugada, comparar dos; dar las partidas de
referencia y las jugadas que se juegan en una base de datos; nombrar la apertura; contar lo que dicen las tablas de
finales. Cada respuesta muestra en qué se basa (la búsqueda del motor, el árbol, los nombres de las aperturas, las
tablas) y sus acciones: jugar la jugada, mostrar la línea en vista previa, abrir la partida más fuerte, añadir la
respuesta a la notación. A una pregunta que va más allá de lo que sabe hacer responde con un «No sabría decirlo» y lo
que puede mostrar en su lugar.

El motor de la pestaña Análisis responde por él, en un proceso propio (un hilo, 300.000 nodos por posición): las
preguntas necesitan un motor en la biblioteca.

### Los comentarios del asistente
<!-- en: comments-by-the-assistant 009c27cb -->

*Comentar esta jugada* (Alt+C, o Ctrl+K) escribe el comentario del asistente sobre la jugada mostrada, y *Comentar los
momentos clave*, en la revisión, uno sobre cada momento clave. Sus comentarios se muestran en gris azulado y en
cursiva, tras un bocadillo; con el cursor, en qué se basa cada uno: el motor, los hechos de las posiciones, la base de
datos de la teoría, el modelo o una plantilla. Sin el modelo, los comentarios son plantillas, escritas a partir de los
mismos hechos.

Una jugada que ya tiene un comentario (el de usted, el análisis de Lichess de una partida, el del comentarista de una
partida) lo conserva tal cual: el del asistente va después, aparte, en un recuadro de su color bajo su nombre. En el PGN
son dos comentarios seguidos, el del asistente marcado con `[%rs assistant]`; otro programa lee dos comentarios, y
RookStudio vuelve a poner cada uno en su sitio. Ctrl+Z quita el comentario del asistente. Un doble clic lo corrige, y
pasa a ser suyo: en una jugada que ya tiene un comentario suyo, el texto corregido se añade tras él, como un solo
comentario. Una respuesta de la pestaña Preguntas añadida a la notación también es un comentario del asistente.

## Suites de tests
<!-- en: test-suites 2127eb6d -->

La página **Suites** ejecuta una suite de tests EPD: posiciones con su mejor jugada (`bm`), las jugadas que hay que
evitar (`am`) o, para la Strategic Test Suite, los puntos de varias jugadas (`c0 "f5=10, Be5+=2"`).

- **Suite**: un archivo EPD, o un libro EPD de la biblioteca. Las líneas sin una posición legal o sin una de estas
  operaciones se descartan (se muestra su número).
- **Motores**: cualquier número de motores de la biblioteca, con sus opciones; *Hash* y *Threads* imponen un valor
  a todos (0 = el de cada motor).
- **Tiempo**, **Nodos** o **Profundidad** por posición. *Encontrada desde (medias jugadas)*: una búsqueda se
  detiene en cuanto una solución ha seguido siendo la primera jugada del motor durante esa cantidad de medias jugadas
  más de profundidad (0 = cada búsqueda usa todo su tiempo).
- **Concurrencia automática**: con un tiempo, los núcleos físicos − 1 divididos entre los hilos de los motores; con
  nodos o una profundidad, todos los hilos de hardware. Cuando **Ajustes** › *Núcleos fuera de los torneos* elige
  núcleos, los motores de la suite se atienen a ellos, y la cuenta es uno por núcleo elegido, o por hilo.

Una posición está resuelta cuando la jugada final del motor es una solución: una de `bm`, ninguna de `am` o, si solo
hay puntos, la que más tiene. Su tiempo de solución es el momento en que el motor se decidió por esa jugada. La
cuadrícula muestra las posiciones frente a los motores, ✓ con el tiempo de solución o ✗ con la jugada jugada, y los
puntos STS; los totales van primero: posiciones resueltas, su tiempo medio y la puntuación STS. Una ejecución
terminada se guarda en `suites/` en el perfil; *Comparar con una ejecución guardada…* añade las columnas de una
ejecución anterior de la misma suite, para comparar versiones de un motor. *Exportar CSV…* escribe la cuadrícula.

## Nuevo torneo
<!-- en: new-tournament 6d169de4 -->

**Torneos → Nuevo torneo** abre la configuración: una tarjeta de filas plegadas que dicen cómo se juegan las
partidas, los participantes con la biblioteca de motores al lado, y un resumen en vivo a la derecha (número de
partidas, partidas por motor, duración estimada, aperturas, ajustes comunes, ventaja de tiempo). La configuración del
último torneo se conserva, así que volver a probar dos versiones de un motor consiste en: elegir A y B, **Iniciar**.

Todo en la página se puede hacer desde el teclado: Tab y las flechas se mueven entre las filas, las listas y los
botones, Intro o Espacio abre una fila o una lista, y las teclas de [los participantes y la
biblioteca](#los-participantes-y-la-biblioteca) funcionan ahí. **Iniciar** crea el torneo y lo juega; **Añadir a la
cola** lo guarda para más tarde (consulte [Cola y relanzamiento](#cola-y-relanzamiento)).

### El resumen y sus comprobaciones
<!-- en: the-summary-and-its-checks d0557940 -->

El resumen indica la memoria que pueden ocupar las tablas hash: dos procesos de motor por cada partida jugada a la
vez, y los motores que esperan su siguiente partida, cada uno con su `Hash`. Por encima de la memoria libre avisa (el
sistema recurrirá al archivo de intercambio), nombrando el motor con el `Hash` más grande; por encima de la memoria
instalada el torneo no empieza. `--run` dice lo mismo. Cuando el presupuesto de memoria de **Ajustes** permite jugar a
la vez menos partidas que la concurrencia, el resumen dice cuántas (cada partida ocupa el `Hash` de sus dos motores y
lo que ocupan además sus procesos), y también lo dice la fila *Concurrencia*; lo mismo para las partidas con un motor
que usa una GPU, frente a las *GPU*. También nombra los motores cuyo programa cambió desde su último torneo (una nueva
compilación), con *Qué cambió* cuando la ficha del motor lista nuevos valores por defecto u opciones nuevas (consulte
[Programas recompilados](#programas-recompilados)).

Lo que fallaría se indica con el motor, el recurso y la solución, un botón bajo la línea (la paleta de comandos lista
las mismas soluciones):

- un programa o una carpeta de trabajo no encontrados: *Abrir el motor* (su ficha en la página Motores),
  *Localizar…*; un libro de aperturas no encontrado: *Localizar…*;
- un motor cuyos propios `Threads` (su ajuste, o si no su valor por defecto: algunos motores toman todos los núcleos)
  superan los hilos que le tocan a cada partida con las partidas jugadas a la vez (los núcleos físicos con un reloj y
  varias partidas a la vez; todos los hilos de hardware para una partida sola, cuyos dos motores piensan por turnos), o
  la mitad de los hilos de hardware cuando se juegan varias partidas a la vez: *Bajar Threads a N* fija la opción del
  motor en la biblioteca, *Abrir el motor*. Unos `Threads` dados por la configuración por encima de lo que tiene la
  máquina reciben *Bajar Threads* donde se dan (la celda del participante, los ajustes comunes). Cuando una partida a
  la vez los cabría, *Jugar una partida a la vez* pone en cambio la concurrencia a 1, y los motores conservan sus
  hilos. La lista de participantes marca un motor así con un *!*, y los motores del match se señalan debajo de ellos;
- un valor de opción que un motor rechaza (fuera de su rango, que no está entre sus valores posibles, una opción que
  ya no tiene): fastchess no lo envía, y el motor juega con su valor por defecto;
- las tablas Syzygy que usa el torneo: las carpetas de la adjudicación y aquello a lo que apunta el `SyzygyPath` de
  cada motor (varias carpetas separadas por `;` en Windows, `:` en los demás sistemas). Para las piezas usadas (las
  *Máx. piezas* de la adjudicación, o si no las tablas más grandes encontradas), todos los archivos WDL (`.rtbw`)
  deben estar, y ningún archivo cortado (un archivo Syzygy mide 16 bytes más que un múltiplo de 64; los motores
  ignoran un archivo de otro tamaño, y algunos se detienen cuando lo encuentran): *Syzygy 6 piezas: faltan 14
  archivos en D:\TB (KRPPvKR.rtbw…)*, *Adjudicación hasta 6 piezas, pero solo hay archivos de 5 piezas*,
  *SyzygyPath de Alpha apunta a una carpeta sin archivos de tablas*, con *Abrir la carpeta* y *Bajar a 5 piezas*;
  la descripción emergente lista los archivos. Son avisos: la adjudicación y los motores se las arreglan sin los
  archivos que faltan. Solo una adjudicación sin carpeta, o cuyas carpetas no contienen ninguna tabla, detiene el
  torneo al empezar (fastchess la rechaza): *Localizar…* elige otra carpeta. Las carpetas se leen en segundo plano,
  y de nuevo cada pocos segundos mientras se muestra el resumen.

Un inicio rechazado nombra los mismos problemas, con sus soluciones y *Abrir el registro*. Cada problema tiene un
**?** que abre su entrada en [Solución de problemas](#solución-de-problemas).

### Perfiles y plantillas
<!-- en: profiles-and-templates df08e65d -->

**Perfiles.** Las cinco primeras filas, *Formato*, *Ritmo de juego*, *Aperturas*, *Adjudicación* y *Ajustes de los
motores*, son cada una un perfil con nombre: su lista elige uno, la línea de al lado dice qué juega («40 jugadas en
15 min, repetido», «tablas 40/8/10 cp · TB 6 piezas»; su descripción emergente da lo mismo tal como lo escriben
cutechess y fastchess, `tc=40/900`, `-draw movenumber=40 movecount=8 score=10`), y ✎, o un clic en esa línea, abre
los detalles ahí mismo, debajo. Un cambio hecho solo para este torneo pone un punto junto al perfil, y su lista y sus
detalles ofrecen *Actualizar* (el perfil adopta el cambio, para todos los torneos y plantillas que lo usan),
*Revertir* y *Guardar como perfil…* (con un nombre nuevo). El programa incluye perfiles predefinidos:

- ritmos de juego: 10+0.1 y 60+0.6 (los tests cortos y largos de fishtest), 2+1, 40/4, 40/15 y 40/20 (40 jugadas en
  4, 15 o 20 minutos, repetido, como las juegan las listas de rating), y 200k nodos por jugada;
- formatos: SPRT mejora [0, 3] y no regresión [-5, 0], un match de 1000 partidas, un todos contra todos, un gauntlet,
  un suizo de 9 rondas, una eliminatoria y un encuentro por equipos;
- adjudicaciones: ninguna, una estándar (tablas desde la jugada 40 tras 8 jugadas dentro de 10 cp, derrota tras 3
  jugadas a 600 cp) y la misma con las tablas de finales hasta 6 piezas;
- ajustes de los motores: los de cada motor, o Hash de 16, 64 o 256 MB con 1 hilo y los libros propios de los motores
  desactivados;
- aperturas: sin libro, o las 960 posiciones de Chess960.

Un perfil suyo guardado con el nombre de uno predefinido ocupa su lugar; eliminarlo (desde su lista, tras una
confirmación) recupera el predefinido, y las configuraciones y plantillas que lo usaban conservan sus valores. Los
perfiles se guardan en `profiles.json` en la carpeta del perfil, y la paleta de comandos (Ctrl+K) los lista: elegir
uno lo aplica a la configuración. La paleta también abre cada fila de la configuración por su título, y carga o guarda
plantillas. Las carpetas Syzygy no están en ningún perfil: pertenecen a este ordenador, y la adjudicación y los
motores las comparten. Las filas *Concurrencia* y *PGN y otros* contienen lo que es solo de este torneo.

**Plantilla** y **Nombre**, junto a *Iniciar*: una plantilla es la configuración entera, un perfil para cada sección
más lo que ningún perfil contiene (el nombre, los participantes, la concurrencia, los archivos PGN, la
retransmisión). El menú carga una o guarda la configuración como plantilla (*Guardar la configuración como
plantilla…*, que pregunta antes de reemplazar una plantilla con el mismo nombre), y la paleta de comandos también las
carga. Una sección que seguía su perfil cuando se guardó la plantilla sigue ese perfil, así que actualizar un perfil
actualiza todas las plantillas que lo usan; una sección cambiada para ese torneo conserva sus propios valores. Las
plantillas guardadas por versiones anteriores se cargan tal como eran, y sus secciones reciben los perfiles a los que
equivalen. Un nombre vacío se forma a partir de los motores.

### Formato
<!-- en: format 29a36e7c -->

La descripción emergente de cada formato dice qué es.

- *Match*: dos motores, A (el motor a prueba; todas las estadísticas son desde su punto de vista) y B (la
  referencia). Un número fijo de partidas, hasta que lo detenga, o un SPRT: elo0, elo1, alpha, beta, modelo
  (`normalized` usa límites en nElo como fishtest y OpenBench, `logistic` el Elo clásico, `bayesian` BayesElo) y un
  número máximo de partidas opcional. Los perfiles SPRT mejora y no regresión dan los límites habituales, y la línea
  bajo los límites indica cuántas partidas es probable que dure el test. *Calculadora…* dibuja, como la calculadora
  SPRT de fishtest, la probabilidad de que se acepte H1 y el número esperado de partidas frente a la diferencia de Elo
  real, a partir de una proporción de tablas esperada y del sesgo RMS de las aperturas; *Usar estos límites* devuelve
  a la configuración los límites que se le dieron. *Sesgo Elo* (0 por defecto) se suma a ambos límites, para probar
  frente a una versión que se sabe más fuerte o más débil en esa medida: [0, 3] con un sesgo de 5 da el SPRT [5, 8],
  que el resumen, la vista general y el modo sin interfaz gráfica escriben `SPRT [0, 3] + 5`; la calculadora y la
  línea bajo los límites lo tienen en cuenta. *Partidas mín.* (0, ninguna, por defecto) retiene la decisión hasta que
  se juegan esas partidas, con el LLR aún calculado y mostrado, para proteger un test corto de una parada temprana por
  suerte: un LLR más allá de un límite antes de eso se indica bajo la barra del LLR y el match continúa; una vez
  alcanzadas las partidas, el siguiente par que termine con el LLR más allá de un límite termina el match. Un máximo de
  partidas inferior al mínimo termina el match sin decisión. Es la forma más rápida de comparar dos versiones de un
  motor, y no hace falta nada más.
  *Colores* (*Alternados* por defecto) indica quién lleva las blancas: A y B por turnos, o *A siempre con blancas* o *B
  siempre con blancas*, como `-noswap` (y `-reverse`) de fastchess, para partidas con ventaja en las que el motor más
  fuerte debe llevar siempre el bando en desventaja, o una apertura probada desde un solo bando. Las partidas siguen
  yendo por pares, ambas con los mismos colores, pero cada partida tiene su propia apertura, la siguiente del libro
  (como `-games 1` de fastchess): los pares y sus estadísticas se mantienen, la puntuación incluye la ventaja de las
  blancas, y el sesgo RMS, que invertir los colores anula, no se muestra. El resumen y la cabecera del match lo indican.
- *Todos contra todos*: cada motor juega contra todos los demás, *Ciclos* veces, cada vez dos partidas con los
  colores invertidos (lo que cutechess llama rondas, de 2 partidas por encuentro). Las rondas siguen las tablas de
  Berger, así que cada motor juega una vez por ronda.
- *Gauntlet*: los primeros *Motores probados* (los cabezas de serie) juegan contra todos los demás; los demás no
  juegan entre sí.
- *Suizo*: un número de *Rondas*. Cada ronda son dos partidas, con los colores invertidos, contra un motor con una
  puntuación similar; nadie se enfrenta dos veces al mismo rival cuando puede evitarse. Con un número impar de
  motores, el motor peor clasificado que aún no ha descansado recibe un descanso, que vale un punto.
- *Eliminatoria*: los motores se ordenan como cabezas de serie según el orden de su lista, los primeros cabezas de
  serie reciben los descansos cuando el número de participantes no es una potencia de dos, y los dos primeros cabezas
  de serie solo pueden enfrentarse en la final. Un match son *Pares de partidas por match* pares de partidas; un match
  empatado recibe un par más cada vez, hasta diez, tras lo cual pasa el cabeza de serie mejor situado.
- *Encuentro por equipos*: dos equipos de motores, para comparar una familia de motores, o un conjunto de versiones,
  con otra en su conjunto. *Emparejamientos*: *Cada motor contra todos*, cada motor de un equipo contra cada motor
  del otro equipo, un rival por ronda (un sistema Scheveningen; los equipos pueden ser de distinto tamaño), o
  *Tablero a tablero*, el primer motor de cada equipo contra el primero del otro, el segundo contra el segundo, y así
  sucesivamente (equipos del mismo tamaño). Cada emparejamiento se juega *Ciclos* veces, cada vez dos partidas con la
  misma apertura, con los colores invertidos; los colores de la primera partida alternan de tablero en tablero y de
  un ciclo al siguiente. *Equipo A* y *Equipo B* dan nombre a los equipos («Equipo A» y «Equipo B» si no tienen
  nombre); a su lado, cuántos motores tiene cada uno. Los equipos se forman en la lista de participantes: la mitad
  superior de la lista es el equipo A, la mitad inferior el equipo B (el equipo A recibe el impar), hasta que se ponen
  motores en un equipo.

### Los participantes y la biblioteca
<!-- en: participants-and-the-library a7ef2e55 -->

**Participantes**, con la **Biblioteca** al lado (debajo en una ventana estrecha). Cada participante es una línea:
su puesto (una estrella para los motores probados de un gauntlet), su nombre, su Elo de referencia, lo que juega de
forma distinta a los ajustes comunes («Hash 512 MB · 80 % del tiempo») y ⋯, resaltado cuando tiene ajustes propios.
⋯, un clic derecho o la tecla Menú los abre: su propio `Hash`, `Threads`, nodos o profundidad fijos, ventaja de
tiempo (un porcentaje del ritmo de juego, con reloj), su propio *Libro*, *Este motor otra vez, con otro libro*, las
opciones para moverlo y *Quitar*. El orden de la lista determina los cabezas de serie: arrastre los participantes
para reordenarlos (los cabezas de serie primero), o pulse Ctrl+Arriba o Ctrl+Abajo para llevarlos al principio o al
final, Alt+Arriba o Alt+Abajo para moverlos de uno en uno. Ctrl o Mayús clic selecciona varios; Supr (o *Quitar*)
los quita.

En un encuentro por equipos, el puesto es el equipo y el tablero, A1, A2… para el equipo A, B1, B2… para el equipo B,
en el orden de la lista (tablero a tablero, A1 juega contra B1). El menú ⋯ pone al participante en un equipo;
*Equipo A* y *Equipo B* bajo la lista ponen en uno de ellos a los participantes seleccionados, y *Mitades* vuelve a
formar los equipos a partir de las mitades de la lista (la paleta de comandos ofrece lo mismo). Un motor añadido una
vez elegidos los equipos se une al más pequeño. El resumen dice cuántos motores tiene cada equipo, y un inicio se
rechaza, con el motivo, cuando un equipo está vacío o, tablero a tablero, cuando los equipos son de distinto tamaño.

La biblioteca lista los motores activos con su Elo de referencia, ordenados por nombre o por Elo (haga clic en la
columna), con un `!` en los que tienen algún problema (programa ausente o recompilado, última comprobación fallida: la
descripción emergente dice cuál) y un ✓ en los que ya juegan. El filtro busca en los nombres, los nombres que
comunican los motores, sus autores, programas, notas y grupos (Ctrl+F le da el teclado; Intro en él añade los motores
seleccionados, o el primero mostrado); una etiqueta por grupo muestra solo ese grupo, y *Añadir todos los mostrados*
añade el grupo entero. Haga doble clic en un motor, o seleccione varios con Ctrl o Mayús (Ctrl+A: todos los
mostrados) y pulse Intro, para añadirlos; o arrástrelos a un lugar entre los participantes. *Sugerir…* selecciona
los N motores activos que funcionan y cuyo Elo de referencia está más cerca del del primer participante (el motor a
prueba de un gauntlet), como mucho a 150 de distancia por defecto; Intro los añade. Para un match, la biblioteca
llena A y luego B (B se reemplaza cuando ambos están elegidos), y un motor arrastrado sobre A o B ocupa su lugar.

### Libros propios de los participantes
<!-- en: participants-own-books 580e52cc -->

*Libro*: un libro de aperturas propio del participante, como `book=`/`bookdepth=` de Cute Chess: un libro Polyglot
(`.bin`) o PGN de la página Libros y hasta qué profundidad se sigue, en medias jugadas desde el inicio de la partida,
incluida la apertura del torneo (*todo*: mientras el libro tenga una jugada; para un libro PGN, las primeras 40 medias
jugadas de sus partidas). Un libro PGN se convierte primero en un libro Polyglot: las jugadas de cada partida hasta
esa profundidad, cada jugada ponderada por el número de partidas que la juegan; las partidas con una jugada ilegal se
descartan y se cuentan. Esto se hace en segundo plano en cuanto se elige el libro (con el progreso en el botón
*Libro*, en su ventana emergente y en el resumen) y se guarda en la carpeta `book-cache` del perfil hasta que cambia
el archivo o la profundidad; un inicio que llega antes de que termine lo espera. Un libro que no se puede preparar
muestra por qué en su ventana emergente, con *Reintentar*; cada inicio también lo vuelve a intentar. Un torneo juega
con el libro preparado cuando se inició o se reanudó, aunque el archivo PGN cambie mientras tanto.

Mientras la posición está en ese libro, el participante juega de inmediato la jugada del libro, elegida según los
pesos del libro tal como los modifica la *Aleatoriedad* de las aperturas (también en la ventana emergente *Libro*, la
misma para todos los libros del torneo: consulte [Aperturas](#aperturas)); después toma el relevo su motor. Las
aperturas del torneo, si las hay, se juegan primero, con todos los motores; los libros EPD solo dan esas y aparecen
atenuados en la lista. Para comparar libros con un motor, elija *Este motor otra vez, con otro libro* en su menú ⋯:
cada copia juega como `<engine> (<book>)`, de modo que sus resultados y su rating quedan separados. En un match los
botones *Libro* están junto a A y B, y un motor puede jugar contra sí mismo con dos libros. Las jugadas de libro se
marcan con `{book}` en el PGN; al pasar el ratón sobre un nombre en la clasificación se muestra su libro. Los motores
WinBoard también pueden tener uno.

### Ajustes de los motores
<!-- en: engine-settings 7a93d075 -->

*Hash* y *Threads* impuestos a todos los motores, también en un match (0 = los de cada motor; los propios de un
participante, desde su menú ⋯, tienen prioridad); *Tablas Syzygy para los motores* da las carpetas de tablas de
finales (las mismas que las de la adjudicación) a todos los motores con una opción `SyzygyPath`, y *Libros propios de
los motores desactivados* pone `OwnBook` a false donde existe, para que todas las partidas se jueguen desde las
aperturas del torneo. Ambas opciones están desactivadas por defecto.

### Ritmo de juego
<!-- en: time-control 672cb041 -->

Tiempo base e incremento en segundos, jugadas por periodo opcionales y un margen antes de que una partida se pierda
por tiempo; un tiempo fijo por jugada (`go movetime`, con el mismo margen); un número fijo de nodos por jugada; o una
profundidad fija en medias jugadas (`go depth`), con la que ningún motor puede perder por tiempo.

### Concurrencia
<!-- en: concurrency 2a1855c3 -->

El número de partidas jugadas a la vez. En modo automático se mide al iniciar:

- nodos o profundidad fijos: una partida por hilo de hardware, ya que el Hyper-Threading no cambia las jugadas que se
  juegan;
- con reloj: núcleos físicos − 1, para que los motores no se ralenticen unos a otros.

*Núcleos* elige los procesadores que pueden usar los motores: *Todos los núcleos* (por defecto), *Núcleos P* o *Núcleos
E* en una máquina que tiene ambos (Intel desde su 12.ª generación, Apple silicon, los núcleos big y LITTLE de ARM), o
*Elegidos…*: una lista como la escribe `taskset -c` (`0-7,16-23`), con un mapa de los núcleos agrupados por la caché que
comparten, donde un clic añade o quita un núcleo y el nombre de un grupo elige solo ese grupo (la mitad de un procesador
X3D con la caché grande, en un clic). El proceso del torneo se atiene a ellos, y también los motores que inicia. En
macOS, que no mantiene ningún programa en núcleos dados, *Núcleos E* ejecuta los motores en segundo plano, como
`taskpolicy -b`: menos calor y más batería, más lentos cuando el Mac está ocupado; no hay ni *Núcleos P* ni *Elegidos…*.
En una parte de los núcleos, el número automático es una partida por núcleo elegido con reloj, una por hilo elegido con
nodos o profundidad fijos, y el campo se detiene en los hilos elegidos. Un torneo conserva su elección, que muestran su
línea en las listas y su cabecera: reanudado en un ordenador que no puede seguirla (núcleos P en una máquina con un solo
tipo de núcleo, un procesador que le falta), juega en todos los núcleos y lo dice en su cabecera y en su registro. Un
torneo en una máquina de **Ajustes** no tiene *Núcleos*.

La fila y la línea bajo el campo dicen qué regla eligió el número. *Afinidad de CPU* (desactivada por defecto; no en
macOS, que no la tiene) fija cada partida a un procesador, entre los núcleos elegidos, compartido por sus dos motores ya
que nunca piensan a la vez. fastchess solo la admite para motores de un solo hilo, así que se desactiva automáticamente
cuando un motor tiene `Threads` > 1. Aparece un aviso cuando concurrencia × hilos supera los hilos de hardware (o, con
reloj y varias partidas a la vez, los núcleos físicos). Una partida sola puede usar todos los hilos de hardware: sus dos
motores piensan por turnos y no frenan ninguna otra partida, así que la línea bajo el campo solo dice que más allá de los
núcleos físicos el hyperthreading añade poca velocidad. *Jugar en* elige la máquina en la que se juega el torneo
(consulte [Un torneo en una máquina](#un-torneo-en-una-máquina)).
### Aperturas
<!-- en: openings 0592eef6 -->

Un libro EPD, PGN o Polyglot (`.bin`) (una suite de aperturas), orden aleatorio o secuencial, el número de medias
jugadas que se conservan de un libro PGN, el índice de inicio y la semilla aleatoria (0 = un orden nuevo para cada
torneo). Cada apertura se juega dos veces, con los colores invertidos (en un match cuyos *Colores* están fijados, cada
partida desde su propia apertura).

Un libro Polyglot se sigue desde la posición inicial hasta una profundidad (8 medias jugadas si no se fija otra),
dejando fuera las jugadas que pesan menos de una décima parte de la mejor de su posición; sus líneas (una por cada
posición alcanzada, la primera que llega a ella) se escriben una vez en `<book>-<N>plies.pgn` en la carpeta del torneo
y se juegan como un libro PGN: cada partida empieza desde la posición inicial, y su PGN contiene las jugadas del
libro, marcadas con `{book}`. En orden aleatorio se escriben en el orden en que se sortean, cada una una vez: una
línea sale tanto antes cuanto más probable es, según los pesos de sus jugadas, de modo que un torneo que solo juega
parte del libro juega primero sus líneas principales; la semilla vuelve a sortear el mismo orden. En orden secuencial
conservan el orden del libro. Un torneo empezado con una versión anterior, que escribía las posiciones alcanzadas en
`<book>-<N>plies.epd`, sigue jugando desde ellas. *Aleatoriedad* (de −100 a 100, 0 por defecto) dice cómo cuentan los
pesos, como cuando Polyglot y Cute Chess eligen una jugada de libro: 0 los pesos tal cual, −100 solo la mejor jugada
de cada posición (una línea, salvo que varias compartan el mejor peso), 100 todas las jugadas por igual (vuelven las
jugadas raras); entre medias, −50 eleva los pesos al cuadrado y 50 toma sus raíces cuadradas. También elige las
jugadas de los libros propios de los participantes, y se muestra para ellos incluso con un libro EPD o PGN; el resumen
lo indica, y la línea bajo las copias de la clasificación da el libro con su profundidad y, para un libro Polyglot,
esta aleatoriedad.

*Variantes como líneas propias* (un libro PGN; desactivado por defecto) hace también de cada variante de sus partidas
una apertura: las jugadas anteriores a ella, luego las suyas hasta su final, después de la línea principal de la
partida, variantes anidadas incluidas; una línea que las medias jugadas reducen a otra ya dada por su partida aparece
una sola vez. Sin ello, solo se juega la línea principal de cada partida, y el resumen dice cuántas variantes no se
juegan, con *Jugar sus variantes*. Las líneas se escriben una vez en `<book>-lines.pgn` en la carpeta del torneo,
cortadas en las medias jugadas, y se juegan como cualquier libro PGN, que la línea bajo la clasificación nombra con sus
variantes. Para probar varias jugadas en una posición, escríbalas como variantes de una sola partida
(`12...Qc7 (12...d6) (12...d5) (12...f6) (12...O-O)`), desmarque *Orden aleatorio*, y cada una se juega tantas veces
como las demás, en el orden del libro, dos veces cada una con los colores invertidos; la pestaña *Aperturas* da luego
los resultados de cada una. Los libros PGN propios de los participantes cuentan también con ella las jugadas de sus
variantes, como las de sus partidas (cada jugada una vez por partida); se muestra para ellos incluso sin libro PGN.

En un todos contra todos, un gauntlet, un suizo o un encuentro por equipos, *La misma apertura para todos los pares de
una ronda* da a todos los pares de partidas de una ronda la misma apertura (tablero a tablero, un ciclo es una ronda:
todos los tableros juegan la misma apertura), la siguiente del libro en cada ronda, para que ningún motor reciba
aperturas más fáciles que los demás de su ronda (un motor añadido más tarde se pone al día en rondas propias, cada una
con su apertura).

*Marcar las aperturas desequilibradas* (desactivado por defecto) muestra, a medida que llegan las partidas, las
aperturas que deciden la partida por sí solas: una partida se marca al terminar si ambos motores vieron al mismo bando
por delante en al menos la puntuación fijada (200 cp por defecto) en cada una de sus primeras jugadas tras el libro (4
por defecto; las jugadas del libro propio de un participante cuentan como jugadas de libro). Lee las puntuaciones de
los motores, así que un motor que no da ninguna no marca nada; los resultados no cambian. La pestaña *Partidas*
filtra esas partidas (*Apertura desequilibrada*), la pestaña *Aperturas* marca sus aperturas con un `!` y las cuenta,
y la vista general cuenta las partidas. *Volver a jugar el par desde otra apertura* anula un par así una vez jugadas
sus dos partidas (se quedan en los archivos PGN y en el diario, como cualquier partida anulada) y lo vuelve a jugar
desde una apertura del final del libro (en el orden de juego del libro), que el torneo jugaría en último lugar, para
que las aperturas de los pares siguientes no se muevan; como mucho tres veces para un mismo par, tras lo cual el par
cuenta, marcado. La consola y la vista general dicen cuántas aperturas se sustituyeron.

### Chess960
<!-- en: chess960 515f3f2d -->

Fischer random, en las aperturas: sin libro, las 960 posiciones iniciales en orden aleatorio (escritas una vez en
`chess960.epd` en la carpeta de torneos); con un libro, sus posiciones. Todos los motores deben jugar Chess960: los
motores UCI con la opción `UCI_Chess960`, los motores WinBoard con la variante `fischerandom`. El resumen nombra los
que no lo juegan, y un torneo así no empieza.

### Adjudicación
<!-- en: adjudication a18dca1e -->

Tablas (desde un número de jugada, durante N jugadas consecutivas, por debajo de una puntuación), abandono (N jugadas
consecutivas por encima de una puntuación, opcionalmente con ambos motores de acuerdo), un número máximo de jugadas, y
tablas Syzygy.

### PGN y otros
<!-- en: pgn-and-misc ddcc7fe4 -->

- Nombre del evento: su descripción emergente nombra los dos archivos PGN en los que se escribe cada partida.
- *Añadir también cada partida a*: un archivo PGN suyo al que cada torneo añade sus partidas, como `-pgnout` de
  cutechess (nunca se sobrescribe, con el estilo de comentarios de ChessBase / Lichess o de cutechess), en el orden
  del calendario: las dos partidas de una apertura una junto a otra, las rondas en orden, sea cual sea el orden en que
  terminen. Una partida espera ahí hasta que se escriben las anteriores; una reanudación continúa; cuando no se puede
  escribir el archivo (bloqueado, movido), las partidas esperan y el torneo continúa, con un aviso en la vista
  general. Un fallo del programa o un corte de luz mientras se añaden partidas nunca las escribe dos veces: la
  reanudación comprueba el archivo y completa una escritura interrumpida, y nunca quita nada de él.
- Campos adicionales en los comentarios de las jugadas (nodes, seldepth, nps, pv, tbhits, `wdl=W/D/L` para los motores
  que lo comunican, y el tiempo de decisión `dt=`: cuándo se decidió el motor por la jugada que hizo), activados por
  defecto ya que los gráficos de la pestaña *Partidas* los leen (pv hace el PGN notablemente más grande). Con todos
  desactivados, el comentario de una jugada solo guarda su evaluación, su profundidad y su tiempo.
- *Reiniciar un motor que se cuelga*, y *Detener el torneo cuando un motor no arranca* (desactivado por defecto:
  consulte [Un motor que no arranca](#un-motor-que-no-arranca)).
- Guardar el registro del motor de cada partida (siempre se guarda para las partidas que terminan mal).
- *Comprobar las PV de mate*: la PV de una puntuación de mate debe tener la longitud correcta y terminar en mate.
  Todas las PV se comprueban en busca de jugadas ilegales, jugadas tras el final de la partida y una mejor jugada que
  no es su primera jugada; las jugadas con una PV errónea se marcan en la pestaña Partidas y se escriben en el
  registro.

### Consejos para los ajustes
<!-- en: tips-for-the-settings bdbfc7b7 -->

- **Comparar dos versiones de un motor**: un SPRT, mejora [0, 3] para un cambio que pretende ganar fuerza, no
  regresión [-5, 0] para una simplificación o una limpieza de código. Primero un ritmo de juego corto (10+0.1), luego
  uno largo (60+0.6) para lo que lo supere. Use un libro de posiciones equilibradas, no la posición inicial: si no,
  todas las partidas serían una de unas pocas aperturas.
- **Concurrencia**: déjela en automático. Con reloj, más partidas que núcleos físicos menos uno hacen que los motores
  se ralenticen unos a otros, y los resultados se desvían; con nodos o una profundidad por jugada, pueden jugar todos
  los hilos de hardware.
- **Threads**: 1 por motor para probar; muchas partidas de un hilo cada una dan más resultados por hora que pocas
  partidas de muchos hilos. Dé a todos los motores los mismos `Threads` y `Hash` en *Ajustes de los motores*. Para ver
  cómo juegan dos motores una posición con toda la máquina, deles todos los hilos de hardware y ponga *Concurrencia* a 1:
  nunca piensan en el tiempo del rival, así que piensan por turnos.
- **Hash**: lo suficiente para el ritmo de juego (de 16 a 64 MB a 10+0.1, 256 MB a 40/15 y ritmos más largos); el
  resumen avisa cuando el hash de las partidas ya no cabe en la memoria.
- **Adjudicación**: el perfil estándar ahorra tiempo en torneos largos sin cambiar mucho los resultados; desactívela
  para probar los finales de un motor, o use las tablas de finales.
- **Aperturas**: el orden aleatorio con una semilla fija permite volver a jugar un test exactamente igual; *La misma
  apertura para todos los pares de una ronda* es más justa en un todos contra todos con pocos ciclos.
- **Varios torneos**: dé al que más importa un peso mayor en lugar de pausar los demás (consulte [Varios torneos a la
  vez](#varios-torneos-a-la-vez)).

## Un torneo en curso
<!-- en: running-a-tournament 9bcba803 -->

Un torneo en marcha o abierto tiene un espacio de trabajo con una cabecera (nombre, progreso, *Pausa*, *Detener*,
*Clonar*, *Carpeta*, *Disposición*) y paneles, mostrados por defecto como pestañas:

| Pestaña | Qué muestra |
|---|---|
| Vista general | Los resultados hasta ahora y las estadísticas, los gráficos, la lista de comprobación del envío |
| Clasificación | La clasificación como tabla o como tabla cruzada, los rivales de un motor, las copias para un foro |
| Equipos | Un encuentro por equipos: el marcador de los equipos y la tabla cruzada de los dos equipos |
| Cuadro | Una eliminatoria: el cuadro, ronda a ronda |
| Calendario | Todos los pares de partidas, y los cambios en el torneo |
| Retransmisión | Archivos en directo, el servidor TLCS, la página web y lichess |
| Directo | Las partidas en curso |
| Partidas | Las partidas terminadas, sus filtros, su reproducción y su exportación |
| Aperturas | Los resultados por posición inicial |

### Vista general
<!-- en: overview 4199cd3c -->

**Un match**: Elo y nElo con su intervalo de confianza del 95 %, LOS, puntuación, recuentos pentanomiales, límites del
SPRT y LLR. *Estadísticas* (plegado) da las cifras de fishtest a partir de las partidas y de los pares: puntuación, Elo,
nElo y BayesElo con DrawElo, desviación típica por partida, el LLR de ambos, la razón de varianzas de los pares frente a
las partidas sueltas, el sesgo RMS de las aperturas, los tipos de pares equilibrados y los pares ganados frente a
perdidos, que *Copiar* incluye. Luego los gráficos: Elo y LLR a lo largo del tiempo, duración de las partidas, cómo
terminaron las partidas y *Búsqueda por motor*.

**Un torneo**: la clasificación (con *TF*, las pérdidas por tiempo de cada motor, en naranja en cuanto hay una; un *!*
junto a un motor que se colgó o hizo una jugada ilegal), el Elo de cada motor con su intervalo del 95 % en un gráfico
debajo, luego *Búsqueda por motor*, el progreso por ciclo o ronda, las partidas por hora y el tiempo restante, los
últimos resultados.

*Búsqueda por motor* da la media de cada motor en las jugadas que buscó, sin las jugadas de libro: profundidad, NPS,
tiempo por jugada, tiempo de decisión y uso del procesador; un clic en una columna ordena los motores por ella. Junto a
sus NPS, ×4 indica que el motor busca con 4 hilos: cuenta más nodos que con uno sin ser por ello más rápido, así que
compare sus NPS con los de motores que tengan los mismos. Los NPS necesitan motores que los den, y *nps* en *PGN y
otros* para volver a leerse al reanudar.

Ambos cuentan las partidas de aperturas desequilibradas, y las aperturas sustituidas, cuando la configuración las
busca, con *Mostrar* para esas partidas. Un torneo terminado añade una *Lista de comprobación del envío*: todas las
partidas jugadas, cada par con ambos colores, sin partidas duplicadas, sin cuelgues, pérdidas por tiempo ni jugadas
ilegales (con botones que abren esas partidas), el hash de cada motor (mostrado, no juzgado), ponder desactivado, el
libro de aperturas, las tablas de finales.

### Clasificación
<!-- en: standings 5f5e0950 -->

Puntos, partidas, pérdidas por tiempo (*TF*), victorias/tablas/derrotas, ratings con su intervalo de confianza,
Sonneborn-Berger (Buchholz en un suizo), descansos. *Tabla* los lista con un motor por fila; *Tabla cruzada* (todos
contra todos, hasta 200 motores) muestra cada emparejamiento. *Orden:* por puntos, puntuación % u orden inicial (que
mantiene en su sitio las columnas de la tabla cruzada de un gauntlet). Un clic en un motor lista debajo sus rivales:
partidas, con blancas, con negras, + = −, puntos y %, con los pares de los que solo se jugó una partida marcados; un
gauntlet se abre con su motor probado seleccionado.

*Copiar* como texto, o en BBCode para un mensaje de foro (con una línea que da el formato, el ritmo de juego, las
partidas y el libro), y en un gauntlet *Tabla del gauntlet en texto* o *en BBCode, para un foro* (el motor probado,
luego sus rivales según sus propios puntos, cada uno con puntos, %, Elo ±, W-L-D); *Exportar HTML…*. Todos tienen
*TF* como la clasificación del modo sin interfaz gráfica, siguen el orden elegido y terminan con una línea que da las
partidas jugadas de las previstas, la proporción de tablas, el ritmo de juego, el libro (con las medias jugadas
conservadas de un libro PGN; para un libro Polyglot, su profundidad y cómo se eligieron sus jugadas, p. ej. `book:Perfect2023.bin (8
plies, moves by weight)`) y el evento. Las copias firman entonces con *RookStudio* y su versión, y la tabla del
gauntlet usa = en lugar de - para las líneas, para que una tabla publicada en un foro se distinga de las de otros
programas.

### Equipos
<!-- en: teams 8c845645 -->

Solo en un encuentro por equipos, en la pestaña *Clasificación* (donde se abre) y en lo alto de la *Vista general*:
el marcador de los equipos, «Lynx 17½ – 18½ Otter», con las partidas jugadas, la puntuación % del equipo A, la
diferencia de Elo que representa esa puntuación con su intervalo del 95 % y el LOS, contados sobre los pares de
partidas como las estadísticas de un match (pentanomial); luego los motores de cada equipo con sus partidas, puntos,
%, rating y los puntos que cada uno sumó contra cada motor del otro equipo (B1, B2… como columnas, el nombre bajo el
cursor): la tabla cruzada de los dos equipos. *Tabla* y *Tabla cruzada* muestran los motores como en cualquier
torneo. *Copiar* y *Exportar HTML…* dan los marcadores de los equipos y los motores de ambos equipos enfrentados entre
sí, con la línea de debajo.

### Cuadro y calendario
<!-- en: bracket-and-schedule fe207ac0 -->

*Cuadro*, solo en una eliminatoria: el cuadro, ronda a ronda, con el marcador de cada match. *Calendario*: cada par
de partidas por ciclo o ronda, con su estado y la apertura que juega (una vez empezado, o una vez empezada su ronda
cuando la ronda comparte una), y los cambios en el torneo (consulte [Modificar un torneo en
curso](#modificar-un-torneo-en-curso)).

### Directo
<!-- en: live 59d5ab65 -->

Las partidas en curso, como un mosaico de tableros o una partida en primer plano con los relojes, la búsqueda en curso
de cada motor (profundidad, puntuación, nodos, nps, PV en SAN), la lista de jugadas y el gráfico de la partida (consulte
[El gráfico de la partida](#el-gráfico-de-la-partida)): las evaluaciones de los dos motores, y en sus pestañas sus
posibilidades de victoria, el tiempo por jugada con el tiempo de decisión, la profundidad con la seldepth, los nodos,
la velocidad, los accesos a tablas de finales, cuánto se separan, o cuántas medias jugadas de lo que predijo la PV del
otro motor repite una PV. Las proporciones de victoria/tablas/derrota (`UCI_ShowWDL`, activado para los motores que lo
tienen cuando se añaden) siguen cada línea de búsqueda; la pestaña *V/T/D* las dibuja como bandas, con las victorias de
las blancas abajo.

Cuando hay sitio (una partida en primer plano, un panel grande), cada motor tiene su tarjeta: su logo tan alto como su
nombre y su reloj (cuando los logotipos están activados, consulte [Apariencia](#apariencia)), lo que hace (piensa, o la
jugada que hizo), su búsqueda cifra por cifra (profundidad y seldepth, evaluación, nodos, velocidad, los accesos a
tablas de finales y el llenado del hash cuando el motor los envía, el tiempo dedicado a la jugada hasta ahora) y toda su
PV; el motor que espera muestra lo que decía al jugar, con el momento en que se decidió. Junto al mosaico, el panel
conserva una línea de cifras y las 12 primeras medias jugadas de la PV. *Evaluación del bando que juega* | *Evaluación
de las blancas*, a la derecha de la pestaña, elige el lado de todas sus evaluaciones: el del bando que juega, como
fastchess las escribe en el PGN, o el de las blancas; la barra de evaluación y la pantalla grande siempre muestran el de
las blancas.

Encima de las jugadas: la apertura, el código ECO y el nombre de la posición más avanzada de la partida que conoce la
tabla de aperturas con nombre (jugadas del libro y de los motores por igual, de modo que también se nombra una
transposición después del libro), con la última jugada del libro; y en cuanto las tablas Syzygy del torneo (las de su
adjudicación, si no las que se dan a los motores) conocen la posición mostrada, su veredicto: el bando que gana con la
DTZ (las medias jugadas hasta la próxima captura o movimiento de peón: las tablas Syzygy no tienen distancia al mate), o
el empate, con la regla de los 50 movimientos contada desde el contador de la partida salvo que la adjudicación la
ignore. Cada posición se consulta una vez, fuera de los hilos que juegan las partidas. En la lista, cada jugada de un
motor tiene su evaluación, su profundidad y su tiempo; al pasar el ratón se añaden el momento en que el motor se decidió
y la respuesta que esperaba (la segunda jugada de su PV: fastchess juega sin ponder). Las jugadas del libro dicen
*libro*, una línea marca el fin del libro, y la jugada en la que se piensa dice *piensa*.

El mosaico tiene un tablero por cada partida que el torneo ha jugado a la vez, no por partida que permita la
concurrencia: con menos partidas que eso, los tableros crecen. Un tablero cuya partida terminó conserva su posición
final hasta que la siguiente partida de su hueco empieza ahí: hacia el final de un torneo, los tableros se quedan en su
sitio, cada uno con el final de su última partida. Cuando los tableros necesitarían una barra de desplazamiento, el
mosaico le quita anchura a la partida en primer plano, hasta dejarle el 40 % de la página.

Bajo el tablero: el contador de las 50 jugadas (medias jugadas desde la última captura o jugada de peón, sobre 100),
la diferencia de material con las piezas que un bando tiene de más, y las piezas que quedan, marcadas *TB* cuando la
adjudicación por tablas puede terminar la partida; *Detalles bajo los tableros* los añade al mosaico. Debajo, los
botones para recorrer las jugadas (consulte [Los tableros y sus botones](#los-tableros-y-sus-botones)): la partida en
primer plano, o un tablero separado, puede retroceder mientras la partida continúa (también con ← → Inicio Fin, un
clic en una jugada de la lista o en la curva), con la posición anterior mostrada y su jugada marcada en la lista y en
la curva; *Volver a la jugada actual* (o Fin, o un clic en la última jugada) hace que vuelva a seguir la partida, como
hace en cada partida nueva.

*Flechas* (activado por defecto) dibuja la jugada en la que piensa el bando al que le toca mover en el color de su
motor y la respuesta que espera, más clara, en el color del rival, en el tablero en primer plano y en los separados
(no en el mosaico), cuando muestra la jugada actual. En un gauntlet, *Motor probado abajo* (activado por defecto)
muestra cada partida nueva desde el lado del motor probado; girar el tablero (F, o su botón) sigue dándole la vuelta
hasta la siguiente partida. *Separar* abre un tablero en su propia ventana. Un clic derecho en un tablero termina su
partida con un resultado (consulte [Modificar un torneo en curso](#modificar-un-torneo-en-curso)). *Pantalla grande*
muestra la partida seguida llenando la ventana (consulte [Pantalla grande](#pantalla-grande)).

### Pantalla grande
<!-- en: big-screen 14c8f0d6 -->

Para una televisión, un club o un stream, *Pantalla grande* (en la pestaña *Directo*, en un tablero separado o en la
paleta de comandos) muestra una partida llenando la ventana, en claro sobre negro: los nombres de los jugadores y los
relojes en letra grande (el bando al que le toca mover y su reloj en marcha en amarillo, un reloj por debajo de diez
segundos en rojo), la barra de evaluación, la evaluación, la profundidad y la velocidad de la búsqueda, la última
jugada enmarcada en el tablero y escrita en grande, la apertura, las líneas de los motores (*Líneas*, activado por
defecto: la del bando que juega mientras busca, en amarillo, la del otro desde su última jugada, dos renglones cada una
como mucho), el veredicto de las tablas de finales cuando conocen la posición, y las jugadas en letra grande, con la
última marcada; el
resultado sobre el tablero una vez terminada la partida. Su texto sigue el tamaño de la ventana y tiene un tamaño
propio (*A-* / *A+*, o las teclas + y -). Muestra la partida seguida, o va pasando de una partida en curso a otra cada
N segundos (*Cada partida por turnos*), o sigue *La más interesante*: la más cercana a la igualdad, la más larga de
las que están igual de cerca, conservada mientras siga siéndolo. Los controles aparecen durante tres segundos cuando
se mueve el ratón (el puntero se oculta con ellos); ← y → cambian de partida, F11 pone la ventana a pantalla
completa, Esc sale. Un tablero separado llevado a otra pantalla (la televisión) la muestra en su propia ventana, y F11
pone esa ventana a pantalla completa mientras la ventana principal sigue funcionando; acoplado en la ventana
principal, la muestra la ventana principal.

### Partidas
<!-- en: games ba4a9604 -->

Las partidas terminadas con su apertura (código ECO y nombre), y un tablero de reproducción: los botones de debajo, ←
→ Inicio Fin y F, o un clic en una jugada o en el gráfico; los mismos detalles debajo y el mismo gráfico de la partida
que en *Directo* (consulte [El gráfico de la partida](#el-gráfico-de-la-partida)), a partir de los campos con los que
se escribió el PGN: una pestaña cuyo campo no escribió el torneo está en el menú `⋯` del gráfico, atenuada, y lo
indica con un botón hacia las opciones PGN de la configuración.

**Filtros**: por resultado (victorias, tablas, derrotas, pérdidas por tiempo, cuelgues y jugadas ilegales,
adjudicaciones, PV erróneas, y las partidas de una apertura marcada como desequilibrada cuando la configuración las
busca); por lo que dicen las evaluaciones (los motores discrepan en N peones durante 3 jugadas seguidas de cada uno,
la evaluación de un motor cambia en N peones de una de sus jugadas a la siguiente, el perdedor creía estar N peones
mejor; la partida se abre en ese momento); y por apertura (un código ECO o su comienzo, un rango como `B20-B99`, o
palabras del nombre).

**Exportación** de una, de todas o de las partidas filtradas: *Exportar todo* propone `<name>.pgn` junto a la carpeta
del torneo; los propios archivos PGN del torneo se rechazan como destino. *Exportar para una lista de rating…*
escribe las partidas tal como las envían los testers de las listas de rating (p. ej. CCRL):
`[Tester YYYY-MM-DD] Event (hash NMB) (book X) (egtb N-man).pgn`, también en zip si se pide; los jugadores nombrados
como los escriben las listas, `<engine> 64-bit 4CPU` (editable para cada participante), las rondas renumeradas, las
etiquetas `Event` y `Site` rellenadas, sin las partidas anuladas ni los duplicados, y tampoco las perdidas por un
cuelgue o un bloqueo salvo que se desmarque; el `PlyCount` de una partida perdida por una jugada ilegal solo cuenta
las jugadas escritas. El tester y el lugar se recuerdan.

*Registro del motor* abre el registro de una partida que lo tiene (consulte [Archivos](#archivos)). Un clic derecho
en una partida la vuelve a jugar, la anula o fija su resultado (consulte [Modificar un torneo en
curso](#modificar-un-torneo-en-curso)).

### La pestaña Aperturas
<!-- en: the-openings-tab c51dd29a -->

Resultados por posición inicial: sus pares de partidas, la puntuación de las blancas, las tablas, y cuántos pares
ganaron dos veces las blancas, dos veces las negras (la apertura favorece a un color) o dos veces un mismo motor
(distingue a los motores), con la duración media. Se ordenan por cualquier columna y se filtran por las
desequilibradas, las de tablas o las decisivas, o por las *Marcadas como desequilibradas durante las partidas*
(consulte [Aperturas](#aperturas) en la configuración: marcadas con `!`, su número junto al recuento, con las
aperturas sustituidas). *Exportar como EPD…* escribe las posiciones mostradas, para conservarlas o para limpiar un
libro, y *Sin las desequilibradas* (activado por defecto, visible en cuanto se marca una apertura) deja fuera las
marcadas. Un clic muestra la posición y sus partidas. En un match cuyos *Colores* están fijados, cada partida tiene su
propia apertura: se cuentan las partidas, y las columnas y filtros sobre los pares no se muestran.

### Paneles y disposiciones
<!-- en: panels-and-layouts 9ed9b915 -->

Cada pestaña es un panel. Arrastre uno por su pestaña para acoplarlo a un lado de otro panel o como pestaña junto a
él, o suéltelo en otro sitio para que flote (también en una segunda pantalla en Windows y Linux/X11, no en Wayland ni
con el renderizado por software). La partida seguida en *Directo* se separa en los paneles *Tablero*, *Jugadores*,
*Búsquedas*, *Jugadas* y *Gráfico*; las partes que no tienen un panel abierto se quedan junto al mosaico en
*Directo*, y los tableros separados se acoplan como los demás paneles. Cierre un panel con la x de su pestaña;
recupérelo desde *Disposición* > *Paneles*, o con *Mostrar: …* en la paleta de comandos, y vuelve acoplado.

*Disposición* también ofrece disposiciones predefinidas (*Pestañas*, como por defecto; *Seguir una partida*: el
tablero a la izquierda, los jugadores, las búsquedas y el gráfico a la derecha, la clasificación debajo; *Torneo
grande*: el mosaico junto a la clasificación; *Retransmisión*: un tablero grande con los jugadores, las búsquedas y la
clasificación), *Guardar la disposición como…* (las suyas, con nombre, guardadas en `layouts.json` en el perfil),
*Eliminar* y *Disposición por defecto*. Un panel sacado del espacio de trabajo sigue en pantalla en las demás
páginas; la disposición se conserva entre sesiones.

### Uso del procesador
<!-- en: processor-use e5234cbe -->

Mientras se juegan partidas, el tiempo de procesador de los procesos de cada motor (incluido el motor que hay detrás
de un adaptador WinBoard) se mide en cada `go` y en cada jugada. La Vista general muestra, para cada motor, los
núcleos que mantiene ocupados mientras piensa y la parte de un núcleo que usa mientras piensa su rival, y avisa
cuando un motor usa claramente más núcleos que sus `Threads`, o piensa durante el tiempo de su rival (un ponder que
no se le pidió, un hilo en segundo plano): lo que hace una partida injusta para el rival y para las demás partidas en
curso. Necesita 20 s de cada cosa para saberlo, y cuenta todas las partidas jugadas, en la ventana o sin interfaz
gráfica (`--run`): lo que usaron los motores de cada partida se escribe en `processor.tsv` en la carpeta del torneo,
así que una reanudación lo conserva. Solo avisa; nunca decide una partida.

### Pausar, detener y reanudar
<!-- en: pause-stop-and-resume 83170038 -->

**Pausa** no inicia ningún par de partidas nuevo. Las partidas en curso se juegan hasta el final, y también la
segunda partida de un par cuya primera partida ha empezado, así que una pausa nunca desperdicia un resultado.
**Reanudar** continúa. **Detener** termina primero las partidas en curso, o detiene ahora (las partidas
interrumpidas no se cuentan y se volverán a jugar). Mientras terminan las partidas en curso no empieza ninguna otra, ni
siquiera la segunda partida de un par (se juega al reanudar el torneo), y **Reanudar** anula la detención.

Un torneo detenido por un motor dice cuál en su cabecera y en la página Torneos, bajo *Requiere atención*:
*Interrumpido: Alpha no pudo arrancar: …* (tras su último intento), o *Alpha se colgó o dejó de responder (partida 12)*
(sin *Reiniciar un motor que se cuelga*), con *Abrir el motor* y *Abrir el registro*.

**Cada torneo se reanuda exactamente donde se detuvo**, tras una detención, una ventana cerrada, un fallo o un corte de
luz: no se pierde ninguna partida ni se juega ninguna dos veces, y un par de partidas a medio jugar se completa con la
misma apertura y los mismos colores. *Reanudar* en la página Torneos lo continúa, con las estadísticas de las partidas
ya jugadas: resultados, y la profundidad, el tiempo por jugada y los NPS de los motores leídos de los comentarios de las
jugadas (los NPS solo cuando el PGN los registra, *nps* en *PGN y otros*). Cuando el programa terminó mientras se jugaba
un torneo (un fallo, un corte de luz, un reinicio, o salir mientras se jugaba), el siguiente inicio lo reanuda por sí
solo, y la cola continúa después: *Reanudar al iniciar el torneo que estaba en curso*, en **Ajustes**, activado por
defecto. Un torneo en pausa o detenido lo espera, y `--autostart` inicia en su lugar la configuración guardada. Un
participante cuyo programa se recompiló o desapareció desde que se incorporó se nombra en la cabecera del torneo
reanudado, con *Continuar* y *Pausa*: sus siguientes partidas las juega el programa tal como es ahora, con las opciones
que le dio el torneo.

### Varios torneos a la vez
<!-- en: several-tournaments-at-once f99b6220 -->

Varios torneos pueden jugarse en paralelo: un gauntlet junto a un SPRT, dos gauntlets a la vez. *Iniciar* en la
página *Nuevo torneo* inicia otro mientras se juegan otros; *Reanudar* reanuda uno junto a ellos. Cada torneo se
juega en un proceso propio (`rookstudio --run <folder>` dirigido por la ventana), así que un fallo solo tumba ese
torneo, y la ventana, sus comprobaciones de motores, sus pruebas rápidas y sus suites de tests ya no esperan a que
termine un torneo.

El espacio de trabajo tiene **una pestaña por cada torneo abierto**, encima de su cabecera: un punto mientras se juega
(un signo de pausa mientras está en pausa), su estado bajo el cursor, una cruz para cerrar uno que no se está jugando.
Los paneles muestran la pestaña elegida; la paleta de comandos lista las demás (*Mostrar: …*, *Pausa*, *Reanudar*). Un
torneo terminado abierto desde la lista ocupa la pestaña de uno que solo se estaba consultando. La página Torneos tiene
una tarjeta por cada torneo en juego, con su progreso, su líder, *Abrir* y *Pausa*, y debajo su **peso**, los núcleos
que usan sus partidas de los que puede usar, y lo que espera su siguiente partida; la barra *Núcleos* de arriba muestra
la parte de cada torneo (y la de la página Tablero), y cuántos núcleos comparten los torneos. El *Registro* muestra las
líneas de un torneo, las de la ventana, o todas (cada línea de un torneo lleva su nombre); las líneas de un torneo
también se guardan en `rookstudio.log` en su carpeta.

**Compartir la máquina**: los torneos en juego comparten un presupuesto de núcleos, fijado en **Ajustes** (*Núcleos
para los torneos*: los núcleos físicos menos uno por defecto). Cada uno recibe primero lo de una partida mientras el
presupuesto lo permita, empezando por el de mayor peso; el resto se reparte según el peso (un torneo de peso 2 recibe
el doble de núcleos que uno de peso 1), ninguno por encima de su propia concurrencia, y lo que uno no puede tomar va a
los demás. Una partida cuenta como los `Threads` de aquel de sus dos motores que tenga más: uno piensa mientras el
otro espera. Un torneo en pausa conserva solo lo que necesitan sus partidas en curso y las segundas partidas de sus
pares. Una parte menor nunca interrumpe una partida: el torneo juega menos partidas a partir de la siguiente. Un
torneo solo juega tantas partidas como indica su concurrencia.

**Memoria**: una partida solo empieza cuando el `Hash` de sus dos motores, y lo que ocupa además cada proceso de motor
(64 MB, y 8 MB por hilo), caben en lo que las partidas en juego dejan del presupuesto de memoria (*Memoria para los
motores* en **Ajustes**, el 75 % de la memoria instalada por defecto), compartido entre los torneos. El resumen de la
configuración dice cuántas partidas permite jugar a la vez el presupuesto, y la tarjeta *Fiabilidad* de la página
Torneos, cuándo hay partidas esperando memoria.

**Núcleos fuera de los torneos**: la misma elección que los *Núcleos* de un torneo, en **Ajustes**, para los motores
iniciados fuera de un torneo: los de las páginas Tablero, Entrenamiento y Jugar (análisis, partidas, entrenamiento), el
bot de Lichess, la consola de motores y las suites. Cada motor la toma al iniciarse; un motor ya en marcha conserva sus
núcleos.

**GPU**: un motor marcado con *Usa una GPU* en su ficha (un motor de red neuronal como Lc0) cuenta frente a las *GPU*
de **Ajustes**: no juegan a la vez más motores así que GPU hay, en un torneo y entre torneos, mientras las demás
partidas se juegan a su lado. El resumen de la configuración dice cuántas partidas con un motor de GPU permite eso, y
avisa cuando no se cuenta ninguna GPU, o cuando una partida entre dos motores de GPU necesita más GPU de las que tiene
la máquina (entonces se juega sola).

**Mantenerlos en marcha**: cerrar la ventana mientras se juegan torneos pregunta qué hacer. *Dejarlos en marcha y
salir* (la opción por defecto) deja cada uno jugándose en su proceso; la ventana los vuelve a mostrar, tal como estén,
en su siguiente inicio. *Detener y salir* los detiene, cada uno para reanudarse exactamente donde se detuvo. La prueba
rápida se detiene en ambos casos. Un torneo cuyo proceso ya no existe en el siguiente inicio (un reinicio, un fallo)
se reanuda como cualquier torneo interrumpido. La retransmisión de la pestaña *Retransmisión* funciona en la ventana,
para el torneo mostrado: para una retransmisión que continúe sin la ventana, inicie el torneo desde un terminal con
las opciones de retransmisión (consulte [Modo sin interfaz gráfica](#modo-sin-interfaz-gráfica)).

### Un motor que no arranca
<!-- en: an-engine-that-cannot-start 26c20dee -->

Una noche desatendida no se detiene por un motor. Un motor que no arranca (un programa movido o recompilado, un archivo
de red que falta, una unidad desaparecida) se vuelve a intentar tres veces, con 10 s de intervalo; luego sus partidas se
apartan y las demás partidas continúan. Se vuelve a intentar cada 5 minutos, una partida cada vez, y sus partidas
vuelven en cuanto arranca. La cabecera del torneo y la página Torneos (bajo *Requiere atención*) dicen qué motor, el
error, y ofrecen:

- **Reintentar**: de inmediato, en lugar de en el siguiente intento (después de arreglar el programa, por ejemplo).
- **Retirar…** y **Reemplazar…** (todos contra todos, gauntlets y encuentros por equipos): el panel de cambios de la
  pestaña Calendario, preparado para ese motor, con el impacto mostrado antes de que nada cambie.
- **Registro del motor**: `logs/start-<engine>.log` en la carpeta del torneo, lo que se envió a los motores en su
  último intento y lo que respondieron, incluida su salida de error (a menudo el motivo: una biblioteca o un archivo
  de red no encontrados).

El registro y la notificación del escritorio indican cuándo se aparta un motor. El torneo solo se detiene cuando no
queda nada por jugar sin los motores apartados, tras un último intento de cada uno; su estado y la notificación del
final lo indican (*Detenido: no queda ninguna partida por jugar sin …*), y la cola continúa con el siguiente torneo.
*Reanudar* vuelve a intentarlo con todos los motores. Una pausa retiene los intentos. *Detener el torneo cuando un
motor no arranca*, en *PGN y otros* de la configuración, lo detiene en cambio de inmediato, una vez agotados los
intentos.

### Modificar un torneo en curso
<!-- en: changing-a-running-tournament aebe63e2 -->

El panel **Modificar el torneo** de la pestaña *Calendario* funciona sin detener nada: las partidas en curso
continúan y no se pierde ninguna partida jugada. Cada cambio muestra su impacto antes de aplicarse.

- **Añadir un motor**: juega los ciclos ya empezados (*Recuperar los ciclos ya empezados*) o se incorpora a partir
  del siguiente ciclo.
- **Retirar un motor**: sus partidas restantes se descartan; sus partidas jugadas hasta ahora cuentan o no.
- **Sustituir un motor**: sus partidas dejan de contar y las vuelve a jugar el nuevo motor.
- **Número de ciclos**: más o menos.
- **Volver a jugar partidas**: todas las partidas de un motor, o las pérdidas por tiempo y los cuelgues.
- Clic derecho en una partida (aquí, o en la pestaña *Partidas*): volver a jugarla, anularla (sin volver a jugarla)
  o fijar su resultado.

Un motor añadido o que entra como sustituto juega con los ajustes del torneo (su ritmo de juego, Hash y Threads,
mostrados bajo el motor), o con *Ajustes propios*: Hash, Threads, parte del tiempo (o nodos, profundidad), como los
ajustes propios de un participante en la página *Nuevo torneo*. Un torneo creado antes de la 0.6.6 no guardaba sus
ajustes: los de su primer motor ocupan su lugar, y podían ser los propios de ese motor.

En un encuentro por equipos, un motor añadido se une al equipo elegido y juega contra todos los motores del otro
equipo; tablero a tablero no se puede añadir un motor (su tablero no tendría rival): sustituya uno en su lugar. Un
sustituto ocupa el equipo y el tablero del motor al que sustituye; más ciclos emparejan a los motores que siguen
jugando (tablero a tablero, en los tableros del primer ciclo). Las partidas que jugó un motor retirado o sustituido
siguen contando para su equipo, salvo que se anulen.

**Fijar el resultado** decide una partida que el programa no supo decidir bien: un bloqueo que no detectó, un final
ganado en el que los motores dan vueltas, una partida que terminó por un motivo equivocado. Elija 1-0, ½-½ o 0-1 e
indique un motivo; los puntos que mueve se muestran antes de que *Fijar el resultado* lo aplique. La clasificación, la
tabla cruzada, los ratings y la lista de comprobación del envío cuentan el nuevo resultado (una adjudicación: una
pérdida por tiempo cambiada a tablas ya no cuenta como tal); la pestaña *Partidas* lo marca con un `*`, con su
descripción emergente indicando el motivo y cómo terminó la partida tal como se jugó, y *Volver al resultado jugado*
lo revierte. Una partida en juego se termina del mismo modo: clic derecho en su tablero en la pestaña *Directo*,
*Terminar con un resultado* (también en la paleta de comandos para la partida seguida). El motor al que le toca mover
se detiene, fastchess termina la partida de inmediato y esta cuenta con el resultado elegido; el motor vuelve a
arrancar para su siguiente partida. Necesita *Reiniciar un motor que se cuelga* (configuración, *PGN y otros*,
activado por defecto).

Las partidas anuladas y los resultados fijados a mano se quedan en los archivos PGN y en el diario tal como se
jugaron: a los archivos PGN solo se les añade contenido. Lo que lee las partidas los aplica: las partidas anuladas se
descartan, y un resultado fijado a mano aparece en todas las exportaciones (*Exportar la partida…*, *Exportar
todo…*, *Exportar para una lista de rating…*, la exportación de cara a cara de la página *Clasificaciones*, el
archivo de *Añadir también cada partida a*) con `[Termination "adjudicated by the operator"]` y el motivo en un
comentario antes del resultado. **Deshacer el último cambio** se ofrece hasta que empieza la siguiente partida:
todavía no se ha jugado nada con el cambio, así que puede revertirse exactamente (las partidas que ya estaban en curso
cuando se hizo se conservan). Un resultado fijado a mano puede deshacerse mientras sea el último cambio, se hayan
jugado partidas desde entonces o no (en una eliminatoria, cuyas rondas siguientes dependen de los resultados, hasta
que empieza la siguiente partida); la pestaña *Partidas* también ofrece *Deshacer* junto a la partida.

### Cola y relanzamiento
<!-- en: queue-and-relaunch 06904b6c -->

La **Cola** de la página Torneos contiene torneos que se juegan uno tras otro: cuando uno termina por sí solo, empieza
el siguiente (no tras una detención o un error, ni mientras *Pausar todo* retiene la cola). Con *Empezar cuando haya
núcleos libres*, el siguiente empieza junto a los que se están jugando en cuanto el presupuesto de núcleos supera lo que
estos pueden tomar, cada uno con su concurrencia. Se pueden reordenar o quitar, e iniciar ahora el primero cuando no hay
nada en marcha. La página Torneos indica cuándo termina el torneo en curso (*Termina hacia HH:MM (en …)*) y cuándo
termina toda la cola, cada torneo en cola con su duración y, mientras se conozcan las duraciones de los anteriores,
cuándo empieza; los torneos cuya duración no se puede conocer (un SPRT sin máximo, nodos o profundidad por jugada) se
cuentan aparte.

**Relanzar con…** en un match terminado (en su cabecera, o bajo *Últimos terminados* en la página Torneos) lo vuelve a
jugar con otro motor A, normalmente la siguiente versión, contra el mismo motor B, con los demás ajustes del match (los
de la página *Nuevo torneo* para un match iniciado por una versión anterior, que no los guardaba).

**Clonar** (en la cabecera de un torneo, bajo *Últimos terminados* y en *Todos los torneos* de la página Torneos) abre
la página *Nuevo torneo* rellenada con la configuración de ese torneo, sea cual sea su formato: los participantes con
sus propios ajustes, el ritmo de juego, las aperturas, la adjudicación y lo demás, cada valor tal como se jugó. Sus
perfiles aparecen con su nombre, y un perfil modificado desde entonces se marca como cambiado para este torneo. Cambie
lo que deba ser distinto (otro ritmo de juego, la siguiente versión de un motor, otro libro) y luego **Iniciar** o
*Añadir a la cola*. Un torneo que aún se juega también se puede clonar; uno iniciado por una versión anterior, que no
guardaba su configuración, no.

### Comprobar los finales con las tablas
<!-- en: checking-the-endgames-against-the-tables fb5b1e89 -->

El menú de un torneo terminado, con un clic derecho en su cabecera o en su fila de la página Torneos (o **Ctrl+K**),
tiene *Comprobar los finales con las tablas*: las partidas que llegaron a siete piezas o menos, cada resultado comparado
con lo que dicen las tablas de finales. La respuesta llega en una tarjeta bajo la cabecera del torneo, «12 partidas
llegaron a siete piezas o menos: 3 victorias desperdiciadas (Alpha: 2, Bravo: 1), 1 posición perdida aguantada, 2
empates adjudicados en una posición ganada», con una fila por cada hallazgo, y *Abrir* muestra su partida en la pestaña
*Partidas* en la jugada de la que se trata:

- **una victoria desperdiciada**: una jugada de un motor tras la cual las tablas ya no le dan la victoria (tablas, o la
  victoria del otro bando); **un empate desperdiciado**: una jugada de un motor tras la cual dan la victoria al otro
  bando;
- **una posición perdida aguantada**: una partida que termina en tablas por las reglas (una triple repetición, la regla
  de las cincuenta jugadas) mientras las tablas todavía dan la victoria a un bando al final;
- **un empate adjudicado en una posición ganada**, por la regla de tablas del torneo o su límite de jugadas, y **una
  victoria adjudicada contra las tablas**, por su regla de abandono. La propia adjudicación por las tablas coincide con
  ellas; una partida perdida por tiempo, por una jugada ilegal o por un cuelgue se juzga solo por sus jugadas.

Se consultan unas pocas posiciones por partida: la primera que las tablas pueden juzgar y la última, y, cuando sus
veredictos difieren, una bisección entre ellas hasta la jugada que lo cambió (unas diez posiciones para un final largo).
Primero sus tablas en el disco (consulte [Tablas para los finales](#tablas-para-los-finales)), luego las respuestas que
dio antes Lichess, guardadas en su perfil, y luego las tablas de 7 piezas de Lichess para el resto, una vez autorizadas:
para esta comprobación, siempre, o ahora no (el FEN de cada posición va a tablebase.lichess.ovh, sin cuenta), una
petición cada vez, y cada respuesta se guarda para siempre. Sin ellas, las partidas que las tablas de su disco no pueden
juzgar se cuentan como sin juzgar. Nada de la página del torneo cambia antes del clic.

## Clasificaciones
<!-- en: ratings 3e4be48f -->

La página **Clasificaciones** calcula ratings de máxima verosimilitud (el modelo logístico, las tablas como medio
punto, como hace Ordo por defecto) sobre todas las partidas de todos los torneos del perfil, y de los archivos PGN
importados. Los motores se identifican por su nombre. Las partidas contadas pueden acotarse en la parte superior de la
página, para todas las pestañas:

- un ritmo de juego, un grupo de la biblioteca de motores (las partidas entre sus motores), los últimos 30 o 365 días;
- *Partidas importadas*: las partidas de los archivos PGN listados en *Archivos PGN…* (la descarga de una lista de
  rating, las partidas de otro programa), leídas de sus cabeceras; sus motores se reconocen por los nombres que les
  da el PGN, y un nombre que es el de un motor de la biblioteca, sin contar mayúsculas ni espacios («stockfish  17»
  por «Stockfish 17»), es ese motor: sus partidas cuentan como las del motor y su Elo de referencia puede anclarlas.
  No se aplica por sí sola ninguna coincidencia más laxa: «Stockfish 17 64-bit» sigue siendo un motor aparte hasta que
  diga qué motor es en *Jugadores PGN…* (junto al recuento de motores de la biblioteca, o en *Archivos PGN…*). Esa
  ventana lista por su nombre los jugadores que no son ningún motor de la biblioteca, con una búsqueda: para cada uno,
  *Un motor aparte* (la opción por defecto) o un motor de la biblioteca. Un nombre que comparten dos motores de la
  biblioteca, sin contar mayúsculas, se muestra en el color de aviso para que elija; un motor probable (su nombre es
  el comienzo del del jugador) se sugiere como *¿Quizá …?*, y nunca se aplica. La ventana se abre por sí sola tras
  añadir un archivo PGN cuando hay algo que decidir. Las elecciones, incluida la de un motor aparte, se guardan con el
  motor (siguen a un cambio de nombre) y se aplican a todos los archivos PGN y a las listas de rating importadas para
  el Elo de referencia; las partidas se vuelven a leer con ellas al cerrar la ventana. La lista de rating dice cuántos
  motores de la biblioteca contienen los archivos PGN, y su descripción emergente, cuáles;
- *Ancla*: la media en 0, o un motor con un rating fijo (por defecto el primer motor con un Elo de referencia).

### Lista de rating
<!-- en: rating-list c726b55e -->

La lista, con un número mínimo de partidas. Además del Elo, el ± y las partidas, cada motor muestra su puntuación, sus
victorias (+), tablas (=) y derrotas (−), su proporción de tablas, *Rivales*: el rating medio de los rivales a los
que se enfrentó, partida a partida, *LOS*: la probabilidad de que sea más fuerte que el siguiente motor de la lista,
a partir de los dos ratings y de la covarianza de sus errores (aproximada por encima de 1000 motores, como dice su
descripción emergente), y *Diferencia*: sus puntos de Elo por encima del siguiente motor. Un clic en la cabecera de
una columna ordena por ella (# mantiene el puesto por rating); un clic derecho muestra u oculta columnas
(*Diferencia* está oculta al principio). Un clic en un motor abre su ficha.

*Copiar* como texto o BBCode, con *Con cabecera* para poner encima de la lista la cabecera descrita a continuación.
*Exportar…*: CSV con todas las columnas; una página HTML (clara u oscura) y Markdown (una tabla que GitHub y los
foros muestran como tal), ambas con una cabecera al principio que dice cómo se hizo la lista: los torneos y archivos
PGN contados, las partidas con las victorias de las blancas y de las negras, las tablas y la puntuación de las
blancas, el ancla, los filtros, el número mínimo de partidas, la fecha y la versión; y *Partidas para Ordo…*: las
partidas contadas como un PGN de cabeceras, que Ordo y BayesElo leen (`ordo -p ratings.pgn -o ratings.txt`).

### Ficha del motor
<!-- en: engine-card 80442e81 -->

La ficha de un motor: su rating, sus resultados en conjunto y por ritmo de juego, sus pérdidas por tiempo, cuelgues y
jugadas ilegales (cada partida se abre en su torneo), sus torneos (cada uno se abre), su profundidad media, su tiempo
por jugada y sus NPS leídos de los comentarios de las jugadas, y su rating tras cada torneo. La página *Motores* lleva
a ella con *Sus resultados…*.

### Cara a cara
<!-- en: head-to-head 1021ba2f -->

Dos motores enfrentados: la puntuación, el Elo y el LOS, los recuentos pentanomiales de los pares de los que jugaron
ambas partidas, por ritmo de juego y por torneo, sus partidas (cada una se abre en su torneo) y *Exportar las
partidas…*.

### Progreso
<!-- en: progress e2ea28fc -->

El rating de los motores marcados tras cada torneo que jugaron, en un eje de tiempo: las versiones de un motor una
junto a otra.

## Retransmisión
<!-- en: broadcast c2f489e7 -->

La pestaña *Retransmisión* de un torneo en curso lo publica mientras se juega; la instantánea se actualiza dos veces
por segundo. *Partida mostrada* elige la partida enviada a TLCS y a la página web: automática, o la elegida en la
pestaña *Directo*.

### Archivos en directo
<!-- en: live-files 09341896 -->

Escritos de forma atómica en una carpeta de su elección, para publicarlos en cualquier sitio (FTP, rsync, un sitio
web): `live.pgn` (las partidas en curso), `standings.html` (clasificación y tabla cruzada), `tournament.json` (todo,
para scripts).

### Servidor TLCS
<!-- en: tlcs-server 712f28cb -->

Puerto UDP, 16001 por defecto: el protocolo de Tom's Live Chess Server, para que TLCV y otros visores TLCS puedan
seguir el torneo (tablero, relojes, PV, tabla cruzada y las partidas jugadas). Está comprobado con node-tlcv. *Un
puerto por partida* pone cada partida simultánea en su propio puerto: la partida #1 de la pestaña *Directo* en el
puerto UDP, la #2 en el siguiente, y así sucesivamente. Cada puerto se abre cuando empieza su partida, con sus propios
límites de clientes y de inicios de sesión, y recibe la tabla cruzada tras cada partida; *Partida mostrada* entonces
no se aplica.

### Página web
<!-- en: web-page bc743ffc -->

Puerto TCP: una página servida por el propio RookStudio, para cualquier navegador de la red, de solo lectura y
actualizada cada segundo. La partida seguida (la primera en curso, o aquella en la que se hizo clic) está en el
centro: el tablero con la última jugada, un rey en jaque, las coordenadas y las flechas; el reloj de cada jugador en
letra grande; la evaluación de cada motor en letra grande con quién está pensando, su búsqueda en forma de recuadros
(profundidad/profundidad selectiva, nodos, velocidad, tiempo, accesos a tablas de finales, hash) y su línea de juego;
y las jugadas, con las jugadas de libro en cursiva. Recorra las jugadas con las flechas bajo el tablero o con las
teclas ← → (▶ tras la última jugada vuelve a la partida tal como se juega), gire el tablero con ⇅ o F, y copie el PGN
de la partida o la FEN de la posición.

Junto a la partida, unas pestañas muestran la clasificación y la tabla cruzada, los gráficos de la partida seguida, la
búsqueda de cada motor de media por jugada con sus anomalías, las siguientes partidas del calendario (un suizo o una
eliminatoria empareja sus rondas posteriores sobre la marcha), las estadísticas y anomalías de las partidas jugadas, y
el evento. Todas las partidas en curso se muestran debajo, con una pequeña barra de evaluación junto a cada jugador.
*Moves* alterna las jugadas entre letras (Nf3) y figuras (♘f3), y el tema sigue al sistema o se fija en claro u
oscuro; el navegador recuerda estas elecciones. La página no carga nada de otros sitios y funciona en teléfonos.
*Download the games (PGN)* da el archivo PGN del torneo, hasta la última partida registrada. `state.json`, que lee la
página, lo contiene todo para scripts. Los logos de los motores (consulte [Apariencia](#apariencia)) aparecen junto a
sus nombres, como pequeñas imágenes PNG que el programa genera a partir de ellos y sirve él mismo; la página solo
obtiene los de los motores del torneo.

### lichess
<!-- en: lichess 920e12d1 -->

Una retransmisión de lichess, con el tablero, la barra de evaluación y el chat de lichess, para cualquiera en
internet. Necesita un token personal de API con el permiso `study:write` (*Crear un token en lichess…*), guardado
solo en `settings.json` en el perfil, y que se guarda al salir de su campo. Si no se indica ninguna ronda, se crea una
retransmisión con el nombre del torneo, no listada salvo que se marque *Listada entre las retransmisiones de lichess*;
su enlace se muestra una vez que está en directo. Si no, las partidas van a la ronda cuya URL o id se indica (una
retransmisión alimentada por envíos, no por una URL de origen). Las partidas en curso se envían cada 8 segundos con
sus relojes, y cada partida terminada una vez; una ronda contiene 64 partidas, tras lo cual se crea la siguiente ronda
de la misma retransmisión. Solo se envían las partidas terminadas después de activarla; `lichess.json` en la carpeta
del torneo recuerda adónde fueron, así que un torneo reanudado continúa la misma retransmisión. lichess solo conserva
los relojes de lo que se le envía (descarta los `[%eval]` y el texto de los comentarios de las jugadas): su barra de
evaluación es la suya propia, y las evaluaciones de los motores no aparecen allí.

La conexión usa Mbed TLS, integrado en el programa, y solo confía en los certificados raíz que firman lichess.org
(Google Trust Services) y en los de Let's Encrypt (además de los de GitHub, para los motores, y los de Amazon, que
firman los de Hugging Face, para los modelos de Maia-3 y los del asistente). Pasa por el proxy HTTP que indica
`HTTPS_PROXY` (o `ALL_PROXY`), como `http://proxy.example:3128` o `http://user:password@proxy.example:3128`, salvo para
los hosts de `NO_PROXY`; también en Windows el proxy viene de estas variables, no de la configuración del sistema. Los
proxies SOCKS no son compatibles.

### Su propia retransmisión de Lichess
<!-- en: your-own-lichess-broadcast 114edd02 -->

*Retransmitir en Lichess…*, en la cabecera de un torneo que se juega en esta máquina, abre una hoja: el nombre de la
retransmisión (al principio, el del torneo), no listada (para quienes tengan su enlace) salvo que se elija *Pública:
listada en Lichess*, y lo que se envía a Lichess: el nombre, el formato y el control de tiempo del torneo, y el PGN de
cada partida. *Crear la retransmisión* pide a su cuenta vinculada un permiso más la primera vez, crear estudios y
retransmisiones (para ello se abre la página de Lichess), o vincula la cuenta con él; el token pegado en la tarjeta
lichess de arriba sirve cuando no hay ninguna cuenta vinculada. Luego las partidas van a la retransmisión como se
describe arriba, y un aviso bajo la cabecera dice cuántas se enviaron y cuándo se envió la última, con *Abrir en
lichess.org* y *Detener*.

### Un encuentro por equipos en directo
<!-- en: a-team-match-on-the-air fd32027f -->

Un encuentro por equipos muestra el marcador de los equipos en todas partes: en la cabecera de la página web y encima
de su clasificación (con la puntuación % del equipo A, Elo ± y LOS), en `standings.html` (los equipos, y luego los
motores de cada equipo frente a los del otro), en `tournament.json` y `state.json` (`teams`, `team_elo`,
`team_elo_error`, `team_los`), y en la tabla cruzada de TLCS, como una línea bajo la tabla («Lynx 17½ - 18½ Otter ·
48.6 % · Elo -9.7 ± 31.2»). Sus partidas llevan las etiquetas `WhiteTeam` y `BlackTeam` en los archivos PGN, que las
exportaciones conservan.

### Publicar la página web en internet
<!-- en: putting-the-web-page-on-the-internet ec2bc274 -->

La página web puede seguirse desde cualquier sitio sin abrir un puerto en el router: marque *Publicar en internet* bajo
*Página web* en la pestaña *Retransmisión*. Mientras se juega un torneo, RookStudio abre un túnel SSH (libssh2,
integrado en el programa) hacia un servicio de túneles, que da a la página una dirección https pública; no hace falta
instalar nada.

- *localhost.run* (la opción por defecto): gratuito, sin cuenta. Sus direcciones cambian de vez en cuando, y su
  velocidad está limitada; la página y su estado se envían comprimidos, así que esto no importa mucho. RookStudio
  conoce su clave de host: se rechaza una conexión a cualquier otra cosa.
- *Otro servidor SSH*: su host, puerto y usuario, y el puerto que abre para la página (como lo pediría
  `ssh -R REMOTE_PORT:localhost:PORT user@host`; 0 le deja elegir). Solo se pueden usar servidores que dejen entrar al
  usuario sin clave ni contraseña (autenticación «none»), y deben ofrecer curve25519-sha256, una clave de host RSA de
  2048 a 4096 bits, y AES (GCM o CTR). La clave del servidor se acepta la primera vez y se guarda en el perfil
  (`known_hosts.json`); si cambia, el túnel se detiene y lo indica, y *Confiar en la nueva clave* es para cuando el
  propietario del servidor confirma que cambió.

La pestaña muestra el estado (conectando, en directo con el número de conexiones, reconectando, o un error) y, una vez
conocida, la dirección pública con *Copiar*, *Abrir* (para ver la página como la ven los espectadores) y un código QR
para un teléfono (haga clic en él para ampliarlo). El túnel se reconecta solo tras un fallo, esperando un poco más cada
vez, y muestra la nueva dirección si cambió. Se detiene con la página web o con el torneo.

Otros túneles también funcionan, iniciados por separado: con el de Cloudflare, por ejemplo, active la página web (aquí
en el puerto 8080) y ejecute `cloudflared tunnel --url http://localhost:8080`; muestra una dirección como
`https://some-words.trycloudflare.com`. ngrok, tailscale funnel o un proxy inverso como nginx, también bajo una ruta
propia (`location /live/ { proxy_pass http://localhost:8080/; }`), funcionan del mismo modo.

La página es de solo lectura: solo responde a peticiones GET de la página, de su estado y del archivo PGN, nunca de
un archivo que nombre una petición, y nada en ella cambia el torneo. Cada petición se responde por separado, 32 a la
vez como máximo, y debe llegar en un segundo y responderse en diez, así que un visitante lento o silencioso no retiene
a nadie más; detrás del túnel, la conexión de cada espectador cuenta como una de ellas: se retransmiten 40 a la vez,
otras tantas esperan su turno, y las siguientes se rechazan; a un espectador que envía más de lo que acepta la página
se le desconecta solo a él. Se ejecutan dos descargas del archivo PGN a la vez, y a la siguiente se le pide que vuelva
un momento después. El estado nunca se almacena en caché, tampoco en el túnel, así que los espectadores ven las
partidas a medida que avanzan; la página la guarda el navegador y se vuelve a comprobar en cada carga. Los
espectadores mostrados en la pestaña *Retransmisión* se cuentan a partir de las peticiones que hacen las páginas, así
que la cifra también es correcta detrás de un túnel.

Los espectadores ven el nombre del torneo, los nombres de los motores, sus ratings, búsquedas y anomalías, las
aperturas y el archivo PGN de las partidas jugadas. Las carpetas y los archivos de los motores siguen siendo
privados. Sin interfaz gráfica:

```
rookstudio --run FOLDER --tunnel                      # localhost.run, the address printed on the console
rookstudio --run FOLDER --web 8080 --tunnel ssh://user@host[:port][/remote_port]
```

### Dónde hablan los espectadores
<!-- en: where-the-viewers-talk e66bf5c5 -->

La página no tiene chat propio; señala dónde tiene lugar la conversación. Un *Enlace del chat* bajo *Página web* (una
invitación de Discord, un canal de Twitch, un hilo de foro; solo https, cualquier otra cosa se rechaza con un mensaje
bajo el campo) pone en la cabecera de la página un botón *Chat* que lo abre en una pestaña nueva. Mientras las
partidas se envían a lichess, la página también enlaza a la ronda de lichess, que tiene su propio chat.

Un *ID del servidor de Discord* añade una pestaña *Discord* junto a *Event*, con el propio widget de servidor de
Discord en el tema claro u oscuro de la página: el nombre del servidor, los miembros conectados, sus canales de voz y
un botón *Join*, no los mensajes. El propietario del servidor lo activa en Server Settings, Widget («Enable Server
Widget»), que también muestra el ID del servidor para copiarlo (de 17 a 20 dígitos); con el Developer Mode activado,
un clic derecho en el icono del servidor también da *Copy Server ID*. El widget se carga desde discord.com solo cuando
un espectador abre la pestaña, y Discord ve entonces la visita de ese espectador (su dirección, su navegador, su
sesión de Discord si la tiene); sin ID, la página no contacta con nadie más que con RookStudio. Los enlaces del
chat y de lichess no envían nada hasta que un espectador hace clic en ellos, y entonces sin referrer. Un archivo de
configuración ejecutado sin interfaz gráfica (`--run SETUP.json`) toma ambos de `web_chat_link` y `web_discord_id`.

## Modo sin interfaz gráfica
<!-- en: headless-mode a3cec26b -->

```
rookstudio --run TOURNAMENT_FOLDER     # resume a tournament
rookstudio --run SETUP.json            # create one from a setup or template file, with the profile's engines
```

No se abre ninguna ventana; la versión y luego el progreso se muestran en la consola, con los intentos de un motor que
no arranca, el motor apartado (con su registro del motor) o recuperado, como en la ventana, y la clasificación cada 20
partidas y al final (un encuentro por equipos: los marcadores de los equipos, y luego los motores de cada equipo frente
a los del otro), y el final de un torneo con la línea de las copias de la clasificación (partidas, tablas, ritmo de
juego, libro y evento). **Ctrl+C** se detiene tras las partidas en curso y el torneo puede reanudarse más tarde,
desde la línea de comandos o desde la interfaz gráfica. Códigos de salida: 0 terminado, 1 error durante el juego, 2
nada que ejecutar, 3 detenido antes del final (con Ctrl+C, o porque no queda nada por jugar sin un motor que no
arranca). El presupuesto de memoria y las GPU de los **Ajustes** del perfil también se le aplican.

`--detach` lo juega en cambio en segundo plano: el comando vuelve de inmediato, y el torneo continúa sin terminal; la
ventana lo muestra (se conecta a él) cuando se abre con el mismo perfil, y `--attach` se comunica con él:

```
rookstudio --run FOLDER --detach         # in the background, on a local socket
rookstudio --attach FOLDER               # its control channel on the standard input and output
```

La ventana maneja cada torneo de la misma manera: `--run FOLDER --control socket` (o `--control stdio`) lo juega sin
mostrar nada, intercambiando líneas JSON con la ventana: los eventos del torneo (su estado, cada línea del diario, las
partidas en curso jugada a jugada, cada partida registrada, su registro, su final) y los comandos de la ventana
(pausa, reanudar, detener, cambios, el final de una partida, su parte de la máquina con
`--allowance THREADS:MEMORY_MB:GPUS:ONE`). La primera línea en cada sentido es un saludo,
`{"hello": {"protocol": 1, ...}}`; un script a través de `--attach` recibe el saludo y los eventos del torneo, y puede
enviar comandos como `{"c": "pause"}`. Una sola ventana (o un solo script) a la vez se comunica con un torneo;
`--attach` lo suelta cuando su entrada estándar termina o su salida deja de leerse, así que un script debe mantener su
entrada abierta mientras lee las respuestas.

El torneo puede retransmitirse al mismo tiempo, como desde la pestaña *Retransmisión*:

```
rookstudio --run FOLDER --tlcs 16001             # a TLCS server on UDP port 16001
rookstudio --run FOLDER --tlcs 16001 --tlcs-lanes  # one port per game: 16001, 16002…
rookstudio --run FOLDER --web 8080               # the web page on http://<this machine>:8080/
rookstudio --run FOLDER --tunnel                # the web page on the internet (serves it too, --web's port or 8080)
rookstudio --run FOLDER --live-files [DIR]       # live.pgn, standings.html, tournament.json ("live" by default)
rookstudio --run FOLDER --lichess new            # a new lichess broadcast; or --lichess ROUND_URL|ROUND_ID
```

`--lichess` toma el token de la variable de entorno `FCG_LICHESS_TOKEN`, o el del perfil.

Las opciones se pueden combinar. Un archivo de configuración guardado con la retransmisión activada retransmite del
mismo modo sin ellas. Para espectadores fuera de la red local, abra los puertos en el router: TLCV y node-tlcv se
conectan al puerto TLCS. Para la página web, un túnel evita abrir un puerto (consulte [Publicar la página web en
internet](#publicar-la-página-web-en-internet)).

## Máquinas
<!-- en: machines 4d8fbfef -->

Otros ordenadores en los que jugar torneos: una máquina de pruebas, un servidor, un segundo PC. **Ajustes** >
*Máquinas* los lista. A una máquina se accede por SSH: no hay que abrir nada en ella salvo su servidor SSH, y el
programa no guarda nada secreto.

### Añadir una máquina
<!-- en: adding-a-machine 61cfa111 -->

*Añadir una máquina*, y luego, en su ficha:

- *Nombre*, *Host* (su nombre en la red, o su dirección), *Puerto* (22) y *Usuario*, la cuenta con la que se ejecutan
  sus torneos;
- *Iniciar sesión con*: el *Agente SSH* (ssh-agent en Linux y macOS, Pageant o el servicio *OpenSSH Authentication
  Agent* en Windows; añádale su clave con `ssh-add`), o un *Archivo de clave*, RSA o Ed25519 (`~/.ssh/id_ed25519`).
  La frase de contraseña de un archivo de clave se pide una vez por sesión: se queda en memoria y nunca se escribe en
  ningún sitio. La máquina debe conocer la clave: su mitad pública (`id_ed25519.pub`) va en `~/.ssh/authorized_keys`
  en la máquina (`ssh-copy-id user@host` la pone ahí), o, para un administrador de una máquina Windows, en
  `C:\ProgramData\ssh\administrators_authorized_keys`;
- *Carpeta allí*: la carpeta de RookStudio en la máquina, para el programa, sus torneos, libros y tablas de
  finales, relativa a la carpeta personal del usuario (`rookstudio` por defecto) o absoluta (`/srv/fcg`,
  `D:\fcg`);
- *Presupuesto*: los núcleos y la memoria que pueden usar a la vez los torneos de la máquina y los motores de los
  torneos de este ordenador que funcionan allí; 0 toma lo que encontró la prueba, todos los hilos menos uno y el 80 % de
  la memoria.

*Probar la conexión* inicia sesión y luego indica el sistema de la máquina, sus hilos, su memoria, el espacio libre
donde está su carpeta, y si RookStudio está instalado allí, y en qué versión. La primera conexión muestra la clave
de host de la máquina (su huella SHA256) y confía en ella a partir de entonces (`known_hosts.json` en el perfil, el
mismo que el del túnel de la retransmisión). Cuando la clave cambia más tarde, no se envía nada y la ficha lo indica,
con *Confiar en la nueva clave* para una máquina que se reinstaló. Cada fallo nombra la máquina y qué hacer: el host
al que no se puede llegar, una clave que la máquina rechaza (y adónde va su mitad pública), una frase de contraseña
incorrecta, ningún agente en ejecución.

*Instalar RookStudio* (*Actualizar RookStudio* una vez que está allí) copia el programa a la carpeta de la
máquina por SFTP, y luego comprueba que arranca allí (`rookstudio --version`). Copia este programa cuando la
máquina usa el mismo sistema (de Linux x86-64 a Linux x86-64); para otro, una máquina Windows desde Linux por
ejemplo, descargue la versión publicada para ese sistema y elija su programa en la ficha (*RookStudio para Windows
x86_64*). Una copia cortada por la red se reanuda donde se detuvo.

### Motores en una máquina
<!-- en: engines-on-a-machine 4b00e462 -->

*Motores en esta máquina*: los motores de la biblioteca que tiene la máquina, cada uno con su ruta allí
(`/opt/engines/stockfish`, `C:\Engines\sf.exe`). *Comprobar los motores* comprueba cada ruta: el programa está ahí,
se puede ejecutar y responde a `uci` (`xboard` para un motor WinBoard) en 10 segundos. La marca a su lado, y su
descripción emergente, dicen qué se encontró: el nombre del motor, o por qué no funciona (ausente, no ejecutable,
hecho para otro sistema, mudo).

Un motor que falta en la máquina se copia allí con *Copiar…* en su fila (o *Copiar \<motor\> a \<máquina\>* en la
paleta de comandos, o con el botón de un inicio rechazado porque un motor no tiene ruta allí). El panel que se abre
dice primero qué se envía: el programa, su tamaño y el sistema para el que está compilado, leído de sus primeros bytes
(un programa de Windows, uno de Linux o de macOS, universal o no, o un script). Un programa que la máquina no puede
ejecutar se rechaza antes de enviar nada, indicando qué compilación elegir: «Alpha es un programa de Windows; tc-box
usa Linux: elija la compilación Linux de Alpha». La arquitectura también cuenta (x86-64 o arm64); una compilación
x86-64 en un Mac arm64 solo funciona con Rosetta, y un formato que el programa no conoce se copia de todos modos: ambas
cosas se indican, no se rechazan. Un script solo va a una máquina Linux o macOS, y solo cuando el intérprete de su
primera línea (`python3`, `/bin/sh`) está allí. *Elegir la compilación \<sistema\> de \<motor\>…* toma otro archivo
de este ordenador, la compilación de Windows del motor por ejemplo, lo comprueba del mismo modo, y lo conserva para esa
máquina: las comparaciones y sustituciones posteriores lo usan, no el programa de la biblioteca.

*Con su carpeta* copia la carpeta entera del motor junto al programa (su carpeta de trabajo, o la carpeta del
programa), para un motor que necesita archivos a su lado: sus redes, un libro. El panel cuenta primero sus archivos y
su tamaño, y nombra las opciones del motor que apuntan dentro de ella (`EvalFile` de una red): en un torneo en la
máquina apuntan a la copia de allí, y la carpeta es la carpeta de trabajo del motor. Una carpeta de más de 2000
archivos no se ofrece (un programa en `/usr/bin` no debe copiarse con su carpeta), una carpeta `.git` se deja fuera,
y para una máquina Windows un nombre de archivo que Windows no admite (`:`, `*`, `?`, un punto final, `CON`,
`NUL`...) se nombra y detiene la copia antes de que empiece. Los archivos se copian tal cual, incluidos los finales de
línea.

*Copiar* envía los archivos por SFTP a `engines/<engine>/` en la carpeta de la máquina, en segundo plano con el
tiempo restante y *Cancelar*, y se reanuda donde se detuvo tras un corte; el SHA-256 de cada archivo se compara con el
de este ordenador tras la copia, y los archivos que ya están allí y son idénticos no se vuelven a enviar. En Windows
el programa conserva o recibe su `.exe`; en los demás sistemas se hace ejecutable (`chmod 755`). Luego la ruta del
motor en la máquina se fija en la copia y se comprueba como lo hace *Comprobar los motores*. En un Mac, un programa
copiado desde otro ordenador que no arranca puede necesitar una firma o salir de la cuarentena: el mensaje da los dos
comandos que hay que ejecutar allí (`codesign -s -` y `xattr -d com.apple.quarantine`); el programa no los ejecuta
por sí mismo.

La columna *Compilación* compara el motor de allí con el de este ordenador, por su SHA-256 (*Comprobar los motores* y
*Comparar* lo hacen, y el hash del programa de este ordenador se calcula una sola vez, hasta que cambie): *misma
compilación que este ordenador*, u *otra compilación allí*, con *Sustituir por el de este ordenador*. Sustituir copia
el programa de este ordenador a la carpeta del motor en la carpeta de la máquina y hace apuntar el motor allí: un
programa situado en otro lugar de la máquina (`/opt/engines/stockfish`) nunca se sobrescribe, se queda como estaba.

### Libros y tablas de finales en una máquina
<!-- en: books-and-tablebases-on-a-machine 8542f2e7 -->

*Comprobar lo que usa la configuración* compara el libro de aperturas y los libros propios de los participantes de la
configuración con la carpeta de libros de la máquina, por tamaño y SHA-256 (un libro con el mismo nombre pero otro
contenido no es el mismo libro), y los archivos Syzygy de la configuración de 6 piezas como máximo con la carpeta de
tablas de finales de la máquina, por nombre y tamaño. *Enviar los archivos que faltan* copia lo que falta o es
distinto, en segundo plano, con el tiempo restante; cada libro se comprueba por su hash una vez copiado, cada tabla
por su tamaño, y una copia interrumpida se reanuda. Las tablas de 7 piezas no se ofrecen: ocupan terabytes. Un torneo
no empieza en una máquina sin su libro; las tablas de finales que faltan son un aviso (la adjudicación y los motores
se las arreglan sin ellas).

### Un torneo en una máquina
<!-- en: a-tournament-on-a-machine 9c52bc25 -->

En la configuración, *Jugar en* (en *Concurrencia*) elige dónde se juega el torneo: *Este ordenador*, o una máquina.
*Iniciar* lo prepara entonces allí: RookStudio debe estar instalado allí en esta versión (si no, *Actualizar
RookStudio*), cada motor debe tener su ruta en la máquina (si no, el inicio ofrece *Copiar \<motor\> a
\<máquina\>…*), y los libros de la configuración deben estar en su carpeta de libros (si no, el inicio dice cuál
falta, y *Enviar los archivos que faltan* lo pone allí); las tablas de finales que faltan solo son un aviso. El torneo
recibe su carpeta en `tournaments/` de la carpeta de la máquina, con los motores, libros y tablas de finales en sus
rutas de allí, y su proceso se inicia allí fuera de la sesión SSH (`rookstudio --run <folder> --detach`): se juega
pase lo que pase con la ventana o la red. La ventana lo sigue como un torneo de este ordenador: Directo, Partidas, la
clasificación, la pausa, la detención y los cambios, a través del canal de control de su proceso
(`rookstudio --attach <folder>` por SSH).

Su tarjeta en la página Torneos dice *En \<máquina\>*, y *Conectando con \<máquina\>…* mientras la conexión está
cortada: la ventana se vuelve a conectar sola, un poco más tarde tras cada fallo, y retoma los eventos donde se detuvo
su copia. El diario y los archivos PGN se copian de vuelta a la carpeta del torneo de aquí a medida que crecen, cada
pocos segundos, para que Clasificaciones, las exportaciones y la lista de comprobación del envío los lean; la carpeta de
la máquina sigue siendo la referencia (`machine.json`, aquí, dice qué máquina y qué carpeta). Cerrar la ventana lo deja
jugándose allí; el siguiente inicio lo vuelve a mostrar. *Reanudar* un torneo interrumpido de una máquina lo reanuda
allí. El presupuesto de la máquina (sus núcleos y su memoria) lo comparten sus propios torneos, aparte de los de este
ordenador. Un torneo se juega en una sola máquina: sus partidas no se reparten entre varias.

Una máquina necesita un servidor OpenSSH (Linux, macOS, BSD; Windows 10 1809 y posteriores), con una clave de host RSA o
Ed25519 y SFTP, ambos presentes por defecto. Los comandos pasan por `sh` sea cual sea el shell del usuario (fish o csh
no son un problema), y por cmd en Windows, el shell por defecto de su servidor OpenSSH.

### Motores jugados desde este ordenador
<!-- en: engines-played-from-this-computer 6334eb13 -->

Un motor de la biblioteca puede ejecutarse en una máquina mientras el torneo se juega aquí: un motor de GPU en la
máquina con GPU, un motor compilado para otro sistema, una máquina reservada para un motor. En su ficha, *Se ejecuta en*
elige *Este ordenador* o una máquina; *Programa allí* y *Carpeta de trabajo allí* son entonces rutas en la máquina
(vacía: la carpeta del programa allí), y los botones *…*, incluidos los de las opciones que nombran un archivo, exploran
los archivos de la máquina. En cuanto hay máquinas, *Añadir…* ofrece *Un programa en \<máquina\>…*, *Importar…* ofrece
*Todos los motores de una carpeta en \<máquina\>…*, y el *Añadir un motor…* de la máquina ofrece *Un programa de allí…*.
El motor se lee, se comprueba y se juega en la consola, la prueba rápida y los torneos como un motor de este ordenador.
Su ruta es también la de la lista de motores de la máquina, y el SHA-256 de su programa allí indica cuándo se recompiló
(Δ, se vuelve a leer).

La máquina debe haberse probado una vez (*Probar la conexión*), para que se conozca su clave de host: un motor nunca se
conecta a una máquina cuya clave no se haya mostrado y aceptado. La frase de contraseña de la clave, si la tiene, se
pide una vez por sesión, antes de la primera lectura o del inicio, y se queda en memoria: el proceso del torneo la
recibe de la ventana y la conserva, para que el torneo siga jugándose después de cerrar la ventana. `--run` en un
terminal no la pide: usa allí el agente SSH.

Cada motor se inicia a través de un intermediario, `rookstudio --remote-engine <key>`, que atiende el proceso que lo
hace jugar: una conexión SSH a la máquina para diez motores como máximo (el `MaxSessions` de un servidor OpenSSH), y
cada motor se inicia desde su carpeta allí. Un motor cuyo intermediario desaparece también se detiene allí, por su
identificador de proceso, cuando no se detiene por sí solo (en Windows, junto con el cmd que lo inició, cuyo
identificador da PowerShell).

*Comprobar* mide el tiempo de ida y vuelta hasta la máquina, la mediana de unos cuantos `isready`. El reloj lo
descuenta: el resumen de la configuración avisa cuando supera el 5 % del incremento, o del tiempo que tiene una jugada
si no hay incremento, con *Fijar un margen de … ms* (el doble del tiempo de ida y vuelta). Una máquina nunca probada
impide el inicio, igual que un torneo que se juega en una máquina distinta de la del motor (uno que se juega en la
máquina del motor lo juega allí como un motor propio).

Mientras se juega el torneo, la página Torneos tiene una línea *Máquinas* bajo los núcleos: cada máquina, conectada y lo
que juega allí, o desde cuándo no responde. Una máquina que no responde es una sola entrada bajo *Requiere atención*:
las partidas de sus motores se apartan y se vuelven a intentar, las demás siguen, con *Reintentar* y *Probar
\<máquina\>*. Una partida que un motor perdió porque se cortó su conexión (su final registrado como desconexión) se
anula y se vuelve a jugar, anotada en el diario con su motivo (`connection to its machine lost: <machine>`);
*Fiabilidad* la cuenta aparte, no como un cuelgue del motor. Una máquina cortada más de tres veces en una hora queda con
sus motores apartados. Los núcleos, la memoria y las GPU de este ordenador no cuentan los motores en máquinas, solo sus
intermediarios: cada motor cuenta en el presupuesto de su máquina, compartido con los torneos que juegan allí, y una
partida espera mientras la máquina de su motor está llena. La línea *Máquinas* muestra los núcleos en uso del
presupuesto de cada máquina.

### Una máquina Windows
<!-- en: a-windows-machine cd5493d1 -->

Windows 10 (1809 y posteriores) y Windows 11 incluyen un servidor OpenSSH, que no se instala por defecto. En
PowerShell, como administrador:

```powershell
Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0
Start-Service sshd
Set-Service sshd -StartupType Automatic
```

La instalación abre el puerto 22 en el cortafuegos. Luego ponga su clave pública en
`C:\Users\<user>\.ssh\authorized_keys`, o, para una cuenta del grupo Administrators, en
`C:\ProgramData\ssh\administrators_authorized_keys`, que solo pueden leer Administrators y SYSTEM (los grupos se
indican por sus SID, que son los mismos en todos los idiomas de Windows):

```powershell
icacls C:\ProgramData\ssh\administrators_authorized_keys /inheritance:r /grant "*S-1-5-32-544:F" /grant "*S-1-5-18:F"
```

Mantenga cmd como shell del servidor: RookStudio habla cmd, no PowerShell (si se fijó un valor `DefaultShell` bajo
`HKEY_LOCAL_MACHINE\SOFTWARE\OpenSSH`, elimínelo). En la ficha de la máquina, elija el `rookstudio.exe` de la
versión para Windows, y luego *Instalar RookStudio*.

## Archivos
<!-- en: files d79e45d8 -->

Todo se guarda en la carpeta del perfil: `~/.local/share/rookstudio/` en Linux,
`%APPDATA%\rookstudio\` en Windows, `~/Library/Application Support/rookstudio/` en macOS.
Los archivos que crea el programa no pueden modificarlos otros usuarios, y `settings.json` solo lo puede leer su
propietario en cuanto contiene un token de lichess. **Ajustes** muestra la carpeta del perfil, con *Abrir la
carpeta*.

### Modo portátil
<!-- en: portable-mode 228dba26 -->

Con un archivo llamado `portable` (vacío, sin extensión) junto al programa (junto a `rookstudio.exe` o
`rookstudio`, junto a `RookStudio.app` en macOS), el perfil pasa a ser la carpeta `data` junto al programa, y la
carpeta de torneos por defecto es `data/runs`: no se escribe nada en ningún otro sitio, salvo en las carpetas
elegidas para torneos, exportaciones y similares. Las rutas de lo que está en la carpeta del programa (motores,
libros, tablas de finales, suites de tests, los archivos PGN de las clasificaciones y de la configuración, las
carpetas elegidas) se guardan relativas a ella en los archivos del perfil, así que la carpeta entera puede moverse,
copiarse a otra máquina o ejecutarse desde una memoria USB, sea cual sea su letra de unidad, y sus motores se vuelven
a encontrar. **Ajustes** indica *Modo portátil* junto a la carpeta del perfil. Para llevarse un perfil existente,
copie sus archivos en `data`. `--profile` sigue eligiendo otra carpeta, fuera del modo portátil. Un torneo conserva
las rutas de los motores de cuando se creó: reanude uno sin terminar antes de mover la carpeta. En macOS, quite
primero la cuarentena (consulte el README): si no, macOS ejecuta la aplicación desde un lugar temporal, donde no está
el archivo `portable`.

### La carpeta del perfil
<!-- en: the-profile-folder 2259128b -->

- `engines.json`: la biblioteca de motores, y `engines.json.bak` su versión anterior, que se lee si se pierde el
  primero;
- `setup.json`: la última configuración; `profiles.json`: sus perfiles de las secciones de la configuración;
  `templates/*.json`: las plantillas guardadas; `queue.json`: la cola;
- `book-cache/`: los libros PGN convertidos en libros Polyglot para los libros propios de los participantes (se
  eliminan tras 30 días sin uso);
- `layout.ini`: la disposición de la ventana y los paneles del espacio de trabajo; `layouts.json`: las disposiciones
  guardadas con nombre; `rookstudio.log`: el registro de la última sesión;
- `suite.json`: la última configuración de la página Suites; `suites/<suite>-<date>.json`: las ejecuciones de suites
  de tests terminadas;
- `board.json`: los ajustes del análisis y de las partidas de la página Tablero; `analyses/*.json`: las partidas
  analizadas jugada a jugada, un archivo por partida; `games/*.pgn`: las partidas jugadas desde la página Tablero;
- `settings.json`: la carpeta de torneos, cuando se eligió otra en **Ajustes**, *Renderizado por software*, la
  carpeta de *Todos los motores de una carpeta…*, el tester y el lugar de *Exportar para una lista de rating…*, el
  token de lichess, el tamaño y la posición de la ventana, la anchura del panel de la guía, la tarjeta de primeros
  pasos oculta, la comprobación de nuevas versiones (deseada o no, cuándo se hizo por última vez, la versión que
  encontró, el aviso oculto), la apariencia (colores del tablero, piezas, sonidos de las jugadas), y el presupuesto de
  la máquina (núcleos, memoria y GPU para los torneos, *Empezar cuando haya núcleos libres*);
- `logos/`: los logos de los motores, copias de las imágenes elegidas en sus fichas;
- `machines.json`: las máquinas remotas de **Ajustes** (su dirección, carpeta, presupuestos, rutas de los motores y lo
  que encontró la última prueba; ninguna frase de contraseña), y `known_hosts.json` las claves de host de confianza,
  de las máquinas y del túnel;
- `running.json`: los torneos que se están jugando ahora, con sus pesos, cada uno eliminado cuando se detiene; si se
  encuentra al iniciar, indica qué volver a mostrar (un torneo que siguió jugándose sin la ventana) o qué reanudar;
- `runs/`: los torneos, salvo que se eligiera otra carpeta (consulte [La carpeta de un
  torneo](#la-carpeta-de-un-torneo));
- `databases.json`: sus bases de datos, y `databases/` las carpetas de las creadas aquí (`Name.fcgdb`); `searches.json`:
  las búsquedas guardadas; `repertoires/`: sus repertorios, un archivo PGN cada uno;
- `recent.json`: la partida de la página Tablero y las partidas recientes, con sus cambios sin guardar;
- `engines/`: los motores populares descargados, cada versión en una carpeta propia;
- `assistant.json`: los ajustes del asistente, y `models/` su modelo;
- `lichess-account.json`: la cuenta de Lichess vinculada, sus permisos y su token (un archivo legible solo por usted);
  `lichess-cache/answers.db`: las respuestas de las tablas, la nube y el explorador de Lichess, para que una posición se
  pida una sola vez (una base SQLite; los archivos de una versión anterior, uno por posición, se leen una vez y se dejan
  donde están).

### La carpeta de un torneo
<!-- en: a-tournaments-folder 2189632d -->

`runs/<date>_<A>_vs_<B>/` para un match, `runs/<date>_<name>/` para un torneo (en `runs/` o en la carpeta elegida),
una carpeta para cada uno, que se puede mover, copiar, comprimir en zip y enviar:

- `tournament.json`: el formato, los participantes (motores copiados con sus opciones) y las condiciones;
- `setup.json`: la configuración de la página *Nuevo torneo* con la que empezó, que leen *Clonar* y *Relanzar con…*
  (ver [Cola y relanzamiento](#cola-y-relanzamiento)); un torneo iniciado por una versión anterior no lo tiene;
- `journal.jsonl`: todo lo que ha ocurrido desde entonces, una línea por evento (pares de partidas empezados, partidas
  terminadas, cambios, emparejamientos de suizo y de eliminatoria); junto con los archivos PGN, es lo que lee una
  reanudación. Una partida está en el disco antes que su línea, así que un corte de luz pierde como mucho las
  partidas en juego. El texto de una partida al que no apunta ninguna línea (una partida descartada por un cambio
  mientras se guardaba, o dejada por un fallo) se sustituye por líneas en blanco, para que otros visores de PGN solo
  muestren las partidas del torneo;
- `tournament.lock`: lo mantiene el programa que juega el torneo; otro programa que abra la carpeta solo lo muestra;
- `<name>.pgn`: comentarios de jugada al estilo cutechess / fastchess, `{+0.35/18 1.234s}`, con la puntuación desde
  el punto de vista del bando que movió; las partidas en el orden en que terminaron (el diario encuentra cada una por
  su posición en el archivo; *Exportar todo* en la pestaña *Partidas*, y el archivo de *Añadir también cada partida
  a*, siguen el calendario);
- `<name>-chessbase.pgn`: `{[%eval 0.35,18] [%clk 0:00:59.200] [%emt 0:00:01.234]}`, con la evaluación desde el punto
  de vista de las blancas, tal como la leen ChessBase / Fritz y Lichess;
- `<name>` es el nombre del torneo cuando se creó (renombrarlo después conserva los archivos), con los caracteres que
  Windows no admite sustituidos por `_` y recortado a 64 bytes; `tournament.json` registra ambos nombres. Un torneo
  sin nombre, uno antiguo, o un match importado de la 0.2.x tiene `games.pgn` y `games-chessbase.pgn`;
- `lichess.json`: la retransmisión y la ronda de lichess a las que fueron sus partidas (sin token);
- `processor.tsv`: el tiempo de procesador que usaron los motores de cada partida, para el *Uso del procesador* de un
  torneo reanudado;
- `rookstudio.log`: el registro de los procesos que lo jugaron (cada torneo se juega en un proceso propio);
  `control.json`, mientras uno lo juega: dónde está su socket local (`control.sock` en la carpeta, o en la carpeta de
  ejecución del usuario cuando esa ruta es demasiado larga; una tubería con nombre en Windows), y qué proceso escucha;
- `logs/game-N.log`: cada línea intercambiada con ambos motores durante la partida N (el número mostrado en la
  pestaña *Partidas*), con la hora en que se envió o se leyó (`W>` enviado al motor de las blancas, `W<` leído de su
  salida, `W!` leído de su salida de error: aserciones, mensajes de cuelgue), para las partidas perdidas por tiempo,
  por un cuelgue, un bloqueo o una jugada ilegal (o todas las partidas, si se pide). Se conservan las primeras 300
  líneas de cada motor y las últimas 5000 líneas de la partida, en el orden en que llegaron. Es lo que necesita el
  autor de un motor para reproducir un error. Para un motor WinBoard muestra el lado UCI; `FCG_WB2UCI_LOG` da el lado
  WinBoard;
- `logs/start-<engine>.log`: el último intento fallido de arrancar un motor que no arranca: su programa, el error, y
  las líneas intercambiadas con los motores de esa partida hasta entonces (consulte [Un motor que no
  arranca](#un-motor-que-no-arranca)).

Una carpeta recibida de otra persona se puede abrir con seguridad: el archivo de *Añadir también cada partida a* debe
ser un archivo `.pgn` (otro nombre se ignora, con un aviso), y una carpeta cuyo diario, archivos PGN o archivo de
bloqueo son enlaces simbólicos no se abre para escritura, así que no puede hacer que el programa escriba fuera de
ella. Reanudarla ejecuta los motores que nombra su `tournament.json`, como hace cualquier torneo.

Los matches jugados con la versión 0.2 aparecen en la página Torneos: *Importarlas* los convierte en torneos terminados.

## Línea de comandos
<!-- en: command-line ab7d1780 -->

```
rookstudio [--profile DIR] [--autostart] [--size WxH] [--software]
           [--shot FILE.png[@WINDOW[@SECONDS]]]... [--select-game N] [--focus WINDOW]
           [--quit-after SECONDS]
rookstudio [--profile DIR] --run TOURNAMENT_FOLDER|SETUP.json [--tlcs UDP_PORT [--tlcs-lanes]]
           [--web TCP_PORT] [--tunnel [localhost.run|ssh://USER@HOST[:PORT][/REMOTE_PORT]]] [--live-files [DIR]] [--lichess ROUND_URL|ROUND_ID|new]
           [--control stdio|socket] [--detach] [--allowance THREADS:MEMORY_MB:GPUS:ONE]
rookstudio --attach TOURNAMENT_FOLDER
rookstudio --version
```

- `--profile DIR` usa otra carpeta de perfil;
- `--autostart` inicia la configuración guardada al arrancar (en lugar de reanudar el torneo que estaba en curso,
  consulte [Pausar, detener y reanudar](#pausar-detener-y-reanudar));
- `--size WxH` abre la ventana con ese tamaño, centrada, en lugar de como se dejó, y no toca el tamaño y la posición
  guardados para el siguiente inicio;
- `--software` hace que el procesador dibuje la ventana (el renderizador por software de SDL) en lugar de OpenGL, como
  *Renderizado por software* en **Ajustes**, para este inicio (consulte [Cómo se dibuja la
  ventana](#cómo-se-dibuja-la-ventana));
- `--shot` guarda una captura de la ventana tras el número de segundos indicado (5 por defecto), con WINDOW en primer
  plano, y sale una vez tomadas todas las capturas. Se puede repetir. WINDOW es una página (`home`, `setup`,
  `engines`, `books`, `board`, `ratings`, `ratings-engine`, `ratings-h2h`, `ratings-progress`, `console`,
  `settings`) o una pestaña (`live`, `games`, `openings`, `standings`, `schedule`, `bracket`, `broadcast`). El ratón
  se ignora en este modo y, en Linux, la ventana se renderiza fuera de la pantalla (no aparece ninguna ventana; fije
  `SDL_VIDEODRIVER` para cambiarlo); la ventana se abre con el tamaño por defecto, o con `--size`, y no se tocan el
  tamaño y la posición guardados;
- `--focus WINDOW` abre esa página o pestaña al iniciar, o bien: `engines-card` (la ficha del primer motor),
  `engines-refresh` (*Actualizar: los motores nuevos de la carpeta*), `engines-ratings=FILE` (la vista previa de esa
  lista de rating), `setup-picker` y `setup-suggest` (el filtro de la biblioteca con el foco, o los rivales sugeridos
  seleccionados), `setup-open=ROW` y `setup-profiles=ROW` (una fila de la configuración abierta, o su lista de
  perfiles: `format`, `time`, `openings`, `adjudication`, `engines`, `concurrency`, `pgn`), `setup-book` (el libro
  propio del primer participante), `submission-export` (*Exportar para una lista de rating…*), `ratings-players` (la
  ventana *Jugadores PGN*), `clone=DIR` (la página *Nuevo torneo* rellenada por *Clonar* desde la carpeta de ese
  torneo), `palette[=TEXT]` (la paleta de comandos, con TEXT escrito en ella), `game-menu=N` (el
  menú de la partida N en la pestaña *Partidas*, con un resultado elegido), `end-menu=N` (*Terminar con un
  resultado* de la partida del hueco N, desde 1), `big-screen[=N]` (la pantalla grande, de la partida del hueco N),
  `live-back=N` (la partida seguida en *Directo*, retrocedida N medias jugadas), `engines-console` (la consola del
  primer motor), `board-analyse` (la página Tablero, analizada), `board=FILE` (un archivo PGN, FEN o EPD en la página
  Tablero; `board-analyse=FILE` analizado, `board-review=FILE` su primera partida analizada jugada a jugada),
  `board-edit` (el editor de posiciones), `board-play` y `board-play-start` (una partida entre los dos primeros
  motores, iniciada), `machines` (la ficha de la primera máquina remota en **Ajustes**; `machines-test` probada,
  `machines-files` los libros y tablas de finales de la configuración comparados con ella), `guide[=ID]` (el panel de
  la guía, en la sección ID), `guide-search=TEXT` (el panel de la guía, buscando TEXT);
- `--select-game N` abre la partida N (en orden de finalización) en la pestaña *Partidas* en cuanto existe;
- `--quit-after SECONDS` detiene el torneo y sale;
- `--run`, `--detach`, `--attach`, `--control`, `--allowance`: consulte [Modo sin interfaz
  gráfica](#modo-sin-interfaz-gráfica);
- `--version` muestra la versión y el protocolo del canal a través del cual la ventana sigue un torneo remoto
  (consulte [Máquinas](#máquinas)), y sale.

## Solución de problemas
<!-- en: troubleshooting e8c4882d -->

### El programa no arranca
<!-- en: the-program-does-not-start dc0a0128 -->

- **Windows dice que el programa no es seguro, o un antivirus lo elimina.** El programa no está firmado, así que
  Windows SmartScreen y algunos antivirus desconfían de él. *Más información*, *Ejecutar de todas formas* lo deja
  arrancar; a un antivirus se le puede indicar que permita su carpeta. Las versiones publicadas las compila GitHub
  Actions a partir de las fuentes públicas.
- **macOS se niega a abrirlo.** No está firmado por una cuenta de desarrollador de Apple: haga Control-clic (clic
  derecho) en él, Abrir, y luego Abrir otra vez; en macOS 15 y posteriores, intente abrirlo una vez, y luego Ajustes
  del Sistema, Privacidad y seguridad, Abrir igualmente. O ejecute `xattr -dr com.apple.quarantine` en la carpeta
  descomprimida.
- **Un mensaje dice que ninguna forma de dibujar la ventana funciona, o la ventana se queda en negro.** Al
  controlador gráfico le falta OpenGL 3.2 o falla: inicie con `--software` (el procesador dibuja la ventana) y, si
  funciona, marque *Renderizado por software* en **Ajustes**. En Wayland sin controlador gráfico, inicie con
  `SDL_VIDEODRIVER=x11`. Consulte [Cómo se dibuja la ventana](#cómo-se-dibuja-la-ventana).
- **El texto chino aparece como cuadrados.** El chino necesita una fuente del sistema: Microsoft YaHei en Windows,
  Noto Sans CJK o WenQuanYi en Linux (instale `fonts-noto-cjk` o similar).

### Un motor no arranca
<!-- en: an-engine-does-not-start 202a67d4 -->

- **Su comprobación falla, o su torneo dice que no puede arrancar.** Lea el error bajo el motor, y luego su registro
  del motor (*Registro del motor*, o `logs/start-<engine>.log` en la carpeta del torneo): la salida de error del
  motor suele nombrar el archivo que falta. Las causas habituales: el programa se movió (*Localizar…*), una red o una
  biblioteca no encontradas (fije la carpeta de trabajo, o `EvalFile`, en su ficha), un programa compilado para otro
  procesador (una compilación con AVX-512 en una máquina sin él), un arranque lento (aumente *Tiempo de arranque* en
  su ficha). Consulte [Un motor que no arranca](#un-motor-que-no-arranca).
- **Un motor WinBoard no arranca desde las posiciones del libro.** Un motor de protocolo 1 sin `setboard` solo puede
  empezar desde la posición inicial: dele un libro PGN (jugadas), no un libro EPD. Consulte [Motores
  WinBoard](#motores-winboard).
- **El torneo se niega a empezar: un motor no juega Chess960.** Todos los motores deben tener la opción
  `UCI_Chess960` (UCI) o la variante `fischerandom` (WinBoard); el resumen nombra los que no la tienen.

### Partidas perdidas o que parecen erróneas
<!-- en: games-are-lost-or-look-wrong 0a9cef29 -->

- **Un motor pierde por tiempo al principio de sus partidas.** Lo más frecuente es que esté mal configurado, no que
  juegue mal: demasiados hilos para los núcleos que tienen las partidas, un hash demasiado grande para reservarlo a
  tiempo, una red cargada en cada partida, un arranque lento. Baje sus `Threads` y su `Hash`, desmarque *Reiniciar el
  motor en cada partida*, aumente *Tiempo de arranque*; la tarjeta *Fiabilidad* y la columna *TF* de la vista general
  muestran las pérdidas por tiempo.
- **Los motores parecen más lentos de lo que deberían.** Demasiadas partidas a la vez: deje *Concurrencia* en
  automático, y mantenga concurrencia × hilos dentro de los núcleos físicos (una partida sola puede tomar todos los hilos
  de hardware). *Uso del procesador* en la vista general
  nombra a un motor que usa más núcleos que sus `Threads`, o que piensa durante el tiempo de su rival.
- **El resumen avisa de que la memoria no será suficiente.** Las tablas hash de las partidas no cabrían en la memoria
  libre: baje el `Hash` (en *Ajustes de los motores*, o el del motor que nombra) o la concurrencia.
- **Se indica que faltan archivos de tablas de finales o que están cortados.** Una descarga se detuvo a medias, o la
  carpeta solo contiene tablas más pequeñas: vuelva a descargar los archivos nombrados en la descripción emergente, o
  baje la adjudicación a las piezas encontradas (*Bajar a 5 piezas*).
- **Se indica que un libro tiene posiciones ilegales o duplicados.** fastchess las deja fuera; *Guardar una copia
  limpia…* en la página Libros escribe un libro sin ellas. Consulte [Comprobar un libro](#comprobar-un-libro).
- **Una partida se decidió mal.** Haga clic derecho en ella en *Partidas* o en *Calendario*: vuelva a jugarla,
  anúlela o fije su resultado, con el motivo. Consulte [Modificar un torneo en curso](#modificar-un-torneo-en-curso).

### Retransmitir
<!-- en: broadcasting 4a2e6916 -->

- **TLCV u otro visor no se conecta.** Inicie el torneo (y su servidor TLCS) antes que el visor: este no vuelve a
  conectarse por sí solo. Abra el puerto UDP en el router para los espectadores de fuera de la red local.
- **No se puede acceder a la página web desde fuera.** Marque *Publicar en internet* para usar un túnel (consulte
  [Publicar la página web en internet](#publicar-la-página-web-en-internet)), o abra el puerto TCP en el router.
- **lichess rechaza el token.** El token necesita el permiso `study:write`: cree uno nuevo con *Crear un token en
  lichess…*. Detrás de un proxy, fije `HTTPS_PROXY`.

### Cualquier otro problema
<!-- en: anything-else ce59c083 -->

*Informar de un problema…* en **Ajustes** o en la página **Registro** abre una incidencia en GitHub ya rellenada con
la versión, el sistema y las últimas líneas del registro (consulte [Informar de un problema](#informar-de-un-problema)).

## Glosario
<!-- en: glossary 7cb8fba3 -->

- **Adjudicación**: terminar una partida antes del mate cuando su resultado está claro: tablas cuando ambas
  puntuaciones se mantienen cerca de 0, derrota cuando se mantienen muy por debajo, o lo que digan las tablas de
  finales. Consulte [Adjudicación](#adjudicación).
- **BayesElo, DrawElo**: un modelo de rating con un parámetro aparte para las tablas (DrawElo), del programa de Rémi
  Coulom.
- **Buchholz, Sonneborn-Berger**: sistemas de desempate: la suma de las puntuaciones de los rivales (un suizo), y la
  suma de las puntuaciones de los rivales vencidos más la mitad de las de aquellos con los que se hizo tablas (un
  todos contra todos).
- **Cabeza de serie**: un puesto en el orden de los participantes: los motores a prueba de un gauntlet, los favoritos
  de una eliminatoria.
- **Chess960, Chess324**: posiciones iniciales con la primera fila barajada: 960 con el rey entre las torres (con el
  enroque a sus casillas habituales), 324 con el rey y las torres en su sitio.
- **Ciclo**: en un todos contra todos, cada emparejamiento jugado una vez con cada color (cutechess lo llama ronda, de
  2 partidas por encuentro).
- **Concurrencia**: el número de partidas jugadas a la vez.
- **Cursed win**: una posición que las tablas de finales cuentan como ganada, pero cuyo mate requiere más jugadas de las
  que permite la regla de las 50 jugadas: tablas en una partida jugada con esa regla.
- **ECO**: los códigos de la Encyclopaedia of Chess Openings, de A00 a E99.
- **Elo, nElo**: la diferencia de rating que representa una puntuación. El nElo (Elo normalizado) divide por la
  dispersión de los resultados, para que su valor no dependa de la proporción de tablas; fishtest y OpenBench
  expresan en él los límites de sus SPRT.
- **EPD, FEN**: una línea que describe una posición; una línea EPD puede llevar operaciones, como la mejor jugada `bm`
  de una suite de tests.
- **Gauntlet**: los motores a prueba (los cabezas de serie) juegan contra todos los demás motores, que no juegan entre
  sí.
- **H0, H1**: las dos hipótesis de un SPRT: la diferencia de Elo es elo0 o menos (H0), o elo1 o más (H1).
- **Hash**: la memoria que ocupa un motor para su tabla de transposición, en MB.
- **LLR**: el logaritmo de la razón de verosimilitudes (log-likelihood ratio) de un SPRT; el test termina cuando sale
  de sus límites, que se obtienen de alpha y beta.
- **LOS**: la probabilidad de superioridad (likelihood of superiority), la probabilidad de que un motor sea más fuerte
  que otro, según sus partidas.
- **MultiPV**: un motor que busca varias líneas a la vez.
- **Novedad**: la primera jugada de una partida que ninguna partida de la base de datos había jugado en esa posición.
- **Pentanomial**: los resultados de los pares de partidas contados por su total: 0, ½, 1, 1½ o 2 puntos. Da barras de
  error más estrechas que contar partidas sueltas, ya que las dos partidas de un par comparten apertura.
- **PGN**: el formato de texto de las partidas de ajedrez: etiquetas como `[White "…"]`, y luego las jugadas.
- **Polyglot**: el formato binario de libros de aperturas (`.bin`) que leen la mayoría de los programas, con un peso
  para cada jugada.
- **Ponder**: pensar durante el tiempo del rival; desactivado en los torneos de RookStudio.
- **Repertorio**: las aperturas que uno juega, con una jugada elegida para su bando en cada posición, y las jugadas del
  rival respondidas.
- **SPRT**: el test secuencial de razón de probabilidades (sequential probability ratio test), que juega partidas
  hasta poder decir, con las tasas de error elegidas (alpha, beta), si un motor gana elo1 o más (H1) o no más de elo0
  (H0).
- **Suite de aperturas, libro**: las posiciones o jugadas desde las que empiezan las partidas, cada una jugada dos
  veces con los colores invertidos.
- **Syzygy**: las tablas de finales que dan el resultado de cada posición con pocas piezas (archivos WDL, `.rtbw`).
- **Tablas de Berger**: el orden de las rondas de un todos contra todos en el que cada motor juega una vez por ronda.
- **TF**: time forfeits, las partidas perdidas por tiempo.
- **Threads**: los hilos del procesador con los que busca un motor.
- **TLCS, TLCV**: Tom's Live Chess Server y Viewer, un protocolo para seguir en directo partidas de motores.
- **UCI, WinBoard (CECP)**: los dos protocolos con los que los programas hablan con los motores de ajedrez.
- **WDL**: las probabilidades de victoria, tablas y derrota que da un motor junto con su puntuación.
