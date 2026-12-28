#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                     push_base.sh
#
# The commit that a run of ci.yml is measured from, printed alone: what the
# push or the pull request started at, so that the ladder, the style check and
# their kin read what it changed and nothing else.
#   For a pull request it is the tip of the branch it goes to. For a push it is
# the commit the branch had before, or HEAD's parent where the branch is new. A
# forced push leaves that commit out of the clone and off HEAD's history: it is
# fetched by its id, and the base is HEAD's own commit with the same tree (the
# same history signed again), or else where the two part.
#
#   usage:   scripts/ci/push_base.sh
#   env:     EVENT         the event's name: pull_request, or a push's
#            PR_BASE       a pull request's base, github.event's
#                          pull_request.base.sha
#            BEFORE        a push's, github.event.before
#   exit:    0 with the commit printed; 1 when git cannot give one
#
# path:      /scripts/ci/push_base.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
#                                                            revised: 2026.12.27
#*******************************************************************************
set -euo pipefail

event="${EVENT:-}"
before="${BEFORE:-}"
nothing=0000000000000000000000000000000000000000

# has <commit>
#   true when the clone has the commit.
has() {
    git cat-file -e "$1^{commit}" 2> /dev/null
}

# a pull request: the branch it goes to
if [ "$event" = pull_request ]; then
    echo "${PR_BASE:?a pull request without its base}"
    exit 0
fi

# a branch pushed for the first time: its last commit
if [ -z "$before" ] || [ "$before" = "$nothing" ]; then
    git rev-parse HEAD~1
    exit 0
fi

# a forced push's old tip may be out of the clone
has "$before" || git fetch --no-tags --quiet origin "$before" || true
if ! has "$before"; then
    git rev-parse HEAD~1
    exit 0
fi

# as pushed before, and not rewritten since
if git merge-base --is-ancestor "$before" HEAD; then
    echo "$before"
    exit 0
fi

# rewritten: the commit here with the old tip's tree, or where the two part
tree="$(git rev-parse "$before^{tree}")"
same="$(git log --first-parent --format='%H %T' HEAD |
        awk -v t="$tree" '!f && $2 == t { print $1; f = 1 }')"
if [ -n "$same" ]; then
    echo "$same"
else
    git merge-base "$before" HEAD || git rev-parse HEAD~1
fi
