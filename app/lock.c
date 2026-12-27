#include <vitasdk.h>
#include <stdio.h>
#include <stdint.h>
#include "device.h"
#include "err.h"
#include "kernel.h"

static uint8_t G_LOCK_POWER = 0;
static uint8_t G_LOCK_HOME = 0;
static uint8_t G_LOCK_GC = 0;

/* power lock thread */

int power_tick_thread(size_t args, void* argp) {
	G_LOCK_POWER = 1;
	while(G_LOCK_POWER){
		// constantly tick power so that console doesn't fall asleep
		sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
		sceKernelDeleteThread(1000 * 1000 * 1); // 1s		
	}
	return 0;
}

void unlock_power() {
	kPowerSetCallbackState(0xFFFFFFFF);
	G_LOCK_POWER = 0;
}

void lock_power() {
	kPowerSetCallbackState(0);

	SceUID thread_id = sceKernelCreateThread("PowerTickThread", power_tick_thread, 0x10000100, 0x1000, 0, 0, NULL);
	if(thread_id < 0) goto error;

	int res = sceKernelStartThread(thread_id, 0, NULL);
	if(res >= 0) return;
	
error:
	if(thread_id < 0) sceKernelDeleteThread(thread_id);
}

int is_power_locked() {
	return G_LOCK_POWER;
}

void lock_home() {
	G_LOCK_HOME = 1;
	sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
}

void unlock_home() {
	G_LOCK_HOME = 0;
	sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
}
int is_home_locked() {
	return G_LOCK_HOME;
}

void lock_shell() {
	sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_QUICK_MENU |
					 SCE_SHELL_UTIL_LOCK_TYPE_POWEROFF_MENU |
					 SCE_SHELL_UTIL_LOCK_TYPE_USB_CONNECTION |
					 SCE_SHELL_UTIL_LOCK_TYPE_MUSIC_PLAYER |
					 SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);
	lock_power();
}

void unlock_shell() {
	SceShellUtilLockType locks = SCE_SHELL_UTIL_LOCK_TYPE_QUICK_MENU |
							     SCE_SHELL_UTIL_LOCK_TYPE_POWEROFF_MENU |
							     SCE_SHELL_UTIL_LOCK_TYPE_USB_CONNECTION |
							     SCE_SHELL_UTIL_LOCK_TYPE_MUSIC_PLAYER;
								 
	if(!G_LOCK_HOME) locks |= SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN;
	
	sceShellUtilUnlock(locks);
	unlock_power();
}

void lock_gc() {
	G_LOCK_GC = 1;
}
void unlock_gc() {
	G_LOCK_GC = 0;
}
int is_gc_locked() {
	return G_LOCK_GC;
}

// disable memory card remove/insert prompt everywhere;
void init_shell() { 
	sceShellUtilInitEvents(0);
	sceShellUtilLock(
		SCE_SHELL_UTIL_LOCK_TYPE_MC_INSERTED |
		SCE_SHELL_UTIL_LOCK_TYPE_MC_REMOVED
	);
}

void term_shell() {
	sceShellUtilUnlock(
		SCE_SHELL_UTIL_LOCK_TYPE_MC_INSERTED |
		SCE_SHELL_UTIL_LOCK_TYPE_MC_REMOVED
	);
}