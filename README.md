# OnlineStoreORM (Лабораторна робота № 8, Варіант 4)

Консольний застосунок C++20 для роботи з базою даних SQLite через бібліотеку `sqlite_orm` та SQLite C API на прикладі предметної області **«Система обробки замовлень інтернет-магазину»** (`Customer` 1:N `Order`).

## Структура проєкту
- `include/Customer.h`, `include/Order.h` — моделі сутностей.
- `include/Database.h` — конфігурація ORM-відображення (`make_storage`, `make_table`, `foreign_key`).
- `include/ICustomerRepository.h`, `include/SQLiteCustomerRepository.h`, `src/SQLiteCustomerRepository.cpp` — реалізація патерна Repository.
- `include/TestData.h`, `src/TestData.cpp` — генерація тестового набору даних (5 клієнтів, 15 замовлень).
- `src/main.cpp` — демонстраційні сценарії (Raw SQLite C API vs ORM, CRUD, вибірки/агрегація/JOIN, транзакції COMMIT/ROLLBACK).

## Збирання та запуск
```bash
cmake --preset default
cmake --build build
./build/OnlineStoreORM.exe# OnlineStoreORM (Лабораторна робота № 8, Варіант 4)

Консольний застосунок C++20 для роботи з базою даних SQLite через бібліотеку `sqlite_orm` та SQLite C API на прикладі предметної області **«Система обробки замовлень інтернет-магазину»** (`Customer` 1:N `Order`).

## Структура проєкту
- `include/Customer.h`, `include/Order.h` — моделі сутностей.
- `include/Database.h` — конфігурація ORM-відображення (`make_storage`, `make_table`, `foreign_key`).
- `include/ICustomerRepository.h`, `include/SQLiteCustomerRepository.h`, `src/SQLiteCustomerRepository.cpp` — реалізація патерна Repository.
- `include/TestData.h`, `src/TestData.cpp` — генерація тестового набору даних (5 клієнтів, 15 замовлень).
- `src/main.cpp` — демонстраційні сценарії (Raw SQLite C API vs ORM, CRUD, вибірки/агрегація/JOIN, транзакції COMMIT/ROLLBACK).

## Збирання та запуск
```bash
cmake --preset default
cmake --build build
./build/OnlineStoreORM.exe