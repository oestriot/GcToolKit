#include "com.h"

#include <stdio.h>
#include <stddef.h>

#ifdef _WIN32

TTY_TYPE OPEN_TTY(int port) {
	DCB comState  = {0};
	COMMTIMEOUTS timeouts={0};
	timeouts.ReadIntervalTimeout = 1000 * 1;

	char comPort[0x1028] = { 0 };
	snprintf(comPort, sizeof(comPort)-1, "COM%u", port);
	
	HANDLE comDevice = CreateFileA(comPort,
						GENERIC_READ | GENERIC_WRITE,
						FILE_SHARE_READ,    // must be opened with exclusive-access
						NULL, // no security attributes
						OPEN_EXISTING, // must use OPEN_EXISTING
						FILE_ATTRIBUTE_NORMAL, // not overlapped I/O
						NULL  // hTemplate must be NULL for comm devices
                    );
	
   if (comDevice == INVALID_HANDLE_VALUE)
   {
		fprintf(stderr, "CreateFile failed with error %d.\n", GetLastError());
		CloseHandle(comDevice);
		return NULL;
   }

   if(!SetCommTimeouts(comDevice, &timeouts))
   {
		fprintf(stderr, "SetCommTimeouts failed with error %d.\n", GetLastError());
		CloseHandle(comDevice);
		return NULL;
   }

   if (!GetCommState(comDevice, &comState))
   {
      fprintf( stderr, "GetCommState failed with error %d.\n", GetLastError());
      CloseHandle(comDevice);
      return NULL;
   }
   
   comState.BaudRate = CBR_57600; // set the baud rate
   comState.ByteSize = 8; // data size, xmit, and rcv
   comState.Parity = NOPARITY; // no parity bit
   comState.StopBits = ONESTOPBIT; // one stop bit
   comState.fDtrControl = TRUE;
   comState.fRtsControl = TRUE;

   if (!SetCommState(comDevice, &comState))
   {
      fprintf (stderr, "SetCommState failed. Error: %d.\n", GetLastError());
      CloseHandle(comDevice);
      return NULL;
   }
   
   return comDevice;
}


int READ_TTY(TTY_TYPE fd, void* buf, size_t sz) {
	DWORD rd = 0;
	if(!ReadFile(fd, buf, (DWORD)sz, &rd, NULL)) {
		fprintf(stderr, "ReadFile failed. Error: %d.\n", GetLastError());
		return -1;
	}
	
	return rd;
}

int WRITE_TTY(TTY_TYPE fd, const void* buf, size_t sz) {
	DWORD wr = 0;
	if(!WriteFile(fd, buf, (DWORD)sz, &wr, NULL)) {
		fprintf(stderr, "WriteFile failed. Error: %d.\n", GetLastError());
		return -1;
	}
	
	return wr;
}

void CLOSE_TTY(TTY_TYPE fd) {
	CloseHandle(fd);
}

#else
	// TODO: unix
#endif