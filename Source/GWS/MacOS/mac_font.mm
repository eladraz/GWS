/*
 * Copyright (c) 2026, Elad Raz. All rights reserved.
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

// The first include must be macInternal.h (it includes macSystem.h, which
// loads the Apple SDK before xStl/types.h).
#include "GWS/MacOS/macInternal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * mac_font.mm
 *
 * Fonts of the program (fontFace.h) with CoreText, and lines of text which
 * several of them share.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/except/assert.h"
#include "GWS/font.h"
#include "GWS/fontFace.h"
#include <pthread.h>

////////////////////////////////////////////////////////////////////////////
// Private helpers

// The variation axis 'wght'
static const long MAC_WEIGHT_AXIS = 0x77676874;
// The weight from which text is bold
static const uint MAC_BOLD = 600;
// The slant of text which is skewed into italic
static const CGFloat MAC_SKEW = (CGFloat)-0.21;

/*
 * The CoreText fonts which were made last. Measuring a page asks for the same
 * fonts thousands of times, and a page may use hundreds of them. Fonts are
 * kept in sets of a few, found by the hash of their key.
 */
class cMacFontEntry
{
public:
    // The face descriptor (retained) or NULL for a family
    CTFontDescriptorRef m_face;
    // The family (retained) or NULL for a face
    CFStringRef m_family;
    CGFloat m_size;
    uint m_weight;
    bool m_italic;
    // The font (retained), NULL for a free slot
    CTFontRef m_font;
    // When it was last asked for
    uint m_used;
};

static const uint MAC_FONT_CACHE_SETS = 128;
static const uint MAC_FONT_CACHE_WAYS = 4;
static cMacFontEntry g_macFontCache[MAC_FONT_CACHE_SETS][MAC_FONT_CACHE_WAYS];
static uint g_macFontClock = 0;
// Text is measured on more than one thread
static pthread_mutex_t g_macFontLock = PTHREAD_MUTEX_INITIALIZER;

// Release what an entry holds and free its slot
static void macForgetFont(cMacFontEntry& entry)
{
    if (entry.m_font != NULL)
        CFRelease(entry.m_font);
    if (entry.m_face != NULL)
        CFRelease(entry.m_face);
    if (entry.m_family != NULL)
        CFRelease(entry.m_family);
    entry.m_font = NULL;
    entry.m_face = NULL;
    entry.m_family = NULL;
}

static CFStringRef macFontString(const cString& text)
{
    CFStringEncoding encoding = (sizeof(character) == 4) ? kCFStringEncodingUTF32LE :
                                                           kCFStringEncodingUTF16LE;
    CFStringRef result = CFStringCreateWithBytes(kCFAllocatorDefault,
                                                 (const UInt8*)text.getBuffer(),
                                                 text.length() * sizeof(character),
                                                 encoding, false);
    return (result != NULL) ? result : CFStringCreateWithCString(kCFAllocatorDefault, "",
                                                                 kCFStringEncodingUTF8);
}

static bool macSameName(CFStringRef name, CFStringRef wanted)
{
    bool result = (name != NULL) &&
        (CFStringCompare(name, wanted, kCFCompareCaseInsensitive) == kCFCompareEqualTo);
    if (name != NULL)
        CFRelease(name);
    return result;
}

/*
 * A font of the family 'family' (the UI font when empty), bold and italic as
 * far as the family has such a style.
 */
static CTFontRef macCreateFamilyFont(CFStringRef family, CGFloat size, bool bold, bool italic)
{
    CTFontRef result = NULL;
    if ((family != NULL) && (CFStringGetLength(family) > 0))
        result = CTFontCreateWithName(family, size, NULL);
    if (result == NULL)
        result = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, size, NULL);
    const CTFontSymbolicTraits traits = (bold ? kCTFontBoldTrait : 0) |
                                        (italic ? kCTFontItalicTrait : 0);
    if (traits != 0)
    {
        CTFontRef styled = CTFontCreateCopyWithSymbolicTraits(result, size, NULL, traits, traits);
        if (styled != NULL)
        {
            CFRelease(result);
            result = styled;
        }
    }
    return result;
}

/*
 * The font of a loaded face: a variable face is set to the wanted weight, and
 * 'italic' asks for a skew.
 */
static CTFontRef macCreateFaceFont(CTFontDescriptorRef face, CGFloat size, uint weight, bool italic)
{
    CGAffineTransform skew = CGAffineTransformMake(1, 0, MAC_SKEW, 1, 0, 0);
    const CGAffineTransform* matrix = italic ? &skew : NULL;
    CTFontRef result = CTFontCreateWithFontDescriptor(face, size, matrix);
    if (result == NULL)
        return NULL;

    CFArrayRef axes = CTFontCopyVariationAxes(result);
    for (CFIndex i = 0; (axes != NULL) && (i < CFArrayGetCount(axes)); ++i)
    {
        CFDictionaryRef axis = (CFDictionaryRef)CFArrayGetValueAtIndex(axes, i);
        CFNumberRef identifier =
            (CFNumberRef)CFDictionaryGetValue(axis, kCTFontVariationAxisIdentifierKey);
        CFNumberRef least =
            (CFNumberRef)CFDictionaryGetValue(axis, kCTFontVariationAxisMinimumValueKey);
        CFNumberRef most =
            (CFNumberRef)CFDictionaryGetValue(axis, kCTFontVariationAxisMaximumValueKey);
        long tag = 0;
        double low = 0, high = 0;
        if ((identifier == NULL) || !CFNumberGetValue(identifier, kCFNumberLongType, &tag) ||
            (tag != MAC_WEIGHT_AXIS) || (least == NULL) || (most == NULL) ||
            !CFNumberGetValue(least, kCFNumberDoubleType, &low) ||
            !CFNumberGetValue(most, kCFNumberDoubleType, &high))
            continue;
        double value = weight;
        if (value < low)
            value = low;
        if (value > high)
            value = high;
        CTFontDescriptorRef varied =
            CTFontDescriptorCreateCopyWithVariation(face, identifier, (CGFloat)value);
        if (varied != NULL)
        {
            CTFontRef set = CTFontCreateWithFontDescriptor(varied, size, matrix);
            if (set != NULL)
            {
                CFRelease(result);
                result = set;
            }
            CFRelease(varied);
        }
    }
    if (axes != NULL)
        CFRelease(axes);
    return result;
}

/*
 * true when the face has a weight axis which reaches bold.
 */
static bool macVariesToBold(CTFontRef font)
{
    bool result = false;
    CFArrayRef axes = CTFontCopyVariationAxes(font);
    for (CFIndex i = 0; (axes != NULL) && (i < CFArrayGetCount(axes)); ++i)
    {
        CFDictionaryRef axis = (CFDictionaryRef)CFArrayGetValueAtIndex(axes, i);
        CFNumberRef identifier =
            (CFNumberRef)CFDictionaryGetValue(axis, kCTFontVariationAxisIdentifierKey);
        CFNumberRef most =
            (CFNumberRef)CFDictionaryGetValue(axis, kCTFontVariationAxisMaximumValueKey);
        long tag = 0;
        double high = 0;
        if ((identifier != NULL) && CFNumberGetValue(identifier, kCFNumberLongType, &tag) &&
            (tag == MAC_WEIGHT_AXIS) && (most != NULL) &&
            CFNumberGetValue(most, kCFNumberDoubleType, &high) && (high >= MAC_BOLD))
            result = true;
    }
    if (axes != NULL)
        CFRelease(axes);
    return result;
}

/*
 * The weight which a face is set to for this choice.
 */
static uint macFaceWeight(const cFontChoice& choice)
{
    if (choice.faceWeightHigh == 0)
        return choice.weight;
    if (choice.weight < choice.faceWeightLow)
        return choice.faceWeightLow;
    if (choice.weight > choice.faceWeightHigh)
        return choice.faceWeightHigh;
    return choice.weight;
}

/*
 * The font of a choice. The caller owns the result, which is never NULL for a
 * family and may be NULL for a face which the system refuses at this size.
 */
static CTFontRef macCreateChoiceFont(const cFontChoice& choice, CGFloat size)
{
    CTFontDescriptorRef face = choice.face.isEmpty() ? NULL :
        (CTFontDescriptorRef)choice.face.getPointer()->handle();
    CFStringRef family = (face == NULL) ? macFontString(choice.family) : NULL;
    const bool italic = choice.italic && ((face == NULL) || !choice.faceItalic);
    const uint weight = (face == NULL) ? choice.weight : macFaceWeight(choice);

    const uintptr_t key = (face != NULL) ? (uintptr_t)face : (uintptr_t)CFHash(family);
    const uint32 hash = (uint32)(key ^ (key >> 16)) * 31u + (uint32)(size * 64) * 131u +
                        weight * 7u + (italic ? 1u : 0u);
    cMacFontEntry* set = g_macFontCache[(hash ^ (hash >> 7)) % MAC_FONT_CACHE_SETS];

    CTFontRef result = NULL;
    pthread_mutex_lock(&g_macFontLock);
    for (uint i = 0; (i < MAC_FONT_CACHE_WAYS) && (result == NULL); ++i)
    {
        cMacFontEntry& entry = set[i];
        if ((entry.m_font != NULL) && (entry.m_face == face) && (entry.m_size == size) &&
            (entry.m_weight == weight) && (entry.m_italic == italic) &&
            ((face != NULL) || CFEqual(entry.m_family, family)))
        {
            result = (CTFontRef)CFRetain(entry.m_font);
            entry.m_used = ++g_macFontClock;
        }
    }

    if (result == NULL)
    {
        result = (face != NULL) ?
            macCreateFaceFont(face, size, weight, italic) :
            macCreateFamilyFont(family, size, weight >= MAC_BOLD, italic);
        if (result != NULL)
        {
            // Take a free slot, else the one which was asked for longest ago
            uint slot = 0;
            for (uint i = 1; (i < MAC_FONT_CACHE_WAYS) && (set[slot].m_font != NULL); ++i)
                if ((set[i].m_font == NULL) || (set[i].m_used < set[slot].m_used))
                    slot = i;
            cMacFontEntry& entry = set[slot];
            macForgetFont(entry);
            // The entry holds its key: a freed face may not lend its address.
            entry.m_face = (face != NULL) ? (CTFontDescriptorRef)CFRetain(face) : NULL;
            entry.m_family = (family != NULL) ? (CFStringRef)CFRetain(family) : NULL;
            entry.m_size = size;
            entry.m_weight = weight;
            entry.m_italic = italic;
            entry.m_font = (CTFontRef)CFRetain(result);
            entry.m_used = ++g_macFontClock;
        }
    }
    pthread_mutex_unlock(&g_macFontLock);
    if (family != NULL)
        CFRelease(family);
    return result;
}

// true when the face of a choice must be emboldened for this text
static bool macSynthesizeBold(const cFontChoice& choice, CTFontRef font)
{
    return !choice.face.isEmpty() && (choice.weight >= MAC_BOLD) &&
           (choice.faceWeightHigh < MAC_BOLD) && !macVariesToBold(font);
}

////////////////////////////////////////////////////////////////////////////
// The functions which mac_dc.mm uses

CTFontRef macCreatePrimaryFont(const cFontStack& stack, CGFloat size)
{
    // The first choice which has the space gives the metrics of the line, as
    // CSS names the first available font.
    for (uint pass = 0; pass < 2; ++pass)
        for (uint i = 0; i < stack.choices.getSize(); ++i)
        {
            if ((pass == 0) && !stack.choices[i].covers(' '))
                continue;
            CTFontRef result = macCreateChoiceFont(stack.choices[i], size);
            if (result != NULL)
                return result;
        }
    return NULL;
}

CTLineRef macCreateStackLine(const cFontStack& stack, CTFontRef fallback, CFStringRef text)
{
    const void* keys[]   = { kCTFontAttributeName, kCTForegroundColorFromContextAttributeName };
    const void* values[] = { fallback, kCFBooleanTrue };
    CFDictionaryRef attributes =
        CFDictionaryCreate(kCFAllocatorDefault, keys, values, 2,
                           &kCFTypeDictionaryKeyCallBacks,
                           &kCFTypeDictionaryValueCallBacks);
    CFMutableAttributedStringRef attributed =
        CFAttributedStringCreateMutable(kCFAllocatorDefault, 0);
    CFAttributedStringReplaceString(attributed, CFRangeMake(0, 0), text);
    const CFIndex length = CFStringGetLength(text);
    CFAttributedStringSetAttributes(attributed, CFRangeMake(0, length), attributes, true);

    // The font of a choice is made when the text first has a character of it
    const uint count = stack.choices.getSize();
    const CGFloat size = CTFontGetSize(fallback);
    cArray<CTFontRef> fonts(count);
    cArray<uint8> made(count);
    for (uint i = 0; i < count; ++i)
    {
        fonts[i] = NULL;
        made[i] = 0;
    }

    // Give every character cluster the first choice which has its first
    // character, and join the neighbours which share one. One line keeps the
    // bidirectional order across the fonts.
    uint chosen = count;
    CFIndex from = 0;
    for (CFIndex at = 0; at <= length; )
    {
        uint found = count;
        CFIndex next = at + 1;
        if (at < length)
        {
            CFRange cluster = CFStringGetRangeOfComposedCharactersAtIndex(text, at);
            next = cluster.location + cluster.length;
            if (next <= at)
                next = at + 1;
            UniChar units[2] = {CFStringGetCharacterAtIndex(text, at), 0};
            uint32 character = units[0];
            CFIndex used = 1;
            if (CFStringIsSurrogateHighCharacter(units[0]) && (at + 1 < length))
            {
                units[1] = CFStringGetCharacterAtIndex(text, at + 1);
                if (CFStringIsSurrogateLowCharacter(units[1]))
                {
                    character = CFStringGetLongCharacterForSurrogatePair(units[0], units[1]);
                    used = 2;
                }
            }
            for (uint i = 0; i < count; ++i)
            {
                CGGlyph glyphs[2] = {0, 0};
                if (!stack.choices[i].covers(character))
                    continue;
                if (!made[i])
                {
                    made[i] = 1;
                    fonts[i] = macCreateChoiceFont(stack.choices[i], size);
                }
                if ((fonts[i] != NULL) &&
                    CTFontGetGlyphsForCharacters(fonts[i], units, glyphs, used))
                {
                    found = i;
                    break;
                }
            }
        }
        if ((found != chosen) || (at == length))
        {
            if (chosen < count)
            {
                const CFRange run = CFRangeMake(from, at - from);
                CFAttributedStringSetAttribute(attributed, run, kCTFontAttributeName,
                                               fonts[chosen]);
                if (macSynthesizeBold(stack.choices[chosen], fonts[chosen]))
                {
                    // Negative: the outline is stroked and filled, in percent
                    // of the size.
                    const float stroke = -3.0f;
                    CFNumberRef width =
                        CFNumberCreate(kCFAllocatorDefault, kCFNumberFloatType, &stroke);
                    CFAttributedStringSetAttribute(attributed, run, kCTStrokeWidthAttributeName,
                                                   width);
                    CFRelease(width);
                }
            }
            chosen = found;
            from = at;
        }
        if (at == length)
            break;
        at = next;
    }

    CTLineRef line = CTLineCreateWithAttributedString(attributed);
    for (uint i = 0; i < count; ++i)
        if (fonts[i] != NULL)
            CFRelease(fonts[i]);
    CFRelease(attributed);
    CFRelease(attributes);
    return line;
}

////////////////////////////////////////////////////////////////////////////
// cFontFace

bool cFontFace::supported()
{
    return true;
}

cSmartPtr<cFontFace> cFontFace::fromMemory(const uint8* data, uint32 size)
{
    if ((data == NULL) || (size == 0) || (size > MAX_BYTES))
        return cSmartPtr<cFontFace>();
    CFDataRef bytes = CFDataCreate(kCFAllocatorDefault, data, size);
    if (bytes == NULL)
        return cSmartPtr<cFontFace>();
    CTFontDescriptorRef descriptor = CTFontManagerCreateFontDescriptorFromData(bytes);
    CFRelease(bytes);
    if (descriptor == NULL)
        return cSmartPtr<cFontFace>();
    return cSmartPtr<cFontFace>(new cFontFace((void*)descriptor));
}

cSmartPtr<cFontFace> cFontFace::local(const cString& name)
{
    cSmartPtr<cFontFace> result;
    if (name.length() == 0)
        return result;
    CFStringRef wanted = macFontString(name);
    // An unknown name gives another font, whose names tell the difference.
    CTFontRef font = CTFontCreateWithName(wanted, 12, NULL);
    if (font != NULL)
    {
        if (macSameName(CTFontCopyFullName(font), wanted) ||
            macSameName(CTFontCopyPostScriptName(font), wanted))
        {
            CTFontDescriptorRef descriptor = CTFontCopyFontDescriptor(font);
            if (descriptor != NULL)
                result = cSmartPtr<cFontFace>(new cFontFace((void*)descriptor));
        }
        CFRelease(font);
    }
    CFRelease(wanted);
    return result;
}

bool cFontFace::installed(const cString& family)
{
    if (family.length() == 0)
        return false;
    CFStringRef wanted = macFontString(family);
    CTFontRef font = CTFontCreateWithName(wanted, 12, NULL);
    bool result = false;
    if (font != NULL)
    {
        result = macSameName(CTFontCopyFamilyName(font), wanted) ||
                 macSameName(CTFontCopyFullName(font), wanted);
        CFRelease(font);
    }
    CFRelease(wanted);
    return result;
}

cFontFace::~cFontFace()
{
    if (m_handle == NULL)
        return;
    // The fonts of the face go with it
    pthread_mutex_lock(&g_macFontLock);
    for (uint i = 0; i < MAC_FONT_CACHE_SETS; ++i)
        for (uint w = 0; w < MAC_FONT_CACHE_WAYS; ++w)
            if (g_macFontCache[i][w].m_face == (CTFontDescriptorRef)m_handle)
                macForgetFont(g_macFontCache[i][w]);
    pthread_mutex_unlock(&g_macFontLock);
    CFRelease((CTFontDescriptorRef)m_handle);
}
