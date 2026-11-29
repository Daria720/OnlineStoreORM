#pragma once
#include <string>
#include "ICustomerRepository.h"
#include "Database.h"

class SQLiteCustomerRepository : public ICustomerRepository
{
public:
    explicit SQLiteCustomerRepository(const std::string& databaseFile);

    int add(const Customer& customer) override;
    std::optional<Customer> findById(int id) override;
    std::vector<Customer> findAll() override;
    bool update(const Customer& customer) override;
    bool remove(int id) override;

private:
    using Storage = decltype(createStorage(""));
    Storage storage_;
};