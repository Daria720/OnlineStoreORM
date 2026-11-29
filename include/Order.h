#pragma once
#include <string>

struct Order
{
    int id = 0;
    int customerId = 0;
    std::string orderDate;
    std::string status;
    double totalAmount = 0.0;
};