#include "SQLiteCustomerRepository.h"
#include <stdexcept>

SQLiteCustomerRepository::SQLiteCustomerRepository(const std::string& databaseFile)
    : storage_(createStorage(databaseFile))
{
    storage_.on_open = [](sqlite3* db)
        {
            int rc = sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
            if (rc != SQLITE_OK)
            {
                throw std::runtime_error("Cannot enable foreign key constraints");
            }
        };
    storage_.sync_schema();
}

int SQLiteCustomerRepository::add(const Customer& customer)
{
    return storage_.insert(customer);
}

std::optional<Customer> SQLiteCustomerRepository::findById(int id)
{
    return storage_.get_optional<Customer>(id);
}

std::vector<Customer> SQLiteCustomerRepository::findAll()
{
    return storage_.get_all<Customer>();
}

bool SQLiteCustomerRepository::update(const Customer& customer)
{
    auto existing = storage_.get_optional<Customer>(customer.id);
    if (!existing)
    {
        return false;
    }
    storage_.update(customer);
    return true;
}

bool SQLiteCustomerRepository::remove(int id)
{
    auto existing = storage_.get_optional<Customer>(id);
    if (!existing)
    {
        return false;
    }
    storage_.remove<Customer>(id);
    return true;
}