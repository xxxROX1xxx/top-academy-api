#include "api.h"
#include "config.h"
#include <curl/curl.h>
#include <fstream>
#include <iostream>
#include <sstream>

namespace top_academy {

// Callback для записи ответа в строку
static size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    std::string* str = static_cast<std::string*>(userp);
    str->append(static_cast<char*>(contents), size * nmemb);
    return size * nmemb;
}

ApiClient::ApiClient() : curl_(nullptr) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl_ = curl_easy_init();
}

ApiClient::~ApiClient() {
    if (curl_) {
        curl_easy_cleanup(static_cast<CURL*>(curl_));
    }
    curl_global_cleanup();
}

std::string ApiClient::makeGetRequest(const std::string& url, const std::string& token) {
    if (!curl_) return "";

    std::string response;
    CURL* curl = static_cast<CURL*>(curl_);

    curl_easy_reset(curl);

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Accept: application/json, text/plain, */*");
    headers = curl_slist_append(headers, "Accept-Language: ru_RU, ru");
    headers = curl_slist_append(headers, "User-Agent: Mozilla/5.0 (X11; Linux x86_64; rv:150.0) Gecko/20100101 Firefox/150.0");
    headers = curl_slist_append(headers, "Sec-Fetch-Dest: empty");
    headers = curl_slist_append(headers, "Sec-Fetch-Mode: cors");
    headers = curl_slist_append(headers, "Sec-Fetch-Site: same-site");

    if (!token.empty()) {
        std::string auth_header = "Authorization: Bearer " + token;
        headers = curl_slist_append(headers, auth_header.c_str());
    }

    std::string origin_header = std::string("Origin: ") + config::ORIGIN;
    headers = curl_slist_append(headers, origin_header.c_str());

    std::string referer_header = std::string("Referer: ") + config::ORIGIN + "/";
    headers = curl_slist_append(headers, referer_header.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        return "";
    }

    return response;
}

std::string ApiClient::makePostRequest(const std::string& url, const std::string& body) {
    if (!curl_) return "";

    std::string response;
    CURL* curl = static_cast<CURL*>(curl_);

    curl_easy_reset(curl);

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, "Accept: application/json, text/plain, */*");
    headers = curl_slist_append(headers, "Accept-Language: ru_RU, ru");
    headers = curl_slist_append(headers, "Authorization: Bearer null");
    headers = curl_slist_append(headers, "User-Agent: Mozilla/5.0 (X11; Linux x86_64; rv:150.0) Gecko/20100101 Firefox/150.0");
    headers = curl_slist_append(headers, "Sec-Fetch-Dest: empty");
    headers = curl_slist_append(headers, "Sec-Fetch-Mode: cors");
    headers = curl_slist_append(headers, "Sec-Fetch-Site: same-site");

    std::string origin_header = std::string("Origin: ") + config::ORIGIN;
    headers = curl_slist_append(headers, origin_header.c_str());

    std::string referer_header = std::string("Referer: ") + config::ORIGIN + "/";
    headers = curl_slist_append(headers, referer_header.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        std::cerr << "curl_easy_perform() failed: " << curl_easy_strerror(res) << std::endl;
        return "";
    }

    return response;
}

std::optional<AuthResult> ApiClient::login(const std::string& username, const std::string& password) {
    std::string url = std::string(config::API_BASE_URL) + "/auth/login";

    nlohmann::json body;
    body["application_key"] = config::APPLICATION_KEY;
    body["id_city"] = nullptr;
    body["password"] = password;
    body["username"] = username;

    std::string response = makePostRequest(url, body.dump());

    if (response.empty()) {
        std::cerr << "Пустой ответ от сервера" << std::endl;
        return std::nullopt;
    }

    try {
        auto json = nlohmann::json::parse(response);

        if (json.contains("error")) {
            std::cerr << "Ошибка авторизации: " << json["error"] << std::endl;
            return std::nullopt;
        }

        AuthResult result = parseAuthResult(json);
        access_token_ = result.access_token;
        refresh_token_ = result.refresh_token;
        access_token_expires_ = std::time(nullptr) + result.expires_in_access;

        return result;
    } catch (const nlohmann::json::exception& e) {
        std::cerr << "Ошибка парсинга JSON: " << e.what() << std::endl;
        return std::nullopt;
    }
}

std::vector<Homework> ApiClient::getHomework(int group_id, int page, int status, int type) {
    std::vector<Homework> result;

    if (access_token_.empty()) {
        std::cerr << "Не авторизован. Сначала вызовите login()." << std::endl;
        return result;
    }

    // Автообновление токена если истёк
    if (isTokenExpired()) {
        std::cout << "Токен истёк, обновление... ";
        if (refreshToken()) {
            std::cout << "✓ Успешно\n";
        } else {
            std::cout << "❌ Ошибка\n";
            std::cerr << "Не удалось обновить токен. Требуется повторная авторизация." << std::endl;
            return result;
        }
    }

    std::ostringstream url_stream;
    url_stream << config::API_BASE_URL
               << "/homework/operations/list?"
               << "page=" << page
               << "&status=" << status
               << "&type=" << type
               << "&group_id=" << group_id;

    std::string response = makeGetRequest(url_stream.str(), access_token_);

    if (response.empty()) {
        std::cerr << "Пустой ответ от сервера" << std::endl;
        return result;
    }

    try {
        auto json = nlohmann::json::parse(response);

        if (!json.is_array()) {
            std::cerr << "Ожидался массив, получен: " << json.dump() << std::endl;
            return result;
        }

        for (const auto& item : json) {
            result.push_back(parseHomework(item));
        }
    } catch (const nlohmann::json::exception& e) {
        std::cerr << "Ошибка парсинга JSON: " << e.what() << std::endl;
    }

    return result;
}

bool ApiClient::downloadFile(const std::string& url, const std::string& output_path) {
    if (!curl_) return false;

    CURL* curl = static_cast<CURL*>(curl_);
    curl_easy_reset(curl);

    // Открываем файл для записи
    FILE* fp = fopen(output_path.c_str(), "wb");
    if (!fp) {
        std::cerr << "Не удалось открыть файл для записи: " << output_path << std::endl;
        return false;
    }

    // Callback для записи в файл
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, nullptr);  // default fwrite
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "Mozilla/5.0 (X11; Linux x86_64; rv:150.0) Gecko/20100101 Firefox/150.0");

    // Добавляем авторизацию если есть токен
    struct curl_slist* headers = nullptr;
    if (!access_token_.empty()) {
        std::string auth_header = "Authorization: Bearer " + access_token_;
        headers = curl_slist_append(headers, auth_header.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    }

    CURLcode res = curl_easy_perform(curl);

    if (headers) {
        curl_slist_free_all(headers);
    }
    fclose(fp);

    if (res != CURLE_OK) {
        std::cerr << "Ошибка скачивания: " << curl_easy_strerror(res) << std::endl;
        return false;
    }

    // Получаем HTTP код ответа
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

    if (http_code != 200) {
        std::cerr << "HTTP ошибка: " << http_code << std::endl;
        return false;
    }

    return true;
}

bool ApiClient::saveTokens(const std::string& filename) const {
    nlohmann::json j;
    j["access_token"] = access_token_;
    j["refresh_token"] = refresh_token_;
    j["access_token_expires"] = access_token_expires_;

    std::ofstream file(filename);
    if (!file) {
        return false;
    }
    file << j.dump(4);
    return true;
}

bool ApiClient::loadTokens(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) {
        return false;
    }

    try {
        nlohmann::json j;
        file >> j;
        access_token_ = j.value("access_token", "");
        refresh_token_ = j.value("refresh_token", "");
        access_token_expires_ = j.value("access_token_expires", static_cast<std::time_t>(0));
        return !access_token_.empty();
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

bool ApiClient::isTokenExpired() const {
    if (access_token_expires_ == 0) return true;
    // Обновляем за минуту до истечения
    return std::time(nullptr) >= (access_token_expires_ - 60);
}

bool ApiClient::refreshToken() {
    if (refresh_token_.empty()) {
        return false;
    }

    std::string url = std::string(config::API_BASE_URL) + "/auth/refresh";

    nlohmann::json body;
    body["application_key"] = config::APPLICATION_KEY;
    body["refresh_token"] = refresh_token_;

    std::string response = makePostRequest(url, body.dump());

    if (response.empty()) {
        std::cerr << "Пустой ответ при обновлении токена" << std::endl;
        return false;
    }

    try {
        auto json = nlohmann::json::parse(response);

        if (json.contains("error")) {
            std::cerr << "Ошибка обновления токена: " << json["error"] << std::endl;
            return false;
        }

        access_token_ = json.value("access_token", "");
        refresh_token_ = json.value("refresh_token", refresh_token_);
        int expires_in = json.value("expires_in_access", 3600);
        access_token_expires_ = std::time(nullptr) + expires_in;

        // Сохраняем обновлённые токены
        saveTokens(config::TOKENS_FILE);

        return !access_token_.empty();
    } catch (const nlohmann::json::exception& e) {
        std::cerr << "Ошибка парсинга JSON: " << e.what() << std::endl;
        return false;
    }
}

AuthResult parseAuthResult(const nlohmann::json& j) {
    AuthResult result;
    result.access_token = j.value("access_token", "");
    result.refresh_token = j.value("refresh_token", "");
    result.expires_in_access = j.value("expires_in_access", 0);
    result.expires_in_refresh = j.value("expires_in_refresh", 0);
    result.user.user_type = j.value("user_type", 0);
    result.user.user_role = j.value("user_role", "");

    if (j.contains("city_data") && j["city_data"].is_object()) {
        result.user.id_city = j["city_data"].value("id_city", 0);
        result.user.city_prefix = j["city_data"].value("prefix", "");
    }

    return result;
}

Homework parseHomework(const nlohmann::json& j) {
    Homework hw;
    hw.id = j.value("id", 0);
    hw.id_spec = j.value("id_spec", 0);
    hw.id_teach = j.value("id_teach", 0);
    hw.id_group = j.value("id_group", 0);
    hw.fio_teach = j.value("fio_teach", "");
    hw.theme = j.value("theme", "");
    hw.completion_time = j.value("completion_time", "");
    hw.creation_time = j.value("creation_time", "");
    hw.overdue_time = j.value("overdue_time", "");

    if (!j["filename"].is_null()) {
        hw.filename = j["filename"].get<std::string>();
    }
    if (!j["file_path"].is_null()) {
        hw.file_path = j["file_path"].get<std::string>();
    }

    hw.comment = j.value("comment", "");
    hw.name_spec = j.value("name_spec", "");
    hw.status = j.value("status", 0);

    // homework_stud
    if (j.contains("homework_stud") && !j["homework_stud"].is_null()) {
        const auto& hs = j["homework_stud"];
        Homework::StudentSubmission sub;
        sub.id = hs.value("id", 0);
        sub.creation_time = hs.value("creation_time", "");

        if (!hs["filename"].is_null()) {
            sub.filename = hs["filename"].get<std::string>();
        }
        if (!hs["file_path"].is_null()) {
            sub.file_path = hs["file_path"].get<std::string>();
        }
        if (!hs["mark"].is_null()) {
            sub.mark = hs["mark"].get<int>();
        }

        hw.homework_stud = sub;
    }

    // homework_comment
    if (j.contains("homework_comment") && !j["homework_comment"].is_null()) {
        const auto& hc = j["homework_comment"];
        Homework::TeacherComment tc;
        tc.date_updated = hc.value("date_updated", "");

        if (!hc["text_comment"].is_null()) {
            tc.text_comment = hc["text_comment"].get<std::string>();
        }
        if (!hc["attachment"].is_null()) {
            tc.attachment = hc["attachment"].get<std::string>();
        }
        if (!hc["attachment_path"].is_null()) {
            tc.attachment_path = hc["attachment_path"].get<std::string>();
        }

        hw.homework_comment = tc;
    }

    // cover_image
    if (!j["cover_image"].is_null()) {
        hw.cover_image = j["cover_image"].get<std::string>();
    }

    return hw;
}

} // namespace top_academy
