# IC35 Dino

Chrome-Dino-Spiel als eigenstaendige `.APP` fuer den **Siemens IC35** (Z80, 240x160 monochrom), gebaut mit SDCC.

Status: **nicht am Geraet getestet.** Der Spielablauf ist am PC geprueft, ob die APP auf dem IC35 laeuft, ist offen.

## Grundlage

Das Projekt nutzt den Weg aus [ic35-viergewinnt](https://github.com/ThunderSooS/ic35-viergewinnt): APP-Header, Einsprung bei `0x4000`, Firmware-Aufrufe (`fw_clear`, `fw_text`, `fw_fill`, `fw_key`, `fw_poll`) und gemessene Tastencodes stammen von dort. Es werden keine proprietaeren SDK-Dateien verwendet.

## Steuerung

| Taste | Funktion |
|---|---|
| Pfeil hoch, Leertaste, Enter | Springen (und Spiel starten) |
| Pfeil runter | Ducken (in der Luft: schneller fallen) |
| `Q` | Beenden |

## Installation

1. Aus dem Tab *Actions* das Artefakt `IC35-DINO-APP` laden.
2. Organizer-Daten und Karteninhalt sichern.
3. `DINO.APP` nach `IC35\APP\DINO.APP` kopieren. Andere APPs nicht ueberschreiben.

## Bauen

- Test am PC: `gcc -std=c89 -Wall -Wextra -DDINO_TEST -o t tests/test_game.c && ./t`
- APP: `python3 tools/build_app.py` (braucht SDCC)

## Offen / am Geraet abstimmen

- `FRAME_DELAY`, `JUMP_V`, `GRAV` in `src/game.c`: Es gibt keinen bekannten Timer, das Tempo haengt von Zeichen- und Schleifenzeit ab.
- Grafik: Dino, Kakteen und Vogel sind aus Rechtecken zusammengesetzt (`fw_fill`).
- Pro Frame werden nur geaenderte Bereiche neu gezeichnet; Flackern ist am Geraet zu pruefen.
- `fw_poll` liefert Tastenereignisse, keinen gehaltenen Zustand. Ducken laeuft deshalb ca. 10 Frames pro Tastendruck.
- Zustand liegt komplett auf dem Stack (kein globaler RAM), wie bei Vier Gewinnt.
