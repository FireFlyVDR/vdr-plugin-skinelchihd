/*
 * setup.h: Setup and configuration file handling
 *
 * See the main source file 'skinelchihd.c' for copyright information and
 * how to reach the author.
 *
 * $Id$
 */

#ifndef __ELCHIHD_SETUP_H
#define __ELCHIHD_SETUP_H

#include <vdr/plugin.h>
#include "config.h"


class cSkinElchiHDSetup : public cMenuSetupPage
{
private:
   cSkinElchiHDConfig tmpElchiConfig;
   int oldepgimagesize, oldshowRecErrors, oldshowLogo;

   const char *EpgImageSizeItems[6];
   const char *EpgImageFrameItems[5];
   const char *VideoFormatItems[3];
   const char *TimerCheckItems[4];
   const char *ErrorWarningItems[3];
   const char *MailIconItems[3];
   const char *EpgDetails[3];
   const char *EpgImageSearch[2];

   const char *RecInfoItems[3];
   const char *ShowLogoItems[3];
   const char *LogoTypeItems[2];

   void Setup(void);

protected:
   virtual eOSState ProcessKey(eKeys Key);
   virtual void Store(void);

public:
   cSkinElchiHDSetup(void);
   virtual ~cSkinElchiHDSetup();
};

#endif //__ELCHIHD_SETUP_H
