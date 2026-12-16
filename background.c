/*
 * background.c: thread for background tasks
 *
 * See the main source file 'skinelchihd.c' for copyright information and
 * how to reach the author.
 *
 * $Id$
 */

//#define DEBUG
//#define DEBUG2
#include "common.h"
#include "background.h"
#include "config.h"

#define DELAY (uint64_t)20   // 20ms = 50 updates per second (fps)


///
/// ================================== class cElchiBackground ===================================================
/// calls regular update tasks in background
/// tasks are maintained in a list
/// requires valid cOsd to update OSD, so call SetOSD whenever OSD is created/destroyed 
cElchiBackground::cElchiBackground(void)
:cThread("skinelchiHD-BG")
{
   osd = NULL;
}


cElchiBackground::~cElchiBackground()
{
   Stop();

   mtxBg.Lock();
   while (bgObjectList.Count() > 0) {
      cvBlock.TimedWait(mtxBg, 2);
   }
   mtxBg.Unlock(); 
}


void cElchiBackground::Start()
{
   cThread::Start();
}


void cElchiBackground::Stop()
{
   if (Running()) {
      Cancel(-1);
      cwDelay.Signal();
      cvBlock.Broadcast();
      Cancel(10);
   }
}

void cElchiBackground::SetOSD(cOsd *Osd)
{
   mtxBg.Lock();
   if (bgObjectList.Count() > 0)
      esyslog("skinelchiHD: bgObjectList=%d osd=%08lX new OSD=%08lX", bgObjectList.Count(), (uint64_t)osd, (uint64_t)Osd);
   osd = Osd;
   mtxBg.Unlock();
}

void cElchiBackground::Flush(void)
{
   mtxBg.Lock();
   if (osd) {
      osd->Flush();
   }
   mtxBg.Unlock();
}


void cElchiBackground::Add(cBgObject* bgObject)
{
   cMutexLock mtxBgLock(&mtxBg);
   bgObjectList.Add(bgObject);
   cvBlock.Broadcast();
}


void cElchiBackground::Del(cBgObject* bgObject)
{
   cMutexLock mtxBgLock(&mtxBg);
   bgObjectList.Del(bgObject, false);
   cvBlock.Broadcast();
}


void cElchiBackground::Action(void)
{
   cTimeMs timer;
   uint64_t delay = -1;

   while (Running()) {
      mtxBg.Lock(); // Multicore Lst 3.10
      while (Running() && bgObjectList.Count() == 0) {
         cvBlock.Wait(mtxBg);  // give mtxBg back until condition is met (ObjectList not empty), re-gain lock automatically
      }

      timer.Set(0);
      bool doFlush = false;

      // check each object if update is needed
      for (cBgObject *bgObj = bgObjectList.First(); bgObj; bgObj = bgObjectList.Next(bgObj)) {
         // pixmap locking needs to be done in each Update() function, not globally
         doFlush |= bgObj->Update();
      }

      if (Running() && osd && doFlush) {
         osd->Flush();
      }
      mtxBg.Unlock();  // give mtxBg back

      delay = std::max(DELAY - std::min(DELAY, timer.Elapsed()), DELAY/10);
      if (Running()) {
         cwDelay.Wait(delay);
      }

   } // while Running()
}



///
/// ================================== class cScrollingPixmap ===================================================
///
/// create a pixmap and add it to the background thread for scrolling
///
cScrollingPixmap::cScrollingPixmap(cOsd *Osd, const cRect VPort, const cFont *Font, int max_char, tColor ColorFg, tColor ColorBg, bool Centered, int Alignment)
{
   osd = Osd;
   vPort = VPort;
   colorFg = ColorFg;
   colorBg = ColorBg;
   centered = Centered;
   alignment = Alignment;
   cSize const maxSize = osd->MaxPixmapSize();  //TODO  create and scroll multiple pixmaps if one is not sufficient
   maxwidth = maxSize.Width() ? std::min(maxSize.Width(), max_char * Font->Width("M")) : 720; // assuming M is widest character
   direction = 0;
   active = false;
   text = NULL;
   fh = Font->Height();

   if ((alignment & taBorder) != 0)
   {
      vPort.SetX(vPort.X() + max(Font->Height() / TEXT_ALIGN_BORDER, 1));
      vPort.SetWidth(vPort.Width() - 2* max(Font->Height() / TEXT_ALIGN_BORDER, 1));
   }

   pixmap = osd->CreatePixmap(LYR_SCROLL, vPort, cRect(0, 0, maxwidth, Font->Height()));
   pixmap->Clear();
}


cScrollingPixmap::~cScrollingPixmap()
/// caller must not lock pixmaps before calling destructor
{
   if (active)
      ElchiBackground->Del(this);
   osd->DestroyPixmap(pixmap);
}


void cScrollingPixmap::SetText(const char *Text, const cFont *Font)
{
   //skip on identical or no Text
   if ((NULL == Text) && (NULL ==  *text))
      return;
   if ((NULL != *text) && (NULL != Text) && !strcmp(*text, Text))
      return;

   if (active) {
      ElchiBackground->Del(this);
      active = false;
   }
   text = Text;
   if (Text)
      textWidth = min(maxwidth, Font->Width(*text));
   else
      textWidth = 0;

   if (ElchiConfig.useScrolling && textWidth > vPort.Width())
   {
      xoffset = 0;
      maxXoffset = textWidth - vPort.Width();
      spmTimer.Set(0);
      direction = -1;
      Delay = 5*10;
   }
   else
   {
      xoffset = 0;
      direction = 0; // no scrolling
   }

   if (centered && textWidth <= vPort.Width())
   {
      LOCK_PIXMAPS;
      pixmap->Clear();
      if (isempty(*text))
         pixmap->Fill(colorBg);
      else
         pixmap->DrawText(cPoint(0, 0), *text, colorFg, colorBg, Font, maxwidth, Font->Height(), taDefault);

      pixmap->SetDrawPortPoint(cPoint((vPort.Width() - textWidth)/2 , 0));
   }
   else
   {
      {  // locking block
         LOCK_PIXMAPS;
         pixmap->Clear();
         if (isempty(*text))
            pixmap->Fill(colorBg);
         else
            pixmap->DrawText(cPoint(0, 0), *text, colorFg, colorBg, Font, max(vPort.Width(), textWidth), Font->Height(), alignment & ~taBorder);

         pixmap->SetDrawPortPoint(cPoint(0, 0));
      }
      ElchiBackground->Add(this);
      active = true;
   }
}


void cScrollingPixmap::SetOffset(int Offset)
{
   cRect newVPort = vPort;
   newVPort.SetX(vPort.X() + Offset + max(fh / TEXT_ALIGN_BORDER, 1));
   newVPort.SetWidth(vPort.Width() - Offset - 2* max(fh / TEXT_ALIGN_BORDER, 1));

   if (active) {
      ElchiBackground->Del(this);
      active = false;
   }

   if (ElchiConfig.useScrolling && textWidth > newVPort.Width())
   {
      xoffset = 0;
      maxXoffset = textWidth - newVPort.Width();
      spmTimer.Set(0);
      direction = -1;
   }
   else
   {
      xoffset = 0;
      direction = 0; // no scrolling
   }

   pixmap->SetViewPort(newVPort);
   ElchiBackground->Add(this);
   active = true;
}


bool cScrollingPixmap::Update()
{  // mtxBg is locked when Update() is called, Update() can lock Pixmaps
   bool changed = false;
   int delay = 5;
   uint64_t intervall = 20;

   // check if update is needed
   if (direction) {

      uint64_t elapsed = spmTimer.Elapsed() / intervall;
      if (elapsed) {
         if (Delay > 0) {
            int x = elapsed / Delay;
            Delay -= elapsed;
            if (Delay <= 0) {
               xoffset -= direction * x;
               changed = true;
            }
            else {
               spmTimer.Set();
               changed = false;
            }
         }
         else {
            xoffset -= direction * elapsed;
            changed = true;
         }

         if (changed) {
            if (xoffset < 0) {
               xoffset = 0;
               direction = -1;
            }
            else {
               if (xoffset > maxXoffset) {
                  xoffset = maxXoffset;
                  direction = 1;
               }
            }
            Delay = delay - ((maxXoffset - xoffset > xoffset) ? xoffset : maxXoffset - xoffset);
            spmTimer.Set();
         }
      }

      if (changed) {
         pixmap->SetDrawPortPoint(cPoint(-xoffset, 0));
      }
   }
   return changed;
}



///
/// ================================== class cEpgImage ===================================================
///
/// load and buffer EPG images
/// provide pointer to EPG image on request
/// load EPG images in separate thread
/// Instance exists from SetEvent until cMenu is closed
///
cEpgImage::cEpgImage(cPixmap *Pixmap, int Border)
:cThread("skinelchiHD-cEpgImage")
{
   DSYSLOG("skinelchiHD: cEpgImage");
   pixmap = Pixmap;
   wPixmap = Pixmap->ViewPort().Width();
   hPixmap = Pixmap->ViewPort().Height();
   wImage = wPixmap - 2*Border;
   hImage = hPixmap - 2*Border;
   border = Border;
   active = false;
   eventID = 0;
   channelID = NULL;
   recordingPath = NULL;
   currentImage = -1;
   imageLastXOffset = wPixmap;
   pixmap->Clear();

   Start();
}


cEpgImage::~cEpgImage()
{
   if (active) {
      ElchiBackground->Del(this);
   }
   Stop();
   Clear();
}


void cEpgImage::Stop()
{
   if (Running()) {
      Cancel(-1);
      condWait.Signal();
      Cancel(2);  // avoid uninitialized mutex in Clear()
   }
}


/// delete all cached images
void cEpgImage::Clear()
{
   DSYSLOG("skinelchiHD: cEpgImage::Clear() (%d)", imgEPG.Size());
   cMutexLock mtxImagesLock(&mtxImages);
   while (imgEPG.Size() > 0) {
      delete imgEPG[imgEPG.Size() - 1];
      imgEPG.Remove(imgEPG.Size() - 1);
   }
   currentImage = -1;
}



cString cEpgImage::CheckForImage(cString imageFile)
{
   int rc = -1;
   cString filename;
   struct stat statbuf;

   for (int i = 0; rc != 0 && image_suffixes[i]; i++) {
      filename = cString::sprintf("%s.%s", *imageFile, image_suffixes[i]);
      rc = stat(*filename, &statbuf); // 0 = found
   }

   return rc == 0 ? filename : cString();
}



bool cEpgImage::PutEventID(const char *ChannelID, tEventID EventID)
{
   DSYSLOG("skinelchiHD: cEpgImage::PutEventID(%s %u)", (const char *)ChannelID, EventID);
   cString filename;

   if (EventID == 0) { // on empty EventID
      if (active) {
         ElchiBackground->Del(this);
         active = false;
      }
   }
   else
   {  // check if at least one image file exists
      filename = CheckForImage(cString::sprintf("%s/%s_%u_0", ElchiConfig.GetEpgImageDir(), ChannelID, EventID));
      if (isempty(*filename)) {
         filename = CheckForImage(cString::sprintf("%s/%s_%u", ElchiConfig.GetEpgImageDir(), ChannelID, EventID));
         /* eventID without channelID gives often wrong pictures because of same eventID on different channels
          * therefore only active when no picture with channelID found and event-only images is enabled in settings */
         if (isempty(*filename) && ElchiConfig.EpgImageEventIdOnly == 1) {
            filename = CheckForImage(cString::sprintf("%s/%u_0", ElchiConfig.GetEpgImageDir(), EventID));
            if (isempty(*filename))
               filename = CheckForImage(cString::sprintf("%s/%u", ElchiConfig.GetEpgImageDir(), EventID));
         }
      }

      // start Thread only if image(s) exist
      if (!isempty(*filename)) {
         mtxEventID.Lock();
         channelID = cString(ChannelID);
         eventID = EventID;
         recordingPath = NULL;
         imageFilename = filename;
         mtxEventID.Unlock();

         condWait.Signal();
         ElchiBackground->Add(this);
         active = true;
      }
      DSYSLOG("skinelchiHD: cEpgImage::PutEventID(%s %u) found %s", ChannelID, EventID, isempty(*filename)?"none":*filename)
   }

   return !isempty(filename);
}


bool cEpgImage::PutRecording(const char *RecPath)
{
   DSYSLOG("skinelchiHD: cEpgImage::PutRecording (%s ?== %s)", (const char *)RecPath, *recordingPath)
   bool imagesAvailable = false;
   struct dirent *e;
   char *dot;

   if (active) {
      ElchiBackground->Del(this);
      active = false;
   }

   // check if at least one image is available
   cReadDir dir(RecPath);
   while ((e = dir.Next()) != NULL && !imagesAvailable) {
      if ((dot = strrchr(e->d_name, '.')) != NULL && (strlen(dot) >= 4)) {
         for (int i = 0; !imagesAvailable && image_suffixes[i]; i++) {
            imagesAvailable = strcasecmp(dot + 1, image_suffixes[i]) == 0;
         }
      }
   }

   if (imagesAvailable) {
      mtxEventID.Lock();
      channelID = NULL;
      eventID = 65536;
      recordingPath = RecPath;
      imageFilename = NULL;
      mtxEventID.Unlock();

      condWait.Signal();  // start Thread
      ElchiBackground->Add(this);
      active = true;
   }

   return imagesAvailable;
}


/// Update the OSD, e.g. draw picture
bool cEpgImage::Update()
{
   bool flushRequired = false;
   cMutexLock mtxImagesLock(&mtxImages);

   DSYSLOG2("cEpgImage::Update: totalImg=%d currentImg=%d", imgEPG.Size(), currentImage);
   if (imgEPG.Size() > 0)
   {
      if (currentImage == -1 || 
         (epgimageTimer.TimedOut() && (imgEPG.Size() != 1 || currentImage != 0)))  // avoid continous drawing if only one image exists
      {
         currentImage++;

         if (currentImage >= imgEPG.Size())
            currentImage = 0;

         {  // locking block
            LOCK_PIXMAPS;
            if (imgEPG[currentImage]->GetImage()) {  // skip images which could not be loaded
               int imageXOffset = wImage - imgEPG[currentImage]->Width();
               if (imageLastXOffset != imageXOffset) {
                  if (imageLastXOffset < imageXOffset)
                     pixmap->DrawRectangle(cRect(0, 0, imageXOffset + 2*border, hPixmap), clrTransparent);

                  int line = border/4;
                  switch (ElchiConfig.EpgImageFrame) {
                     case EPGIMGFRAME_FRAME:
                        for (int b = 0; b < border; b++) {
                           bool inner = b < border*2/3;
                           pixmap->DrawRectangle(cRect(imageXOffset + b, b, wPixmap - imageXOffset - 2*b, 1), inner ? 0xFFD2D2D2 : 0xFF525252);
                           pixmap->DrawRectangle(cRect(imageXOffset + b, hPixmap - 1 - b, wPixmap - imageXOffset - 2*b, 1), inner ? 0xFF525252 : 0xFFD2D2D2);
                           pixmap->DrawRectangle(cRect(imageXOffset + b, b + 1, 1, hPixmap - 2*b - 2), inner ? 0xFFDDDDDD : 0xFF646464);
                           pixmap->DrawRectangle(cRect(wPixmap - 1 - b, b + 1, 1, hPixmap - 2*b - 2), inner ? 0xFF646464 : 0xFFDDDDDD);
                        }
                        break;

                     case EPGIMGFRAME_SHADOW:
                        pixmap->DrawRectangle(cRect(imageXOffset + border, border - line,   wImage - imageXOffset, line), 0xFF252525);
                        pixmap->DrawRectangle(cRect(imageXOffset + border - line, hPixmap - border, 2*border, line), 0xFF252525);
                        pixmap->DrawRectangle(cRect(imageXOffset + border - line ,  border - line, line,  hImage + 2*line), 0xFF252525);
                        pixmap->DrawRectangle(cRect(wPixmap - border, border - line,   line,   2*border), 0xFF252525);

                        pixmap->DrawRectangle(cRect(wPixmap - border, 2*border, border, hImage), 0xFF252525);
                        pixmap->DrawRectangle(cRect(imageXOffset + 2*border, hPixmap - border, wImage - imageXOffset, border), 0xFF252525);
                        break;

                     case EPGIMGFRAME_POLAROID:
                        pixmap->DrawRectangle(cRect(imageXOffset, 0, wPixmap - imageXOffset, line), 0xFF252525);
                        pixmap->DrawRectangle(cRect(imageXOffset, hPixmap - line, wPixmap - imageXOffset, line), 0xFF252525);
                        pixmap->DrawRectangle(cRect(imageXOffset, line, line, hPixmap - 2*line), 0xFF252525);
                        pixmap->DrawRectangle(cRect(wPixmap - line, line, line, hPixmap - 2*line), 0xFF252525);

                        pixmap->DrawRectangle(cRect(imageXOffset + line, line, wPixmap - imageXOffset - 2*line, border - line), 0xFFDDDDDD);
                        pixmap->DrawRectangle(cRect(imageXOffset + line, hPixmap - border, wPixmap - imageXOffset - 2*line, border - line), 0xFFDDDDDD);
                        pixmap->DrawRectangle(cRect(imageXOffset + line, border, border - line, hImage), 0xFFDDDDDD);
                        pixmap->DrawRectangle(cRect(wPixmap - border, border, border - line, hImage), 0xFFDDDDDD);
                        break;

                     default:
                        break;
                  }
               }

               imageLastXOffset = imageXOffset;
               pixmap->DrawImage(cPoint(border + imageXOffset, border), *imgEPG[currentImage]->GetImage());
               pixmap->SetLayer(LYR_TEXT);
            }
         }

         epgimageTimer.Set(ElchiConfig.EpgImageDisplayTime * 1000);
         flushRequired = true;
      }
   }
   return flushRequired;
}

/// thread for reading all images
void cEpgImage::Action(void)
{
   condWait.Wait();  // wait for start signal

   while (Running()) {
      DSYSLOG2("skinelchiHD: cEpgImage::Action start %u", eventID)

      mtxEventID.Lock();  // enters at beginning or after wake up from PutEventID()
      tEventID currentEventID = eventID;
      cString currentChannelID = channelID;
      cString currentFilename = imageFilename;
      cString currentRecordingPath = recordingPath;
      mtxEventID.Unlock();

      Clear();

      if (currentEventID > 0) {  // new task exists
         cStringList recImages;

         // init image variables
         if (!isempty(*currentRecordingPath))
         {  // create sorted list of all recording images
            cReadDir dir(*currentRecordingPath);
            struct dirent *e;
            char *dot;

            while ((e = dir.Next()) != NULL) {
               if ((dot = strrchr(e->d_name, '.')) != NULL && (strlen(dot) >= 4) ) {
                  for (int i = 0; image_suffixes[i]; i++) {
                     if(strcasecmp(dot + 1, image_suffixes[i]) == 0) {
                        recImages.Append(strdup(cString::sprintf("%s/%s", *recordingPath, e->d_name)));
                        break;
                     }
                  }
               }
            }
            if (recImages.Size() > 0) {
               recImages.Sort();
               currentFilename = recImages[0];
            }
         }

         // loop over all images
         while (!isempty(*currentFilename) && Running())
         {  // start conversion only if at least one image exists
            DSYSLOG2("skinelchiHD: cEpgImage::Action %2d %s", imgEPG.Size(), *currentFilename)
            cOSDImage *nextImage = new cOSDImage(currentFilename, false, wImage, hImage, border);

            if (nextImage->GetImage()) // skip faulty images
            {  // locking block
               cMutexLock mtxImagesLock(&mtxImages);
               imgEPG.Append(nextImage);
            }
            else
               delete (nextImage);

            // init variables for next image
            if (isempty(*currentRecordingPath))
            {  // EPG image
               if (!isempty(*channelID))
                  currentFilename = CheckForImage(cString::sprintf("%s/%s_%u_%u", ElchiConfig.GetEpgImageDir(), *currentChannelID, currentEventID, imgEPG.Size()));
               else
                  if (ElchiConfig.EpgImageEventIdOnly == 1)
                     currentFilename = CheckForImage(cString::sprintf("%s/%u_%u", ElchiConfig.GetEpgImageDir(), currentEventID, imgEPG.Size()));
            }
            else
            {  // recording image
               if (imgEPG.Size() < recImages.Size()) {
                  currentFilename = recImages[imgEPG.Size()];
               }
               else
                  currentFilename = "";
            }
         }
      }
      condWait.Wait();
   }
}
