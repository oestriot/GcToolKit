#ifndef LOCK_H
#define LOCK_H 1

void unlock_power();
void lock_power();
int is_power_locked();

void lock_home();
void unlock_home();
int is_home_locked();

void lock_shell();
void unlock_shell();

void lock_gc();
void unlock_gc();
int is_gc_locked();

void init_shell();
void term_shell();

#endif