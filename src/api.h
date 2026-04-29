#pragma once

#include <string>
#include <vector>
#include <optional>
#include <ctime>
#include <nlohmann/json.hpp>

namespace top_academy {

struct Homework {
    int id;
    int id_spec;
    int id_teach;
    int id_group;
    std::string fio_teach;
    std::string theme;
    std::string completion_time;
    std::string creation_time;
    std::string overdue_time;
    std::optional<std::string> filename;
    std::optional<std::string> file_path;
    std::string comment;
    std::string name_spec;
    int status;

    // Информация о сдаче студентом
    struct StudentSubmission {
        int id;
        std::optional<std::string> filename;
        std::optional<std::string> file_path;
        std::optional<int> mark;
        std::string creation_time;
    };
    std::optional<StudentSubmission> homework_stud;

    // Комментарий преподавателя
    struct TeacherComment {
        std::optional<std::string> text_comment;
        std::optional<std::string> attachment;
        std::optional<std::string> attachment_path;
        std::string date_updated;
    };
    std::optional<TeacherComment> homework_comment;

    std::optional<std::string> cover_image;
};

struct User {
    int id_city;
    std::string user_role;
    int user_type;
    std::string city_prefix;
};

struct AuthResult {
    std::string access_token;
    std::string refresh_token;
    int expires_in_access;
    int expires_in_refresh;
    User user;
};

class ApiClient {
public:
    ApiClient();
    ~ApiClient();

    // Авторизация
    std::optional<AuthResult> login(const std::string& username, const std::string& password);

    // Обновление токена
    bool refreshToken();

    // Получение домашних заданий
    // status: 0=просроченные, 1=сданные, 2=на проверке, 3=текущие, 4=все
    std::vector<Homework> getHomework(int group_id = 4, int page = 1, int status = 3, int type = 0);

    // Скачивание файла
    bool downloadFile(const std::string& url, const std::string& output_path);

    // Сохранение/загрузка токенов
    bool saveTokens(const std::string& filename) const;
    bool loadTokens(const std::string& filename);

    bool isAuthenticated() const { return !access_token_.empty(); }
    bool isTokenExpired() const;

private:
    std::string makeGetRequest(const std::string& url, const std::string& token = "");
    std::string makePostRequest(const std::string& url, const std::string& body);

    void* curl_; // CURL* handle
    std::string access_token_;
    std::string refresh_token_;
    std::time_t access_token_expires_; // Время истечения access_token
};

// Парсинг JSON
Homework parseHomework(const nlohmann::json& j);
AuthResult parseAuthResult(const nlohmann::json& j);

} // namespace top_academy
