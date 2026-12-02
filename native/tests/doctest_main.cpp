// doctest's main() lives alone here: its implementation includes <windows.h>,
// whose Rectangle and near clash with raylib and the tests.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
