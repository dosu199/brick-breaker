#pragma once

// The best score ever reached, kept between runs: in %APPDATA%\BrickBreaker
// on Windows, ~/.local/share/brick-breaker elsewhere, and in the browser's
// localStorage in the web build.
namespace highscore {
int load();
void save(int score);
}  // namespace highscore
