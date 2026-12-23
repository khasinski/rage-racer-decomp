#include "common.h"
#include "game/memcard.h"
#include "game/memcard_internal.h"
#include "game/state.h"
#include "game/menu.h"
#include "psyq/gpu.h"
#include "game/audio.h"

/* What PollMemoryCardStatus reports. g_McMenuState and g_McMenuSelection hold the same values. */
enum {
    CARD_ERROR = -3,
    CARD_UNFORMATTED = -2,
    CARD_MISSING = -1,
    CARD_BUSY = 0,
    CARD_READY = 1,
    CARD_CHANGED = 2,
    CARD_NO_ANSWER = 3
};

/* Values of g_McMenuSubState. The game only ever writes it. */
enum {
    REPORT_READING = 1,
    REPORT_READY = 2,
    REPORT_SAVING = 5,
    REPORT_SAVED = 6,
    REPORT_LOADING = 7,
    REPORT_LOADED = 8,
    REPORT_NO_CARD = 0xA,
    REPORT_UNFORMATTED = 0xB,
    REPORT_NO_SAVES = 0xC,
    REPORT_NO_VALID_SAVES = 0xE,
    REPORT_LOAD_FAILED = 0xF,
    REPORT_SAVE_FAILED = 0x10,
    REPORT_CARD_ERROR = 0x11,
    REPORT_FORMAT_FAILED = 0x12
};

/* g_McMenuPage */
enum {
    PAGE_MENU,
    PAGE_SLOTS
};

/* g_McActionState while the card is ready: choosing a slot, then saving or loading. */
enum {
    SLOT_CHOOSE = 0,

    SAVE_CONFIRM_OVERWRITE = 0xA,
    SAVE_BEGIN = 0xB,
    SAVE_DELAY = 0xC,
    SAVE_WRITE = 0xD,
    SAVE_WRITTEN = 0xF,
    SAVE_REFRESH = 0x10,
    SAVE_SETTLE_BEGIN = 0x11,
    SAVE_SETTLE_DELAY = 0x12,
    SAVE_SETTLE = 0x13,
    SAVE_SHOW_RESULT = 0x14,
    SAVE_RESULT_DELAY = 0x15,
    SAVE_CARD_FULL = 0x19,

    LOAD_BEGIN = 0x1E,
    LOAD_BEGIN_DELAY = 0x1F,
    LOAD_SHOW_ACCESSING = 0x20,
    LOAD_DELAY = 0x21,
    LOAD_READ = 0x22,
    LOAD_SETTLE_BEGIN = 0x23,
    LOAD_SETTLE_DELAY = 0x24,
    LOAD_SETTLE = 0x25,
    LOAD_SHOW_RESULT = 0x26,
    LOAD_RESULT_DELAY = 0x27,
    LOAD_NO_FILE = 0x28
};

/* g_McActionState while a new card is read. */
enum {
    CHECK_BEGIN = 0,
    CHECK_WAIT_READY = 1,
    CHECK_DELAY_BEGIN = 2,
    CHECK_DELAY = 3,
    CHECK_READ_HEADERS = 5,
    CHECK_SETTLE_BEGIN = 6,
    CHECK_SETTLE = 7,
    CHECK_FINISH_DELAY = 8,
    CHECK_DONE = 9
};

/* g_McActionState while no card is inserted. */
enum {
    NO_CARD_CLEAR = 0,
    NO_CARD_DELAY = 1,
    NO_CARD_MENU = 3
};

/* g_McActionState while the card is unformatted. */
enum {
    FORMAT_NEW_CARD = 0,
    FORMAT_CONFIRM = 1,
    FORMAT_BEGIN = 2,
    FORMAT_DELAY = 3,
    FORMAT_RUN = 5,
    FORMAT_SHOW_RESULT = 7,
    FORMAT_WAIT_EXIT = 8,
    FORMAT_FAILED = 0xA
};

static inline void ClearPendingCardError(void) {
    if (g_McErrorPending != 0) {
        g_McErrorPending = 0;
        g_McErrorCountdown = 3;
    }
}

/* A card error has to be reported three times before the menu gives up on the card. */
static inline void CountCardError(void) {
    g_McErrorPending = 1;
    if (g_McCardStatus == CARD_ERROR) {
        if (--g_McErrorCountdown == 0) {
            g_McMenuState = CARD_ERROR;
        }
    }
}

static inline void ConfirmOverwrite(void) {
    g_McMenuPhase = MC_PROMPT_OVERWRITE_ASK + g_McSlotCursor * 2 + g_McConfirmChoice;
    SetMenuBinaryChoiceVertical(&g_McConfirmChoice);
    if (g_McConfirmChoice != 0 && PollMenuConfirmInput()) {
        g_McActionState = SAVE_BEGIN;
    } else if (g_McConfirmChoice == 0 && PollMenuConfirmInput()) {
        g_McActionState = SLOT_CHOOSE;
    } else if (PollMenuBackInput()) {
        g_McActionState = SLOT_CHOOSE;
    }
}

static inline void WriteSelectedSlot(void) {
    g_McMenuSubState = REPORT_SAVING;
    g_McActionResult = WriteMemoryCardSaveSlot(g_McSlotCursor, &g_McSaveHeaders[g_McSlotCursor]);
    if (g_McActionResult != 0) {
        g_McActionOk = 1;
        g_McMenuSubState = REPORT_SAVED;
    } else {
        g_McActionOk = 0;
        g_McMenuSubState = REPORT_SAVE_FAILED;
    }
    g_McSavedLoadPhase = GameMenuLoadPhase;
    g_McActionState = SAVE_WRITTEN;
}

static inline void RefreshSlotsAfterSave(void) {
    if (g_McActionResult != 0) {
        g_McSlotUsedMask = RefreshMemoryCardSaveStatus(0, g_McSaveHeaders);
        if (g_McSlotUsedMask != 0) {
            if ((g_McSlotUsedMask & 0xFFFF) == 0) {
                g_McMenuSubState = REPORT_NO_VALID_SAVES;
            }
        } else {
            g_McMenuSubState = REPORT_NO_SAVES;
        }
        g_McSavedLoadPhase = GameMenuLoadPhase;
    }
    g_McActionState = SAVE_SETTLE_BEGIN;
}

static inline void ReadSaveHeaders(void) {
    g_McSlotUsedMask = RefreshMemoryCardSaveStatus(1, g_McSaveHeaders);
    if (g_McSlotUsedMask != 0) {
        if (g_McSlotUsedMask & 7) {
            g_McMenuSubState = REPORT_READY;
        } else {
            g_McMenuSubState = REPORT_NO_VALID_SAVES;
        }
    } else {
        g_McMenuSubState = REPORT_NO_SAVES;
    }
    g_McSavedLoadPhase = GameMenuLoadPhase;
    g_McActionState = CHECK_SETTLE_BEGIN;
}

static inline void WaitForStableCard(s32 fadeBusy) {
    g_McActionBusy = 0;
    g_McActionElapsed++;
    if ((g_PadPressed & PAD_CANCEL) && g_McActionElapsed > 120) {
        g_McCardOkFrames = 0;
        g_McActionElapsed = 0;
        if (!fadeBusy) {
            PlaySoundCue(3);
            StartMenuExitFade();
        }
    }
    if (g_McCardStatus == CARD_READY) {
        g_McCardOkFrames++;
        if (g_McCardOkFrames >= 2) {
            g_McCardOkFrames = 0;
            g_McActionElapsed = 0;
            g_McActionState = CHECK_DELAY_BEGIN;
        }
    }
}

static inline void UpdateChangedCard(s32 fadeBusy) {
    g_McMenuSubState = REPORT_READING;
    g_McMenuPhase = MC_PROMPT_ACCESSING;
    switch (g_McActionState) {
    case CHECK_BEGIN:
        if ((u32)g_SceneTimer > 30) {
            g_McCardOkFrames = 0;
            g_McActionElapsed = 0;
            g_McActionState = CHECK_WAIT_READY;
        }
        break;
    case CHECK_WAIT_READY:
        WaitForStableCard(fadeBusy);
        break;
    case CHECK_DELAY_BEGIN:
        g_McActionBusy = 1;
        g_McActionTimer = 5;
        g_McActionState = CHECK_DELAY;
        break;
    case CHECK_DELAY:
        if (--g_McActionTimer == 0) {
            g_McActionState = CHECK_READ_HEADERS;
        }
        break;
    case CHECK_READ_HEADERS:
        ReadSaveHeaders();
        break;
    case CHECK_SETTLE_BEGIN:
        g_McActionTimer = 5;
        g_McActionState = CHECK_SETTLE;
        break;
    case CHECK_SETTLE:
        if (--g_McActionTimer == 0) {
            g_McActionTimer = 5;
            g_McActionBusy = 0;
            g_McActionState = CHECK_FINISH_DELAY;
        }
        break;
    case CHECK_FINISH_DELAY:
        if (--g_McActionTimer == 0) {
            g_McActionState = CHECK_DONE;
        }
        break;
    case CHECK_DONE:
        if (g_McMenuSelection == CARD_READY) {
            g_McMenuState = g_McMenuSelection;
        }
        break;
    }
    switch (g_McMenuSelection) {
    case CARD_NO_ANSWER:
        g_McLastMenuState = g_McMenuState;
        /* fallthrough */
    case CARD_UNFORMATTED:
    case CARD_MISSING:
        g_McMenuState = g_McMenuSelection;
        break;
    case CARD_CHANGED:
        ClearPendingCardError();
        break;
    case CARD_READY:
        break;
    case CARD_ERROR:
    case CARD_BUSY:
    default:
        CountCardError();
        break;
    }
    if (g_McMenuState != CARD_CHANGED) {
        g_McMenuSubState = REPORT_READING;
        g_McMenuPhase = MC_PROMPT_ACCESSING;
        g_McActionState = 0;
        g_McActionResult = 0;
        g_McConfirmChoice = 0;
    }
}

static inline void UpdateNoAnswer(s32 fadeBusy) {
    g_McMenuPhase = MC_PROMPT_ACCESSING;
    g_McActionBusy = 0;
    if ((g_PadPressed & PAD_CANCEL) && !fadeBusy) {
        PlaySoundCue(3);
        StartMenuExitFade();
    }
    switch (g_McMenuSelection) {
    case CARD_READY:
        if (g_McCardStatus == CARD_READY) {
            if (g_McLastMenuState != CARD_CHANGED) {
                g_McMenuState = CARD_CHANGED;
            } else {
                g_McMenuState = CARD_READY;
            }
        }
        break;
    case CARD_CHANGED:
        g_McMenuState = CARD_CHANGED;
        break;
    case CARD_MISSING:
    case CARD_UNFORMATTED:
        g_McMenuState = g_McMenuSelection;
        break;
    case CARD_NO_ANSWER:
        break;
    case CARD_ERROR:
    default:
        if (g_McCardStatus == CARD_ERROR) {
            if (g_McErrorTicks++ >= 4) {
                g_McMenuState = CARD_ERROR;
            }
        }
        break;
    }
    if (g_McMenuState != CARD_NO_ANSWER) {
        g_McErrorTicks = 0;
    }
}

static inline void PollCardStatus(void) {
    if (g_McActionBusy == 0 || g_McErrorPending != 0) {
        s32 status = PollMemoryCardStatus(0, 0);

        g_McCardStatus = status;
        switch (status) {
        case CARD_BUSY:
            if (g_McNoCardTicks++ >= 6) {
                g_McMenuSelection = CARD_NO_ANSWER;
            }
            break;
        case CARD_READY:
            g_McMenuSelection = g_McCardStatus;
            g_McNoCardTicks = 0;
            g_McMenuSubState = REPORT_READY;
            break;
        case CARD_CHANGED:
            g_McMenuSelection = g_McCardStatus;
            g_McNoCardTicks = 0;
            g_McMenuSubState = REPORT_READING;
            break;
        case CARD_MISSING:
            g_McMenuSelection = g_McCardStatus;
            g_McNoCardTicks = 0;
            g_McMenuSubState = REPORT_NO_CARD;
            break;
        case CARD_UNFORMATTED:
            g_McMenuSelection = g_McCardStatus;
            g_McNoCardTicks = 0;
            g_McMenuSubState = REPORT_UNFORMATTED;
            break;
        case CARD_ERROR:
            g_McMenuSelection = g_McCardStatus;
            g_McNoCardTicks = 0;
            g_McMenuSubState = REPORT_CARD_ERROR;
            break;
        default:
            g_McMenuSelection = g_McCardStatus;
            g_McNoCardTicks = 0;
            g_McMenuSubState = REPORT_CARD_ERROR;
            break;
        }
    }
}

static inline void ConfirmFormat(void) {
    g_McMenuPhase = MC_PROMPT_FORMAT_ASK + g_McConfirmChoice;
    SetMenuBinaryChoiceVertical(&g_McConfirmChoice);
    if (g_McConfirmChoice != 0 && PollMenuConfirmInput()) {
        g_McActionState = FORMAT_BEGIN;
    } else if ((g_McConfirmChoice == 0 && PollMenuConfirmInput()) || PollMenuBackInput()) {
        g_McMenuPage = PAGE_MENU;
        g_McActionState = 0;
    }
}

static inline void ShowNewCard(void) {
    if (g_McSaveMode != 0) {
        g_McMenuPhase = MC_PROMPT_NO_DATA;
        if (PollMenuConfirmInput() || PollMenuBackInput()) {
            g_McMenuPage = PAGE_MENU;
            g_McActionState = 0;
        }
    } else {
        g_McMenuPhase = MC_PROMPT_NEW_CARD;
        if (PollMenuConfirmInput()) {
            g_McActionState = FORMAT_CONFIRM;
        } else if (PollMenuBackInput()) {
            g_McMenuPage = PAGE_MENU;
            g_McActionState = 0;
        }
    }
}

static inline void WaitForFormatExit(s32 fadeBusy) {
    g_McMenuPhase = MC_PROMPT_FORMAT_OK;
    if (g_PadPressed & PAD_CANCEL) {
        g_McActionBusy = 0;
        g_McActionState = 0;
        g_McActionResult = 0;
        g_McConfirmChoice = 0;
        g_McActionTimer = 0;
        if (!fadeBusy) {
            PlaySoundCue(3);
            StartMenuExitFade();
        }
    }
}

static inline void UpdateFailedCard(s32 fadeBusy) {
    g_McMenuSubState = REPORT_CARD_ERROR;
    g_McMenuPhase = MC_PROMPT_CARD_ERROR;
    if ((g_PadPressed & PAD_CANCEL) && !fadeBusy) {
        PlaySoundCue(3);
        g_McActionBusy = 0;
        StartMenuExitFade();
    }
    if (g_McMenuSelection != CARD_ERROR) {
        if (g_McMenuSelection == CARD_NO_ANSWER) {
            g_McLastMenuState = g_McMenuState;
        }
        g_McMenuState = g_McMenuSelection;
        g_McStateChangeCount++;
        ClearPendingCardError();
    }
}

/* Follows what the card reported last. */
static inline void FinishReadyCard(void) {
    switch (g_McMenuSelection) {
    case CARD_NO_ANSWER:
        g_McLastMenuState = g_McMenuState;
        /* fallthrough */
    case CARD_UNFORMATTED:
    case CARD_MISSING:
    case CARD_CHANGED:
        g_McMenuState = g_McMenuSelection;
        break;
    case CARD_READY:
        ClearPendingCardError();
        break;
    case CARD_ERROR:
    default:
        CountCardError();
        break;
    }
    if (g_McMenuState != CARD_READY) {
        g_McActionState = 0;
        g_McActionResult = 0;
        g_McConfirmChoice = 0;
        g_McActionBusy = 0;
    }
}

/* Follows what the card reported last. */
static inline void FinishMissingCard(void) {
    switch (g_McMenuSelection) {
    case CARD_READY:
    case CARD_CHANGED:
        g_McMenuState = CARD_CHANGED;
        /* fallthrough */
    case CARD_MISSING:
        ClearPendingCardError();
        break;
    case CARD_UNFORMATTED:
        g_McMenuState = CARD_UNFORMATTED;
        break;
    case CARD_NO_ANSWER:
        break;
    case CARD_ERROR:
    case CARD_BUSY:
    default:
        CountCardError();
        break;
    }
    if (g_McMenuState != CARD_MISSING) {
        g_McActionState = 0;
    }
}

/* Follows what the card reported last. */
static inline void FinishUnformattedCard(void) {
    switch (g_McMenuSelection) {
    case CARD_READY:
    case CARD_CHANGED:
        g_McMenuState = CARD_CHANGED;
        break;
    case CARD_NO_ANSWER:
        g_McLastMenuState = g_McMenuState;
        g_McMenuState = CARD_NO_ANSWER;
        break;
    case CARD_MISSING:
        g_McMenuState = CARD_MISSING;
        break;
    case CARD_UNFORMATTED:
        ClearPendingCardError();
        break;
    case CARD_ERROR:
    default:
        CountCardError();
        break;
    }
    if (g_McMenuState != CARD_UNFORMATTED) {
        g_McActionState = 0;
        g_McActionBusy = 0;
        g_McActionResult = 0;
        g_McConfirmChoice = 0;
    }
}

static inline void ResetMemoryCardMenu(void) {
    g_McSlotUsedMask = 0;
    ClearSaveHeaderRows(g_McSaveHeaders);
    g_McLastMenuState = CARD_MISSING;
    g_McMenuPhase = MC_PROMPT_NONE;
    g_McMenuSelection = CARD_NO_ANSWER;
    g_McMenuState = CARD_NO_ANSWER;
    g_McActionState = 0;
    g_McActionResult = 0;
    g_McConfirmChoice = 0;
    g_McStateChangeCount = 0;
    g_McActionTimer = 0;
    g_McActionBusy = 0;
    g_McDrawEnabled = 1;
}

void UpdateMemoryCardMenu(void) {
    s32 fadeBusy = 0;

    if (g_SceneTimer == 2) {
        SetDispMask(1);
    }

    if ((u32)g_SceneTimer >= 6) {
        if (g_McFadeStep < 0) {
            g_McFadeLevel += g_McFadeStep;
            if (g_McFadeLevel <= 0) {
                g_McFadeStep = 0;
                g_McFadeLevel = 0;
            }
            fadeBusy = 1;
        } else if (g_McFadeStep > 0) {
            g_McActionBusy = 1;
            g_McFadeLevel += g_McFadeStep;
            if (g_McFadeLevel >= 0xFF) {
                g_McFadeStep = 0;
                g_McFadeLevel = 0;
                g_McActionBusy = 0;
                g_SceneId = 2;
            }
            fadeBusy = 1;
        }
    }
    DrawMenuFadeOverlay(g_McFadeLevel);

    if ((u32)g_SceneTimer < 5) {
        g_SceneTimer++;
        g_McMenuPhase = MC_PROMPT_ACCESSING;
        if (g_SceneTimer == 3) {
            ResetMemoryCardMenu();
        }
        goto draw;
    }
    g_SceneTimer++;

    PollCardStatus();

    switch (g_McMenuState) {
    case CARD_NO_ANSWER:
        UpdateNoAnswer(fadeBusy);
        break;

    case CARD_READY:
        switch (g_McMenuPage) {
        case PAGE_MENU: {
            s32 *rowCursor = &g_McMenuRowCursor;

            g_McMenuPhase = MC_PROMPT_NONE;
            AdjustMenuSelectionHorizontal(rowCursor, 0, g_McMenuRowCount - 1);
            if (g_PadPressed & PAD_CONFIRM) {
                if (*rowCursor < g_McMenuRowCount - 1) {
                    PlaySoundCue(2);
                    g_McMenuPage = PAGE_SLOTS;
                    g_McActionState = SLOT_CHOOSE;
                    g_McActionResult = 0;
                    g_McSlotCursor = g_McLastSlot;
                    g_McSaveMode = *rowCursor;
                } else if (!fadeBusy) {
                    PlaySoundCue(2);
                    g_McActionBusy = 0;
                    StartMenuExitFade();
                }
            } else if ((g_PadPressed & PAD_CANCEL) && !fadeBusy) {
                PlaySoundCue(3);
                g_McActionBusy = 0;
                StartMenuExitFade();
            }
            break;
        }

        case PAGE_SLOTS:
            switch (g_McActionState) {
            case SLOT_CHOOSE: {
                s32 *slotCursor = &g_McSlotCursor;

                AdjustMenuSelectionHorizontal(slotCursor, 0, 2);
                if (g_McSaveMode != 0) {
                    if (g_McSlotUsedMask % 8 != 0) {
                        g_McMenuPhase = MC_PROMPT_SELECT_LOAD;
                        if (g_PadPressed & PAD_CONFIRM) {
                            if ((g_McSlotUsedMask >> *slotCursor) & 1) {
                                PlaySoundCue(2);
                                g_McConfirmChoice = 0;
                                g_McActionState = LOAD_BEGIN;
                            } else {
                                PlaySoundCue(5);
                                g_McActionState = LOAD_NO_FILE;
                            }
                        }
                    } else {
                        g_McMenuPhase = MC_PROMPT_NO_DATA;
                        if (g_PadPressed & PAD_CONFIRM) {
                            PlaySoundCue(5);
                            g_McMenuPage = PAGE_MENU;
                        }
                    }
                } else if (g_McFreeBlocks == 0) {
                    if (g_McSlotUsedMask % 8 != 0) {
                        g_McMenuPhase = MC_PROMPT_SELECT_SAVE;
                        if (g_PadPressed & PAD_CONFIRM) {
                            if ((g_McSlotUsedMask >> *slotCursor) & 1) {
                                PlaySoundCue(2);
                                g_McConfirmChoice = 0;
                                g_McActionState = SAVE_CONFIRM_OVERWRITE;
                            } else {
                                PlaySoundCue(2);
                                g_McActionState = SAVE_CARD_FULL;
                            }
                        }
                    } else {
                        g_McMenuPhase = MC_PROMPT_CARD_FULL;
                        if (g_PadPressed & PAD_CONFIRM) {
                            PlaySoundCue(5);
                            g_McMenuPage = PAGE_MENU;
                        } else if (PollMenuBackInput()) {
                            g_McMenuPage = PAGE_MENU;
                        }
                    }
                } else {
                    g_McMenuPhase = MC_PROMPT_SELECT_SAVE;
                    if (g_PadPressed & PAD_CONFIRM) {
                        if ((g_McSlotUsedMask >> *slotCursor) & 1) {
                            PlaySoundCue(2);
                            g_McConfirmChoice = 0;
                            g_McActionState = SAVE_CONFIRM_OVERWRITE;
                        } else {
                            PlaySoundCue(2);
                            g_McActionTimer = 0x1E;
                            g_McActionState = SAVE_BEGIN;
                        }
                    }
                }
                if (PollMenuBackInput()) {
                    g_McMenuPage = PAGE_MENU;
                }
                break;
            }

            case SAVE_CONFIRM_OVERWRITE:
                ConfirmOverwrite();
                break;
            case SAVE_BEGIN:
                g_McMenuPhase = MC_PROMPT_ACCESSING;
                g_McActionTimer = 10;
                g_McActionState = SAVE_DELAY;
                break;
            case SAVE_DELAY:
                g_McActionBusy = 1;
                if (--g_McActionTimer == 0) {
                    g_McActionState = SAVE_WRITE;
                }
                break;
            case SAVE_WRITE:
                WriteSelectedSlot();
                break;
            case SAVE_WRITTEN:
                g_McActionState = SAVE_REFRESH;
                break;
            case SAVE_REFRESH:
                RefreshSlotsAfterSave();
                break;
            case SAVE_SETTLE_BEGIN:
                g_McActionTimer = 5;
                g_McActionState = SAVE_SETTLE_DELAY;
                break;
            case SAVE_SETTLE_DELAY:
                if (--g_McActionTimer == 0) {
                    g_McSettleTicks = 0;
                    g_McActionState = SAVE_SETTLE;
                }
                break;
            case SAVE_SETTLE:
                if (PollMemoryCardStatus(0, 0) == CARD_READY && ++g_McSettleTicks >= 4) {
                    g_McActionState = SAVE_SHOW_RESULT;
                }
                break;
            case SAVE_SHOW_RESULT:
                if (g_McActionOk != 0) {
                    g_McMenuPhase = MC_PROMPT_SAVE_OK;
                } else {
                    g_McMenuPhase = MC_PROMPT_CARD_ERROR;
                }
                g_McActionTimer = 60;
                g_McActionBusy = 0;
                g_McActionState = SAVE_RESULT_DELAY;
                break;
            case SAVE_RESULT_DELAY:
                if (--g_McActionTimer == 0) {
                    g_McMenuPage = PAGE_MENU;
                    g_McActionState = SLOT_CHOOSE;
                    g_McMenuRowCursor = g_McMenuRowCount - 1;
                }
                break;
            case SAVE_CARD_FULL:
                g_McMenuPhase = MC_PROMPT_CARD_FULL;
                if (PollMenuConfirmInput() || PollMenuBackInput()) {
                    g_McMenuPage = PAGE_MENU;
                    g_McActionState = SLOT_CHOOSE;
                }
                break;

            case LOAD_BEGIN:
                g_McMenuSubState = REPORT_LOADING;
                g_McActionTimer = 5;
                g_McActionState = LOAD_BEGIN_DELAY;
                break;
            case LOAD_BEGIN_DELAY:
                if (--g_McActionTimer == 0) {
                    g_McActionState = LOAD_SHOW_ACCESSING;
                }
                break;
            case LOAD_SHOW_ACCESSING:
                g_McMenuPhase = MC_PROMPT_ACCESSING;
                g_McActionBusy = 1;
                g_McActionTimer = 15;
                g_McActionState = LOAD_DELAY;
                break;
            case LOAD_DELAY:
                if (--g_McActionTimer == 0) {
                    g_McActionState = LOAD_READ;
                }
                break;
            case LOAD_READ: {
                s32 *slotCursor = &g_McSlotCursor;
                /* MATCHING: without the pin the slot is read one instruction later. */
                register s32 value asm("$3");

                g_McActionResult = LoadMemoryCardSaveSlot(*slotCursor, &g_McSaveHeaders[*slotCursor]);
                if (g_McActionResult != 0) {
                    value = *slotCursor;
                    g_McActionOk = 1;
                    g_McMenuSubState = REPORT_LOADED;
                    g_McLastSlot = value;
                } else {
                    g_McActionOk = 1;
                    g_McMenuSubState = REPORT_LOAD_FAILED;
                }
                g_McActionTimer = 60;
                value = GameMenuLoadPhase;
                g_McSavedLoadPhase = value;
                g_McActionState = LOAD_SETTLE_BEGIN;
                break;
            }
            case LOAD_SETTLE_BEGIN:
                g_McActionTimer = 5;
                g_McActionState = LOAD_SETTLE_DELAY;
                break;
            case LOAD_SETTLE_DELAY:
                if (--g_McActionTimer == 0) {
                    g_McSettleTicks = 0;
                    g_McActionState = LOAD_SETTLE;
                }
                break;
            case LOAD_SETTLE:
                if (PollMemoryCardStatus(0, 0) == CARD_READY && ++g_McSettleTicks >= 4) {
                    g_McActionState = LOAD_SHOW_RESULT;
                }
                break;
            case LOAD_SHOW_RESULT:
                if (g_McActionOk != 0) {
                    g_McMenuPhase = MC_PROMPT_LOAD_OK;
                } else {
                    g_McMenuPhase = MC_PROMPT_CARD_ERROR;
                }
                g_McActionTimer = 60;
                g_McActionBusy = 0;
                g_McActionState = LOAD_RESULT_DELAY;
                break;
            case LOAD_RESULT_DELAY:
                if (--g_McActionTimer == 0) {
                    g_McMenuPage = PAGE_MENU;
                    g_McActionState = SLOT_CHOOSE;
                    g_McMenuRowCursor = g_McMenuRowCount - 1;
                }
                break;
            case LOAD_NO_FILE:
                g_McMenuPhase = MC_PROMPT_NO_FILE;
                if (PollMenuConfirmInput() || PollMenuBackInput()) {
                    g_McMenuPage = PAGE_MENU;
                    g_McActionState = SLOT_CHOOSE;
                }
                break;
            }
            break;

        default:
            g_McMenuPage = PAGE_MENU;
            g_McSlotCursor = 0;
            g_McActionState = SLOT_CHOOSE;
            g_McActionBusy = 0;
            g_McActionResult = 0;
            g_McConfirmChoice = 0;
            g_McActionTimer = 0;
            g_McMenuRowCursor = g_McMenuRowCount - 1;
            break;
        }
        FinishReadyCard();
        break;

    case CARD_CHANGED:
        UpdateChangedCard(fadeBusy);
        break;

    case CARD_MISSING:
        g_McMenuSubState = REPORT_NO_CARD;
        g_McMenuPhase = MC_PROMPT_NO_CARD;
        g_McActionBusy = 0;
        switch (g_McActionState) {
        case NO_CARD_CLEAR:
            g_McActionTimer = 5;
            g_McSlotUsedMask = 0;
            ClearSaveHeaderRows(g_McSaveHeaders);
            g_McLastSlot = 0;
            g_McActionState = NO_CARD_DELAY;
            break;
        case NO_CARD_DELAY:
            if (--g_McActionTimer == 0) {
                g_McActionState = NO_CARD_MENU;
            }
            break;
        case NO_CARD_MENU:
            switch (g_McMenuPage) {
            case PAGE_MENU: {
                s32 *rowCursor = &g_McMenuRowCursor;

                AdjustMenuSelectionHorizontal(rowCursor, 0, g_McMenuRowCount - 1);
                if (PollMenuConfirmInput()) {
                    if (*rowCursor == g_McMenuRowCount - 1) {
                        if (!fadeBusy) {
                            g_McActionState = 0;
                            PlaySoundCue(2);
                            StartMenuExitFade();
                        }
                    } else {
                        PlaySoundCue(5);
                    }
                } else if ((g_PadPressed & PAD_CANCEL) && !fadeBusy) {
                    g_McActionState = 0;
                    PlaySoundCue(3);
                    StartMenuExitFade();
                }
                break;
            }
            case PAGE_SLOTS:
                if ((g_PadPressed & PAD_CANCEL) && !fadeBusy) {
                    PlaySoundCue(3);
                    StartMenuExitFade();
                }
                break;
            }
            break;
        }
        FinishMissingCard();
        break;

    case CARD_UNFORMATTED:
        switch (g_McMenuPage) {
        case PAGE_MENU: {
            s32 *rowCursor = &g_McMenuRowCursor;

            g_McMenuSubState = REPORT_UNFORMATTED;
            g_McMenuPhase = MC_PROMPT_NONE;
            AdjustMenuSelectionHorizontal(rowCursor, 0, g_McMenuRowCount - 1);
            if (g_PadPressed & PAD_CONFIRM) {
                if (*rowCursor == 0) {
                    PlaySoundCue(2);
                    g_McMenuPage = PAGE_SLOTS;
                    g_McConfirmChoice = 0;
                    g_McSaveMode = *rowCursor;
                } else if (*rowCursor == g_McMenuRowCount - 1) {
                    if (!fadeBusy) {
                        PlaySoundCue(2);
                        g_McActionBusy = 0;
                        StartMenuExitFade();
                    }
                } else {
                    PlaySoundCue(5);
                    g_McMenuPage = PAGE_SLOTS;
                    g_McSaveMode = *rowCursor;
                }
            } else if ((g_PadPressed & PAD_CANCEL) && !fadeBusy) {
                PlaySoundCue(3);
                g_McActionBusy = 0;
                StartMenuExitFade();
            }
            break;
        }
        case PAGE_SLOTS:
            switch (g_McActionState) {
            case FORMAT_NEW_CARD:
                ShowNewCard();
                break;
            case FORMAT_CONFIRM:
                ConfirmFormat();
                break;
            case FORMAT_BEGIN:
                g_McActionBusy = 1;
                g_McActionTimer = 20;
                g_McActionState = FORMAT_DELAY;
                break;
            case FORMAT_DELAY:
                if (--g_McActionTimer == 0) {
                    g_McActionState = FORMAT_RUN;
                }
                break;
            case FORMAT_RUN:
                g_McActionResult = FormatMemoryCard(0, 0);
                if (g_McActionResult == 1) {
                    g_McActionState = FORMAT_SHOW_RESULT;
                    g_McActionTimer = 60;
                } else {
                    g_McActionState = FORMAT_FAILED;
                }
                break;
            case FORMAT_SHOW_RESULT:
                g_McMenuPhase = MC_PROMPT_FORMAT_OK;
                if (--g_McActionTimer == 0) {
                    g_McActionBusy = 0;
                    g_McActionState = FORMAT_WAIT_EXIT;
                }
                break;
            case FORMAT_WAIT_EXIT:
                WaitForFormatExit(fadeBusy);
                break;
            case FORMAT_FAILED:
                g_McMenuSubState = REPORT_FORMAT_FAILED;
                g_McMenuPhase = MC_PROMPT_CARD_ERROR;
                g_McActionBusy = 0;
                if (PollMenuConfirmInput() || PollMenuBackInput()) {
                    g_McActionState = 0;
                }
                break;
            }
            break;
        }
        FinishUnformattedCard();
        break;

    case CARD_ERROR:
    default:
        UpdateFailedCard(fadeBusy);
        break;
    }

draw:
    if (g_McDrawEnabled != 0) {
        DrawMemoryCardScreen(g_McMenuPage, g_McFromLoadMenu, g_McMenuRowCursor, g_McSlotCursor);
        if (g_McMenuPhase != MC_PROMPT_NONE) {
            DrawMemoryCardMessage(g_McMenuPhase - 1);
        }
        DrawMemoryCardSaveRows(g_McSlotUsedMask, g_McSaveHeaders);
    }
}
