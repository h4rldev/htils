/***********************************/

#include <stdio.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/cli.h>
#include <htils/darray.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief Prints the usage of the cli, generated from its options.
 *
 * @details Prints the name, the description, and one line per option, then the
 * footer when the cli has one.
 *
 * @pre @c cli and @c argv must be valid and cannot be `null`.
 *
 * @param cli The cli to print the usage of.
 * @param argv The cli's argv, used only for `argv[0]`.
 */
static void cli_usage(htils_cli_t *cli, cstr **argv) {
  fprintf(stderr, "%" print_string "\n", print_string_arg(cli->cli_name));
  fprintf(stderr, "%" print_string "\n", print_string_arg(cli->cli_desc));
  fprintf(stderr, "Usage: %s [options]\n", argv[0]);

  fprintf(stderr, "Options:\n");
  for (u64 i = 0; i < da_len(cli->options); i++) {
    fprintf(stderr, "  %" print_string ",\t",
            print_string_arg(cli->options[i]->cli_long));
    fprintf(stderr, "%" print_string "\t",
            print_string_arg(cli->options[i]->cli_short));
    fprintf(stderr, " %" print_string "\n",
            print_string_arg(cli->options[i]->desc));
  }

  if (cli->footer)
    fprintf(stderr, "%" print_string "\n", print_string_arg(cli->footer));
}

//
//
//

/**
 * @brief Creates a short cli argument for an option.
 *
 * @details Uses the first letter of every word in @c name, then prefixes the
 * result with '-'. Words are separated by '-' or '_'; consecutive separators
 * are skipped, and a separator in the last position is ignored, since no letter
 * follows it.
 *
 * @pre
 * - @c arena and @c name must be valid and cannot be `null`.
 * - @c name must not be empty, and must not start with a '-'.
 *
 * @param arena The \ref arena to allocate the short cli argument from.
 * @param name The name of the option.
 *
 * @return A new \ref string containing the short cli argument.
 */
static string *cli_create_short(arena_t *arena, const string *name) {
  htils_assert(name != null && "Name cannot be null.");
  htils_assert(name->len > 0 && "Name cannot be empty.");
  htils_assert(name->base[0] != '-' &&
               "Name shouldn't have dashes in the beginning.");

  u64 letters = 1;
  for (u64 i = 1; i < name->len; i++)
    if ((name->base[i - 1] == '-' || name->base[i - 1] == '_') &&
        name->base[i] != '-' && name->base[i] != '_')
      letters++;

  string *short_name = string_new(arena, letters + 1);
  u64 out = 0;
  short_name->base[out++] = '-';
  short_name->base[out++] = name->base[0];
  for (u64 i = 1; i < name->len; i++)
    if ((name->base[i - 1] == '-' || name->base[i - 1] == '_') &&
        name->base[i] != '-' && name->base[i] != '_')
      short_name->base[out++] = name->base[i];

  return short_name;
}

//
//
//

/**
 * @brief Creates a long cli argument for an option.
 *
 * @details Prefixes @c name with '--' and returns the result.
 *
 * @pre
 * - @c arena and @c name must be valid and cannot be `null`.
 * - @c name must not be empty, and must not start with a '-'.
 *
 * @param arena The \ref arena to allocate the long cli argument from.
 * @param name The name of the option.
 *
 * @return A new \ref string containing the long cli argument.
 */
static string *cli_create_long(arena_t *arena, const string *name) {
  htils_assert(name != null && "Name cannot be null.");
  htils_assert(name->len > 0 && "Name cannot be empty.");
  htils_assert(name->base[0] != '-' &&
               "Name shouldn't have dashes in the beginning.");

  string *long_name = string_new(arena, name->len + 2);
  long_name->base[0] = '-';
  long_name->base[1] = '-';
  memcpy(long_name->base + 2, name->base, name->len);
  return long_name;
}

//
//
//

/**
 * @brief Finds an option by its short cli argument.
 *
 * @pre @c cli must be valid and cannot be `null`.
 *
 * @param cli The cli to search.
 * @param c The short cli argument character to find.
 *
 * @return The matching \ref htils_cli_option_t, or `null` when there is none.
 */
static htils_cli_option_t *cli_find_short(htils_cli_t *cli, u8 c) {
  for (u64 i = 0; i < da_len(cli->options); i++)
    if (cli->options[i]->cli_short_short == c)
      return cli->options[i];

  return null;
}

//
//
//

/**
 * @brief Finds an option by a whole short cli argument.
 *
 * @details Compares the argument against every option's full short form, so
 * `-ot` matches an option whose short form is `-ot` instead of being read as
 * `-o` with an unexpected argument.
 *
 * @pre @c cli and @c arg must be valid and cannot be `null`.
 *
 * @param cli The cli to search.
 * @param arg The short cli argument, including its leading '-'.
 *
 * @return The matching \ref htils_cli_option_t, or `null` when there is none.
 */
static htils_cli_option_t *cli_find_short_name(htils_cli_t *cli,
                                               const cstr *arg) {
  u64 len = strlen(arg);

  for (u64 i = 0; i < da_len(cli->options); i++) {
    string *sn = cli->options[i]->cli_short;
    if (sn->len == len && memcmp(sn->base, arg, len) == 0)
      return cli->options[i];
  }

  return null;
}

//
//
//

/**
 * @brief Finds an option by its long cli argument.
 *
 * @pre @c cli and @c name must be valid and cannot be `null`.
 *
 * @param cli The cli to search.
 * @param name The long cli argument to find, without the '--'.
 * @param name_len The length of @c name.
 *
 * @return The matching \ref htils_cli_option_t, or `null` when there is none.
 */
static htils_cli_option_t *cli_find_long(htils_cli_t *cli, const cstr *name,
                                         const u64 name_len) {
  for (u64 i = 0; i < da_len(cli->options); i++) {
    string *ln = cli->options[i]->cli_long;
    if (ln->len >= 2 && (ln->len - 2 == name_len) &&
        memcmp(ln->base + 2, name, name_len) == 0)
      return cli->options[i];
  }
  return null;
}

//
//
//

void cli_add(htils_cli_t *cli, const string *name, const string *desc,
             b32 requires_arg) {
  htils_cli_option_t *option = arena_alloc(cli->arena, htils_cli_option_t, 1);
  option->name = string_dup(cli->arena, name);
  option->desc = string_dup(cli->arena, desc);
  option->cli_short = cli_create_short(cli->arena, name);
  option->cli_long = cli_create_long(cli->arena, name);
  option->cli_short_short = name->base[0];
  option->has_arg = requires_arg;

  da_append(cli->arena, cli->options, option);
}

htils_cli_t *cli_new(arena_t *arena, i64 argc, cstr **argv, const string *name,
                     const string *desc) {
  htils_cli_t *cli = arena_alloc(arena, htils_cli_t, 1);
  cli->argc = argc;
  cli->argv = argv;
  cli->cli_name = (string *)name;
  cli->cli_desc = (string *)desc;
  cli->footer = null;
  da_new(arena, cli->options, 1);
  cli->arena = arena;
  cli->usage = cli_usage;

  cli->optidx = 1;
  cli->next_char = -1;
  cli->optarg = null;
  cli->optopt = 0;

  return cli;
}

i16 parse_cli(htils_cli_t *cli) {
  for (;;) {
    if (cli->next_char != -1) {
      cstr *current_arg = cli->argv[cli->optidx];
      u8 c = current_arg[cli->next_char++];

      if (c == '\0') {
        cli->next_char = -1;
        cli->optidx++;
        continue;
      }

      htils_cli_option_t *option = cli_find_short(cli, c);
      if (!option) {
        cli->optopt = c;
        return '?';
      }

      if (option->has_arg) {
        if (current_arg[cli->next_char] != '\0') {
          cli->optopt = c;
          return ';';
        }

        if (cli->optidx + 1 >= cli->argc) {
          cli->optopt = c;
          return ':';
        }

        cli->optarg = cli->argv[cli->optidx++];
        cli->next_char = -1;
        return option->cli_short_short;
      } else {
        return option->cli_short_short;
      }
    }

    if (cli->optidx >= cli->argc)
      return -1;

    char *arg = cli->argv[cli->optidx];
    if ((strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) &&
        !cli_find_short(cli, 'h')) {
      cli->optidx++;
      cli->usage(cli, cli->argv);
      return -1;
    }

    if (arg[0] == '-' && arg[1] == '-' && arg[2] == '\0') {
      cli->optidx++;
      return -1;
    }

    if (arg[0] == '-' && arg[1] == '-') {
      cstr *name_start = arg + 2;
      cstr *eq = strchr(name_start, '=');

      u64 name_len;
      cstr *value = null;

      if (eq) {
        name_len = eq - name_start;
        value = eq + 1;
      } else
        name_len = strlen(name_start);

      htils_cli_option_t *option = cli_find_long(cli, name_start, name_len);
      if (!option) {
        cli->optopt = name_start[0];
        cli->optidx++;
        return '?';
      }

      if (option->has_arg) {
        if (!eq) {
          cli->optopt = name_start[0];
          cli->optidx++;
          return ':';
        }

        cli->optarg = value;
        cli->optidx++;
        return option->cli_short_short;
      } else {
        if (eq) {
          cli->optopt = name_start[0];
          cli->optidx++;
          return ';';
        }

        cli->optidx++;
        return option->cli_short_short;
      }
    }

    if (arg[0] == '-' && arg[1] != '\0') {
      htils_cli_option_t *short_option = cli_find_short_name(cli, arg);
      if (short_option && short_option->cli_short->len > 2) {
        cli->optidx++;

        if (short_option->has_arg) {
          if (cli->optidx >= cli->argc) {
            cli->optopt = short_option->cli_short_short;
            return ':';
          }

          cli->optarg = cli->argv[cli->optidx++];
        }

        return short_option->cli_short_short;
      }

      cli->next_char = 1;
      continue;
    }

    return -1;
  }
}
