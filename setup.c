/*
 * setup.c: Setup and configuration file handling
 *
 * See the main source file 'skinelchihd.c' for copyright information and
 * how to reach the author.
 *
 * $Id$
 */

#include <vdr/themes.h>
#include <vdr/device.h>
#include <vdr/menuitems.h>
#include "common.h"
#include "config.h"
#include "setup.h"
#define NUM_ELEMENTS(A) (sizeof(A) / sizeof(A[0]))

extern const char *OSDSKIN;

extern cSkinElchiHDConfig ElchiConfig;

// --- cSkinElchiHDSetup ------------------------------------------------------
cSkinElchiHDSetup::cSkinElchiHDSetup(void)
{
   tmpElchiConfig = ElchiConfig;
   oldepgimagesize = tmpElchiConfig.EpgImageSize;
   oldshowRecErrors = tmpElchiConfig.showRecErrors;
   oldshowLogo = tmpElchiConfig.showLogo;

   EpgImageSizeItems[0] = tr("don't show");
   EpgImageSizeItems[1] = tr("small");
   EpgImageSizeItems[2] = tr("medium");
   EpgImageSizeItems[3] = tr("large");
   EpgImageSizeItems[4] = tr("extra large");
   EpgImageSizeItems[5] = tr("huge");

   EpgImageFrameItems[0] = tr("Frame");
   EpgImageFrameItems[1] = tr("Shadow");
   EpgImageFrameItems[2] = tr("raised");
   EpgImageFrameItems[3] = tr("Polaroid-like");
   EpgImageFrameItems[4] = tr("none");

   VideoFormatItems[0]  = trVDR("none");
   VideoFormatItems[1]  = tr("format");
   VideoFormatItems[2]  = tr("size and format");

   TimerCheckItems[0] = trVDR("none");
   TimerCheckItems[1] = tr("Next recording");
   TimerCheckItems[2] = tr("Timer-Conflict");
   TimerCheckItems[3] = tr("all");

   ErrorWarningItems[0] = trVDR("none");
   ErrorWarningItems[1] = tr("only uncut recordings");
   ErrorWarningItems[2] = tr("all recordings");

   EpgDetails[0]   = trVDR("EPG");
   EpgDetails[1]   = tr("EPG + Details");
   EpgDetails[2]   = tr("EPG + Details + Genre and Parental Rating");

   EpgImageSearch[0] = tr("channel ID + event ID");
   EpgImageSearch[1] = tr("event ID only");

   RecInfoItems[0] = trVDR("no");
   RecInfoItems[1] = tr("only when recording");
   RecInfoItems[2] = tr("always");

   ShowLogoItems[0] = trVDR("no");
   ShowLogoItems[1] = tr("normal size");
   ShowLogoItems[2] = tr("large size");

   LogoTypeItems[0] = "SVG, PNG";
   LogoTypeItems[1] = "PNG, SVG";

   Setup();
}

cSkinElchiHDSetup::~cSkinElchiHDSetup()
{
}

void cSkinElchiHDSetup::Setup(void)
{
   Add(new cOsdItem(*cString::sprintf("--- %s ---", tr("General")), osUnknown, false));
   // general settings
   Add(new cMenuEditBoolItem(tr("scroll text"), &tmpElchiConfig.useScrolling));
   Add(new cMenuEditBoolItem(tr("justified text"), &tmpElchiConfig.useJustifiedText));
   Add(new cMenuEditStraItem(tr("show timer and conflict in menu"), &tmpElchiConfig.showTimer, NUM_ELEMENTS(TimerCheckItems), TimerCheckItems));
   Add(new cMenuEditBoolItem(tr("use graphical progressbar"), &tmpElchiConfig.GraphicalProgressbar));
   Add(new cMenuEditBoolItem(tr("show remote timers in EPG"), &tmpElchiConfig.EpgShowRemoteTimers));

   // Recordings
   Add(new cOsdItem(*cString::sprintf("--- %s ---", trVDR("Recordings")), osUnknown, false));
#if defined(APIVERSNUM) && APIVERSNUM >= 20506
   Add(new cMenuEditStraItem(tr("show warning if recording has errors"), &tmpElchiConfig.showRecErrors, NUM_ELEMENTS(ErrorWarningItems), ErrorWarningItems));
   if (tmpElchiConfig.showRecErrors > 0) {
      // TRANSLATORS: note the two leading spaces
      Add(new cMenuEditIntItem(tr("  show warning only if recording errors are more than"), &tmpElchiConfig.showRecNumErrors, 0, 10));
   }
#endif
   Add(new cMenuEditBoolItem(tr("show logo if recording is HD/UHD"), &tmpElchiConfig.showRecHD));

   // Recordings and EPG
   Add(new cOsdItem(*cString::sprintf("--- %s & %s ---", trVDR("Recordings"), trVDR("EPG")), osUnknown, false));
   Add(new cMenuEditStraItem(tr("EPG picture size"), &tmpElchiConfig.EpgImageSize, NUM_ELEMENTS(EpgImageSizeItems), EpgImageSizeItems));
   if (tmpElchiConfig.EpgImageSize) {
      // TRANSLATORS: note the two leading spaces
      Add(new cMenuEditIntItem(tr("  display duration of each EPG image [s]"), &tmpElchiConfig.EpgImageDisplayTime, 1, 15));
      // TRANSLATORS: note the two leading spaces
      Add(new cMenuEditStraItem(tr("  search for EPG images with"), &tmpElchiConfig.EpgImageEventIdOnly, NUM_ELEMENTS(EpgImageSearch), EpgImageSearch));
      // TRANSLATORS: note the two leading spaces
      Add(new cMenuEditStraItem(tr("  EPG picture frame"), &tmpElchiConfig.EpgImageFrame, NUM_ELEMENTS(EpgImageFrameItems), EpgImageFrameItems));
   }
   Add(new cMenuEditStraItem(tr("show recording details"), &tmpElchiConfig.showRecDetails, NUM_ELEMENTS(EpgDetails), EpgDetails));
   Add(new cMenuEditStraItem(tr("show EPG details"), &tmpElchiConfig.showEPGDetails, NUM_ELEMENTS(EpgDetails), EpgDetails));
   Add(new cMenuEditStraItem(tr("show video format info (if available)"), &tmpElchiConfig.showVideoInfo, NUM_ELEMENTS(VideoFormatItems), VideoFormatItems));

   // Channel Display
   Add(new cOsdItem(*cString::sprintf("--- %s ---", tr("Channel Display")), osUnknown, false));
   Add(new cMenuEditStraItem(tr("show channel logos"), &tmpElchiConfig.showLogo, NUM_ELEMENTS(ShowLogoItems), ShowLogoItems));
   if (tmpElchiConfig.showLogo > 0) {
#ifndef GRAPHICSMAGICK
      // TRANSLATORS: note the two leading spaces
      Add(new cMenuEditStraItem(tr("  channel logo search sequence"), &tmpElchiConfig.LogoSVGFirst, NUM_ELEMENTS(LogoTypeItems), LogoTypeItems));
#endif
      // TRANSLATORS: note the two leading spaces
      Add(new cMenuEditBoolItem(tr("  write logo messages to syslog"), &tmpElchiConfig.LogoMessages));
   }
   Add(new cMenuEditBoolItem(tr("show signal bars"), &tmpElchiConfig.showSignalBars));
   Add(new cMenuEditBoolItem(tr("show audio Info"), &tmpElchiConfig.showAudioInfo));
   Add(new cMenuEditStraItem(tr("show recording Info"), &tmpElchiConfig.showRecInfo, NUM_ELEMENTS(RecInfoItems), RecInfoItems));
   Add(new cMenuEditBoolItem(tr("show remote timers"), &tmpElchiConfig.ShowRemoteTimers));
}

eOSState cSkinElchiHDSetup::ProcessKey(eKeys Key)
{
   eOSState state = cOsdMenu::ProcessKey(Key);

   if (state == osUnknown) {
      if (Key == kOk) {
         Store();
         state = osBack;
      }
   }
   if (state != osBack && (oldepgimagesize != tmpElchiConfig.EpgImageSize
                        || oldshowRecErrors != tmpElchiConfig.showRecErrors
                        || oldshowLogo != tmpElchiConfig.showLogo))
   {
      oldepgimagesize = tmpElchiConfig.EpgImageSize;
      oldshowRecErrors = tmpElchiConfig.showRecErrors;
      oldshowLogo = tmpElchiConfig.showLogo;
      int oldcurrent = Current();
      Clear();
      Setup();
      SetCurrent(Get(oldcurrent));
      Display();
   }
   return state;
}

void cSkinElchiHDSetup::Store(void)
{
   ElchiConfig = tmpElchiConfig;

   // general settings
   SetupStore("useScrolling", ElchiConfig.useScrolling);
   SetupStore("useJustifiedText", ElchiConfig.useJustifiedText);
   SetupStore("showTimer", ElchiConfig.showTimer);
   SetupStore("GraphicalProgressbar", ElchiConfig.GraphicalProgressbar);
   SetupStore("EpgShowRemoteTimers", ElchiConfig.EpgShowRemoteTimers);

   // Recordings
#if defined(APIVERSNUM) && APIVERSNUM >= 20506
   SetupStore("showRecErrors", ElchiConfig.showRecErrors);
   SetupStore("showRecNumErrors", ElchiConfig.showRecNumErrors);
#endif
   SetupStore("showRecHD", ElchiConfig.showRecHD);

   // Recordings and EPG
   SetupStore("EpgImageSize", ElchiConfig.EpgImageSize);
   SetupStore("EpgImageDisplayTime", ElchiConfig.EpgImageDisplayTime);
   SetupStore("EpgImageEventIdOnly", ElchiConfig.EpgImageEventIdOnly);
   SetupStore("EpgImageFrame", ElchiConfig.EpgImageFrame);
   SetupStore("showRecDetails", ElchiConfig.showRecDetails);
   SetupStore("showEPGDetails", ElchiConfig.showEPGDetails);
   SetupStore("showVideoInfo", ElchiConfig.showVideoInfo);
   SetupStore("showIcons");   // remove entry

   // Channel Display
   SetupStore("showLogo", ElchiConfig.showLogo);
   SetupStore("LogoSVGFirst", ElchiConfig.LogoSVGFirst);
   SetupStore("LogoSearchNameFirst"); // remove entry
   SetupStore("LogoMessages", ElchiConfig.LogoMessages);
   SetupStore("showSignalBars", ElchiConfig.showSignalBars);
   SetupStore("showAudioInfo", ElchiConfig.showAudioInfo);
   SetupStore("showRecInfo", ElchiConfig.showRecInfo);
   SetupStore("ShowRemoteTimers", ElchiConfig.ShowRemoteTimers);
}
