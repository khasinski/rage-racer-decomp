#ifndef VERSION_H
#define VERSION_H

/*
 * One source tree builds every release. The build defines exactly one of
 *
 *     VERSION_PAL     SCES-006.50
 *     VERSION_USA     SLUS-004.03
 *     VERSION_JAP10   SLPS-006.00, first pressing
 *     VERSION_JAP11   SLPS-006.00, revision 1.1
 *     VERSION_DEMO    Demo One v5 (27 Feb 1997), a PAL-timed pre-release
 *
 * and the two groups below cover the differences that follow the video
 * standard or the language rather than one release.
 */
#if defined(VERSION_USA) || defined(VERSION_JAP10) || defined(VERSION_JAP11)
#define VERSION_NTSC
#elif !defined(VERSION_PAL) && !defined(VERSION_DEMO)
#error "no VERSION_* selected; build through make or tools/scripts/cc.sh"
#endif

#if defined(VERSION_JAP10) || defined(VERSION_JAP11)
#define VERSION_JAPAN
#endif

#endif
