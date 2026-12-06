# Fractolian

VCV Fractal Oscillator by JingleEngle for VCV Rack 2.

Fractolian is a 24 HP oscillator with up to 16 voices. Blend four seeded fractal sources on the XY pad, choose from fourteen formulas (the randomize buttons pick a new seed and a new formula), and save up to 16 tones. Connect a pitch cable to 1V/OCT and patch OUT to hear it.

New to Fractolian? [The Fractolian Companion](docs/manual.md) is the full user guide: every control, what the fourteen formulas are, CV ranges, presets, and tips for keeping CPU low.

**Upgrading from an earlier version?** From 2.7.0 Fractolian comes in the **JingleEngle** plugin, the home for all of JingleEngle's modules, so it installs into a `JingleEngle` folder. Delete the old `JingleEngleFractal` or `Fractolian` folder when you install, and fix older patches from Fractolian's right-click menu (**Patches from older versions**). Your Rack presets carry over by themselves. [Details in the manual](docs/manual.md#opening-patches-made-before-270).

## Downloads

<!-- downloads:start -->
Latest version: **2.7.0**

- [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.7.0-win-x64.vcvplugin)
- [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.7.0-mac-arm64.vcvplugin)
- [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.7.0-mac-x64.vcvplugin)

Earlier versions, in case you need to go back:

- 2.6.5: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.5-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.5-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.5-mac-x64.vcvplugin)
- 2.6.4: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.4-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.4-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.4-mac-x64.vcvplugin)
- 2.6.3: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.3-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.3-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.3-mac-x64.vcvplugin)
- 2.6.2: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.2-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.2-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.2-mac-x64.vcvplugin)
- 2.6.1: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.1-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.1-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.1-mac-x64.vcvplugin)
- 2.6.0: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.0-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.0-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.6.0-mac-x64.vcvplugin)
- 2.5.9: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.9-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.9-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.9-mac-x64.vcvplugin)
- 2.5.8: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.8-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.8-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.8-mac-x64.vcvplugin)
- 2.5.7: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.7-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.7-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.7-mac-x64.vcvplugin)
- 2.5.6: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.6-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.6-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.6-mac-x64.vcvplugin)
- 2.5.5: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.5-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.5-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.5-mac-x64.vcvplugin)
- 2.5.4: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.4-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.4-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.4-mac-x64.vcvplugin)
- 2.5.3: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.3-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.3-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.3-mac-x64.vcvplugin)
- 2.5.2: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.2-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.2-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.2-mac-x64.vcvplugin)
- 2.5.1: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.1-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.1-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.1-mac-x64.vcvplugin)
- 2.5.0: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.0-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.0-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.5.0-mac-x64.vcvplugin)
- 2.4.1: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.4.1-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.4.1-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.4.1-mac-x64.vcvplugin)
- 2.4.0: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.4.0-win-x64.vcvplugin), [Mac with Apple Silicon (M1 or newer)](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.4.0-mac-arm64.vcvplugin), [Mac with an Intel processor](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.4.0-mac-x64.vcvplugin)
- 2.3.6: [Windows](https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds/Fractolian-2.3.6-win-x64.vcvplugin)
<!-- downloads:end -->

## Install

1. Quit VCV Rack.
2. Open Rack's user folder. In Rack this is **Help > Open user folder**, so it is easiest to do that just before quitting.
3. Open the plugins folder inside it: `plugins-win-x64` on Windows, `plugins-mac-arm64` on an Apple Silicon Mac, `plugins-mac-x64` on an Intel Mac.
4. If there is a `JingleEngleFractal` or `Fractolian` folder from an earlier version, delete it. (If there is a `JingleEngle` folder, the new file replaces it by itself.)
5. Put the downloaded `.vcvplugin` file in the plugins folder. Do not unzip it.
6. Start Rack. It unpacks the file by itself, and Fractolian appears in the module browser.

## Build

With the Rack SDK 2.6.6 for your platform and the Rack build tools installed, run this from the repository root:

```sh
make -j2 RACK_DIR=/absolute/path/to/Rack-SDK dist
```

The installable `.vcvplugin` package appears in `dist/`. On macOS you can also run `Build Fractolian.command`. The macOS workflow in GitHub Actions builds separate packages for Apple Silicon and Intel Macs.

The `Publish Fractolian downloads` workflow builds the Windows and both Mac packages. Run on `main`, it also saves them in `builds/` and rewrites the download links above for the version in `plugin.json`. Raise that version first; a published version is never overwritten.

The plugin ID is `JingleEngle` (the plugin for all of JingleEngle's modules) and Fractolian's module ID is `FractalXY`. The plugin ID was `JingleEngleFractal` until 2.6.4 and `Fractolian` in 2.6.5, so Rack shows Fractolian as missing in older patches. To fix one, right-click any Fractolian and choose **Patches from older versions > Fix a patch made before 2.7.0…**: it saves a fixed copy beside the original. See [the manual](docs/manual.md#opening-patches-made-before-270).

## License

Fractolian is licensed under the GNU General Public License, version 3 or any later version (`GPL-3.0-or-later`). See [LICENSE](LICENSE).
