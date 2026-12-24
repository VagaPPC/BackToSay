# BackToSay

Un narrator.device, translator.library, Say y SPEAK: libres para AmigaOS 3,
AmigaOS 4 y MorphOS, basados en espeak-ng. Los programas antiguos que hablan
con el narrator del Amiga (AMOS, Wordworth, SayToy, los guiones que usan
Say) siguen funcionando sin cambios, con una voz nueva, en inglés, italiano,
francés, alemán, español, griego o polaco.

Este es el manual de todo el paquete. La ventana de ayuda de Say resume su
parte sobre Say; el menú Guía de Say y de las preferencias abre este.

Traducción de la versión inglesa 45.0. Borrador por revisar.

## Qué hace falta {#needs}

- Un 68020 o superior. Una FPU lo hace más rápido. Un 68060, una Vampire o
  un PiStorm hablan con holgura; un 68020 o un 68030 también hablan, pero la
  voz ocupa casi todo el procesador mientras habla.
- AmigaOS 3.0 o posterior. O AmigaOS 4.1, o MorphOS 3.19 o posterior, con
  ficheros nativos para el PowerPC; los programas antiguos 68k hablan a
  través de ellos, en el emulador como siempre.
- AHI, con su unidad 0 configurada en las preferencias de AHI. En las
  preferencias de BackToSay se puede elegir otra unidad. En AmigaOS 3
  BackToSay también puede hablar sin AHI, con audio.device, el chip de
  sonido del Amiga: el instalador lo elige cuando falta AHI, y lo propone
  cuando la unidad 0 de AHI no se abre.
- MUI 3.8 o posterior para la ventana de Say y para las preferencias. Los
  programas antiguos, SPEAK: y Say desde el Shell hablan sin MUI.
- Unos 2 MB de memoria libre mientras habla, algo más para un idioma con un
  diccionario grande.
- El Installer 43 de Commodore en C:, para la instalación. AmigaOS 4 y
  MorphOS tienen su propio Installer.

## Instalar y desinstalar {#install}

Haga doble clic en Install-BackToSay. Copia:

- DEVS:narrator.device, LIBS:translator.library y LIBS:backtosay.library,
  la versión para FPU cuando el Amiga tiene una;
- LIBS:BackToSay/, los datos de voz de los idiomas que elija;
- SYS:Utilities/Say, L:speak-handler y DEVS:DOSDrivers/SPEAK;
- SYS:Prefs/BackToSay, sus traducciones en LOCALE:Catalogs/ y este manual
  en HELP:.

En AmigaOS 4 y MorphOS en los mismos sitios van los ficheros nativos, y el
manual va también en SYS:Documentation/BackToSay (AmigaOS 4) o
SYS:Docs/BackToSay (MorphOS).

Pregunta qué idiomas instalar: cada uno trae su voz, este manual y las
ventanas en ese idioma. Vienen marcados el inglés, el idioma de las
preferencias Locale y los de una instalación anterior. La voz inglesa se
instala siempre, porque los programas antiguos hablan inglés; el manual
inglés solo si el inglés está marcado. Vuelva a ejecutarlo para añadir o
quitar idiomas.

La primera vez, el narrator.device, la translator.library, Say y SPEAK:
originales se guardan en SYS:Storage/BackToSay-originals/. Reinicie el
Amiga después de la instalación.

Para quitar BackToSay, ejecute de nuevo Install-BackToSay y elija
"Uninstall BackToSay": lo quita todo y repone los ficheros originales.
Después reinicie el Amiga.

## La ventana de Say {#say}

Say abre su ventana cuando se inicia desde Workbench, o desde el Shell sin
texto.

- **Texto**: escriba un texto y pulse Intro o Hablar. Debajo, en
  **Fonemas**, aparecen sus fonemas.
- **Fonemas**: cámbielos y pulse Intro o Hablar para oírlos tal como están
  escritos. Los fonemas escritos a mano, o con el texto vacío, tienen
  prioridad sobre el texto; si escribe de nuevo en el texto, Hablar dice el
  texto.
- **Texto en fonemas**: el propio campo de texto se dice como fonemas de
  narrator.device, para probarlos.
- **Voz de las preferencias**: activada, Say habla como la mayoría de los
  programas, con la voz y el efecto de las preferencias; desactivada, con la
  voz, la velocidad y el tono elegidos en la ventana.
- **Efecto**: escribe una orden como `\robot` donde está el cursor, en el
  texto o en los fonemas; desde ahí se dice con ese efecto. Al girarlo de
  nuevo cambia esa misma orden; "Ningún comando" la quita.
  Vea [Órdenes en el texto](#commands).
- **Detener** para la voz.
- **Ayuda**, o la tecla Help, abre una ventana con un resumen de este
  manual: el uso de Say, las órdenes y los fonemas.
- **Preferencias** abre las preferencias de BackToSay.

Un fichero de texto soltado en la ventana se lee: mientras se dice, el campo
de texto muestra la frase que suena, y vuelve a mostrar lo que usted había
escrito cuando el fichero termina o pulsa Detener. Say también puede ser la
herramienta por defecto de los iconos de texto. La boca se mueve con la voz.
En un emulador como Amiberry puede ir retrasada respecto a la voz: el
emulador no siempre da a la ventana el tiempo que necesita.

## Say desde el Shell {#say-shell}

```
Say [-m|-f] [-r|-n] [-s<speed>] [-p<pitch>] [-x <file>] [text]
```

Las opciones del Say original:

| Opción | Significado |
|---|---|
| -m, -f | masculina, femenina |
| -r, -n | robot, natural |
| de -s40 a -s400 | velocidad, el número justo después de la letra |
| de -p65 a -p320 | tono |
| -x file | un fichero que leer |

Una opción vale desde donde está escrita: `Say hola -f a todos` dice "a
todos" con voz femenina. Sin texto, Say lee una tubería o un fichero
redirigido (`Say <file`); desde un Shell interactivo, y desde Workbench,
abre su ventana. Ctrl-C lo detiene.

BackToSay añade cinco palabras clave:

| Palabra clave | Significado |
|---|---|
| LANG=italiano | el idioma del texto que sigue (it, fr, deutsch...) |
| VOICE=it-female | una voz de las preferencias: su idioma y sexo |
| CHARSET=utf-8 | el juego del texto: utf-8, latin1, latin2, greek |
| EFFECT=robot | el efecto del texto que sigue |
| COMMANDS=ON | `\robot`, `\italiano`... en el texto son órdenes (abajo) |

Un texto en UTF-8 se reconoce solo. Un idioma no instalado, o un efecto
desconocido, se dice en inglés o sin el efecto, con código de retorno 5.

## Órdenes en el texto {#commands}

Un texto puede cambiar el efecto, la voz y el idioma sobre la marcha. En la
ventana de Say las órdenes se escriben como se muestran aquí; los programas
escriben el carácter 7F (hexadecimal) antes de la barra invertida.

```
\robot \retro \alien \elvish \warrior
\grave \monday \rockstar \child
           un efecto, desde ahí en adelante
\none      ningún efecto
\female \male
           voz de mujer o de hombre, desde ahí en adelante
\default   de nuevo el efecto y la voz
\italiano  un idioma, desde ahí en adelante
           (\english, \deutsch... en el texto)
\{ ... \}  solo la parte entre los dos
```

Ejemplo: `Hola \robot soy un robot \default y ahora ya no.`

En un editor de texto el carácter 7F no se puede escribir. Para usar las
órdenes en un fichero, escritas como arriba, diga a Say o a SPEAK: que las
lean:

```
Say COMMANDS=ON -x cuento.txt
Type cuento.txt TO SPEAK:opt/c1
```

Sin COMMANDS=ON o c1 la barra invertida es texto, como con el Say original,
así que los textos antiguos se leen como antes. Una barra invertida delante
de cualquier otra palabra sigue siendo texto en todo caso.

Los idiomas funcionan en los textos, no en los fonemas: los fonemas de
narrator.device siempre los dice una voz inglesa. Los efectos funcionan en
ambos.

## Fonemas de narrator.device {#narrator-phonemes}

Los fonemas del narrator del Amiga, tal como los programas los envían a
narrator.device y tal como Say los muestra. Siempre los dice una voz
inglesa. Los espacios separan las palabras. Los ejemplos son palabras
inglesas.

```
Vocales
IY beet   IH bit    EH bet    AE bat
AA hot    AH but    AO bought OH border
UH book   UW boot   ER bird   AX about
IX roses  EY bait   AY bite   OY boy
AW bout   OW boat
Vocal y consonante
IL UL bottle  IM UM bottom  IN UN button
Consonantes
B  bad    D  dog    G  go     P  pin
T  ten    K  kit    F  fat    V  van
TH thin   DH this   S  sun    Z  zoo
SH shoe   ZH vision /H hat    /C loch
CH chin   J  jam    M  man    N  no
NX sing   L  let    R  red    W  wet
WH why    Y  yes
Especiales
DX T breve (butter)    LX L tras una vocal
RX R tras una vocal    Q  golpe de glotis
QX un momento de silencio
```

**Acento**: una cifra después de una vocal, LX o RX: 1-2 débil, 3-6 normal,
7-9 fuerte.

**Puntuación**: un espacio entre las palabras, `-` una pausa breve, una coma
una pausa, `.` o `#` el final de la frase, `?` una pregunta.

Ejemplo: `/HEH4LOW, AY4 AEM BAE1KTUWSEY4.`

## Fonemas de espeak-ng {#espeak-phonemes}

En un texto, los fonemas de espeak-ng entre `[[` y `]]` se dicen como
fonemas del idioma del texto. Algunos comunes en español:

```
a e i o u  vocales
'  acento en lo que sigue    _  pausa breve
tS chico     n^ niño       x  jamón       T  cielo (España)
Q  gato      D  dedo       l^ calle       J^ yo
*  r (pero)  R  rr (perro)
```

Ejemplo: `Decimos [['ola]] a todos.`

Cada idioma tiene sus propios símbolos: vea docs/phonemes.md en la
documentación de espeak-ng, en GitHub.

## Efectos {#effects}

El efecto cambia la voz de los programas que usan la voz de las
preferencias. Los programas que eligen una voz propia la conservan; la voz
robótica de los programas antiguos (Say -r, AMOS, SayToy...) siempre tiene
el efecto Robot.

| Efecto | Orden | La voz |
|---|---|---|
| Robot | robot | un tono y un zumbido grave: máquina |
| Retro | retro | tosca, como los primeros chips de voz |
| Alienígena | alien | aguda, pequeña y zumbante |
| Élfico | elvish | ligera y etérea, en una sala |
| Guerrero | warrior | grave, áspera, fuerte, palabras cortadas |
| De ultratumba | grave | muy grave y lenta, que respira, lejana |
| Lunes por la mañana | monday | lenta, plana, soñolienta, algo ronca |
| Estrella del rock | rockstar | melodía amplia, ronca |
| Niño | child | niño o niña, según la voz |

Retro, Élfico, De ultratumba, Lunes por la mañana y Estrella del rock usan
las partes lentas de espeak-ng. BackToSay las usa solo cuando ha medido que
el Amiga todavía habla a tiempo con ellas, y nunca en el primer segundo tras
un reinicio; si no, salen algo más sencillas.

## Idiomas {#languages}

BackToSay habla inglés, italiano, francés, alemán, español, griego y polaco.
Cada idioma es un paquete en LIBS:BackToSay/Languages/ con su diccionario en
LIBS:BackToSay/espeak-ng-data/; el instalador instala los que usted elija.
Un idioma no instalado se dice en inglés.

Los programas antiguos que envían texto a través de translator.library lo
leen en el idioma de la voz de las preferencias, con su sonido: elija una
voz inglesa para los textos en inglés. Con "Reconocer el idioma del texto"
activado, un texto claramente en otro idioma instalado se lee con la voz de
ese idioma. Los programas que envían fonemas propios los dicen en inglés.

El idioma de las ventanas viene de las preferencias Locale; el idioma de la
voz nunca lo cambia.

## Las preferencias {#prefs}

SYS:Prefs/BackToSay ajusta la voz de los programas que nunca eligen una.
La mayoría de los programas son así, también Say sin opciones: mantienen la
velocidad, el tono y el sexo de fábrica del narrator.

- **Voz**: un idioma, masculina o femenina. "Idioma del sistema" es el
  primer idioma de las preferencias Locale que BackToSay habla.
- **Velocidad** y **Tono**: cada voz guarda los suyos. **Propia** da el tono
  de la propia voz, distinto para masculina y femenina.
- **Efecto**: vea [Efectos](#effects).
- **Volumen**: una parte del volumen que pide cada programa.
- **Salida**, solo en AmigaOS 3: **AHI**, la predeterminada, o
  **audio.device (Paula)**, el chip de sonido del Amiga, 8 bits, también sin
  AHI. Con audio.device la voz toma los canales que pide cada programa y
  deja los demás a los programas que ponen música en ellos; mientras un
  juego ocupa los cuatro, el programa que habla recibe un error y queda
  mudo.
- **Unidad AHI**: la unidad a la que va la voz; las preferencias de AHI
  dicen qué tarjeta de sonido y qué modo usa cada unidad.
- **Los programas con la voz de fábrica usan esta**: desactivado, esos
  programas mantienen la voz de fábrica de narrator.device.
- **Reconocer el idioma del texto**: vea [Idiomas](#languages).
- **Probar** dice el texto mostrado con estos ajustes, antes de Usar o
  Guardar. Debajo aparece un aviso cuando hace falta: la voz usa más del 80%
  del procesador en este Amiga, según lo que BackToSay midió al hablar, y
  puede cortarse de vez en cuando; o el efecto elegido sale aquí más
  sencillo.
- **Guardar** conserva los ajustes tras un reinicio, **Usar** hasta
  entonces, **Aplicar** los usa y deja la ventana abierta, **Cancelar**
  repone lo que había antes.

Un cambio vale desde la frase siguiente: no hace falta reiniciar.

Los ajustes son un fichero de texto, ENV:BackToSay/BackToSay.prefs (ENVARC:
para Guardar), con líneas como `VOICE=it-female`, `RATE.it-female=170`,
`PITCH.it-female=NATURAL`, `VOLUME=80`, `AHIUNIT=0`, `EFFECT=robot`,
`OUTPUT=AUDIO.DEVICE`.

## SPEAK: {#speak}

Lo que se escribe en SPEAK: se dice, una frase cada vez:

```
Echo >SPEAK: "Hola"
Type Leeme.txt TO SPEAK:
```

Las opciones van en el nombre, después de opt/: `SPEAK:opt/f/s160/p100`

| Opción | Significado |
|---|---|
| m f r n | masculina, femenina, robot, natural |
| de s40 a s400 | velocidad |
| de p65 a p320 | tono |
| lit | el idioma del texto (lit, ldeutsch, lfr...) |
| d1 | salto de línea cierra la frase (d0, normal: es espacio) |
| o1 | una línea que empieza por opt/ cambia las opciones |
| a1 | el texto son fonemas |
| c1 | `\robot`, `\italiano`... en el texto son órdenes |

Sin l el idioma es el de la voz, o el reconocido. Para c1, vea
[Órdenes en el texto](#commands).

## Para programadores {#programmers}

La unidad 0 de narrator.device, translator.library y Say funcionan como los
originales de Workbench 1.3 y 2.0, que Workbench 3.0 ya no tiene: las mismas
peticiones, valores, códigos de error, opciones y tiempos.

La unidad 1 de narrator.device recibe texto en vez de fonemas, con su
idioma: la petición es struct bts_narrator_rb, en
Developer/include/devices/narrator_bts.h del archivo. Un idioma no instalado
se dice en inglés.

translator.library tiene también las funciones de las versiones 42 y 43 de
Francesco Devitt: SetAccent("italiano") y TranslateAs() eligen un idioma, y
las [Órdenes en el texto](#commands), con el carácter 7F delante, lo cambian
dentro de un texto. Se entienden los nombres de acentos de Devitt; sus
ficheros .accent no hacen falta.

## Cuando algo va mal {#log}

- **No hay sonido**: compruebe que AHI está instalado y que su unidad 0 (o
  la unidad elegida en las preferencias) tiene una tarjeta de sonido y un
  modo. En AmigaOS 3 sin AHI, elija audio.device como Salida.
- **Voz lenta, huecos**: el procesador es demasiado lento para la voz o el
  efecto; elija ningún efecto, o uno más sencillo.
- **El registro de depuración**: abra las preferencias, active "Escribir el
  registro de depuración" y pulse Usar. BackToSay escribe lo que sucede en
  RAM:BackToSay.log, o en el fichero indicado allí; RAM: se pierde al
  reiniciar, así que para atrapar un bloqueo escríbalo en un disco. Repita
  una vez lo que falló y envíe ese fichero. "También los textos dichos"
  incluye además los textos; sin ello el registro solo tiene su longitud,
  porque pueden ser privados. Un reinicio apaga el registro.

Envíe los informes con su Amiga, procesador, versión del sistema, versión de
AHI, lo que hizo y, si puede, el registro de depuración.

## Licencia y agradecimientos {#license}

BackToSay es software libre bajo la GNU General Public License, versión 3 o
posterior, sin ninguna garantía: vea COPYING. Las ventanas pueden usar MUI
con la excepción de COPYING.MUI. Las fuentes, espeak-ng incluido, están en
https://github.com/VagaPPC/BackToSay

La voz es espeak-ng, las ventanas son MUI, el sonido es AHI. La ventana
Acerca de de Say y de las preferencias tiene el correo del autor y la página
para donaciones (las abre OpenURL), los Special Boing Thanks y los Créditos:
los programas sobre los que está hecho BackToSay, y la licencia.
