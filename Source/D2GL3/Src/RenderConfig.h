// Settings for the Windows OpenGL renderer that come from the ini file or the command line. A plain
// struct so Game/GameConfig can fill it without knowing anything about GL. Hand-written.
#pragma once

namespace D2GL3 {

struct Settings {
    char szLut[128];     // [VIDEO] LUT / -lut: a name under data\global\lut (game file system), without .cube. Empty = off. "act" = follow the current act (act1..act5).
    char szFont[128];    // [VIDEO] HDFONT / -hdfont: the body text font file under data\global\fonts (game file system).
    char szTitleFont[128]; // [VIDEO] HDTITLEFONT / -hdtitlefont: the font of titles and buttons.
    int nHdSize;         // [VIDEO] HDTEXTSIZE / -hdtextsize: percent of the default glyph size.
    int nHdY;            // [VIDEO] HDTEXTY / -hdtexty: pixels the glyphs move down (negative: up).
    int nHdText;         // [VIDEO] HDTEXT / -hdtext: 1 draws text as smooth font glyphs, 0 keeps the original bitmap font.
    int nLutStrength;    // [VIDEO] LUTSTRENGTH / -lutstrength: 0-100, how far the picture moves to the graded one.
    int nAct;            // the act being played, 1-5 (0: none yet). Set by the game; "act" as the LUT name picks act<nAct>.
};

Settings& GetSettings();

}  // namespace D2GL3
