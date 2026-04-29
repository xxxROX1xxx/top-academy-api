# Top Academy API Client

Клиент для работы с API журнала Top Academy (journal.top-academy.ru).

## Возможности

- Авторизация по логину/паролю
- Получение списка домашних заданий
- Скачивание файлов заданий (только несданные)

## Зависимости

- CMake 3.14+
- libcurl
- nlohmann/json

## Сборка

```bash
mkdir build && cd build
cmake ..
make
```

## Настройка

Установи переменную окружения с API ключом:

```bash
export TOP_ACADEMY_KEY="твой_ключ"
```

Или добавь в `~/.bashrc` или `~/.zshrc`.

## Использование

```bash
# Авторизация и показ ДЗ
./top_academy_api <логин> <пароль>

# Использовать сохранённые токены
./top_academy_api --use-saved

# Скачать файлы заданий
./top_academy_api --use-saved --download
./top_academy_api --use-saved --download --output <путь>
```
