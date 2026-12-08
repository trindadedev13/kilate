#include "kilate/lexer.h"

#include <ctype.h>
#include <stdarg.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kilate/bool.h"
#include "kilate/debug.h"
#include "kilate/string.h"
#include "kilate/util.h"

[[noreturn]] static void
lexer_error (lexer_t *lexer, char *fmt, ...)
{
        va_list args;
        va_start (args, fmt);
        fprintf (stderr, "lexer::error[%s:%zu:%zu] ", lexer->filename,
                 lexer->__line__, lexer->__column__);
        vprintf (fmt, args);
        printf ("\n");
        va_end (args);
        exit (1);
}

lexer_t *
lexer_make (const char *input, const char *filename)
{
        lexer_t *lexer = malloc (sizeof (lexer_t));
        lexer->tokens = vector_make (sizeof (token_t *));
        lexer->__pos__ = 0;
        lexer->__input__ = input;
        lexer->__input__ = filename;
        lexer->__line__ = 1;
        lexer->__column__ = 1;
        return lexer;
}

void
lexer_delete (lexer_t *lexer)
{
        for (size_t i = 0; i < lexer->tokens->size; ++i)
        {
                token_t *tk = *(token_t **)vector_get (lexer->tokens, i);
                sfree ((void **)&tk->text);
                sfree ((void **)&tk);
        }
        vector_delete (lexer->tokens);
        sfree ((void **)&lexer);
}

token_t *
token_make (token_kind_t type, char *text, size_t line, size_t column)
{
        token_t *tk = malloc (sizeof (token_t));
        tk->type = type;
        tk->text = strdup (text);
        tk->line = line;
        tk->column = column;
        return tk;
}

const char *
token_kind_to_str (token_kind_t type)
{
        switch (type)
        {
        case TOKEN_KEYWORD:
                return "Keyword";
        case TOKEN_IDENTIFIER:
                return "Identifier";
        case TOKEN_STRING:
                return "String";
        case TOKEN_LPAREN:
                return "LeftParenthesis";
        case TOKEN_RPAREN:
                return "RightParenthesis";
        case TOKEN_LBRACE:
                return "LeftBrace";
        case TOKEN_RBRACE:
                return "RightBrace";
        case TOKEN_RARROW:
                return "RightArrow";
        case TOKEN_LARROW:
                return "LeftArrow";
        case TOKEN_COLON:
                return "Colon";
        case TOKEN_TYPE:
                return "Type";
        case TOKEN_BOOL:
                return "Bool";
        case TOKEN_INT:
                return "Int";
        case TOKEN_HEX:
                return "Hex";
        case TOKEN_FLOAT:
                return "Float";
        case TOKEN_LONG:
                return "Double";
        case TOKEN_COMMA:
                return "Comma";
        case TOKEN_ASSIGN:
                return "Assign";
        case TOKEN_EOF:
                return "EndOfFile";
        default:
                return "<?>";
        };
}

void
lexer_advance (lexer_t *lexer)
{
        if (lexer->__input__[lexer->__pos__] == '\n')
        {
                lexer->__line__++;
                lexer->__column__ = 1;
        }
        else
        {
                lexer->__column__++;
        }
        lexer->__pos__++;
}

char *
lexer_read_string (lexer_t *lexer, bool *closed)
{
        size_t input_len = str_length (lexer->__input__);
        size_t start = lexer->__pos__ + 1; // após o "
        size_t buf_size = input_len - start + 1;
        char *buffer = malloc (buf_size);
        size_t buf_index = 0;

        *closed = false;

        lexer_advance (lexer);

        while (lexer->__pos__ < input_len)
        {
                char ch = lexer->__input__[lexer->__pos__];
                if (ch == '\\')
                {
                        lexer->__pos__++;
                        if (lexer->__pos__ >= input_len)
                                break;
                        char next = lexer->__input__[lexer->__pos__];
                        switch (next)
                        {
                        case 'n':
                                buffer[buf_index++] = '\n';
                                break;
                        case 't':
                                buffer[buf_index++] = '\t';
                                break;
                        case 'r':
                                buffer[buf_index++] = '\r';
                                break;
                        case '"':
                                buffer[buf_index++] = '"';
                                break;
                        case '\\':
                                buffer[buf_index++] = '\\';
                                break;
                        default:
                                buffer[buf_index++] = next;
                                break;
                        }
                        lexer->__pos__++;
                }
                else if (ch == '"')
                {
                        lexer->__pos__++;
                        *closed = true;
                        break;
                }
                else
                {
                        buffer[buf_index++] = ch;
                        lexer->__pos__++;
                }
        }

        buffer[buf_index] = '\0';
        return buffer;
}

void
lexer_tokenize (lexer_t *lexer)
{
        size_t input_len = str_length (lexer->__input__);
        while (lexer->__pos__ < input_len)
        {
                char c = lexer->__input__[lexer->__pos__];
                if (isspace (c))
                {
                        lexer_advance (lexer);
                        continue;
                }

                switch (c)
                {
                case '(':
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_LPAREN, "(", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer_advance (lexer);
                        continue;
                }
                case ')':
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_RPAREN, ")", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer_advance (lexer);
                        continue;
                }
                case '{':
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_LBRACE, "{", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer_advance (lexer);
                        continue;
                }
                case '}':
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_RBRACE, "}", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer_advance (lexer);
                        continue;
                }
                case ':':
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_COLON, ":", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer_advance (lexer);
                        continue;
                }
                case ',':
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_COMMA, ",", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer_advance (lexer);
                        continue;
                }
                case '=':
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_ASSIGN, "=", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer_advance (lexer);
                        continue;
                }
                case '\n':
                {
                        // lexer->__line__++;
                        //   lexer->__column__ = 1;
                        lexer_advance (lexer);
                        continue;
                }
                case ';':
                {
                        lexer_advance (lexer);
                        continue;
                }
                };
                if (str_starts_with (lexer->__input__, "//", lexer->__pos__))
                {
                        lexer->__pos__ += 2;
                        while (lexer->__pos__ < input_len
                               && lexer->__input__[lexer->__pos__] != '\n')
                        {
                                lexer_advance (lexer);
                        }
                        continue;
                }
                if (str_starts_with (lexer->__input__, "->", lexer->__pos__))
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_RARROW, "->", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer->__pos__ += 2;
                        continue;
                }
                if (str_starts_with (lexer->__input__, "<-", lexer->__pos__))
                {
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_LARROW, "->", tkl, tkc);
                        vector_push_back (lexer->tokens, &token);

                        lexer->__pos__ += 2;
                        continue;
                }
                if (c == '"')
                {
                        bool closed;
                        char *str = lexer_read_string (lexer, &closed);
                        if (!closed)
                        {
                                sfree ((void **)&str);
                                lexer_error (lexer,
                                             "Unclosed string literal.");
                                break;
                        }
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_t *token
                            = token_make (TOKEN_STRING, str, tkl, tkc);
                        vector_push_back (lexer->tokens, &token);
                        sfree ((void **)&str);
                        continue;
                }

                if (c == '0' && lexer->__pos__ + 1 < input_len
                    && (lexer->__input__[lexer->__pos__ + 1] == 'x'
                        || lexer->__input__[lexer->__pos__ + 1] == 'X'))
                {
                        lexer_advance (lexer); // 0
                        lexer_advance (lexer); // x

                        size_t start = lexer->__pos__;

                        while (lexer->__pos__ < input_len)
                        {
                                char ch = lexer->__input__[lexer->__pos__];

                                if (isxdigit ((unsigned char)ch))
                                        lexer_advance (lexer);
                                else
                                        break;
                        }

                        char *number = str_substring (lexer->__input__, start,
                                                      lexer->__pos__);

                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;

                        printd ("lexer::tokenize::372: hex(%s)\n", number);
                        token_t *token
                            = token_make (TOKEN_HEX, number, tkl, tkc);

                        vector_push_back (lexer->tokens, &token);
                        sfree ((void **)&number);
                        continue;
                }
                if (isdigit (c))
                {
                        size_t start = lexer->__pos__;
                        bool has_dot = false;
                        while (lexer->__pos__ < input_len)
                        {
                                char ch = lexer->__input__[lexer->__pos__];
                                if (isdigit (ch))
                                {
                                        lexer_advance (lexer);
                                }
                                else if (ch == '.' && !has_dot)
                                {
                                        has_dot = true;
                                        lexer_advance (lexer);
                                }
                                else
                                {
                                        break;
                                }
                        }

                        bool is_long = false;
                        if (lexer->__pos__ < input_len
                            && (lexer->__input__[lexer->__pos__] == 'l'
                                || lexer->__input__[lexer->__pos__] == 'L'))
                        {
                                is_long = true;
                                lexer_advance (lexer);
                        }

                        char *number = str_substring (lexer->__input__, start,
                                                      lexer->__pos__);
                        if (number == NULL)
                        {
                                lexer_error (lexer,
                                             "Failed to extract number");
                        }

                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        token_kind_t numType = TOKEN_INT;

                        if (is_long)
                        {
                                numType = TOKEN_LONG;
                        }
                        else if (has_dot)
                        {
                                numType = TOKEN_FLOAT;
                        }

                        token_t *token
                            = token_make (numType, number, tkl, tkc);
                        vector_push_back (lexer->tokens, &token);
                        sfree ((void **)&number);
                        continue;
                }

                if (isalpha (c) || c == '_')
                {
                        size_t start = lexer->__pos__;
                        while (
                            lexer->__pos__ < input_len
                            && (isalpha (lexer->__input__[lexer->__pos__])
                                || isdigit (lexer->__input__[lexer->__pos__])
                                || lexer->__input__[lexer->__pos__] == '_'))
                        {
                                lexer_advance (lexer);
                        }
                        char *word = str_substring (lexer->__input__, start,
                                                    lexer->__pos__);
                        if (word == NULL)
                        {
                                lexer_error (lexer, "Failed to get word");
                                break;
                        }
                        size_t tkl = lexer->__line__;
                        size_t tkc = lexer->__column__;
                        if (str_equals (word, "work")
                            || str_equals (word, "return")
                            || str_equals (word, "import")
                            || str_equals (word, "native")
                            || str_equals (word, "let"))
                        {
                                token_t *token = token_make (TOKEN_KEYWORD,
                                                             word, tkl, tkc);
                                vector_push_back (lexer->tokens, &token);
                        }
                        else if (str_equals (word, "true")
                                 || str_equals (word, "false"))
                        {
                                token_t *token
                                    = token_make (TOKEN_BOOL, word, tkl, tkc);
                                vector_push_back (lexer->tokens, &token);
                        }
                        else if (str_equals (word, "Bool")
                                 || str_equals (word, "Int")
                                 || str_equals (word, "UInt")
                                 || str_equals (word, "Float")
                                 || str_equals (word, "Long")
                                 || str_equals (word, "String")
                                 || str_equals (word, "Any"))
                        {
                                token_t *token
                                    = token_make (TOKEN_TYPE, word, tkl, tkc);
                                vector_push_back (lexer->tokens, &token);
                        }
                        else
                        {
                                token_t *token = token_make (TOKEN_IDENTIFIER,
                                                             word, tkl, tkc);
                                vector_push_back (lexer->tokens, &token);
                        }
                        sfree ((void **)&word);
                        continue;
                }
                lexer_error (lexer, "Unexpected character %c", c);
                break;
        }
        size_t tkl = lexer->__line__;
        size_t tkc = lexer->__column__;
        token_t *token = token_make (TOKEN_EOF, "", tkl, tkc);
        vector_push_back (lexer->tokens, &token);
}
