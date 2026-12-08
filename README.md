<h1 align="center">NEEDY STREAMER OVERLOAD for Nintendo DS</h1>

<p align="center">
  <img src="docs/abertura.gif" width="480" alt="Ame and KAngel on a pink Nintendo DS">
</p>

<p align="center">
  A project that started as a joke for my friend and became real!<br>
  The whole game, on your favorite handheld!
</p>

<p align="center"><sub>Unofficial fan port. Content warning: like the original game, it deals with suicide and self-harm.</sub></p>

---

## What's in it

All 24 endings, plus Happy End World and Comment te dire adieu. Every stream, every event, every
JINE conversation, the music video and the effects of every pill.

<p align="center">
  <img src="docs/finais.gif" width="300" alt="Ame's desktop and JINE">
  <img src="docs/lives.gif" width="300" alt="Collecting stream ideas">
  <img src="docs/cuide.gif" width="300" alt="Take good care of her">
</p>

## Languages

English, Japanese, Chinese (Simplified and Traditional), Korean, Spanish, Italian, German,
French, Russian and Vietnamese, all from the game. Brazilian Portuguese is
[Fepulo](https://fepulo.itch.io/)'s fan translation, included with permission.
The music video has subtitles too, and you pick them in the setup.

<p align="center">
  <img src="docs/linguas.gif" width="300" alt="Language select screen">
  <img src="docs/letra.gif" width="300" alt="Music video with lyrics">
</p>

## How to play

You need NEEDY STREAMER OVERLOAD on Steam (Windows). This repository has **nothing** from the
game: the setup reads your copy and builds the ROM on your computer.

1. Download `NGO_DS_setup.zip` from [Releases](../../releases) and extract it.
2. Open `NGO_DS_setup.exe` inside the folder. It finds the game folder by itself (or you point to it), and takes about 5 to 10 minutes.
3. Copy `NGO_DS.nds` to wherever you play.

<p align="center"><img src="docs/setup.png" width="560" alt="The setup window"></p>

One ROM works everywhere:

- **DS, DS Lite, DSi or 3DS** with a flashcart (R4, DS Pico, Acekard...) or TWiLight Menu++. Saves go to the memory card.
- **melonDS** (PC or Android). Saves go to the save chip, or to its SD card if DLDI is on.
- **DeSmuME** and other emulators. Saves go to the save chip, next to the ROM.

Tested on a DS Lite with DS Pico, melonDS (PC and Android), DeSmuME, and through TWiLight Menu++
and akmenu-next. Not tested yet on a real DSi or 3DS: if you try it, let me know how it went.

## Building from source

The port is written in C with [BlocksDS](https://codeberg.org/blocksds/sdk). This repository has
the port's own code in `ngo/`. The generators that turn your copy of the game into the ROM data
are not here: they ship inside the setup, which runs them and then compiles the ROM.
Heads up: the code, comments and file names are in Portuguese.

The setup is a Python program, and `NGO_DS_setup.exe` is the official Python launcher
(`pythonw.exe`, signed by the Python Software Foundation) under another name. That is why it has
the Python icon. Everything else it runs (the compiler, ffmpeg, the setup scripts) is in the same
folder, in plain sight. Here is the current version on VirusTotal:

<p align="center"><a href="https://www.virustotal.com/gui/file/50cda5a0e94d96ea7f5a42155302a6fa089c5481f90f77228dc181f7fed7116f"><img src="docs/virustotal.png" width="720" alt="VirusTotal: NGO_DS_setup.zip, 0 of 51"></a></p>

SHA-256 of `NGO_DS_setup.zip`: `50cda5a0e94d96ea7f5a42155302a6fa089c5481f90f77228dc181f7fed7116f`

The small update package used by "Check for updates":

<p align="center"><a href="https://www.virustotal.com/gui/file/8866d24ce51a69166ae7134215f87eba3acd691534870f3ff6ab30b5b03f45b8"><img src="docs/virustotal_update.png" width="720" alt="VirusTotal: NGO_DS_update.zip, 0 of 66"></a></p>

SHA-256 of `NGO_DS_update.zip`: `8866d24ce51a69166ae7134215f87eba3acd691534870f3ff6ab30b5b03f45b8`

## Credits

- Nintendo DS port: tonbarbos (code assisted by an LLM)
- Button icons: [@alludrawz](https://www.instagram.com/alludrawz/)
- Brazilian Portuguese translation: [Fepulo](https://fepulo.itch.io/)
- Korean and Vietnamese fonts: Galmuri9 and Galmuri7 by Lee Minseo (SIL Open Font License 1.1)
- Flags: Terrabandiere (CC0) and Pixel Country Flags

NEEDY STREAMER OVERLOAD is by xemono and WSS playpark. Original concept and scenario: Nyalra.
Direction, design and development: kinakobooster. Pixel art: nen_ai. Character design: Ohisashiburi.
Music: Aiobahn. Sound effects: peposoft. Producer: Daichi Saito. The game, its art, music and
text belong to them. If you like this, buy the game.

Licenses for everything the setup bundles are in `tools/setup/LICENSES.txt`.
