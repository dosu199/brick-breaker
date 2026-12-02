#include "storage.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

// clang-format off
EM_JS(int, loadStored, (const char* key, int fallback), {
  try {
    var value = localStorage.getItem('brick-breaker-' + UTF8ToString(key));
    return value === null ? fallback : (parseInt(value, 10) || 0);
  } catch (e) { return fallback; }
});
EM_JS(void, saveStored, (const char* key, int value), {
  try { localStorage.setItem('brick-breaker-' + UTF8ToString(key), String(value)); } catch (e) {}
});
// clang-format on

namespace storage {
int load(const char* key, int fallback) { return loadStored(key, fallback); }
void save(const char* key, int value) { saveStored(key, value); }
}  // namespace storage

#else

namespace storage {
namespace {

std::string env(const char* name) {
#ifdef _MSC_VER
  char* value = nullptr;
  size_t size = 0;
  if (_dupenv_s(&value, &size, name) != 0 || !value) return {};
  std::string result(value);
  free(value);
  return result;
#else
  const char* value = std::getenv(name);
  return value ? value : "";
#endif
}

std::filesystem::path file(const char* key) {
#ifdef _WIN32
  const std::string base = env("APPDATA");
  if (base.empty()) return {};
  return std::filesystem::path(base) / "BrickBreaker" / (std::string(key) + ".txt");
#else
  const std::string home = env("HOME");
  if (home.empty()) return {};
  return std::filesystem::path(home) / ".local" / "share" / "brick-breaker" / (std::string(key) + ".txt");
#endif
}

}  // namespace

int load(const char* key, int fallback) {
  const auto path = file(key);
  if (path.empty()) return fallback;
  std::ifstream in(path);
  int value = 0;
  in >> value;
  return in ? value : fallback;
}

void save(const char* key, int value) {
  const auto path = file(key);
  if (path.empty()) return;
  std::error_code ignored;
  std::filesystem::create_directories(path.parent_path(), ignored);
  std::ofstream(path) << value << '\n';
}

}  // namespace storage

#endif
