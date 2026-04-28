#include <iostream>
#include <string>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <map>
#include "api.h"
#include "config.h"

namespace fs = std::filesystem;

void printHomework(const top_academy::Homework& hw, int index) {
    std::cout << "[" << index << "] ";
    std::cout << hw.name_spec << " | " << hw.theme << "\n";
    std::cout << "    Преподаватель: " << hw.fio_teach << "\n";
    std::cout << "    Срок: " << hw.completion_time;

    if (hw.homework_stud.has_value() && hw.homework_stud->mark.has_value()) {
        std::cout << " | Оценка: " << hw.homework_stud->mark.value();
    }
    std::cout << "\n\n";
}

void printHomeworkDetails(const top_academy::Homework& hw) {
    std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n";
    std::cout << "Предмет: " << hw.name_spec << "\n";
    std::cout << "Тема: " << hw.theme << "\n";
    std::cout << "Преподаватель: " << hw.fio_teach << "\n";
    std::cout << "Срок сдачи: " << hw.completion_time << "\n";

    if (!hw.comment.empty()) {
        std::cout << "Комментарий: " << hw.comment << "\n";
    }

    if (hw.homework_stud.has_value()) {
        std::cout << "\n📊 Сдача:\n";
        std::cout << "  Дата сдачи: " << hw.homework_stud->creation_time << "\n";
        if (hw.homework_stud->mark.has_value()) {
            std::cout << "  Оценка: " << hw.homework_stud->mark.value() << "\n";
        }
        if (hw.homework_stud->file_path.has_value()) {
            std::cout << "  Файл: " << hw.homework_stud->file_path.value() << "\n";
        }
    }

    if (hw.homework_comment.has_value() && hw.homework_comment->text_comment.has_value()) {
        if (!hw.homework_comment->text_comment->empty()) {
            std::cout << "\n💬 Комментарий преподавателя: "
                      << hw.homework_comment->text_comment.value() << "\n";
        }
    }

    if (hw.file_path.has_value()) {
        std::cout << "\n📎 Файл задания: " << hw.file_path.value() << "\n";
    }

    std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n";
}

void printUsage(const char* program) {
    std::cout << "Использование:\n";
    std::cout << "  " << program << " <логин> <пароль>          - авторизация и показ ДЗ\n";
    std::cout << "  " << program << " --use-saved               - использовать сохранённые токены\n";
    std::cout << "  " << program << " --download                - скачать файлы (текущие и просроченные)\n";
    std::cout << "  " << program << " --download --output <путь> - скачать в указанную папку\n";
    std::cout << "  " << program << " --help                    - показать справку\n";
}

// Извлекает имя файла из URL
std::string getFilenameFromUrl(const std::string& url) {
    size_t pos = url.find_last_of('/');
    if (pos != std::string::npos) {
        return url.substr(pos + 1);
    }
    return "file";
}

// Создаёт безопасное имя файла (сохраняет кириллицу)
std::string safeFilename(const std::string& name) {
    std::string result;
    for (size_t i = 0; i < name.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);

        // ASCII буквенно-цифровые и безопасные символы
        if (std::isalnum(c) || c == '.' || c == '-' || c == '_') {
            result += c;
        } else if (c == ' ') {
            result += '_';
        } else if (c >= 0xC0) {
            // Кириллица и другие UTF-8 символы (многобайтовые)
            // Сохраняем как есть, но не добавляем в имя файла проблемные символы
            result += name[i];
        } else if ((c & 0xC0) == 0x80 && i > 0) {
            // Продолжение UTF-8 последовательности
            result += name[i];
        }
    }
    return result;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    std::string arg1 = argv[1];

    if (arg1 == "--help" || arg1 == "-h") {
        printUsage(argv[0]);
        return 0;
    }

    bool download_mode = (arg1 == "--download" || (argc > 2 && std::string(argv[2]) == "--download"));
    std::string output_dir = "downloads";

    // Парсим аргументы
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--output" && i + 1 < argc) {
            output_dir = argv[i + 1];
            i++;  // пропускаем следующий аргумент
        }
    }

    top_academy::ApiClient client;

    // Пытаемся загрузить сохранённые токены
    if (client.loadTokens(config::TOKENS_FILE)) {
        std::cout << "✓ Загружены сохранённые токены\n";
    }

    // Если нужно авторизоваться
    bool need_auth = (arg1 != "--use-saved" && arg1 != "--download") || !client.isAuthenticated();

    if (need_auth && arg1 != "--use-saved" && arg1 != "--download") {
        if (argc < 3) {
            std::cerr << "Ошибка: укажите логин и пароль\n";
            printUsage(argv[0]);
            return 1;
        }

        std::string username = argv[1];
        std::string password = argv[2];

        std::cout << "Авторизация... ";

        auto auth_result = client.login(username, password);
        if (!auth_result.has_value()) {
            std::cerr << "❌ Ошибка авторизации\n";
            return 1;
        }

        std::cout << "✓ Успешно\n";
        std::cout << "Пользователь: " << auth_result->user.user_role << "\n";
        std::cout << "Город: " << auth_result->user.id_city
                  << " (" << auth_result->user.city_prefix << ")\n\n";

        // Сохраняем токены
        if (client.saveTokens(config::TOKENS_FILE)) {
            std::cout << "✓ Токены сохранены в " << config::TOKENS_FILE << "\n\n";
        }
    }

    if (!client.isAuthenticated()) {
        std::cerr << "❌ Не авторизован. Укажите логин и пароль.\n";
        return 1;
    }

    // Получаем домашние задания (текущие и просроченные)
    std::cout << "Загрузка домашних заданий...\n\n";

    // status=3 - текущие (не сданные)
    auto homework = client.getHomework(config::DEFAULT_GROUP_ID, 1, 3);
    // status=0 - просроченные
    auto overdue = client.getHomework(config::DEFAULT_GROUP_ID, 1, 0);

    // Объединяем
    homework.insert(homework.end(), overdue.begin(), overdue.end());

    if (homework.empty()) {
        std::cout << "Домашних заданий не найдено.\n";
        return 0;
    }

    std::cout << "Найдено домашних заданий: " << homework.size() << "\n\n";

    // Режим скачивания
    if (download_mode) {
        fs::create_directories(output_dir);

        // Получаем текущую дату (YYYY-MM-DD)
        std::time_t now = std::time(nullptr);
        std::tm* tm_now = std::localtime(&now);
        char date_buf[11];
        std::strftime(date_buf, sizeof(date_buf), "%Y-%m-%d", tm_now);
        std::string current_date(date_buf);

        int downloaded = 0;

        // Счётчик для уникальности имён (тема -> количество)
        std::map<std::string, int> theme_counter;

        for (size_t i = 0; i < homework.size(); i++) {
            const auto& hw = homework[i];

            // Проверяем: НЕ сдано (нет homework_stud)
            bool not_submitted = !hw.homework_stud.has_value();

            // Скачиваем только если НЕ сдано
            if (!not_submitted) {
                continue;  // Пропускаем сданные
            }

            std::cout << "[" << i << "] " << hw.theme << " [НЕ СДАНО]\n";

            if (hw.file_path.has_value()) {
                // Имя файла: дата_тема_N
                std::string safe_theme = safeFilename(hw.theme);
                std::string ext = getFilenameFromUrl(hw.file_path.value());
                size_t dot_pos = ext.find_last_of('.');
                ext = (dot_pos != std::string::npos) ? ext.substr(dot_pos) : "";

                // Увеличиваем счётчик для этой темы
                theme_counter[safe_theme]++;
                int num = theme_counter[safe_theme];

                std::string filename = current_date + "_" + safe_theme + "_" + std::to_string(num) + ext;
                std::string output_path = output_dir + "/" + filename;

                if (client.downloadFile(hw.file_path.value(), output_path)) {
                    std::cout << "  ✓ Файл задания: " << output_path << "\n";
                    downloaded++;
                } else {
                    std::cout << "  ❌ Ошибка скачивания\n";
                }
            }
        }

        std::cout << "\nСкачано файлов: " << downloaded << "\n";
        return 0;
    }

    // Обычный вывод списка
    for (size_t i = 0; i < homework.size(); i++) {
        printHomework(homework[i], i);
    }

    std::cout << "Команды:\n";
    std::cout << "  --download       - скачать все файлы\n";
    std::cout << "  --download <N>   - скачать файл задания #N\n";

    return 0;
}
