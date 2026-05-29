#pragma once
#include "Config.h"

// ---------------------------------------------------------------------------
// Ui: draws the deck on the 320x240 screen and maps touch input to a selected
// track. Hardware "buttons" (the three dots below the LCD) are handled in
// main.cpp via M5.BtnA/B/C.
// ---------------------------------------------------------------------------

enum Screen : uint8_t {
  SCREEN_DECK = 0,
  SCREEN_SETTINGS
};

// Touch result on the settings screen.
enum SettingsAction : uint8_t {
  SA_NONE = 0,
  SA_BACK,
  SA_VOL_DOWN,
  SA_VOL_UP
};

class Ui {
 public:
  void begin();

  Screen screen() const { return _screen; }
  void   openSettings()  { _screen = SCREEN_SETTINGS; markDirty(); }
  void   closeSettings() { _screen = SCREEN_DECK;     markDirty(); }

  // ---- deck input --------------------------------------------------------
  // Returns the tile index (0..NUM_TRACKS-1) the user just tapped, or -1.
  int  pollTap();
  // Returns the tile index the user just long-pressed (to clear), or -1.
  int  pollHold();
  // True if the gear button in the header was just tapped.
  bool gearTapped();
  // Track whose in-tile merge button (top-right corner) was tapped, or -1.
  int  pollMergeButton();
  // Bottom transport buttons as touch targets: 0=A, 1=B, 2=C, or -1.
  int  pollBottom();

  // Merge mode: pick a second track to fold into the selected one.
  bool mergeArmed() const { return _mergeArmed; }
  void setMergeArmed(bool on) { _mergeArmed = on; markDirty(); }

  // ---- settings input ----------------------------------------------------
  SettingsAction pollSettings();

  uint8_t selected() const { return _selected; }
  void    select(uint8_t i) { if (i < NUM_TRACKS) { _selected = i; markDirty(); } }

  void markDirty() { _dirty = true; }
  void draw();              // full redraw of the current screen when dirty
  void drawProgress();      // light per-frame progress bar update (deck only)
  void drawMetronome();     // per-frame beat flash while recording a follower
  void refreshBattery();    // redraw just the battery icon (deck/settings)
  void refreshLink();       // redraw just the RF / link indicator

 private:
  int  tileAt(int x, int y) const;
  void drawDeck();
  void drawTile(uint8_t i);
  void drawButtonBar();
  void drawSettings();
  void drawHeader();
  void drawGear(int cx, int cy, uint16_t col);
  void drawBattery();
  void drawRf();
  void drawVolume();        // settings volume bar + value

  Screen  _screen     = SCREEN_DECK;
  uint8_t _selected   = 0;
  bool    _dirty      = true;
  bool    _mergeArmed = false;
};

extern Ui UI;
