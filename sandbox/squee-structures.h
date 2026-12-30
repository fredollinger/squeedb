#ifndef SQUEE_STRUCTURES_H
#define SQUEE_STRUCTURES_H

#include <stdbool.h>

/* Squee Data Structures
 * Note one must include inttypes.h before this header
 */

// Datatypes

// Delimiters
#define SQUEE_RECORD_SEPARATOR  0x1E // 30
#define SQUEE_UNIT_SEPARATOR    0x1F // 31
#define SQUEE_START_HEADER      0x02
#define SQUEE_END_HEADER        0x03
#define SQUEE_START_ROW         0x04
#define SQUEE_END_ROW           0x05
#define SQUEE_END_FILE          0x06

// Defines the database
#define SQUEE_FILE_SIGNATURE "SQUEE format 1"

// The data type that the field holds
typedef enum { SQUEE_INT, SQUEE_FLOAT, SQUEE_STRING, SQUEE_DATE, SQUEE_DATA, SQUEE_HEAD, SQUEE_TAIL, SQUEE_NULL } Field_t;

// Data Structures

// First Row in a Linked List of Rows
// What is id for?
typedef struct RowList {
    struct Row *first_row;
    int id;
} RowList;

// Node in a linked list of Rows, started by RowList
// and ends with NULL
typedef struct Row {
    struct Row *next_row;
    struct RowNode *next_row_node;
    Field_t field_t;
    int id;
} Row;

typedef struct RowNode {
    struct RowNode *next;
    Field_t field_t;
    union {
        int i;
        float f;
        char* s;
        uint64_t dt;
    } data;
} RowNode;

typedef struct Header {
    char *field_name;
    Field_t field_t;
    struct Header *next;
} Header;

typedef struct Table {
    char *name;
    Header *header;
    RowList *row_list;
    Field_t field_t;
    struct Table *next;
    int number_of_rows;
    int row_id;
} Table;

typedef struct Database {
    Table *table; // Head node of a linked list of tables
    int number_of_tables;
} Database;

// Functions

// Database Functions
Database* squee_new_empty_database();

// Table Functions
Table* squee_new_empty_table_list();
Header* squee_create_header_with_columns(int num_cols, char* col_names[], char *datatypes[]);
Table* squee_create_table(char *name, int num_cols, char* col_names[], char* datatypes[]);
bool squee_append_table(Database *db, Table *table);
Table* squee_get_table_by_name(char *table_name, Database *db);

// Header Functions
Header* squee_new_empty_header();
Header* squee_header_add_column(Header *last, char *header_name, int field_type);
Header* squee_new_header_with_columns(int begin, int end, char* cols[]);

// Row, RowList, and RowNode Functions
RowList* squee_new_empty_row_list();
// Create a new free floating row
// The header is needed to understand the structure of the row
Row* squee_create_row(Header *header, char* cols[], int len);
// Given a table, append a row onto it
Row* squee_append_row(char *table_name, Database *db, Row *row);

// Given a table, append a row to it
Row* squee_append_row_to_table(Table *table, Row *row);
// Create an empty row node
RowNode* squee_new_empty_row_node_list();
// Given a row, append a row node onto it
void squee_append_row_node_to_row(Row *row, RowNode *node);

// Print Functions
void squee_print_field_type(Field_t field_t);
void squee_print_header(Header*);
void squee_print_table(Table*);
void squee_print_row(Row *row);
void squee_print_rows(RowList *row_list);
void squee_print_row_node(RowNode *node);
void squee_print_delimiter(int);

// IO
Database* squee_read_database_from_file(char *file);
int squee_write_database_to_file(char *file, Database *db);
// IO Methods for Testing
int squee_write_single_row_to_file(Row *row, FILE *fd);

// Comparison
bool squee_compare_headers(Header *header1, Header *header2);
bool squee_compare_tables(Table *table1, Table *table2);
bool squee_compare_databases(Database *db1, Database *db2);

#endif
