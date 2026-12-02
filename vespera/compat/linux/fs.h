#ifndef _VESPERA_COMPAT_LINUX_FS_H
#define _VESPERA_COMPAT_LINUX_FS_H

#include <sys/ioctl.h>

#ifndef BLKGETSIZE64
#define BLKGETSIZE64 _IOR(0x12, 114, size_t)
#endif

#endif /* _VESPERA_COMPAT_LINUX_FS_H */
