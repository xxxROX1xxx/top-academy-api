#include "config.h"
#include <cstdlib>

namespace config {

std::string getApplicationKey() {
    const char* key = std::getenv("TOP_ACADEMY_KEY");
    if (key == nullptr) {
        return "";
    }
    return std::string(key);
}

} // namespace config
