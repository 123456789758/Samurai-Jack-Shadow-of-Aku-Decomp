#include <dolphin.h>
#include <dolphin/dvd.h>

#include "__dvd.h"

static void (*FatalFunc)();

// April 2003 message texts (the 2004 SDK reworded them)
const char* Japanese =
    "\n"
    "\n"
    "\n"
    "\x83G\x83\x89\x81[\x82\xAA\x94\xAD\x90\xB6\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81""B\n"
    "\n"
    "\x96{\x91\xCC\x82\xCC\x83p\x83\x8F\x81[\x83{\x83^\x83\x93\x82\xF0\x89\x9F\x82\xB5\x82\xC4\x93""d\x8C\xB9\x82\xF0OFF\x82\xC9\x82\xB5\x81""A\n"
    "\x96{\x91\xCC\x82\xCC\x8E\xE6\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xCC\x8Ew\x8E\xA6\x82\xC9\x8F]\x82\xC1\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81""B";

const char* English =
    "\n"
    "\n"
    "\n"
    "An error has occurred.\n"
    "Turn the power off and refer to the\n"
    "Nintendo GameCube Instruction Booklet\n"
    "for further instructions.";

const char* const Europe[6] = {
    "\n"
    "\n"
    "\n"
    "An error has occurred.\n"
    "Turn the power off and refer to the\n"
    "Nintendo GameCube\x99 Instruction Booklet\n"
    "for further instructions.",
    "\n"
    "\n"
    "\n"
    "Ein Fehler ist aufgetreten.\n"
    "Bitte schalten Sie den NINTENDO GAMECUBE\n"
    "aus und lesen Sie die Bedienungsanleitung,\n"
    "um weitere Informationen zu erhalten.",
    "\n"
    "\n"
    "\n"
    "Une erreur est survenue.\n"
    "Eteignez la console et r\xE9""f\xE9rez-vous au\n"
    "manuel d'instructions NINTENDO GAMECUBE\n"
    "pour de plus amples informations.",
    "\n"
    "\n"
    "\n"
    "Se ha producido un error.\n"
    "Apaga la consola y consulta el manual\n"
    "de instrucciones de NINTENDO GAMECUBE\n"
    "para obtener m\xE1s informaci\xF3n.",
    "\n"
    "\n"
    "\n"
    "Si \xE8 verificato un errore.\n"
    "Spegni (OFF) e controlla il manuale\n"
    "d'istruzioni del NINTENDO GAMECUBE\n"
    "per ulteriori indicazioni.",
    "\n"
    "\n"
    "\n"
    "Er is een fout opgetreden.\n"
    "Zet de NINTENDO GAMECUBE uit en\n"
    "raadpleeg de handleiding van de\n"
    "Nintendo GameCube voor nadere\n"
    "instructies."
};

static void ShowMessage(void) {
    const char* message;
    GXColor bg = {0x00, 0x00, 0x00, 0x00};
    GXColor fg = {0xFF, 0xFF, 0xFF, 0x00};

    if (VIGetTvFormat() == VI_NTSC) {
        if (OSGetFontEncode() == OS_FONT_ENCODE_SJIS) {
            message = Japanese;
        } else {
            message = English;
        }
    } else {
        message = Europe[OSGetLanguage()];
    }

    OSFatal(fg, bg, message);
}

int DVDSetAutoFatalMessaging(BOOL enable) {
    BOOL enabled;
    int prev;

    enabled = OSDisableInterrupts();

    prev = FatalFunc ? 1 : 0;
    FatalFunc = enable ? ShowMessage : NULL;

    OSRestoreInterrupts(enabled);
    return prev;
}

void __DVDPrintFatalMessage(void) {
    if (FatalFunc) {
        FatalFunc();
    }
}
