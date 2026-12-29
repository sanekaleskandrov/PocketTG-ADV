# PocketTG-ADV · PocketTGPlus translation and Telegram pager

**English** · [Русский](README.ru.md) · [Cardputer ADV guide](https://sanekaleskandrov.github.io/pockettg/)

**Looking for the Telegram-style chat interface?** That is **PocketTGPlus**.
It has a chat list, chat photos, drafts, attachments and voice messages.
`PocketTG-EN.bin` is an English copy of that same graphical client.
**`Pager-ADV.bin` is a different app.** It only shows a text preview of the
latest message and accepts reply commands.

| What you need | What to use |
|---|---|
| Keep the graphical interface and translate its menus | [English converter](#english-ui-for-an-existing-pockettgplus) with your own `PocketTGPlus.bin` |
| Build a simple text pager for a Telegram bot | [Pager/Pager.ino](Pager/Pager.ino) and the [setup instructions](#setup) |

This repository is a fork of the **text pager**. It includes a local
translation tool for PocketTGPlus. The graphical client's source and
firmware are not included in the repository or release.

## Telegram pager

The pager adapts [pxn00/telegram-pager-cardputer](https://github.com/pxn00/telegram-pager-cardputer)
for the ADV keyboard and microSD slot. It reads settings at boot, checks
the server certificate using the ESP32 CA bundle and displays the latest
message. It uses a bot identity rather than a personal Telegram account.
There is no VK integration.

### Setup

Create a bot with [BotFather](https://t.me/BotFather). On your own FAT32
microSD create `/pager.cfg` as UTF-8 without a BOM. Use **four lines**, in
this order, replacing the first three placeholders locally:

```text
YOUR_WIFI_NAME
YOUR_WIFI_PASSWORD
YOUR_BOT_TOKEN
en
```

Use an empty second line for an open network. Choose `en` or `ru` on line
four. Keep this file on the card. The sketch does not need a token at build
time. Only one polling client should use a bot at a time.

Once Wi-Fi and the clock are ready, send your bot a message from Telegram.
The pager shows the sender's chat ID and message preview. Type a command
and press **Enter**:

| Input | Result |
|---|---|
| `l Hello!` | Reply to the most recent sender (lowercase L) |
| `123456789 Hello!` | Send to an explicit chat ID that can receive messages from this bot |
| `p Another message` | Send to the previous explicit recipient |
| **Tab** | Switch the UI between English and Russian |
| **Backspace** | Delete a character |

Text input uses the physical Latin keyboard. The pager previews text and
attachment captions; it does not play media. Polls are synchronous, so a
slow connection may briefly delay keyboard input. Unsent drafts stay in RAM.

### Build

Open `Pager/Pager.ino` in Arduino IDE with **ESP32S3 Dev Module**, 8 MB
flash, PSRAM disabled and a large app partition (e.g. Huge APP). Use
Arduino-ESP32 3.3.7, ArduinoJson 7.4.3, M5Cardputer 1.2.0, M5Unified 0.3.2,
and M5GFX 0.3.2. Example for an already configured Arduino CLI:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=huge_app,PSRAM=disabled Pager
```

This is an ESP32-S3 **flash application**, not a BinDeck RAM image or a
complete flash dump. Use a matching partition layout. The app does not
install a bootloader, change the partition table, or migrate another client's
configuration. Hardware and live Bot API tests are pending.

## English UI for an existing PocketTGPlus

This separate, offline Python 3 tool edits **your local copy** of a supported
standalone PocketTGPlus application. It is not a converter for a combined
client, a flash dump or the Arduino pager above. No bot key is needed.

```sh
python tools/english.py PocketTGPlus.bin PocketTG-EN.bin
python -m esptool --chip esp32s3 image-info PocketTG-EN.bin
```

It checks the input fingerprint, translates 56 fixed-size UI strings,
preserves Russian and English typing layouts, regenerates the image checksum
and SHA-256 footer, and refuses to overwrite an existing output. Keep the
original for rollback. The output retains the original device-specific
settings, so keep it private. Neither input nor output is distributed here.

## По-русски

[PocketTGPlus и текстовый пейджер: отличия, перевод и настройка](README.ru.md)

Upstream licensing and credits: [GPLv3](LICENSE) · [original pager](https://github.com/pxn00/telegram-pager-cardputer).
