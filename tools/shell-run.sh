#!/bin/sh
# tools/shell-run.sh [MINUTES]: (re)start the apollo-shell built by tools/shell-deploy.sh by hand on
# the phone, as alarm, with the QML from the uploaded sources; it quits after MINUTES (default 30).
# Waits for a running instance to exit first: a second one cannot become DRM master and stays
# invisible ("Could not set DRM mode ... Permission denied").
set -e
PHONE="${PHONE:-alarm@172.16.42.1}"
MIN="${1:-30}"
ssh "$PHONE" "pkill -x apollo-shell
	for i in \$(seq 40); do pgrep -x apollo-shell >/dev/null || break; sleep 0.25; done
	if pgrep -x apollo-shell >/dev/null; then echo 'old apollo-shell did not exit' >&2; exit 1; fi
	cd ~ && . /etc/locale.conf && export LANG && (APOLLO_SHELL_QML=\$HOME/apollo-shell-src/qml setsid timeout $((MIN * 60)) \
		./apollo-shell-build/apollo-shell >/dev/null 2>&1 &)
	sleep 5
	pgrep -a apollo-shell
	journalctl --no-pager --since -6s _COMM=apollo-shell | grep -iE 'permission|could not set|qml|error' || true"
