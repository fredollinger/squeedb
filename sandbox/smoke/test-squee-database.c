#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "squee-structures.h"

int main() {
	char *cols_names[] = {"First Name", "Last Name", "Age", "Hourly Rate"};
	char *datatypes[] = {"CHAR", "CHAR", "INT", "FLOAT"};
	char *cols_data[] = {"John", "Doe", "42", "20.20"};
	char *cols_data2[] = {"Robert", "Cratchet", "25", "1.25"};
    Database *db = squee_new_empty_database();
    // Database *db2 = squee_new_empty_database();

    Table *table2 = squee_create_table("Managers", 4, cols_names, datatypes);
    squee_append_table(db, table2);

    Table *table = squee_create_table("Employees", 4, cols_names, datatypes);
    // squee_print_table(db->table);
    squee_append_table(db, table);
    // squee_print_table(db->table);

    Row *row = squee_create_row(table->header, cols_data, 4);
    squee_append_row("Employees", db, row);
    row = squee_create_row(table->header, cols_data2, 4);
    squee_append_row("Employees", db, row);

/*
    squee_write_database_to_file("smoke.db", db);
    Database *db2 = squee_read_database_from_file("smoke.db");
    squee_compare_databases(db, db2);

    squee_write_database_to_file("smoke2.db", db);
    Database *db3 = squee_read_database_from_file("smoke2.db");
    squee_compare_databases(db, db3);
*/
}
