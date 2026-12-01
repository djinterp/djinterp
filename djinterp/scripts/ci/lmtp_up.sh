#!/usr/bin/env bash
#*******************************************************************************
# djinterp [ci]                                                      lmtp_up.sh
#
# Starts the LMTP server LMTP's live tests are run against: Dovecot, from the
# distribution's own packages (dovecot-lmtpd; 2.3.21 on Ubuntu 24.04), as the
# user who runs the script, LMTP on a unix-domain socket and on TCP,
# 127.0.0.1:2424, and prints the settings c_net_lmtp_live_tests and
# cpp_net_lmtp_live_tests read, one NAME=value a line, for $GITHUB_ENV. Three
# mailboxes: alice@localhost takes mail; bob@localhost is over a 10-byte
# quota, so the server refuses him after the data, alone; nobody@localhost
# does not exist, so the server refuses him at RCPT. Everything Dovecot
# keeps, its configuration, socket, log and mail, is under the directory
# given, which it creates.
#   The six settings are all it writes to its standard output, which a
# workflow appends to $GITHUB_ENV, where any other line is refused: apt's,
# Dovecot's and the shell's own output goes to the standard error.
#   Dovecot is installed with sudo when it is missing; it is never run as
# root. The packages' own service is left as it is: this instance has its
# own base_dir, and listens on no port of the service's.
#
#   usage:   scripts/ci/lmtp_up.sh [<directory>]   (default: a new one under
#            $RUNNER_TEMP, or under /tmp)
#   exit:    0 once LMTP answers on the socket and on TCP; 1 when it does not
#            within thirty seconds, its log printed
#
# path:      /scripts/ci/lmtp_up.sh
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.27
#                                                            revised: 2026.11.30
#*******************************************************************************
set -u

# the standard output, kept for the settings alone; all else to the error
exec 3>&1 1>&2

port=2424
dir="${1:-$(mktemp -d "${RUNNER_TEMP:-/tmp}/djinterp-lmtp.XXXXXX")}"

# Dovecot's LMTP server, from the packages, when it is not installed
if ! command -v dovecot > /dev/null ||
   [ ! -x /usr/lib/dovecot/lmtp ]; then
    sudo apt-get install -y --no-install-recommends \
         dovecot-core dovecot-lmtpd > /dev/null || exit 1
fi

mkdir -p "$dir/run" "$dir/mail" || exit 1
dir="$(cd "$dir" && pwd)"
user="$(id -un)"
group="$(id -gn)"
uid="$(id -u)"
gid="$(id -g)"

# the mailboxes: a password each LMTP never asks for, and bob's quota
cat > "$dir/passwd" <<EOF
alice:{PLAIN}unused:$uid:$gid::$dir/mail/alice::
bob:{PLAIN}unused:$uid:$gid::$dir/mail/bob::userdb_quota_rule=*:storage=10B
EOF

# LMTP alone, as this user, on the socket and on TCP; an address's local
# part names its mailbox
cat > "$dir/dovecot.conf" <<EOF
protocols = lmtp
listen = 127.0.0.1
base_dir = $dir/run
state_dir = $dir/run/state
log_path = $dir/dovecot.log
info_log_path = $dir/dovecot.log
ssl = no
default_internal_user = $user
default_internal_group = $group
default_login_user = $user
first_valid_uid = $uid
last_valid_uid = $uid
first_valid_gid = $gid
last_valid_gid = $gid
auth_username_format = %Ln
mail_location = maildir:~/Maildir
mail_plugins = \$mail_plugins quota
passdb {
  driver = passwd-file
  args = $dir/passwd
}
userdb {
  driver = passwd-file
  args = $dir/passwd
}
service lmtp {
  unix_listener $dir/lmtp {
    mode = 0666
  }
  inet_listener lmtp {
    address = 127.0.0.1
    port = $port
  }
}
service anvil {
  chroot =
}
service stats {
  chroot =
}
lmtp_save_to_detail_mailbox = no
protocol lmtp {
  mail_plugins = \$mail_plugins quota
}
plugin {
  quota = maildir:User quota
}
EOF

# answers <how>
#   true once LMTP greets on the socket or on TCP.
answers() {
    if [ "$1" = socket ]; then
        python3 - "$dir/lmtp" <<'EOF'
import socket, sys
s = socket.socket(socket.AF_UNIX)
s.settimeout(2)
s.connect(sys.argv[1])
sys.exit(0 if s.recv(64).startswith(b'220') else 1)
EOF
    else
        python3 - "$port" <<'EOF'
import socket, sys
s = socket.create_connection(('127.0.0.1', int(sys.argv[1])), 2)
sys.exit(0 if s.recv(64).startswith(b'220') else 1)
EOF
    fi
}

dovecot -c "$dir/dovecot.conf" || { cat "$dir/dovecot.log" >&2; exit 1; }

# both transports, within thirty seconds
for _ in $(seq 60); do
    if answers socket 2> /dev/null && answers tcp 2> /dev/null; then
        echo "DJINTERP_TEST_LMTP_SOCKET=$dir/lmtp" >&3
        echo "DJINTERP_TEST_LMTP_HOST=127.0.0.1" >&3
        echo "DJINTERP_TEST_LMTP_PORT=$port" >&3
        echo "DJINTERP_TEST_LMTP_ACCEPTS=alice@localhost" >&3
        echo "DJINTERP_TEST_LMTP_REFUSES=nobody@localhost" >&3
        echo "DJINTERP_TEST_LMTP_FULL=bob@localhost" >&3
        exit 0
    fi
    sleep 0.5
done

echo "lmtp_up.sh: Dovecot's LMTP did not answer within thirty seconds" >&2
cat "$dir/dovecot.log" >&2
exit 1
