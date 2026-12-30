// Sostituto PSP di "core.h" (MSXgl): tipi, macro e soppressione delle estensioni SDCC.
// Incluso solo dai sorgenti del gioco, mai dal codice di piattaforma.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef uint8_t  u8;
typedef int8_t   i8;
typedef uint16_t u16;
typedef int16_t  i16;
typedef uint32_t u32;
typedef int32_t  i32;
typedef char     c8;            // compilare con -funsigned-char, come SDCC
typedef void (*callback)(void);

#define TRUE  true
#define FALSE false
#define null  NULL
#define numberof(a) (sizeof(a) / sizeof((a)[0]))
#define loop(i, n)  for (u8 i = 0; i < (n); ++i)

// Estensioni SDCC: le porte I/O diventano semplici variabili, l'assembly sparisce
#define __sfr       u8
#define __at(addr)
#define __asm__(x)  ((void)0)

// Su PSP non esistono banchi di ROM: tutto e' sempre visibile
#define GET_BANK_SEGMENT(b)     0
#define SET_BANK_SEGMENT(b, s)  ((void)(s))

// La porta 0x60 (dati VRAM V9990) scritta da v9Blit() finisce nella V9990 virtuale:
// ogni accesso restituisce il byte corrente e fa avanzare l'indirizzo.
// La dichiarazione "__sfr __at(0x60) g_V9PortVRAM;" diventa il prototipo della funzione.
#define g_V9PortVRAM (*V9_PortPtr())
