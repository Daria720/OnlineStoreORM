#pragma once
#include <optional>
#include <vector>
#include "Customer.h"

class ICustomerRepository
{
public:
    virtual ~ICustomerRepository() = default;

    virtual int add(const Customer& customer) = 0;
    virtual std::optional<Customer> findById(int id) = 0;
    virtual std::vector<Customer> findAll() = 0;
    virtual bool update(const Customer& customer) = 0;
    virtual bool remove(int id) = 0;
};