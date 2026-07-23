#include "serial.h"

// Only one file-local descriptor; the caller uses it from a single thread,
// so no locking is needed.
static int g_serial_fd = -1;

bool serial_open(const char *device) {
    int fd = open(device, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        cerr << "[serial] Could not open " << device << " (servo disabled)." << endl;
        return false;
    }
    termios tty;
    memset(&tty, 0, sizeof(tty));
    if (tcgetattr(fd, &tty) != 0) {
        cerr << "[serial] tcgetattr failed (servo disabled)." << endl;
        close(fd);
        return false;
    }
    cfsetospeed(&tty, B9600);
    cfsetispeed(&tty, B9600);
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;      // 8 data bits
    tty.c_cflag |= (CLOCAL | CREAD);                 // ignore modem lines, enable read
    tty.c_cflag &= ~(PARENB | PARODD);               // no parity
    tty.c_cflag &= ~CSTOPB;                          // 1 stop bit
    tty.c_cflag &= ~CRTSCTS;                          // no hardware flow control
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);          // no software flow control
    tty.c_iflag &= ~(ICRNL | INLCR | IGNCR);         // don't translate newlines
    tty.c_oflag &= ~OPOST;                           // raw output
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);  // raw input
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 0;
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        cerr << "[serial] tcsetattr failed (servo disabled)." << endl;
        close(fd);
        return false;
    }
    g_serial_fd = fd;
    // Opening the port pulses DTR, which resets many Arduinos into their
    // bootloader. Give it a moment to boot before sending commands.
    this_thread::sleep_for(chrono::seconds(2));
    cerr << "[serial] Connected to " << device << " for servo control." << endl;
    return true;
}

void servo_write_angle(int angle) {
    if (g_serial_fd < 0) return;
    string cmd = to_string(angle) + "\n";
    if (write(g_serial_fd, cmd.c_str(), cmd.size()) < 0)
        cerr << "[serial] write failed." << endl;
}

void serial_close() {
    if (g_serial_fd >= 0) {
        close(g_serial_fd);
        g_serial_fd = -1;
    }
}
