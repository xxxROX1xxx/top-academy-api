#pragma once

#include <string>

namespace config {
    constexpr const char* API_BASE_URL = "https://msapi.top-academy.ru/api/v2";
    constexpr const char* APPLICATION_KEY = "6a56a5df2667e65aab73ce76d1dd737f7d1faef9c52e8b8c55ac75f565d8e8a6";
    constexpr const char* ORIGIN = "https://journal.top-academy.ru";

    // Default group ID (можно изменить)
    constexpr int DEFAULT_GROUP_ID = 4;

    // Файл для сохранения токенов
    constexpr const char* TOKENS_FILE = "tokens.json";
}
