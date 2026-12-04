# Thesis prototype test results

The bachelor's thesis tested the assembled MH1706 scale with the original Keil MDK firmware.
The recorded reference loads span **50 g to 1 kg**. These measurements provide a baseline for
testing the GCC port on the same hardware.

## Setup and procedure

The scale was powered from a 5 V supply and leveled using its adjustable feet until the tilt
warning cleared. Each reference load was placed at the center of the platform. Three LCD
readings were recorded for each load and averaged.

## Weighing results

| Reference load (g) | Trial 1 (g) | Trial 2 (g) | Trial 3 (g) | Mean (g) | Absolute error of mean (g) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 50 | 51 | 50 | 50 | 50.3 | 0.3 |
| 100 | 101 | 100 | 100 | 100.3 | 0.3 |
| 200 | 201 | 200 | 200 | 200.3 | 0.3 |
| 500 | 501 | 500 | 500 | 500.3 | 0.3 |
| 700 | 701 | 700 | 700 | 700.3 | 0.3 |
| 1,000 | 1,000 | 1,000 | 1,000 | 1,000.0 | 0.0 |

Values are converted from kilograms to grams. The readings have **1 g display resolution**.
The decimal places in the mean and its absolute error come from averaging. The largest
absolute deviation among the 18 individual readings was **1 g**.

## Tare and tilt warning

- **Tare.** With a 100 g container on the platform, pressing Tare brought the display to zero.
  Adding a 200 g reference load to the container then produced a displayed reading of 200 g.
- **Tilt warning.** The thesis reports that the warning appeared when the enclosure was tilted
  more than 7° from horizontal and cleared when the scale was leveled again.

## Scope and source

The [design requirements](requirements.md#metrological-requirements) specify a range of
30 g to 12 kg and a maximum permissible error of ±2 g. The recorded trials cover the six loads
above. Verification over the full design range remains open.

Source: bachelor's thesis, §§ 6.1–6.2, Table 6.1, and the demonstration poster.
