
#include "tree.h"

Tree root = { .n ={
    .tag =  (TagRoot | TagNode),
    .north = (Node *)&root,
    .west = 0,
    .east = 0,
    .path = "/",
}
};

void zero(int8 *str , int16 size){
    int8 *p;
    int16 n;
    for (n=0, p=str; n<size; n++, p++){
        *p = 0;
    }
    return;
}

Node *create_node(Node *parent , int8 *path){

    Node *n;
    int16 size;
    errno = NoError;
    assert(parent);
    size = sizeof(struct s_node);
    n = (Node *)malloc((int)size);
    zero((int8 *)n , size);

    parent->west = n;
    n->tag = TagNode;
    n->north = parent;
    n->east = 0;
    strncpy((char *)n->path , (char *)path , 255);

    return n;
}

Leaf *find_last_linear(Node * parent){
    assert(parent);
    Leaf *l;
    errno = NoError;
    if(!parent->east){
        reterr(NoError);
    }

    for(l = parent->east; l->east ; l=l->east);
    assert(l);
    return l;
}

Leaf *create_leaf(Node *parent,int8 *key , int8 *value,int16 count){
    Leaf *l , *new;
    int16 size;

    assert(parent);
    l = find_last(parent);
    size = sizeof(struct s_leaf);
    new = (Leaf *)malloc((int)size);
    assert(new);
    if(!l)
        parent->east = new;
    else
        l->east = new;
    zero((int8 *)new , size);
    new->tag = TagLeaf;
    new->west = (!l) ? (Tree*)parent:(Tree *)l;
    strncpy((char *)new->key , (char *)key , 127);
    new->value = (int8 *)malloc((int)count);
    zero(new->value , count);
    strncpy((char *)new->value , (char *)&value , count);
    new->size = count;
    return new;

}

int main(){
    Node *n , *n2;
    Leaf *l1;
    int8 *key ,*value;
    int16 size;
    n = create_node((Node* )&root,(int8*)"/Users");
    assert(n);
    n2 = create_node(n,(int8 *)"/Users/login");
    assert(n2);

    key = (int8 *)"aryan";
    value = (int8 *)"password123";
    size = (int16)(strlen((char *)value));
    l1 = create_leaf(n2 , key , value , size);
    assert(l1);

    printf("%p %p/n", n , n2);
    printf("Leaf key: %s , value: %s , size: %d \n" , l1->key , l1->value , l1->size);
    free(n2);
    free(n);
    return 0;
}