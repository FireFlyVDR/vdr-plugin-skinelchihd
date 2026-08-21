/*
 * config.c: Setup and configuration file handling
 *
 * See the main source file 'skinelchihd.c' for copyright information and
 * how to reach the author.
 *
 * $Id$
 */

#include "common.h"
#include "config.h"

cSkinElchiHDConfig ElchiConfig;

cTheme Theme;

// --- cSkinElchiHDConfig ----------------------------------------------------------
cSkinElchiHDConfig::cSkinElchiHDConfig(void)
{  // general settings
   useScrolling = 1;
   useJustifiedText = 0;
   showTimer = 0;
   GraphicalProgressbar = 1;
   EpgShowRemoteTimers = 1;

   // Recordings
   showRecErrors = 1;
   showRecNumErrors = 0;
   showRecHD = 1;

   // Recordings and EPG
   EpgImageSize = 3;
   EpgImageDisplayTime = 3;
   EpgImageEventIdOnly = 0;
   EpgImageFrame = EPGIMGFRAME_FRAME;
   showRecDetails = 1;
   showEPGDetails = 0;
   showVideoInfo = 0;

   // Channel Display
   showLogo = 1;
   LogoSVGFirst = 0;
   LogoMessages = 0;
   showSignalBars = 1;
   showAudioInfo = 1;
   showRecInfo = 0;
   ShowRemoteTimers = 1;
}

cSkinElchiHDConfig::~cSkinElchiHDConfig()
{
}

void cSkinElchiHDConfig::SetLogoBaseDir(const char *dir)
{
   if (dir) {
      logoBaseDir = dir;
      DSYSLOG("skinElchiHD: setting logoBaseDir to '%s'", *logoBaseDir)
   }
}


void cSkinElchiHDConfig::SetEpgImageDir(const char *dir)
{
   if (dir) {
      epgimageDir = dir;
      DSYSLOG("skinelchiHD: setting epgimageDir to '%s'", *epgimageDir)
   }
}

bool cSkinElchiHDConfig::SetupParse(const char *Name, const char *Value)
{
   // general settings
   if      (strcmp(Name, "useScrolling") == 0)                 useScrolling = atoi(Value);
   else if (strcmp(Name, "useJustifiedText") == 0)             useJustifiedText = atoi(Value);
   else if (strcmp(Name, "showTimer") == 0)                    showTimer = atoi(Value);
   else if (strcmp(Name, "GraphicalProgressbar") == 0)         GraphicalProgressbar = atoi(Value);
   else if (strcmp(Name, "EpgShowRemoteTimers") == 0)          EpgShowRemoteTimers = atoi(Value);

   // Recordings
   else if (strcmp(Name, "showRecErrors") == 0)                showRecErrors = atoi(Value);
   else if (strcmp(Name, "showRecNumErrors") == 0)             showRecNumErrors = atoi(Value);
   else if (strcmp(Name, "showRecHD") == 0)                    showRecHD = atoi(Value);

   // Recordings and EPG
   else if (strcmp(Name, "EpgImageSize") == 0)                 EpgImageSize = atoi(Value);
   else if (strcmp(Name, "EpgImageDisplayTime") == 0)          EpgImageDisplayTime = atoi(Value);
   else if (strcmp(Name, "EpgImageEventIdOnly") == 0)          EpgImageEventIdOnly = atoi(Value);
   else if (strcmp(Name, "EpgImageFrame") == 0)                EpgImageFrame = atoi(Value);
   else if (strcmp(Name, "showRecDetails") == 0)               showRecDetails = atoi(Value);
   else if (strcmp(Name, "showEPGDetails") == 0)               showEPGDetails = atoi(Value);
   else if (strcmp(Name, "showVideoInfo") == 0)                showVideoInfo = atoi(Value);

   // Channel Display
   else if (strcmp(Name, "showLogo") == 0)                     showLogo = atoi(Value);
   else if (strcmp(Name, "LogoSVGFirst") == 0)                 LogoSVGFirst = atoi(Value);
   else if (strcmp(Name, "LogoMessages") == 0)                 LogoMessages = atoi(Value);
   else if (strcmp(Name, "showSignalBars") == 0)               showSignalBars = atoi(Value);
   else if (strcmp(Name, "showAudioInfo") == 0)                showAudioInfo = atoi(Value);
   else if (strcmp(Name, "showRecInfo") == 0)                  showRecInfo = atoi(Value);
   else if (strcmp(Name, "ShowRemoteTimers") == 0)             ShowRemoteTimers = atoi(Value);
   else
      return false;

   return true;
}
