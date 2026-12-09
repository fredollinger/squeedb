#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "squee-structures.h"

static const char squee_start_of_header[2] = { SQUEE_START_HEADER, '\0' };
static const char squee_unit_separator[2] = { SQUEE_UNIT_SEPARATOR, '\0' };
static const char squee_record_separator[2] = { SQUEE_RECORD_SEPARATOR, '\0' };
static const char squee_end_of_header[2] =  { SQUEE_END_HEADER, '\0' };
static const char squee_start_of_row[2] = { SQUEE_START_ROW, '\0' };
static const char squee_end_of_row[2] = { SQUEE_END_ROW, '\0' };

// HEADER METHODS
Header* squee_new_empty_header() {
    Header *head = (Header*)malloc(sizeof(Header));
    Header *tail = (Header*)malloc(sizeof(Header));
    head->next = tail;
    head->field_t = SQUEE_HEAD;
    tail->field_t = SQUEE_TAIL;
    tail->next = NULL;
    head->field_name = NULL;
    tail->field_name = NULL;
    return head;
}

Header* squee_header_add_column(Header *last, char *header_name, int field_type) {
    // TODO NEED TO GET TO THE END OF THE COLUMN FOR AN INSERT
    Header *neu = (Header*)malloc(sizeof(Header));
    neu->field_name = (char*)malloc(strlen(header_name) + 1);
    neu->field_t = field_type;
    strcpy(neu->field_name, header_name);
    neu->next = last->next;
    last->next = neu;
    return neu;
}

int squee_get_field_int(char *type) {
    if (0 == strcmp("INT", type)) {
        return SQUEE_INT;
    }
    else if (0 == strcmp("FLOAT", type)) {
        return SQUEE_FLOAT;
    }
    else if (0 == strcmp("CHAR", type)) {
        return SQUEE_STRING;
    }
    else if (0 == strcmp("DATE", type)) {
        return SQUEE_DATE;
    }
    return -1;
}

Header* squee_create_header_with_columns(int num_cols, char* col_names[], char *datatypes[]) {
    Header *head = squee_new_empty_header();
    Header *curr = head;

    for (int i = 0; i < num_cols; i++) {
        // printf("squee_create_header_with_columns() [%s] [%s] \n", col_names[i], datatypes[i]);
        Header *neu = (Header*)malloc(sizeof(Header));
        neu->field_name = strdup(col_names[i]);
        neu->field_t = squee_get_field_int(datatypes[i]);
        curr->next = neu;
        neu->next = curr->next->next;
        curr = neu;
    }
    return head;
}

Header* squee_new_header_with_columns(int begin, int end, char* cols[]) {
    Header *head = squee_new_empty_header();
    Header *curr = head;
    char *endptr;
    end = end * 2;
    int type;

    for (int i = begin; i < end; i = i + 2) {
        // printf("squee_new_header_with_columns() entry [%s] \n", cols[i]);
        Header *neu = (Header*)malloc(sizeof(Header));
        neu->field_name = (char*)malloc(strlen(cols[i]) + 1);
        neu->field_t = squee_get_field_int(cols[i + 1]);
        // printf("squee_new_header_with_columns type [%s] [%i] \n", cols[i + 1], neu->field_t);
        strcpy(neu->field_name, cols[i]);
        curr->next = neu;
        neu->next = curr->next->next;
        curr = neu;
    }
    return head;
}

// Table Methods
Table* squee_new_empty_table_list() {
    Table *head = (Table*) malloc(sizeof(Table));
    head->field_t = SQUEE_HEAD;
    head->row_id = -1;
    head->name = strdup("");
    head->number_of_rows = 0;

    Table *tail = (Table*) malloc(sizeof(Table));
    tail->field_t = SQUEE_TAIL;
    tail->row_id = -2;
    tail->name = strdup("");
    tail->next = NULL;
    head->next = tail;
    return head;
}

// FKO TODO, no HEAD NOR TAIL?
Table* squee_create_table(char *name, int num_cols, char* col_names[], char* datatypes[]) {
    Table *table = (Table*) malloc(sizeof(Table));
    table->name = strdup(name);
    table->header = squee_create_header_with_columns(num_cols, col_names, datatypes);
    table->field_t = SQUEE_DATA;
    // FKO TODO NEED TO MAKE A squee_new_empty_row instead of this
    table->row_list = squee_new_empty_row_list();
    return table;
}

// Need to actually add to the list not just replace it
// FKO TEST TO ENSURE THAT WE DO NOT HAVE DUPLICATE TABLES
// BEFORE APPENDING
bool squee_append_table(Database *db, Table *table) {
    Table *curr = db->table;
    Table *prev = db->table;
    while (SQUEE_TAIL != curr->field_t) {
        if (0 == strcmp(table->name, curr->name)) {
            printf("duplicate entry!! \n");
            return false;
        }
        prev = curr;
        curr = curr->next;
    }
    if (curr == NULL) {
        printf("ERROR: table list has no tail\n");
        return false;
    }
    table->next = curr; // curr is now the tail
    prev->next = table;
    db->number_of_tables++;
    return true;
}

Table* squee_new_table_with_header(char *name, int begin, int end, char* cols[]) {
    int i;
    Table *tbl = (Table*) malloc(sizeof(Table));
    size_t name_len = strlen(name);
    tbl->name = (char*)malloc(name_len + 1);
    strncpy(tbl->name, name, name_len);
    tbl->header = squee_new_header_with_columns(begin, end, cols);

    tbl->row_list = squee_new_empty_row_list();
    return tbl;
}

// Row Methods

// there's a bug here, check chat gpt logs
Row* squee_create_row(Header *header, char* cols[], int len) {
    Header *hdr_p = header;

    RowNode *curr = (RowNode*)malloc(sizeof(RowNode));
    // curr->field_t = SQUEE_HEAD;
    curr->field_t = SQUEE_NULL;
    curr->next = NULL;
    RowNode *head_node = curr;

    long value; // used for string conversion
    float fvalue; // used for string conversion
    char *endptr;

    // Skip over header
    if (hdr_p->field_t == SQUEE_HEAD) {
        hdr_p = hdr_p->next;
    }

    int i = 0;
    for(int i = 0; i < len; i++) {
        RowNode *neu = (RowNode*)malloc(sizeof(RowNode));
        neu->field_t = hdr_p->field_t;

        // TODO copy col data into the Row
        switch(hdr_p->field_t) {
            case SQUEE_INT:
                value = strtol(cols[i], &endptr, 10);
                neu->data.i = (int)value;
                break;
            case SQUEE_FLOAT:
                fvalue = strtof(cols[i], &endptr);
                neu->data.f = fvalue;
                break;
            case SQUEE_STRING:
                neu->data.s = strdup(cols[i]);
                break;
            case SQUEE_DATE:
                break;
            case SQUEE_TAIL:
                break;
            default:
                printf("squee_create_row() UNKNOWN DEFAULT [%s] \n", cols[i]);
                break;
        }
        curr->next = neu;
        curr = neu;
        hdr_p = hdr_p->next;
    }

    RowNode *tail = (RowNode*)malloc(sizeof(RowNode));
    tail->field_t = SQUEE_TAIL;
    curr->next = tail;
    Row *row = (Row*)malloc(sizeof(Row));
    row->field_t = SQUEE_DATA;
    row->next_row_node = head_node;
    return row;
}

RowNode* squee_new_empty_row_node_list() {
    RowNode *tail_row = (RowNode*) malloc(sizeof(RowNode));
    tail_row->field_t = SQUEE_TAIL;
    RowNode *head_row = (RowNode*) malloc(sizeof(RowNode));
    head_row->field_t = SQUEE_HEAD;
    head_row->next = tail_row;
    return head_row;
}

RowList* squee_new_empty_row_list() {
    Row *tail_row = (Row*) malloc(sizeof(Row));
    tail_row->field_t = SQUEE_TAIL;
    tail_row->next_row_node = NULL;
    RowList *row_list = (RowList*) malloc(sizeof(RowList));
    row_list->first_row = tail_row;
    return row_list;
}

Table* squee_get_table_by_name(char *table_name, Database *db) {
    Table *curr = db->table;
    // printf("squee_get_table_by_name() [%u] \n", curr->field_t);

    // FKO THIS IS THE BUG
    while (SQUEE_TAIL != curr->field_t) {
        // printf("squee_get_table_by_name [%i] [%s] \n", curr->field_t, curr->name);
        if (0 == strcmp(table_name, curr->name)) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

Row* squee_append_row_to_table(Table *table, Row *row) {
    // Special case where the list is empty
    if (SQUEE_TAIL == table->row_list->first_row->field_t) {
        Row *last = table->row_list->first_row;
        table->row_list->first_row = row;
        row->next = last;
    }

    Row *prev = table->row_list->first_row;
    while (SQUEE_TAIL != prev->next->field_t) {
        prev = prev->next;
    }
    Row *last = prev->next;
    prev->next = row;
    row->next = last;
    table->row_id = table->row_id + 1;
    row->id = table->row_id;
    table->number_of_rows++;
    return row;
}

// Take a new row and add it to the row linked list
Row* squee_append_row(char *table_name, Database *db, Row *row) {
    Table *table = squee_get_table_by_name(table_name, db);
    return squee_append_row_to_table(table, row);
}

// Database Methods

Database* squee_new_empty_database() {
    Database *db = (Database*) malloc(sizeof(Database));
    db->table = squee_new_empty_table_list();
    db->number_of_tables = 0;
    return db;
}

// Print Methods

// FKO TODO NOT DONE
void squee_print_table(Table *table) {
    Table *curr = table;
    printf("\n");
    printf("print_table() TABLE name [%s] \n", curr->name);
    while (NULL != curr) {
        if (SQUEE_HEAD == curr->field_t) {
            curr = curr->next;
            continue;
        }
        printf("print_table() TABLE name [%s] type [%i] row id [%i] \n", curr->name, curr->field_t, curr->row_id);
        squee_print_rows(table->row_list);
        curr = curr->next;
    }
    return;
}

void squee_print_delimiter(int c) {
    switch(c) {
        case SQUEE_UNIT_SEPARATOR:
            printf("SQUEE_UNIT_SEPARATOR");
            break;
        case SQUEE_RECORD_SEPARATOR:
            printf("SQUEE_RECORD_SEPARATOR");
            break;
        case SQUEE_START_HEADER:
            printf("SQUEE_START_HEADER");
            break;
        case SQUEE_END_HEADER:
            printf("SQUEE_END_HEADER");
            break;
        case SQUEE_START_ROW:
            printf("SQUEE_START_ROW");
            break;
        case SQUEE_END_ROW:
            printf("SQUEE_END_ROW");
            break;
        case SQUEE_END_FILE:
            printf("SQUEE_END_ROW");
            break;
        default:
            printf("UK");
            break;
    }
}



void squee_print_row_node(RowNode *node) {
    if (NULL == node) return;
    RowNode *curr = node;
    switch(curr->field_t) {
        case SQUEE_INT:
            printf("squee_print_row_node(): INT Type [%i] Data [%i] \n", curr->field_t, curr->data.i);
            break;
        case SQUEE_FLOAT:
            printf("squee_print_row_node(): FLOAT Type [%i] Data [%f] \n", curr->field_t, curr->data.f);
            break;
        case SQUEE_STRING:
            printf("squee_print_row_node(): STRING Type [%i] Data [%s] \n", curr->field_t, curr->data.s);
            break;
        case SQUEE_DATE:
            printf("squee_print_row_node(): DATE Type [%i] Data [%i] \n", curr->field_t, curr->data.i);
            break;
        case SQUEE_TAIL:
            printf("squee_print_row_node(): TAIL Type [%i] Data [%i] \n", curr->field_t, curr->data.i);
            break;
        default:
            break;
    }
}

// print all a single row
void squee_print_row(Row *row) {
    RowNode *node = row->next_row_node;
    if (NULL == node) return;
    int c = 0;
    while (SQUEE_TAIL != node->field_t) {
        printf("%i: ", c);
        squee_print_row_node(node);
        node = node->next;
        c = c + 1;
    }
    printf("%i: ", c++);
    squee_print_row_node(node);
}

// print all rows
void squee_print_rows(RowList *row_list) {
    printf("print_rows() BEGIN \n");
    if (NULL == row_list) {
        printf("squee_print_rows() Empty row list \n");
        return;
    }
    Row *curr = row_list->first_row;
    while (SQUEE_TAIL != curr->field_t) {

        printf("print_rows() id [%i] type [", curr->id);
        squee_print_field_type(curr->field_t);
        printf("] \n");

        squee_print_row(curr);
        curr = curr->next;
    }

    printf("print_rows() id [%i] type [", curr->id);
    squee_print_field_type(curr->field_t);
    printf("] \n");
    printf("print_rows() END \n");
}

// Given the field type print a header
void squee_print_field_type(Field_t field_t) {
    switch(field_t){
        case SQUEE_INT:
            printf("INT");
            break;
        case SQUEE_FLOAT:
            printf("FLOAT");
            break;
        case SQUEE_STRING:
            printf("STRING");
            break;
        case SQUEE_DATE:
            printf("DATE");
            break;
        case SQUEE_TAIL:
            printf("SQUEE_TAIL");
            break;
        case SQUEE_DATA:
            printf("SQUEE_DATA");
            break;
        default:
            printf("UK");
            break;
    }
}

void squee_print_header(Header *hdr) {
    Header *hdr_p = hdr;
    int c = 0;
    while (NULL != hdr_p) {
        if (SQUEE_TAIL != hdr_p->field_t && SQUEE_HEAD != hdr_p->field_t) {
            printf("squee_print_header(): %i Field Name: [%s] Field Type: [%i] \n", c, hdr_p->field_name, hdr_p->field_t);
            squee_print_field_type(hdr_p->field_t);
            printf("\n");
        }
        hdr_p = hdr_p->next;
        c++;
    }
}

//  Input / Output Methods

// Write a single row to a file
int squee_write_single_row_to_file(Row *row, FILE *fd) {
    fwrite(&squee_start_of_row, sizeof(squee_start_of_row), 1, fd);
    RowNode *curr = row->next_row_node;
    while (SQUEE_TAIL != curr->field_t) {
        /*
        if (SQUEE_HEAD == curr->field_t) {
            curr = curr->next;
            continue;
        }
        */

        RowNode *node = curr->next;
        while (SQUEE_TAIL != node->field_t) {
            switch(node->field_t) {
                case SQUEE_INT:
                    fprintf(fd, "%i%c", node->data.i, SQUEE_UNIT_SEPARATOR);
                    printf("%i \n", node->data.i);
                    // fwrite(&node->data.i, sizeof(node->data.i), 1, fd);
                    // fwrite(&squee_unit_separator, sizeof(squee_unit_separator), 1, fd);
                    break;
                case SQUEE_FLOAT:
                    fprintf(fd, "%f%c", node->data.f, SQUEE_UNIT_SEPARATOR);
                    printf("%f \n", node->data.f);
                    // fwrite(&node->data.f, sizeof(node->data.f), 1, fd);
                    // fwrite(&squee_unit_separator, sizeof(squee_unit_separator), 1, fd);
                    break;
                case SQUEE_STRING:
                    fprintf(fd, "%s%c", node->data.s, SQUEE_UNIT_SEPARATOR);
                    printf("%s \n", node->data.s);
                    // fwrite(&node->data.s, sizeof(node->data.s), 1, fd);
                    // fwrite(&squee_unit_separator, sizeof(squee_unit_separator), 1, fd);
                    break;
                case SQUEE_DATE:
                    break;
                case SQUEE_TAIL:
                    break;
                default:
                    break;
            }
            node = node->next;
        }
        // fprintf(fd, "%c", SQUEE_RECORD_SEPARATOR);
        fwrite(&squee_record_separator, sizeof(squee_record_separator), 1, fd);
        curr = curr->next;
    }

    // fprintf(fd, "%c", SQUEE_END_ROW);
    fwrite(&squee_end_of_row, sizeof(squee_end_of_row), 1, fd);
    return 0;
}

int squee_write_rows_to_file(RowList *row_list, FILE *fd) {
    Row *curr = row_list->first_row;
    while(SQUEE_TAIL != curr->field_t) {
        squee_write_single_row_to_file(curr, fd);
        curr = curr->next; 
    }
    return 0;
}

// TODO NEED TO POPULATE THIS
int squee_write_table_to_file(Table *table, FILE *fd) {
    return 0;
}

int squee_write_table_header_to_file(Header *header, char *name, int number_of_rows, FILE *fd) {
    fprintf(fd, "%c", SQUEE_START_HEADER);
    fprintf(fd, "%s%c", name, SQUEE_UNIT_SEPARATOR);
    fprintf(fd, "%i%c", number_of_rows, SQUEE_UNIT_SEPARATOR);

    // Write Header
    Header *hdr_p = header;
    while (NULL != hdr_p) {
        if (NULL == hdr_p->field_name) {
            hdr_p = hdr_p->next;
            continue;
        }
        fprintf(fd, "%s%c%i%c", hdr_p->field_name, SQUEE_UNIT_SEPARATOR, hdr_p->field_t, SQUEE_RECORD_SEPARATOR);
        hdr_p = hdr_p->next;
    }
    fprintf(fd, "%c", SQUEE_END_HEADER);
    return 0;
}

int squee_write_database_to_file(char *file, Database *db) {
    FILE *fd = fopen(file, "w");
    if (NULL == fd) {
        printf("Error writing to [%s] errono [%i] \n", file, errno);
        fclose(fd);
        return(1);
    }

    fwrite(SQUEE_FILE_SIGNATURE, sizeof(SQUEE_FILE_SIGNATURE) - 1, 1, fd);
    fprintf(fd, "%c%i%c", SQUEE_UNIT_SEPARATOR, db->number_of_tables, SQUEE_UNIT_SEPARATOR);

    Table *tbl = db->table->next;
    while (SQUEE_TAIL != tbl->field_t) {
        squee_write_table_header_to_file(tbl->header, tbl->name, tbl->number_of_rows, fd);
        squee_write_rows_to_file(tbl->row_list, fd);
        fprintf(fd, "%c", SQUEE_RECORD_SEPARATOR);
        tbl = tbl->next;
    }

    fprintf(fd, "%c", SQUEE_END_FILE);
    fclose(fd);
    return(0);
}

Row* squee_read_row(Table *table, char **pbuffer) {
    // Read Row
    char value_str[256];
    size_t len;
    Row *row = (Row*)malloc(sizeof(Row));
    row->next_row_node = squee_new_empty_row_node_list();

    // printf("READ ROW %u\n", (unsigned char)**pbuffer);

    while (SQUEE_END_ROW != **pbuffer) {
        (*pbuffer)++;
    }

    if (SQUEE_RECORD_SEPARATOR == **pbuffer) {
        // printf("squee_read_row() END OF RECORD \n");
        return row;
    }

    Header *hdr_p = table->header;
    char *start = *pbuffer;

    while (SQUEE_TAIL != hdr_p->field_t) {
        /*
        if (SQUEE_HEAD == hdr_p->field_t) {
            hdr_p = hdr_p->next;
            continue;
        }
        */

        // printf("squee_read_row HEADER [%s] \n", hdr_p->field_name);

        start = *pbuffer;
        // END OF FILE [3] [4] [5] [6] 
        while (**pbuffer != SQUEE_UNIT_SEPARATOR) {
            if (SQUEE_END_FILE == **pbuffer) return row;
            (*pbuffer)++;
        }
    
        len = *pbuffer - start;
        RowNode *node = (RowNode*)malloc(sizeof(RowNode));
        memcpy(value_str, start, len);
        value_str[len] = '\0';

        switch(hdr_p->field_t) {
            case SQUEE_INT:
                node->field_t = SQUEE_INT;
                node->data.i = (int)strtol(value_str, NULL, 10);
                // printf("squee_read_row INT [%i] \n", node->data.i);
                break;
            case SQUEE_FLOAT:
                node->field_t = SQUEE_FLOAT;
                node->data.f = strtof(value_str, NULL);
                // printf("squee_read_row INT [%f] \n", node->data.f);
                break;
            case SQUEE_STRING:
                node->data.s = (char*)malloc(len + 1);
                memcpy(node->data.s, start, len);
                // printf("squee_read_row STRING [%s] \n", node->data.s);
                node->field_t = SQUEE_STRING;
                break;
            case SQUEE_DATE:
            case SQUEE_TAIL:
            default:
                break;
        }
        squee_append_row_node(row, node);
        // printf("==============  BEGIN squee_read_row() \n");
        // squee_print_row(row);
        // printf("=============== END squee_read_row() \n");

        (*pbuffer)++;
        hdr_p = hdr_p->next;
    }
    
    return row;
}

Table* squee_parse_table_from_buffer (char **buffer, char **pbuffer) {
    Table *table = (Table*)malloc(sizeof(Table));
    table->row_list = squee_new_empty_row_list();

    // Need to remove the SQUEE_START_HEADER from the Table Name
    // (*pbuffer)++;
    char *start = *pbuffer;

    // while (**pbuffer != SQUEE_START_HEADER) {
    while (**pbuffer != SQUEE_UNIT_SEPARATOR) {
        (*pbuffer)++;
    }

/*
    while (**pbuffer != SQUEE_START_HEADER) {
        (*pbuffer)++;
    }
*/


    /*
    printf("start:  %p\n", (void *)start);
    printf("cursor: %p\n", (void *)*pbuffer);
    printf("start string: %.20s\n", start);
    printf("current char: %d\n", (unsigned char)**pbuffer);
    */

    size_t len = *pbuffer - start;
    table->name = (char*)malloc(len + 1);
    strncpy(table->name, start, len);
    table->name[len] = '\0';
    (*pbuffer)++;      // Skip UNIT_SEPARATOR
    int num_rows = (int)**pbuffer - 48;
    // printf("read table start [%s] [%zu] \n", start, len);
    // printf("read table name [%s] [%zu] \n", table->name, len);
    // printf("number of rows [%i] \n", num_rows);
    (*pbuffer) = (*pbuffer) + 2;      // Skip past num_rows

    // Read the header
    table->header = squee_new_empty_header();
    Header *last = table->header;

    // Read Header
    while (**pbuffer != SQUEE_END_HEADER) {
        // Read field name
        start = *pbuffer;
    
        while (**pbuffer != SQUEE_UNIT_SEPARATOR)
            (*pbuffer)++;
    
        len = *pbuffer - start;
        char field_name[256];
        memcpy(field_name, start, len);
        field_name[len] = '\0';

        (*pbuffer)++;

        start = *pbuffer;
        while (**pbuffer != SQUEE_RECORD_SEPARATOR)
            (*pbuffer)++;
 
        len = *pbuffer - start;
    
        char type_str[16];
        memcpy(type_str, start, len);
        type_str[len] = '\0';
        int field_type = atoi(type_str);

        // printf("squee_read_table_from_file() adding header [%s] \n", field_name);
        last = squee_header_add_column(last, field_name, field_type);
   
        (*pbuffer)++;
    } // END READ HEADER
    // squee_print_header(table->header);

    // TODO READ TABLE
    if (0 == num_rows) {
        // printf("zero rows, returning [%i] \n", num_rows);
        return table;
    }

    // Loop through rows and append them to the table
    for (int i = 0; i < num_rows; i++) {
        // printf("reading row [%i] \n", i);
        Row *row = squee_read_row(table, pbuffer);
        squee_append_row_to_table(table, row);
    }

    return table;
}
Database* squee_read_database_from_file(char *file) {
    int type, num_tables = 0;
    char *endptr = NULL;
    char *buffer; // pointer to read entire file into memory
    char *pbuffer = NULL; // pointer to current working character
    char *tok, *col, *type_s, *prev;
    const char *magic = SQUEE_FILE_SIGNATURE;

    size_t len;
    char value_str[256];

    FILE *fd = fopen(file, "rb");
    Database *db = squee_new_empty_database();

    if (NULL == fd) {
        return(db);
    }

    fseek(fd, 0, SEEK_END);
    long filesize = ftell(fd);
    rewind(fd);

    buffer = malloc(filesize + 1);
    if (buffer == NULL) {
        fclose(fd);
        return(db);
    }

    fread(buffer, 1, filesize, fd);
    buffer[filesize] = '\0';
    fclose(fd);

    pbuffer = buffer;
    size_t magic_len = strlen(magic);
    
    if (strncmp(pbuffer, magic, magic_len) != 0) {
        free(buffer);
        return(db);
    }

    // printf("squee_read_db(): ");

    int c = 0;
    while (SQUEE_UNIT_SEPARATOR != *pbuffer) {
        // printf("[%c] \n", (char)*pbuffer);
        pbuffer++;
        c++;
    }
    printf("\n");

    pbuffer++;
    num_tables = (int)*pbuffer - 48;
    // printf("number of tables [%i] \n", num_tables);
    pbuffer = pbuffer + 2; // skip past the number and delimiter
    
    Table *table;
    for (int i = 0; i < num_tables; i++) {
        // printf("read_table() [%i] \n", i);
        table = squee_parse_table_from_buffer(&buffer, &pbuffer);
        // printf("TABLE: \n");
        // squee_print_table(table);
        squee_append_table(db, table);
    }

    return db;
}
 
void squee_append_row_node(Row *row, RowNode *node) {
    RowNode *prev = row->next_row_node;
    while (SQUEE_TAIL != prev->next->field_t) {
        prev = prev->next;
    }
    RowNode *last = prev->next;
    prev->next = node;
    node->next = last;
    return;
}

// Comparison

bool squee_compare_headers(Header *header1, Header *header2) {
    if (NULL == header1 && NULL == header2) return true;
    Header *hdr1 = header1->next;
    Header *hdr2 = header2->next;
    // If both headers are NULL then they are equal
    if (NULL == hdr1 && NULL == hdr2) return true;
    while (NULL != hdr1) {
        if (NULL == hdr2) {
            return false;
        }
        if (0 != strcmp(hdr1->field_name, hdr2->field_name)) {
            return false;
        }
        if (hdr1->field_t != hdr2->field_t) {
            return false;
        }
        hdr1 = hdr1->next;
        hdr2 = hdr2->next;
    }
    return true;
}

bool squee_compare_tables(Table *table1, Table *table2) {
    Table *tbl1 = table1;
    Table *tbl2 = table2;

    while (SQUEE_TAIL != tbl1->field_t) {
        if (0 != strcmp(tbl1->name, tbl2->name)) {
            printf("Table names are not the same [%s] [%s] \n", tbl1->name, tbl2->name);
            return false;
        }
        printf("");
        if (!squee_compare_headers(tbl1->header, tbl2->header)) {
            printf("Headers are not the same \n");
            return false;
        }
        tbl1 = tbl1->next;
        tbl2 = tbl2->next;
    }

    return true;
}

bool squee_compare_databases(Database *database1, Database *database2) {
    if (database1->number_of_tables != database2->number_of_tables)  {
        return false;
    }
    if (!squee_compare_tables(database1->table, database2->table)) {
        printf("Tables are not the same \n");
        return false;
    }
    return true;
}
