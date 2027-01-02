#!/usr/bin/env python3
# =============================================================================
# djinterp [test]  -  scripts/dtest/dtest_watch.py
#
#   Watches a test program from outside it, on every system: runs it, waits
# until what it watches changes, and runs it again, last time's failures
# first. It is the program's own --watch (modules/test/c/test_suite.h, 3.17)
# kept by a process apart, for Windows, where a running program's file
# cannot be written, so a program cannot wait in its own place for a build
# to write it again; it serves as well on any other system.
#   What it watches: the program's own file, or the files and directories
# given (--watch=PATHS, separated by commas), each directory with what is
# under it, at most 32 deep and 100,000 files, but for names that begin with
# a dot; a link beneath a watched directory is not followed. The files the
# runs write themselves (the report, the streams and the state file, as the
# program's arguments name them) are passed over. A change counts once what
# changed has stood still for one look (--interval=MS, 500 by default); a
# change made while the program runs counts. A command (--run=CMD, the
# build, say) runs after a change and before the program; one that fails
# says so and waits for the next change.
#   The program is run with its arguments, then --state=PATH unless they
# name a state file (the watcher's own in the temporary directory,
# dtest-watch-PID.state, which outlasts it), --failed-first unless they say
# --failed-first or --no-failed-first, and --no-watch, so that it never
# watches itself as well. Ctrl-C ends the watch.
#
#   usage:   python3 scripts/dtest/dtest_watch.py [options] PROGRAM [ARG ...]
#   options: --watch=PATHS   what to watch, separated by commas (default:
#                            the program's own file)
#            --run=CMD       a command run after a change, before the
#                            program, by the system's shell
#            --interval=MS   how often to look, 10 to 60000 milliseconds
#                            (default 500)
#            --runs=N        stop after the program's Nth run (default 0:
#                            never)
#            PROGRAM is the first argument that is no option, or the one
#            after an argument of two hyphens alone
#   exit:    the last run's exit code when --runs stops the watch; 130 when
#            Ctrl-C does; 2 for a bad argument, or a program that cannot be
#            found or run.
#
#
# requires:  Python 3.8 <--> 3.14
# path:      /scripts/dtest/dtest_watch.py
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
#                                                            revised: 2026.12.25
# =============================================================================

import os
import shutil
import stat
import subprocess
import sys
import tempfile
import time

# the most files a look counts, and how deep beneath a directory it goes
FILES_MOST = 100000
DEPTH_MOST = 32

# the flags whose values name a file the runs write themselves
OWN_FLAGS = ('--output=', '--report-junit=', '--report-tap=',
             '--report-json=', '--state=')

# an output or stream value that names no file
NOT_FILES = ('', '-', 'none', 'stdout', 'stderr')


def say(text):
    """Says a line of the watch's own, on the console, at once."""
    print('watch:   ' + text, flush=True)


def usage(problem):
    """Says what was wrong, and how the script is used; gives the exit code
    for a bad argument."""
    sys.stderr.write('dtest_watch: %s\n'
                     'usage: python3 scripts/dtest/dtest_watch.py '
                     '[--watch=PATHS] [--run=CMD] [--interval=MS] '
                     '[--runs=N] PROGRAM [ARG ...]\n' % problem)

    return 2


def number(text, low, high):
    """A whole number from low to high, or None."""
    if (not text.isdigit()) or (not low <= int(text) <= high):
        return None

    return int(text)


def find_program(name):
    """The program's own file, made absolute: a path as given, or a name
    found along PATH, with the system's endings for a program (.exe and
    the others on Windows); None when there is none that can be run."""
    found = shutil.which(name)

    return os.path.abspath(found) if found else None


def can_run(program):
    """Whether the program's file is there, and can be run."""
    return os.path.isfile(program) and os.access(program, os.X_OK)


def run(argv):
    """Runs the program once; gives its exit code, or None, said, when it
    could not be run."""
    try:
        return subprocess.call(argv)
    except OSError as problem:
        say('could not run %s: %s; waiting for the next change'
            % (argv[0], problem.strerror or problem))

        return None


def command(cmd):
    """Runs the command after a change; whether it succeeded, said when it
    did not."""
    say('a change: running %s' % cmd)
    status = subprocess.call(cmd, shell=True)

    if status != 0:
        say('%s did not succeed (%s %d): waiting for the next change'
            % (cmd, 'signal' if status < 0 else 'exit', abs(status)))

    return status == 0


def own_files(args):
    """The files the program's runs write themselves, as its arguments name
    them, made absolute; a state file with its first file beside it."""
    own = []

    for arg in args:
        for flag in OWN_FLAGS:
            if arg.startswith(flag) and (arg[len(flag):] not in NOT_FILES):
                path = os.path.abspath(arg[len(flag):])
                own.append(path)

                # the state is written beside itself first, then renamed
                if flag == '--state=':
                    own.append(path + '.tmp')

    return own


def program_args(args):
    """The program's arguments for each run: its own, then a state file
    when they name none, failures first unless they say, and --no-watch."""
    added = list(args)

    if not any(a.startswith('--state=') for a in args):
        added.append('--state=' + os.path.join(
            tempfile.gettempdir(), 'dtest-watch-%d.state' % os.getpid()))

    if ('--failed-first' not in args) and ('--no-failed-first' not in args):
        added.append('--failed-first')

    added.append('--no-watch')

    return added


class Look:
    """One look at what a watch watches: each file's path and what the
    system says of it; a directory by its path alone, since what is in it
    is counted itself, and its own times change as the run's files come and
    go."""

    def __init__(self, paths, own):
        self.files = {}
        self.full = False
        self._own = set()

        # the run's own files, as they are now
        for path in own:
            try:
                st = os.stat(path)
                self._own.add((st.st_dev, st.st_ino))
            except OSError:
                pass

        for path in paths:
            self._walk(path, 0, True)

    def _count(self, path, st):
        if st is None:
            self.files[path] = None
        elif stat.S_ISDIR(st.st_mode):
            self.files[path] = 'directory'
        else:
            self.files[path] = (st.st_size, st.st_mtime_ns, st.st_ctime_ns,
                                st.st_mode, st.st_ino, st.st_dev)

    def _walk(self, path, depth, follow):
        try:
            st = os.stat(path, follow_symlinks=follow)
        except OSError:
            self._count(path, None)

            return

        # the run's own, which it writes as it runs
        if (st.st_ino != 0) and ((st.st_dev, st.st_ino) in self._own):
            return

        self._count(path, st)

        if (not stat.S_ISDIR(st.st_mode)) or (depth >= DEPTH_MOST):
            return

        try:
            names = sorted(os.listdir(path))
        except OSError:
            return

        for name in names:
            if len(self.files) >= FILES_MOST:
                self.full = True

                return

            if not name.startswith('.'):
                self._walk(os.path.join(path, name), depth + 1, False)

    def __eq__(self, other):
        return self.files == other.files


def wait_for_change(seen, paths, own, interval, said):
    """Waits until a look differs from what was seen, then until what
    changed stands still for one look; gives that look."""
    told = False

    while True:
        now = Look(paths, own)

        if now != seen:
            break

        # said once, as the watch begins to wait
        if not told:
            print(flush=True)
            say('waiting for a change to %s (Ctrl-C ends the watch)' % said)
            told = True

        time.sleep(interval)

    # then until it stands still
    while True:
        time.sleep(interval)
        after = Look(paths, own)

        if after == now:
            return now

        now = after


def watch(options, program, args):
    """Runs the program, and again after each change, until --runs or
    Ctrl-C ends it; gives the last run's exit code."""
    paths = options['paths'] or [program]
    own = own_files(args)
    interval = options['interval'] / 1000.0
    said = ', '.join(options['paths']) if options['paths'] else program
    argv = [program] + program_args(args)
    runs = 0
    full = False

    while True:
        seen = Look(paths, own)

        # said once: the files past the most a look counts
        if seen.full and not full:
            say('more than %d files: those past them are not watched'
                % FILES_MOST)
            full = True

        code = run(argv)

        # a run that could not start is not counted
        if code is not None:
            runs += 1

            if options['runs'] and (runs >= options['runs']):
                return code

        while True:
            seen = wait_for_change(seen, paths, own, interval, said)

            # the command first; one that fails waits for the next change
            if options['run'] and (not command(options['run'])):
                seen = Look(paths, own)

                continue

            # a program a build left unfinished, or took away
            if not can_run(program):
                say('%s cannot be run: waiting for the next change'
                    % program)
                seen = Look(paths, own)

                continue

            say('a change: the run starts again')
            print(flush=True)

            break


def main(argv):
    options = {'paths': [], 'run': '', 'interval': 500, 'runs': 0}
    i = 0

    # the options, until the program
    while (i < len(argv)) and argv[i].startswith('--'):
        arg = argv[i]
        i += 1

        if arg == '--':
            break
        elif arg.startswith('--watch='):
            options['paths'] = [os.path.abspath(p.strip())
                                for p in arg[len('--watch='):].split(',')
                                if p.strip()]

            if not options['paths']:
                return usage('--watch= names no path')
        elif arg.startswith('--run='):
            options['run'] = arg[len('--run='):]
        elif arg.startswith('--interval='):
            ms = number(arg[len('--interval='):], 10, 60000)

            if ms is None:
                return usage('--interval takes 10 to 60000 milliseconds')

            options['interval'] = ms
        elif arg.startswith('--runs='):
            runs = number(arg[len('--runs='):], 0, 1000000)

            if runs is None:
                return usage('--runs takes a whole number')

            options['runs'] = runs
        else:
            return usage('unknown option ' + arg)

    if i >= len(argv):
        return usage('no program to run')

    program = find_program(argv[i])

    if program is None:
        return usage('no program %s that can be run' % argv[i])

    try:
        return watch(options, program, argv[i + 1:])
    except KeyboardInterrupt:
        return 130


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
