
#pragma once

#include "SQLiteDatabase.h"

class DatabaseSchema
{
public:
    static void createTables(SQLiteDatabase& database);
};
