/*
  ==============================================================================
    Axeia Vocal - ArtistPresets.h

    85 factory vocal presets: Hip-Hop & Trap, R&B & Soul, Global Pop,
    OPM Hip-Hop & Pinoy Trap, OPM Pop, R&B & Hugot, and
    K-Pop, Latin, Afrobeats & Rock.

    These are original starting points inspired by publicly released music. They
    are not the artists' actual settings and imply no affiliation or endorsement.

    Presets do not change KEY or SCALE, because those depend on the song.

    Saved sessions store the preset index, so only ever add presets at the end.
  ==============================================================================
*/

#pragma once

#include <array>
#include <cstddef>
#include <initializer_list>

//==============================================================================
/** Internal DSP settings behind the macro knobs.

    Each value is what its stage reaches with the knob at 100%. Lower knob
    positions scale it back. The defaults are the plugin's standard sound. */
struct VocalDspSettings
{
    // TUNE
    float retuneMs        = 1.0f;    // hard-tune time; 0 snaps instantly
    float formantShift    = 0.0f;    // semitones; moves the voice character, not the pitch
    float formantDb       = 2.5f;    // lift around 2.8 kHz
    float doublerMix      = 0.3f;    // stereo micro-doubler level

    // CLARITY
    float highpassHz      = 250.0f;  // high-pass cutoff
    float deEssDb         = 10.0f;   // maximum sibilance reduction
    float warmthDb        = 1.5f;    // 200 Hz
    float phoneMix        = 0.0f;    // telephone band, 700 Hz to 3.4 kHz
    float presenceDb      = 3.5f;    // 4 kHz
    float airDb           = 5.0f;    // 10 kHz shelf
    float saturationDrive = 1.5f;    // tape drive

    // COMPRESSION
    float thresholdDb     = -30.0f;
    float ratio           = 5.0f;
    float attackMs        = 6.0f;
    float releaseMs       = 140.0f;

    // REVERB
    float reverbSeconds   = 3.6f;    // decay time
    float reverbToneHz    = 6500.0f; // damping; lower is darker

    // DELAY
    float delayBeats      = 0.75f;   // 0.25 = 1/16, 0.5 = 1/8, 0.75 = dotted 1/8, 1 = 1/4
    float delayFeedback   = 0.5f;

    // REVERB and DELAY
    float throwAmount     = 0.3f;    // ducks both under the voice, so they swell in the gaps
};

/** Describes one VocalDspSettings member: its saved-state name and valid range. */
struct VocalDspField
{
    const char* name;
    float VocalDspSettings::* member;
    float minimum, maximum;
};

inline constexpr std::array<VocalDspField, 20> vocalDspFields
{ {
    { "retuneMs",        &VocalDspSettings::retuneMs,        0.0f,    5.0f     },
    { "formantShift",    &VocalDspSettings::formantShift,    -4.0f,   4.0f     },
    { "formantDb",       &VocalDspSettings::formantDb,       -6.0f,   6.0f     },
    { "doublerMix",      &VocalDspSettings::doublerMix,      0.0f,    0.7f     },
    { "highpassHz",      &VocalDspSettings::highpassHz,      20.0f,   250.0f   },
    { "deEssDb",         &VocalDspSettings::deEssDb,         0.0f,    15.0f    },
    { "warmthDb",        &VocalDspSettings::warmthDb,        -6.0f,   6.0f     },
    { "phoneMix",        &VocalDspSettings::phoneMix,        0.0f,    1.0f     },
    { "presenceDb",      &VocalDspSettings::presenceDb,      -6.0f,   8.0f     },
    { "airDb",           &VocalDspSettings::airDb,           -6.0f,   10.0f    },
    { "saturationDrive", &VocalDspSettings::saturationDrive, 0.0f,    8.0f     },
    { "thresholdDb",     &VocalDspSettings::thresholdDb,     -42.0f,  -12.0f   },
    { "ratio",           &VocalDspSettings::ratio,           1.0f,    12.0f    },
    { "attackMs",        &VocalDspSettings::attackMs,        0.5f,    50.0f    },
    { "releaseMs",       &VocalDspSettings::releaseMs,       30.0f,   500.0f   },
    { "reverbSeconds",   &VocalDspSettings::reverbSeconds,   0.5f,    8.0f     },
    { "reverbToneHz",    &VocalDspSettings::reverbToneHz,    1500.0f, 14000.0f },
    { "delayBeats",      &VocalDspSettings::delayBeats,      0.25f,   2.0f     },
    { "delayFeedback",   &VocalDspSettings::delayFeedback,   0.0f,    0.75f    },
    { "throwAmount",     &VocalDspSettings::throwAmount,     0.0f,    1.0f     }
} };

// Fails if a member is added to VocalDspSettings but not to the table above.
static_assert (sizeof (VocalDspSettings) == vocalDspFields.size() * sizeof (float));

//==============================================================================
struct VocalPreset
{
    const char* name;        // all text is UTF-8
    const char* category;
    const char* description;
    std::array<const char*, 4> tags;

    // Macro knobs, 0 to 100
    float tune, clarity, compression, reverb, delay;

    VocalDspSettings dsp;
};

//==============================================================================
namespace ArtistPresets
{

inline constexpr const char* hipHopTrap = "Hip-Hop & Trap";
inline constexpr const char* rnbSoul    = "R&B & Soul";
inline constexpr const char* globalPop  = "Global Pop";
inline constexpr const char* opmHipHop  = "OPM Hip-Hop & Pinoy Trap";
inline constexpr const char* opmPop     = "OPM Pop, R&B & Hugot";
inline constexpr const char* globalMix  = "K-Pop, Latin, Afrobeats & Rock";

/*  Column order of the numbers in each preset:

      knobs:  tune, clarity, compression, reverb, delay
      dsp:    retuneMs, formantShift, formantDb, doublerMix,
              highpassHz, deEssDb, warmthDb, phoneMix, presenceDb, airDb, saturationDrive,
              thresholdDb, ratio, attackMs, releaseMs,
              reverbSeconds, reverbToneHz,
              delayBeats, delayFeedback, throwAmount

    TUNE at 80 or more is hard tune: it snaps to the nearest note of KEY and SCALE.
*/
inline constexpr VocalPreset presets[]
{
    //==========================================================================
    //  Hip-Hop & Trap (0-14)
    //==========================================================================
    { "Travis Scott", hipHopTrap, "Hard-snap auto-tune, tape grit, telephone mids and huge throws",
      { "autotune", "dark", "wide", "psychedelic" },
      100, 78, 78, 52, 48,
      { 0, -0.5f, 3.5f, 0.6f,   210, 11, 2.5f, 0.35f, 6, 9, 2.72f,   -32, 6, 3, 90,   6, 4600,   0.75f, 0.62f, 0.65f } },

    { "Future", hipHopTrap, "Gritty melodic trap with fast tuning and thick low mids",
      { "autotune", "gritty", "melodic", "trap" },
      95, 56, 70, 27, 34,
      { 0, -0.5f, 1.2f, 0.38f,   190, 9.9f, 3.13f, 0.25f, 4.73f, 5.08f, 2.23f,   -32, 5.4f, 4, 100,   3, 4700,   0.5f, 0.45f, 0.5f } },

    { "Drake", hipHopTrap, "Smooth, intimate and upfront with a warm low end",
      { "smooth", "intimate", "warm", "upfront" },
      45, 53, 59, 20, 20,
      { 3, 0, 1.2f, 0.08f,   170, 9.9f, 3.13f, 0, 3.38f, 5.8f, 0.64f,   -30, 4.2f, 8, 150,   2.5f, 4700,   1, 0.35f, 0.35f } },

    { "Playboi Carti", hipHopTrap, "Bright, thin and aggressive with heavy saturation",
      { "bright", "aggressive", "distorted", "rage" },
      88, 82, 76, 33, 40,
      { 0.5f, 2.5f, 5.2f, 0.53f,   250, 9.9f, -2.82f, 0.3f, 7.43f, 7.25f, 3.19f,   -34, 6.2f, 3, 80,   3.5f, 7400,   0.5f, 0.5f, 0.4f } },

    { "Lil Uzi Vert", hipHopTrap, "Sparkling, energetic hard-tuned lead with a wide double",
      { "autotune", "bright", "energetic", "wide" },
      95, 72, 66, 36, 37,
      { 0, 1.2f, 4.4f, 0.6f,   230, 11, -1.12f, 0.15f, 6.08f, 8.7f, 1.6f,   -32, 5.4f, 4, 100,   3.5f, 8100,   0.5f, 0.5f, 0.5f } },

    { "Kendrick Lamar", hipHopTrap, "Dry, articulate and punchy with forward mids",
      { "dry", "punchy", "articulate", "rap" },
      8, 68, 73, 6, 6,
      { 5, 0.3f, 2, 0.05f,   200, 9.9f, 0.58f, 0.15f, 6.75f, 4.35f, 1.6f,   -32, 5.4f, 9, 90,   1.2f, 5400,   0.5f, 0.25f, 0.1f } },

    { "Post Malone", hipHopTrap, "Shimmering tuned vibrato in a large, airy hall",
      { "melodic", "airy", "spacious", "autotune" },
      82, 56, 62, 54, 30,
      { 2, 0, 2, 0.53f,   180, 9.9f, 2.28f, 0.05f, 4.05f, 7.97f, 0.95f,   -31, 4.6f, 6, 140,   5.3f, 6700,   0.75f, 0.45f, 0.4f } },

    { "Juice WRLD", hipHopTrap, "Emotional hard-tuned melodies, bright mids and trailing 1/8 echoes",
      { "emotional", "melodic", "autotune", "emo rap" },
      92, 74, 72, 36, 38,
      { 0.5f, 0.5f, 4, 0.45f,   215, 10, 1, 0.18f, 6, 7, 1.87f,   -32, 5, 4, 100,   4.2f, 6500,   0.5f, 0.55f, 0.55f } },

    { "Gunna", hipHopTrap, "Silky, relaxed tuning with a clean, controlled top",
      { "smooth", "autotune", "clean", "melodic" },
      90, 59, 68, 20, 28,
      { 0.5f, -0.3f, 1.2f, 0.3f,   190, 12.1f, 1.43f, 0.05f, 4.05f, 7.25f, 0.64f,   -32, 5, 5, 120,   2.5f, 5800,   0.5f, 0.4f, 0.4f } },

    { "Young Thug", hipHopTrap, "Elastic, bright hard tune with lively echoes",
      { "autotune", "bright", "expressive", "trap" },
      94, 66, 68, 31, 44,
      { 0, 1.5f, 4.4f, 0.45f,   220, 9.9f, -0.27f, 0.15f, 6.08f, 7.25f, 1.6f,   -32, 5.4f, 4, 100,   3.3f, 7200,   0.75f, 0.5f, 0.5f } },

    { "Lil Baby", hipHopTrap, "Tight, crisp and consistent for fast flows",
      { "crisp", "tight", "trap", "autotune" },
      86, 68, 76, 12, 20,
      { 0.5f, 0.5f, 2.8f, 0.23f,   220, 11, -0.27f, 0.12f, 6.08f, 6.52f, 1.27f,   -33, 5.8f, 3, 80,   1.7f, 6100,   0.5f, 0.35f, 0.35f } },

    { "21 Savage", hipHopTrap, "Deep, close and menacing with very little space",
      { "dark", "dry", "close", "trap" },
      45, 42, 68, 9, 14,
      { 3, -1.5f, -0.4f, 0.08f,   140, 8.8f, 4.83f, 0, 3.38f, 2.17f, 1.27f,   -32, 5, 6, 120,   2, 3100,   0.5f, 0.35f, 0.2f } },

    { "Kanye West", hipHopTrap, "Bold, crunchy and wide with an obvious tuned edge",
      { "bold", "distorted", "autotune", "experimental" },
      86, 63, 79, 31, 26,
      { 0, 0, 2.8f, 0.45f,   180, 8.8f, 2.28f, 0.35f, 5.4f, 4.35f, 2.87f,   -34, 6.2f, 5, 110,   4, 5000,   1, 0.45f, 0.35f } },

    { "Eminem", hipHopTrap, "Sharp, aggressive and dry with maximum intelligibility",
      { "aggressive", "dry", "sharp", "rap" },
      4, 79, 82, 4, 9,
      { 5, 0.5f, 2.8f, 0.23f,   220, 11, -0.27f, 0.15f, 8, 5.08f, 1.6f,   -34, 6.2f, 3, 70,   0.9f, 6100,   0.5f, 0.25f, 0.1f } },

    { "Tyler the Creator", hipHopTrap, "Raw, deep and lo-fi with warm tape colour",
      { "raw", "lo-fi", "warm", "dark" },
      6, 46, 65, 17, 14,
      { 5, -2.5f, -1.2f, 0.15f,   120, 7.7f, 5.68f, 0.1f, 2.7f, 0.72f, 2.55f,   -31, 4.6f, 10, 140,   2, 2800,   0.5f, 0.35f, 0.15f } },

    //==========================================================================
    //  R&B & Soul (15-26)
    //==========================================================================
    { "The Weeknd", rnbSoul, "Glossy falsetto with a long plate and 80s echo",
      { "glossy", "falsetto", "spacious", "80s" },
      62, 68, 62, 55, 40,
      { 2, 0.5f, 3.6f, 0.38f,   210, 12.1f, -0.27f, 0, 5.4f, 9.42f, 0.64f,   -31, 4.6f, 6, 130,   5.3f, 7400,   0.75f, 0.5f, 0.5f } },

    { "SZA", rnbSoul, "Breathy and textured with soft highs and a hazy room",
      { "breathy", "textured", "hazy", "alt R&B" },
      42, 56, 56, 36, 23,
      { 3, 0, 1.2f, 0.38f,   190, 11, 1.43f, 0.05f, 4.05f, 7.97f, 0.95f,   -30, 4.2f, 8, 150,   3.5f, 5000,   0.5f, 0.4f, 0.35f } },

    { "Frank Ocean", rnbSoul, "Intimate, natural and warm with a gentle hall",
      { "intimate", "natural", "warm", "alt R&B" },
      25, 42, 45, 33, 16,
      { 4, -0.3f, -0.4f, 0.23f,   140, 8.8f, 3.13f, 0, 2.7f, 5.08f, 1.27f,   -28, 3.4f, 12, 180,   4, 4000,   1, 0.4f, 0.3f } },

    { "Bryson Tiller", rnbSoul, "Moody trap-soul with a dark, close lead",
      { "trap soul", "moody", "dark", "smooth" },
      68, 50, 62, 31, 30,
      { 2, -0.5f, 0.4f, 0.3f,   170, 11, 3.13f, 0, 3.38f, 5.08f, 0.95f,   -31, 4.6f, 6, 130,   3.3f, 3900,   0.75f, 0.45f, 0.4f } },

    { "Chris Brown", rnbSoul, "Polished, bright and wide modern R&B lead",
      { "polished", "bright", "wide", "modern" },
      72, 74, 70, 25, 23,
      { 1.5f, 0.3f, 2.8f, 0.45f,   220, 12.1f, 0.58f, 0, 6.08f, 8.7f, 0.64f,   -32, 5, 5, 110,   2.7f, 7400,   0.5f, 0.38f, 0.35f } },

    { "Brent Faiyaz", rnbSoul, "Velvety, understated and dark with soft tape",
      { "velvety", "dark", "understated", "warm" },
      30, 42, 52, 28, 17,
      { 4, -0.6f, -0.4f, 0.3f,   150, 9.9f, 3.98f, 0, 2.03f, 3.62f, 1.6f,   -29, 3.8f, 10, 170,   2.7f, 3400,   0.5f, 0.38f, 0.3f } },

    { "Summer Walker", rnbSoul, "Soft, breathy and close with a dreamy tail",
      { "breathy", "soft", "dreamy", "close" },
      45, 53, 59, 39, 20,
      { 3, 0, 0.4f, 0.3f,   190, 12.1f, 2.28f, 0, 2.7f, 7.97f, 0.64f,   -32, 4.2f, 7, 160,   3.8f, 5000,   0.75f, 0.4f, 0.35f } },

    { "Daniel Caesar", rnbSoul, "Organic, soulful falsetto in a church-like space",
      { "organic", "soulful", "falsetto", "spacious" },
      14, 42, 40, 44, 9,
      { 5, 0, 0.4f, 0.15f,   160, 8.8f, 2.28f, 0, 3.38f, 5.08f, 0.95f,   -27, 3, 14, 200,   5.1f, 4700,   1, 0.35f, 0.3f } },

    { "H.E.R.", rnbSoul, "Rich, natural and detailed with a smooth plate",
      { "rich", "natural", "detailed", "soul" },
      20, 53, 51, 28, 12,
      { 4, 0, 1.2f, 0.08f,   170, 9.9f, 2.28f, 0, 4.05f, 6.52f, 0.64f,   -29, 3.8f, 10, 160,   2.7f, 6100,   0.75f, 0.35f, 0.25f } },

    { "Khalid", rnbSoul, "Laid-back baritone warmth with an open, airy reverb",
      { "laid-back", "warm", "baritone", "airy" },
      40, 48, 51, 39, 23,
      { 3, -0.8f, 0.4f, 0.3f,   130, 8.8f, 2.28f, 0, 4.05f, 6.52f, 0.64f,   -29, 3.8f, 9, 160,   4, 5800,   0.75f, 0.42f, 0.35f } },

    { "Partynextdoor", rnbSoul, "Nocturnal, tuned and smoky with deep echoes",
      { "nocturnal", "autotune", "smoky", "dark" },
      88, 48, 62, 44, 42,
      { 0.5f, -0.6f, 0.4f, 0.45f,   180, 9.9f, 2.28f, 0.1f, 2.7f, 4.35f, 1.27f,   -31, 4.6f, 6, 130,   4.6f, 3200,   0.75f, 0.55f, 0.5f } },

    { "Usher", rnbSoul, "Classic smooth R&B with silky highs and tight control",
      { "classic", "silky", "smooth", "polished" },
      38, 63, 59, 25, 17,
      { 3, 0.2f, 2, 0.23f,   190, 12.1f, 1.43f, 0, 4.73f, 7.97f, 0.51f,   -30, 4.2f, 7, 140,   2.5f, 7200,   0.5f, 0.35f, 0.3f } },

    //==========================================================================
    //  Global Pop (27-44)
    //==========================================================================
    { "Ariana Grande", globalPop, "Airy, glossy soprano with lush width and shine",
      { "airy", "glossy", "soprano", "lush" },
      52, 71, 59, 42, 20,
      { 2, 0.6f, 2, 0.45f,   230, 13.2f, -0.27f, 0, 4.05f, 10, 0.32f,   -31, 4.2f, 6, 130,   3.8f, 8800,   0.5f, 0.38f, 0.4f } },

    { "Billie Eilish", globalPop, "Whisper-close, warm and detailed with heavy control",
      { "whisper", "close", "intimate", "dark pop" },
      24, 48, 79, 14, 9,
      { 4, -0.4f, -1.2f, 0.53f,   110, 14.3f, 3.98f, 0, 2.03f, 7.25f, 0.64f,   -38, 5.4f, 5, 160,   2.2f, 4000,   0.5f, 0.35f, 0.15f } },

    { "Justin Bieber", globalPop, "Clean, soft and modern with a smooth bright top",
      { "clean", "modern", "smooth", "bright" },
      64, 66, 65, 25, 23,
      { 2, 0.3f, 2, 0.3f,   200, 12.1f, 0.58f, 0, 4.73f, 8.7f, 0.51f,   -32, 4.6f, 5, 120,   2.7f, 7400,   0.5f, 0.38f, 0.35f } },

    { "Dua Lipa", globalPop, "Confident, solid disco-pop lead with a tight plate",
      { "disco pop", "confident", "punchy", "polished" },
      48, 68, 70, 20, 20,
      { 2, -0.2f, 2, 0.3f,   180, 11, 2.28f, 0.05f, 5.4f, 7.25f, 1.15f,   -32, 5, 6, 100,   1.7f, 7200,   0.5f, 0.35f, 0.25f } },

    { "Taylor Swift", globalPop, "Clear storytelling vocal, natural and upfront",
      { "clear", "natural", "storytelling", "upfront" },
      35, 63, 59, 25, 14,
      { 3, 0, 1.68f, 0.23f,   190, 11, 1.43f, 0, 4.73f, 7.25f, 0.51f,   -30, 4.2f, 7, 130,   2.7f, 6700,   0.5f, 0.35f, 0.25f } },

    { "Sabrina Carpenter", globalPop, "Sweet, light and breathy with retro-pop polish",
      { "sweet", "breathy", "retro", "light" },
      45, 68, 62, 28, 14,
      { 3, 0.6f, 2, 0.38f,   220, 13.2f, 0.58f, 0.03f, 4.05f, 9.42f, 0.77f,   -32, 4.4f, 6, 130,   2.5f, 8100,   0.5f, 0.32f, 0.25f } },

    { "Harry Styles", globalPop, "Vintage warmth with a roomy plate and soft slap",
      { "vintage", "warm", "roomy", "soft rock" },
      15, 50, 54, 31, 26,
      { 5, -0.2f, 0.4f, 0.23f,   150, 8.8f, 3.13f, 0.05f, 4.05f, 4.35f, 1.78f,   -29, 3.8f, 10, 150,   2.7f, 5000,   0.25f, 0.3f, 0.25f } },

    { "Bruno Mars", globalPop, "Bright, powerful funk-soul lead with retro grit",
      { "powerful", "funk", "retro", "bright" },
      18, 66, 68, 20, 14,
      { 4, 0.3f, 2.8f, 0.15f,   190, 9.9f, 1.43f, 0.08f, 6.08f, 5.8f, 1.78f,   -31, 4.6f, 8, 100,   1.7f, 6300,   0.25f, 0.3f, 0.2f } },

    { "Adele", globalPop, "Full-bodied, dynamic ballad voice in a rich hall",
      { "powerful", "ballad", "full", "natural" },
      5, 48, 45, 42, 6,
      { 5, -0.2f, 1.2f, 0.05f,   130, 8.8f, 3.13f, 0, 4.05f, 5.08f, 0.95f,   -27, 3.4f, 14, 200,   4.8f, 5800,   1, 0.3f, 0.2f } },

    { "Ed Sheeran", globalPop, "Honest acoustic-pop vocal, warm and close",
      { "acoustic", "honest", "warm", "close" },
      20, 56, 54, 20, 12,
      { 4, 0, 1.2f, 0.15f,   170, 9.9f, 2.28f, 0, 4.73f, 5.8f, 0.51f,   -29, 3.8f, 9, 140,   2.2f, 5800,   0.5f, 0.32f, 0.2f } },

    { "Olivia Rodrigo", globalPop, "Raw, emotional pop-rock with an edgy midrange",
      { "raw", "emotional", "pop rock", "edgy" },
      25, 63, 70, 25, 14,
      { 4, 0.2f, 2.8f, 0.3f,   180, 9.9f, 0.58f, 0.12f, 6.08f, 5.8f, 2.04f,   -33, 5, 6, 110,   2.7f, 6100,   0.5f, 0.35f, 0.25f } },

    { "Charlie Puth", globalPop, "Precise, pristine studio-pop with tight tuning",
      { "precise", "pristine", "clean", "modern" },
      70, 74, 68, 20, 20,
      { 1.5f, 0.3f, 2, 0.3f,   210, 12.1f, -0.27f, 0, 5.4f, 8.7f, 0.13f,   -32, 4.6f, 5, 110,   2, 8100,   0.5f, 0.35f, 0.3f } },

    { "Doja Cat", globalPop, "Versatile rap-pop vocal, crisp, playful and forward",
      { "playful", "crisp", "versatile", "forward" },
      58, 74, 73, 17, 20,
      { 2, 0.5f, 3.6f, 0.38f,   220, 12.1f, -0.27f, 0.1f, 6.75f, 7.97f, 1.15f,   -33, 5.4f, 4, 90,   2, 7400,   0.5f, 0.35f, 0.3f } },

    { "Rihanna", globalPop, "Bold, edgy midrange with a wide, glossy finish",
      { "bold", "edgy", "glossy", "wide" },
      58, 68, 70, 28, 28,
      { 2, -0.2f, 4.4f, 0.45f,   190, 11, 1.43f, 0.1f, 6.08f, 6.52f, 1.27f,   -32, 5, 5, 110,   3, 6700,   0.75f, 0.42f, 0.4f } },

    { "Beyonc\xC3\xA9", globalPop, "Commanding, rich and detailed with polished power",
      { "commanding", "rich", "powerful", "polished" },
      18, 66, 62, 28, 14,
      { 4, 0, 2.8f, 0.23f,   180, 11, 2.28f, 0.03f, 5.4f, 7.25f, 0.77f,   -30, 4.2f, 8, 130,   3, 7200,   0.75f, 0.35f, 0.3f } },

    { "Shawn Mendes", globalPop, "Warm, breathy male pop with an open acoustic space",
      { "warm", "breathy", "acoustic", "open" },
      30, 58, 56, 31, 17,
      { 4, 0, 1.2f, 0.27f,   170, 9.9f, 1.94f, 0, 4.73f, 7.25f, 0.64f,   -30, 4.2f, 8, 140,   3.3f, 6300,   0.5f, 0.36f, 0.3f } },

    { "Miley Cyrus", globalPop, "Husky, gritty pop-rock lead with tape attitude",
      { "husky", "gritty", "pop rock", "bold" },
      14, 58, 68, 28, 17,
      { 5, -0.5f, 2, 0.18f,   160, 8.8f, 3.13f, 0.12f, 5.4f, 4.35f, 2.23f,   -32, 4.6f, 8, 120,   3, 5300,   0.5f, 0.35f, 0.25f } },

    { "Lady Gaga", globalPop, "Theatrical, powerful dance-pop with a grand space",
      { "theatrical", "powerful", "dance pop", "dramatic" },
      45, 66, 68, 39, 26,
      { 2, 0, 3.6f, 0.42f,   190, 9.9f, 1.43f, 0.08f, 6.08f, 6.52f, 1.4f,   -32, 5, 6, 110,   4.3f, 6700,   0.5f, 0.42f, 0.35f } },

    //==========================================================================
    //  OPM Hip-Hop & Pinoy Trap (45-59)
    //==========================================================================
    { "Flow G", opmHipHop, "Razor-crisp, tight hard tune with fast, punchy compression",
      { "opm", "pinoy rap", "crisp", "fast flow" },
      82, 86, 86, 14, 20,
      { 1, 0.6f, 3.5f, 0.3f,   235, 12, 0, 0.15f, 7, 9, 1.53f,   -35, 6, 2, 60,   1.6f, 8000,   0.5f, 0.3f, 0.3f } },

    { "Skusta Clee", opmHipHop, "Bold hard auto-tune, warm low mids, crisp air and emotional echoes",
      { "opm", "pinoy trap", "autotune", "warm" },
      96, 72, 74, 40, 40,
      { 0, 0, 3, 0.45f,   170, 11, 3, 0.22f, 5.5f, 8, 2.04f,   -31, 5, 4, 110,   4.5f, 6000,   0.75f, 0.55f, 0.6f } },

    { "Al James", opmHipHop, "Laid-back hard tune, thick and warm with a hazy, dark room",
      { "opm", "pinoy rap", "laid-back", "warm" },
      84, 58, 62, 30, 28,
      { 2, -0.6f, 1, 0.4f,   140, 9, 4.5f, 0.08f, 3, 4.5f, 1.7f,   -30, 4, 8, 150,   3.4f, 4200,   0.75f, 0.45f, 0.45f } },

    { "Uncle Dags", opmHipHop, "Relaxed, smoky lead with warm tape and gentle tuning",
      { "opm", "pinoy rap", "chill", "smoky" },
      62, 45, 56, 25, 23,
      { 2, -0.6f, -0.4f, 0.27f,   140, 8.8f, 3.98f, 0.05f, 2.97f, 3.62f, 1.53f,   -30, 4.2f, 8, 150,   2.7f, 3800,   0.5f, 0.42f, 0.35f } },

    { "Karencitta", opmHipHop, "Confident, bright bilingual rap-pop with a glossy edge",
      { "opm", "bisaya", "rap pop", "confident" },
      62, 74, 70, 17, 23,
      { 2, 0.4f, 3.6f, 0.33f,   220, 12.1f, 0.24f, 0.12f, 6.48f, 7.97f, 1.02f,   -32, 5, 4, 95,   2, 7200,   0.5f, 0.36f, 0.3f } },

    { "Shanti Dope", opmHipHop, "Gritty, dark and rhythmic with a tight, dry centre",
      { "opm", "pinoy rap", "gritty", "dark" },
      30, 58, 73, 12, 17,
      { 4, -0.6f, 1.2f, 0.18f,   180, 9.9f, 3.13f, 0.18f, 5.4f, 3.62f, 2.04f,   -33, 5.4f, 5, 90,   1.7f, 4200,   0.5f, 0.36f, 0.2f } },

    { "Gloc-9", opmHipHop, "Dry, fast and highly intelligible storytelling rap",
      { "opm", "pinoy rap", "storytelling", "fast flow" },
      3, 74, 79, 4, 3,
      { 5, 0, 2.8f, 0.05f,   210, 11, 0.58f, 0.12f, 7.43f, 5.08f, 1.02f,   -33, 5.8f, 3, 65,   0.9f, 5800,   0.5f, 0.22f, 0.05f } },

    { "Loonie", opmHipHop, "Battle-rap clarity with hard mids and no frills",
      { "opm", "pinoy rap", "battle rap", "dry" },
      2, 68, 76, 4, 3,
      { 5, -0.3f, 2.32f, 0.05f,   190, 9.9f, 1.94f, 0.1f, 6.75f, 3.62f, 1.53f,   -32, 5.4f, 6, 75,   0.8f, 4700,   0.5f, 0.22f, 0.05f } },

    { "Abra", opmHipHop, "Sharp, polished speed-rap with a bright pop finish",
      { "opm", "pinoy rap", "polished", "fast flow" },
      24, 76, 76, 12, 12,
      { 4, 0.3f, 3.28f, 0.21f,   220, 12.1f, -0.27f, 0.12f, 7.02f, 7.25f, 0.77f,   -33, 5.6f, 3, 70,   1.4f, 7200,   0.5f, 0.28f, 0.15f } },

    { "Hev Abi", opmHipHop, "Intimate, moody melodic rap with a soft dark space",
      { "opm", "pinoy trap", "moody", "r&b rap" },
      84, 48, 62, 31, 28,
      { 1, -0.6f, 0.08f, 0.36f,   150, 11, 3.64f, 0.05f, 2.97f, 5.08f, 1.02f,   -32, 4.6f, 6, 140,   3, 3600,   0.75f, 0.45f, 0.45f } },

    { "Matthaios", opmHipHop, "Catchy, clean melodic rap with airy tuning",
      { "opm", "pinoy rap", "melodic", "catchy" },
      86, 63, 62, 28, 28,
      { 1, 0.3f, 2, 0.39f,   190, 11, 1.43f, 0.05f, 4.73f, 7.54f, 0.64f,   -31, 4.6f, 5, 120,   2.7f, 6600,   0.5f, 0.42f, 0.45f } },

    { "Because", opmHipHop, "Smooth romantic rap, soft-edged and close",
      { "opm", "pinoy rap", "romantic", "smooth" },
      62, 50, 56, 28, 20,
      { 2, 0, 0.72f, 0.27f,   150, 11, 3.13f, 0, 3.38f, 5.8f, 0.64f,   -30, 4.2f, 7, 145,   3, 5000,   0.5f, 0.4f, 0.35f } },

    { "Nik Makino", opmHipHop, "Hard-tuned modern trap with a loud, bright front",
      { "opm", "pinoy trap", "autotune", "bright" },
      93, 68, 76, 20, 28,
      { 0, 0.6f, 3.6f, 0.42f,   210, 11, 0.58f, 0.18f, 6.48f, 6.96f, 1.53f,   -33, 5.8f, 4, 90,   2.2f, 6300,   0.5f, 0.42f, 0.45f } },

    { "O Side Mafia", opmHipHop, "Raw, heavy street trap with distortion and short echo",
      { "opm", "pinoy trap", "raw", "street" },
      86, 61, 82, 14, 26,
      { 0.5f, -0.5f, 1.68f, 0.36f,   180, 8.8f, 2.62f, 0.28f, 6.08f, 3.62f, 2.93f,   -35, 6.6f, 4, 85,   2, 3900,   0.5f, 0.44f, 0.4f } },

    { "Ex Battalion", opmHipHop, "Big, tuned group-hook sound, wide and energetic",
      { "opm", "pinoy trap", "group", "hook" },
      92, 66, 73, 28, 31,
      { 0, 0.3f, 2.8f, 0.68f,   200, 11, 1.43f, 0.12f, 5.67f, 7.25f, 1.27f,   -32, 5.4f, 5, 100,   3, 6300,   0.75f, 0.45f, 0.45f } },

    //==========================================================================
    //  OPM Pop, R&B & Hugot (60-72)
    //==========================================================================
    { "Arthur Nery", opmPop, "Velvety R&B falsetto in a lush, emotional hall",
      { "opm", "hugot", "r&b", "lush" },
      32, 50, 54, 58, 17,
      { 4, -0.2f, 0.4f, 0.3f,   160, 12.1f, 3.13f, 0, 2.97f, 6.96f, 0.64f,   -30, 4, 9, 170,   6.4f, 5000,   0.75f, 0.42f, 0.3f } },

    { "Zack Tabudlo", opmPop, "Modern, tender pop-R&B with a clean airy top",
      { "opm", "hugot", "pop", "tender" },
      50, 63, 59, 39, 20,
      { 3, 0.2f, 2, 0.33f,   190, 12.1f, 1.43f, 0, 4.32f, 8.41f, 0.51f,   -31, 4.3f, 7, 140,   4, 6600,   0.5f, 0.38f, 0.35f } },

    { "Adie", opmPop, "Gentle, warm love-song vocal with a soft plate",
      { "opm", "hugot", "soft", "acoustic" },
      30, 53, 51, 39, 14,
      { 4, 0, 0.72f, 0.23f,   160, 11, 2.62f, 0, 3.38f, 6.52f, 0.38f,   -29, 3.8f, 10, 165,   4, 5400,   0.75f, 0.36f, 0.3f } },

    { "Moira Dela Torre", opmPop, "Fragile, breathy ballad voice in a long emotional hall",
      { "opm", "hugot", "ballad", "breathy" },
      15, 53, 56, 63, 9,
      { 5, 0.3f, 0.08f, 0.15f,   170, 13.2f, 1.94f, 0, 2.7f, 8.99f, 0.2f,   -32, 3.8f, 9, 190,   7.2f, 5500,   1, 0.35f, 0.25f } },

    { "Ben&Ben", opmPop, "Organic folk-pop warmth with an open, wide chorus feel",
      { "opm", "folk pop", "organic", "harmonies" },
      12, 50, 45, 42, 9,
      { 5, 0, 1.2f, 0.53f,   150, 8.8f, 2.62f, 0, 4.05f, 5.51f, 0.51f,   -28, 3.4f, 12, 170,   4.3f, 5800,   0.75f, 0.32f, 0.2f } },

    { "SB19", opmPop, "Crisp P-pop power with bright air and punchy control",
      { "opm", "p-pop", "crisp", "punchy" },
      66, 79, 79, 23, 20,
      { 1.5f, 0.4f, 3.6f, 0.48f,   220, 12.1f, 0.24f, 0.05f, 6.75f, 10, 0.89f,   -33, 5.8f, 4, 80,   2.2f, 8500,   0.5f, 0.34f, 0.3f } },

    { "BINI", opmPop, "Sweet, sparkling P-pop vocal, light, wide and glossy",
      { "opm", "p-pop", "sweet", "glossy" },
      70, 76, 68, 25, 17,
      { 1.5f, 0.9f, 2.8f, 0.54f,   240, 14.3f, -1.12f, 0, 5.13f, 10, 0.32f,   -32, 5, 5, 100,   2.5f, 9400,   0.5f, 0.34f, 0.3f } },

    { "Morissette", opmPop, "Soaring diva power with clarity and a grand hall",
      { "opm", "powerful", "belting", "diva" },
      10, 63, 56, 47, 12,
      { 5, 0.2f, 3.28f, 0.08f,   190, 12.1f, 1.43f, 0, 4.05f, 7.97f, 0.32f,   -29, 4.2f, 8, 160,   5.3f, 7200,   0.75f, 0.34f, 0.25f } },

    { "KZ Tandingan", opmPop, "Soulful, textured and agile with jazzy warmth",
      { "opm", "soulful", "textured", "powerful" },
      10, 58, 56, 31, 12,
      { 5, -0.2f, 2.32f, 0.09f,   170, 9.9f, 2.96f, 0.04f, 5.13f, 5.51f, 1.27f,   -30, 4.2f, 9, 140,   3, 5500,   0.5f, 0.34f, 0.2f } },

    { "Juan Karlos", opmPop, "Raw, deep and dramatic band ballad with tape grit",
      { "opm", "hugot", "raw", "band" },
      8, 45, 56, 47, 12,
      { 5, -0.8f, 1.2f, 0.08f,   120, 7.7f, 4.32f, 0.06f, 4.59f, 2.9f, 1.91f,   -30, 4.2f, 11, 165,   5.6f, 4000,   1, 0.38f, 0.25f } },

    { "Unique Salonga", opmPop, "Vintage, eerie art-pop with dark tape and deep space",
      { "opm", "vintage", "art pop", "indie" },
      6, 42, 51, 52, 28,
      { 5, 0, -0.4f, 0.3f,   150, 7.7f, 3.64f, 0.4f, 3.38f, 0, 2.42f,   -29, 3.8f, 12, 170,   5.3f, 2600,   0.25f, 0.45f, 0.3f } },

    { "James Reid", opmPop, "Sleek, breathy alt-R&B with modern width",
      { "opm", "r&b", "sleek", "modern" },
      62, 61, 62, 33, 28,
      { 2, 0, 1.2f, 0.48f,   180, 12.1f, 1.43f, 0.03f, 3.78f, 7.97f, 0.77f,   -32, 4.6f, 6, 130,   3.5f, 5800,   0.75f, 0.44f, 0.4f } },

    { "Nadine Lustre", opmPop, "Cool, airy electro-R&B with a dreamy wide finish",
      { "opm", "r&b", "dreamy", "airy" },
      54, 63, 62, 42, 31,
      { 2, 0.2f, 1.2f, 0.54f,   210, 13.2f, 0.92f, 0, 3.38f, 9.42f, 0.51f,   -32, 4.4f, 6, 140,   4.3f, 6300,   0.75f, 0.46f, 0.45f } },

    //==========================================================================
    //  K-Pop, Latin, Afrobeats & Rock (73-84)
    //==========================================================================
    { "Jungkook (BTS)", globalMix, "Silky, precise K-pop tenor with a clean bright sheen",
      { "k-pop", "silky", "precise", "bright" },
      62, 74, 68, 25, 20,
      { 1.5f, 0.4f, 2.32f, 0.33f,   210, 13.2f, 0.58f, 0, 5.4f, 9.86f, 0.38f,   -32, 5, 5, 105,   2.5f, 8200,   0.5f, 0.36f, 0.3f } },

    { "Jennie (BLACKPINK)", globalMix, "Chic, close rap-vocal blend with attitude and gloss",
      { "k-pop", "chic", "rap pop", "glossy" },
      60, 74, 73, 17, 20,
      { 2, 0.3f, 3.6f, 0.39f,   220, 13.2f, 0.24f, 0.08f, 5.94f, 8.99f, 0.95f,   -34, 5.4f, 4, 95,   2, 7400,   0.5f, 0.36f, 0.3f } },

    { "NewJeans", globalMix, "Soft, youthful and airy with a light Y2K haze",
      { "k-pop", "soft", "airy", "y2k" },
      52, 63, 59, 28, 14,
      { 2, 0.7f, 0.4f, 0.48f,   220, 13.2f, 0.58f, 0.05f, 2.7f, 9.42f, 0.26f,   -32, 4.2f, 7, 140,   2.7f, 6900,   0.5f, 0.34f, 0.25f } },

    { "Bad Bunny", globalMix, "Deep, tuned reggaeton baritone, thick and forward",
      { "latin", "reggaeton", "autotune", "deep" },
      88, 56, 73, 23, 28,
      { 0.5f, -1.5f, 1.2f, 0.36f,   130, 9.9f, 3.64f, 0.12f, 5.4f, 4.35f, 1.53f,   -33, 5.4f, 5, 105,   2.7f, 4700,   0.75f, 0.44f, 0.4f } },

    { "Peso Pluma", globalMix, "Raspy, nasal corridos lead, dry, bright and raw",
      { "latin", "corridos", "raspy", "raw" },
      28, 63, 65, 14, 9,
      { 4, 0.6f, 4.4f, 0.08f,   200, 8.8f, 0.58f, 0.25f, 6.48f, 5.08f, 1.4f,   -31, 4.6f, 7, 100,   1.7f, 5800,   0.5f, 0.28f, 0.1f } },

    { "Karol G", globalMix, "Smooth, bright reggaeton-pop with tropical echo",
      { "latin", "reggaeton", "smooth", "bright" },
      76, 68, 68, 28, 31,
      { 1, 0.2f, 2.32f, 0.42f,   210, 12.1f, 0.92f, 0.03f, 5.13f, 8.7f, 0.64f,   -32, 5, 5, 110,   2.7f, 7200,   0.75f, 0.44f, 0.45f } },

    { "Burna Boy", globalMix, "Rich, warm Afro-fusion voice with rhythmic delay",
      { "afrobeats", "afro-fusion", "warm", "rich" },
      45, 53, 59, 25, 34,
      { 3, -0.8f, 1.68f, 0.27f,   140, 8.8f, 3.98f, 0.03f, 4.73f, 4.64f, 1.27f,   -30, 4.4f, 8, 125,   2.7f, 5300,   0.75f, 0.48f, 0.45f } },

    { "Rema", globalMix, "Light, melodic Afro-rave lead, tuned, bright and bouncy",
      { "afrobeats", "afro-rave", "melodic", "autotune" },
      84, 66, 65, 28, 37,
      { 1, 0.5f, 3.28f, 0.45f,   200, 11, 0.58f, 0.05f, 5.4f, 7.97f, 0.77f,   -31, 4.8f, 5, 110,   3, 6900,   0.75f, 0.5f, 0.5f } },

    { "Tyla", globalMix, "Silky amapiano-pop vocal, breathy, smooth and wide",
      { "afrobeats", "amapiano", "silky", "breathy" },
      54, 66, 62, 33, 26,
      { 2, 0.3f, 1.2f, 0.48f,   210, 13.2f, 1.43f, 0, 3.78f, 9.42f, 0.38f,   -32, 4.6f, 6, 130,   3.3f, 6900,   0.75f, 0.42f, 0.4f } },

    { "Paramore", globalMix, "Energetic, cutting pop-punk power with bright grit",
      { "rock", "pop punk", "energetic", "cutting" },
      14, 71, 79, 17, 12,
      { 5, 0.3f, 3.6f, 0.24f,   200, 9.9f, 0.24f, 0.18f, 7.43f, 6.09f, 2.04f,   -33, 6.2f, 5, 80,   2, 6600,   0.5f, 0.3f, 0.2f } },

    { "Linkin Park", globalMix, "Heavy, saturated and compressed for screams and hooks",
      { "rock", "nu metal", "heavy", "distorted" },
      16, 68, 90, 20, 14,
      { 5, 0, 3.28f, 0.42f,   180, 8.8f, 1.94f, 0.25f, 7.83f, 4.35f, 3.31f,   -36, 7.4f, 4, 70,   2.5f, 5300,   0.5f, 0.34f, 0.25f } },

    { "Coldplay", globalMix, "Soft falsetto and anthemic space with flowing echoes",
      { "rock", "anthemic", "falsetto", "spacious" },
      12, 50, 51, 52, 37,
      { 5, 0, 1.2f, 0.33f,   150, 8.8f, 2.28f, 0, 3.78f, 6.52f, 0.64f,   -29, 3.8f, 10, 165,   5.9f, 6100,   0.75f, 0.52f, 0.45f } },
};

//==============================================================================
constexpr int getCount() noexcept { return (int) (sizeof (presets) / sizeof (presets[0])); }

/** Every preset in index order, for use in range-based for loops. */
constexpr const auto& getAllPresets() noexcept { return presets; }

/** The index must be from 0 to getCount() - 1. */
constexpr const VocalPreset& get (int index) noexcept { return presets[(std::size_t) index]; }

/** Checked at compile time: every value must be inside its valid range. */
constexpr bool allPresetsAreValid() noexcept
{
    for (const auto& preset : getAllPresets())
    {
        for (const auto macro : { preset.tune, preset.clarity, preset.compression, preset.reverb, preset.delay })
            if (! (macro >= 0.0f && macro <= 100.0f))
                return false;

        for (const auto& field : vocalDspFields)
            if (! (preset.dsp.*field.member >= field.minimum && preset.dsp.*field.member <= field.maximum))
                return false;
    }

    return true;
}

static_assert (getCount() == 85, "Update this count when adding presets");
static_assert (allPresetsAreValid(), "A preset value is out of range");

} // namespace ArtistPresets
