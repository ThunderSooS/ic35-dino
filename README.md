# IC35 Dino

Chrome-Dino-Spiel (T-Rex Runner) für den **Siemens IC35 „The Unifier“**.

Status: Planung. Es gibt noch keinen lauffähigen Code.

## Zielgerät

| | |
|---|---|
| CPU | Z80, knapp 10 MHz |
| RAM | 1 MB (aufgeteilt auf verschiedene Funktionen) |
| Display | 240x160 Pixel, monochrom, ohne Beleuchtung |
| Speicher | 2 MMC-Slots |
| Eingabe | physische Tastatur |

## Plan

1. IC35 Developers Toolkit (SDK v1.48/v1.49, braucht Visual C++ 6.0 oder neuer) und SDK-Guide besorgen und lesen: https://archive.org/details/ic-35-sdk-v-1.48
2. Herausfinden, wie eigene Anwendungen gebaut und aufs Gerät gebracht werden (Sync-Station oder MMC).
3. Sprites als 1-Bit-Grafik anlegen (Dino laufend/duckend/tot, Kaktus klein/groß, Vogel, Boden, Wolke).
4. Spielschleife: Springen, Ducken, Hindernisse, Geschwindigkeit steigt, Punktezähler, Highscore.
5. Auf echter Hardware testen.

## Steuerung (geplant)

- Leertaste oder Pfeil hoch: springen
- Pfeil runter: ducken

## Ordner

- `src/` Spielcode
- `assets/` Sprites und Rohgrafiken
- `docs/` Notizen zu SDK und Hardware

## Verwandt

- [ic35sync](https://github.com/ThunderSooS/ic35sync): Synchronisation IC35 mit Thunderbird
