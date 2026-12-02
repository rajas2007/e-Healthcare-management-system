#pragma once
#include <filesystem>

namespace ehc {

// Per-user application data folder (does not depend on the working directory):
//   Windows %APPDATA%\EHealthcare, macOS ~/Library/Application Support/EHealthcare,
//   Linux   $XDG_DATA_HOME/ehealthcare or ~/.local/share/ehealthcare
std::filesystem::path defaultDataDirectory();

}  // namespace ehc
