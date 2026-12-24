# BackToSay

Un narrator.device, translator.library, Say e SPEAK: liberi per AmigaOS 3,
AmigaOS 4 e MorphOS, basati su espeak-ng. I vecchi programmi che parlano con il narrator
dell'Amiga (AMOS, Wordworth, SayToy, gli script che usano Say) continuano a
funzionare così come sono, con una voce nuova, in inglese, italiano,
francese, tedesco, spagnolo, greco o polacco.

Questo è il manuale di tutto il pacchetto. La finestra Aiuto di Say ne
riassume la parte su Say; il menu Guida di Say e delle preferenze apre
questo.

Traduzione della versione inglese 45.0. Bozza da rivedere.

## Che cosa serve {#needs}

- Un 68020 o superiore. Una FPU lo rende più veloce. Un 68060, una Vampire
  o un PiStorm parlano senza fatica; anche un 68020 o un 68030 parlano, ma
  la voce occupa quasi tutto il processore mentre parla.
- AmigaOS 3.0 o successivo. Oppure AmigaOS 4.1, o MorphOS 3.19 o
  successivo, con file nativi per il PowerPC; i vecchi programmi 68k
  parlano attraverso questi, nell'emulatore come sempre.
- AHI, con la sua unità 0 impostata nelle preferenze di AHI. Nelle
  preferenze di BackToSay si può scegliere un'altra unità. Su AmigaOS 3
  BackToSay può parlare anche senza AHI, con audio.device, il chip audio
  dell'Amiga: l'installer lo sceglie quando AHI manca, e lo propone
  quando l'unità 0 di AHI non si apre.
- MUI 3.8 o successivo per la finestra di Say e per le preferenze. I
  vecchi programmi, SPEAK: e Say dalla Shell parlano anche senza MUI.
- Circa 2 MB di memoria libera mentre parla, un po' di più per una lingua
  con un dizionario grande.
- L'Installer 43 di Commodore in C:, per l'installazione. AmigaOS 4 e
  MorphOS hanno il loro Installer.

## Installare e togliere {#install}

Fai doppio clic su Install-BackToSay. Copia:

- DEVS:narrator.device, LIBS:translator.library e LIBS:backtosay.library,
  la versione per FPU quando l'Amiga ne ha una;
- LIBS:BackToSay/, i dati delle voci delle lingue che scegli;
- SYS:Utilities/Say, L:speak-handler e DEVS:DOSDrivers/SPEAK;
- SYS:Prefs/BackToSay, le sue traduzioni in LOCALE:Catalogs/ e questo
  manuale in HELP:.

Su AmigaOS 4 e MorphOS negli stessi posti vanno i file nativi, e il
manuale va anche in SYS:Documentation/BackToSay (AmigaOS 4) o
SYS:Docs/BackToSay (MorphOS).

Chiede quali lingue installare: ognuna porta la sua voce, questo manuale e
le finestre in quella lingua. Sono già spuntati l'inglese, la lingua delle
preferenze Locale e quelle di un'installazione precedente. La voce inglese
si installa sempre, perché i vecchi programmi parlano inglese; il manuale
inglese solo se l'inglese è spuntato. Avvialo di nuovo per aggiungere o
togliere lingue.

La prima volta, il narrator.device, la translator.library, Say e SPEAK:
originali vengono conservati in SYS:Storage/BackToSay-originals/. Riavvia
l'Amiga dopo l'installazione.

Per togliere BackToSay, avvia di nuovo Install-BackToSay e scegli
"Uninstall BackToSay": toglie tutto e rimette i file originali. Poi riavvia
l'Amiga.

## La finestra di Say {#say}

Say apre la sua finestra quando parte dal Workbench, o dalla Shell senza
testo.

- **Testo**: scrivi un testo e premi Invio o Parla. Sotto, in **Fonemi**,
  compaiono i suoi fonemi.
- **Fonemi**: modificali e premi Invio o Parla per sentirli così come sono
  scritti. I fonemi scritti a mano, o con il testo vuoto, hanno la
  precedenza sul testo; se scrivi di nuovo nel testo, Parla dice il testo.
- **Il testo è in fonemi**: è il campo del testo stesso a essere detto
  come fonemi di narrator.device, per provarli.
- **Voce delle preferenze**: attiva, Say parla come la maggior parte dei
  programmi, con la voce e l'effetto delle preferenze; spenta, con la voce,
  la velocità e l'altezza scelte nella finestra.
- **Effetto**: scrive un comando come `\robot` dove si trova il cursore,
  nel testo o nei fonemi; da quel punto in poi si sente con quell'effetto.
  Girandolo di nuovo cambia quello stesso comando; "Nessun comando" lo
  toglie. Vedi [Comandi nel testo](#commands).
- **Ferma** interrompe la voce.
- **Aiuto**, o il tasto Help, apre una finestra con un riassunto di questo
  manuale: l'uso di Say, i comandi e i fonemi.
- **Preferenze** apre le preferenze di BackToSay.

Un file di testo trascinato sulla finestra viene letto: mentre viene
detto, il campo del testo mostra la frase pronunciata, e torna a mostrare
quello che avevi scritto quando il file finisce o premi Ferma. Say può
anche essere lo strumento predefinito delle icone di testo. La bocca si
muove con la voce. In un emulatore come Amiberry può restare indietro
rispetto alla voce: l'emulatore non sempre dà alla finestra il tempo che
le serve.

## Say dalla Shell {#say-shell}

```
Say [-m|-f] [-r|-n] [-s<speed>] [-p<pitch>] [-x <file>] [text]
```

Le opzioni del Say originale:

| Opzione | Significato |
|---|---|
| -m, -f | maschile, femminile |
| -r, -n | robot, naturale |
| da -s40 a -s400 | velocità, il numero subito dopo la lettera |
| da -p65 a -p320 | altezza |
| -x file | un file da leggere |

Un'opzione vale da dove è scritta: `Say ciao -f a tutti` dice "a tutti"
con una voce femminile. Senza testo Say legge una pipe o un file rediretto
(`Say <file`); da una Shell interattiva, e dal Workbench, apre la sua
finestra. Ctrl-C lo ferma.

BackToSay aggiunge cinque parole chiave:

| Parola chiave | Significato |
|---|---|
| LANG=italiano | la lingua del testo che segue (it, fr, deutsch...) |
| VOICE=it-female | una voce delle preferenze: la sua lingua e il sesso |
| CHARSET=utf-8 | il set del testo: utf-8, latin1, latin2, greek |
| EFFECT=robot | l'effetto del testo che segue |
| COMMANDS=ON | `\robot`, `\italiano`... nel testo sono comandi (vedi sotto) |

Un testo in UTF-8 viene riconosciuto da solo. Una lingua non installata, o
un effetto sconosciuto, viene detto in inglese o senza l'effetto, con
codice di ritorno 5.

## Comandi nel testo {#commands}

Un testo può cambiare effetto, voce e lingua strada facendo. Nella finestra di
Say i comandi si scrivono come sono mostrati qui; i programmi scrivono il
carattere 7F (esadecimale) prima della barra rovesciata.

```
\robot \retro \alien \elvish \warrior
\grave \monday \rockstar \child
           un effetto, da quel punto in poi
\none      nessun effetto
\female \male
           voce di donna o di uomo, da quel punto in poi
\default   di nuovo l'effetto e la voce
\italiano  una lingua, da quel punto in poi
           (\english, \deutsch... nel testo)
\{ ... \}  solo la parte tra i due
```

Esempio: `Ciao \robot sono un robot \default e ora non più.`

In un text editor il carattere 7F non si può scrivere. Per usare i comandi
in un file, scritti come qui sopra, di' a Say o a SPEAK: di leggerli:

```
Say COMMANDS=ON -x storia.txt
Type storia.txt TO SPEAK:opt/c1
```

Senza COMMANDS=ON o c1 la barra rovesciata è testo, come con il Say
originale, così i vecchi testi si leggono come prima. Una barra rovesciata
davanti a qualsiasi altra parola resta comunque testo.

Le lingue funzionano nei testi, non nei fonemi: i fonemi di
narrator.device sono sempre detti da una voce inglese. Gli effetti
funzionano in entrambi.

## Fonemi di narrator.device {#narrator-phonemes}

I fonemi del narrator dell'Amiga, come i programmi li mandano a
narrator.device e come li mostra Say. Sono sempre detti da una voce
inglese. Gli spazi separano le parole. Gli esempi sono parole inglesi.

```
Vocali
IY beet   IH bit    EH bet    AE bat
AA hot    AH but    AO bought OH border
UH book   UW boot   ER bird   AX about
IX roses  EY bait   AY bite   OY boy
AW bout   OW boat
Vocale e consonante
IL UL bottle  IM UM bottom  IN UN button
Consonanti
B  bad    D  dog    G  go     P  pin
T  ten    K  kit    F  fat    V  van
TH thin   DH this   S  sun    Z  zoo
SH shoe   ZH vision /H hat    /C loch
CH chin   J  jam    M  man    N  no
NX sing   L  let    R  red    W  wet
WH why    Y  yes
Speciali
DX T breve (butter)  LX L dopo vocale
RX R dopo vocale     Q  colpo di glottide
QX un attimo di silenzio
```

**Accento**: una cifra dopo una vocale, LX o RX: 1-2 debole, 3-6
normale, 7-9 forte.

**Punteggiatura**: uno spazio tra le parole, `-` una pausa breve, una
virgola una pausa, `.` o `#` la fine della frase, `?` una domanda.

Esempio: `/HEH4LOW, AY4 AEM BAE1KTUWSEY4.`

## Fonemi di espeak-ng {#espeak-phonemes}

In un testo, i fonemi di espeak-ng tra `[[` e `]]` vengono detti come
fonemi della lingua del testo. Alcuni comuni:

```
a e i o u  vocali    @  vocale debole
:  lunga (i: sì)     '  accento dopo
,  accento debole    _  pausa breve
tS cena   dZ gelo    S  scena  Z  garage
T  thin   D  this    N  sing   j  ieri
```

Esempio: `Diciamo [[tS'ao]] a tutti.`

Ogni lingua ha simboli suoi: vedi docs/phonemes.md nella documentazione di
espeak-ng, su GitHub.

## Effetti {#effects}

L'effetto cambia la voce dei programmi che usano la voce delle preferenze.
I programmi che scelgono una voce propria la tengono; la voce robotica dei
vecchi programmi (Say -r, AMOS, SayToy...) ha sempre l'effetto Robot.

| Effetto | Comando | La voce |
|---|---|---|
| Robot | robot | un solo tono e un ronzio basso: una macchina |
| Retro | retro | grezza, come i primi chip vocali |
| Alieno | alien | alta, piccola e ronzante |
| Elfico | elvish | leggera e ariosa, in una sala |
| Guerriero | warrior | profonda, ruvida, forte, parole troncate |
| Dall'oltretomba | grave | molto bassa e lenta, che respira, lontana |
| Lunedì mattina | monday | lenta, piatta, assonnata, un po' rauca |
| Rockstar | rockstar | una melodia ampia, rauca |
| Bambino | child | bambino o bambina, come la voce |

Retro, Elfico, Dall'oltretomba, Lunedì mattina e Rockstar usano le parti
lente di espeak-ng. BackToSay le usa solo quando ha misurato che l'Amiga
riesce ancora a parlare in tempo con esse, e mai nel primo secondo dopo un
riavvio; altrimenti arrivano un po' più semplici.

## Lingue {#languages}

BackToSay parla inglese, italiano, francese, tedesco, spagnolo, greco e
polacco. Ogni lingua è un pacchetto in LIBS:BackToSay/Languages/ con il suo
dizionario in LIBS:BackToSay/espeak-ng-data/; l'installer installa quelle
che scegli. Una lingua non installata viene detta in inglese.

I vecchi programmi che mandano testo attraverso translator.library lo
leggono nella lingua della voce delle preferenze, con il suo suono: scegli
una voce inglese per i testi in inglese. Con "Riconosci la lingua del
testo" attivo, un testo chiaramente in un'altra lingua installata viene
letto con la voce di quella lingua. I programmi che mandano fonemi propri
li sentono in inglese.

La lingua delle finestre viene dalle preferenze Locale; la lingua della
voce non la cambia mai.

## Le preferenze {#prefs}

SYS:Prefs/BackToSay imposta la voce dei programmi che non ne scelgono una.
La maggior parte dei programmi è così, anche Say senza opzioni: tengono la
velocità, l'altezza e il sesso di fabbrica del narrator.

- **Voce**: una lingua, maschile o femminile. "Lingua di sistema" è la
  prima lingua delle preferenze Locale che BackToSay parla.
- **Velocità** e **Altezza**: ogni voce tiene le sue. **Propria** dà
  l'altezza della voce stessa, diversa per maschile e femminile.
- **Effetto**: vedi [Effetti](#effects).
- **Volume**: una parte del volume che ogni programma chiede.
- **Uscita**, solo su AmigaOS 3: **AHI**, il predefinito, oppure
  **audio.device (Paula)**, il chip audio dell'Amiga, a 8 bit, anche
  senza AHI. Con audio.device la voce prende i canali che ogni programma
  chiede e lascia gli altri ai programmi che ci suonano musica; mentre un
  gioco li tiene tutti e quattro, il programma che parla riceve un errore
  e resta muto.
- **Unità AHI**: l'unità a cui va la voce; le preferenze di AHI dicono
  quale scheda audio e quale modo usa ogni unità.
- **I programmi con la voce di fabbrica usano questa**: spenta, quei
  programmi tengono la voce di fabbrica di narrator.device.
- **Riconosci la lingua del testo**: vedi [Lingue](#languages).
- **Prova** dice il testo mostrato con queste impostazioni, prima di Usa o
  Salva. Sotto compare un avviso quando serve: la voce usa più dell'80% del
  processore su questo Amiga, come BackToSay l'ha misurato mentre parlava,
  e può interrompersi ogni tanto; oppure l'effetto scelto qui è più
  semplice.
- **Salva** tiene le impostazioni anche dopo un riavvio, **Usa** fino ad
  allora, **Applica** le usa e lascia la finestra aperta, **Annulla**
  rimette quelle di prima.

Una modifica vale dalla frase successiva: non serve riavviare.

Le impostazioni sono un file di testo, ENV:BackToSay/BackToSay.prefs
(ENVARC: per Salva), con righe come `VOICE=it-female`,
`RATE.it-female=170`, `PITCH.it-female=NATURAL`, `VOLUME=80`, `AHIUNIT=0`,
`EFFECT=robot`, `OUTPUT=AUDIO.DEVICE`.

## SPEAK: {#speak}

Quello che viene scritto in SPEAK: viene detto, una frase alla volta:

```
Echo >SPEAK: "Ciao"
Type LeggiMi.txt TO SPEAK:
```

Le opzioni vanno nel nome, dopo opt/: `SPEAK:opt/f/s160/p100`

| Opzione | Significato |
|---|---|
| m f r n | maschile, femminile, robot, naturale |
| da s40 a s400 | velocità |
| da p65 a p320 | altezza |
| lit | la lingua del testo (lit, ldeutsch, lfr...) |
| d1 | un a capo chiude la frase (d0, predefinito: è uno spazio) |
| o1 | una riga che inizia con opt/ cambia le opzioni |
| a1 | il testo è in fonemi |
| c1 | `\robot`, `\italiano`... nel testo sono comandi |

Senza l la lingua è quella della voce, o quella riconosciuta. Per c1,
vedi [Comandi nel testo](#commands).

## Per i programmatori {#programmers}

L'unità 0 di narrator.device, translator.library e Say funzionano come
gli originali del Workbench 1.3 e 2.0, che il Workbench 3.0 non ha più:
stesse richieste, valori, codici di errore, opzioni e tempi.

L'unità 1 di narrator.device prende testo invece di fonemi, con la sua
lingua: la richiesta è struct bts_narrator_rb, in
Developer/include/devices/narrator_bts.h dell'archivio. Una lingua non
installata viene detta in inglese.

translator.library ha anche le funzioni delle versioni 42 e 43 di
Francesco Devitt: SetAccent("italiano") e TranslateAs() scelgono una
lingua, e i [Comandi nel testo](#commands), con il carattere 7F davanti,
la cambiano dentro un testo. I nomi degli accenti di Devitt vengono capiti;
i suoi file .accent non servono.

## Quando qualcosa non va {#log}

- **Nessun suono**: controlla che AHI sia installato e che la sua unità 0
  (o l'unità scelta nelle preferenze) abbia una scheda audio e un modo.
  Su AmigaOS 3 senza AHI, scegli audio.device come Uscita.
- **Voce lenta, buchi**: il processore è troppo lento per la voce o per
  l'effetto; scegli nessun effetto, o uno più semplice.
- **Il log di debug**: apri le preferenze, attiva "Scrivi il log
  di debug", poi Usa. BackToSay scrive quello che succede in
  RAM:BackToSay.log, o nel file indicato lì; RAM: si perde a un riavvio,
  quindi per catturare un blocco scrivilo su un disco. Rifai una volta
  quello che non andava, poi manda quel file. "Anche i testi detti" ci
  mette anche i testi; senza, il log ne ha solo la lunghezza, perché
  possono essere privati. Un riavvio spegne il log.

Manda le segnalazioni con il tuo Amiga, processore, versione del sistema,
versione di AHI, quello che hai fatto e, se puoi, il log di debug.

## Licenza e ringraziamenti {#license}

BackToSay è software libero sotto la GNU General Public License, versione
3 o successiva, senza alcuna garanzia: vedi COPYING. Le finestre possono
usare MUI sotto l'eccezione in COPYING.MUI. I sorgenti, espeak-ng
compreso, sono su https://github.com/VagaPPC/BackToSay

La voce è espeak-ng, le finestre sono MUI, il suono è AHI. La finestra
Informazioni di Say e delle preferenze ha la mail dell'autore e la pagina
per le donazioni (le apre OpenURL), gli Special Boing Thanks e i Crediti:
i programmi su cui è fatto BackToSay, e la licenza.
