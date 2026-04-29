#pragma once

#include <string>

namespace config {
    constexpr const char* API_BASE_URL = "https://msapi.top-academy.ru/api/v2";
    constexpr const char* ORIGIN = "https://journal.top-academy.ru";

    // Default group ID (можно изменить)
    constexpr int DEFAULT_GROUP_ID = 4;

    // Файл для сохранения токенов
    constexpr const char* TOKENS_FILE = "tokens.json";

    // Ключ читается из переменной окружения TOP_ACADEMY_KEY
    std::string getApplicationKey();
}
