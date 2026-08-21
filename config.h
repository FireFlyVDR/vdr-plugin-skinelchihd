/*
 * config.h: Setup and configuration file handling
 *
 * See the main source file 'skinelchihd.c' for copyright information and
 * how to reach the author.
 *
 * $Id$
 */

#ifndef __ELCHIHD_CONFIG_H
#define __ELCHIHD_CONFIG_H

#include <vdr/themes.h>
#include <vdr/config.h>

#define EPGIMGFRAME_FRAME 0
#define EPGIMGFRAME_SHADOW 1
#define EPGIMGFRAME_RAISED 2
#define EPGIMGFRAME_POLAROID 3
#define EPGIMGFRAME_NONE 4

class cSkinElchiHDConfig
{
private:
   cString logoBaseDir;
   cString epgimageDir;

public:
   cSkinElchiHDConfig(void);
   ~cSkinElchiHDConfig();
   bool SetupParse(const char *Name, const char *Value);
   void SetLogoBaseDir(const char *dir);
   const char *GetLogoBaseDir(void) { return *logoBaseDir; }
   void SetEpgImageDir(const char *dir);
   const char *GetEpgImageDir(void) { return *epgimageDir; }

   // general settings
   int useScrolling;
   int useJustifiedText;;
   int showTimer;
   int GraphicalProgressbar;
   int EpgShowRemoteTimers;

   // Recordings
   int showRecErrors;
   int showRecNumErrors;
   int showRecHD;

   // Recordings and EPG
   int EpgImageSize;
   int EpgImageDisplayTime;
   int EpgImageEventIdOnly;
   int EpgImageFrame;
   int showRecDetails;
   int showEPGDetails;
   int showVideoInfo;

   // Channel Display
   int showLogo;
   int LogoSVGFirst;
   int LogoMessages;
   int showSignalBars;
   int showAudioInfo;
   int showRecInfo;
   int ShowRemoteTimers;
};


extern cSkinElchiHDConfig ElchiConfig;

extern cTheme Theme;

THEME_CLR(Theme, clrBackground,             0x77000066);
THEME_CLR(Theme, clrButtonRedFg,            0xFFFCFCFC);
THEME_CLR(Theme, clrButtonRedBg,            0xCCCC1111);
THEME_CLR(Theme, clrButtonGreenFg,          0xFF000000);
THEME_CLR(Theme, clrButtonGreenBg,          0xCC22BB22);
THEME_CLR(Theme, clrButtonYellowFg,         0xFF000000);
THEME_CLR(Theme, clrButtonYellowBg,         0xCCEEEE22);
THEME_CLR(Theme, clrButtonBlueFg,           0xFFFCFCFC);
THEME_CLR(Theme, clrButtonBlueBg,           0xCC2233CC);
THEME_CLR(Theme, clrMessageStatusFg,        0xFF000000);
THEME_CLR(Theme, clrMessageStatusBg,        0xCC2BA7F1);
THEME_CLR(Theme, clrMessageInfoFg,          0xFF000000);
THEME_CLR(Theme, clrMessageInfoBg,          0xCC22BB22);
THEME_CLR(Theme, clrMessageWarningFg,       0xFF000000);
THEME_CLR(Theme, clrMessageWarningBg,       0xFFFCC024);
THEME_CLR(Theme, clrMessageErrorFg,         0xFFFCFCFC);
THEME_CLR(Theme, clrMessageErrorBg,         0xFFFC1414);
THEME_CLR(Theme, clrVolumePrompt,           0xFFFCFCFC);
THEME_CLR(Theme, clrVolumeBarLower,         0xFFFC024);
THEME_CLR(Theme, clrVolumeBarUpper,         0xFF808080);
THEME_CLR(Theme, clrVolumeSymbolVolumeFg,   0xFFFCC024);
THEME_CLR(Theme, clrChannelNameFg,          0xFFFCFCFC);
THEME_CLR(Theme, clrChannelNameBg,          0xCC2BA7F1);
THEME_CLR(Theme, clrChannelDateFg,          0xFF000000);
THEME_CLR(Theme, clrChannelDateBg,          0xFFFCFCFC);
THEME_CLR(Theme, clrChannelEpgTimeFg,       0xFFDDDDDD);
THEME_CLR(Theme, clrChannelEpgTimeBg,       0xAABB0000);
THEME_CLR(Theme, clrChannelEpgTitleFg,      0xFF00FCFC);
THEME_CLR(Theme, clrChannelEpgTitleBg,      0x88000000);
THEME_CLR(Theme, clrChannelEpgShortText,    0xFFFCC024);
THEME_CLR(Theme, clrChannelLogoBg,          0xFFFCFCFC);
THEME_CLR(Theme, clrChannelSymbolOn,        0xFFFCC024);
THEME_CLR(Theme, clrChannelSymbolOff,       0x77777777);
THEME_CLR(Theme, clrChannelTimebarSeen,     0xFFFCC024);
THEME_CLR(Theme, clrChannelTimebarRest,     0x7F000000);
THEME_CLR(Theme, clrSymbolRecFg,            0xFFFCFCFC);
THEME_CLR(Theme, clrSymbolRecBg,            0xFFFC1414);
THEME_CLR(Theme, clrProgressBarLower,       0xFFFCC024);
THEME_CLR(Theme, clrProgressBarUpper,       0x77000066);
THEME_CLR(Theme, clrMenuTitleFg,            0xFF000000);
THEME_CLR(Theme, clrMenuTitleBg,            0xCC2BA7F1);
THEME_CLR(Theme, clrMenuDate,               0xFF000000);
THEME_CLR(Theme, clrMenuItemCurrentFg,      0xFF000000);
THEME_CLR(Theme, clrMenuItemCurrentBg,      0xCC2BA7F1);
THEME_CLR(Theme, clrMenuItemSelectable,     0xFFFCFCFC);
THEME_CLR(Theme, clrMenuItemNonSelectable,  0xFFBBBBBB);
THEME_CLR(Theme, clrMenuEventTime,          0xFFFCFCFC);
THEME_CLR(Theme, clrMenuEventVpsFg,         0xFF000000);
THEME_CLR(Theme, clrMenuEventVpsBg,         0xFFFCFCFC);
THEME_CLR(Theme, clrMenuEventTitle,         0xFFFCC024);
THEME_CLR(Theme, clrMenuEventShortText,     0xFFFCFCFC);
THEME_CLR(Theme, clrMenuEventDescription,   0xFFFCC024);
THEME_CLR(Theme, clrMenuScrollbarShown,     0xFFFCC024);
THEME_CLR(Theme, clrMenuScrollbarTotal,     0xFFFCFCFC);
THEME_CLR(Theme, clrMenuText,               0xFFFCFCFC);
THEME_CLR(Theme, clrReplayTitleFg,          0xFF000000);
THEME_CLR(Theme, clrReplayTitleBg,          0xFFFCFCFC);
THEME_CLR(Theme, clrReplayCurrent,          0xFFFCFCFC);
THEME_CLR(Theme, clrReplayTotal,            0xFFFCFCFC);
THEME_CLR(Theme, clrReplayModeJump,         0xFFFCFCFC);
THEME_CLR(Theme, clrReplayProgressSeen,     0xFF22BB22);
THEME_CLR(Theme, clrReplayProgressRest,     0xFFFCFCFC);
THEME_CLR(Theme, clrReplayProgressSelected, 0xFFCC1111);
THEME_CLR(Theme, clrReplayProgressMark,     0xFF000000);
THEME_CLR(Theme, clrReplayProgressError,    0xFF000000);
THEME_CLR(Theme, clrReplayProgressCurrent,  0xFFCC1111);
THEME_CLR(Theme, clrReplaySymbolOn,         0xFFFCC024);
THEME_CLR(Theme, clrReplaySymbolOff,        0x77777777);

#endif //__ELCHIHD_CONFIG_H
