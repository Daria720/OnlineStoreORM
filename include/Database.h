#pragma once
#include <string>
#include <sqlite_orm/sqlite_orm.h>
#include "Customer.h"
#include "Order.h"

inline auto createStorage(const std::string& filename)
{
    using namespace sqlite_orm;
    return make_storage(
        filename,
        make_table(
            "Customers",
            make_column("id", &Customer::id, primary_key().autoincrement()),
            make_column("fullName", &Customer::fullName, not_null()),
            make_column("email", &Customer::email, not_null()),
            make_column("city", &Customer::city, not_null()),
            make_column("loyaltyStatus", &Customer::loyaltyStatus, not_null())
        ),
        make_table(
            "Orders",
            make_column("id", &Order::id, primary_key().autoincrement()),
            make_column("customerId", &Order::customerId),
            make_column("orderDate", &Order::orderDate, not_null()),
            make_column("status", &Order::status, not_null()),
            make_column("totalAmount", &Order::totalAmount),
            foreign_key(&Order::customerId).references(&Customer::id)
        )
    );
}