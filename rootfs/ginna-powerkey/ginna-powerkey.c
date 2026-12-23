// SPDX-License-Identifier: GPL-2.0-only
/*
 * ginna-powerkey: a short press of the power key turns the screen off/on.
 *
 * Until the shell's compositor owns the power key, this blanks the console through the
 * fbdev emulation of the MSM DRM driver: FB_BLANK_POWERDOWN switches the CRTC off, so the
 * panel is really powered down (and the touch driver, a panel follower, stops with it).
 * Long presses are left to logind (HandlePowerKeyLongPress=poweroff); logind ignores
 * short presses (HandlePowerKey=ignore, see ginna-powerkey.conf).
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define KEY_NAME	"pm8941_pwrkey"
#define FB_BLANK	"/sys/class/graphics/fb0/blank"
#define SHORT_PRESS_US	1000000LL

static int open_key(void)
{
	char path[300], name[64];
	struct dirent *de;
	DIR *d;
	int fd = -1;

	d = opendir("/sys/class/input");
	if (!d)
		return -1;
	while ((de = readdir(d))) {
		FILE *f;

		if (strncmp(de->d_name, "event", 5))
			continue;
		snprintf(path, sizeof(path), "/sys/class/input/%s/device/name", de->d_name);
		f = fopen(path, "r");
		if (!f)
			continue;
		if (!fgets(name, sizeof(name), f))
			name[0] = 0;
		fclose(f);
		name[strcspn(name, "\n")] = 0;
		if (strcmp(name, KEY_NAME))
			continue;
		snprintf(path, sizeof(path), "/dev/input/%s", de->d_name);
		fd = open(path, O_RDONLY | O_CLOEXEC);
		break;
	}
	closedir(d);
	return fd;
}

static int set_blank(int off)
{
	int fd = open(FB_BLANK, O_WRONLY | O_CLOEXEC);
	const char *v = off ? "4\n" : "0\n";	/* FB_BLANK_POWERDOWN / FB_BLANK_UNBLANK */
	int ret;

	if (fd < 0)
		return -1;
	ret = write(fd, v, strlen(v)) < 0 ? -1 : 0;
	close(fd);
	return ret;
}

static long long ev_us(const struct input_event *ev)
{
	return (long long)ev->input_event_sec * 1000000LL + ev->input_event_usec;
}

int main(void)
{
	struct input_event ev;
	long long down = -1;
	int fd, off = 0;

	while ((fd = open_key()) < 0) {
		fprintf(stderr, "waiting for %s\n", KEY_NAME);
		sleep(1);
	}

	for (;;) {
		ssize_t n = read(fd, &ev, sizeof(ev));

		if (n < 0 && errno == EINTR)
			continue;
		if (n != sizeof(ev)) {
			perror("read");
			return 1;
		}
		if (ev.type != EV_KEY || ev.code != KEY_POWER)
			continue;
		if (ev.value == 1) {
			down = ev_us(&ev);
		} else if (ev.value == 0 && down >= 0) {
			if (ev_us(&ev) - down < SHORT_PRESS_US) {
				off = !off;
				if (set_blank(off))
					perror(FB_BLANK);
			}
			down = -1;
		}
	}
}
