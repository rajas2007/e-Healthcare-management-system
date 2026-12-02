#include "app/DataPath.h"

#include <cstdlib>

namespace ehc {

namespace fs = std::filesystem;

fs::path defaultDataDirectory() {
#ifdef _WIN32
    if (const char* appData = std::getenv("APPDATA")) return fs::path(appData) / "EHealthcare";
#elif defined(__APPLE__)
    if (const char* home = std::getenv("HOME"))
        return fs::path(home) / "Library" / "Application Support" / "EHealthcare";
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
        return fs::path(xdg) / "ehealthcare";
    if (const char* home = std::getenv("HOME")) return fs::path(home) / ".local" / "share" / "ehealthcare";
#endif
    return fs::path("data");  // last resort: next to where the program is started
}

}  // namespace ehc
