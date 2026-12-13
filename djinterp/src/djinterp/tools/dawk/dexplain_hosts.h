/* Auto-generated. Do not edit by hand.
 * scripts/dawk/gen_dexplain_hosts.awk, run by dawk, from the host
 * functions' registration tables and comment blocks in
 * src/djinterp/tools/dawk/ext/<name>/dhost_<part>.c and the listings
 * in inc/djinterp/tools/dawk/ext/<name>/dhost_<part>.h (312
 * functions).
 */
#ifndef DJINTERP_TOOLS_DAWK_DEXPLAIN_HOSTS_H
#define DJINTERP_TOOLS_DAWK_DEXPLAIN_HOSTS_H 1

// dj_internal_host_doc
//   struct: one host function: the extension -x installs it with, its
//   name, the fewest and most arguments it takes, its parameters, the
//   phrase its header lists it with and its definition's sentence.
struct dj_internal_host_doc
{
    const char* extension;
    const char* name;
    unsigned    least;
    unsigned    most;
    const char* params;
    const char* phrase;
    const char* sentence;
};

static const struct dj_internal_host_doc dj_internal_host_docs[] =
{
    { "cmake", "cmake_open", 1u, 1u,
      "path",
      "a file from disk: f, or -1",
      "A file from disk, or of a text." },
    { "cmake", "cmake_new", 1u, 2u,
      "path[, text]",
      "a file not yet on disk, of the text",
      "A file from disk, or of a text." },
    { "cmake", "cmake_save", 1u, 2u,
      "f[, path]",
      "1 written, 0 unchanged, -1 failed",
      "Saves a file: 1 written, 0 unchanged, -1 failed." },
    { "cmake", "cmake_close", 1u, 1u,
      "f",
      "1, or 0 for no file",
      "Closes a file: 1, or 0 for no file." },
    { "cmake", "cmake_error", 0u, 0u,
      "",
      "why the last failure failed",
      "Why the last failure failed." },
    { "cmake", "cmake_path", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds." },
    { "cmake", "cmake_text", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds." },
    { "cmake", "cmake_changes", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds." },
    { "cmake", "cmake_generated", 1u, 1u,
      "f",
      "1 for a file CMake or a generator wrote",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds." },
    { "cmake", "cmake_commands", 1u, 1u,
      "f",
      "how many",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds." },
    { "cmake", "cmake_command", 3u, 3u,
      "f, n, field",
      "name, line, column, end_line, depth, block - if ... block, or \"\" - "
      "role - open, branch, close, or \"\" - partner - an opener's closer, a "
      "branch's or a closer's opener, 0 for none - unpaired, args, text, "
      "indent",
      "One field of a command: name, line, column, end_line, depth, block, "
      "role, partner, unpaired, args, text or indent." },
    { "cmake", "cmake_name", 2u, 2u,
      "f, n",
      "A command's name.",
      "A command's name." },
    { "cmake", "cmake_args", 2u, 2u,
      "f, n",
      "its name and how many arguments it has",
      "How many arguments a command has." },
    { "cmake", "cmake_find", 2u, 3u,
      "f, name[, after]",
      "the first command after `after` so named, as CMake compares names; 0 "
      "for none",
      "The first command after `after` - 0, the start, by default - whose "
      "name is `name`, as CMake compares names." },
    { "cmake", "cmake_arg", 3u, 4u,
      "f, n, k[, field]",
      "text, as written, by default; value, as CMake reads it; items, the "
      "arguments CMake passes for it, a line each; kind - unquoted, quoted, "
      "bracket - line, column, end_line, legacy, paren",
      "One field of an argument: its text, as written, by default; value, "
      "items, kind, line, column, end_line, legacy or paren." },
    { "cmake", "cmake_value", 3u, 3u,
      "f, n, k",
      "its value",
      "An argument's value." },
    { "cmake", "cmake_find_arg", 3u, 4u,
      "f, n, value[, after]",
      "the first argument after `after` of that value; 0 for none",
      "The first argument of command n after `after` whose value is `value`." },
    { "cmake", "cmake_comments", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, 1 for a file CMake or a generator wrote, and how "
      "many commands and comments it holds." },
    { "cmake", "cmake_comment", 3u, 3u,
      "f, i, field",
      "text, body - what it says, past its `#` or within its brackets - "
      "line, column, end_line, bracket, trailing, command - the one whose "
      "arguments hold it, or 0",
      "A comment's field: its text, its body, where it is, whether it is "
      "bracketed or trails a command, and the command whose arguments hold "
      "it." },
    { "cmake", "cmake_set_arg", 4u, 4u,
      "f, n, k, text",
      "text as written, one argument",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_insert_arg", 4u, 4u,
      "f, n, k, text",
      "before argument k, in its layout; k one past the last appends after "
      "the last",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_insert_after", 4u, 4u,
      "f, n, k, text",
      "after argument k, in its layout",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_remove_arg", 3u, 3u,
      "f, n, k",
      "with its line, when it stood alone there",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_set_name", 3u, 3u,
      "f, n, name",
      "the part it takes in its block kept",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_set_command", 3u, 3u,
      "f, n, text",
      "one command for another, likewise",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_insert_command", 3u, 3u,
      "f, n, text",
      "commands on lines of their own before command n and the comments "
      "leading into it; n one past the last appends; each indented as its "
      "block's commands are",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_remove_command", 2u, 3u,
      "f, n[, last]",
      "commands n to `last`, n by default",
      "A change to a command's arguments, its name, or the commands "
      "themselves: 1 kept, or -1." },
    { "cmake", "cmake_quote", 1u, 1u,
      "value",
      "a quoted argument",
      "A quoted argument." },
    { "cmake", "cmake_bracket", 1u, 1u,
      "value",
      "a bracket argument, or -1",
      "A bracket argument, or -1." },
    { "cmake", "cmake_argument", 1u, 1u,
      "value",
      "unquoted where it can be, else quoted",
      "An argument, unquoted where it can be, else quoted." },
    { "cmake", "cmake_call", 1u, 16u,
      "name[, value ...]",
      "a command of up to 15 values, each as cmake_argument writes it",
      "A command of values, each written as plainly as it can be, a space "
      "apart." },
    { "cmake", "cmake_unquote", 1u, 1u,
      "text",
      "the value of a text read as one argument, or -1",
      "The value of a text read as the one argument of a command." },
    { "cmake", "cmake_split", 1u, 2u,
      "list[, keep]",
      "the items of a list as CMake divides it, a line each; empty ones only "
      "when kept",
      "The items, a line each." },
    { "git", "git_open", 1u, 2u,
      "path[, kind]",
      "a file: f, or -1; its kind - ignore, attributes, config - its name's, "
      "unless named",
      "A file from disk, or of a text." },
    { "git", "git_new", 1u, 3u,
      "path[, kind[, text]]",
      "a file not yet on disk, of the text",
      "A file from disk, or of a text." },
    { "git", "git_save", 1u, 2u,
      "f[, path]",
      "1 written, 0 unchanged, -1 failed",
      "1 written, 0 unchanged - the file there holds the text already - or "
      "-1." },
    { "git", "git_close", 1u, 1u,
      "h",
      "1, or 0 for nothing open",
      "1, the file or repository let go of; 0 for nothing open." },
    { "git", "git_error", 0u, 0u,
      "",
      "why the last failure failed",
      "Why the last failure failed." },
    { "git", "git_path", 1u, 1u,
      "f",
      "A file's path.",
      "A file's path." },
    { "git", "git_kind", 1u, 1u,
      "f",
      "A file's kind.",
      "A file's kind." },
    { "git", "git_text", 1u, 1u,
      "f",
      "A file's text, as it is now.",
      "A file's text, as it is now." },
    { "git", "git_changes", 1u, 1u,
      "f",
      "How many changes a file has kept.",
      "How many changes a file has kept." },
    { "git", "git_kind_of", 1u, 1u,
      "path",
      "ignore, attributes, config, or other",
      "The kind a file's name says: ignore, attributes, config, or other." },
    { "git", "git_problems", 1u, 1u,
      "f",
      "how many; git_problem(f, i, field): line, what",
      "What git refuses in a file: line, what." },
    { "git", "git_problem", 3u, 3u,
      "f, i, field",
      "What git refuses in a file: line, what.",
      "What git refuses in a file: line, what." },
    { "git", "git_lines", 1u, 1u,
      "f",
      "A file's lines: kind, text - the first's past a byte-order mark, as a "
      "line is set - pattern, section, entry.",
      "A file's lines: kind, text - the first's past a byte-order mark, as a "
      "line is set - pattern, section, entry." },
    { "git", "git_line", 3u, 3u,
      "f, i, field",
      "kind - blank, comment, pattern, macro, section, entry, refused - "
      "text, pattern, section, entry; 0 for none",
      "A file's lines: kind, text - the first's past a byte-order mark, as a "
      "line is set - pattern, section, entry." },
    { "git", "git_insert_line", 3u, 3u,
      "f, before, text",
      "before a line, or after the last: the line's index",
      "A line inserted, added after the last, set or taken away: the index "
      "of the line made - 1 for one taken away - or -1." },
    { "git", "git_add_line", 2u, 2u,
      "f, text",
      "after the last",
      "A line inserted, added after the last, set or taken away: the index "
      "of the line made - 1 for one taken away - or -1." },
    { "git", "git_set_line", 3u, 3u,
      "f, i, text",
      "A line inserted, added after the last, set or taken away: the index "
      "of the line made - 1 for one taken away - or -1.",
      "A line inserted, added after the last, set or taken away: the index "
      "of the line made - 1 for one taken away - or -1." },
    { "git", "git_remove_line", 2u, 2u,
      "f, i",
      "A line inserted, added after the last, set or taken away: the index "
      "of the line made - 1 for one taken away - or -1.",
      "A line inserted, added after the last, set or taken away: the index "
      "of the line made - 1 for one taken away - or -1." },
    { "git", "git_patterns", 1u, 1u,
      "f",
      "An ignore or attribute file's patterns: line, text, pattern, negated, "
      "directory, anywhere, quoted, macro, states.",
      "An ignore or attribute file's patterns: line, text, pattern, negated, "
      "directory, anywhere, quoted, macro, states." },
    { "git", "git_pattern", 3u, 3u,
      "f, i, field",
      "line, text - as written - pattern - as git matches it - negated, "
      "directory, anywhere, quoted, macro, states",
      "An ignore or attribute file's patterns: line, text, pattern, negated, "
      "directory, anywhere, quoted, macro, states." },
    { "git", "git_state", 4u, 4u,
      "f, i, n, field",
      "the nth state of a pattern's line: name, state - set, unset, "
      "unspecified, value - value, text",
      "The nth state of a pattern's line: name, state, value, text." },
    { "git", "git_set_state", 3u, 3u,
      "f, i, state",
      "a state as written: text, -text, !text, eol=lf",
      "A state, as written - text, -text, !text, eol=lf - put on a pattern's "
      "line, or every state of a name taken off it." },
    { "git", "git_remove_state", 3u, 3u,
      "f, i, name",
      "A state, as written - text, -text, !text, eol=lf - put on a pattern's "
      "line, or every state of a name taken off it.",
      "A state, as written - text, -text, !text, eol=lf - put on a pattern's "
      "line, or every state of a name taken off it." },
    { "git", "git_match", 2u, 2u,
      "f, path",
      "the pattern that decides the path, the last that matches it; 0 for "
      "none. A path ending in `/` is a directory's",
      "The pattern that decides a path, from 1; 0 for none." },
    { "git", "git_sections", 1u, 1u,
      "f",
      "A configuration's sections: name, subsection, prefix, line, legacy, "
      "entries, first.",
      "A configuration's sections: name, subsection, prefix, line, legacy, "
      "entries, first." },
    { "git", "git_section", 3u, 3u,
      "f, i, field",
      "name, subsection, prefix, line, legacy, entries, first",
      "A configuration's sections: name, subsection, prefix, line, legacy, "
      "entries, first." },
    { "git", "git_entries", 1u, 1u,
      "f",
      "A configuration's entries: key, name, value, has_value, raw, line, "
      "last_line, section, text.",
      "A configuration's entries: key, name, value, has_value, raw, line, "
      "last_line, section, text." },
    { "git", "git_entry", 3u, 3u,
      "f, i, field",
      "key, name, value, has_value, raw, line, last_line, section, text",
      "A configuration's entries: key, name, value, has_value, raw, line, "
      "last_line, section, text." },
    { "git", "git_find_entry", 2u, 3u,
      "f, key[, after]",
      "The first entry of a key, or section of a name, after `after`; 0 for "
      "none.",
      "The first entry of a key, or section of a name, after `after`; 0 for "
      "none." },
    { "git", "git_find_section", 2u, 3u,
      "f, name[, after]",
      "the first after `after`; 0 for none",
      "The first entry of a key, or section of a name, after `after`; 0 for "
      "none." },
    { "git", "git_set", 3u, 3u,
      "f, key, value",
      "as git config key value",
      "A configuration changed as git config changes one: 1 kept, or -1." },
    { "git", "git_add", 3u, 3u,
      "f, key, value",
      "as git config --add",
      "A configuration changed as git config changes one: 1 kept, or -1." },
    { "git", "git_unset", 2u, 3u,
      "f, key[, all]",
      "as git config --unset, --unset-all",
      "A configuration changed as git config changes one: 1 kept, or -1." },
    { "git", "git_set_entry", 2u, 3u,
      "f, i[, value]",
      "One entry given a value - its name alone without one - or taken away.",
      "One entry given a value - its name alone without one - or taken away." },
    { "git", "git_remove_entry", 2u, 2u,
      "f, i",
      "One entry given a value - its name alone without one - or taken away.",
      "One entry given a value - its name alone without one - or taken away." },
    { "git", "git_rename_section", 3u, 3u,
      "f, name, to",
      "A configuration changed as git config changes one: 1 kept, or -1.",
      "A configuration changed as git config changes one: 1 kept, or -1." },
    { "git", "git_remove_section", 2u, 2u,
      "f, name",
      "A configuration changed as git config changes one: 1 kept, or -1.",
      "A configuration changed as git config changes one: 1 kept, or -1." },
    { "git", "git_config", 2u, 2u,
      "h, key",
      "the value git config key gives; \"\" for none",
      "" },
    { "git", "git_config_all", 2u, 2u,
      "h, key",
      "every value, a line each",
      "Every value of a key, a line each." },
    { "git", "git_config_count", 2u, 2u,
      "h, key",
      "how many entries the key has",
      "How many entries a key has." },
    { "git", "git_config_bool", 2u, 3u,
      "h, key[, default]",
      "A key's value as git reads a boolean: 1 or 0.",
      "A key's value as git reads a boolean: 1 or 0." },
    { "git", "git_config_int", 2u, 3u,
      "h, key[, default]",
      "as git reads a boolean - 1 or 0 - or a number",
      "A key's value as git reads a number." },
    { "git", "git_wildmatch", 2u, 3u,
      "pattern, text[, flags]",
      "1 or 0; flags: pathname, casefold",
      "1 when git's wildmatch matches the whole text; flags among pathname "
      "and casefold." },
    { "git", "git_key", 1u, 1u,
      "key",
      "the key as git compares keys; \"\" for one git refuses",
      "A key as git compares keys; \"\" for one git refuses." },
    { "git", "git_quote_value", 1u, 1u,
      "value",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes.",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes." },
    { "git", "git_quote_subsection", 1u, 1u,
      "name",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes.",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes." },
    { "git", "git_quote_path", 1u, 1u,
      "path",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes.",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes." },
    { "git", "git_unquote", 1u, 1u,
      "text",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes.",
      "Text quoted as git config writes a value or a subsection, as git "
      "writes a path, or read from C's quotes." },
    { "git", "git_repo", 0u, 1u,
      "[path]",
      "the repository a path is in: r, or -1",
      "The repository a path - the working directory's, without one - is in." },
    { "git", "git_dir", 1u, 1u,
      "r",
      "A repository's directory.",
      "A repository's directory." },
    { "git", "git_common_dir", 1u, 1u,
      "r",
      "A repository's common directory.",
      "A repository's common directory." },
    { "git", "git_work_tree", 1u, 1u,
      "r",
      "A repository's work tree; \"\" when bare.",
      "A repository's work tree; \"\" when bare." },
    { "git", "git_hash", 1u, 1u,
      "r",
      "sha1 or sha256",
      "A repository's hash: sha1 or sha256." },
    { "git", "git_config_file", 1u, 2u,
      "r[, scope]",
      "the file git config --scope writes: local, worktree, global, system",
      "The file git config --scope writes - local, worktree, global, system "
      "- to open and change." },
    { "git", "git_settings", 1u, 1u,
      "r",
      "A repository's settings, in git's order: key, value, has_value, file, "
      "line, scope, included.",
      "A repository's settings, in git's order: key, value, has_value, file, "
      "line, scope, included." },
    { "git", "git_setting", 3u, 3u,
      "r, i, field",
      "key, value, has_value, file, line, scope, included",
      "A repository's settings, in git's order: key, value, has_value, file, "
      "line, scope, included." },
    { "git", "git_rev", 2u, 2u,
      "r, name",
      "the name in hex",
      "A revision's object in hex, whole or as short as git rev-parse "
      "--short makes it; or whether the repository holds it." },
    { "git", "git_short", 2u, 3u,
      "r, name[, least]",
      "as git rev-parse --short",
      "A revision's object in hex, whole or as short as git rev-parse "
      "--short makes it; or whether the repository holds it." },
    { "git", "git_exists", 2u, 2u,
      "r, name",
      "1 for a name of an object there, else 0",
      "A revision's object in hex, whole or as short as git rev-parse "
      "--short makes it; or whether the repository holds it." },
    { "git", "git_type", 2u, 2u,
      "r, name",
      "An object's type, its size, and its content, as git cat-file gives "
      "them.",
      "An object's type, its size, and its content, as git cat-file gives "
      "them." },
    { "git", "git_size", 2u, 2u,
      "r, name",
      "An object's type, its size, and its content, as git cat-file gives "
      "them.",
      "An object's type, its size, and its content, as git cat-file gives "
      "them." },
    { "git", "git_cat", 2u, 2u,
      "r, name",
      "An object's type, its size, and its content, as git cat-file gives "
      "them.",
      "An object's type, its size, and its content, as git cat-file gives "
      "them." },
    { "git", "git_commit", 3u, 3u,
      "r, name, field",
      "oid, tree, parents, parent_count, author, author_email, author_time, "
      "author_zone, committer, committer_email, committer_time, "
      "committer_zone, encoding, message, subject, body",
      "A commit, a tag peeled to one: oid, tree, parents, parent_count, "
      "author, author_email, author_time, author_zone, committer and its "
      "kin, encoding, message, subject, body." },
    { "git", "git_tag", 3u, 3u,
      "r, name, field",
      "oid, object, type, tag, tagger, tagger_email, tagger_time, "
      "tagger_zone, message",
      "An annotated tag: oid, object, type, tag, tagger, tagger_email, "
      "tagger_time, tagger_zone, message." },
    { "git", "git_tree", 2u, 3u,
      "r, name[, deep]",
      "as git ls-tree, or ls-tree -r: mode, type, name, a tab, path",
      "A tree's entries - a commit's or tag's tree - as git ls-tree, or "
      "ls-tree -r, writes them." },
    { "git", "git_hash_object", 2u, 3u,
      "r, content[, type]",
      "the name git gives it, writing nothing",
      "The name git gives content of a type - a blob's, without one - as git "
      "hash-object does, writing nothing." },
    { "git", "git_refs", 1u, 2u,
      "r[, prefix]",
      "every ref, by full name, sorted",
      "Every ref whose name begins with a prefix - all under refs/ without "
      "one - by full name, sorted." },
    { "git", "git_ref", 3u, 3u,
      "r, ref, field",
      "oid, target, peeled",
      "A ref by its full name: oid, what it names; target, the ref a "
      "symbolic one names first, else \"\"; peeled, what a tag it names "
      "peels to, else its oid." },
    { "git", "git_symbolic", 2u, 2u,
      "r, ref",
      "the ref a symbolic ref names",
      "The ref a symbolic ref names, \"\" for one that is not; HEAD's branch "
      "without refs/heads/, \"\" when HEAD is detached." },
    { "git", "git_branch", 1u, 1u,
      "r",
      "HEAD's branch, without refs/heads/; \"\" when detached",
      "The ref a symbolic ref names, \"\" for one that is not; HEAD's branch "
      "without refs/heads/, \"\" when HEAD is detached." },
    { "git", "git_log", 2u, 5u,
      "r, revisions[, most[, path[, first_parent]]]",
      "the commits, as git rev-list gives them; revisions apart by blanks, "
      "^rev to exclude",
      "The commits the revisions reach, as git rev-list gives them." },
    { "git", "git_merge_base", 3u, 3u,
      "r, a, b",
      "as git merge-base --all",
      "The best common ancestors of two commits, as git merge-base --all "
      "gives them." },
    { "git", "git_index", 1u, 1u,
      "r",
      "The index's entries, by path and stage: path, mode, oid, stage, size, "
      "mtime, ctime, assume_valid, skip_worktree, intent_to_add.",
      "The index's entries, by path and stage: path, mode, oid, stage, size, "
      "mtime, ctime, assume_valid, skip_worktree, intent_to_add." },
    { "git", "git_index_entry", 3u, 3u,
      "r, i, field",
      "path, mode, oid, stage, size, mtime, ctime, assume_valid, "
      "skip_worktree, intent_to_add",
      "The index's entries, by path and stage: path, mode, oid, stage, size, "
      "mtime, ctime, assume_valid, skip_worktree, intent_to_add." },
    { "git", "git_index_find", 2u, 3u,
      "r, path[, stage]",
      "The index's entry of a path, at a stage - 0 without one - from 1; 0 "
      "for none.",
      "The index's entry of a path, at a stage - 0 without one - from 1; 0 "
      "for none." },
    { "git", "git_ignored", 2u, 2u,
      "h, path",
      "1 when the repository, or an ignore file, ignores the path; else 0",
      "1 when a repository's rules, or one ignore file, ignore a path, else "
      "0; and what decided, as git check-ignore -v writes it, \"\" for "
      "nothing." },
    { "git", "git_ignore_rule", 2u, 2u,
      "h, path",
      "what decided, as git check-ignore -v: file:line:pattern; \"\" for "
      "nothing",
      "1 when a repository's rules, or one ignore file, ignore a path, else "
      "0; and what decided, as git check-ignore -v writes it, \"\" for "
      "nothing." },
    { "git", "git_attr", 2u, 3u,
      "h, path[, name]",
      "an attribute's state for the path - set, unset, unspecified, or its "
      "value - or, unnamed, every one, \"name: state\" a line, as git "
      "check-attr -a",
      "An attribute's state for a path - set, unset, unspecified, or its "
      "value - or every attribute's, \"name: state\" a line, as git "
      "check-attr -a." },
    { "git", "git_status", 1u, 2u,
      "r[, options]",
      "as git status --porcelain --no-renames, \"XY path\" a line; options "
      "-uno, -uall, --ignored",
      "The work tree's status, as git status --porcelain --no-renames gives "
      "it: \"XY path\" a line." },
    { "msvs", "msvs_guid", 1u, 1u,
      "name",
      "a GUID made from the name, the same every time: lower case, without "
      "braces",
      "A version 5 GUID of the name." },
    { "msvs", "msvs_relative", 2u, 3u,
      "directory, path[, separator]",
      "the path as read from the directory, both from one place; `\\` "
      "between its parts, or the separator given",
      "The path from the directory." },
    { "msvs", "msvs_glob", 1u, 2u,
      "pattern[, which]",
      "the paths the pattern names, `*`, `?` and [...] matching within a "
      "part, sorted and one to a line; files, or \"dirs\", or \"all\"",
      "The paths, sorted, one to a line." },
    { "msvs", "msvs_exists", 1u, 1u,
      "path",
      "1 for a file, 2 for a directory, 0 for nothing",
      "What a path names, and what its name says." },
    { "msvs", "msvs_kind", 1u, 1u,
      "path",
      "what Visual Studio file its name says it is: solution, project, "
      "filters, user, props or other",
      "What a path names, and what its name says." },
    { "msvs", "sln_open", 1u, 1u,
      "path",
      "The solution's number, or -1.",
      "The solution's number, or -1." },
    { "msvs", "sln_new", 1u, 1u,
      "path",
      "A .slnx with no projects, or a .sln as Visual Studio 2022 begins one.",
      "A .slnx with no projects, or a .sln as Visual Studio 2022 begins one." },
    { "msvs", "sln_save", 1u, 2u,
      "s[, path]",
      "1 written, 2 the file held it already, or -1.",
      "1 written, 2 the file held it already, or -1." },
    { "msvs", "sln_close", 1u, 1u,
      "s",
      "1, or 0 for a number naming nothing.",
      "1, or 0 for a number naming nothing." },
    { "msvs", "sln_error", 0u, 0u,
      "",
      "The last failure, and what a solution is.",
      "The last failure, and what a solution is." },
    { "msvs", "sln_path", 1u, 1u,
      "s",
      "The last failure, and what a solution is.",
      "The last failure, and what a solution is." },
    { "msvs", "sln_form", 1u, 1u,
      "s",
      "The last failure, and what a solution is.",
      "The last failure, and what a solution is." },
    { "msvs", "sln_changes", 1u, 1u,
      "s",
      "The last failure, and what a solution is.",
      "The last failure, and what a solution is." },
    { "msvs", "sln_projects", 1u, 1u,
      "s",
      "How many projects, folders or configurations a solution has.",
      "How many projects, folders or configurations a solution has." },
    { "msvs", "sln_project", 3u, 3u,
      "s, i, field",
      "Name, path, type, id, folder or line; \"\" for anything else.",
      "Name, path, type, id, folder or line; \"\" for anything else." },
    { "msvs", "sln_find", 2u, 2u,
      "s, path",
      "The project's number, or 0.",
      "The project's number, or 0." },
    { "msvs", "sln_dependencies", 2u, 2u,
      "s, i",
      "How many projects project i builds after, and the path of the k-th.",
      "How many projects project i builds after, and the path of the k-th." },
    { "msvs", "sln_dependency", 3u, 3u,
      "s, i, k",
      "How many projects project i builds after, and the path of the k-th.",
      "How many projects project i builds after, and the path of the k-th." },
    { "msvs", "sln_folders", 1u, 1u,
      "s",
      "How many projects, folders or configurations a solution has.",
      "How many projects, folders or configurations a solution has." },
    { "msvs", "sln_folder", 2u, 2u,
      "s, i",
      "A folder's path, and a configuration.",
      "A folder's path, and a configuration." },
    { "msvs", "sln_configs", 1u, 1u,
      "s",
      "How many projects, folders or configurations a solution has.",
      "How many projects, folders or configurations a solution has." },
    { "msvs", "sln_config", 2u, 2u,
      "s, i",
      "A folder's path, and a configuration.",
      "A folder's path, and a configuration." },
    { "msvs", "sln_add_project", 2u, 4u,
      "s, path[, folder[, id]]",
      "The project's number, or -1; one listed already is its own number.",
      "The project's number, or -1; one listed already is its own number." },
    { "msvs", "sln_remove_project", 2u, 2u,
      "s, path",
      "1, 0 for none, or -1.",
      "1, 0 for none, or -1." },
    { "msvs", "sln_add_folder", 2u, 2u,
      "s, folder",
      "The folder, and each holding it.",
      "The folder, and each holding it." },
    { "msvs", "sln_add_config", 2u, 2u,
      "s, config",
      "A configuration, for the solution and every project.",
      "A configuration, for the solution and every project." },
    { "msvs", "vcxproj_open", 1u, 1u,
      "path",
      "The root's handle, or -1.",
      "The root's handle, or -1." },
    { "msvs", "vcxproj_new", 1u, 2u,
      "path[, template]",
      "The root's handle of a file not yet saved, or -1.",
      "The root's handle of a file not yet saved, or -1." },
    { "msvs", "vcxproj_save", 1u, 2u,
      "e[, path]",
      "1 written, 2 the file held it already, or -1.",
      "1 written, 2 the file held it already, or -1." },
    { "msvs", "vcxproj_close", 1u, 1u,
      "e",
      "1, or 0 when `e` names nothing; the file's place is kept, empty.",
      "1, or 0 when `e` names nothing; the file's place is kept, empty." },
    { "msvs", "vcxproj_error", 0u, 0u,
      "",
      "Why the last -1 was given.",
      "Why the last -1 was given." },
    { "msvs", "vcxproj_path", 1u, 1u,
      "e",
      "The file's path, its kind, and the changes it has had.",
      "The file's path, its kind, and the changes it has had." },
    { "msvs", "vcxproj_kind", 1u, 1u,
      "e",
      "The file's path, its kind, and the changes it has had.",
      "The file's path, its kind, and the changes it has had." },
    { "msvs", "vcxproj_changes", 1u, 1u,
      "e",
      "The file's path, its kind, and the changes it has had.",
      "The file's path, its kind, and the changes it has had." },
    { "msvs", "vcxproj_root", 1u, 1u,
      "e",
      "An element's root, parent, first child or next sibling.",
      "An element's root, parent, first child or next sibling." },
    { "msvs", "vcxproj_parent", 1u, 1u,
      "e",
      "An element's root, parent, first child or next sibling.",
      "An element's root, parent, first child or next sibling." },
    { "msvs", "vcxproj_first", 1u, 1u,
      "e",
      "An element's root, parent, first child or next sibling.",
      "An element's root, parent, first child or next sibling." },
    { "msvs", "vcxproj_next", 1u, 1u,
      "e",
      "An element's root, parent, first child or next sibling.",
      "An element's root, parent, first child or next sibling." },
    { "msvs", "vcxproj_children", 1u, 1u,
      "e",
      "How many children an element has, the line it starts on, or how many "
      "elements hold it.",
      "How many children an element has, the line it starts on, or how many "
      "elements hold it." },
    { "msvs", "vcxproj_find", 2u, 3u,
      "e, name[, after]",
      "Within an element, its descendants follow it in order up to the first "
      "element that starts past its end.",
      "Within an element, its descendants follow it in order up to the first "
      "element that starts past its end." },
    { "msvs", "vcxproj_name", 1u, 1u,
      "e",
      "An element's name, as written, and its text, decoded.",
      "An element's name, as written, and its text, decoded." },
    { "msvs", "vcxproj_line", 1u, 1u,
      "e",
      "How many children an element has, the line it starts on, or how many "
      "elements hold it.",
      "How many children an element has, the line it starts on, or how many "
      "elements hold it." },
    { "msvs", "vcxproj_depth", 1u, 1u,
      "e",
      "How many children an element has, the line it starts on, or how many "
      "elements hold it.",
      "How many children an element has, the line it starts on, or how many "
      "elements hold it." },
    { "msvs", "vcxproj_attr", 2u, 2u,
      "e, name",
      "An attribute's value, decoded, and whether it is there.",
      "An attribute's value, decoded, and whether it is there." },
    { "msvs", "vcxproj_has", 2u, 2u,
      "e, name",
      "An attribute's value, decoded, and whether it is there.",
      "An attribute's value, decoded, and whether it is there." },
    { "msvs", "vcxproj_text", 1u, 1u,
      "e",
      "An element's name, as written, and its text, decoded.",
      "An element's name, as written, and its text, decoded." },
    { "msvs", "vcxproj_condition", 1u, 1u,
      "e",
      "\"\", the configuration tested, or \"?\".",
      "\"\", the configuration tested, or \"?\"." },
    { "msvs", "vcxproj_applies", 2u, 2u,
      "e, config",
      "1, 0 or 2.",
      "1, 0 or 2." },
    { "msvs", "vcxproj_property", 2u, 3u,
      "e, name[, config]",
      "Every property group's child so named, in order, the last that "
      "applies winning, as MSBuild's evaluation would leave it if nothing "
      "were expanded.",
      "Every property group's child so named, in order, the last that "
      "applies winning, as MSBuild's evaluation would leave it if nothing "
      "were expanded." },
    { "msvs", "vcxproj_item", 3u, 3u,
      "e, type, include",
      "The item's handle, or 0.",
      "The item's handle, or 0." },
    { "msvs", "vcxproj_add_item", 3u, 4u,
      "e, type, include[, filter]",
      "The item, beside its kind and in order; one already there is the "
      "item, given the filter when one is named.",
      "The item, beside its kind and in order; one already there is the "
      "item, given the filter when one is named." },
    { "msvs", "vcxproj_remove_item", 3u, 3u,
      "e, type, include",
      "1, 0 for none, or -1.",
      "1, 0 for none, or -1." },
    { "msvs", "vcxproj_set_attr", 3u, 3u,
      "e, name, value",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes.",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes." },
    { "msvs", "vcxproj_remove_attr", 2u, 2u,
      "e, name",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes.",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes." },
    { "msvs", "vcxproj_set_text", 2u, 2u,
      "e, text",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes.",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes." },
    { "msvs", "vcxproj_remove", 1u, 1u,
      "e",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes.",
      "Vcxproj_set_text(e, text), vcxproj_remove(e) The document's own "
      "changes." },
    { "ninja", "ninja_open", 1u, 1u,
      "path",
      "a file from disk: f, or -1",
      "A file from disk: its handle, or -1." },
    { "ninja", "ninja_new", 1u, 2u,
      "path[, text]",
      "a file not yet on disk, of the text",
      "A file not yet on disk, of the text: its handle, or -1." },
    { "ninja", "ninja_save", 1u, 2u,
      "f[, path]",
      "1 written, 0 unchanged, -1 failed",
      "Saves a file: 1 written, 0 unchanged, -1 failed." },
    { "ninja", "ninja_close", 1u, 1u,
      "f",
      "1, or 0 for no file",
      "Closes a file: 1, or 0 for no file." },
    { "ninja", "ninja_error", 0u, 0u,
      "",
      "why the last call failed; \"\" when it did not, so a text of \"-1\" "
      "and a failure are told apart",
      "Why the last call failed; \"\" when it did not." },
    { "ninja", "ninja_path", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds." },
    { "ninja", "ninja_text", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds." },
    { "ninja", "ninja_changes", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds." },
    { "ninja", "ninja_statements", 1u, 1u,
      "f",
      "how many",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds." },
    { "ninja", "ninja_statement", 3u, 3u,
      "f, n, field",
      "kind - variable, rule, build, pool, default, include, subninja - "
      "name, a build's its rule's; value, unparsed, and value_text, as "
      "written, a variable's or an include's file; text, line, end_line, "
      "paths, bindings",
      "One field of a statement." },
    { "ninja", "ninja_find", 2u, 4u,
      "f, kind[, name[, after]]",
      "the first statement after `after` of the kind, and of the name - a "
      "build's outputs, an include's file - 0 for none",
      "The first statement after `after` of the kind, and of the name; 0 for "
      "none." },
    { "ninja", "ninja_paths", 2u, 3u,
      "f, n[, section]",
      "how many, of a section",
      "How many paths a statement has, of a section." },
    { "ninja", "ninja_path_at", 3u, 4u,
      "f, n, k[, field]",
      "unparsed; section, line",
      "A statement's k-th path's field: its text as written, by default, its "
      "value unparsed, its section, or its line." },
    { "ninja", "ninja_bindings", 2u, 2u,
      "f, n",
      "How many bindings a statement has.",
      "How many bindings a statement has." },
    { "ninja", "ninja_binding", 3u, 4u,
      "f, n, k[, field]",
      "name by default; text, as written; value, unparsed; line",
      "A statement's k-th binding's field: its name, by default, its text as "
      "written, its value unparsed, or its line." },
    { "ninja", "ninja_find_binding", 3u, 3u,
      "f, n, name",
      "the last of the name; 0 for none",
      "The last binding of the name; 0 for none." },
    { "ninja", "ninja_comments", 1u, 1u,
      "f",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds.",
      "What a file is, by the field each names: its path, its text, how many "
      "changes it has kept, and how many statements and comments it holds." },
    { "ninja", "ninja_comment", 3u, 3u,
      "f, i, field",
      "text, body, line, statement",
      "One field of a comment: text, body, line or statement." },
    { "ninja", "ninja_set_value", 3u, 3u,
      "f, n, text",
      "a variable's value, as written",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_set_name", 3u, 3u,
      "f, n, name",
      "a variable's, rule's, pool's name, or the rule a build uses",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_set_binding", 4u, 4u,
      "f, n, name, text",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1.",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_remove_binding", 3u, 3u,
      "f, n, name",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1.",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_set_path", 4u, 4u,
      "f, n, k, text",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1.",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_insert_path", 5u, 5u,
      "f, n, section, k, text",
      "the kth of its section; one past its last appends",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_remove_path", 3u, 3u,
      "f, n, k",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1.",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_insert", 3u, 3u,
      "f, n, text",
      "statements before statement n; n one past the last appends",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_replace", 3u, 3u,
      "f, n, text",
      "one statement for another of its kind",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_remove", 2u, 3u,
      "f, n[, last]",
      "statements n to `last`",
      "A change to a statement's value, name, bindings or paths, or to the "
      "statements themselves: 1 kept, or -1." },
    { "ninja", "ninja_escape", 1u, 2u,
      "text[, how]",
      "escaped as a path, or, `how` \"value\" or \"newline\", as a value, a "
      "newline written `$^` for the second; -1 for what cannot be written so",
      "A text escaped as a path, or as a value; -1 for what cannot be "
      "written so." },
    { "ninja", "ninja_canonical", 1u, 2u,
      "path[, win32]",
      "A path in ninja's canonical form.",
      "A path in ninja's canonical form." },
    { "ninja", "ninja_shell_escape", 1u, 2u,
      "path[, win32]",
      "A path as ninja writes it into a command.",
      "A path as ninja writes it into a command." },
    { "ninja", "ninja_load", 1u, 3u,
      "path[, directory[, version]]",
      "a build from its manifest: g, or -1",
      "A build from its manifest: its handle, or -1." },
    { "ninja", "ninja_unload", 1u, 1u,
      "g",
      "1, or 0 for no build",
      "Unloads a build: 1, or 0 for no build." },
    { "ninja", "ninja_edges", 1u, 1u,
      "g",
      "How many edges a build has.",
      "How many edges a build has." },
    { "ninja", "ninja_edge", 3u, 3u,
      "g, e, field",
      "rule, phony, pool, file, line, outputs, implicit_outputs, inputs, "
      "implicit, order_only, validations - the last six each a path to a line",
      "A loaded graph's edge's field: its rule, whether it is phony, its "
      "pool, file and line, or its outputs and inputs of each kind, a path "
      "to a line." },
    { "ninja", "ninja_edge_var", 3u, 4u,
      "g, e, name[, raw]",
      "a binding evaluated as ninja does, $in and $out shell-escaped unless "
      "raw; -1 for a cycle",
      "A binding evaluated as ninja does, $in and $out shell-escaped unless "
      "raw; -1 for a cycle." },
    { "ninja", "ninja_nodes", 1u, 1u,
      "g",
      "How many nodes a build has.",
      "How many nodes a build has." },
    { "ninja", "ninja_node", 3u, 3u,
      "g, n, field",
      "path, in_edge - 0 for a source - out_edges, validation_edges, each an "
      "edge to a line",
      "One field of a node: path, in_edge, out_edges or validation_edges." },
    { "ninja", "ninja_find_node", 2u, 2u,
      "g, path",
      "made canonical first; 0 for none",
      "A node by its path, made canonical first; 0 for none." },
    { "ninja", "ninja_defaults", 1u, 1u,
      "g",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools.",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools." },
    { "ninja", "ninja_roots", 1u, 1u,
      "g",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools.",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools." },
    { "ninja", "ninja_rules", 1u, 1u,
      "g",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools.",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools." },
    { "ninja", "ninja_pools", 1u, 1u,
      "g",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools.",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools." },
    { "ninja", "ninja_files", 1u, 1u,
      "g",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools.",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools." },
    { "ninja", "ninja_warnings", 1u, 1u,
      "g",
      "each one to a line; the default pool, which has no name, not among "
      "the pools",
      "A loaded graph's defaults, roots, rules, pools, files or warnings, "
      "each one to a line; the default pool, which has no name, not among "
      "the pools." },
    { "ninja", "ninja_rule", 2u, 3u,
      "g, name[, binding]",
      "a binding as written, unparsed, -1 for one the rule has not; with "
      "none named, the names it binds, one to a line",
      "A rule's binding as written, -1 for one it has not; with none named, "
      "the names it binds." },
    { "ninja", "ninja_pool", 2u, 2u,
      "g, name",
      "its depth; -1 for none",
      "A pool's depth; -1 for none." },
    { "ninja", "ninja_variable", 2u, 2u,
      "g, name",
      "the top scope's",
      "A variable of the top scope." },
    { "story", "story_open", 1u, 1u,
      "path",
      "The slide count, or -1; a story already open is closed first, unsaved "
      "changes and all, as a program that opens a second has finished the "
      "first.",
      "The slide count, or -1; a story already open is closed first, unsaved "
      "changes and all, as a program that opens a second has finished the "
      "first." },
    { "story", "story_close", 0u, 0u,
      "",
      "Always 1; closing nothing is not a mistake.",
      "Always 1; closing nothing is not a mistake." },
    { "story", "story_error", 0u, 0u,
      "",
      "Why the last open, replacement or save failed; \"\" after one that "
      "worked.",
      "Why the last open, replacement or save failed; \"\" after one that "
      "worked." },
    { "story", "story_notes", 0u, 0u,
      "",
      "What the driver noted of the story open, one note per line; \"\" with "
      "none.",
      "What the driver noted of the story open, one note per line; \"\" with "
      "none." },
    { "story", "story_slides", 0u, 0u,
      "",
      "The slide count, and the replacements not yet saved.",
      "The slide count, and the replacements not yet saved." },
    { "story", "story_changes", 0u, 0u,
      "",
      "The slide count, and the replacements not yet saved.",
      "The slide count, and the replacements not yet saved." },
    { "story", "story_slide", 1u, 1u,
      "key",
      "The slide a key names, from 1, or 0.",
      "The slide a key names, from 1, or 0." },
    { "story", "story_slide_name", 1u, 1u,
      "n",
      "What the story says of a slide; \"\" or 0 for one that is not there.",
      "What the story says of a slide; \"\" or 0 for one that is not there." },
    { "story", "story_slide_scene", 1u, 1u,
      "n",
      "What the story says of a slide; \"\" or 0 for one that is not there.",
      "What the story says of a slide; \"\" or 0 for one that is not there." },
    { "story", "story_slide_number", 1u, 1u,
      "n",
      "What the story says of a slide; \"\" or 0 for one that is not there.",
      "What the story says of a slide; \"\" or 0 for one that is not there." },
    { "story", "story_audio", 1u, 1u,
      "n",
      "How many audio files a slide holds, and the name of its k-th, 1 by "
      "default.",
      "How many audio files a slide holds, and the name of its k-th, 1 by "
      "default." },
    { "story", "story_audio_name", 1u, 2u,
      "n [, k]",
      "How many audio files a slide holds, and the name of its k-th, 1 by "
      "default.",
      "How many audio files a slide holds, and the name of its k-th, 1 by "
      "default." },
    { "story", "story_replace_audio", 2u, 3u,
      "n, file [, k]",
      "1 when replaced, 0 when the slide or its k-th audio is not there, -1 "
      "when refused or failed, with story_error() saying why.",
      "1 when replaced, 0 when the slide or its k-th audio is not there, -1 "
      "when refused or failed, with story_error() saying why." },
    { "story", "story_save", 1u, 1u,
      "path",
      "1 when written, -1 otherwise.",
      "1 when written, -1 otherwise." },
    { "story", "story_match", 2u, 3u,
      "expression, name [, group]",
      "The key a rule reads out of a file's name, or \"\" when it does not "
      "match.",
      "The key a rule reads out of a file's name, or \"\" when it does not "
      "match." },
    { "story", "story_layers", 1u, 1u,
      "n",
      "How many layers are over a slide's base layer; a layer's name, \"\" "
      "for the base layer; how long a layer's timeline is, in milliseconds, "
      "-1 when not known or not there.",
      "How many layers are over a slide's base layer; a layer's name, \"\" "
      "for the base layer; how long a layer's timeline is, in milliseconds, "
      "-1 when not known or not there." },
    { "story", "story_layer", 2u, 2u,
      "n, key",
      "The layer of slide n a key names - 0 for the base layer - or -1.",
      "The layer of slide n a key names - 0 for the base layer - or -1." },
    { "story", "story_layer_name", 2u, 2u,
      "n, l",
      "How many layers are over a slide's base layer; a layer's name, \"\" "
      "for the base layer; how long a layer's timeline is, in milliseconds, "
      "-1 when not known or not there.",
      "How many layers are over a slide's base layer; a layer's name, \"\" "
      "for the base layer; how long a layer's timeline is, in milliseconds, "
      "-1 when not known or not there." },
    { "story", "story_layer_length", 1u, 2u,
      "n [, l]",
      "How many layers are over a slide's base layer; a layer's name, \"\" "
      "for the base layer; how long a layer's timeline is, in milliseconds, "
      "-1 when not known or not there.",
      "How many layers are over a slide's base layer; a layer's name, \"\" "
      "for the base layer; how long a layer's timeline is, in milliseconds, "
      "-1 when not known or not there." },
    { "story", "story_sounds", 1u, 2u,
      "n [, l]",
      "The sounds on a slide's layer, the base layer when none is named.",
      "The sounds on a slide's layer, the base layer when none is named." },
    { "story", "story_sound_name", 3u, 3u,
      "n, l, k",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there.",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there." },
    { "story", "story_sound_media", 3u, 3u,
      "n, l, k",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there.",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there." },
    { "story", "story_sound_captions", 3u, 3u,
      "n, l, k",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there.",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there." },
    { "story", "story_sound_start", 3u, 3u,
      "n, l, k",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there.",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there." },
    { "story", "story_sound_length", 3u, 3u,
      "n, l, k",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there.",
      "What the story says of the k-th sound on layer l of slide n - the "
      "name a reader knows it by, the media it plays, its captions' name, "
      "where it starts and how long it plays, in milliseconds; \"\" or -1 "
      "for one that is not there." },
    { "story", "story_replace_sound", 4u, 4u,
      "n, l, k, file",
      "1 when replaced, 0 when the slide, the layer or the sound is not "
      "there, -1 when refused or failed, with story_error() saying why.",
      "1 when replaced, 0 when the slide, the layer or the sound is not "
      "there, -1 when refused or failed, with story_error() saying why." },
    { "story", "story_add_audio", 3u, 4u,
      "n, l, file [, start]",
      "1 when added to layer l of slide n, start milliseconds into its "
      "timeline (0 when not given), 0 when the slide or the layer is not "
      "there, -1 when refused or failed, with story_error() saying why.",
      "1 when added to layer l of slide n, start milliseconds into its "
      "timeline (0 when not given), 0 when the slide or the layer is not "
      "there, -1 when refused or failed, with story_error() saying why." },
    { "story", "story_audio_length", 1u, 1u,
      "file",
      "How long an audio file plays, in milliseconds, measured as a story "
      "records it; -1 for a file that cannot be read or is not MP3 or WAV "
      "audio.",
      "How long an audio file plays, in milliseconds, measured as a story "
      "records it; -1 for a file that cannot be read or is not MP3 or WAV "
      "audio." },
    { "wiki", "wiki_open", 1u, 2u,
      "path[, dialect]",
      "a page from its file: p, or -1",
      "A page from its file, or of a text." },
    { "wiki", "wiki_new", 1u, 3u,
      "path[, dialect[, text]]",
      "a page not yet on disk, of the text",
      "A page from its file, or of a text." },
    { "wiki", "wiki_save", 1u, 2u,
      "p[, path]",
      "1 written, 0 unchanged, -1 failed",
      "1 written, 0 unchanged, -1 failed." },
    { "wiki", "wiki_close", 1u, 1u,
      "p",
      "1, or 0 for no page",
      "1, or 0 for no page." },
    { "wiki", "wiki_error", 0u, 0u,
      "",
      "why the last failure failed",
      "Why the last failure failed." },
    { "wiki", "wiki_path", 1u, 1u,
      "p",
      "The file it was read from, or is to be saved to.",
      "The file it was read from, or is to be saved to." },
    { "wiki", "wiki_dialect", 1u, 1u,
      "p",
      "Its dialect's name.",
      "Its dialect's name." },
    { "wiki", "wiki_text", 1u, 1u,
      "p",
      "Its text as it is now.",
      "Its text as it is now." },
    { "wiki", "wiki_changes", 1u, 1u,
      "p",
      "How many changes it has taken.",
      "How many changes it has taken." },
    { "wiki", "wiki_page", 1u, 1u,
      "p",
      "the page's name, from its file's",
      "The page's name, from its file's." },
    { "wiki", "wiki_problems", 1u, 1u,
      "p",
      "how many; wiki_problem(p, i, field): line, what",
      "How many problems reading a page found." },
    { "wiki", "wiki_problem", 3u, 3u,
      "p, i, field",
      "A problem's line or what it is.",
      "A problem's line or what it is." },
    { "wiki", "wiki_blocks", 1u, 1u,
      "p",
      "How many blocks a page has.",
      "How many blocks a page has." },
    { "wiki", "wiki_block", 3u, 3u,
      "p, i, field",
      "kind, line, end_line, depth, level, marker, language, parent, text, "
      "content",
      "A block's field." },
    { "wiki", "wiki_sections", 1u, 1u,
      "p",
      "how many headed sections",
      "How many headed sections a page has." },
    { "wiki", "wiki_section", 3u, 3u,
      "p, i, field",
      "title, level, anchor, line, end_line, parent, path, subsections, "
      "text, body, heading",
      "A section's field." },
    { "wiki", "wiki_find_section", 2u, 3u,
      "p, name[, after]",
      "the first after `after` whose title, anchor or path - titles apart by "
      "`/` - is the name; 0 for none",
      "The first section after `after` whose title, anchor or path is the "
      "name; 0 for none." },
    { "wiki", "wiki_set_body", 3u, 3u,
      "p, i, text",
      "its own text, past its heading",
      "A section's own text set: 1, or -1." },
    { "wiki", "wiki_set_section", 3u, 3u,
      "p, i, text",
      "all of it, heading and subsections",
      "All of a section set: 1, or -1." },
    { "wiki", "wiki_rename_section", 3u, 3u,
      "p, i, title",
      "A heading's title set: 1, or -1.",
      "A heading's title set: 1, or -1." },
    { "wiki", "wiki_insert_section", 4u, 5u,
      "p, before, level, title[, body]",
      "before a section, or after the last",
      "A section inserted before another, or added as the last subsection of "
      "one: 1 kept, or -1." },
    { "wiki", "wiki_add_section", 3u, 4u,
      "p, parent, title[, body]",
      "the last subsection of a section, a level below it; of the page for 0",
      "A section inserted before another, or added as the last subsection of "
      "one: 1 kept, or -1." },
    { "wiki", "wiki_remove_section", 2u, 2u,
      "p, i",
      "A section and its subsections removed: 1, or -1.",
      "A section and its subsections removed: 1, or -1." },
    { "wiki", "wiki_headings", 1u, 1u,
      "p",
      "How many headings a page has.",
      "How many headings a page has." },
    { "wiki", "wiki_heading", 3u, 3u,
      "p, i, field",
      "level, title, anchor, line, top",
      "A heading's field." },
    { "wiki", "wiki_links", 1u, 1u,
      "p",
      "How many links a page has.",
      "How many links a page has." },
    { "wiki", "wiki_link", 3u, 3u,
      "p, i, field",
      "form, kind, target, page, anchor, label, line, column, text, "
      "embedded, definition, template",
      "A link's field." },
    { "wiki", "wiki_find_link", 2u, 3u,
      "p, name[, after]",
      "the first after `after` to the page of that name, or of that target; "
      "0 for none",
      "The first link after `after` to the page of that name, or of that "
      "target; 0 for none." },
    { "wiki", "wiki_set_link", 3u, 4u,
      "p, i, target[, label]",
      "A link given a destination or a label, or replaced by what it shows: "
      "1 kept, or -1.",
      "A link given a destination or a label, or replaced by what it shows: "
      "1 kept, or -1." },
    { "wiki", "wiki_set_label", 3u, 3u,
      "p, i, label",
      "A link given a destination or a label, or replaced by what it shows: "
      "1 kept, or -1.",
      "A link given a destination or a label, or replaced by what it shows: "
      "1 kept, or -1." },
    { "wiki", "wiki_unlink", 2u, 2u,
      "p, i",
      "the link replaced by what it shows",
      "A link given a destination or a label, or replaced by what it shows: "
      "1 kept, or -1." },
    { "wiki", "wiki_templates", 1u, 1u,
      "p",
      "How many templates a page has.",
      "How many templates a page has." },
    { "wiki", "wiki_template", 3u, 3u,
      "p, i, field",
      "name, kind, line, column, text, args, parent",
      "A template's field." },
    { "wiki", "wiki_find_template", 2u, 3u,
      "p, name[, after]",
      "The first template after `after` of that name; 0 for none.",
      "The first template after `after` of that name; 0 for none." },
    { "wiki", "wiki_arg", 3u, 3u,
      "p, t, key",
      "the value, a named one trimmed",
      "The value, a named one trimmed." },
    { "wiki", "wiki_has_arg", 3u, 3u,
      "p, t, key",
      "Whether a template has an argument of a key.",
      "Whether a template has an argument of a key." },
    { "wiki", "wiki_arg_key", 3u, 3u,
      "p, t, n",
      "A template's n-th argument's key.",
      "A template's n-th argument's key." },
    { "wiki", "wiki_set_arg", 4u, 4u,
      "p, t, key, value",
      "A template's argument set: 1, or -1.",
      "A template's argument set: 1, or -1." },
    { "wiki", "wiki_remove_arg", 3u, 3u,
      "p, t, key",
      "",
      "" },
    { "wiki", "wiki_regions", 1u, 1u,
      "p",
      "How many regions a page has.",
      "How many regions a page has." },
    { "wiki", "wiki_region", 3u, 3u,
      "p, i, field",
      "name, line, text",
      "A region's field." },
    { "wiki", "wiki_find_region", 2u, 2u,
      "p, name",
      "The region of a name; 0 for none.",
      "The region of a name; 0 for none." },
    { "wiki", "wiki_set_region", 3u, 3u,
      "p, name, text",
      "A region's text set, a region added, or a region removed: 1 kept, or "
      "-1.",
      "A region's text set, a region added, or a region removed: 1 kept, or "
      "-1." },
    { "wiki", "wiki_add_region", 3u, 4u,
      "p, name, text[, section]",
      "at a section's own text's end, or the page's",
      "A region's text set, a region added, or a region removed: 1 kept, or "
      "-1." },
    { "wiki", "wiki_remove_region", 2u, 3u,
      "p, name[, keep]",
      "A region's text set, a region added, or a region removed: 1 kept, or "
      "-1.",
      "A region's text set, a region added, or a region removed: 1 kept, or "
      "-1." },
    { "wiki", "wiki_heading_text", 3u, 3u,
      "d, level, title",
      "A heading's line.",
      "A heading's line." },
    { "wiki", "wiki_link_text", 2u, 4u,
      "d, page[, label[, anchor]]",
      "A link to a page.",
      "A link to a page." },
    { "wiki", "wiki_url_text", 2u, 3u,
      "d, url[, label]",
      "A link to a URL.",
      "A link to a URL." },
    { "wiki", "wiki_image_text", 2u, 3u,
      "d, source[, text]",
      "An image.",
      "An image." },
    { "wiki", "wiki_code_text", 2u, 3u,
      "d, code[, language]",
      "A block of code.",
      "A block of code." },
    { "wiki", "wiki_inline_code", 2u, 2u,
      "d, code",
      "Code within a line.",
      "Code within a line." },
    { "wiki", "wiki_item_text", 2u, 4u,
      "d, text[, depth[, ordered]]",
      "A list's item.",
      "A list's item." },
    { "wiki", "wiki_table_text", 2u, 2u,
      "d, rows",
      "rows a line each, cells apart by tabs",
      "A table, its rows a line each, cells apart by tabs." },
    { "wiki", "wiki_escape", 2u, 2u,
      "d, text",
      "Text, to be read as itself.",
      "Text, to be read as itself." },
    { "wiki", "wiki_comment_text", 2u, 2u,
      "d, text",
      "A comment.",
      "A comment." },
    { "wiki", "wiki_region_text", 3u, 3u,
      "d, name, text",
      "A region, its markers about the text.",
      "A region, its markers about the text." },
    { "wiki", "wiki_toc", 1u, 3u,
      "p[, least[, most]]",
      "a list of links to its headings",
      "A list of links to its headings." },
    { "wiki", "wiki_page_name", 1u, 2u,
      "path[, d]",
      "A page's name, from its file's.",
      "A page's name, from its file's." },
    { "wiki", "wiki_page_file", 1u, 2u,
      "name[, d]",
      "A page's file's name, from its name.",
      "A page's file's name, from its name." },
    { "wiki", "wiki_same_page", 2u, 3u,
      "name, name[, d]",
      "Whether two names name one page.",
      "Whether two names name one page." },
    { "wiki", "wiki_page_key", 1u, 2u,
      "name[, d]",
      "the name as names compare, alike for two that name one page",
      "The name as names compare, alike for two that name one page." },
    { "wiki", "wiki_anchor", 2u, 2u,
      "d, title",
      "A title's anchor.",
      "A title's anchor." },
    { "wiki", "wiki_anchors", 2u, 2u,
      "d, titles",
      "the anchors of headings of these titles, a line each, on a page in "
      "this order",
      "The anchors of headings of these titles, a line each, on a page in "
      "this order." },
    { "wiki", "wiki_dialect_of", 1u, 1u,
      "path",
      "markdown, mediawiki, or other",
      "Markdown, mediawiki, or other." },
    { "wiki", "wiki_pages", 1u, 2u,
      "directory[, deep]",
      "the pages a directory holds, sorted, one to a line; deep walks within "
      "it",
      "The pages a directory holds, sorted, one to a line." },
    { "wiki", "wiki_files", 2u, 3u,
      "directory, patterns[, deep]",
      "the files whose names a pattern - `*`, `?`, [...] - among the "
      "space-separated matches",
      "The files whose names a pattern matches." },
    { "wiki", "wiki_exists", 1u, 1u,
      "path",
      "1 for a file, 2 for a directory",
      "1 for a file, 2 for a directory, 0 for neither." },
    { "wiki", "wiki_move", 2u, 2u,
      "path, to",
      "a file renamed; never over another",
      "A file renamed, never over another: 1, or -1." }
};

#endif  // DJINTERP_TOOLS_DAWK_DEXPLAIN_HOSTS_H
