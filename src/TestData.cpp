#include "TestData.h"
#include "Database.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>

void prepareTestData(const std::string& databaseFile)
{
    std::filesystem::remove(databaseFile);

    auto storage = createStorage(databaseFile);
    storage.on_open = [](sqlite3* db)
        {
            if (sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr) != SQLITE_OK)
            {
                throw std::runtime_error("Cannot enable foreign keys");
            }
        };
    storage.open_forever();
    storage.sync_schema();

    std::vector<Customer> customers = {
        {0, "Olena Kovalenko", "olena.k@example.com", "Kyiv", "VIP"},
        {0, "Taras Bondarenko", "taras.b@example.com", "Lviv", "Regular"},
        {0, "Iryna Melnyk", "iryna.m@example.com", "Kyiv", "VIP"},
        {0, "Maksym Shevchenko", "maksym.s@example.com", "Dnipro", "New"},
        {0, "Sofiia Tkachenko", "sofiia.t@example.com", "Odesa", "Regular"}
    };

    std::vector<int> customerIds;
    for (const auto& c : customers)
    {
        customerIds.push_back(storage.insert(c));
    }

    std::vector<Order> orders = {
        {0, customerIds[0], "2026-09-02", "Delivered", 4200.0},
        {0, customerIds[0], "2026-09-18", "Delivered", 1850.0},
        {0, customerIds[0], "2026-10-11", "Processing", 6400.0},

        {0, customerIds[1], "2026-08-14", "Delivered", 950.0},
        {0, customerIds[1], "2026-09-20", "Cancelled", 1200.0},
        {0, customerIds[1], "2026-10-05", "Delivered", 2300.0},

        {0, customerIds[2], "2026-07-19", "Delivered", 5100.0},
        {0, customerIds[2], "2026-08-29", "Delivered", 3400.0},
        {0, customerIds[2], "2026-10-15", "Shipped", 2750.0},

        {0, customerIds[3], "2026-06-25", "Delivered", 680.0},
        {0, customerIds[3], "2026-09-03", "Delivered", 1450.0},
        {0, customerIds[3], "2026-10-19", "Processing", 890.0},

        {0, customerIds[4], "2026-05-12", "Delivered", 3100.0},
        {0, customerIds[4], "2026-08-07", "Delivered", 4900.0},
        {0, customerIds[4], "2026-10-01", "Shipped", 1720.0}
    };

    for (const auto& ord : orders)
    {
        storage.insert(ord);
    }

    std::cout << "Test database prepared (" << databaseFile << ")\n";
    std::cout << "Customers count: " << storage.count<Customer>() << '\n';
    std::cout << "Orders count:    " << storage.count<Order>() << "\n\n";
}