# PocketTG ADV

Telegram Bot API tools for the **M5Stack Cardputer ADV**. This fork has two
different targets. Both are Telegram-only.

| I want to… | Use |
|---|---|
| Build a small text pager with English and Russian menus | [Pager/Pager.ino](Pager/Pager.ino) |
| Translate my existing standalone PocketTGPlus firmware into English | [tools/english.py](tools/english.py) |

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

`Pager` — отдельный текстовый клиент для бота. Создай `/pager.cfg` на карте:
имя сети, пароль, токен и `ru`, каждый пункт с новой строки. **Tab** меняет
язык интерфейса. Для ответа последнему собеседнику набери `l Hello` и нажми
Enter. Ключ в исходники добавлять не нужно.

Если у тебя уже есть поддерживаемый `PocketTGPlus.bin`, скрипт `english.py`
создаст локальную английскую копию. Исходный файл сохраняется.

Upstream licensing and credits: [GPLv3](LICENSE) · [original pager](https://github.com/pxn00/telegram-pager-cardputer).
