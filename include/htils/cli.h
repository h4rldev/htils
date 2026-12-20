#ifndef HTILS_CLI_H
#define HTILS_CLI_H

/**
 * @file cli.h
 * @brief Command-line option parser with generated long and short forms.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/darray.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief A cli option.
 */
typedef struct cli_option {
  string *name;       /**< The name of the option. */
  string *desc;       /**< The description of the option. */
  string *cli_short;  /**< The short cli arg of the option. */
  string *cli_long;   /**< The long cli arg of the option. */
  u8 cli_short_short; /**< The short short cli arg of the option. */
  b32 has_arg;        /**< Whether the option has another argument. */
} htils_cli_option_t;

//
//
//

/**
 * @brief The cli state used during parsing.
 */
typedef struct cli {
  i64 argc;    /**< The number of arguments. */
  cstr **argv; /**< The arguments. */

  string *cli_name; /**< The name of the cli. */
  string *cli_desc; /**< The description of the cli. */
  string *footer;   /**< Printed after the options, `null` for none. */
  htils_cli_option_t **options; /**< The options of the cli. */

  arena_t *arena; /**< The arena the cli allocates from. */
  void (*usage)(struct cli *cli,
                cstr **argv); /**< Called to print the usage. */

  i64 optidx;    /**< The index of the current option being parsed. */
  i16 next_char; /**< The next character to parse. */
  cstr *optarg;  /**< The argument of the current option being parsed. */
  i16 optopt;    /**< The option of the current option being parsed. */
} htils_cli_t;

//
//
//

/**
 * @brief Creates a new cli.
 *
 * @details Allocates a new \ref htils_cli_t and initializes it with default
 * values.
 *
 * @pre
 * - @c arena, @c argv, @c name, and @c desc must be valid and cannot be
 *   `null`.
 * - @c argc must be greater than 1.
 *
 * @param arena The arena to use for allocating memory in the cli parser.
 * @param argc The number of arguments.
 * @param argv The arguments.
 * @param name The name of the cli.
 * @param desc The description of the cli.
 *
 * @return A new \ref htils_cli_t struct.
 */
htils_cli_t *cli_new(arena_t *arena, i64 argc, cstr **argv, const string *name,
                     const string *desc);

//
//
//

/**
 * @brief Adds an option to the cli.
 *
 * @details Copies @c name and @c desc into the cli's arena, then generates two
 * forms from @c name: the long form `--<name>`, and the short form made of `-`
 * followed by the first letter of every word, where words are separated by `-`
 * or `_`, consecutive separators are skipped, and a trailing separator is
 * ignored. For example, `output-file` becomes `--output-file` and `-ot`, with
 * `-o` also accepted as the single-letter short. The option is appended to the
 * list printed by the cli's usage function, and @c requires_arg is recorded so
 * \ref parse_cli() can require an argument after it.
 *
 * @code{.c}
 * cli_add(cli, string_from_cstr(arena, "output-file"),
 *         string_from_cstr(arena, "Write output to a file"), true);
 * // accepts --output-file, -ot, and -o <arg>
 * @endcode
 *
 * @note `-h` and `--help` are handled by \ref parse_cli() unless an option
 * already claims `h`.
 *
 * @pre @c cli, @c name, and @c desc must be valid and cannot be `null`;
 * @c name must also be non-empty and must not start with `-`.
 *
 * @param cli The cli to add the option to.
 * @param name The name of the option.
 * @param desc The description of the option.
 * @param requires_arg Whether the option requires another argument afterwards.
 */
void cli_add(htils_cli_t *cli, const string *name, const string *desc,
             b32 requires_arg);

//
//
//

/**
 * @brief Parses the next cli argument.
 *
 * @details Call it in a `while` loop and switch on the returned character: the
 * matched option's first letter, '?' for an unknown option, ':' when a required
 * argument is missing, or ';' when an argument is attached to an option in a
 * form it does not accept. Returns `-1` when parsing ends.
 *
 * A long option is `--name` when it takes no argument and `--name=value` when
 * it does; `--name value` is not accepted for long options. A short option that
 * takes an argument consumes the next argv entry (`-o value`), and a value
 * attached to it (`-ovalue`) returns ';'. Long flags with `=value` also return
 * ';'. On a match, @c cli->optarg holds the option's argument when it has one;
 * on '?', ':', or ';', @c cli->optopt holds the offending option letter (the
 * first letter after `--` for a long option).
 *
 * A long option and a whole short argument are matched first, so the
 * multi-letter short that \ref cli_add() generates (for example `-ot`) is
 * accepted; only then is a short argument read letter by letter, so `-abc`
 * still bundles three single-letter options. A multi-letter short cannot be
 * bundled with anything else.
 *
 * `-h` and `--help` print the usage through \ref htils_cli_t::usage and return
 * `-1`, unless an option's name starts with `h`. `--` consumes the marker and
 * ends parsing with `-1`; so does the first non-option argument (including a
 * lone `-`), which is left at `cli->argv[cli->optidx]` for the caller.
 *
 * @code{.c}
 * i16 opt;
 * while ((opt = parse_cli(cli)) != -1) {
 *   switch (opt) {
 *   case 'o': // output-file
 *     printf("output: %s\n", cli->optarg);
 *     break;
 *
 *   case '?':
 *     fprintf(stderr, "unknown option\n");
 *     return 1;
 *
 *   case ':':
 *     fprintf(stderr, "missing argument for option %c\n", (char)cli->optopt);
 *     return 1;
 *
 *   case ';':
 *     fprintf(stderr, "unexpected argument for option %c\n",
 * (char)cli->optopt);
 *     return 1;
 *
 *   default:
 *     printf("option %c\n", (char)opt);
 *     break;
 *   }
 * }
 * @endcode
 *
 * @pre @c cli must be valid and cannot be `null`.
 *
 * @param cli The cli to parse.
 *
 * @return The matched option's first letter, '?', ':', ';', or `-1` at the end
 * of the arguments, after `--help`, after `--`, or at the first positional
 * argument.
 */
i16 parse_cli(htils_cli_t *cli);

#endif // !HTILS_CLI_H
