/*
 * image.c: image handling
 *
 * See the main source file 'skinelchihd.c' for copyright information and
 * how to reach the author.
 *
 * $Id$
 */

#define X_DISPLAY_MISSING
#include <Magick++.h>

//#define DEBUG
//#define DEBUG2
//#define DEBUG_IMAGETIMES

#include "image.h"
#include "common.h"
#include <sys/time.h> 

using namespace Magick;

#ifdef GRAPHICSMAGICK
#if !defined(MagickLibVersion)
#error GraphicsMagick is required
#endif
#else
#if !defined(MagickLibVersion) || MagickLibVersion < 0x700
#error ImageMagick Version 7.0 or higher is required
#endif
#endif

#ifdef DEBUG_IMAGETIMES
#define GET_TIME_IN(var)   var = GetTimeMS();
#else
#define GET_TIME_IN(var)   ;
#endif

//
// ================================== class cOSDImage ===================================================
//
// load image (EPG or channel logo) with help of Magick++ (GraphicsMagick or imageMagick)
// resize image with Magick++ if size differs from request and target size is provided
// return pointer to cImage with GetImage()

cOSDImage::cOSDImage(const char *Filename, bool IsLogo, int Width, int Height, int Border)
{
   DSYSLOG2("skinelchiHD: cOSDImage File: %s", Filename)
   InitializeMagick(NULL);

   width = widthImage = Width;
   height = heightImage = Height;
   borders = 2*Border;
   image = NULL;
   if (!isempty(Filename)) {
#ifndef GRAPHICSMAGICK
      if (endswith(Filename, ".svg"))
         LoadSVGLogo(Filename);
      else
#endif
         LoadImage(Filename, IsLogo);
   }
}

cOSDImage::~cOSDImage()
{
   DSYSLOG2("skinelchiHD: cOSDImage Desctructor")
   DELETENULL(image);
}

bool cOSDImage::LoadImage(const char *Filename, bool IsLogo)
{
   DSYSLOG2("skinelchiHD: cOSDImage::LoadImage: %s", Filename)

#ifdef DEBUG_IMAGETIMES
   double tp0, tp1, tp1a, tp1b, tp2, tp3, tp4;
#endif

   try {
      GET_TIME_IN(tp0)
      Image mgkImage(Filename);
      GET_TIME_IN(tp1)

      int wImg = mgkImage.columns();
      int hImg = mgkImage.rows();

      if (IsLogo) { // Logo
         mgkImage.resize(Geometry(width - borders, height - borders));
         GET_TIME_IN(tp2)
      }
      else { // EPG image
         if (hImg != height) { // reisze if required without changing aspect ratio
            Geometry g = Geometry(min(width, int((double)wImg*(double)height/(double)hImg)), height, 0, 0);
            g.aspect(true);
            mgkImage.resize(g);
         }
         if (ElchiConfig.EpgImageFrame == EPGIMGFRAME_RAISED)
            mgkImage.raise(Geometry(borders/2, borders/2, 0, 0), true);
         GET_TIME_IN(tp2)
      }

      // convert to cImage
      widthImage = mgkImage.columns();
      heightImage = mgkImage.rows();
      image = new cImage( cSize(widthImage, heightImage));
      GET_TIME_IN(tp3)

      mgkImage.write(0, 0, widthImage, heightImage, "BGRA", CharPixel, (unsigned char *) image->Data());
      GET_TIME_IN(tp4)
   }

   catch( Exception &error_ ) 
   {
      esyslog("skinelchiHD: exception reading cOSDImage '%s': %s", Filename, error_.what());
      DELETENULL(image);
      return false;
   }

#ifdef DEBUG_IMAGETIMES
   isyslog("skinelchiHD: cOSDImage load: %4.3fms, resize: %4.3fms, transfer: %4.3fms total: %4.3fms %s", tp1 - tp0, tp2 - tp1, tp4 - tp3, tp4 - tp0, Filename);
#endif

   return true;
}

#ifndef GRAPHICSMAGICK
bool cOSDImage::LoadSVGLogo(const char *Filename)
{
   DSYSLOG2("skinelchiHD: cOSDImage::LoadSVGLogo: %s", Filename)

#ifdef DEBUG_IMAGETIMES
   double tp0, tp1, tp2, tp3, tp4;
#endif

   try {
      GET_TIME_IN(tp0)
      Image mgkImage(Geometry(width-borders, height-borders), "none");
      mgkImage.type(TrueColorAlphaType);
      mgkImage.backgroundColor(Color(0, 0, 0, 1.0));   // rgba(255,0,0, 1.0)

      mgkImage.read(Geometry(width-borders, height-borders), Filename);
      GET_TIME_IN(tp1)
      GET_TIME_IN(tp2)
      mgkImage.resize(Geometry(width - borders, height - borders));
      widthImage = mgkImage.columns();
      heightImage = mgkImage.rows();

      GET_TIME_IN(tp3)
      // convert to cImage
      image = new cImage( cSize(widthImage, heightImage));
      mgkImage.write(0, 0, widthImage, heightImage, "BGRA", CharPixel, (unsigned char *) image->Data());
      GET_TIME_IN(tp4)
   }

   catch( Exception &error_ )
   {
      esyslog("skinelchiHD: cOSDImage::LoadSVGLogo: exception reading image '%s': %s", Filename, error_.what());
      DELETENULL(image);
      return false;
   }

#ifdef DEBUG_IMAGETIMES
   isyslog("skinelchiHD: cOSDImage::LoadSVGLogo: %4.3fms, resize: %4.3fms, transfer: %4.3fms total: %4.3fms %s", tp1 - tp0, tp3 - tp2, tp4 - tp3, tp4 - tp0, Filename);
#endif

   return true;
}
#endif


void DrawShadedRectangle(cPixmap *Pm, tColor Color, const cRect &Area)
{
   // if Area is NULL draw complete pixmap, else only Area
   cRect shadeArea = (&Area == &cRect::Null) ? Pm->DrawPort() : Area;

   int h = shadeArea.Height();
   int w = shadeArea.Width();
   int x = shadeArea.Left();
   int y = shadeArea.Top();

#ifdef DEBUG_IMAGETIMES
   double tp0, tp1;
   GET_TIME_IN(tp0)
#endif

   double shaded = h/2;
   LOCK_PIXMAPS;
   for (int line = 0; line < h; line++) {
      double factor = line <= h/2
                    ? (shaded-line)*(shaded-line)/(shaded*shaded)*0.6        // tint upper part
                    : (line-h+shaded)*(line-h+shaded)/(shaded*shaded)*-0.75; // shade lower part
      Pm->DrawRectangle(cRect(x, y+line, w, 1), RgbShade(Color, factor));
   }

#ifdef DEBUG_IMAGETIMES
   GET_TIME_IN(tp1)
   isyslog("skinelchiHD: DrawShadedRect: %d %d %d-%d %d-%d  %4.3f ms", h, w, x, Pm->DrawPort().X(), y, Pm->DrawPort().Y(), tp1 - tp0);
#endif
}
