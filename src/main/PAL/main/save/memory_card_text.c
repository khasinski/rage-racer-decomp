#include "common.h"
#include "game/memcard.h"

/* The name of each save slot's file in the BIOS card screen, in Shift JIS. */
const char g_SaveTitleSjis[3][SAVE_TITLE_SIZE] = {
#if defined(VERSION_PAL)
    /* RAGE RACER  RECORD DATA No.1 */
    "\202q\202`\202f\202d\201@\202q\202`\202b"
    "\202d\202q\201@\201@\202q\202d\202b\202n"
    "\202q\202c\201@\202c\202`\202s\202`\201@"
    "\202m\202\217\201D\202P",
    /* RAGE RACER  RECORD DATA No.2 */
    "\202q\202`\202f\202d\201@\202q\202`\202b"
    "\202d\202q\201@\201@\202q\202d\202b\202n"
    "\202q\202c\201@\202c\202`\202s\202`\201@"
    "\202m\202\217\201D\202Q",
    /* RAGE RACER  RECORD DATA No.3 */
    "\202q\202`\202f\202d\201@\202q\202`\202b"
    "\202d\202q\201@\201@\202q\202d\202b\202n"
    "\202q\202c\201@\202c\202`\202s\202`\201@"
    "\202m\202\217\201D\202R",
#elif defined(VERSION_USA)
    /* RAGE RACER  RECORD DATA No.1 */
    "\202q\202`\202f\202d\201@\202q\202`\202b"
    "\202d\202q\201@\201@\202q\202d\202b\202n"
    "\202q\202c\201@\202c\202`\202s\202`\201@"
    "\202m\202\217\201D\202P",
    /* RAGE RACER  RECORD DATA No.2 */
    "\202q\202`\202f\202d\201@\202q\202`\202b"
    "\202d\202q\201@\201@\202q\202d\202b\202n"
    "\202q\202c\201@\202c\202`\202s\202`\201@"
    "\202m\202\217\201D\202Q",
    /* RAGE RACER  RECORD DATA No.3 */
    "\202q\202`\202f\202d\201@\202q\202`\202b"
    "\202d\202q\201@\201@\202q\202d\202b\202n"
    "\202q\202c\201@\202c\202`\202s\202`\201@"
    "\202m\202\217\201D\202R",
#else
    /* レイジレーサー 一番目のレコードデータです */
    "\203\214\203C\203W\203\214\201[\203T\201[\201@"
    "\210\352\224\324\226\332\202\314\203\214\203R\201[\203h"
    "\203f\201[\203^\202\305\202\267",
    /* レイジレーサー 二番目のレコードデータです */
    "\203\214\203C\203W\203\214\201[\203T\201[\201@"
    "\223\361\224\324\226\332\202\314\203\214\203R\201[\203h"
    "\203f\201[\203^\202\305\202\267",
    /* レイジレーサー 三番目のレコードデータです */
    "\203\214\203C\203W\203\214\201[\203T\201[\201@"
    "\216O\224\324\226\332\202\314\203\214\203R\201[\203h"
    "\203f\201[\203^\202\305\202\267",
#endif
};

const char g_SaveFilePath[3][26] = {
#if defined(VERSION_PAL)
    "bu00:BESCES-00650 RAGE000",
    "bu00:BESCES-00650 RAGE001",
    "bu00:BESCES-00650 RAGE002",
#elif defined(VERSION_USA)
    "bu00:BASLUS-00403 RAGE000",
    "bu00:BASLUS-00403 RAGE001",
    "bu00:BASLUS-00403 RAGE002",
#else
    "bu00:BISLPS-00600 RAGE000",
    "bu00:BISLPS-00600 RAGE001",
    "bu00:BISLPS-00600 RAGE002",
#endif
};

/* Rows 13 and 14 run several messages together: the original forgot commas. */
const char g_McMessageText[16][30] = {
    "",
    "MEMORY CARD SEARCH",
    "MEMORY CARD OK",
    "INFO LOADING",
    "INFORMATION OK !",
    "NOW SAVING",
    "SAVE OK !",
    "NOW LOADING",
    "LOAD OK !",
    "NOW FORMATING",
    "MEMORY CARD NOTHING",
    "UN FORMAT",
    "NO DATA",
    "CONNECT ERROR" "DATA ERROR",
    "LOAD ERROR" "SAVE ERROR" "ERROR",
    "FORMAT ERROR",
};

/* Two lines per page. */
const char g_McHelpText[20][2][30] = {
    { "", "" },
    { "SELECT SAVE FILE", "" },
    { "SELECT LOAD FILE", "" },
    { "MEMORY CARD NOTHING", "PLEASE SET MEMORY CARD" },
    { "DATA IS FULL", "PLEASE DELETE DATA" },
    { "DATA IS NOTHING", "SET OTHER MEMORY CARD" },
    { "UN FORMAT", "[NEXT]" },
    { "FORMAT ?", " YES >NO" },
    { "FORMAT ?", ">YES  NO" },
    { "1 DATA DELETE ?", " YES >NO" },
    { "1 DATA DELETE ?", ">YES  NO" },
    { "2 DATA DELETE ?", " YES >NO" },
    { "2 DATA DELETE ?", ">YES  NO" },
    { "3 DATA DELETE ?", " YES >NO" },
    { "3 DATA DELETE ?", ">YES  NO" },
    { "MEMORY CARD SEARCH", "" },
    { "MEMORY CARD ERROR", "" },
    { "LOAD DATA OK !", "" },
    { "SAVE DATA OK !", "" },
    { "FORMAT OK !", "" },
};
