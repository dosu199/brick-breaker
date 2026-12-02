#include "highscore.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

// clang-format off
EM_JS(int, loadBest, (), {
  try { return parseInt(localStorage.getItem('brick-breaker-best') || '0', 10) || 0; } catch (e) { return 0; }
});
EM_JS(void, saveBest, (int score), {
  try { localStorage.setItem('brick-breaker-best', String(score)); } catch (e) {}
});
// clang-format on

namespace highscore {
int load() { return loadBest(); }
void save(int score) { saveBest(score); }
}  // namespace highscore

#else

namespace highscore {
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

std::filesystem::path file() {
#ifdef _WIN32
  const std::string base = env("APPDATA");
  if (base.empty()) return {};
  return std::filesystem::path(base) / "BrickBreaker" / "best.txt";
#else
  const std::string home = env("HOME");
  if (home.empty()) return {};
  return std::filesystem::path(home) / ".local" / "share" / "brick-breaker" / "best.txt";
#endif
}

}  // namespace

int load() {
  const auto path = file();
  if (path.empty()) return 0;
  std::ifstream in(path);
  int best = 0;
  in >> best;
  return in ? best : 0;
}

void save(int score) {
  const auto path = file();
  if (path.empty()) return;
  std::error_code ignored;
  std::filesystem::create_directories(path.parent_path(), ignored);
  std::ofstream(path) << score << '\n';
}

}  // namespace highscore

#endif
