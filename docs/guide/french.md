# BackToSay

Un narrator.device, une translator.library, un Say et un SPEAK: libres pour
AmigaOS 3, AmigaOS 4 et MorphOS, basés sur espeak-ng. Les anciens programmes
qui parlent avec le narrator de l'Amiga (AMOS, Wordworth, SayToy, les
scripts qui utilisent Say) continuent de fonctionner sans changement, avec
une voix nouvelle, en anglais, italien, français, allemand, espagnol, grec
ou polonais.

Ceci est le manuel de tout le paquet. La fenêtre d'aide de Say résume la
partie qui le concerne ; le menu Guide de Say et des préférences ouvre ce
manuel.

Traduction de la version anglaise 45.0. Brouillon à relire.

## Ce qu'il faut {#needs}

- Un 68020 ou mieux. Un FPU le rend plus rapide. Un 68060, une Vampire ou
  un PiStorm parlent à l'aise ; un 68020 ou un 68030 parlent aussi, mais la
  voix prend presque tout le processeur pendant qu'elle parle.
- AmigaOS 3.0 ou plus récent. Ou AmigaOS 4.1, ou MorphOS 3.19 ou plus
  récent, avec des fichiers natifs pour le PowerPC ; les anciens programmes
  68k parlent à travers eux, sous l'émulateur comme toujours.
- AHI, avec son unité 0 réglée dans les préférences d'AHI. Une autre unité
  peut être choisie dans les préférences de BackToSay. Sur AmigaOS 3,
  BackToSay peut aussi parler sans AHI, par audio.device, la puce son de
  l'Amiga : l'installateur le choisit quand AHI manque, et le propose quand
  l'unité 0 d'AHI ne s'ouvre pas.
- MUI 3.8 ou plus récent pour la fenêtre de Say et pour les préférences.
  Les anciens programmes, SPEAK: et Say depuis le Shell parlent sans MUI.
- Environ 2 Mo de mémoire libre pendant qu'il parle, un peu plus pour une
  langue avec un grand dictionnaire.
- L'Installer 43 de Commodore dans C:, pour l'installation. AmigaOS 4 et
  MorphOS ont leur propre Installer.

## Installer et désinstaller {#install}

Double-cliquez sur Install-BackToSay. Il copie :

- DEVS:narrator.device, LIBS:translator.library et LIBS:backtosay.library,
  la version pour FPU quand l'Amiga en a un ;
- LIBS:BackToSay/, les données de voix des langues choisies ;
- SYS:Utilities/Say, L:speak-handler et DEVS:DOSDrivers/SPEAK ;
- SYS:Prefs/BackToSay, ses traductions dans LOCALE:Catalogs/ et ce manuel
  dans HELP:.

Sur AmigaOS 4 et MorphOS, les mêmes emplacements reçoivent les fichiers
natifs, et le manuel va aussi dans SYS:Documentation/BackToSay (AmigaOS 4)
ou SYS:Docs/BackToSay (MorphOS).

Il demande quelles langues installer : chacune apporte sa voix, ce manuel
et les fenêtres dans cette langue. L'anglais, la langue des préférences
Locale et celles d'une installation précédente sont déjà cochés. La voix
anglaise est toujours installée, car les anciens programmes parlent
anglais ; le manuel anglais seulement si l'anglais est coché. Relancez-le
pour ajouter ou retirer des langues.

La première fois, le narrator.device, la translator.library, Say et SPEAK:
d'origine sont conservés dans SYS:Storage/BackToSay-originals/. Redémarrez
l'Amiga après l'installation.

Pour retirer BackToSay, relancez Install-BackToSay et choisissez "Uninstall
BackToSay" : il enlève tout et remet les fichiers d'origine. Redémarrez
ensuite l'Amiga.

## La fenêtre de Say {#say}

Say ouvre sa fenêtre quand il est lancé depuis le Workbench, ou depuis le
Shell sans texte.

- **Texte** : tapez un texte et appuyez sur Entrée ou Parler. Ses phonèmes
  apparaissent dessous, dans **Phonèmes**.
- **Phonèmes** : modifiez-les et appuyez sur Entrée ou Parler pour les
  entendre tels qu'ils sont écrits. Des phonèmes écrits à la main, ou avec
  un texte vide, passent avant le texte ; si vous tapez de nouveau dans le
  texte, Parler dit le texte.
- **Le texte est en phonèmes** : le champ du texte lui-même est prononcé
  comme des phonèmes de narrator.device, pour les essayer.
- **Voix des préférences** : activée, Say parle comme la plupart des
  programmes, avec la voix et l'effet des préférences ; désactivée, avec la
  voix, le débit et la hauteur choisis dans la fenêtre.
- **Effet** : écrit une commande comme `\robot` là où se trouve le curseur,
  dans le texte ou dans les phonèmes ; à partir de là, le texte est dit avec
  cet effet. Le tourner encore change cette même commande ; "Aucune
  commande" l'enlève. Voir [Commandes dans le texte](#commands).
- **Arrêter** interrompt la parole.
- **Aide**, ou la touche Help, ouvre une fenêtre avec un résumé de ce
  manuel : l'usage de Say, les commandes et les phonèmes.
- **Préférences** ouvre les préférences de BackToSay.

Un fichier texte déposé sur la fenêtre est lu : pendant la lecture, le champ
du texte montre la phrase en cours, puis reprend ce que vous aviez écrit
quand le fichier se termine ou quand vous appuyez sur Arrêter. Say peut
aussi être l'outil par défaut des icônes de texte. La bouche bouge avec la
parole. Dans un émulateur comme Amiberry, elle peut être en retard sur la
voix : l'émulateur ne peut pas toujours donner à la fenêtre le temps qu'il
lui faut.

## Say depuis le Shell {#say-shell}

```
Say [-m|-f] [-r|-n] [-s<speed>] [-p<pitch>] [-x <file>] [text]
```

Les options du Say d'origine :

| Option | Signification |
|---|---|
| -m, -f | masculine, féminine |
| -r, -n | robot, naturelle |
| de -s40 à -s400 | débit, le nombre juste après la lettre |
| de -p65 à -p320 | hauteur |
| -x file | un fichier à lire |

Une option vaut à partir de l'endroit où elle est écrite : `Say hello -f
there` dit "there" avec une voix féminine. Sans texte, Say lit un pipe ou un
fichier redirigé (`Say <file`) ; depuis un Shell interactif, et depuis le
Workbench, il ouvre sa fenêtre. Ctrl-C l'arrête.

BackToSay ajoute cinq mots-clés :

| Mot-clé | Signification |
|---|---|
| LANG=italiano | la langue du texte qui suit (it, fr, deutsch...) |
| VOICE=it-female | une voix des préférences : sa langue et son sexe |
| CHARSET=utf-8 | le jeu du texte : utf-8, latin1, latin2, greek |
| EFFECT=robot | l'effet du texte qui suit |
| COMMANDS=ON | `\robot`, `\italiano`... sont des commandes (voir plus bas) |

Un texte en UTF-8 est reconnu tout seul. Une langue qui n'est pas installée,
ou un effet inconnu, est prononcé en anglais ou sans l'effet, avec le code
de retour 5.

## Commandes dans le texte {#commands}

Un texte peut changer l'effet, la voix et la langue en cours de route. Dans
la fenêtre de Say, les commandes se tapent comme elles sont montrées ici ;
les programmes écrivent le caractère 7F (hexadécimal) avant la barre oblique
inverse.

```
\robot \retro \alien \elvish \warrior
\grave \monday \rockstar \child
           un effet, à partir de là
\none      aucun effet
\female \male
           une voix de femme ou d'homme, à partir de là
\default   l'effet et la voix de nouveau
\italiano  une langue, à partir de là
           (\english, \deutsch... dans le texte)
\{ ... \}  seulement la partie entre les deux
```

Exemple : `Bonjour \robot je suis un robot \default et maintenant non.`

Dans un éditeur de texte, on ne peut pas taper le caractère 7F. Pour
utiliser les commandes dans un fichier, écrites comme ci-dessus, demandez à
Say ou à SPEAK: de les lire :

```
Say COMMANDS=ON -x story.txt
Type story.txt TO SPEAK:opt/c1
```

Sans COMMANDS=ON ni c1, une barre oblique inverse est du texte, comme avec
le Say d'origine : les anciens textes sont donc lus comme avant. Une barre
oblique inverse devant tout autre mot reste du texte dans tous les cas.

Les langues fonctionnent dans les textes, pas dans les phonèmes : les
phonèmes de narrator.device sont toujours dits par une voix anglaise. Les
effets fonctionnent dans les deux.

## Phonèmes de narrator.device {#narrator-phonemes}

Les phonèmes du narrator de l'Amiga, tels que les programmes les envoient à
narrator.device et tels que Say les montre. Ils sont toujours dits par une
voix anglaise. Des espaces séparent les mots. Les exemples sont des mots
anglais.

```
Voyelles
IY beet   IH bit    EH bet    AE bat
AA hot    AH but    AO bought OH border
UH book   UW boot   ER bird   AX about
IX roses  EY bait   AY bite   OY boy
AW bout   OW boat
Voyelle et consonne
IL UL bottle  IM UM bottom  IN UN button
Consonnes
B  bad    D  dog    G  go     P  pin
T  ten    K  kit    F  fat    V  van
TH thin   DH this   S  sun    Z  zoo
SH shoe   ZH vision /H hat    /C loch
CH chin   J  jam    M  man    N  no
NX sing   L  let    R  red    W  wet
WH why    Y  yes
Spéciaux
DX T bref (butter)     LX L après une voyelle
RX R après une voyelle Q  coup de glotte
QX un instant de silence
```

**Accent tonique** : un chiffre après une voyelle, LX ou RX : 1-2 faible,
3-6 normal, 7-9 fort.

**Ponctuation** : une espace entre les mots, `-` une courte pause, une
virgule une pause, `.` ou `#` la fin d'une phrase, `?` une question.

Exemple : `/HEH4LOW, AY4 AEM BAE1KTUWSEY4.`

## Phonèmes d'espeak-ng {#espeak-phonemes}

Dans un texte, les phonèmes d'espeak-ng entre `[[` et `]]` sont dits comme
des phonèmes de la langue du texte. Quelques-uns des plus courants :

```
a e i o u  voyelles    @  voyelle faible
:  long (i: pire)      '  accent après
,  accent faible       _  courte pause
tS tchèque   dZ djinn    S  chat   Z  jour
T  thin      D  this     N  ring   j  yeux
```

Exemple : `Disons [[bO~Z'ur]] à tous.`

Chaque langue a ses propres symboles : voir docs/phonemes.md dans la
documentation d'espeak-ng, sur GitHub.

## Effets {#effects}

L'effet change la voix des programmes qui utilisent la voix des
préférences. Les programmes qui choisissent leur propre voix la gardent ; la
voix robotique des anciens programmes (Say -r, AMOS, SayToy...) a toujours
l'effet Robot.

| Effet | Commande | La voix |
|---|---|---|
| Robot | robot | un seul ton, un bourdonnement grave : machine |
| Rétro | retro | rude, comme les premières puces vocales |
| Extraterrestre | alien | aiguë, petite et bourdonnante |
| Elfique | elvish | légère et aérienne, dans une salle |
| Guerrier | warrior | grave, rauque, forte, mots coupés net |
| D'outre-tombe | grave | très grave et lente, qui respire, lointaine |
| Lundi matin | monday | lente, plate, endormie, un peu enrouée |
| Rock star | rockstar | une large mélodie, enrouée |
| Enfant | child | garçon ou fille, selon la voix |

Rétro, Elfique, D'outre-tombe, Lundi matin et Rock star utilisent les
parties lentes d'espeak-ng. BackToSay ne les utilise que lorsqu'il a mesuré
que l'Amiga parle encore à temps avec elles, et jamais dans la première
seconde après un redémarrage ; sinon, ils sont un peu plus simples.

## Langues {#languages}

BackToSay parle anglais, italien, français, allemand, espagnol, grec et
polonais. Chaque langue est un paquet dans LIBS:BackToSay/Languages/ avec
son dictionnaire dans LIBS:BackToSay/espeak-ng-data/ ; l'installateur
installe celles que vous choisissez. Une langue qui n'est pas installée est
prononcée en anglais.

Les anciens programmes qui envoient du texte par translator.library le
lisent dans la langue de la voix des préférences, avec ses sons : choisissez
une voix anglaise pour les textes en anglais. Avec "Reconnaître la langue du
texte" activé, un texte clairement dans une autre langue installée est lu
avec la voix de cette langue. Les programmes qui envoient leurs propres
phonèmes les font dire en anglais.

La langue des fenêtres vient des préférences Locale ; la langue de la voix
ne la change jamais.

## Les préférences {#prefs}

SYS:Prefs/BackToSay règle la voix des programmes qui n'en choisissent
jamais. La plupart des programmes sont ainsi, et aussi Say sans options :
ils gardent le débit, la hauteur et le sexe d'usine du narrator.

- **Voix** : une langue, masculine ou féminine. "Langue du système" est la
  première langue des préférences Locale que BackToSay parle.
- **Débit** et **Hauteur** : chaque voix garde les siens. **Propre** donne
  la hauteur de la voix elle-même, différente pour masculine et féminine.
- **Effet** : voir [Effets](#effects).
- **Volume** : une part du volume demandé par chaque programme.
- **Sortie**, seulement sur AmigaOS 3 : **AHI**, par défaut, ou
  **audio.device (Paula)**, la puce son de l'Amiga, 8 bits, même sans AHI.
  Avec audio.device, la voix prend les canaux que chaque programme demande
  et laisse les autres aux programmes qui y jouent de la musique ; tant
  qu'un jeu tient les quatre, le programme qui parle reçoit une erreur et
  reste muet.
- **Unité AHI** : l'unité où va la voix ; les préférences d'AHI disent
  quelle carte son et quel mode chaque unité utilise.
- **Les programmes avec la voix d'usine utilisent celle-ci** : désactivé,
  ces programmes gardent la voix d'usine de narrator.device.
- **Reconnaître la langue du texte** : voir [Langues](#languages).
- **Essayer** dit le texte montré avec ces réglages, avant Utiliser ou
  Sauver. Dessous, un avertissement apparaît quand il le faut : la voix
  prend plus de 80% du processeur sur cet Amiga, d'après la mesure de
  BackToSay pendant qu'il parlait, et peut s'arrêter parfois ; ou l'effet
  choisi est ici un peu plus simple.
- **Sauver** garde les réglages après un redémarrage, **Utiliser** jusque
  là, **Appliquer** les utilise et garde la fenêtre ouverte, **Annuler**
  remet ceux d'avant.

Un changement compte dès la phrase suivante : pas besoin de redémarrer.

Les réglages sont un fichier texte, ENV:BackToSay/BackToSay.prefs (ENVARC:
pour Sauver), avec des lignes comme `VOICE=it-female`,
`RATE.it-female=170`, `PITCH.it-female=NATURAL`, `VOLUME=80`, `AHIUNIT=0`,
`EFFECT=robot`, `OUTPUT=AUDIO.DEVICE`.

## SPEAK: {#speak}

Ce qui est écrit dans SPEAK: est prononcé, une phrase à la fois :

```
Echo >SPEAK: "Hello"
Type ReadMe.txt TO SPEAK:
```

Les options vont dans le nom, après opt/ : `SPEAK:opt/f/s160/p100`

| Option | Signification |
|---|---|
| m f r n | masculine, féminine, robot, naturelle |
| de s40 à s400 | débit |
| de p65 à p320 | hauteur |
| lit | la langue du texte (lit, ldeutsch, lfr...) |
| d1 | un saut de ligne finit la phrase (d0, défaut : espace) |
| o1 | une ligne qui commence par opt/ change les options |
| a1 | le texte est en phonèmes |
| c1 | `\robot`, `\italiano`... dans le texte sont des commandes |

Sans l, la langue est celle de la voix, ou celle reconnue. Pour c1, voir
[Commandes dans le texte](#commands).

## Pour les programmeurs {#programmers}

L'unité 0 de narrator.device, la translator.library et Say fonctionnent
comme les originaux du Workbench 1.3 et 2.0, que le Workbench 3.0 n'a plus :
mêmes requêtes, valeurs, codes d'erreur, options et temps.

L'unité 1 de narrator.device prend du texte au lieu de phonèmes, avec sa
langue : la requête est struct bts_narrator_rb, dans
Developer/include/devices/narrator_bts.h de l'archive. Une langue qui n'est
pas installée est prononcée en anglais.

La translator.library a aussi les fonctions des versions 42 et 43 de
Francesco Devitt : SetAccent("italiano") et TranslateAs() choisissent une
langue, et les [Commandes dans le texte](#commands), précédées du caractère
7F, la changent à l'intérieur d'un texte. Les noms d'accents de Devitt sont
compris, et ses fichiers .accent ne sont pas nécessaires.

## Quand quelque chose ne va pas {#log}

- **Pas de son** : vérifiez qu'AHI est installé et que son unité 0 (ou
  l'unité choisie dans les préférences) a une carte son et un mode. Sur
  AmigaOS 3 sans AHI, choisissez audio.device comme Sortie.
- **Voix lente, trous** : le processeur est trop lent pour la voix ou pour
  l'effet ; choisissez aucun effet, ou un plus simple.
- **Le journal de débogage** : ouvrez les préférences, activez "Écrire le
  journal de débogage", puis Utiliser. BackToSay écrit ce qui se passe dans
  RAM:BackToSay.log, ou dans le fichier nommé là ; RAM: est perdu à un
  redémarrage, donc pour saisir un blocage, écrivez-le sur un disque. Refaites
  une fois ce qui n'allait pas, puis envoyez ce fichier. "Aussi les textes
  prononcés" y met aussi les textes ; sans cela, le journal n'a que leur
  longueur, car ils peuvent être privés. Un redémarrage coupe le journal.

Envoyez les rapports avec votre Amiga, le processeur, la version du système,
la version d'AHI, ce que vous avez fait et, si possible, le journal de
débogage.

## Licence et remerciements {#license}

BackToSay est un logiciel libre sous la GNU General Public License, version
3 ou ultérieure, sans aucune garantie : voir COPYING. Les fenêtres peuvent
utiliser MUI avec l'exception de COPYING.MUI. Les sources, espeak-ng
compris, sont sur https://github.com/VagaPPC/BackToSay

La voix est espeak-ng, les fenêtres sont MUI, le son est AHI. La fenêtre
À propos de Say et des préférences donne le mail de l'auteur et la page
pour les dons (OpenURL les ouvre), les Special Boing Thanks et les Crédits :
les programmes sur lesquels BackToSay est construit, et la licence.
