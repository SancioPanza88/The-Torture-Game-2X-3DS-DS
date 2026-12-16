# The Torture Game 2X – Nintendo 3DS e Nintendo DS / DSi

Port non ufficiali di *The Torture Game 2X* (gioco per PC) per le console portatili Nintendo, a 60 fps.

> **Contenuto per adulti:** violenza e sangue in stile cartone.

| Cartella | Console | File da installare |
|---|---|---|
| [`3DS/`](3DS) | 3DS, 2DS, New 3DS, New 2DS XL | `TortureGame2X_3DS.cia` |
| [`DS/`](DS) | DS, DS Lite, DSi, DSi XL | `TortureGame2X_DS.nds` |

In ogni cartella c'è anche `sorgenti/` con il codice.

## Installazione

**3DS:** serve una console con custom firmware. Copia il file `.cia` sulla SD e installalo con FBI.

**DS / DSi:** copia il file `.nds` sulla SD e avvialo con TWiLight Menu++ (DSi) o con una flashcard (DS). Lo stesso file va bene per tutte le console.

## Come si gioca

Sullo schermo inferiore c'è la stanza: tocca con il pennino per usare lo strumento. Sullo schermo superiore c'è il primo piano con la barra della vita. Gli strumenti sono 19: mano, corda, armi da fuoco, lame, motosega, spuntoni, sparapunti, siringhe, vernici e spugna.

| Comando | Azione |
|---|---|
| Pennino | Usa lo strumento |
| X, o icona in basso a sinistra | Tutti gli strumenti |
| B, o icona in basso a destra | Mano / ultimo strumento |
| L / R, croce sinistra / destra | Cambia strumento |
| A o R mentre trascini con la mano | Pianta un chiodo |
| Croce su / giù | Lunghezza della corda o colore |
| Y | Zoom dello schermo superiore |
| START | Pausa, nuova vittima, audio, lingua |
| SELECT | Mostra gli fps |

Lingue: italiano e inglese.

## Screenshot

**3DS**

![Versione 3DS](screenshot/3DS.png)

**DS**

![Versione DS](screenshot/DS.png)

## Note

- Le due versioni sono state provate in emulatore (Azahar per 3DS, melonDS per DS).
- Al primo avvio la versione 3DS può metterci qualche secondo a partire.
- I sorgenti 3DS hanno la stessa interfaccia del `.cia`, ma caricano i dati dalla RomFS per avviarsi più in fretta: compilandoli si ottiene un file leggermente diverso.

## Compilare

- **3DS** (`3DS/sorgenti`): libctru, citro3d, Box2D 2.4.1, makerom. `make`, poi `cia/build.sh`.
- **DS** (`DS/sorgenti`): [BlocksDS](https://blocksds.skylyrac.net/). `make`.

I percorsi della toolchain nei `Makefile` e in `cia/build.sh` vanno adattati al proprio computer.

## Crediti

Il gioco originale, la grafica, i suoni e il nome appartengono ai rispettivi autori. Questo è un progetto amatoriale senza scopo di lucro, non affiliato a loro né a Nintendo.
