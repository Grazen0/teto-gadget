# Teto Gadget

```
Your companion, undeterred
Standing ready for you word
A Markov chain with a sunny disposition
Wrapped up in cellophane for any proposition
```

A silly little experiment with an ESP32 to get Kasane Teto on an I2C OLED screen. Uses Markov chains to generate random phrases that show up screen.

![A picture of the I2C screen](./.github/picture.jpg)

The pixel art animation for Teto in `data/bitmaps`, as well as much of the inspiration for this project, come from a [song](https://youtu.be/sqK-jh4TDXo) you may know.

## Building

You can either use the nix dev shell (`nix develop`) or have a Python installation with `pillow` and the `platformio` CLI tool.

You may compile and upload the project with `pio run -t upload`. The build also does the following:

- regenerate `src/generated/`: with preprocessed bitmap and Markov chain data.
- refresh `.pio/build/<env>/compile_commands.json` for use with clangd.
