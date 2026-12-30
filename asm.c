#include <stdio.h>
#include <stdint.h>

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define TOKEN_MAX 256

typedef enum {
    TOK_NAME,
    TOK_NUMBER,
    TOK_STRING,
    TOK_COLON,
    TOK_COMMA,
    TOK_EQUALS,
    TOK_EOL,
    TOK_ERROR,
} TokenKind;

typedef struct {
    TokenKind kind;
    char text[TOKEN_MAX];
    size_t length;        
    long number;
} Token;

static const char *cursor;
static Token token;

static int read_char(void)
{
    if (*cursor == '\0' || *cursor == '\n' || *cursor == '\r') return -1;

    unsigned char c = *cursor++;
    if (c != '\\') return c;

    switch (*cursor++) {
    case 'n':  return '\n';
    case 't':  return '\t';
    case 'r':  return '\r';
    case '0':  return '\0';
    case '\\': return '\\';
    case '\'': return '\'';
    case '"':  return '"';
    default:
        cursor--; 
        return -1;
    }
}

static int is_name_char(int c)
{
    return isalnum(c) || c == '_';
}

static void token_error(const char *message)
{
    token.kind = TOK_ERROR;
    token.length = snprintf(token.text, TOKEN_MAX, "%s", message);
}

static void next_token(void)
{
    token.length = 0;
    token.text[0] = '\0';
    token.number = 0;

    while (*cursor == ' ' || *cursor == '\t') cursor++;

    unsigned char c = *cursor;

    if (c == '\0' || c == '\n' || c == '\r' || c == ';') {
        token.kind = TOK_EOL;
        return;
    }

    if (c == ':' || c == ',' || c == '=') {
        token.kind = c == ':' ? TOK_COLON : c == ',' ? TOK_COMMA : TOK_EQUALS;
        token.text[0] = c;
        token.text[1] = '\0';
        token.length = 1;
        cursor++;
        return;
    }

    if (c == '\'') {
        cursor++;
        int value = *cursor == '\'' ? -1 : read_char();
        if (value < 0 || *cursor != '\'') {
            token_error("bad character literal");
            return;
        }
        cursor++;
        token.kind = TOK_NUMBER;
        token.number = value;
        return;
    }

    if (c == '"') {
        cursor++;
        while (*cursor != '"') {
            int value = read_char();
            if (value < 0) {
                token_error("bad or unterminated string");
                return;
            }
            if (token.length >= TOKEN_MAX - 1) {
                token_error("string too long");
                return;
            }
            token.text[token.length++] = value;
        }
        cursor++;
        token.text[token.length] = '\0';
        token.kind = TOK_STRING;
        return;
    }

    if (isdigit(c) || (c == '-' && isdigit((unsigned char)cursor[1]))) {
        const char *digits = cursor + (c == '-');
        int base = digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X') ? 16 : 10;
        char *end;
        errno = 0;
        token.number = strtol(cursor, &end, base);
        cursor = end;
        if (errno == ERANGE || is_name_char((unsigned char)*cursor) || *cursor == '.') {
            token_error("bad number");
            return;
        }
        token.kind = TOK_NUMBER;
        return;
    }

    if (is_name_char(c) || c == '.') {
        /* a dot may only come first */
        if (c == '.') token.text[token.length++] = *cursor++;
        while (is_name_char((unsigned char)*cursor)) {
            if (token.length >= TOKEN_MAX - 1) {
                token_error("name too long");
                return;
            }
            token.text[token.length++] = *cursor++;
        }
        token.text[token.length] = '\0';
        if (*cursor == '.' || strcmp(token.text, ".") == 0) {
            token_error("bad name");
            return;
        }
        token.kind = TOK_NAME;
        return;
    }

    token_error("unexpected character");
    cursor++;
}

#define NAMES_MAX 4096
#define PROGRAM_MAX 16384
#define LINE_MAX_LENGTH 4096

/* what a name may stand for */
#define WANT_NUMBER 1
#define WANT_LABEL  2
#define WANT_ANY    3

typedef struct {
    char name[TOKEN_MAX];
    long value;
    int is_label;
} Name;

/* the operands an instruction takes */
typedef enum {
    SHAPE_NONE,
    SHAPE_LIT,
    SHAPE_DEVICE,
    SHAPE_CELL,
    SHAPE_OPERAND,
    SHAPE_JUMP,
    SHAPE_TURN,
    SHAPE_LOAD,
    SHAPE_STO
} Shape;

typedef struct {
    const char *name;
    int opcode;
    Shape shape;
} Instruction;

static Name names[NAMES_MAX];
static size_t name_count;
static char scope[TOKEN_MAX];
static uint16_t program[PROGRAM_MAX];
static long here;               /* address of the next word */
static int pass;
static const char *source;
static int line_number;
static int line_failed;         /* only the first error of a line is printed */
static int error_count;

static void fail(const char *message, const char *word)
{
    if (line_failed) return;
    line_failed = 1;
    error_count++;
    fprintf(stderr, "%s:%d: %s", source, line_number, message);
    if (word) fprintf(stderr, " '%s'", word);
    fprintf(stderr, "\n");
}

static const Instruction instructions[] = {
    { "turn", 0x0, SHAPE_TURN },
    { "lit",  0x1, SHAPE_LIT },
    { "get",  0x2, SHAPE_CELL },
    { "add",  0x3, SHAPE_OPERAND },
    { "sub",  0x4, SHAPE_OPERAND },
    { "mul",  0x5, SHAPE_OPERAND },
    { "div",  0x6, SHAPE_OPERAND },
    { "and",  0x7, SHAPE_OPERAND },
    { "lt",   0x8, SHAPE_OPERAND },
    { "jmp",  0x9, SHAPE_JUMP },
    { "jnz",  0xa, SHAPE_JUMP },
    { "call", 0xb, SHAPE_JUMP },
    { "ret",  0xc, SHAPE_NONE },
    { "send", 0xd, SHAPE_DEVICE },
    { "wait", 0xe, SHAPE_NONE },
    { "load", 0xf, SHAPE_LOAD },
    { "sto",  0x0, SHAPE_STO },
};

static const Instruction *find_instruction(const char *name)
{
    size_t i;

    for (i = 0; i < sizeof instructions / sizeof instructions[0]; i++)
        if (strcmp(instructions[i].name, name) == 0) return &instructions[i];
    return NULL;
}

static int is_ring(const char *name)
{
    return strcmp(name, "a") == 0 || strcmp(name, "b") == 0;
}

static int is_reserved(const char *name)
{
    return is_ring(name) || strcmp(name, "str") == 0 || strcmp(name, "dw") == 0
        || find_instruction(name) != NULL;
}

static int full_name(const char *name, char *full)
{
    const char *prefix = name[0] == '.' ? scope : "";

    if (name[0] == '.' && scope[0] == '\0') {
        fail("local name before any label", name);
        return 0;
    }
    if (strlen(prefix) + strlen(name) >= TOKEN_MAX) {
        fail("name too long", name);
        return 0;
    }
    strcpy(full, prefix);
    strcat(full, name);
    return 1;
}

static Name *lookup_name(const char *full)
{
    size_t i;

    for (i = 0; i < name_count; i++)
        if (strcmp(names[i].name, full) == 0) return &names[i];
    return NULL;
}

static void define_name(const char *name, long value, int is_label)
{
    char full[TOKEN_MAX];

    if (is_reserved(name)) {
        fail("this name is reserved", name);
        return;
    }
    if (!full_name(name, full)) return;
    if (is_label && name[0] != '.') strcpy(scope, full);
    if (pass != 1) return;

    if (lookup_name(full)) {
        fail("duplicate name", full);
        return;
    }
    if (name_count >= NAMES_MAX) {
        fail("too many names", full);
        return;
    }
    strcpy(names[name_count].name, full);
    names[name_count].value = value;
    names[name_count].is_label = is_label;
    name_count++;
}

/* a missing name is 0 in pass 1, it may be defined further down */
static long find_name(const char *name, int wanted)
{
    char full[TOKEN_MAX];
    Name *found;

    if (!full_name(name, full)) return 0;

    found = lookup_name(full);
    if (!found) {
        if (pass == 2) fail("unknown name", full);
        return 0;
    }
    if (!(wanted & (found->is_label ? WANT_LABEL : WANT_NUMBER)))
        fail(found->is_label ? "expected a number, but this is a label"
                             : "expected a label, but this is a number", full);
    return found->value;
}

/* ---- parser: every function starts on the current token and moves past what it used ---- */

static void unexpected(const char *message)
{
    if (token.kind == TOK_ERROR) fail(token.text, NULL);
    else if (token.kind == TOK_EOL) fail(message, "end of line");
    else if (token.kind == TOK_NUMBER) fail(message, "a number");
    else fail(message, token.text);
}

static void expect(TokenKind kind, const char *message)
{
    if (token.kind == kind) next_token();
    else unexpected(message);
}

static long parse_value(long min, long max, int wanted)
{
    long value = 0;
    char word[TOKEN_MAX];

    if (token.kind == TOK_NUMBER && (wanted & WANT_NUMBER)) {
        value = token.number;
        sprintf(word, "%ld", value);
    } else if (token.kind == TOK_NAME) {
        strcpy(word, token.text);
        value = find_name(token.text, wanted);
    } else {
        unexpected(wanted == WANT_LABEL ? "expected a label, got" : "expected a number, got");
        return 0;
    }
    if (pass == 2 && (value < min || value > max)) {
        char message[80];
        sprintf(message, "out of range, must be %ld to %ld", min, max);
        fail(message, word);
    }
    next_token();
    return value;
}

/* 0 for a, 0x100 for b */
static int parse_ring(void)
{
    int ring = 0;

    if (token.kind != TOK_NAME || !is_ring(token.text)) {
        unexpected("expected ring a or b, got");
        return 0;
    }
    if (token.text[0] == 'b') ring = 0x100;
    next_token();
    return ring;
}

static int parse_cell(void)
{
    int ring = parse_ring();

    expect(TOK_COLON, "a cell looks like a:1, got");
    return ring | (parse_value(-15, 15, WANT_NUMBER) & 15);
}

static int parse_operand(void)
{
    if (token.kind == TOK_NAME && is_ring(token.text)) return parse_cell();
    return 0xf00 | (parse_value(0, 255, WANT_NUMBER) & 255);
}

/* ---- output ---- */

static void emit(long word)
{
    if (here == PROGRAM_MAX) fail("the program is too big", NULL);
    if (here < PROGRAM_MAX) program[here] = (uint16_t)word;
    here++;
}

static int write_rom(const char *path)
{
    FILE *out = fopen(path, "wb");
    long i;
    int bad;

    if (!out) return 0;
    for (i = 0; i < here; i++) {
        putc(program[i] & 255, out);
        putc(program[i] >> 8, out);
    }
    bad = ferror(out);
    return fclose(out) == 0 && !bad;
}

/* ---- putting it together ---- */

static void assemble_str(void)
{
    size_t i;

    if (token.kind != TOK_STRING) {
        unexpected("expected \"text\", got");
        return;
    }
    for (i = 0; i < token.length; i++)
        emit((unsigned char)token.text[i]);
    emit(0);
    next_token();
}

static void assemble_dw(void)
{
    emit(parse_value(-32768, 65535, WANT_ANY));
    while (token.kind == TOK_COMMA) {
        next_token();
        emit(parse_value(-32768, 65535, WANT_ANY));
    }
}

static void assemble_instruction(const Instruction *instruction)
{
    long value;
    int word = instruction->opcode << 12;

    switch (instruction->shape) {
    case SHAPE_NONE:
        emit(word);
        break;
    case SHAPE_LIT:
        emit(word | (parse_value(-2048, 2047, WANT_ANY) & 0xfff));
        break;
    case SHAPE_DEVICE:
        emit(word | (parse_value(0, 255, WANT_NUMBER) & 255));
        break;
    case SHAPE_CELL:
        emit(word | parse_cell());
        break;
    case SHAPE_OPERAND:
        emit(word | parse_operand());
        break;
    case SHAPE_JUMP:
        value = parse_value(0, PROGRAM_MAX, WANT_LABEL) - (here + 1);
        if (pass == 2 && (value < -2048 || value > 2047))
            fail("this label is too far away", NULL);
        emit(word | (value & 0xfff));
        break;
    case SHAPE_TURN:
        word |= parse_ring();
        expect(TOK_COMMA, "expected a comma, got");
        emit(word | (parse_value(-15, 15, WANT_NUMBER) & 15));
        break;
    case SHAPE_LOAD:
        emit(word | (token.kind == TOK_EOL ? 0 : parse_value(0, 4095, WANT_LABEL) & 0xfff));
        break;
    case SHAPE_STO: {
        int cell = parse_cell();
        int ring = cell & 0x100;

        if (pass == 2 && (cell & 15) == 0)
            fail("sto can't write the crossing", NULL);
        emit(ring | (-cell & 15));              /* turn r, -d */
        emit(0x2000 | ring | (-cell & 15));     /* get r:-d   */
        emit(cell);                             /* turn r, d  */
        break;
    }
    }
}

static void assemble_constant(const char *name)
{
    next_token();
    if (token.kind != TOK_NUMBER) {
        unexpected("expected a number, got");
        return;
    }
    if (token.number < -32768 || token.number > 65535)
        fail("out of range, must be -32768 to 65535", name);
    define_name(name, token.number, 0);
    next_token();
}

static void assemble_line(void)
{
    char name[TOKEN_MAX];
    const Instruction *instruction;

    next_token();
    for (;;) {
        if (token.kind == TOK_EOL) return;
        if (token.kind != TOK_NAME) {
            unexpected("expected an instruction, got");
            return;
        }
        strcpy(name, token.text);
        next_token();
        if (token.kind != TOK_COLON) break;
        define_name(name, here, 1);
        next_token();
    }

    if (token.kind == TOK_EQUALS) {
        assemble_constant(name);
    } else if (strcmp(name, "str") == 0) {
        assemble_str();
    } else if (strcmp(name, "dw") == 0) {
        assemble_dw();
    } else if ((instruction = find_instruction(name)) != NULL) {
        assemble_instruction(instruction);
    } else {
        fail("unknown instruction", name);
    }
    expect(TOK_EOL, "expected the end of the line, got");
}

static void run_pass(FILE *in, int number)
{
    static char line[LINE_MAX_LENGTH];
    int c;

    pass = number;
    here = 0;
    line_number = 0;
    scope[0] = '\0';
    rewind(in);

    while (fgets(line, sizeof line, in)) {
        line_number++;
        line_failed = 0;
        if (!strchr(line, '\n') && (c = getc(in)) != EOF) {
            fail("line too long", NULL);
            while (c != '\n' && c != EOF) c = getc(in);
            continue;
        }
        cursor = line;
        assemble_line();
    }
}

int main(int argc, char **argv)
{
    FILE *in;

    if (argc != 3) {
        fprintf(stderr, "usage: %s in.asm out.rom\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], argv[2]) == 0) {
        fprintf(stderr, "the rom would overwrite %s\n", argv[1]);
        return 1;
    }
    source = argv[1];
    in = fopen(source, "r");
    if (!in) {
        fprintf(stderr, "can't read %s\n", source);
        return 1;
    }

    run_pass(in, 1);
    if (error_count == 0) run_pass(in, 2);
    fclose(in);
    if (error_count > 0) return 1;

    if (!write_rom(argv[2])) {
        fprintf(stderr, "can't write %s\n", argv[2]);
        return 1;
    }
    return 0;
}
