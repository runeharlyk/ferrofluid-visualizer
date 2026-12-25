<div align="center">
  <h1>
    Ferrofluid Visualizer
  </h1>

<h4>Ever dreamed of an alien friend that dances to your music?</h4>

<p>
  <a href="#overview">Overview</a> •
  <a href="#license">License</a>
</p>

<img src="images/ferrofluid.gif" width="300"/>

</div>

## 📜 Overview

Built on an ESP32 with an electro magnet, some leds and an I2S microphone.

## 🧮 Processing

The magnet pulls once per beat and then lets go, so the fluid jumps and falls instead of hovering.

The microphone is sampled at $f_s=16000$ Hz in blocks of $N=64$ samples (4 ms).
Each block goes through these steps:

1. A biquad low pass keeps the bass, below $f_c=350$ Hz.
2. The level is the RMS of the last 7 blocks (28 ms), $E_{RMS}=\sqrt{\frac{1}{M}\sum_{i}x_i^2}$ with $M=7N$, long enough to cover a full cycle of a 40 Hz tone.
3. A beat is a level at least 1.5 times its recent average.
   Another beat can only follow once the level has dropped back near the average, so a held bass note counts once.
4. A beat holds the magnet on for 80 ms and then releases it.
   The strength is relative to the loudest recent level, so quiet and loud music move the fluid alike.

The tuning constants are at the top of `src/BeatDriver.cpp`.
The firmware prints `level`, `baseline` and `drive` over serial, which a serial plotter can graph while tuning.

The detector has no Arduino dependency and is tested on the computer with synthetic audio:

```sh
g++ -std=c++14 -Isrc test/host/beat_driver_test.cpp src/BeatDriver.cpp src/Biquad.cpp src/BiquadFilterTypes.cpp -o beat_driver_test
./beat_driver_test
```

## 📃 Bill of Materials (BOM)

| Component                       | Description          | Required |
| ------------------------------- | -------------------- | -------- |
| ESP32                           | Brain of the system  | Yes      |
| Ferrofluid in bottle            | Little alien         | Yes      |
| D50H27mm 55KG, DC 12V           | Electromagnet        | Yes      |
| D880 or other NPN transistor    | Electromagnet driver | Yes      |
| N4007 or any other suited diode | Flyback diode        | Yes      |
| 1k Resistor                     |                      | Yes      |
| MT3608                          | Step up for driver   | Yes      |
| INMP441                         | I2S microphone       | Yes      |
| WS2811                          | Leds                 | No       |
| USB C Male                      |                      | No       |
| USB C Female                    |                      | No       |
| USB C Female                    |                      | No       |
| 2x Screw terminals              |                      | No       |
| Slide Switch                    | Power On / Off       | No       |

| <img src="images/driver.jpg" width="300"/> | <img src="images/driver_back.jpg" width="300"/> |

| <img src="images/optional_components.jpg" width="300"/> | <img src="images/assemble.jpg" height="300"/> |

## 🔮 Getting started

1. Clone and open the new project

   ```sh
   git clone https://github.com/runeharlyk/ferrofluid-visualizer.git
   ```

<!-- 1. Configure device settings

   1. Update `factory_settings.ini` with relevant settings -->

1. Upload firmware using platformIO

## 🚀 Future

See the [open issues](https://github.com/runeharlyk/ferrofluid-visualizer/issues) for full list of proposed and active features (and known issues).

## ☕ Support

If you like the project and want to follow it evolving concidering ✨-ing the project

<a href="https://bmc.link/runeharlyk" target="_blank"><img src="https://www.buymeacoffee.com/assets/img/custom_images/purple_img.png" alt="Buy Me A Coffee" style="height: 41px !important;width: 174px !important;box-shadow: 0px 3px 2px 0px rgba(190, 190, 190, 0.5) !important;-webkit-box-shadow: 0px 3px 2px 0px rgba(190, 190, 190, 0.5) !important;" ></a>

<!-- ## You may also like... -->

## 📃 License

[MIT](LICENSE.md)

---

> [runeharlyk.dk](https://runeharlyk.dk) &nbsp;&middot;&nbsp;
> GitHub [@runeharlyk](https://github.com/runeharlyk) &nbsp;&middot;&nbsp;
> LinkedIn [@Rune Harlyk](https://www.linkedin.com/in/rune-harlyk/)
