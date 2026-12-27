#ifndef COM_H
#define COM_H 1

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_MEAN_AND_LEAN 1
#include <windows.h>
#include <winbase.h>

typedef HANDLE TTY_TYPE;
#else
typedef int TTY_TYPE;
#endif



TTY_TYPE OPEN_TTY(int port);
int READ_TTY(TTY_TYPE fd, void* buf, size_t sz);
int WRITE_TTY(TTY_TYPE fd, const void* buf, size_t data);
void CLOSE_TTY(TTY_TYPE fd);

#endif