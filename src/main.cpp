#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <sqlite3.h>
#include <sqlite_orm/sqlite_orm.h>

#include "Customer.h"
#include "Order.h"
#include "Database.h"
#include "ICustomerRepository.h"
#include "SQLiteCustomerRepository.h"
#include "TestData.h"

int insertCustomerRaw(sqlite3* db, const Customer& customer)
{
    const char* sql = R"(
        INSERT INTO Customers (fullName, email, city, loyaltyStatus)
        VALUES (?, ?, ?, ?);
    )";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    int rc = sqlite3_bind_text(stmt, 1, customer.fullName.c_str(), -1, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 2, customer.email.c_str(), -1, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 3, customer.city.c_str(), -1, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 4, customer.loyaltyStatus.c_str(), -1, SQLITE_TRANSIENT);

    if (rc != SQLITE_OK)
    {
        std::string err = sqlite3_errmsg(db);
        sqlite3_finalize(stmt);
        throw std::runtime_error(err);
    }

    if (sqlite3_step(stmt) != SQLITE_DONE)
    {
        std::string err = sqlite3_errmsg(db);
        sqlite3_finalize(stmt);
        throw std::runtime_error(err);
    }

    int id = static_cast<int>(sqlite3_last_insert_rowid(db));
    sqlite3_finalize(stmt);
    return id;
}

std::optional<Customer> findCustomerByIdRaw(sqlite3* db, int id)
{
    const char* sql = R"(
        SELECT id, fullName, email, city, loyaltyStatus
        FROM Customers
        WHERE id = ?;
    )";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        throw std::runtime_error(sqlite3_errmsg(db));
    }

    if (sqlite3_bind_int(stmt, 1, id) != SQLITE_OK)
    {
        std::string err = sqlite3_errmsg(db);
        sqlite3_finalize(stmt);
        throw std::runtime_error(err);
    }

    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW)
    {
        Customer c;
        c.id = sqlite3_column_int(stmt, 0);
        c.fullName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        c.email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        c.city = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        c.loyaltyStatus = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        sqlite3_finalize(stmt);
        return c;
    }

    if (rc != SQLITE_DONE)
    {
        std::string err = sqlite3_errmsg(db);
        sqlite3_finalize(stmt);
        throw std::runtime_error(err);
    }

    sqlite3_finalize(stmt);
    return std::nullopt;
}

void runRawVsOrmDemo()
{
    const std::string dbFile = "store_compare.db";
    std::filesystem::remove(dbFile);

    std::cout << "1. RAW SQLITE C API vs SQLITE_ORM\n";
    sqlite3* db = nullptr;
    if (sqlite3_open(dbFile.c_str(), &db) != SQLITE_OK)
    {
        std::string err = sqlite3_errmsg(db);
        sqlite3_close(db);
        throw std::runtime_error(err);
    }

    const char* createSql = R"(
        CREATE TABLE IF NOT EXISTS Customers (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            fullName TEXT NOT NULL,
            email TEXT NOT NULL,
            city TEXT NOT NULL,
            loyaltyStatus TEXT NOT NULL
        );
    )";

    char* errMsg = nullptr;
    if (sqlite3_exec(db, createSql, nullptr, nullptr, &errMsg) != SQLITE_OK)
    {
        std::string err = errMsg ? errMsg : "SQL error";
        sqlite3_free(errMsg);
        sqlite3_close(db);
        throw std::runtime_error(err);
    }

    Customer rawCust{ 0, "Andrii Savchenko", "andrii.s@example.com", "Kharkiv", "Regular" };
    int rawId = insertCustomerRaw(db, rawCust);
    auto foundRaw = findCustomerByIdRaw(db, rawId);
    std::cout << "[Raw C API] Inserted ID: " << rawId;
    if (foundRaw)
    {
        std::cout << " -> Found: " << foundRaw->fullName << " (" << foundRaw->city << ")\n";
    }
    sqlite3_close(db);

    auto storage = createStorage(dbFile);
    storage.sync_schema();

    Customer ormCust{ 0, "Natalia Moroz", "natalia.m@example.com", "Kyiv", "VIP" };
    int ormId = storage.insert(ormCust);
    auto foundOrm = storage.get_optional<Customer>(ormId);
    std::cout << "[sqlite_orm] Inserted ID: " << ormId;
    if (foundOrm)
    {
        std::cout << " -> Found: " << foundOrm->fullName << " (" << foundOrm->city << ")\n";
    }
    std::cout << '\n';
}

void runRepositoryDemo(const std::string& dbFile)
{
    std::cout << "2. REPOSITORY CRUD DEMONSTRATION\n";
    SQLiteCustomerRepository sqliteRepo(dbFile);
    ICustomerRepository& repo = sqliteRepo;

    Customer newCust{ 0, "Bohdan Kravets", "bohdan.k@example.com", "Vinnytsia", "New" };
    int id = repo.add(newCust);
    std::cout << "CREATE -> Added customer ID: " << id << '\n';

    auto found = repo.findById(id);
    if (found)
    {
        std::cout << "READ   -> " << found->fullName << " | " << found->city << " | " << found->loyaltyStatus << '\n';
        found->loyaltyStatus = "VIP";
        bool updated = repo.update(*found);
        auto afterUpdate = repo.findById(id);
        std::cout << "UPDATE -> Success: " << std::boolalpha << updated
            << ", New status: " << (afterUpdate ? afterUpdate->loyaltyStatus : "N/A") << '\n';
    }

    std::cout << "READ ALL (" << repo.findAll().size() << " customers):\n";
    for (const auto& c : repo.findAll())
    {
        std::cout << "  #" << c.id << " " << c.fullName << " (" << c.city << ", " << c.loyaltyStatus << ")\n";
    }

    bool removed = repo.remove(id);
    std::cout << "DELETE -> Removed ID " << id << ": " << std::boolalpha << removed
        << ", Exists after: " << repo.findById(id).has_value() << "\n\n";
}

void runQueriesDemo(const std::string& dbFile)
{
    using namespace sqlite_orm;
    auto storage = createStorage(dbFile);
    storage.sync_schema();

    std::cout << "3. ORM QUERIES (FILTER, SORT, LIMIT, AGGREGATES, JOIN)\n";

    std::cout << "1) Filter (VIP customers from Kyiv):\n";
    auto vipKyiv = storage.get_all<Customer>(
        where(c(&Customer::loyaltyStatus) == "VIP" and c(&Customer::city) == "Kyiv")
    );
    for (const auto& c : vipKyiv)
    {
        std::cout << "  " << c.id << " | " << c.fullName << " | " << c.email << '\n';
    }

    std::cout << "2) Sort & Limit (Top 3 most expensive orders):\n";
    auto topOrders = storage.get_all<Order>(
        order_by(&Order::totalAmount).desc(),
        limit(3)
    );
    for (const auto& o : topOrders)
    {
        std::cout << "  Order #" << o.id << " | Date: " << o.orderDate << " | Amount: " << o.totalAmount << '\n';
    }

    std::cout << "3) Aggregates & GROUP BY:\n";
    auto totalOrders = storage.count<Order>();
    auto totalRevenue = storage.sum(&Order::totalAmount);
    auto avgOrder = storage.avg(&Order::totalAmount);
    std::cout << "  Total orders: " << totalOrders
        << ", Total revenue: " << (totalRevenue ? *totalRevenue : 0.0)
        << ", Average check: " << std::fixed << std::setprecision(2) << avgOrder << '\n';

    auto spentByCustomer = storage.select(
        columns(&Order::customerId, sum(&Order::totalAmount)),
        group_by(&Order::customerId)
    );
    for (const auto& [custId, sumAmount] : spentByCustomer)
    {
        std::cout << "  Customer ID " << custId << " -> Total spent: " << (sumAmount ? *sumAmount : 0.0) << '\n';
    }

    std::cout << "4) INNER JOIN (Delivered orders over 2000 UAH with customer name):\n";
    auto joined = storage.select(
        columns(&Customer::fullName, &Order::orderDate, &Order::status, &Order::totalAmount),
        inner_join<Order>(on(c(&Customer::id) == &Order::customerId)),
        where(c(&Order::status) == "Delivered" and c(&Order::totalAmount) > 2000.0),
        order_by(&Order::totalAmount).desc()
    );
    for (const auto& [name, date, status, amount] : joined)
    {
        std::cout << "  " << name << " | " << date << " | " << status << " | " << amount << '\n';
    }
    std::cout << '\n';
}

void runTransactionsDemo(const std::string& dbFile)
{
    using namespace sqlite_orm;
    auto storage = createStorage(dbFile);
    storage.on_open = [](sqlite3* db)
        {
            if (sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr) != SQLITE_OK)
            {
                throw std::runtime_error("Cannot enable foreign keys");
            }
        };
    storage.sync_schema();

    std::cout << " 4. TRANSACTIONS (COMMIT, ROLLBACK, WITHOUT TRANSACTION)\n";

    std::cout << "[Scenario A: Successful COMMIT]\n";
    std::cout << "Before -> Customers: " << storage.count<Customer>() << ", Orders: " << storage.count<Order>() << '\n';
    bool committed = storage.transaction([&]()
        {
            Customer c{ 0, "Yulia Hrytsenko", "yulia.h@example.com", "Kharkiv", "New" };
            int newCustId = storage.insert(c);
            Order firstOrder{ 0, newCustId, "2026-10-25", "Processing", 3150.0 };
            storage.insert(firstOrder);
            return true;
        });
    std::cout << "Committed: " << std::boolalpha << committed << '\n';
    std::cout << "After  -> Customers: " << storage.count<Customer>() << ", Orders: " << storage.count<Order>() << "\n\n";

    std::cout << "[Scenario B: Failed second operation -> ROLLBACK]\n";
    std::cout << "Before -> Customers: " << storage.count<Customer>() << ", Orders: " << storage.count<Order>() << '\n';
    try
    {
        storage.transaction([&]()
            {
                Customer c{ 0, "Ghost Customer", "ghost@example.com", "Poltava", "New" };
                int tempId = storage.insert(c);
                std::cout << "  Inserted temp customer ID: " << tempId << ", now inserting invalid order...\n";
                Order invalidOrder{ 0, -1, "2026-10-26", "Processing", 999.0 };
                storage.insert(invalidOrder);
                return true;
            });
    }
    catch (const std::exception& ex)
    {
        std::cout << "  Exception caught: " << ex.what() << " -> Transaction rolled back!\n";
    }
    auto ghostCheck = storage.get_all<Customer>(where(c(&Customer::fullName) == "Ghost Customer"));
    std::cout << "After  -> Customers: " << storage.count<Customer>() << ", Orders: " << storage.count<Order>()
        << ", Ghost exists: " << std::boolalpha << !ghostCheck.empty() << "\n\n";

    std::cout << "[Scenario C: Without explicit transaction (partial write)]\n";
    const std::string noTxDb = "store_no_tx.db";
    std::filesystem::remove(noTxDb);
    auto noTxStorage = createStorage(noTxDb);
    noTxStorage.on_open = [](sqlite3* db)
        {
            sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
        };
    noTxStorage.sync_schema();

    try
    {
        Customer c{ 0, "Partial Customer", "partial@example.com", "Lviv", "New" };
        int id = noTxStorage.insert(c);
        std::cout << "  Inserted customer ID: " << id << '\n';
        Order invalidOrder{ 0, -1, "2026-10-26", "Processing", 500.0 };
        noTxStorage.insert(invalidOrder);
    }
    catch (const std::exception& ex)
    {
        std::cout << "  Exception caught: " << ex.what() << '\n';
    }
    std::cout << "After  -> Customers: " << noTxStorage.count<Customer>()
        << ", Orders: " << noTxStorage.count<Order>() << " (inconsistent state!)\n";
}

int main()
{
    try
    {
        const std::string mainDb = "online_store.db";
        runRawVsOrmDemo();
        prepareTestData(mainDb);
        runRepositoryDemo(mainDb);
        runQueriesDemo(mainDb);
        runTransactionsDemo(mainDb);
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Fatal error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}