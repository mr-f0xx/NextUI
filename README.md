<div align="center">

  <img width=128px src="github/logo_outline.png">

</div>

<hr>

<h4 align="center">
  <a href="https://nextui.loveretro.games/usage/#getting-started" target="_blank">Installation Guide</a>
  ·
  <a href="https://nextui.loveretro.games/docs/" target="_blank">Documentation</a>
  ·
  <a href="https://discord.gg/HKd7wqZk3h" target="_blank">Discord</a>
</h4>

<div align="center"><p>
    <a href="https://github.com/LoveRetro/NextUI/releases/latest">
      <img alt="Latest release" src="https://img.shields.io/github/v/release/LoveRetro/NextUI?style=for-the-badge&logo=starship&include_prerelease=false&color=C9CBFF&logoColor=D9E0EE&labelColor=302D41&sort=semver" />
    </a>
    <a href="https://github.com/LoveRetro/NextUI/pulse">
      <img alt="Last commit" src="https://img.shields.io/github/last-commit/LoveRetro/NextUI?style=for-the-badge&logo=starship&color=8bd5ca&logoColor=D9E0EE&labelColor=302D41"/>
    </a>
    <a href="https://github.com/LoveRetro/NextUI/blob/main/LICENSE">
      <img alt="License" src="https://img.shields.io/github/license/LoveRetro/NextUI?style=for-the-badge&logo=starship&color=ee999f&logoColor=D9E0EE&labelColor=302D41" />
    </a>
    <a href="https://github.com/LoveRetro/NextUI/stargazers">
      <img alt="Stars" src="https://img.shields.io/github/stars/LoveRetro/NextUI?style=for-the-badge&logo=starship&color=c69ff5&logoColor=D9E0EE&labelColor=302D41" />
    </a>
    <a href="https://github.com/LoveRetro/NextUI/issues">
      <img alt="Issues" src="https://img.shields.io/github/issues/LoveRetro/NextUI?style=for-the-badge&logo=bilibili&color=F5E0DC&logoColor=D9E0EE&labelColor=302D41" />
    </a>
</div>

---

A CFW based of MinUI with a rebuild emulation engine and tons of added features for the TrimUI Brick and Smart Pro. 

For other devices we recommend checking out [MinUI](https://github.com/shauninman/MinUI)

## Language

Choose **Settings → System → Language / Langue**, then reopen Settings to apply
its labels. Restart the launcher or game for the new language to take effect in
those processes. French core-option text is used when a libretro core supplies
it; missing translations fall back to the core's English text. Game titles,
filenames, achievement content and independently supplied paks are not
translated by NextUI.

## Automatic game resume

Under **Settings → In-Game**, enable **Auto save and load** to save a separate
automatic state when a game exits and load the newest available manual or
automatic state on a normal launch. An explicit Resume selection still uses
its selected slot. **Quick resume on power off** resumes a game after a
controlled shutdown while playing; it defaults to on, matching existing
behaviour. Disable it to return to the launcher instead.

These features require a core that supports save states and are unavailable in
RetroAchievements Hardcore mode. An unexpected power loss cannot trigger a
new save. Existing states are retained if writing a new state fails.

## License

This project is licensed under [PolyForm Noncommercial 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0).
Personal, educational, and non-commercial use is freely permitted. Commercial use is not.
See [LICENSE](LICENSE) and [NOTICE](NOTICE) for full details.

> **Note:** This project was previously licensed under GPL 3.0. As of August 15, 2026, the license
> has changed to PolyForm Noncommercial 1.0.0. The full transition history and rationale
> is documented in [issue #765](https://github.com/LoveRetro/NextUI/issues/765).

## Changes and additions

- Fixed both screen tearing and sync stutter problems of MinUI by rebuilding the emulator engine core
- Game switcher menu (Onion OS style) by [@frysee](https://github.com/frysee)
- High audio quality, due to advanced resampling engine using [libsamplerate](https://github.com/libsndfile/libsamplerate) (with quality/performance setting per emulator)
- Much lower latency (average 20ms, 1 frame of 60fps)
- Shaders!
- Fully OpenGL/GPU based for faster performance!
- native WiFi support
- Game art/media support
- Game time tracker!
- Cheats support
- Integrated WiFi
- Bluetooth Audio
- Overlays support!
- Dynamic cpu speed scaling (keeps your device cool and extends battery life, but gives the performance right when needed)
- Fully GPU OpenGL based for faster performance
- Custom bootlogos contributed by [@SolvalouArt](https://bsky.app/profile/solvalouart.bsky.social)
- Color and font settings to customize the NextUI interface
- Menu animations
- LED control, change colors, effects, brightness
- LED indicators, low battery, stand by, charging (brightness can be set seperately)
- Haptic feedback in the menu by [@ExonakiDev](https://github.com/exonakidev)
- Ambient LED mode, the LEDS act like Ambient light TV's for extra immersion, configurable per emulator
- Display controls (color temperature, brightness, contrast, saturation, exposure)
- Support for automatic NTP time synchronization with timezones and realtime clock (RTC)
- Deep Sleep mode, gives instant ON and avoids the overheat bug on the Brick by [@zhaofengli](https://github.com/zhaofengli)
- Battery Monitoring including history graph and time left prediction
- Scrolling animated titles for longer game names
- Updated and optimized build emulation cores
- Rumble strength fixed and is now variable as used by the games
- FBNeo Arcade screen rotation
- PAL Mode
- Next font supports CJK for JP/CN etc rom names
- Lot of other smaller fixes and optimizations

---

## Currently supported devices:
- Trimui Brick
- Trimui Brick Pro
- Trimui Smart Pro
- Trimui Smart Pro S
- Anbernic H700 Devices

---

## Installing

Follow our [installation guide](https://nextui.loveretro.games/usage/#getting-started).

---

## How to use

While in menu:

- Hold `start` and press `volume up` or `volume down` to adjust brighness
- Hold `select` and press `volume up` or `volume down` to adjust color temperature
- Short press `select` to open the game switcher

While in game:

- `Menu` opens in game options menu, adjusting controls, scaling and what not
- Hold `menu` and `select` at same time to open up the game switcher

Deep sleep:

When the device is left idle it will enter light sleep. Light sleep turns the screen off and pulses the leds 5 times.

After two minutes the device will go into deep sleep. The leds will turn completely off.

---

## What about X feature?

NextUI supports a variety of optional extras called Paks that are maintained by community members.

Our wiki has a [list of all available Paks](https://nextui.loveretro.games/pak-store/) that can be downloaded from our Pak Store straight on your device.

---

## Credits

- [josegonzalez](https://github.com/josegonzalez) for [minui-keyboard](https://github.com/josegonzalez/minui-keyboard)
- [knulli-cfw](https://github.com/knulli-cfw)/[Mikhailzrick](https://github.com/Mikhailzrick) for [fan-control-daemon](https://github.com/knulli-cfw/knulli-linux/commit/5c1b4724330b59cbe8af79d0a7f1dac86f1c221a)
- [Kenney](www.kenney.nl) for [Input Prompts](https://kenney.nl/assets/input-prompts)

---

## Play Retro's review of NextUI

[![image](https://github.com/user-attachments/assets/43217a30-e052-4f67-88a9-c4361f82e72f)](https://www.youtube.com/watch?v=m_7ObMHAFK4)

##  Retro Handhelds' coverage of NextUI

[![image](https://github.com/user-attachments/assets/5fd538ea-285b-46e9-add4-1ef99b2ee9e5)](https://www.youtube.com/watch?v=KlYVmtYDqRI)

---

## For all other info visit our website: [nextui.loveretro.games](https://nextui.loveretro.games)

### Main menu backgrounds

Place PNG or JPEG images in `Backgrounds` at the root of the SD card, then select one under **Settings → Appearance → Main menu background**. The default uses the legacy `/bg.png` if present; it also serves as a fallback when a selected image is missing. Enabled per-folder backgrounds take priority. Dracula, Amber on Black, Gruvbox and Tokyo Night are available in the color palette picker.

### Game Switcher

The Game Switcher shows resumable recent games by default. To include games without a resume point, choose **Settings → Appearance → Game switcher games → All recent games**; these start normally. If a resume image is missing, the switcher uses the game's `.media` artwork when available. Removing a game from the switcher also removes it from Recents.

With **Auto save and load** enabled in **Settings → In-Game**, quitting a supported game saves an automatic state and makes it available in the switcher. On Quit, press A to save and quit or X to quit without replacing the resume point. State saving and loading remain unavailable in RetroAchievements Hardcore mode and depend on emulator/core support. Quick resume after controlled shutdown is a separate option.

### Brightness shortcut

Enable **Settings → Display → Select + volume brightness** to adjust brightness with Select and volume +/−, including while playing. This replaces the Select + volume color-temperature shortcut while enabled; the existing Menu + volume brightness shortcut remains available. Hold Select before pressing a volume button. As with other save-state and input features, individual devices and third-party applications may handle input differently.

### Brick Pro ambient lighting

Brick Pro ambient lighting supports **Sticks** and **Sticks/LR** in addition to the existing modes. On this model, LR refers to the rear triggers; the joysticks are a separate zone. Ambient updates avoid rewriting unchanged Brick Pro zones.

### Fonts and language coverage

Settings → Appearance offers eleven additional typefaces and a font-size setting from 80% to 120%. The bundled fonts are from Google Fonts and their SIL Open Font License files are in `SYSTEM/res/font-licenses`. Larger text may not fit every fixed-size screen. Fonts without the characters required by the selected language fall back to the default face.

Spanish, Italian, Hungarian, Brazilian Portuguese, Ukrainian, and German are available as **partial** translations: untranslated interface text falls back to English. Compatible libretro cores receive the selected language. Restart Settings after changing language. Standalone third-party paks (including NextCommander/Files) do not automatically inherit these translations and require their own localization support.

### Optional redesigned launcher

In Settings → Appearance → Main menu layout, select List, Grid, Carousel, or
Backdrop. Classic keeps the existing launcher. Leave Settings to restart the
launcher and apply the choice. The redesigned root uses L1/R1 to switch between
Home (recent games), Consoles, Collections, and Tools; unavailable or disabled
tabs are hidden. A opens an item, B returns, and the existing resume and Game
Switcher controls remain available. Artwork uses the existing `.media/<game>.png`
convention and missing artwork falls back to a text card.

This is an adaptation inspired by nx-handheld, not a pixel-identical port: Home
currently shows recents rather than its pinned dashboard, and the layouts use
NextUI's existing assets and launch behavior. Device rendering and controls
still require hardware verification.

If a redesigned layout prevents the launcher from being used, hold **B** while
the launcher starts to use Classic for that session. This recovery shortcut
is available in builds containing the launcher recovery change; it does not
change your saved layout setting. You can then choose Classic in Settings.
