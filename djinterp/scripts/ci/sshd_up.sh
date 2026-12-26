#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                      sshd_up.sh
#
# Starts the SSH server the live tests of net's SSH client and SFTP client are
# run against: OpenSSH's sshd, from the distribution's own package
# (openssh-server; 9.6 on Ubuntu 24.04), as the user who runs the script, on
# 127.0.0.1:2222, and prints the settings c_net_ssh_live_tests and
# c_net_sftp_tests read, one NAME=value a line, for $GITHUB_ENV. The account is
# the user's own. It takes two keys made for the run, one of them under a
# passphrase, and no password; SFTP is sshd's own subsystem. Everything the
# server keeps, its configuration, keys and log and SFTP's scratch directory,
# is under the directory given, which it creates.
#   The settings are all it writes to its standard output, which a workflow
# appends to $GITHUB_ENV, where any other line is refused: apt's, sshd's and
# the shell's own output goes to the standard error.
#   sshd is installed with sudo when it is missing; it is never run as root.
# The package's own service is left as it is: this instance has its own
# configuration, and its port is not the service's.
#
#   usage:   scripts/ci/sshd_up.sh [<directory>]   (default: a new one under
#            $RUNNER_TEMP, or under /tmp)
#   exit:    0 once sshd greets; 1 when it does not within thirty seconds, its
#            log printed
#
# path:      /scripts/ci/sshd_up.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.24
#*******************************************************************************
set -u

# the standard output, kept for the settings alone; all else to the error
exec 3>&1 1>&2

port=2222
passphrase='a pass phrase'
dir="${1:-$(mktemp -d "${RUNNER_TEMP:-/tmp}/djinterp-sshd.XXXXXX")}"

# OpenSSH's server, from the package, when it is not installed; sbin is not on
# every user's path
PATH="$PATH:/usr/sbin:/sbin"
if ! command -v sshd > /dev/null || ! command -v ssh-keygen > /dev/null; then
    sudo apt-get install -y --no-install-recommends \
         openssh-server openssh-client > /dev/null || exit 1
fi
sshd="$(command -v sshd)" || exit 1

# the server's key, and the account's two, for their owner alone
umask 077
mkdir -p "$dir/scratch" || exit 1
dir="$(cd "$dir" && pwd)"
rm -f "$dir/host" "$dir/user" "$dir/locked" "$dir/known_hosts"
ssh-keygen -q -t ed25519 -N '' -C host -f "$dir/host" || exit 1
ssh-keygen -q -t ed25519 -N '' -C user -f "$dir/user" || exit 1
ssh-keygen -q -t rsa -b 3072 -N "$passphrase" -C locked -f "$dir/locked" ||
    exit 1
cat "$dir/user.pub" "$dir/locked.pub" > "$dir/authorized_keys"

# this user's keys alone; the directory may be one others can write to
cat > "$dir/sshd_config" <<EOF
Port $port
ListenAddress 127.0.0.1
HostKey $dir/host
PidFile $dir/sshd.pid
AuthorizedKeysFile $dir/authorized_keys
AuthenticationMethods publickey
PasswordAuthentication no
KbdInteractiveAuthentication no
StrictModes no
UsePAM no
Subsystem sftp internal-sftp
EOF

# from 9.8 on, sshd makes an address wait that often leaves without a login,
# as the host keys' tests do
if "$sshd" -t -f "$dir/sshd_config" -o PerSourcePenalties=no 2> /dev/null; then
    echo "PerSourcePenalties no" >> "$dir/sshd_config"
fi

# greets
#   true once sshd's greeting comes.
greets() {
    python3 - "$port" <<'EOF'
import socket, sys
s = socket.create_connection(('127.0.0.1', int(sys.argv[1])), 2)
sys.exit(0 if s.recv(64).startswith(b'SSH-2.0-') else 1)
EOF
}

"$sshd" -f "$dir/sshd_config" -E "$dir/sshd.log" ||
    { cat "$dir/sshd.log" >&2; exit 1; }

# the greeting, within thirty seconds
for _ in $(seq 60); do
    if greets 2> /dev/null; then
        echo "DJINTERP_TEST_SSH_HOST=127.0.0.1" >&3
        echo "DJINTERP_TEST_SSH_PORT=$port" >&3
        echo "DJINTERP_TEST_SSH_USER=$(id -un)" >&3
        echo "DJINTERP_TEST_SSH_KEY=$dir/user" >&3
        echo "DJINTERP_TEST_SSH_LOCKED_KEY=$dir/locked" >&3
        echo "DJINTERP_TEST_SSH_PASSPHRASE=$passphrase" >&3
        echo "SFTP_TEST_PORT=$port" >&3
        echo "SFTP_TEST_USER=$(id -un)" >&3
        echo "SFTP_TEST_KEY=$dir/user" >&3
        echo "SFTP_TEST_DIR=$dir/scratch" >&3
        echo "SFTP_TEST_KNOWN_HOSTS=$dir/known_hosts" >&3
        exit 0
    fi
    sleep 0.5
done

echo "sshd_up.sh: sshd did not greet within thirty seconds" >&2
cat "$dir/sshd.log" >&2
exit 1
