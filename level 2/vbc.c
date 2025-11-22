#include <stdio.h>
#include <stdlib.h>    // usamos calloc/free
#include <ctype.h>

/* Estructura del nodo del árbol sintáctico */
typedef struct node {
    enum
    { 
        ADD,    // suma
        MULTI,  // multiplicación
        VAL     // valor (número)
    }   type;
    int           val; // válido sólo si type == VAL
    struct node   *l;  // hijo izquierdo
    struct node   *r;  // hijo derecho
} node;

/* Crea un nuevo nodo en memoria y copia el contenido de 'n' en él.
   Devuelve NULL si falla la asignación. */
node *new_node(node n)
{
    node *ret = calloc(1, sizeof(*ret));  // reservar memoria para un node
    if (!ret)
        return NULL;
    *ret = n; // copiar el nodo (shallow copy está bien porque l/r ya apuntan a nodos)
    return ret;
}

/* Libera recursivamente el árbol.
   Si el nodo es VAL, no tiene hijos; si es operador se liberan ambos hijos. */
void destroy_tree(node *n)
{
    if (!n)
        return;
    if (n->type != VAL)
    {
        destroy_tree(n->l);
        destroy_tree(n->r);
    }
    free(n);
}

/* Mensaje de token inesperado; si c == 0 indicamos fin de entrada. */
void unexpected(char c)
{
    if (c)
        printf("Unexpected token '%c'\n", c);
    else
        printf("Unexpected end of input\n");
}

/* accept: si el carácter actual (*s)[0] es c, avanza el puntero y devuelve 1 */
int accept(char **s, char c)
{
    if (**s == c) {
        (*s)++;
        return 1;
    }
    return 0;
}

/* expect: espera ver c; si no está, muestra error y devuelve 0 */
int expect(char **s, char c)
{
    if (accept(s, c))
        return 1;
    unexpected(**s);
    return 0;
}

/* Declaraciones de las funciones de parsing recursivo. 
   Usan char** para poder avanzar el puntero que recorre la cadena. */
static node *parse_expr_r(char **s); /* parsea sumas (nivel más alto) */
static node *parse_term   (char **s); /* parsea multiplicaciones */
static node *parse_factor (char **s); /* parsea factores: dígito o (expr) */

/* parse_factor:
   - si hay un dígito, crea un nodo VAL con ese valor (solo un dígito)
   - si hay '(', parsea la expresión dentro y exige ')'
   - en caso contrario error */
static node *parse_factor(char **s)
{
    if (isdigit((unsigned char)**s)) {
        node n = { .type = VAL, .val = **s - '0', .l = NULL, .r = NULL };
        (*s)++;               // consumir el dígito
        return new_node(n);   // devolver un nodo VAL
    }
    if (accept(s, '(')) {     // si hay paréntesis abierto
        node *e = parse_expr_r(s); // parsear la expresión dentro de los paréntesis
        if (!e)
            return NULL;      // error ya informado por la llamada recursiva
        if (!expect(s, ')')) {          // comprobar paréntesis de cierre
            destroy_tree(e);            // limpiar memoria antes de salir
            return NULL;
        }
        return e; // devolver el subárbol parseado dentro de paréntesis
    }
    unexpected(**s); // ni dígito ni '(' => token inesperado
    return NULL;
}

/* parse_term:
   - parsea un factor
   - mientras encuentre '*' parsea el siguiente factor y crea un nodo MULTI
   - la asociatividad es a la izquierda: (a * b) * c ... */
static node *parse_term(char **s)
{
    node *left = parse_factor(s);
    if (!left)
        return NULL;
    while (accept(s, '*')) {            // mientras haya '*'
        node *right = parse_factor(s);  // parsear el factor derecho
        if (!right) {
            destroy_tree(left);         // limpiar el árbol izquierdo si hay error
            return NULL;
        }
        node n = { .type = MULTI, .l = left, .r = right }; // nuevo nodo operador
        left = new_node(n);            // left apunta al nuevo subárbol acumulado
        if (!left)
            return NULL;               // fallo de malloc (posible fuga si right no liberado, pero aquí right ya forma parte del subárbol)
    }
    return left;
}

/* parse_expr_r:
   - parsea un término (multiplicaciones ya resueltas)
   - mientras encuentre '+' parsea el siguiente término y crea un nodo ADD
   - implementa la suma con asociatividad a la izquierda */
static node *parse_expr_r(char **s)
{
    node *left = parse_term(s);
    if (!left)
        return NULL;
    while (accept(s, '+'))  //  mientras haya '+'
    {           
        node *right = parse_term(s);    // el operando derecho es todo un término
        if (!right) 
        {
            destroy_tree(left);
            return NULL;
        }
        node n = { .type = ADD, .l = left, .r = right };
        left = new_node(n);
        if (!left)
            return NULL;
    }
    return left;
}

/* parse_expr:
   - función de entrada: recibe la cadena s, prepara un puntero p que se mueve
     y llama a parse_expr_r.
   - tras el parseo comprueba que no queden caracteres sobrantes. */
node *parse_expr(char *s)
{
    char *p = s;
    node *ret = parse_expr_r(&p);
    if (!ret)
        return NULL;
    if (*p)
    {                          // si la cadena no se consumió por completo
        unexpected(*p);                // token sobrante
        destroy_tree(ret);             // limpiar
        return NULL;
    }
    return ret;
}

/* eval_tree: evalúa recursivamente el árbol y devuelve el resultado entero */
int eval_tree(node *tree)
{
    switch (tree->type) {
        case ADD:   return eval_tree(tree->l) + eval_tree(tree->r);
        case MULTI: return eval_tree(tree->l) * eval_tree(tree->r);
        case VAL:   return tree->val;
    }
    return 0;  // nunca debería llegar aquí
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    node *tree = parse_expr(argv[1]);  // parsear la expresión pasada como argumento
    if (!tree)
        return 1;                      // parse fallido (mensaje ya mostrado)
    printf("%d\n", eval_tree(tree));   // evaluar y mostrar resultado
    destroy_tree(tree);                // liberar memoria
    return 0;
}

