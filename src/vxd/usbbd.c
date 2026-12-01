/* usbbd.c - Windows 3.1 / WfW 3.11 without WINUSB.SYS: USB disks for 32-bit file access.

   Each drive slot (struct winunit) becomes a BlockDev device, so that a file system driver
   (FAT32.386) can give it a drive letter; MS-DOS knows nothing of it. The device is the
   volume in the slot: sector 0 is its boot sector. It is not an INT 13h drive. As with
   FLOPPY.386 the descriptor goes on at +70h with 'FLPY' and a function that tells whether a
   volume is in the slot and how often it changed. */
#include "vxd.h"

#ifdef WIN_USB

struct ubdd {                   /* BlockDev_Device_Descriptor */
    u32 next;
    u8 major, minor, type, int13;
    u32 flags, name;
    u32 maxsec_lo, maxsec_hi;
    u32 secsize, heads, cyls, spt;
    u32 sync_proc, cmd_proc, hwint_proc;
    u8 priv[0x70 - 0x34];
    u32 magic;                  /* +70h 'FLPY' */
    u32 (__cdecl *media)(struct ubdd *);    /* +74h bit 31: a volume is in; bits 0-30: changes */
    u32 unit;                   /* +78h */
    u32 rsv;
};

struct ubcb {                   /* BlockDev_Command_Block */
    u32 next;
    u16 cmd, status;
    u32 flags, cplt;
    u32 sec_lo, sec_hi;
    u32 count, buf;
    u32 rsv[3];
};

#define UBMAX 4
#define UBFIRST 0x60            /* pseudo drive numbers, so that they differ from all others */

extern void __cdecl thk_ubcmd(void);
extern void __cdecl thk_ubsync(void);
extern u32 __cdecl blockdev_register(void *b);
extern void __cdecl blockdev_complete(void *b, void *c);

extern int blk_fat32_any;       /* core/blk.c: FAT32 volumes get slots too */
int blk_make_slots(int n);

static struct ubdd ub[UBMAX];
static char ubname[] = "USB disk (WINUSB)";
static int nub;

/* the volume in the slot; -2 none, -3 write protected, -1 error */
static int ub_rw(struct winunit *u, u32 sec, u32 n, u8 *p, int wr)
{
    struct blkdev *d;
    u64 lba;
    int r;
    if (!(u->state & US_PRESENT) || (u->state & US_FOREIGN) || u->disk == 0xFF) return -2;
    d = blk_get(u->disk);
    if (!d || !d->present) return -2;
    if (wr && (u->state & US_WPROT)) return -3;
    if (sec >= u->sectors || n > u->sectors - sec) return -1;
    lba = (u->lba | ((u64)u->lba_hi << 32)) + sec;
    vmm_begin_crit();
    r = wr ? blk_write_abs(d, lba, n, p) : blk_read_abs(d, lba, n, p);
    vmm_end_crit();
    return r;
}

void __cdecl vxd_ubcmd(struct ubdd *b, struct ubcb *c)
{
    struct winunit *u = &cb->units[b->unit];
    int r = 0;
    if (c->cmd == 2) {
        c->status = 0;                          /* verify */
    } else if (c->cmd > 1) {
        c->status = 0x16;                       /* BDS_Invalid_Command */
    } else {
        u32 sec = c->sec_lo;
        int wr = c->cmd == 1;
        if (c->flags & 2) {                     /* scatter/gather: (sectors, address) pairs */
            u32 *sg = (u32 *)c->buf;
            for (; !r && sg[0]; sg += 2) {
                r = ub_rw(u, sec, sg[0], (u8 *)sg[1], wr);
                sec += sg[0];
            }
        } else {
            r = ub_rw(u, sec, c->count, (u8 *)c->buf, wr);
        }
        c->status = r == -2 ? 0x18 : r == -3 ? 0x17 : r ? 0x14 : 0;
        if (r) kprintf("vxd: USB slot %lu %s error %d at %lu\n", b->unit, wr ? "write" : "read", r, c->sec_lo);
    }
    blockdev_complete(b, c);
}

static u32 __cdecl ub_media(struct ubdd *b)
{
    struct winunit *u = &cb->units[b->unit];
    u32 in = (u->state & US_PRESENT) && !(u->state & US_FOREIGN) && u->disk != 0xFF;
    return (in ? 0x80000000UL : 0) | u->gen;
}

/* before core_init: the slots; SYSTEM.INI [WINUSB] Options=/R:n (default 2, 0: none) */
void ub_slots(void)
{
    int n = cb->slotreq & 0x80 ? 2 : cb->slotreq & 0x7F;
    nub = 0;
    if (cb->nunits || vmm_version() < 0x030A || vmm_version() >= 0x400) return;
    if (n > UBMAX) n = UBMAX;
    cb->firstdrive = 2;         /* only for the log: the file system driver gives the letters */
    blk_fat32_any = 1;
    nub = blk_make_slots(n);
}

/* after it (Device_Init): their BlockDev devices */
void ub_init(void)
{
    int i;
    for (i = 0; i < nub; i++) {
        struct ubdd *b = &ub[i];
        memset(b, 0, sizeof(*b));
        b->major = 3;
        b->minor = 0x0A;
        b->type = 5;                            /* BDT_Fixed_Disk */
        b->int13 = (u8)(UBFIRST + i);
        b->flags = 2 | 0x10 | 4;                /* writeable, serial commands, removable */
        b->name = (u32)ubname;
        b->maxsec_lo = 0xFFFFFFFEUL;
        b->secsize = 512;
        b->heads = 255;
        b->cyls = 1024;
        b->spt = 63;
        b->sync_proc = (u32)thk_ubsync;
        b->cmd_proc = (u32)thk_ubcmd;
        b->magic = 0x59504C46UL;
        b->media = ub_media;
        b->unit = (u32)i;
        if (blockdev_register(b)) kprintf("vxd: BlockDev refused USB slot %d\n", i);
        else kprintf("vxd: USB slot %d registered\n", i);
    }
}
#endif
