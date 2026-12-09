// The speed of a serial port on Linux, set through the kernel's termios2 (TCSETS2) rather than cfsetispeed(): glibc
// 2.42 gave cfsetispeed() and cfsetospeed() a new symbol version, which a program built there would then need, where
// the program must run on older systems too. A file of its own: the kernel's <asm/termbits.h> cannot be included
// beside glibc's <termios.h>.

#ifdef __linux__

#    include <asm/ioctls.h>
#    include <asm/termbits.h>

extern "C" int ioctl(int fd, unsigned long request, ...);

namespace fcg::eboard {

bool setLinuxSpeed(int fd, unsigned speed) {
    struct termios2 tty{};
    if (ioctl(fd, TCGETS2, &tty) != 0) return false;
    tty.c_cflag &= ~tcflag_t(CBAUD | (CBAUD << IBSHIFT));
    tty.c_cflag |= BOTHER | (BOTHER << IBSHIFT);
    tty.c_ispeed = speed;
    tty.c_ospeed = speed;
    return ioctl(fd, TCSETS2, &tty) == 0;
}

}  // namespace fcg::eboard

#endif
