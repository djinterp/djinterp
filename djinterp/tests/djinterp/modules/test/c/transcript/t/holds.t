A transcript every line of which holds: each kind of output line, a
command that goes on, statuses, standard error, and what the commands
start with. Lines like this one are prose, kept as they are.

  $ echo hello
  hello
  $ printf 'no newline'
  no newline (no-eol)
  $ printf 'tab\there\n'
  tab\there (esc)
  $ echo "pid $$"
  pid [0-9]+ (re)
  $ echo 'a*b?c'
  a\*b\?c (glob)
  $ echo "one two three"
  one * three (glob)
  $ false
  [1]
  $ (exit 7)
  [7]
  $ echo to stderr 1>&2
  to stderr
  $ cat <<EOF
  > first
  >
  > last
  > EOF
  first
   (esc)
  last

A variable set in one command holds in the next, as the shell is one.

  $ name=kept
  $ echo "$name"
  kept
  $ echo "$TESTFILE"
  holds.t
  $ test -f "$TESTDIR/$TESTFILE" && echo found
  found
  $ ls -A
  $ echo "$LC_ALL $LANG $TZ $COLUMNS"
  C C GMT 80
  $ printf '$ not a command\n'
  \x24 not a command (esc)
  $ echo 'x (re)'
  x \x28re) (esc)
