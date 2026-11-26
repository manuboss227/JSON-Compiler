
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Safely allocate memory */
static void *allocate(size_t size)
{
    void *memory = malloc(size);

    if (memory == NULL) {
        fprintf(stderr, "Runtime error: Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    return memory;
}

/* Copy a string */
static char *copy_string(const char *text)
{
    char *copy = allocate(strlen(text) + 1);
    strcpy(copy, text);
    return copy;
}

/* Create an empty value */
static Value new_value(ValueType type)
{
    Value value;
    value.type = type;
    return value;
}

/* Constructors */
Value make_object(void)
{
    Value value = new_value(VALUE_OBJECT);
    value.data.object = NULL;
    return value;
}

Value make_array(void)
{
    Value value = new_value(VALUE_ARRAY);
    value.data.array = NULL;
    return value;
}

Value make_string(const char *text)
{
    Value value = new_value(VALUE_STRING);
    value.data.string = copy_string(text);
    return value;
}

Value make_number(double number)
{
    Value value = new_value(VALUE_NUMBER);
    value.data.number = number;
    return value;
}

Value make_boolean(int boolean)
{
    Value value = new_value(VALUE_BOOLEAN);
    value.data.boolean = boolean ? 1 : 0;
    return value;
}

Value make_null(void)
{
    return new_value(VALUE_NULL);
}

/* Add a property to an object */
void object_add(Value *object, const char *key, Value item)
{
    if (object == NULL || object->type != VALUE_OBJECT) {
        fprintf(stderr, "Runtime error: Expected an object.\n");
        exit(EXIT_FAILURE);
    }

    Property *property = allocate(sizeof(Property));

    property->key = copy_string(key);
    property->value = allocate(sizeof(Value));
    *property->value = item;
    property->next = NULL;

    if (object->data.object == NULL) {
        object->data.object = property;
    } else {
        Property *current = object->data.object;

        while (current->next != NULL)
            current = current->next;

        current->next = property;
    }
}

/* Add an element to an array */
void array_add(Value *array, Value item)
{
    if (array == NULL || array->type != VALUE_ARRAY) {
        fprintf(stderr, "Runtime error: Expected an array.\n");
        exit(EXIT_FAILURE);
    }

    Element *element = allocate(sizeof(Element));

    element->value = allocate(sizeof(Value));
    *element->value = item;
    element->next = NULL;

    if (array->data.array == NULL) {
        array->data.array = element;
    } else {
        Element *current = array->data.array;

        while (current->next != NULL)
            current = current->next;

        current->next = element;
    }
}

/* Deep copy a value tree */
static Value clone_value(const Value *source)
{
    Value copy = new_value(source->type);

    switch (source->type) {
        case VALUE_OBJECT:
            copy.data.object = NULL;
            for (Property *p = source->data.object; p != NULL; p = p->next)
                object_add_copy(&copy, p->key, p->value);
            break;

        case VALUE_ARRAY:
            copy.data.array = NULL;
            for (Element *e = source->data.array; e != NULL; e = e->next)
                array_add_copy(&copy, e->value);
            break;

        case VALUE_STRING:
            copy.data.string = copy_string(source->data.string);
            break;

        case VALUE_NUMBER:
            copy.data.number = source->data.number;
            break;

        case VALUE_BOOLEAN:
            copy.data.boolean = source->data.boolean;
            break;

        case VALUE_NULL:
            break;
    }

    return copy;
}

void object_add_copy(Value *object, const char *key, const Value *value)
{
    object_add(object, key, clone_value(value));
}

void array_add_copy(Value *array, const Value *value)
{
    array_add(array, clone_value(value));
}

/* Print indentation */
static void print_indent(int indent)
{
    for (int i = 0; i < indent; i++)
        printf("  ");
}

/* Print a JSON string */
static void print_string(const char *text)
{
    putchar('"');

    while (*text) {
        switch (*text) {
            case '"':  printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\n': printf("\\n"); break;
            case '\r': printf("\\r"); break;
            case '\t': printf("\\t"); break;
            default:   putchar(*text);
        }

        text++;
    }

    putchar('"');
}

/* Print an object */
static void print_object(const Value *value, int indent)
{
    printf("{");

    Property *property = value->data.object;

    if (property != NULL)
        printf("\n");

    while (property != NULL) {
        print_indent(indent + 1);
        print_string(property->key);
        printf(": ");
        print_value(property->value, indent + 1);

        if (property->next != NULL)
            printf(",");

        printf("\n");
        property = property->next;
    }

    if (value->data.object != NULL)
        print_indent(indent);

    printf("}");
}

/* Print an array */
static void print_array(const Value *value, int indent)
{
    printf("[");

    Element *element = value->data.array;

    if (element != NULL)
        printf("\n");

    while (element != NULL) {
        print_indent(indent + 1);
        print_value(element->value, indent + 1);

        if (element->next != NULL)
            printf(",");

        printf("\n");
        element = element->next;
    }

    if (value->data.array != NULL)
        print_indent(indent);

    printf("]");
}

/* Print any value */
void print_value(const Value *value, int indent)
{
    if (value == NULL) {
        printf("null");
        return;
    }

    switch (value->type) {
        case VALUE_OBJECT:
            print_object(value, indent);
            break;

        case VALUE_ARRAY:
            print_array(value, indent);
            break;

        case VALUE_STRING:
            print_string(value->data.string);
            break;

        case VALUE_NUMBER:
            printf("%.17g", value->data.number);
            break;

        case VALUE_BOOLEAN:
            printf("%s", value->data.boolean ? "true" : "false");
            break;

        case VALUE_NULL:
            printf("null");
            break;
    }
}

/* Release an entire value tree */
void free_value(Value *value)
{
    if (value == NULL)
        return;

    if (value->type == VALUE_OBJECT) {
        Property *property = value->data.object;

        while (property != NULL) {
            Property *next = property->next;

            free(property->key);
            free_value(property->value);
            free(property->value);
            free(property);

            property = next;
        }
    }

    else if (value->type == VALUE_ARRAY) {
        Element *element = value->data.array;

        while (element != NULL) {
            Element *next = element->next;

            free_value(element->value);
            free(element->value);
            free(element);

            element = next;
        }
    }

    else if (value->type == VALUE_STRING) {
        free(value->data.string);
    }
}
