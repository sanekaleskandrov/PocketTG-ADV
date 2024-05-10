/*

Very simple Telegram client based on bot API.
Feel free to contribute. But don't write ultra complicated stuff.
Stay simple: it's a pager. Not a big client.

*/

#include <WiFi.h>
#include "M5Cardputer.h"
#include <FastBot.h>

// Telegram
#define BOT_TOKEN ""  // Replace with your Telegram Bot token
// WiFi
const char* ssid = "";      // Replace with your WiFi SSID
const char* password = "";  // Replace with your WiFi password

FastBot bot(BOT_TOKEN);
String data = String("");
M5Canvas canvas(&M5Cardputer.Display);
WiFiClient client;
int cursorY = 0;
const int lineHeight = 8;
String saved_id = "";
String last_id = "";

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.println("Connecting...");

  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  M5Cardputer.Display.println("Connected to WiFi!");
  bot.attach(newMsg);
  delay(1000);
  M5Cardputer.Display.clearDisplay();
}

void newMsg(FB_msg& msg) {
  last_id = msg.chatID;
  if (msg.text != "/start") {
    M5Cardputer.Display.println(msg.username + "(" + msg.chatID + ")" + ": " + msg.text);
  } else {
    M5Cardputer.Display.println(msg.username + "(" + msg.chatID + ")" + " has started a dialog.");
  }
  cursorY = M5Cardputer.Display.getCursorY();
  if (cursorY > M5Cardputer.Display.height() - 8 - lineHeight) {
    M5Cardputer.Display.scroll(0, -lineHeight);
    cursorY -= lineHeight;
    M5Cardputer.Display.setCursor(M5Cardputer.Display.getCursorX(), cursorY);
  }
}

void loop() {
  M5Cardputer.update();
  if (M5Cardputer.Keyboard.isChange()) {
    if (M5Cardputer.Keyboard.isPressed()) {
      Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

      for (auto i : status.word) {
        data += i;
      }

      if (status.del) {
        data.remove(data.length() - 1);
      }

      if (status.enter) {
        String id = data.substring(0, data.indexOf(" "));
        // p = previous recipient
        // l = last sender of a message, it doesn't overwrite the saved_id
        if (id == "l") {
          id = last_id;
        } else if (id == "p") {
          id = saved_id;
        } else {
          saved_id = id;
        }

        data.remove(0, data.indexOf(" "));
        bot.sendMessage(data, id);
        M5Cardputer.Display.println("You->" + id + ": " + data);
        canvas.println(data);
        canvas.pushSprite(4, 4);
        data = "";
      }

      M5Cardputer.Display.fillRect(0, M5Cardputer.Display.height() - 22,
                                   M5Cardputer.Display.width(), 25,
                                   BLACK);

      M5Cardputer.Display.drawString(data, 4,
                                     M5Cardputer.Display.height() - 22);
    }
  }

  bot.tick();
}