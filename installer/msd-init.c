/*
 * /init for the ginna installer initramfs (out/boot-msd.img, booted with `fastboot boot`).
 * Exports only the userdata (LUN 0) and super (LUN 1) partitions to the PC as USB mass storage
 * through a configfs gadget, so the PC can write the root filesystem image. Firmware, persist and
 * EFS partitions are never exported. Each partition's PARTNAME is checked before it is exported. Freestanding (no libc), raw aarch64 syscalls.
 * Status goes to the screen (/dev/tty0) and the kernel log.
 */
typedef unsigned long size_t;

static long sc(long n, long a, long b, long c, long d, long e)
{
	register long x8 __asm__("x8") = n;
	register long x0 __asm__("x0") = a;
	register long x1 __asm__("x1") = b;
	register long x2 __asm__("x2") = c;
	register long x3 __asm__("x3") = d;
	register long x4 __asm__("x4") = e;
	__asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory");
	return x0;
}
enum { SYS_getdents64 = 61, SYS_mkdirat = 34, SYS_symlinkat = 36, SYS_mount = 40, SYS_openat = 56,
       SYS_close = 57, SYS_read = 63, SYS_write = 64, SYS_fstatat = 79, SYS_sync = 81,
       SYS_nanosleep = 101, SYS_reboot = 142 };
#define AT_FDCWD -100
#define O_RDONLY 0
#define O_WRONLY 1
#define O_DIRECTORY 040000

static int tty = -1, kmsg = -1;
static size_t slen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
static void say(const char *s)
{
	if (tty >= 0) sc(SYS_write, tty, (long)s, slen(s), 0, 0);
	if (kmsg >= 0) sc(SYS_write, kmsg, (long)s, slen(s), 0, 0);
}
static int exists(const char *p) { char st[256]; return sc(SYS_fstatat, AT_FDCWD, (long)p, (long)st, 0, 0) == 0; }
static void nap_ms(long ms) { long ts[2] = { ms / 1000, (ms % 1000) * 1000000 }; sc(SYS_nanosleep, (long)ts, 0, 0, 0, 0); }
static void mkdir(const char *p) { sc(SYS_mkdirat, AT_FDCWD, (long)p, 0755, 0, 0); }
static int put(const char *path, const char *val)
{
	long fd = sc(SYS_openat, AT_FDCWD, (long)path, O_WRONLY, 0, 0), r;
	if (fd < 0) { say("  open failed: "); say(path); say("\n"); return -1; }
	r = sc(SYS_write, fd, (long)val, slen(val), 0, 0);
	sc(SYS_close, fd, 0, 0, 0, 0);
	if (r < 0) { say("  write failed: "); say(path); say("\n"); return -1; }
	return 0;
}

/* first entry of /sys/class/udc (the DWC3 controller), e.g. "7000000.usb" */
static int first_udc(char *out, size_t max)
{
	char buf[1024];
	long fd = sc(SYS_openat, AT_FDCWD, (long)"/sys/class/udc", O_RDONLY | O_DIRECTORY, 0, 0), n, off;
	if (fd < 0) return -1;
	n = sc(SYS_getdents64, fd, (long)buf, sizeof(buf), 0, 0);
	sc(SYS_close, fd, 0, 0, 0, 0);
	for (off = 0; off < n;) {
		unsigned short reclen = *(unsigned short *)(buf + off + 16);
		const char *name = buf + off + 19;
		if (name[0] != '.') {
			size_t i;
			for (i = 0; name[i] && i + 1 < max; i++) out[i] = name[i];
			out[i] = 0;
			return 0;
		}
		off += reclen;
	}
	return -1;
}

/* does /sys/block/mmcblk0/mmcblk0p<N>/uevent say PARTNAME=<name>? */
static int partname_is(const char *uevent, const char *name)
{
	char buf[512];
	long fd = sc(SYS_openat, AT_FDCWD, (long)uevent, O_RDONLY, 0, 0), n, i;
	size_t k, nl = slen(name);
	if (fd < 0) return 0;
	n = sc(SYS_read, fd, (long)buf, sizeof(buf) - 1, 0, 0);
	sc(SYS_close, fd, 0, 0, 0, 0);
	if (n <= 0) return 0;
	buf[n] = 0;
	for (i = 0; i + 9 + (long)nl <= n; i++) {
		if (i && buf[i - 1] != '\n') continue;
		for (k = 0; k < 9 && buf[i + k] == "PARTNAME="[k]; k++);
		if (k < 9) continue;
		for (k = 0; k < nl && buf[i + 9 + k] == name[k]; k++);
		if (k == nl && (buf[i + 9 + nl] == '\n' || buf[i + 9 + nl] == 0)) return 1;
	}
	return 0;
}

#define G "/sys/kernel/config/usb_gadget/g1"
#define MSD G "/functions/mass_storage.0"

void _start_c(long *sp)
{
	char udc[64];
	int i;
	(void)sp;

	sc(SYS_mount, (long)"devtmpfs", (long)"/dev", (long)"devtmpfs", 0, 0);
	sc(SYS_mount, (long)"proc", (long)"/proc", (long)"proc", 0, 0);
	sc(SYS_mount, (long)"sysfs", (long)"/sys", (long)"sysfs", 0, 0);
	sc(SYS_mount, (long)"configfs", (long)"/sys/kernel/config", (long)"configfs", 0, 0);
	tty = sc(SYS_openat, AT_FDCWD, (long)"/dev/tty0", O_WRONLY, 0, 0);
	kmsg = sc(SYS_openat, AT_FDCWD, (long)"/dev/kmsg", O_WRONLY, 0, 0);
	put("/proc/sys/kernel/printk", "4");   /* keep the screen readable */

	say("\n\n=== ginna installer: USB mass storage ===\n");
	say("waiting for the eMMC (mmcblk0)...\n");
	for (i = 0; i < 300 && !exists("/sys/block/mmcblk0/mmcblk0p61"); i++)
		nap_ms(100);
	if (i >= 300) { say("ERROR: no mmcblk0p61 after 30 s\n"); goto hang; }
	say("eMMC found.\nwaiting for the USB controller...\n");
	for (i = 0; i < 300 && first_udc(udc, sizeof(udc)) < 0; i++)
		nap_ms(100);
	if (i >= 300) { say("ERROR: no USB device controller after 30 s\n"); goto hang; }

	mkdir(G);
	put(G "/idVendor", "0x1d6b");          /* Linux Foundation */
	put(G "/idProduct", "0x0104");         /* Multifunction Composite Gadget */
	mkdir(G "/strings/0x409");
	put(G "/strings/0x409/manufacturer", "ginna");
	put(G "/strings/0x409/product", "ginna userdata+super");
	put(G "/strings/0x409/serialnumber", "ginna-msd");
	mkdir(G "/functions/mass_storage.0");
	put(MSD "/stall", "0");   /* DWC3 mishandles bulk stalls: the PC then waits 30 s and resets */
	if (!partname_is("/sys/block/mmcblk0/mmcblk0p61/uevent", "userdata")) {
		say("ERROR: mmcblk0p61 is not userdata, refusing to export\n"); goto hang;
	}
	if (!partname_is("/sys/block/mmcblk0/mmcblk0p60/uevent", "super")) {
		say("ERROR: mmcblk0p60 is not super, refusing to export\n"); goto hang;
	}
	put(MSD "/lun.0/removable", "0");
	put(MSD "/lun.0/ro", "0");
	if (put(MSD "/lun.0/file", "/dev/mmcblk0p61") < 0) goto hang;
	mkdir(MSD "/lun.1");
	put(MSD "/lun.1/removable", "0");
	put(MSD "/lun.1/ro", "0");
	if (put(MSD "/lun.1/file", "/dev/mmcblk0p60") < 0) goto hang;
	mkdir(G "/configs/c.1");
	mkdir(G "/configs/c.1/strings/0x409");
	put(G "/configs/c.1/strings/0x409/configuration", "mass storage");
	put(G "/configs/c.1/MaxPower", "500");
	sc(SYS_symlinkat, (long)G "/functions/mass_storage.0", AT_FDCWD, (long)G "/configs/c.1/mass_storage.0", 0, 0);
	say("binding to UDC "); say(udc); say("\n");
	if (put(G "/UDC", udc) < 0) goto hang;

	say("\nREADY: LUN 0 = userdata (p61), LUN 1 = super (p60).\n");
	say("When the PC is done, hold Power + Volume Down to reboot.\n");
hang:
	for (;;) {
		nap_ms(5000);
		sc(SYS_sync, 0, 0, 0, 0, 0);
	}
}

__asm__(".global _start\n_start:\n mov x0, sp\n bl _start_c\n");
