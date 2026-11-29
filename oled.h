#ifndef OLED_H
#define OLED_H

#include "config.h"
// added
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#define OLED_ADDRESS 0x3D  // address for 128x64

typedef struct {
  const char* oledStatements[10];
} OLED;

OLED oled = {{oledStatements[0] =
                  "Flip to record mode to begin recording your song";  // 1
oledStatements[1] =
    "Record mode ON Press 1 of 4 buttons to select instrument, or flip to "
    "playback mode to \"mute\" an instrument";                              // 2
oledStatements[2] = "Press \"make sound\" button to lock in a drum hit";    // 3
oledStatements[3] = "Press \"make sound\" button to lock in a cymbal hit";  // 3
oledStatements[4] =
    "Start singing immediately into the mic: will be translated to piano";  // 4
oledStatements
    [5] = "Start singing immediately into the mic: will be translated to "
          "violin";  // 4
oledStatements[6] =
    "drum track recorded. Press 1 of 4 buttons to select instrument or flip to "
    "playback mode to \"make\" an instrument";  // 5
oledStatements[7] =
    "cymbal track recorded. Press 1 of 4 buttons to select instrument or flip "
    "to playback mode to \"make\" an instrument";  // 5
oledStatements[8] =
    "piano track recorded. Press 1 of 4 buttons to select instrument or flip "
    "to playback mode to \"make\" an instrument";  // 5
oledStatements[9] =
    "violin track recorded. Press 1 of 4 buttons to select instrument or flip "
    "to playback mode to \"make\" an instrument";  // 5
oledStatements[10] =
    "You cannot record 2 tracks at once, finish the first track before you "
    "record another";  // 6
oledStatements[11] =
    "Playback mode ON. Press 1 of 4 buttons to mute/unmute an instrument or "
    "flip to record mode on instrument";  // 7
oledStatements[12] =
    "drums muted. Press 1 of 4 buttons to mute/unmute an instrument, or flip "
    "to record mode to record an instrument";  // 8
oledStatements[13] =
    "cymbal muted. Press 1 of 4 buttons to mute/unmute an instrument, or flip "
    "to record mode to record an instrument";  // 8
oledStatements[14] =
    "violin muted. Press 1 of 4 buttons to mute/unmute an instrument, or flip "
    "to record mode to record an instrument";  // 8
oledStatements[15] =
    "piano muted. Press 1 of 4 buttons to mute/unmute an instrument, or flip "
    "to record mode to record an instrument";  // 8
oledStatements[16] =
    "drums unmuted. Press 1 of 4 buttons to mute/unmute an instrument, or flip "
    "to record mode to record an instrument";  // 9
oledStatements[17] =
    "piano unmuted. Press 1 of 4 buttons to mute/unmute an instrument, or flip "
    "to record mode to record an instrument";  // 9
oledStatements[18] =
    "cymbal unmuted. Press 1 of 4 buttons to mute/unmute an instrument, or "
    "flip to record mode to record an instrument";  // 9
oledStatements[19] =
    "violin unmuted. Press 1 of 4 buttons to mute/unmute an instrument, or "
    "flip to record mode to record an instrument";                        // 9
oledStatements[20] = "Mic timeout duration reached. Recording stopped.";  // 10
}
}
;

void oled_init();
void oled_loop();
void oled_statements(uint8_t id);

#endif  // OLED_H
