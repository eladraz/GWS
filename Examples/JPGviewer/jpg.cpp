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

/*
 * jpg.cpp
 *
 * JPEG-style DCT compression demo (Joint Photographic Experts Group,
 * DCT as defined by CCITT T.81). The image is converted to luminance,
 * every 8x8 block goes through a forward DCT and is rebuilt by an inverse
 * DCT at double resolution (16x16). The original and the reconstructed
 * images are shown side by side.
 *
 * (C) Elad Raz, T.B.A.
 * September 2002
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

/* xStl include */
#include "xStl/types.h"
#include "xStl/exceptions.h"
#include "xStl/except/exception.h"
#include "xStl/except/trace.h"
#include "xStl/stream/fileStream.h"

/* GWS and Vision include */
#include "GWS/MotifStyle/skin.h"
#include "Vision/image/imageGif.h"

/* My application include files */
#include "jpg.h"


/*
 * The one and only global cApplication instance.
 * The application is created when the message-loop starts to run.
 */
cMyApp theapp;


cMyApp::cMyApp()
{
}

cMyApp::~cMyApp()
{
}

void cMyApp::createSkin()
{
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
}


/*
 * Math helpers
 *
 * The example does not use the C math library (libm): xStl has no math
 * module, so PI, 1/sqrt(2), the cosines and floor are computed here. The
 * cosines are a Taylor series after range reduction. The DCT itself only
 * needs cos(k*PI/32) for k in [0, 64), which is precomputed once into a table
 * by init_DCT(). Accuracy is checked against the libm values in a scratch test.
 */
static const double DCT_PI         = 3.14159265358979323846;
static const double DCT_INV_SQRT_2 = 0.70710678118654752440;   // 1 / sqrt(2)

static double mathCos(double x)
{
    const double TWO_PI = 2.0 * DCT_PI;
    while (x > DCT_PI)  x -= TWO_PI;
    while (x < -DCT_PI) x += TWO_PI;

    // cos(x) = sum_n (-1)^n x^(2n) / (2n)!, each term derived from the last one
    double term = 1.0;
    double sum  = 1.0;
    for (int n = 1; n <= 20; n++)
    {
        term *= -x * x / ((2 * n - 1) * (2 * n));
        sum  += term;
    }
    return sum;
}

// Largest integer not greater than x
static double mathFloor(double x)
{
    double truncated = (double)(int64)x;   // Truncates toward zero
    return (truncated > x) ? truncated - 1.0 : truncated;
}

// cos(k * PI / 32). The function has a period of 64 in k.
static double g_cos32[64];

static double cos32(uint32 k)
{
    return g_cos32[k & 63];
}


/*
 * DCT
 * Discrete cosine transform
 *
 * Generic and slow implementation (each block costs 4096 multiplications).
 *
 * Implemented by T.B.A.
 * October 2002.
 */
typedef BYTE*    SOURCESAMPLES;
typedef int16*   QUANTIZED_COEFF;
typedef double*  DCTcoefficets;

#define DCT_BLOCK_SIZE (8)

/*
 * QUANTIZATION_QUALITY_FACTOR
 *
 * A number between 1 to 10 of the quality.
 */
#define MAX_QUALITY (10.0)
#define QUANTIZATION_QUALITY_FACTOR (3.0)

// cos((2x+1)*u*PI/16) for the 8x8 forward transform
double cosine_table[DCT_BLOCK_SIZE][DCT_BLOCK_SIZE];
// 1 / Q(u,v) for the quantization step
double quantized_division[DCT_BLOCK_SIZE][DCT_BLOCK_SIZE];

BYTE DCT_QUANTIZATION_TABLE[8][8] =
                                            {{16, 11, 10, 16,  24,  40,  51,  61},
                                             {12, 12, 14, 19,  26,  58,  60,  55},
                                             {14, 13, 16, 24,  40,  57,  69,  56},
                                             {14, 17, 22, 29,  51,  87,  80,  62},
                                             {18, 22, 37, 56,  68, 109, 103,  77},
                                             {24, 35, 55, 64,  81, 104, 113,  92},
                                             {49, 64, 78, 87, 103, 121, 120, 101},
                                             {72, 92, 95, 98, 112, 100, 103,  99}};

/*
 * Quantization table - bad quality, very good compression
 *
                                            {{16, 11, 10, 16,  24,  40,  51,  61},
                                             {12, 12, 14, 19,  26,  58,  60,  55},
                                             {14, 13, 16, 24,  40,  57,  69,  56},
                                             {14, 17, 22, 29,  51,  87,  80,  62},
                                             {18, 22, 37, 56,  68, 109, 103,  77},
                                             {24, 35, 55, 64,  81, 104, 113,  92},
                                             {49, 64, 78, 87, 103, 121, 120, 101},
                                             {72, 92, 95, 98, 112, 100, 103,  99}};
*/


// Test block from the CCITT T.81 documentation (used by the commented test below)
BYTE test_block[8][8] =
{
    {139, 144, 149, 153, 155, 155, 155, 155},
    {144, 151, 153, 156, 159, 156, 156, 156},
    {150, 155, 160, 163, 158, 156, 156, 156},
    {159, 161, 162, 160, 160, 159, 159, 159},
    {159, 160, 161, 162, 155, 155, 155, 155},
    {161, 161, 161, 161, 160, 157, 157, 157},
    {162, 162, 161, 163, 162, 157, 157, 157},
    {162, 162, 161, 161, 163, 158, 158, 158}};


/*
 * init_DCT()
 *
 * Prepare the tables for the Discrete Cosine Transform.
 */
void init_DCT()
{
    for (uint32 k = 0; k < 64; k++)
        g_cos32[k] = mathCos(k * DCT_PI / 32.0);

    for (uint32 x = 0; x < DCT_BLOCK_SIZE; x++)
    for (uint32 u = 0; u < DCT_BLOCK_SIZE; u++)
    {
        // cos((2x+1)*u*PI/16) = cos(2*(2x+1)*u*PI/32)
        cosine_table[x][u] = cos32(2 * (2 * x + 1) * u);
        quantized_division[x][u] = 1.0 / ((double)DCT_QUANTIZATION_TABLE[x][u]);
    }
}


/*
 * byte_round()
 *
 * Round to the nearest integer (halves go up) and clamp to 0..255.
 */
BYTE byte_round(double x)
{
    if (x <= 0)
        return 0;
    if (x >= 255)
        return 255;
    return (BYTE)mathFloor(x + 0.5);
}


/*
 * void FDCT(const SOURCESAMPLES input, DCTcoefficets output)
 * void IDCT(const DCTcoefficets input, SOURCESAMPLES output)
 *
 * Forward and inverse 8x8 DCT. The samples are level shifted by 128.
 */
void FDCT(const SOURCESAMPLES input, DCTcoefficets output)
{
    for (uint32 v = 0; v < DCT_BLOCK_SIZE; v++)
    for (uint32 u = 0; u < DCT_BLOCK_SIZE; u++)
    {
        double result = 0;

        for (uint32 y = 0; y < DCT_BLOCK_SIZE; y++)
        for (uint32 x = 0; x < DCT_BLOCK_SIZE; x++)
        {
            result += (double)((int)input[y*DCT_BLOCK_SIZE + x] - 128) *
                      cosine_table[x][u] *
                      cosine_table[y][v];
        }

        if (u == 0) result *= DCT_INV_SQRT_2;
        if (v == 0) result *= DCT_INV_SQRT_2;
        output[v*DCT_BLOCK_SIZE + u] = result / 4;
    }
}

void IDCT(const DCTcoefficets input, SOURCESAMPLES output)
{
    for (uint32 y = 0; y < DCT_BLOCK_SIZE; y++)
    for (uint32 x = 0; x < DCT_BLOCK_SIZE; x++)
    {
        double result = 0;

        for (uint32 v = 0; v < DCT_BLOCK_SIZE; v++)
        for (uint32 u = 0; u < DCT_BLOCK_SIZE; u++)
        {
            double temp = input[v*DCT_BLOCK_SIZE + u] *
                          cosine_table[x][u] *
                          cosine_table[y][v];

            if (u == 0) temp *= DCT_INV_SQRT_2;
            if (v == 0) temp *= DCT_INV_SQRT_2;
            result += temp;
        }

        output[y*DCT_BLOCK_SIZE + x] = byte_round(result / 4 + 128);
    }
}

/*
 * void QUANTIZATION(DCTcoefficets input, QUANTIZED_COEFF output)
 * void DEQUANTIZATION(QUANTIZED_COEFF input, DCTcoefficets output)
 *
 * Quantize the coefficients with DCT_QUANTIZATION_TABLE and back. The
 * quantized values are stored in 16 bits (they were 'char' before, which
 * overflowed for large coefficients).
 */
void QUANTIZATION(DCTcoefficets input, QUANTIZED_COEFF output)
{
    for (uint32 j = 0; j < DCT_BLOCK_SIZE; j++)
    for (uint32 i = 0; i < DCT_BLOCK_SIZE; i++)
    {
        double src = input[j*DCT_BLOCK_SIZE + i] * quantized_division[j][i];
        output[j*DCT_BLOCK_SIZE + i] = (int16)mathFloor(src + 0.5);
    }
}

void DEQUANTIZATION(QUANTIZED_COEFF input, DCTcoefficets output)
{
    for (uint32 j = 0; j < DCT_BLOCK_SIZE; j++)
    for (uint32 i = 0; i < DCT_BLOCK_SIZE; i++)
    {
        output[j*DCT_BLOCK_SIZE + i] = (double)input[j*DCT_BLOCK_SIZE + i] *
                                       DCT_QUANTIZATION_TABLE[j][i];
    }
}


/*
 * void doubleIDCT(const DCTcoefficets input, SOURCESAMPLES output)
 *
 * Draw a block of DCT coefficients with DCT_BLOCK_SIZE x DCT_BLOCK_SIZE
 * into a block of (2*DCT_BLOCK_SIZE) x (2*DCT_BLOCK_SIZE) samples. The basis
 * functions are sampled at the half-pixel positions of the larger grid, so
 * cos((2x+1)*u*PI/32) is used instead of cos((2x+1)*u*PI/16).
 */
void doubleIDCT(const DCTcoefficets input, SOURCESAMPLES output)
{
    for (uint32 y = 0; y < DCT_BLOCK_SIZE * 2; y++)
    for (uint32 x = 0; x < DCT_BLOCK_SIZE * 2; x++)
    {
        double result = 0;

        for (uint32 v = 0; v < DCT_BLOCK_SIZE; v++)
        for (uint32 u = 0; u < DCT_BLOCK_SIZE; u++)
        {
            double temp = input[v*DCT_BLOCK_SIZE + u] *
                          cos32((2 * x + 1) * u) *
                          cos32((2 * y + 1) * v);

            if (u == 0) temp *= DCT_INV_SQRT_2;
            if (v == 0) temp *= DCT_INV_SQRT_2;
            result += temp;
        }

        output[y*DCT_BLOCK_SIZE*2 + x] = byte_round(result / 4 + 128);
    }
}


/*
 * luminance()
 *
 * Integer approximation of the luma of an RGB pixel (ITU-R BT.601 weights).
 * The sum is computed in 32 bits, the result is always 0..255.
 */
static BYTE luminance(channelFormat red, channelFormat green, channelFormat blue)
{
    return (BYTE)((77 * (uint32)red + 150 * (uint32)green + 29 * (uint32)blue) >> 8);
}

static uint32 minUint32(uint32 a, uint32 b)
{
    return (a < b) ? a : b;
}

// A pixel with the given channels (the alpha is not used by 24 bpp images)
static color makeColor(channelFormat red, channelFormat green, channelFormat blue)
{
    color rgba;
    rgba.red   = red;
    rgba.green = green;
    rgba.blue  = blue;
    rgba.alpha = 0;
    return rgba;
}

static uint32 halfOf(uint32 size)
{
    return ((size >> 1) != 0) ? (size >> 1) : 1;
}


/*
 * void cMyApp::loadSource(cImage& image)
 *
 * Load the GIF file. If it can't be loaded, a generated gradient is used,
 * so the demo still runs.
 */
void cMyApp::loadSource(cImage& image)
{
    XSTL_TRY
    {
        cFileStream file(cApplication::getResourcePath(IMAGE_FILENAME));
        cGIFImage gif;
        gif.loadGif(file);
        image = gif;
        return;
    }
    XSTL_CATCH(cException)
    {
        TRACE(TRACE_MEDIUM, XSTL_STRING("Cannot load GIF file, using a generated image"));
    }

    image.createNewImage(256, 192, 24, 4);
    for (uint32 y = 0; y < image.imageHeight; y++)
    for (uint32 x = 0; x < image.imageWidth; x++)
    {
        image.putPixel(x, y, makeColor((channelFormat)x,
                                       (channelFormat)y,
                                       (channelFormat)((x ^ y) & 0xFF)));
    }
}


/*
 * bool cMyApp::initInstance()
 *
 * Called when the application is executed. Runs the DCT on the source
 * image and opens the main window with the original (half size) image and
 * the reconstructed image.
 */
bool cMyApp::initInstance()
{
    cImage source;
    loadSource(source);

    /* The shown image is half the size of the source */
    cImage shown = source;
    shown.resize(halfOf(source.imageWidth), halfOf(source.imageHeight));

    const uint32 width  = shown.imageWidth;
    const uint32 height = shown.imageHeight;

    /* The reconstructed image is twice the size of the shown one */
    cImage reconstructed;
    reconstructed.createNewImage(width * 2, height * 2, 24, 4);

    init_DCT();

    double dct[DCT_BLOCK_SIZE][DCT_BLOCK_SIZE];
    BYTE   sampleBlock[DCT_BLOCK_SIZE][DCT_BLOCK_SIZE];
    BYTE   doubleBlock[DCT_BLOCK_SIZE*2][DCT_BLOCK_SIZE*2];

    /*
     * Partial blocks at the right and bottom edges are padded by repeating
     * the last column/row, and only the valid part is written back.
     */
    const uint32 blocksX = (width  + DCT_BLOCK_SIZE - 1) / DCT_BLOCK_SIZE;
    const uint32 blocksY = (height + DCT_BLOCK_SIZE - 1) / DCT_BLOCK_SIZE;

    for (uint32 by = 0; by < blocksY; by++)
    for (uint32 bx = 0; bx < blocksX; bx++)
    {
        /* Copy source (luminance) */
        for (uint32 j = 0; j < DCT_BLOCK_SIZE; j++)
        for (uint32 i = 0; i < DCT_BLOCK_SIZE; i++)
        {
            uint32 x = minUint32(bx*DCT_BLOCK_SIZE + i, width - 1);
            uint32 y = minUint32(by*DCT_BLOCK_SIZE + j, height - 1);

            color rgba;
            shown.getPixel(x, y, rgba);
            sampleBlock[j][i] = luminance(rgba.red, rgba.green, rgba.blue);
        }

        /* Compute FDCT */
        FDCT((SOURCESAMPLES)&sampleBlock[0][0], &dct[0][0]);

        /*
         * Quantization and dequantization of coefficients are disabled
         * (as in the original demo), so the block goes straight back:
         *
            int16 quantized_coeff[DCT_BLOCK_SIZE][DCT_BLOCK_SIZE];
            QUANTIZATION  (&dct[0][0], (QUANTIZED_COEFF)quantized_coeff);
            DEQUANTIZATION((QUANTIZED_COEFF)quantized_coeff, &dct[0][0]);
        */

        /* Inverse DCT, reconstruct image */
        doubleIDCT(&dct[0][0], &doubleBlock[0][0]);

        /* Copy pixels (grayscale) */
        for (uint32 j = 0; j < DCT_BLOCK_SIZE*2; j++)
        for (uint32 i = 0; i < DCT_BLOCK_SIZE*2; i++)
        {
            uint32 x = bx*DCT_BLOCK_SIZE*2 + i;
            uint32 y = by*DCT_BLOCK_SIZE*2 + j;
            if ((x < reconstructed.imageWidth) && (y < reconstructed.imageHeight))
            {
                BYTE value = doubleBlock[j][i];
                reconstructed.putPixel(x, y, makeColor(value, value, value));
            }
        }
    }

    /* Create the main window and convert the images into pixmaps */
    cMyWnd* wnd = new cMyWnd();
    m_mainWindow = cSmartPtr<cWnd>(wnd);

    wnd->m_show = cSmartPtr<cPixmap>(new cPixmap(m_display));
    wnd->m_show->init(shown);
    wnd->m_dct  = cSmartPtr<cPixmap>(new cPixmap(m_display));
    wnd->m_dct->init(reconstructed);

    wnd->create(m_display,
                cWnd::getDesktop(m_display),
                XSTL_STRING("JPGviewer"),
                cWnd::getCenterLocation(m_display,
                                        reconstructed.imageWidth + shown.imageWidth + 30,
                                        reconstructed.imageHeight + 30),
                cColor(255,255,255),
                cWnd::GWS_WNDFLAGS_APPLICATION |
                cWnd::GWS_WNDFLAGS_WINDOW_BORDER |
                cWnd::GWS_WNDFLAGS_BACK_PAINT |
                cWnd::GWS_WNDFLAGS_USEBACKGROUND);

    return true;
}


/*
 * void cMyWnd::onPaint(cDC& dc)
 *
 * Draw the original image on the left and the DCT reconstruction on the right.
 */
void cMyWnd::onPaint(cDC& dc)
{
    cWnd::onPaint(dc);
    dc.draw(5, 5, *m_show);
    dc.draw(10 + m_show->getWidth(), 5, *m_dct);
}
