/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE
 */

#include "GWS/gwsPrecompiled.h"
/*
 * visio.cpp
 *
 * The VISION example, the original demo of the Vision library. The BMP image
 * is split into its red, green and blue layers. Each layer is merged with the
 * same layer of the GIF overlay through a diagonal gradient mask (cMergeFilter),
 * and the merged layers are rebuilt into an RGB image. The window shows the
 * merge (left) and the same merge with a blurred overlay (right, cGaussianFilter).
 * The images are installed next to the executable (cApplication::getResourcePath).
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/except/exception.h"
#include "xStl/except/trace.h"
#include "xStl/except/assert.h"
#include "xStl/data/string.h"
#include "xStl/stream/fileStream.h"
#include "GWS/display.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/color.h"
#include "GWS/pixmap.h"
#include "GWS/skin.h"

// The skin to be used.
#include "GWS/MotifStyle/skin.h"

// The Vision library: layers, filters, image readers and the RGB conversion
#include "Vision/Layer.h"
#include "Vision/LayerObject.h"
#include "Vision/ImageUtils.h"
#include "Vision/filters/MergeFilter.h"
#include "Vision/filters/GaussianFilter.h"
#include "Vision/image/image.h"
#include "Vision/image/imageBmp.h"
#include "Vision/image/imageGif.h"

// My application include files
#include "visio.h"

// The images, next to the executable (CMake copies them there)
static const character VISION_BACKGROUND_FILENAME[] = XSTL_STRING("katie.bmp");
static const character VISION_OVERLAY_FILENAME[]    = XSTL_STRING("main.gif");

// The size of the generated background, used when the BMP cannot be loaded
static const uint32 VISION_FALLBACK_WIDTH  = 320;
static const uint32 VISION_FALLBACK_HEIGHT = 240;

// The space between the images and the window border
static const uint32 VISION_WINDOW_MARGIN = 30;

static const character VISION_TITLE[] = XSTL_STRING("Visio");

/*
 * The One and only global cApplication virtual instance.
 * Creates the application when the message-loop starts to run.
 */
cMyApp theapp;

/*
 * Returns a pixel with the given channels. The alpha is not used by 24 bpp
 * images, so it is zero.
 */
static color makeColor(channelFormat red, channelFormat green, channelFormat blue)
{
    color rgba;
    rgba.red   = red;
    rgba.green = green;
    rgba.blue  = blue;
    rgba.alpha = 0;
    return rgba;
}

/*
 * Loads the BMP file 'filename' into 'image'. Returns false if the file
 * cannot be read or decoded.
 */
static bool loadBmpImage(const cString& filename, cImage& image)
{
    XSTL_TRY
    {
        cFileStream stream(cApplication::getResourcePath(filename));
        cBMPImage bmp;
        bmp.loadBMP(stream);
        image = bmp;
        return true;
    }
    XSTL_CATCH(...)
    {
        TRACE(TRACE_MEDIUM, XSTL_STRING("Cannot load BMP image"));
        return false;
    }
}

/*
 * Loads the first frame of the GIF file 'filename' into 'image'. Returns
 * false if the file cannot be read or decoded.
 */
static bool loadGifImage(const cString& filename, cImage& image)
{
    XSTL_TRY
    {
        cFileStream stream(cApplication::getResourcePath(filename));
        cGIFImage gif;
        gif.loadGif(stream);
        image = gif;
        return true;
    }
    XSTL_CATCH(...)
    {
        TRACE(TRACE_MEDIUM, XSTL_STRING("Cannot load GIF image"));
        return false;
    }
}

/*
 * Generates a red-green gradient, used as the background when the BMP
 * image is missing.
 */
static void createFallbackImage(cImage& image)
{
    image.createNewImage(VISION_FALLBACK_WIDTH, VISION_FALLBACK_HEIGHT, 24, 4);
    for (uint32 y = 0; y < image.imageHeight; y++)
    for (uint32 x = 0; x < image.imageWidth; x++)
    {
        channelFormat red   = (channelFormat)((x * 255) / (image.imageWidth - 1));
        channelFormat green = (channelFormat)((y * 255) / (image.imageHeight - 1));
        image.putPixel(x, y, makeColor(red, green, (channelFormat)128));
    }
}

/*
 * Splits 'image' into three grayscale layers, one for each color channel.
 * The layers have the size of the image.
 */
static void splitChannels(const cImage& image,
                          cLayer&       red,
                          cLayer&       green,
                          cLayer&       blue)
{
    red   = cLayer(image.imageWidth, image.imageHeight);
    green = cLayer(image.imageWidth, image.imageHeight);
    blue  = cLayer(image.imageWidth, image.imageHeight);

    for (uint32 y = 0; y < image.imageHeight; y++)
    for (uint32 x = 0; x < image.imageWidth; x++)
    {
        color rgba;
        image.getPixel(x, y, rgba);
        *red.at(x, y)   = rgba.red;
        *green.at(x, y) = rgba.green;
        *blue.at(x, y)  = rgba.blue;
    }
}

/*
 * Creates the mask of the merge: a diagonal gradient, which is dark at the
 * top left corner and bright at the bottom right corner (the mask of the
 * original demo).
 */
static cLayerObject createGradientMask(uint32 width, uint32 height)
{
    cLayerObject mask(width, height);
    for (uint32 y = 0; y < height; y++)
    for (uint32 x = 0; x < width; x++)
    {
        uint32 value = (x >> 2) + (y >> 2);
        if (value > 255)
        {
            value = 255;
        }
        *mask.at(x, y) = (BYTE)value;
    }
    return mask;
}

/*
 * Pastes 'overlay' over 'background' with cMergeFilter. The overlay is
 * visible where 'mask' is bright. The background has no mask (an empty mask
 * is fully opaque).
 */
static cLayerObject mergeLayer(const cLayerObject& background,
                               const cLayerObject& overlay,
                               const cLayerObject& mask)
{
    cLayerObject output(background.getWidth(), background.getHeight());
    cLayerObject outputMask(background.getWidth(), background.getHeight());

    cMergeFilter merge(background, LAYEROBJECT_EMPTY, overlay, mask, 1.0);
    merge.doOperation(output, outputMask);
    return output;
}

/*
 * Returns the Gaussian blur of 'source' (cGaussianFilter).
 */
static cLayerObject blurLayer(const cLayer& source)
{
    cLayerObject output(source.getWidth(), source.getHeight());
    cLayerObject outputMask(source.getWidth(), source.getHeight());

    cGaussianFilter blur(source);
    blur.doOperation(output, outputMask);
    return output;
}

/*
 * Merges the overlay channels over the background channels through 'mask',
 * and rebuilds the RGB image into 'output'.
 */
static void mergeRgb(const cLayerObject& bgRed,
                     const cLayerObject& bgGreen,
                     const cLayerObject& bgBlue,
                     const cLayerObject& ovRed,
                     const cLayerObject& ovGreen,
                     const cLayerObject& ovBlue,
                     const cLayerObject& mask,
                     cImage&             output)
{
    cLayerObject red   = mergeLayer(bgRed,   ovRed,   mask);
    cLayerObject green = mergeLayer(bgGreen, ovGreen, mask);
    cLayerObject blue  = mergeLayer(bgBlue,  ovBlue,  mask);
    cImageUtilities::buildRgbImage(red, green, blue, output);
}

/*
 * cMyApp
 *
 * Constructor. The display is the default one, opened by the GWS.
 */
cMyApp::cMyApp()
{
}

void cMyApp::createSkin()
{
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
}

bool cMyApp::initInstance()
{
    ASSERT(m_skin.getPointer() != NULL);

    // The background image. If it is missing, a generated gradient is used.
    cImage background;
    if (!loadBmpImage(cString(VISION_BACKGROUND_FILENAME), background))
    {
        createFallbackImage(background);
    }

    // The overlay image. Without it the background is merged with itself.
    cImage overlay;
    if (loadGifImage(cString(VISION_OVERLAY_FILENAME), overlay))
    {
        // The overlay has to be the size of the background
        if ((overlay.imageWidth != background.imageWidth) ||
            (overlay.imageHeight != background.imageHeight))
        {
            overlay.resize(background.imageWidth, background.imageHeight);
        }
    }
    else
    {
        overlay = background;
    }

    // Split both images into their RGB layers
    cLayer bgRed, bgGreen, bgBlue;
    cLayer ovRed, ovGreen, ovBlue;
    splitChannels(background, bgRed, bgGreen, bgBlue);
    splitChannels(overlay,    ovRed, ovGreen, ovBlue);

    const cLayerObject mask = createGradientMask(background.imageWidth,
                                                 background.imageHeight);
    const cLayerObject bgR(bgRed), bgG(bgGreen), bgB(bgBlue);
    const cLayerObject ovR(ovRed), ovG(ovGreen), ovB(ovBlue);

    // The merge of the overlay as it is, and the merge of a blurred overlay
    cImage merged;
    mergeRgb(bgR, bgG, bgB, ovR, ovG, ovB, mask, merged);

    cImage blurred;
    mergeRgb(bgR, bgG, bgB,
             blurLayer(ovRed), blurLayer(ovGreen), blurLayer(ovBlue),
             mask, blurred);

    /* Create main window */
    cMyWnd* mainWnd = new cMyWnd(m_display);
    mainWnd->setImages(merged, blurred);
    m_mainWindow = cSmartPtr<cWnd>(mainWnd);
    mainWnd->create(m_display,
                    cWnd::getDesktop(m_display),
                    cString(VISION_TITLE),
                    cWnd::getCenterLocation(m_display,
                                            merged.imageWidth + blurred.imageWidth + VISION_WINDOW_MARGIN,
                                            merged.imageHeight + VISION_WINDOW_MARGIN),
                    cColor(255, 255, 255),
                    cWnd::GWS_WNDFLAGS_APPLICATION |
                    cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                    cWnd::GWS_WNDFLAGS_WINDOW_BORDER);

    return true;
}

/*
 * cMyWnd
 */
cMyWnd::cMyWnd(const cDisplay& display) :
    m_merged(display),
    m_blurred(display)
{
}

void cMyWnd::setImages(const cImage& merged, const cImage& blurred)
{
    m_merged.init(merged);
    m_blurred.init(blurred);
}

void cMyWnd::onPaint(cDC& dc)
{
    cWnd::onPaint(dc);
    dc.draw(5, 5, m_merged);
    dc.draw(10 + m_merged.getWidth(), 5, m_blurred);
}
