/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Gives our C library other names on Linux, so that test_libc.c can use it
 * next to the one of the system. Included by the compiler, see the Makefile. */
#define isalnum bts_isalnum
#define isalpha bts_isalpha
#define isdigit bts_isdigit
#define islower bts_islower
#define isspace bts_isspace
#define isupper bts_isupper
#define tolower bts_tolower
#define toupper bts_toupper
#define memchr bts_memchr
#define memcmp bts_memcmp
#define memcpy bts_memcpy
#define memmove bts_memmove
#define memset bts_memset
#define strcat bts_strcat
#define strchr bts_strchr
#define strcmp bts_strcmp
#define strcpy bts_strcpy
#define strcspn bts_strcspn
#define strdup bts_strdup
#define strerror_r bts_strerror_r
#define strlen bts_strlen
#define strncat bts_strncat
#define strncmp bts_strncmp
#define strncpy bts_strncpy
#define strrchr bts_strrchr
#define strspn bts_strspn
#define strstr bts_strstr
#define strtok bts_strtok
#define strcasecmp bts_strcasecmp
#define wcschr bts_wcschr
#define wcslen bts_wcslen
#define wcsncmp bts_wcsncmp
#define wcsncpy bts_wcsncpy
#define wcstod bts_wcstod
#define getenv bts_getenv
#define setlocale bts_setlocale
#define time bts_time
#define mkstemp bts_mkstemp
#define close bts_close
#define abs bts_abs
#define strtol bts_strtol
#define atoi bts_atoi
#define qsort bts_qsort
#define errno bts_errno
#define vsnprintf bts_vsnprintf
#define snprintf bts_snprintf
#define sprintf bts_sprintf
#define sscanf bts_sscanf
#define exp bts_exp
#define pow bts_pow
#define sin bts_sin
#define cos bts_cos
