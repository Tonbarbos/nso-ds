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

## Videos

<table align="center">
  <tr>
    <td align="center" width="50%">
      <a href="https://www.youtube.com/watch?v=lWIbysNGzQ0"><img src="https://i.ytimg.com/vi/lWIbysNGzQ0/maxresdefault.jpg" width="400" alt="Launch trailer on YouTube"></a><br>
      <a href="https://www.youtube.com/watch?v=lWIbysNGzQ0"><b>Launch trailer</b></a><br>
      <sub>1:41</sub>
    </td>
    <td align="center" width="50%">
      <a href="https://www.youtube.com/watch?v=JtWP2dP0AKI"><img src="https://i.ytimg.com/vi/JtWP2dP0AKI/maxresdefault.jpg" width="400" alt="All 26 endings showcase on YouTube"></a><br>
      <a href="https://www.youtube.com/watch?v=JtWP2dP0AKI"><b>All 26 endings showcase</b></a><br>
      <sub>1:07:57, with how to get each one. Full spoilers!</sub>
    </td>
  </tr>
</table>

## Running on real hardware

<table align="center">
  <tr>
    <td align="center">
      <img src="docs/dsi_xl.jpg" height="360" alt="The game running on a blue DSi XL, with a cat behind it"><br>
      <b>DSi XL</b><br>
      <sub>TWiLight Menu++</sub>
    </td>
    <td align="center">
      <img src="docs/ds_lite.jpg" height="360" alt="The game running on a black DS Lite"><br>
      <b>DS Lite</b><br>
      <sub>DS Pico</sub>
    </td>
  </tr>
</table>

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

You need NEEDY STREAMER OVERLOAD on Steam. This repository has **nothing** from the
game: the setup reads your copy and builds the ROM on your computer.

**Windows**

1. Download `NGO_DS_setup.zip` from [Releases](../../releases) and extract it.
2. Open `NGO_DS_setup.exe` inside the folder. It finds the game folder by itself (or you point to it), and takes about 5 to 10 minutes.
3. Copy `NGO_DS.nds` to wherever you play.

**Linux** (the game installed through Steam/Proton; no Wine needed)

1. Download `NGO_DS_setup_linux.tar.gz` from [Releases](../../releases) and extract it anywhere
   you can write to (it needs about 2 GB free while it works).
2. Run `NGO_DS_setup.sh`: double-click it and choose "Run", or from a terminal: `./NGO_DS_setup.sh`.
   It finds the game in the usual Steam folders, Flatpak included.
3. Copy `NGO_DS.nds` to wherever you play.

No window on Linux? The errors go to `setup_erro.txt`, in the setup folder. It also runs without
a window: `./NGO_DS_setup.sh --texto --jogo "<game folder>" --saida "<where to save the ROM>"`.

"Check for updates" works in both, with the same small update package.

<p align="center"><img src="docs/setup.png" width="560" alt="The setup window"></p>

One ROM works everywhere:

- **DS, DS Lite, DSi or 3DS** with a flashcart (R4, DS Pico, Acekard...) or TWiLight Menu++. Saves go to the memory card.
- **melonDS** (PC or Android). Saves go to the save chip, or to its SD card if DLDI is on.
- **DeSmuME** and other emulators. Saves go to the save chip, next to the ROM.

Tested on a DS Lite and a DSi XL with DS Pico, melonDS (PC and Android), DeSmuME, and through TWiLight Menu++
and akmenu-next. Not tested yet on a real 3DS: if you try it, let me know how it went.

## Building from source

The port is written in C with [BlocksDS](https://codeberg.org/blocksds/sdk). This repository has
the port's own code in `ngo/`. The generators that turn your copy of the game into the ROM data
are not here: they ship inside the setup, which runs them and then compiles the ROM.
Heads up: the code, comments and file names are in Portuguese.

Want the whole project, with the generated code and the converted data? Open the setup from a
terminal with `--manter` ("keep"). It works as usual and leaves everything in a `_work` folder,
next to the ROM:

- Windows: `.\NGO_DS_setup.exe setup --manter`
- Linux: `./NGO_DS_setup.sh --manter`

That folder has art, music and text from the game, so please don't share it.

The setup is a Python program, and `NGO_DS_setup.exe` is the official Python launcher
(`pythonw.exe`, signed by the Python Software Foundation) under another name. That is why it has
the Python icon. Everything else it runs (the compiler, ffmpeg, the setup scripts) is in the same
folder, in plain sight. Here is the current version on VirusTotal:

<p align="center"><a href="https://www.virustotal.com/gui/file/22f0a43bce20cd0eec9d124893426921ac79aa4b06bc2b3bc22681322be660a7"><img src="docs/virustotal.png" width="720" alt="VirusTotal: NGO_DS_setup.zip, 0 of 61"></a></p>

SHA-256 of `NGO_DS_setup.zip`: `22f0a43bce20cd0eec9d124893426921ac79aa4b06bc2b3bc22681322be660a7`

The small update package used by "Check for updates":

<p align="center"><a href="https://www.virustotal.com/gui/file/9f08e929ab9c9dea238bcc6c2daefada667bd9db51b5da158826e727febe000d"><img src="docs/virustotal_update.png" width="720" alt="VirusTotal: NGO_DS_update.zip, 0 of 67"></a></p>

SHA-256 of `NGO_DS_update.zip`: `9f08e929ab9c9dea238bcc6c2daefada667bd9db51b5da158826e727febe000d`

The Linux setup:

<p align="center"><a href="https://www.virustotal.com/gui/file/b27f9bc7cbbf3fc4f4781f4641806080245093ff8446e7a049e8db56505e95a3"><img src="docs/virustotal_linux.png" width="720" alt="VirusTotal: NGO_DS_setup_linux.tar.gz, 0 of 48"></a></p>

SHA-256 of `NGO_DS_setup_linux.tar.gz`: `b27f9bc7cbbf3fc4f4781f4641806080245093ff8446e7a049e8db56505e95a3`

## Credits

- Nintendo DS port: tonbarbos (code assisted by an LLM)
- Button icons: [@alludrawz](https://www.instagram.com/alludrawz/)
- Brazilian Portuguese translation: [Fepulo](https://fepulo.itch.io/)
- Korean and Vietnamese fonts: Galmuri9 and Galmuri7 by Lee Minseo (SIL Open Font License 1.1)
- Flags: Terrabandiere (CC0) and Pixel Country Flags

NEEDY STREAMER OVERLOAD is by xemono and WSS playground. Original concept and scenario: Nyalra.
Direction, design and development: kinakobooster. Pixel art: nen_ai. Character design: Ohisashiburi.
Music: Aiobahn. Sound effects: peposoft. Producer: Daichi Saito. The game, its art, music and
text belong to them. If you like this, buy the game.

Licenses for everything the setup bundles are in `LICENSES.txt`, inside the setup.

## License

The port's own code is under the [MIT License](LICENSE): this repository and the scripts inside
the setup. Use it, change it, fork it, just keep the credit.

The button icons, by [@alludrawz](https://www.instagram.com/alludrawz/), and the Brazilian
Portuguese translation, by [Fepulo](https://fepulo.itch.io/), can be used too, with credit to them.

This does not cover the game itself: its art, music, text and characters belong to xemono and
WSS playground. Third-party parts, and files with their own notice, keep their own licenses.
