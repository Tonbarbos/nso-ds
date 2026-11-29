# NEEDY STREAMER OVERLOAD — Nintendo DS port (fan project)

An unofficial, non-commercial port of **NEEDY STREAMER OVERLOAD** to the Nintendo DS.
All 24 endings, plus Happy End World and Comment te dire adieu, are in.

**This repository does not contain the game.** The setup reads *your own* copy of
NEEDY STREAMER OVERLOAD (Steam) and builds the DS ROM on your computer. The game, its art,
music and text belong to its creators (xemono / WSS playpark). Please buy the game.

## How to play

1. Own and install NEEDY STREAMER OVERLOAD on Steam (Windows).
2. Download `NGO_DS_setup.exe` from the Releases page and run it.
3. Point it at the game folder (it usually finds it by itself), choose where to save,
   and optionally pick subtitles for the music video. It takes about 7–10 minutes.
4. You get **one ROM, `NGO_DS.nds`, for everything**:
   - a DS / DS Lite / DSi / 3DS with a flashcart (R4, DS Pico, Acekard…) or TWiLight Menu++ —
     saves go to the memory card;
   - melonDS (PC or Android) — saves go to the emulated save chip, or to its SD card if
     you turn DLDI on;
   - DeSmuME and other emulators — saves go to the emulated save chip.

The ROM is about 250 MB.

Tested on: DS Lite with DS Pico, melonDS (PC and Android), DeSmuME 0.9.13, and the
TWiLight Menu++ and akmenu-next menus. Not yet tested on a real DSi or 3DS — reports are
welcome.

## Languages

English, Japanese, Chinese (Simplified and Traditional), Korean, Spanish, Italian, German,
French, Russian, Vietnamese — all from the game — and Brazilian Portuguese (Fepulo's fan
translation, included with permission).

## Building from source

The port is written in C with [BlocksDS](https://codeberg.org/blocksds/sdk). The game data
is generated from the Steam install by the tools in `tools/` (`tools/monta_tudo.py` runs the
whole chain; `tools/setup/` is the setup itself). Then `make` in `ngo/`.

Note: the code, comments and file names are in **Portuguese**.

## Credits

- Nintendo DS port: tonbarbos
- Button icons: @alludrawz
- Portuguese translation: Fepulo
- Korean and Vietnamese fonts: Galmuri9 & Galmuri7 by Lee Minseo (SIL Open Font License 1.1)
- Flags: Terrabandiere (CC0) and Pixel Country Flags
- Original game: NEEDY STREAMER OVERLOAD — original concept and scenario by Nyalra; direction,
  design and development by kinakobooster; pixel art by nen_ai; character design by
  Ohisashiburi; music by Aiobahn; sound effects by peposoft; producer Daichi Saito.

Third-party licenses for what the setup bundles are in `tools/setup/LICENSES.txt`.
