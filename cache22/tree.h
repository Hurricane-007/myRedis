#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <errno.h>
#include <stddef.h>

#define TagRoot     1 /*00 01*/
#define TagNode     2 /*00 10*/
#define TagLeaf     4 /*01 00*/

#define find_last(parent) find_last_linear(parent)


/* return with errno set; keep entire statement inside the macro
    Use do/while(0) to make it safe in all contexts. */
#define reterr(x)             \
     errno = (x);          \
        return NULL

/* Define NoError if not already defined so assignments like
    `errno = NoError;` compile. */

#define NoError 0

typedef unsigned int int32;
typedef unsigned short int int16;
typedef unsigned char int8;
typedef unsigned char Tag;

//in c struct is not a class it is used as a data container only
// no constructors/destructors or methods
struct s_node {
    Tag tag;
    struct s_node *north;
    struct s_node  *west;
    struct s_leaf *east;
    int8 path[256];
    
};

typedef struct s_node Node;

struct s_leaf {
    Tag tag;
    union u_tree *west;
    struct s_leaf *east;
    int8 key[128];
    int8 *value;
    int16 size;
};
typedef struct s_leaf Leaf;

// all the members of a union share the same memory location
// only one member can contain a value at any given time
union u_tree {
    Node n;
    Leaf l;
};

typedef union u_tree Tree;