# arduino-reaction-game

A reaction game with a **wireless four-digit scoreboard**.

One of three LEDs lights up at random. Press the matching button within **2 seconds** to earn **100 points** and play a tone. A wrong press leaves the round open until time runs out. Turn the knob to change the pitch.

**[▶ Watch the gameplay demo](https://youtu.be/ZgNnawXVBjQ)**

| Nano - Game controller | Uno - Wireless scoreboard |
| :---: | :---: |
| ![Arduino Nano with the game buttons, LEDs and piezo](media/nano.png) | ![Arduino Uno with the radio receiver and four-digit display](media/uno.png) |

## How it works

A Nano runs the game and a separate Uno drives the scoreboard.

```mermaid
flowchart LR
    Nano["Arduino Nano"] -->|SPI| TX["nRF24L01"]
    TX -->|2.4 GHz| RX["nRF24L01"]
    RX -->|SPI| Uno["Arduino Uno"]
    Uno -->|GPIO| Display["5641AS display"]
```

- **Game timing.** The Nano uses `millis()` to debounce each button for 30 ms. A new round starts after a 500 ms pause and only when all buttons are released.
- **Sound.** Each correct press triggers a 200 ms tone on a passive piezo. The red, yellow, and green buttons have base frequencies of 330, 440, and 550 Hz.
- **Score packets.** The Nano sends the full score as a two-byte `uint16_t` at startup and after each hit. If an update is lost, the next successful packet brings the scoreboard back in sync.
- **Display timing.** The Uno blanks the active digit, loads the next segment pattern, and enables the next digit every 2 ms. A full scan takes about 8 ms. The display suppresses leading zeros and caps the score at `9999`.

## Wiring

Each Arduino powers its own nRF24L01 at **3.3 V** and shares ground with it. Both radios use address `SCORE` and a 1 Mbps data rate.

| Board | Connections in order | Arduino pins |
| --- | --- | --- |
| Both | Radio CE, CSN, MOSI, MISO, SCK | D9, D10, D11, D12, D13 |
| Nano | Red, yellow, green buttons | D2, D3, D4 |
| Nano | Red, yellow, green LEDs | D5, D6, D7 |
| Nano | Piezo, potentiometer wiper | D8, A0 |
| Uno | Segments A–G (display pins 11, 7, 4, 2, 1, 10, 5) | D2, D7, D4, D5, D6, D3, D8 |
| Uno | Digits 1–4 from left (display pins 12, 9, 8, 6) | A0, A1, A2, A3 |

## Setup

1. Install [RF24 by TMRh20](https://github.com/nRF24/RF24) through the Arduino IDE Library Manager.
2. Set `useInternalPullups` to `false` for buttons with external pull-downs or `true` for buttons wired to ground.
3. Upload the receiver sketch to the Uno and the game sketch to the Nano. Start the Uno first so it can receive the initial score of `0`.

## Hardware debugging

The Nano registered correct presses while the scoreboard stayed at zero. Serial logs at **9600 baud** distinguished two failures. `TX skipped` meant radio initialization had failed. `NO ACK` meant the Nano attempted transmission and received no acknowledgment. The final bench check confirmed that the remote display updated during play.