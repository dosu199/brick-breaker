#pragma once

// Small numbers kept between runs (the best score, settings): one file per
// key in %APPDATA%\BrickBreaker on Windows, ~/.local/share/brick-breaker
// elsewhere, and the browser's localStorage in the web build.
namespace storage {
int load(const char* key, int fallback);
void save(const char* key, int value);
}  // namespace storage
