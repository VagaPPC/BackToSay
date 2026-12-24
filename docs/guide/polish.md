# BackToSay

Wolne narrator.device, translator.library, Say i SPEAK: dla AmigaOS 3,
AmigaOS 4 i MorphOS, oparte na espeak-ng. Stare programy, które mówią przez
narrator Amigi (AMOS, Wordworth, SayToy, skrypty używające Say), działają
dalej bez zmian, z nowym głosem, po angielsku, włosku, francusku, niemiecku,
hiszpańsku, grecku lub polsku.

To jest podręcznik całego pakietu. Okno pomocy Say streszcza część o Say;
menu "Podręcznik" w Say i w ustawieniach otwiera ten dokument.

Tłumaczenie wersji angielskiej 45.1. Wersja robocza do sprawdzenia.

## Co jest potrzebne {#needs}

- Procesor 68020 lub lepszy. Z FPU działa szybciej. 68060, Vampire lub
  PiStorm mówią swobodnie; 68020 i 68030 też mówią, ale podczas mówienia
  głos zajmuje większość procesora.
- AmigaOS 3.0 lub nowszy. Albo AmigaOS 4.1, albo MorphOS 3.19 lub nowszy,
  z plikami natywnymi dla PowerPC; stare programy 68k mówią przez nie, jak
  zawsze w emulatorze.
- AHI z jednostką 0 ustawioną w ustawieniach AHI. W ustawieniach BackToSay
  można wybrać inną jednostkę. Na AmigaOS 3 BackToSay może mówić także bez
  AHI, przez audio.device, układ dźwiękowy Amigi: instalator wybiera go,
  gdy brakuje AHI, i proponuje go, gdy jednostka 0 AHI się nie otwiera.
- MUI 3.8 lub nowsze dla okna Say i dla ustawień. Stare programy, SPEAK: i
  Say z Shella mówią bez MUI.
- Około 2 MB wolnej pamięci podczas mówienia, trochę więcej dla języka z
  dużym słownikiem.
- Commodore Installer 43 w C:, do instalacji. AmigaOS 4 i MorphOS mają
  własny Installer.

## Instalacja i usuwanie {#install}

Kliknij dwukrotnie Install-BackToSay. Instalator kopiuje:

- DEVS:narrator.device, LIBS:translator.library i LIBS:backtosay.library,
  w wersji dla FPU, gdy Amiga je ma;
- LIBS:BackToSay/, dane głosów wybranych języków;
- SYS:Utilities/Say, L:speak-handler i DEVS:DOSDrivers/SPEAK;
- SYS:Prefs/BackToSay, jego tłumaczenia w LOCALE:Catalogs/ i ten
  podręcznik w HELP:.

Na AmigaOS 4 i MorphOS w te same miejsca trafiają pliki natywne, a
podręcznik jest też w SYS:Documentation/BackToSay (AmigaOS 4) lub
SYS:Docs/BackToSay (MorphOS).

Instalator pyta, które języki zainstalować: każdy przynosi swój głos, ten
podręcznik i okna w tym języku. Zaznaczone są już angielski, język z
ustawień Locale i języki z wcześniejszej instalacji. Angielski głos jest
instalowany zawsze, bo stare programy mówią po angielsku; angielski
podręcznik tylko wtedy, gdy angielski jest zaznaczony. Uruchom go
ponownie, aby dodać lub usunąć języki.

Za pierwszym razem oryginalne narrator.device, translator.library, Say i
SPEAK: są zachowywane w SYS:Storage/BackToSay-originals/. Po instalacji
uruchom Amigę ponownie.

Aby usunąć BackToSay, uruchom ponownie Install-BackToSay i wybierz
"Uninstall BackToSay": usuwa wszystko i przywraca oryginalne pliki. Potem
uruchom Amigę ponownie.

## Okno Say {#say}

Say otwiera swoje okno, gdy jest uruchomione z Workbencha albo z Shella
bez tekstu.

- **Tekst**: wpisz tekst i naciśnij Enter lub Mów. Jego fonemy pojawią się
  pod spodem, w polu **Fonemy**.
- **Fonemy**: zmień je i naciśnij Enter lub Mów, aby usłyszeć je tak, jak
  są zapisane. Fonemy wpisane ręcznie, albo przy pustym tekście, mają
  pierwszeństwo przed tekstem; gdy znów piszesz w polu tekstu, Mów
  wypowiada tekst.
- **Tekst w fonemach**: samo pole tekstu jest wypowiadane jako fonemy
  narrator.device, do prób.
- **Głos z ustawień**: włączone, Say mówi jak większość programów, głosem i
  efektem z ustawień; wyłączone, głosem, tempem i wysokością wybranymi w
  oknie.
- **Efekt**: wpisuje polecenie, takie jak `\robot`, w miejscu kursora, w
  tekście lub w fonemach; od tego miejsca mówi z tym efektem. Ponowna
  zmiana zmienia to samo polecenie; "Bez polecenia" je usuwa. Zobacz
  [Polecenia w tekście](#commands).
- **Stop** przerywa mowę.
- **Pomoc**, albo klawisz Help, otwiera okno ze streszczeniem tego
  podręcznika: używanie Say, polecenia i fonemy.
- **Ustawienia** otwiera ustawienia BackToSay.

Plik tekstowy upuszczony na okno zostaje przeczytany: podczas czytania pole
tekstu pokazuje wypowiadane zdanie, a gdy plik się skończy lub naciśniesz
Stop, wraca to, co było wpisane. Say może też być narzędziem domyślnym ikon
plików tekstowych. Usta poruszają się razem z mową. W emulatorze, takim jak
Amiberry, mogą zostawać w tyle za głosem: emulator nie zawsze potrafi dać
oknu potrzebny mu czas.

## Say z Shella {#say-shell}

```
Say [-m|-f] [-r|-n] [-s<speed>] [-p<pitch>] [-x <file>] [text]
```

Opcje oryginalnego Say:

| Opcja | Znaczenie |
|---|---|
| -m, -f | męski, żeński |
| -r, -n | robot, naturalny |
| -s40 do -s400 | tempo, liczba tuż po literze |
| -p65 do -p320 | wysokość |
| -x file | plik do przeczytania |

Opcja działa od miejsca, w którym jest zapisana: `Say hello -f there`
wypowiada "there" głosem żeńskim. Bez tekstu Say czyta z potoku lub z
przekierowanego pliku (`Say <file`); z interaktywnego Shella i z Workbencha
otwiera swoje okno. Ctrl-C je zatrzymuje.

BackToSay dodaje pięć słów kluczowych:

| Słowo kluczowe | Znaczenie |
|---|---|
| LANG=italiano | język tekstu po nim (it, fr, deutsch...) |
| VOICE=it-female | głos z ustawień: jego język i płeć |
| CHARSET=utf-8 | kodowanie tekstu: utf-8, latin1, latin2, greek |
| EFFECT=robot | efekt dla tekstu po nim |
| COMMANDS=ON | `\robot`, `\italiano`... w tekście to polecenia (niżej) |

Tekst w UTF-8 jest rozpoznawany sam. Język, który nie jest zainstalowany,
lub nieznany efekt: tekst jest wypowiadany po angielsku lub bez efektu, z
kodem powrotu 5.

## Polecenia w tekście {#commands}

Tekst może w trakcie zmieniać efekt, głos i język. W oknie Say polecenia
wpisuje się tak, jak pokazano tutaj; programy zapisują przed ukośnikiem
wstecznym znak 7F (szesnastkowo).

```
\robot \retro \alien \elvish \warrior
\grave \monday \rockstar \child
           efekt, od tego miejsca
\none      bez efektu
\female \male
           głos kobiety lub mężczyzny, od tego miejsca
\default   znowu efekt i głos
\italiano  język, od tego miejsca
           (\english, \deutsch... w tekście)
\{ ... \}  tylko część między nimi
```

Przykład: `Cześć \robot jestem robotem \default a teraz już nie.`

W edytorze tekstu nie da się wpisać znaku 7F. Aby użyć poleceń w pliku,
zapisanych tak jak wyżej, każ Say lub SPEAK: je czytać:

```
Say COMMANDS=ON -x story.txt
Type story.txt TO SPEAK:opt/c1
```

Bez COMMANDS=ON lub c1 ukośnik wsteczny jest tekstem, jak w oryginalnym
Say, więc stare teksty są czytane jak dawniej. Ukośnik wsteczny przed
jakimkolwiek innym słowem zawsze pozostaje tekstem.

Języki działają w tekstach, nie w fonemach: fonemy narrator.device są
zawsze wypowiadane głosem angielskim. Efekty działają w obu.

## Fonemy narrator.device {#narrator-phonemes}

Fonemy narratora Amigi, takie, jakie programy wysyłają do narrator.device i
jakie pokazuje Say. Zawsze wypowiada je głos angielski. Spacje oddzielają
słowa. Przykłady to słowa angielskie.

```
Samogłoski
IY beet   IH bit    EH bet    AE bat
AA hot    AH but    AO bought OH border
UH book   UW boot   ER bird   AX about
IX roses  EY bait   AY bite   OY boy
AW bout   OW boat
Samogłoska i spółgłoska
IL UL bottle  IM UM bottom  IN UN button
Spółgłoski
B  bad    D  dog    G  go     P  pin
T  ten    K  kit    F  fat    V  van
TH thin   DH this   S  sun    Z  zoo
SH shoe   ZH vision /H hat    /C loch
CH chin   J  jam    M  man    N  no
NX sing   L  let    R  red    W  wet
WH why    Y  yes
Specjalne
DX krótkie T (butter)   LX L po samogłosce
RX R po samogłosce      Q  zwarcie krtaniowe
QX chwila ciszy
```

**Akcent**: cyfra po samogłosce, LX lub RX: 1-2 słaby, 3-6 zwykły, 7-9
mocny.

**Interpunkcja**: spacja między słowami, `-` krótka pauza, przecinek
pauza, `.` lub `#` koniec zdania, `?` pytanie.

Przykład: `/HEH4LOW, AY4 AEM BAE1KTUWSEY4.`

## Fonemy espeak-ng {#espeak-phonemes}

W tekście fonemy espeak-ng między `[[` i `]]` są wypowiadane jako fonemy
języka tekstu. Kilka często używanych:

```
a e i o u  samogłoski  @  słaba samogłoska
:  długa (i: długie i)  '  akcent po nim
,  słabszy akcent      _  krótka pauza
tS czas   dZ dżem     S  szum   Z  żaba
T  thin   D  this     N  bank   j  jak
```

Przykład: `Say To jest [[k'Ot]].`

Każdy język ma własne symbole: zobacz docs/phonemes.md w dokumentacji
espeak-ng, na GitHubie.

## Efekty {#effects}

Efekt zmienia głos programów, które używają głosu z ustawień. Programy,
które wybierają własny głos, zachowują go; robotyczny głos starych
programów (Say -r, AMOS, SayToy...) ma zawsze efekt Robot.

| Efekt | Polecenie | Głos |
|---|---|---|
| Robot | robot | jeden ton i niski pomruk: maszyna |
| Retro | retro | chropawy, jak wczesne układy mowy |
| Kosmita | alien | wysoki, mały i brzęczący |
| Elficki | elvish | lekki i zwiewny, w sali |
| Wojownik | warrior | niski, szorstki, głośny, słowa ucięte |
| Zza grobu | grave | bardzo niski i powolny, dyszący, daleki |
| Poniedziałkowy poranek | monday | powolny, płaski, senny, lekka chrypka |
| Gwiazda rocka | rockstar | szeroka melodia, ochrypły |
| Dziecko | child | chłopiec lub dziewczynka |

Retro, Elficki, Zza grobu, Poniedziałkowy poranek i Gwiazda rocka używają
powolnych części espeak-ng. BackToSay korzysta z nich tylko wtedy, gdy
zmierzył, że Amiga nadal nadąża z mową, i nigdy w pierwszej sekundzie po
ponownym uruchomieniu; w przeciwnym razie brzmią nieco prościej.

## Języki {#languages}

BackToSay mówi po angielsku, włosku, francusku, niemiecku, hiszpańsku,
grecku i polsku. Każdy język to pakiet w LIBS:BackToSay/Languages/ ze
słownikiem w LIBS:BackToSay/espeak-ng-data/; instalator instaluje te, które
wybierzesz. Język, który nie jest zainstalowany, jest wypowiadany po
angielsku.

Stare programy, które wysyłają tekst przez translator.library, czytają go w
języku głosu z ustawień, z jego własnym brzmieniem: dla tekstów po
angielsku wybierz głos angielski. Przy włączonym "Rozpoznaj język tekstu"
tekst, który jest wyraźnie w innym zainstalowanym języku, jest czytany
głosem tego języka. Programy, które wysyłają własne fonemy, mówią je po
angielsku.

Język okien pochodzi z ustawień Locale; język głosu nigdy go nie zmienia.

## Ustawienia {#prefs}

SYS:Prefs/BackToSay ustawia głos programów, które same go nie wybierają.
Większość programów taka jest, Say bez opcji też: zostawiają fabryczne
tempo, wysokość i płeć narratora.

- **Głos**: język oraz męski lub żeński. "Język systemu" to pierwszy język z
  ustawień Locale, którym mówi BackToSay.
- **Tempo** i **Wysokość**: każdy głos ma własne. **Własna** daje wysokość
  samego głosu, inną dla męskiego i żeńskiego.
- **Efekt**: zobacz [Efekty](#effects).
- **Głośność**: część głośności, o którą prosi każdy program.
- **Wyjście**, tylko AmigaOS 3: **AHI**, domyślnie, albo **audio.device
  (Paula)**, układ dźwiękowy Amigi, 8 bitów, także bez AHI. Z audio.device
  głos zajmuje kanały, o które prosi każdy program, a pozostałe zostawia
  programom, które grają na nich muzykę; gdy gra zajmuje wszystkie cztery,
  program, który mówi, dostaje błąd i milczy.
- **Jednostka AHI**: jednostka, do której idzie głos; ustawienia AHI
  mówią, jakiej karty dźwiękowej i trybu używa każda jednostka.
- **Programy z głosem fabrycznym używają tego**: gdy wyłączone, te programy
  zachowują fabryczny głos narrator.device.
- **Rozpoznaj język tekstu**: zobacz [Języki](#languages).
- **Odsłuchaj** wypowiada pokazany tekst z tymi ustawieniami, przed Użyj
  lub Zapisz. Pod nim pojawia się ostrzeżenie, gdy trzeba: głos zajmuje
  ponad 80% procesora tej Amigi, jak zmierzył BackToSay podczas mówienia, i
  może się czasem przerywać; albo wybrany efekt brzmi tu prościej.
- **Zapisz** zachowuje ustawienia po ponownym uruchomieniu, **Użyj** do
  tego czasu, **Zastosuj** używa ich i zostawia okno otwarte, **Anuluj**
  przywraca to, co było wcześniej.

Zmiana działa od następnego zdania: nie trzeba uruchamiać ponownie.

Ustawienia to plik tekstowy ENV:BackToSay/BackToSay.prefs (ENVARC: po
Zapisz), z liniami takimi jak `VOICE=it-female`, `RATE.it-female=170`,
`PITCH.it-female=NATURAL`, `VOLUME=80`, `AHIUNIT=0`, `EFFECT=robot`,
`OUTPUT=AUDIO.DEVICE`.

## SPEAK: {#speak}

To, co zapisuje się do SPEAK:, jest wypowiadane, zdanie po zdaniu:

```
Echo >SPEAK: "Hello"
Type ReadMe.txt TO SPEAK:
```

Opcje podaje się w nazwie, po opt/: `SPEAK:opt/f/s160/p100`

| Opcja | Znaczenie |
|---|---|
| m f r n | męski, żeński, robot, naturalny |
| s40 do s400 | tempo |
| p65 do p320 | wysokość |
| lit | język tekstu (lit, ldeutsch, lfr...) |
| d1 | znak nowej linii kończy zdanie (d0, domyślnie: to spacja) |
| o1 | linia zaczynająca się od opt/ zmienia opcje |
| a1 | tekst to fonemy |
| c1 | `\robot`, `\italiano`... w tekście to polecenia |

Bez l językiem jest język głosu albo ten rozpoznany. O c1 zobacz
[Polecenia w tekście](#commands).

## Dla programistów {#programmers}

Jednostka 0 narrator.device, translator.library i Say działają jak
oryginały z Workbencha 1.3 i 2.0, których w Workbenchu 3.0 już nie ma: te
same żądania, wartości, kody błędów, opcje i zależności czasowe.

Jednostka 1 narrator.device przyjmuje tekst zamiast fonemów, wraz z
językiem: żądanie to struct bts_narrator_rb, w
Developer/include/devices/narrator_bts.h z archiwum. Język, który nie jest
zainstalowany, jest wypowiadany po angielsku.

translator.library ma też funkcje z wersji 42 i 43 Francesco Devitta:
SetAccent("italiano") i TranslateAs() wybierają język, a polecenia z
[Polecenia w tekście](#commands), ze znakiem 7F przed nimi, zmieniają go
wewnątrz tekstu. Nazwy akcentów Devitta są rozumiane; jego pliki .accent
nie są potrzebne.

## Gdy coś idzie źle {#log}

- **Brak dźwięku**: sprawdź, czy AHI jest zainstalowane i czy jego jednostka
  0 (lub wybrana w ustawieniach) ma kartę dźwiękową i tryb. Na AmigaOS 3
  bez AHI wybierz audio.device jako Wyjście.
- **Powolny głos, przerwy**: procesor jest za wolny dla tego głosu lub
  efektu; wybierz brak efektu albo prostszy.
- **Dziennik debugowania**: otwórz ustawienia, włącz "Zapisuj dziennik
  debugowania", potem Użyj. BackToSay zapisuje to, co się dzieje, do
  RAM:BackToSay.log albo do podanego tam pliku; RAM: ginie przy ponownym
  uruchomieniu, więc aby uchwycić zawieszenie, zapisuj na dysk. Powtórz to,
  co poszło źle, i wyślij ten plik. "Także wypowiadane teksty" dodaje też
  teksty; bez tego dziennik ma tylko ich długość, bo mogą być prywatne.
  Ponowne uruchomienie wyłącza dziennik.

Przysyłaj zgłoszenia z informacją o Amidze, procesorze, wersji systemu,
wersji AHI, o tym, co było robione, i jeśli możesz, z dziennikiem
debugowania.

## Licencja i podziękowania {#license}

BackToSay to wolne oprogramowanie na licencji GNU General Public License,
wersja 3 lub późniejsza, bez żadnej gwarancji: zobacz COPYING. Okna mogą
używać MUI na zasadzie wyjątku z COPYING.MUI. Źródła, razem z espeak-ng,
są na https://github.com/VagaPPC/BackToSay

Głos to espeak-ng, okna to MUI, dźwięk to AHI. Okno "O programie" w Say i w
ustawieniach zawiera adres e-mail autora i stronę do datków (otwiera je
OpenURL), Special Boing Thanks oraz Autorów: programy, na których powstał
BackToSay, i licencję.
