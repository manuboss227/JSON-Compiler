
#ifndef RUNTIME_H
#define RUNTIME_H

typedef enum {
    VALUE_OBJECT,
    VALUE_ARRAY,
    VALUE_STRING,
    VALUE_NUMBER,
    VALUE_BOOLEAN,
    VALUE_NULL
} ValueType;

typedef struct Value Value;

/// @brief 
typedef struct Property{
    char *key;
    Value *value;
    struct Property *next;
} Property;

typedef struct Element{
    Value *value;
    struct Element *next;
} Element;

struct Value {
    ValueType type;

    union {
        char *string;
        double number;
        int boolean;
        Property *object;
        Element *array;
    } data;
};

/* Value constructors */
Value make_object(void);
Value make_array(void);
Value make_string(const char *text);
Value make_number(double number);
Value make_boolean(int boolean);
Value make_null(void);

/* Object and array operations */
void object_add(Value *object, const char *key, Value value);
void array_add(Value *array, Value value);

/* Same, but store a deep copy so one value can be reused safely */
void object_add_copy(Value *object, const char *key, const Value *value);
void array_add_copy(Value *array, const Value *value);

/* Display values */
void print_value(const Value *value, int indent);

/* Release allocated memory */
void free_value(Value *value);

#endif
