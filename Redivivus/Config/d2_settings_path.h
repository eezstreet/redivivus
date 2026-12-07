// Where the game keeps its settings: one ini file. Storm's SReg (the old registry API) reads and
// writes it, and the video-config and relaunch values go through SReg, so nothing in the game
// touches the Windows registry.
//
// Per-platform handler: d2_settings_path_win32.cpp (D2.ini beside the executable, which is also
// where [VIDEO], [DEBUG] ... are read from) and d2_settings_path_posix.cpp (the Win32Posix layer's
// settings file).
#pragma once

// Full path of the settings ini. Never null; stable for the life of the process.
const char* D2Settings_FilePath();
