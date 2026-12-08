# C - Hash tables

A hash table in C that uses the djb2 hash function and chaining to handle collisions.

| File | Description |
| --- | --- |
| `hash_tables.h` | Header with the `hash_node_t` and `hash_table_t` structures and all prototypes |
| `0-hash_table_create.c` | Creates a hash table |
| `1-djb2.c` | The djb2 hash function |
| `2-key_index.c` | Returns the array index of a key |
| `3-hash_table_set.c` | Adds or updates a key/value pair |
| `4-hash_table_get.c` | Returns the value associated with a key |
| `5-hash_table_print.c` | Prints the hash table |
| `6-hash_table_delete.c` | Frees the hash table |

Compiled on Ubuntu 20.04 with `gcc -Wall -Werror -Wextra -pedantic -std=gnu89`.
