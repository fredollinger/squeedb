#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "squee-structures.h"

// Helper Functions

// Fixture Functions

Header* fixture_create_header() {
	char *cols[] = {"First Name", "CHAR", "Last Name", "CHAR", "Age", "INT", "Hourly Rate", "FLOAT"};
    Header *header = squee_new_header_with_columns(0, 4, cols);
    return header;
}

Header* fixture_create_header2() {
	char *cols[] = {"First Name", "CHAR", "Last Name", "CHAR", "Age", "INT"};
    Header *header = squee_new_header_with_columns(0, 3, cols);
    return header;
}

Header* fixture_create_header3() {
	char *cols[] = {"First Name", "CHAR", "Last Name", "CHAR", "Bob", "CHAR"};
    Header *header = squee_new_header_with_columns(0, 3, cols);
    return header;
}

Row* fixture_create_row() {
    Header *header = fixture_create_header();
	char *cols[] = {"John", "Doe", "42", "4.25"};
    return squee_create_row(header, cols, 4);
}

Row* fixture_create_row2() {
    Header *header = fixture_create_header();
	char *cols[] = {"Robert", "Cratchet", "25", "1.25"};
    return squee_create_row(header, cols, 4);
}

Table* fixture_create_table(char *name) {
	char *col_names[] = {"First Name", "Last Name", "Age", "Hourly Rate"};
	char *datatypes[] = {"CHAR", "CHAR", "INT", "FLOAT"};
    Table *table = squee_create_table(name, 4, col_names, datatypes);
    return table;
}

// Check Functions

void check_empty_table(Table *table) {
    assert (SQUEE_HEAD == table->field_t);
    assert (SQUEE_TAIL == table->next->field_t);
}

// Ensure an empty Header is correct
void check_empty_header(Header *header) {
    assert (SQUEE_HEAD == header->field_t);
    assert (SQUEE_HEAD == header->field_t);
    assert (NULL == header->next);
}

// Ensure an empty Row is correct
void check_empty_row_list(RowList *row_list) {
    Row *row = row_list->first_row;
    assert (SQUEE_TAIL == row->field_t);
    assert (NULL == row->next_row);
}

void check_row(Row *row) {
    printf("check_row type [%i] \n", row->field_t);
    assert (SQUEE_DATA == row->field_t);
    RowNode *node = row->next_row_node;

    node = node->next;
    printf("check_row type [%i] == 2 \n", row->field_t);
    assert (SQUEE_STRING == node->field_t);
    printf("check_row 1st [%s] \n", node->data.s);
    assert (0 == strcmp("John", node->data.s));

    node = node->next;
    printf("check_row type [%i] \n", row->field_t);
    assert (SQUEE_STRING == node->field_t);
    assert (0 == strcmp("Doe", node->data.s));

    node = node->next; printf("check_row type [%i] \n", row->field_t);
    assert (SQUEE_INT == node->field_t);
    assert (42 == node->data.i);

    node = node->next;
    printf("check_row type [%i] \n", row->field_t);
    assert (SQUEE_FLOAT == node->field_t);
    printf("check_row() [%f] \n", node->data.f);
    assert (4.25 == node->data.f);

    node = node->next;
    assert (SQUEE_TAIL == node->field_t);
}

void check_row_list(RowList *row_list) {
    Row *curr = row_list->first_row;
    assert (SQUEE_DATA == curr->field_t);
    check_row(curr);
    curr = curr->next_row;
    // TODO Need to use NULL as the end instead
    assert (SQUEE_TAIL == curr->field_t);
    assert (NULL == curr->next_row);
}

void check_header(Header *header) {
    // printf("check_header() [%i] \n", header->field_t);
    assert (SQUEE_HEAD == header->field_t);

    header = header->next;
    assert (SQUEE_STRING == header->field_t);
    assert (0 == strcmp("First Name", header->field_name));

    header = header->next;
    assert (SQUEE_STRING == header->field_t);
    assert (0 == strcmp("Last Name", header->field_name));

    header = header->next;
    assert (SQUEE_INT == header->field_t);
    assert (0 == strcmp("Age", header->field_name));

    header = header->next;
    assert (SQUEE_FLOAT == header->field_t);
    assert (0 == strcmp("Hourly Rate", header->field_name));
}

void check_table(Database *db) {
    assert (SQUEE_HEAD == db->table->field_t);
    Table *curr = db->table->next;
    assert (SQUEE_DATA == curr->field_t);
    assert (0 == strcmp("Employees", curr->name));
    assert (SQUEE_TAIL == curr->next->field_t);
}

// Unit Tests

void test_squee_new_empty_header() {
    Header *header = squee_new_empty_header();
    check_empty_header(header);
    // TODO Delete Header
}

void test_squee_header_add_column() {
    // Setup
    Header *header = squee_new_empty_header();
    // Keep a pointer to the header as the header var will change after
    // each call of squee_header_add_column()
    Header *head = header;
    Header *last = header;

    last = squee_header_add_column(last, "First Name", SQUEE_STRING);
    last = squee_header_add_column(last, "Last Name", SQUEE_STRING);
    last = squee_header_add_column(last, "Age", SQUEE_INT);
    last = squee_header_add_column(last, "Hourly Rate", SQUEE_FLOAT);

    // Start testing
    assert (SQUEE_HEAD == head->field_t);

    Header *h = head->next;
    assert (SQUEE_STRING == h->field_t);
    assert (0 == strcmp("First Name", h->field_name));

    h = h->next;
    assert (SQUEE_STRING == h->field_t);
    assert (0 == strcmp("Last Name", h->field_name));

    h = h->next;
    assert (SQUEE_INT == h->field_t);
    assert (0 == strcmp("Age", h->field_name));

    h = h->next;
    assert (SQUEE_FLOAT == h->field_t);
    assert (0 == strcmp("Hourly Rate", h->field_name));

    assert (NULL == h->next);
}

void test_squee_new_empty_row_list() {
    RowList *row_list = squee_new_empty_row_list();
    check_empty_row_list(row_list);
}

void test_squee_new_empty_database() {
    Database *db = squee_new_empty_database();
    check_empty_table(db->table);
    assert(0 == db->number_of_tables);
}

// For now this is just a wrapper on malloc so no test is needed
void test_squee_new_empty_table_list() {
    Table *table = squee_new_empty_table_list();
    assert(0 == table->number_of_rows);
    return;
}

/*
void test_squee_new_table_with_header() {
	char *cols[] = {"John", "Doe", "42", "4.25"};
    Table *table = squee_new_table_with_header("Employees", 0, 4, cols);

    squee_print_header(table->header);

    Header *header = table->header->next;
    assert (0 == strcmp("Employees", table->name));

    assert (SQUEE_HEAD == table->header->field_t);
    assert (0 == strcmp("John", header->field_name));

    header = header->next;
    printf("field name [%s] \n", header->field_name);
    // assert (0 == strcmp("Doe", header->field_name));

    header = header->next;
    printf("field name [%s] \n", header->field_name);
    // assert (0 == strcmp("42", header->field_name));

    header = header->next;
    assert (0 == strcmp("4.25", header->field_name));

    header = header->next;
    assert (SQUEE_TAIL == header->field_t);
}
*/

// Testing squee_new_header_with_columns()
void test_squee_new_header_with_columns() {
    Header *header = fixture_create_header();

    assert (SQUEE_HEAD == header->field_t);

    header = header->next;
    assert (0 == strcmp("First Name", header->field_name));
    printf("test_squee_new_header_with_columns() [%i] \n", header->field_t);
    assert (SQUEE_STRING == header->field_t);

    header = header->next;
    assert (0 == strcmp("Last Name", header->field_name));
    assert (SQUEE_STRING == header->field_t);

    header = header->next;
    assert (0 == strcmp("Age", header->field_name));
    assert (SQUEE_INT == header->field_t);
}

void test_squee_create_row() {
    Header *header = fixture_create_header();
    check_header(header);
	char *cols[] = {"John", "Doe", "42", "4.25"};
    Row *row = squee_create_row(header, cols, 4);
    check_row(row);
}

void test_squee_create_header_with_columns() {
	char *col_names[] = {"First Name", "Last Name", "Age", "Hourly Rate"};
	char *datatypes[] = {"CHAR", "CHAR", "INT", "FLOAT"};
    Header *header = squee_create_header_with_columns(4, col_names, datatypes);
    check_header(header);
}


void test_squee_append_table() {
    Database *db = squee_new_empty_database();
    Table *table = fixture_create_table("Employees");
    check_header(table->header);
    assert (true == squee_append_table(db, table));
    assert (1 == db->number_of_tables);
    squee_print_table(db->table);
    assert (false == squee_append_table(db, table));
    squee_print_table(db->table);
    check_table(db);
    table = fixture_create_table("Employees2");
    assert (true == squee_append_table(db, table));
    assert (2 == db->number_of_tables);
    assert (SQUEE_HEAD == db->table->field_t);
    Table *curr = db->table->next;
    assert (SQUEE_DATA == curr->field_t);
    curr = curr->next;
    assert (0 == strcmp("Employees2", curr->name));
    assert (2 == db->number_of_tables);
    assert (SQUEE_TAIL == curr->next->field_t);
    squee_print_table(db->table);

    table = squee_get_table_by_name("Employees", db);
    assert (0 == strcmp("Employees", table->name));

    table = squee_get_table_by_name("Employees2", db);
    assert (0 == strcmp("Employees2", table->name));
}

void test_squee_append_row() {
    Database *db = squee_new_empty_database();
    Table *table = fixture_create_table("Employees");
    squee_append_table(db, table);
    Row *row = fixture_create_row();
    row = squee_append_row("Employees", db, row);
    assert (1 == db->number_of_tables);
    check_row_list(table->row_list);
    table = squee_get_table_by_name("Employees", db);
    assert (1 == table->number_of_rows);
}

void test_squee_compare_headers() {
    Header *header1 = fixture_create_header();
    Header *header2 = fixture_create_header2();
    Header *header3 = fixture_create_header3();

    assert (false == squee_compare_headers(header1, header2));
    assert (false == squee_compare_headers(header1, header3));
    assert (false == squee_compare_headers(header2, header3));
    assert (true == squee_compare_headers(header2, header2));
}

void test_squee_compare_databases() {
    Database *db_empty1 = squee_new_empty_database();
    Database *db_empty2 = squee_new_empty_database();

    assert (true == squee_compare_databases(db_empty1, db_empty2));
}

void test_squee_append_row_to_table() {
    char *table_name = "Joes";
    Table *table1 = fixture_create_table("Joes");
    // squee_print_table(table1);
    Row *row1 = fixture_create_row();
    squee_append_row_to_table(table1, row1);
    Row *row2 = fixture_create_row2();
    squee_append_row_to_table(table1, row2);
    squee_print_table(table1);
}

// Commented out functions are implictly tested by other functions
int main() {
    test_squee_append_row_to_table();

    // Database Test
    test_squee_new_empty_database();
    test_squee_new_empty_table_list();
    test_squee_compare_databases();

    // Table Test
    // Tests Table* squee_create_table(char *name, int num_cols, char* col_names[], char* datatypes[]);
    test_squee_append_table();
    // Table* squee_get_table_by_name(char *table_name, Database *db);
    // Table* squee_get_table_by_name(char *table_name, Database *db);

    // Header Tests
    test_squee_new_empty_header();
    test_squee_create_header_with_columns();

    // Header Tests
    test_squee_header_add_column();
    test_squee_compare_headers();
    test_squee_new_header_with_columns();

    // Row Tests
    test_squee_append_row();
    test_squee_create_row();
    test_squee_new_empty_row_list();
}
