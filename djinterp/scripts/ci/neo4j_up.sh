#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                      neo4j_up.sh
#
# Starts the server Neo4j's suite is run against (c_neo4j_tests, and
# scripts/ci/check_db_neo4j.sh), in Docker, from the official `neo4j` image of
# the tag given, speaking Bolt on 127.0.0.1:7687, with a password of the
# suite's own. It waits until the server signs the user in, and prints the
# three settings the suite reads, one NAME=value a line.
#   The settings are all it writes to its standard output, which a workflow
# appends to $GITHUB_ENV, where any other line is refused: Docker's and the
# shell's own output goes to the standard error.
#
#   usage:   scripts/ci/neo4j_up.sh <tag>            (e.g. 5.26, 2026.11)
#   exit:    0 once the server answers; 1 when it does not within three
#            minutes, its log printed
#
# path:      /scripts/ci/neo4j_up.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.27
#*******************************************************************************
set -u

# the settings on 3, the script's standard output; all else on 2
exec 3>&1 1>&2

tag="${1:?usage: scripts/ci/neo4j_up.sh <tag>}"
name=djinterp_neo4j
password=djinterp-test

# answers
#   true when the server signs the user in and runs a statement.
answers() {
    docker exec "$name" cypher-shell -u neo4j -p "$password" "RETURN 1" \
        > /dev/null 2>&1
}

docker run -d --name "$name" -p 7687:7687 -e "NEO4J_AUTH=neo4j/$password" \
    "neo4j:$tag" > /dev/null || exit 1

# a server's first start sets the password and makes its databases
for _ in $(seq 60); do
    if answers; then
        echo "DJINTERP_TEST_NEO4J_URI=bolt://127.0.0.1:7687" >&3
        echo "DJINTERP_TEST_NEO4J_USER=neo4j" >&3
        echo "DJINTERP_TEST_NEO4J_PASSWORD=$password" >&3
        exit 0
    fi
    sleep 3
done

docker logs "$name" 2>&1 | tail -n 30
exit 1
