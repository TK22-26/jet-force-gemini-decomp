// RunLink resolves these imports on load. Keep the original header prototypes.
#define amSndPlay rl_amSndPlay
#define mainTitlePageInit rl_mainTitlePageInit
#define fontUseFont rl_fontUseFont
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define frontgfx rl_frontgfx

#include "common.h"
#include "audio.h"
#include "font.h"
#include "main.h"

#define CREDIT_LINES 5

// Credits script commands. Any page count follows CREDITS_PAGE.
#define CREDITS_PAGE -1    // Line count, then the time to show them
#define CREDITS_HOLD -2    // Line to keep on screen
#define CREDITS_RELEASE -3 // Line to send away
#define CREDITS_END -4

/* Size: 0x0C bytes */
typedef struct CreditLine {
    /* 0x00 */ char *text;
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 x;
    /* 0x08 */ s16 y;
    /* 0x0A */ s8 held;
} CreditLine;

extern Gfx *frontgfx;

void mainTitlePageInit(void);

char *gCreditsText[] = {
    "CREDITS",
#ifdef VERSION_jpn
    "Star Twins Team",
#else
    "Jet Force Gemini Team",
#endif
    "R. Beanland",
    "P. Cunningham",
    "N. Gallagher",
    "S. Hall",
    "N. Hutchinson",
    "A. Innes",
    "A. Lindsay",
    "L. Loveday",
    "S. Mcfarlane",
    "P. Mountain",
    "L. Musgrave",
#ifdef VERSION_pal
    "B. Oggybrush",
#endif
    "J. Pegg",
    "B. Smyth",
    "M. Wakeley",
#ifndef VERSION_pal
    " ",
#endif
    "Character Voices",
    "N. Gallagher",
    "A. Lindsay",
    "E. Fischer",
#ifdef VERSION_jpn
    "Technical Support",
#else
    "Rare Technical Support",
#endif
    "P. Cox",
    "D. Crouch",
    "M. Green",
    "P. Mikell",
#ifdef VERSION_jpn
    "Quality Assurance",
#else
    "Rare Quality Assurance",
#endif
    "H. Ward",
    "A. Munton",
    "M. Carter",
    "L. Munton",
    "G. Phelps",
    "G. Price",
    "J. Silke",
    "G. Stevenson",
    "D. Wong",
    "Thanks To",
    "D. Murphy",
    "M. Edmonds",
    "M. Betteridge",
    "M. Currington",
    "R. Harrison",
    "C. Seavor",
    "Rare USA",
    "E. Hochberg",
    "K. Coll",
    "S. Hochberg",
    "J. Rogowski",
    "NOA Thanks To",
    "M. Fukuda",
    "K. Lobb",
    "M. Kelbaugh",
    "R. Johnson",
    "J. Kalles",
    "C. Needham",
    "P. Taylor",
    "S. Egan",
    "H. Alexander",
    "M. Forrest",
    "M. Leslie",
    "C. Burgin",
    "K. Ando",
    "NOA Tree House",
#ifdef VERSION_jpn
    "NCL Thanks To",
#else
    "NCL Thank You's",
#endif
    "K. Terasaki",
    "M. Goto",
#ifdef VERSION_jpn
    "K. Miki",
    "N. Kawano",
    "Y. Sakai",
    "M. Oshio",
    "Super Mario Club",
#else
    "H. Yamada",
    "Super Mario Club",
    "NOE Thank You's",
    "H. Uesugi",
    "Y. Edasawa",
#endif
#ifdef VERSION_pal
    "M. Auer",
    "J. Bardakoff",
    "J. Fleury",
    "A. Greppi",
    "C. Montilla",
    "K. Zeh",
    "A. Fey",
    "P. Thieret",
    "NOE Product Testing Team",
#endif
    "Production Manager",
    "S. Farmer",
    "Special Thanks To",
    "J. Hochberg",
    "H. Yamauchi",
    "M. Arakawa",
    "H. Lincoln",
    "Producer",
    "C. Stamper",
    "",
    "Executive Producer",
    "T. Stamper",
    "",
    NULL,
};

s16 gCreditsScript[] = {
    CREDITS_PAGE, 1, 180,
    CREDITS_PAGE, 4, 180,
    CREDITS_HOLD, 0,
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_RELEASE, 0,
    CREDITS_PAGE, 4, 180,
    CREDITS_PAGE, 5, 180,
    CREDITS_PAGE, 4, 180,
    CREDITS_HOLD, 0,
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_RELEASE, 0,
    CREDITS_PAGE, 4, 180,
    CREDITS_HOLD, 0,
    CREDITS_PAGE, 3, 180,
    CREDITS_RELEASE, 0,
    CREDITS_PAGE, 5, 180,
    CREDITS_PAGE, 4, 180,
    CREDITS_HOLD, 0,
#ifdef VERSION_jpn
    CREDITS_PAGE, 4, 180,
    CREDITS_PAGE, 4, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_RELEASE, 0,
    CREDITS_PAGE, 4, 180,
    CREDITS_HOLD, 0,
    CREDITS_PAGE, 4, 180,
    CREDITS_RELEASE, 0,
#else
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 2, 180,
    CREDITS_RELEASE, 0,
    CREDITS_PAGE, 5, 180,
#ifdef VERSION_pal
    CREDITS_PAGE, 4, 180,
    CREDITS_HOLD, 0,
    CREDITS_PAGE, 4, 180,
    CREDITS_PAGE, 4, 180,
    CREDITS_RELEASE, 0,
#else
    CREDITS_PAGE, 3, 180,
#endif
#endif
    CREDITS_PAGE, 2, 180,
    CREDITS_PAGE, 5, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_PAGE, 3, 180,
    CREDITS_END,
};

// Even lines slide in from the left and odd lines from the right.
s16 gCreditsStartX[2] = { -60, 380 };
s16 gCreditsY[CREDIT_LINES] = { 60, 90, 120, 150, 180 };

CreditLine gCreditLines[CREDIT_LINES];
s16 gCreditsTimer;
s16 *gCreditsCommand;
s16 gCreditsTextIndex;
s16 gCreditsFinished;
s8 gCreditsLeaving;

void frontCreditsInit(void) {
    CreditLine *line;
    s32 i;

    line = gCreditLines;
    for (i = 0; i < CREDIT_LINES; line++, i++) {
        line->timer = 0;
        line->held = FALSE;
        line->x = gCreditsStartX[i & 1];
        line->y = gCreditsY[i];
        line->text = NULL;
    }
    gCreditsTimer = 0;
    gCreditsTextIndex = 0;
    gCreditsFinished = FALSE;
    gCreditsCommand = gCreditsScript;
    gCreditsLeaving = FALSE;
}

void frontCredits(s32 updateRate) {
    CreditLine *line;
    s32 i;
    s32 idle;

    idle = TRUE;
    for (i = 0, line = gCreditLines; i < CREDIT_LINES; i++, line++) {
        if (line->text != NULL) {
            if (line->timer > 0) {
                if (!line->held) {
                    line->timer -= updateRate;
                    idle = FALSE;
                }
                if (i & 1) {
                    line->x -= updateRate * 8;
                    if (line->x < 160) {
                        line->x = 160;
                    }
                } else {
                    line->x += updateRate * 8;
                    if (line->x > 160) {
                        line->x = 160;
                    }
                }
            } else if (!line->held) {
                if (i & 1) {
                    line->x += updateRate * 8;
                    if (line->x > 380) {
                        line->x = 380;
                        line->text = NULL;
                    } else {
                        idle = FALSE;
                    }
                } else {
                    line->x -= updateRate * 8;
                    if (line->x < -60) {
                        line->x = -60;
                        line->text = NULL;
                    } else {
                        idle = FALSE;
                    }
                }
            }
        }
    }

    if (!gCreditsFinished) {
        gCreditsTimer -= updateRate;
        if (gCreditsTimer <= 0) {
            switch (*gCreditsCommand) {
                case CREDITS_PAGE:
                    if (idle) {
                        amSndPlay(452, NULL);
                        gCreditsLeaving = FALSE;
                        gCreditsCommand++;
                        i = *gCreditsCommand++;
                        gCreditsTimer = *gCreditsCommand++;
                        for (line = gCreditLines; i != 0; line++) {
                            if (line->text == NULL) {
                                line->text = gCreditsText[gCreditsTextIndex++];
                                line->timer = gCreditsTimer;
                                i--;
                            }
                        }
                        while (*gCreditsCommand == CREDITS_HOLD) {
                            gCreditsCommand++;
                            gCreditLines[*gCreditsCommand++].held = TRUE;
                        }
                    } else if (!gCreditsLeaving) {
                        amSndPlay(452, NULL);
                        gCreditsLeaving = TRUE;
                    }
                    break;
                case CREDITS_RELEASE:
                    gCreditsCommand++;
                    gCreditLines[*gCreditsCommand].held = FALSE;
                    gCreditLines[*gCreditsCommand++].timer = 0;
                    break;
                case CREDITS_END:
                    gCreditsFinished = TRUE;
                    mainTitlePageInit();
                    break;
            }
        }
    }

    if (!gCreditsFinished) {
        fontUseFont(FONT_LARGE);
        for (i = 0, line = gCreditLines; i < CREDIT_LINES; i++, line++) {
            if (line->text != NULL) {
                fontColour(0, 0, 0, 255, 255);
                fontPrintXY(&frontgfx, line->x, line->y, line->text, ALIGN_MIDDLE_CENTER);
                fontColour(255, 255, 255, 255, 255);
                fontPrintXY(&frontgfx, line->x + 1, line->y + 1, line->text, ALIGN_MIDDLE_CENTER);
            }
        }
    }
}
